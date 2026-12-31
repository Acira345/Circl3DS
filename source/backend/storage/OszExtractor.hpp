#pragma once
#include <cstdio>
#include <cstdint>
#include <cstring>
#include <string>
#include <memory>
#include <new>
#include <algorithm>
#include <dirent.h>
#include <sys/stat.h>
#include <unistd.h>

// Descompresor ligero y autónomo de archivos .osz/.osk (formato ZIP: STORED y DEFLATE RFC 1951)
// Diseñado específicamente para Nintendo 3DS sin dependencias externas y con streaming de baja RAM (~75 KB).
namespace OszExtractor {

struct BitStream {
    const uint8_t* data;
    size_t size;
    size_t bytePos;
    FILE* file;
    uint32_t fileRemaining;
    uint8_t* ioBuf;
    size_t ioBufCap;
    uint32_t bitBuf;
    int bitCount;
    size_t overreadBytes;

    BitStream(const uint8_t* d, size_t s)
        : data(d), size(s), bytePos(0), file(nullptr), fileRemaining(0),
          ioBuf(nullptr), ioBufCap(0), bitBuf(0), bitCount(0), overreadBytes(0) {}

    BitStream(FILE* f, uint32_t compSize, uint8_t* buf, size_t bufCap)
        : data(buf), size(0), bytePos(0), file(f), fileRemaining(compSize),
          ioBuf(buf), ioBufCap(bufCap), bitBuf(0), bitCount(0), overreadBytes(0) {}

    inline uint8_t nextInputByte() {
        if (bytePos < size) {
            return data[bytePos++];
        }
        if (file && fileRemaining > 0 && ioBuf && ioBufCap > 0) {
            size_t toRead = std::min<size_t>(ioBufCap, fileRemaining);
            size_t n = std::fread(ioBuf, 1, toRead, file);
            if (n > 0) {
                fileRemaining -= static_cast<uint32_t>(n);
                size = n;
                bytePos = 1;
                return ioBuf[0];
            }
            fileRemaining = 0;
        }
        overreadBytes++;
        return 0;
    }

    inline void fillBits(int n) {
        while (bitCount < n) {
            uint8_t nextByte = nextInputByte();
            bitBuf |= (static_cast<uint32_t>(nextByte) << bitCount);
            bitCount += 8;
        }
    }

    inline uint32_t peekBits(int n) {
        fillBits(n);
        return bitBuf & ((1u << n) - 1u);
    }

    inline void dropBits(int n) {
        bitBuf >>= n;
        bitCount -= n;
    }

    inline uint32_t readBits(int n) {
        if (n == 0) return 0;
        uint32_t val = peekBits(n);
        dropBits(n);
        return val;
    }

    inline void alignToByte() {
        int discard = bitCount & 7;
        dropBits(discard);
    }
};

struct HuffmanTable {
    uint16_t counts[16];
    uint16_t symbols[288];

    bool build(const uint8_t* lengths, int numSymbols) {
        std::memset(counts, 0, sizeof(counts));
        for (int i = 0; i < numSymbols; ++i) {
            if (lengths[i] > 15) return false;
            counts[lengths[i]]++;
        }
        counts[0] = 0;

        uint16_t offsets[16];
        uint16_t sum = 0;
        for (int len = 1; len <= 15; ++len) {
            offsets[len] = sum;
            sum += counts[len];
        }

        for (int i = 0; i < numSymbols; ++i) {
            uint8_t len = lengths[i];
            if (len != 0) {
                symbols[offsets[len]++] = static_cast<uint16_t>(i);
            }
        }
        return true;
    }

    int decode(BitStream& bs) const {
        int code = 0;
        int first = 0;
        int index = 0;
        for (int len = 1; len <= 15; ++len) {
            code |= static_cast<int>(bs.readBits(1));
            int count = counts[len];
            if (code - count < first) {
                return symbols[index + (code - first)];
            }
            index += count;
            first += count;
            first <<= 1;
            code <<= 1;
        }
        return -1;
    }
};

inline bool inflateBitStreamToFile(BitStream& bs, FILE* outFile, uint64_t maxOutputBytes = 64ULL * 1024ULL * 1024ULL) {
    static const uint16_t lenBase[29] = {
        3, 4, 5, 6, 7, 8, 9, 10, 11, 13, 15, 17, 19, 23, 27, 31,
        35, 43, 51, 59, 67, 83, 99, 115, 131, 163, 195, 227, 258
    };
    static const uint8_t lenExtra[29] = {
        0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 2, 2, 2, 2,
        3, 3, 3, 3, 4, 4, 4, 4, 5, 5, 5, 5, 0
    };
    static const uint16_t distBase[30] = {
        1, 2, 3, 4, 5, 7, 9, 13, 17, 25, 33, 49, 65, 97, 129, 193,
        257, 385, 513, 769, 1025, 1537, 2049, 3073, 4097, 6145,
        8193, 12289, 16385, 24577
    };
    static const uint8_t distExtra[30] = {
        0, 0, 0, 0, 1, 1, 2, 2, 3, 3, 4, 4, 5, 5, 6, 6,
        7, 7, 8, 8, 9, 9, 10, 10, 11, 11, 12, 12, 13, 13
    };
    static const uint8_t clOrder[19] = {
        16, 17, 18, 0, 8, 7, 9, 6, 10, 5, 11, 4, 12, 3, 13, 2, 14, 1, 15
    };

    std::unique_ptr<uint8_t[]> window(new (std::nothrow) uint8_t[32768]);
    if (!window) return false;
    std::memset(window.get(), 0, 32768);
    size_t winPos = 0;
    uint64_t totalWritten = 0;

    HuffmanTable litLenTable, distTable, codeLenTable;

    bool finalBlock = false;
    while (!finalBlock) {
        finalBlock = (bs.readBits(1) != 0);
        uint32_t btype = bs.readBits(2);
        if (bs.overreadBytes > 8) return false;

        if (btype == 0) {
            bs.alignToByte();
            uint16_t len = static_cast<uint16_t>(bs.readBits(16));
            uint16_t nlen = static_cast<uint16_t>(bs.readBits(16));
            if (bs.overreadBytes > 8) return false;
            if ((len ^ ~nlen) & 0xFFFF) return false;
            if (totalWritten + len > maxOutputBytes) return false;

            for (uint16_t i = 0; i < len; ++i) {
                uint8_t b = static_cast<uint8_t>(bs.readBits(8));
                if (bs.overreadBytes > 8) return false;
                window[winPos++] = b;
                totalWritten++;
                if (winPos == 32768) {
                    if (std::fwrite(window.get(), 1, 32768, outFile) != 32768) return false;
                    winPos = 0;
                }
            }
        } else if (btype == 1 || btype == 2) {
            if (btype == 1) {
                uint8_t fixedLit[288];
                uint8_t fixedDist[32];
                for (int i = 0; i <= 143; ++i) fixedLit[i] = 8;
                for (int i = 144; i <= 255; ++i) fixedLit[i] = 9;
                for (int i = 256; i <= 279; ++i) fixedLit[i] = 7;
                for (int i = 280; i <= 287; ++i) fixedLit[i] = 8;
                for (int i = 0; i < 32; ++i) fixedDist[i] = 5;
                litLenTable.build(fixedLit, 288);
                distTable.build(fixedDist, 32);
            } else {
                int hlit = static_cast<int>(bs.readBits(5)) + 257;
                int hdist = static_cast<int>(bs.readBits(5)) + 1;
                int hclen = static_cast<int>(bs.readBits(4)) + 4;
                if (hlit > 286 || hdist > 30) return false;

                uint8_t clLengths[19] = {0};
                for (int i = 0; i < hclen; ++i) {
                    clLengths[clOrder[i]] = static_cast<uint8_t>(bs.readBits(3));
                }
                if (bs.overreadBytes > 8) return false;
                if (!codeLenTable.build(clLengths, 19)) return false;

                uint8_t lengths[320] = {0};
                int idx = 0;
                while (idx < hlit + hdist) {
                    int sym = codeLenTable.decode(bs);
                    if (bs.overreadBytes > 8) return false;
                    if (sym < 0) return false;
                    if (sym < 16) {
                        lengths[idx++] = static_cast<uint8_t>(sym);
                    } else if (sym == 16) {
                        if (idx == 0) return false;
                        int rep = static_cast<int>(bs.readBits(2)) + 3;
                        uint8_t prev = lengths[idx - 1];
                        while (rep-- > 0 && idx < hlit + hdist) lengths[idx++] = prev;
                    } else if (sym == 17) {
                        int rep = static_cast<int>(bs.readBits(3)) + 3;
                        while (rep-- > 0 && idx < hlit + hdist) lengths[idx++] = 0;
                    } else if (sym == 18) {
                        int rep = static_cast<int>(bs.readBits(7)) + 11;
                        while (rep-- > 0 && idx < hlit + hdist) lengths[idx++] = 0;
                    }
                }
                if (!litLenTable.build(lengths, hlit)) return false;
                if (!distTable.build(lengths + hlit, hdist)) return false;
            }

            while (true) {
                int sym = litLenTable.decode(bs);
                if (bs.overreadBytes > 8) return false;
                if (sym < 0) return false;
                if (sym < 256) {
                    totalWritten++;
                    if (totalWritten > maxOutputBytes) return false;
                    window[winPos++] = static_cast<uint8_t>(sym);
                    if (winPos == 32768) {
                        if (std::fwrite(window.get(), 1, 32768, outFile) != 32768) return false;
                        winPos = 0;
                    }
                } else if (sym == 256) {
                    break;
                } else {
                    int lenIdx = sym - 257;
                    if (lenIdx < 0 || lenIdx >= 29) return false;
                    int length = lenBase[lenIdx] + static_cast<int>(bs.readBits(lenExtra[lenIdx]));

                    int distSym = distTable.decode(bs);
                    if (bs.overreadBytes > 8) return false;
                    if (distSym < 0 || distSym >= 30) return false;
                    int distance = distBase[distSym] + static_cast<int>(bs.readBits(distExtra[distSym]));
                    if (distance <= 0 || distance > 32768) return false;
                    if (totalWritten + static_cast<uint64_t>(length) > maxOutputBytes) return false;

                    for (int i = 0; i < length; ++i) {
                        uint8_t b = window[(winPos - distance) & 32767];
                        window[winPos++] = b;
                        totalWritten++;
                        if (winPos == 32768) {
                            if (std::fwrite(window.get(), 1, 32768, outFile) != 32768) return false;
                            winPos = 0;
                        }
                    }
                }
            }
        } else {
            return false;
        }
    }

    if (winPos > 0) {
        if (std::fwrite(window.get(), 1, winPos, outFile) != winPos) return false;
    }
    return true;
}

// Compatibilidad con llamadas en memoria
inline bool inflateToFile(const uint8_t* compData, size_t compSize, FILE* outFile) {
    BitStream bs(compData, compSize);
    return inflateBitStreamToFile(bs, outFile);
}

// Descompresión streaming directa desde FILE* (evita cargar 20 MB en RAM en Old 3DS)
inline bool inflateStreamToFile(FILE* inFile, uint32_t compSize, FILE* outFile,
                                uint8_t* ioBuf, size_t ioBufCap,
                                uint64_t maxOutputBytes = 64ULL * 1024ULL * 1024ULL) {
    BitStream bs(inFile, compSize, ioBuf, ioBufCap);
    return inflateBitStreamToFile(bs, outFile, maxOutputBytes);
}

inline uint16_t readLE16(const uint8_t* p) {
    return static_cast<uint16_t>(p[0]) | (static_cast<uint16_t>(p[1]) << 8);
}

inline uint32_t readLE32(const uint8_t* p) {
    return static_cast<uint32_t>(p[0]) |
           (static_cast<uint32_t>(p[1]) << 8) |
           (static_cast<uint32_t>(p[2]) << 16) |
           (static_cast<uint32_t>(p[3]) << 24);
}

inline void ensureDirectoryRecursive(const std::string& path) {
    std::string accum;
    for (size_t i = 0; i < path.size(); ++i) {
        char c = path[i];
        accum.push_back(c);
        if ((c == '/' || c == '\\') && accum.size() > 1 && accum.back() == '/') {
            if (accum.find(":/") != accum.size() - 2) {
                mkdir(accum.substr(0, accum.size() - 1).c_str(), 0777);
            }
        }
    }
    mkdir(path.c_str(), 0777);
}

inline bool isUnsafeEntryPath(const std::string& entryName) {
    if (entryName.empty()) return true;
    if (entryName[0] == '/' || entryName[0] == '\\') return true;
    if (entryName.find('\0') != std::string::npos) return true;
    // Reject any ".." path segment
    size_t start = 0;
    while (start <= entryName.size()) {
        size_t end = entryName.find_first_of("/\\", start);
        std::string seg = (end == std::string::npos)
            ? entryName.substr(start)
            : entryName.substr(start, end - start);
        if (seg == "..") return true;
        if (end == std::string::npos) break;
        start = end + 1;
    }
    return false;
}

inline bool shouldExtractFile(const std::string& filename) {
    // Extraer archivos de mapas (.osu), configuración de skins (.ini), audio (.mp3, .wav, .ogg),
    // video optimizado (.3dsv, .mjpg) e imágenes de fondo/skins (.jpg, .jpeg, .png, incluyendo soporte HD @2x)
    size_t dot = filename.find_last_of('.');
    if (dot == std::string::npos) return false;
    std::string lowName = filename;
    for (char& c : lowName) {
        if (c >= 'A' && c <= 'Z') c = c - 'A' + 'a';
    }

    std::string ext = lowName.substr(dot);
    return (ext == ".osu" || ext == ".ini" || ext == ".mp3" || ext == ".wav" ||
            ext == ".ogg" || ext == ".jpg" || ext == ".jpeg" || ext == ".png" ||
            ext == ".3dsv" || ext == ".mjpg");
}

// Extrae un archivo .osz o .osk en destFolder usando el Central Directory del ZIP
inline bool extractOszFile(const std::string& oszPath, const std::string& destFolder) {
    FILE* f = std::fopen(oszPath.c_str(), "rb");
    if (!f) return false;

    if (std::fseek(f, 0, SEEK_END) != 0) {
        std::fclose(f);
        return false;
    }
    long fileSize = std::ftell(f);
    if (fileSize < 22) {
        std::fclose(f);
        return false;
    }

    uint16_t numEntries = 0;
    uint32_t cdSize = 0;
    uint32_t cdOffset = 0;

    // Buscar el End of Central Directory (EOCD) y liberar `tail` antes de asignar `cdBuf`
    {
        long searchSize = (fileSize < 65557) ? fileSize : 65557;
        std::unique_ptr<uint8_t[]> tail(new (std::nothrow) uint8_t[static_cast<size_t>(searchSize)]);
        if (!tail) {
            std::fclose(f);
            return false;
        }
        std::fseek(f, fileSize - searchSize, SEEK_SET);
        if (std::fread(tail.get(), 1, static_cast<size_t>(searchSize), f) != static_cast<size_t>(searchSize)) {
            std::fclose(f);
            return false;
        }

        long eocdOffset = -1;
        for (long i = searchSize - 22; i >= 0; --i) {
            if (tail[i] == 0x50 && tail[i + 1] == 0x4B && tail[i + 2] == 0x05 && tail[i + 3] == 0x06) {
                eocdOffset = i;
                break;
            }
        }
        if (eocdOffset < 0) {
            std::fclose(f);
            return false;
        }

        numEntries = readLE16(&tail[eocdOffset + 10]);
        cdSize     = readLE32(&tail[eocdOffset + 12]);
        cdOffset   = readLE32(&tail[eocdOffset + 16]);
    }

    uint64_t uFileSize = static_cast<uint64_t>(fileSize);
    if (cdSize == 0 || cdSize > (2u * 1024u * 1024u) ||
        static_cast<uint64_t>(cdOffset) + static_cast<uint64_t>(cdSize) > uFileSize) {
        std::fclose(f);
        return false;
    }

    std::unique_ptr<uint8_t[]> cdBuf(new (std::nothrow) uint8_t[cdSize]);
    if (!cdBuf) {
        std::fclose(f);
        return false;
    }
    std::fseek(f, static_cast<long>(cdOffset), SEEK_SET);
    if (std::fread(cdBuf.get(), 1, cdSize, f) != cdSize) {
        std::fclose(f);
        return false;
    }

    std::unique_ptr<uint8_t[]> ioBuf(new (std::nothrow) uint8_t[32768]);
    if (!ioBuf) {
        std::fclose(f);
        return false;
    }

    ensureDirectoryRecursive(destFolder);

    size_t pos = 0;
    int extractedCount = 0;
    static constexpr uint64_t kMaxEntryBytes = 64ULL * 1024ULL * 1024ULL;

    for (uint16_t entry = 0; entry < numEntries && pos + 46 <= cdSize; ++entry) {
        if (readLE32(&cdBuf[pos]) != 0x02014B50) break;

        uint16_t method     = readLE16(&cdBuf[pos + 10]);
        uint32_t compSize   = readLE32(&cdBuf[pos + 20]);
        uint32_t uncompSize = readLE32(&cdBuf[pos + 24]);
        uint16_t nameLen    = readLE16(&cdBuf[pos + 28]);
        uint16_t extraLen   = readLE16(&cdBuf[pos + 30]);
        uint16_t commentLen = readLE16(&cdBuf[pos + 32]);
        uint32_t lfhOffset  = readLE32(&cdBuf[pos + 42]);

        if (pos + 46 + nameLen > cdSize) break;
        std::string entryName(reinterpret_cast<const char*>(&cdBuf[pos + 46]), nameLen);
        pos += 46 + nameLen + extraLen + commentLen;

        if (isUnsafeEntryPath(entryName)) continue;
        if (entryName.find("__MACOSX") != std::string::npos) continue;

        size_t slash = entryName.find_last_of("/\\");
        std::string baseName = (slash != std::string::npos) ? entryName.substr(slash + 1) : entryName;
        if (baseName.empty() || baseName[0] == '.' || !shouldExtractFile(baseName)) continue;

        for (char& c : baseName) {
            unsigned char uc = static_cast<unsigned char>(c);
            if (uc < 32 || c == ':' || c == '*' || c == '?' || c == '"' || c == '<' || c == '>' || c == '|') {
                c = '_';
            }
        }
        // Limitar longitud del nombre de archivo interno en FAT32 preservando su extensión
        if (baseName.size() > 110) {
            size_t dotPos = baseName.find_last_of('.');
            std::string extPart = (dotPos != std::string::npos && baseName.size() - dotPos <= 8) ? baseName.substr(dotPos) : "";
            std::string stemPart = (dotPos != std::string::npos) ? baseName.substr(0, dotPos) : baseName;
            if (stemPart.size() > 100) stemPart.resize(100);
            while (!stemPart.empty() && (stemPart.back() == ' ' || stemPart.back() == '.')) stemPart.pop_back();
            if (stemPart.empty()) stemPart = "file";
            baseName = stemPart + extPart;
        }

        if (method != 0 && method != 8) continue;
        if (static_cast<uint64_t>(compSize) > kMaxEntryBytes || static_cast<uint64_t>(uncompSize) > kMaxEntryBytes) continue;
        if (method == 8 && compSize == 0) continue;

        // Leer cabecera local (LFH) con validación de límites de archivo
        if (static_cast<uint64_t>(lfhOffset) + 30ULL > uFileSize) continue;
        uint8_t lfh[30];
        std::fseek(f, static_cast<long>(lfhOffset), SEEK_SET);
        if (std::fread(lfh, 1, 30, f) != 30 || readLE32(lfh) != 0x04034B50) continue;

        uint16_t lfhNameLen  = readLE16(&lfh[26]);
        uint16_t lfhExtraLen = readLE16(&lfh[28]);
        uint64_t dataOffset  = static_cast<uint64_t>(lfhOffset) + 30ULL + lfhNameLen + lfhExtraLen;
        if (dataOffset + static_cast<uint64_t>(compSize) > uFileSize) continue;

        std::string outPath = destFolder;
        if (!outPath.empty() && outPath.back() != '/') outPath += '/';
        outPath += baseName;

        FILE* out = std::fopen(outPath.c_str(), "wb");
        if (!out) continue;

        bool entryOk = false;
        std::fseek(f, static_cast<long>(dataOffset), SEEK_SET);
        if (method == 0) {
            uint32_t remaining = compSize;
            entryOk = true;
            while (remaining > 0) {
                uint32_t chunk = (remaining > 32768u) ? 32768u : remaining;
                if (std::fread(ioBuf.get(), 1, chunk, f) != chunk ||
                    std::fwrite(ioBuf.get(), 1, chunk, out) != chunk) {
                    entryOk = false;
                    break;
                }
                remaining -= chunk;
            }
        } else {
            entryOk = inflateStreamToFile(f, compSize, out, ioBuf.get(), 32768, kMaxEntryBytes);
        }

        std::fclose(out);
        if (entryOk) {
            extractedCount++;
        } else {
            std::remove(outPath.c_str());
        }
    }

    std::fclose(f);
    return extractedCount > 0;
}

// Escanea una carpeta en busca de archivos con la extensión indicada (.osz o .osk), los descomprime y elimina el paquete
inline int extractAllPendingArchives(const std::string& searchFolder, const std::string& destRoot, const std::string& targetExt = ".osz") {
    DIR* dir = opendir(searchFolder.c_str());
    if (!dir) return 0;

    int extractedSets = 0;
    struct dirent* entry;
    while ((entry = readdir(dir)) != nullptr) {
        std::string name = entry->d_name;
        if (name.size() > 4) {
            std::string ext = name.substr(name.size() - 4);
            for (char& c : ext) {
                if (c >= 'A' && c <= 'Z') c = c - 'A' + 'a';
            }
            if (ext == targetExt) {
                std::string folderName = name.substr(0, name.size() - 4);
                for (char& c : folderName) {
                    unsigned char uc = static_cast<unsigned char>(c);
                    if (uc < 32 || uc >= 127 || c == ':' || c == '*' || c == '?' || c == '"' || c == '<' || c == '>' || c == '|') {
                        c = '_';
                    }
                }
                if (folderName.size() > 60) folderName.resize(60);
                while (!folderName.empty() && (folderName.back() == ' ' || folderName.back() == '.')) {
                    folderName.pop_back();
                }
                if (folderName.empty()) folderName = "Beatmap";

                std::string fullArchPath = searchFolder;
                if (!fullArchPath.empty() && fullArchPath.back() != '/') fullArchPath += '/';
                fullArchPath += name;

                std::string destDir = destRoot;
                if (!destDir.empty() && destDir.back() != '/') destDir += '/';
                destDir += folderName;

                if (extractOszFile(fullArchPath, destDir)) {
                    std::remove(fullArchPath.c_str());
                    extractedSets++;
                } else {
                    std::remove(fullArchPath.c_str());
                }
            }
        }
    }
    closedir(dir);
    return extractedSets;
}

inline int extractAllPendingOsz(const std::string& searchFolder, const std::string& songsRoot) {
    return extractAllPendingArchives(searchFolder, songsRoot, ".osz");
}

inline int extractAllPendingOsk(const std::string& searchFolder, const std::string& skinsRoot) {
    return extractAllPendingArchives(searchFolder, skinsRoot, ".osk");
}

inline bool removeDirectoryRecursive(const std::string& path) {
    DIR* dir = opendir(path.c_str());
    if (!dir) {
        return std::remove(path.c_str()) == 0;
    }
    struct dirent* entry;
    while ((entry = readdir(dir)) != nullptr) {
        if (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0) continue;
        std::string sub = path;
        if (!sub.empty() && sub.back() != '/') sub += '/';
        sub += entry->d_name;
        struct stat st;
        if (stat(sub.c_str(), &st) == 0) {
            if (S_ISDIR(st.st_mode)) {
                removeDirectoryRecursive(sub);
            } else {
                std::remove(sub.c_str());
            }
        }
    }
    closedir(dir);
    return rmdir(path.c_str()) == 0;
}

} // namespace OszExtractor
