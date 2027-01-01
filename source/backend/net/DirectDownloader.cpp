#include "DirectDownloader.hpp"
#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <cstring>

#ifdef __3DS__
#include <dirent.h>
#include <sys/stat.h>
#endif

namespace DirectDownloader {

namespace {

std::string toLowerAscii(const std::string& s) {
    std::string out = s;
    for (size_t i = 0; i < out.size(); ++i) {
        if (out[i] >= 'A' && out[i] <= 'Z') {
            out[i] = static_cast<char>(out[i] - 'A' + 'a');
        }
    }
    return out;
}

void skipJsonWs(const std::string& s, size_t& pos) {
    while (pos < s.size()) {
        char c = s[pos];
        if (c == ' ' || c == '\t' || c == '\r' || c == '\n') pos++;
        else break;
    }
}

bool parseJsonString(const std::string& s, size_t& pos, std::string& out) {
    skipJsonWs(s, pos);
    if (pos >= s.size() || s[pos] != '"') return false;
    pos++;
    out.clear();
    while (pos < s.size()) {
        char c = s[pos++];
        if (c == '"') return true;
        if (c == '\\' && pos < s.size()) {
            char e = s[pos++];
            switch (e) {
                case '"': out.push_back('"'); break;
                case '\\': out.push_back('\\'); break;
                case '/': out.push_back('/'); break;
                case 'b': out.push_back('\b'); break;
                case 'f': out.push_back('\f'); break;
                case 'n': out.push_back('\n'); break;
                case 'r': out.push_back('\r'); break;
                case 't': out.push_back('\t'); break;
                case 'u': {
                    if (pos + 4 <= s.size()) {
                        char hexBuf[5] = {s[pos], s[pos + 1], s[pos + 2], s[pos + 3], '\0'};
                        unsigned long cp = std::strtoul(hexBuf, nullptr, 16);
                        pos += 4;
                        if (cp < 0x80) {
                            out.push_back(static_cast<char>(cp));
                        } else if (cp < 0x800) {
                            out.push_back(static_cast<char>(0xC0 | (cp >> 6)));
                            out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
                        } else {
                            out.push_back(static_cast<char>(0xE0 | (cp >> 12)));
                            out.push_back(static_cast<char>(0x80 | ((cp >> 6) & 0x3F)));
                            out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
                        }
                    }
                    break;
                }
                default: out.push_back(e); break;
            }
        } else {
            out.push_back(c);
        }
    }
    return false;
}

bool parseJsonNumber(const std::string& s, size_t& pos, double& out) {
    skipJsonWs(s, pos);
    if (pos >= s.size()) return false;
    const char* start = s.c_str() + pos;
    char* end = nullptr;
    out = std::strtod(start, &end);
    if (end == start) return false;
    pos = static_cast<size_t>(end - s.c_str());
    return true;
}

void skipJsonValue(const std::string& s, size_t& pos, int depth = 0) {
    if (depth > 16) return;
    skipJsonWs(s, pos);
    if (pos >= s.size()) return;
    char c = s[pos];
    if (c == '"') {
        std::string tmp;
        parseJsonString(s, pos, tmp);
    } else if (c == '{') {
        pos++;
        skipJsonWs(s, pos);
        while (pos < s.size() && s[pos] != '}') {
            std::string k;
            if (!parseJsonString(s, pos, k)) break;
            skipJsonWs(s, pos);
            if (pos < s.size() && s[pos] == ':') pos++;
            skipJsonValue(s, pos, depth + 1);
            skipJsonWs(s, pos);
            if (pos < s.size() && s[pos] == ',') pos++;
            skipJsonWs(s, pos);
        }
        if (pos < s.size() && s[pos] == '}') pos++;
    } else if (c == '[') {
        pos++;
        skipJsonWs(s, pos);
        while (pos < s.size() && s[pos] != ']') {
            skipJsonValue(s, pos, depth + 1);
            skipJsonWs(s, pos);
            if (pos < s.size() && s[pos] == ',') pos++;
            skipJsonWs(s, pos);
        }
        if (pos < s.size() && s[pos] == ']') pos++;
    } else {
        while (pos < s.size()) {
            char ch = s[pos];
            if (ch == ',' || ch == '}' || ch == ']' || ch == ' ' || ch == '\t' || ch == '\r' || ch == '\n') break;
            pos++;
        }
    }
}

void parseBeatmapsArrayStars(const std::string& s, size_t& pos, float& minS, float& maxS) {
    skipJsonWs(s, pos);
    if (pos >= s.size() || s[pos] != '[') {
        skipJsonValue(s, pos);
        return;
    }
    pos++;
    while (pos < s.size()) {
        skipJsonWs(s, pos);
        if (pos >= s.size() || s[pos] == ']') {
            if (pos < s.size()) pos++;
            break;
        }
        if (s[pos] == '{') {
            pos++;
            while (pos < s.size()) {
                skipJsonWs(s, pos);
                if (pos >= s.size() || s[pos] == '}') {
                    if (pos < s.size()) pos++;
                    break;
                }
                std::string k;
                if (!parseJsonString(s, pos, k)) break;
                skipJsonWs(s, pos);
                if (pos < s.size() && s[pos] == ':') pos++;
                if (k == "difficulty_rating" || k == "star") {
                    double v = 0.0;
                    if (parseJsonNumber(s, pos, v) && v > 0.0) {
                        float fv = static_cast<float>(v);
                        if (minS <= 0.0f || fv < minS) minS = fv;
                        if (fv > maxS) maxS = fv;
                    } else {
                        skipJsonValue(s, pos);
                    }
                } else {
                    skipJsonValue(s, pos);
                }
                skipJsonWs(s, pos);
                if (pos < s.size() && s[pos] == ',') pos++;
            }
        } else {
            skipJsonValue(s, pos);
        }
        skipJsonWs(s, pos);
        if (pos < s.size() && s[pos] == ',') pos++;
    }
}

bool parseBeatmapSetObject(const std::string& s, size_t& pos, OnlineBeatmapResult& out) {
    skipJsonWs(s, pos);
    if (pos >= s.size() || s[pos] != '{') return false;
    pos++;
    out = OnlineBeatmapResult();
    while (pos < s.size()) {
        skipJsonWs(s, pos);
        if (pos >= s.size() || s[pos] == '}') {
            if (pos < s.size()) pos++;
            break;
        }
        std::string key;
        if (!parseJsonString(s, pos, key)) break;
        skipJsonWs(s, pos);
        if (pos < s.size() && s[pos] == ':') pos++;
        skipJsonWs(s, pos);

        if (key == "id" || key == "sid" || key == "beatmapset_id") {
            double v = 0.0;
            if (parseJsonNumber(s, pos, v) && v > 0.0) {
                out.setId = static_cast<uint32_t>(v);
            } else {
                skipJsonValue(s, pos);
            }
        } else if (key == "title" || (key == "titleU" && out.title.empty())) {
            std::string v;
            if (parseJsonString(s, pos, v)) out.title = v;
            else skipJsonValue(s, pos);
        } else if (key == "artist" || (key == "artistU" && out.artist.empty())) {
            std::string v;
            if (parseJsonString(s, pos, v)) out.artist = v;
            else skipJsonValue(s, pos);
        } else if (key == "creator") {
            std::string v;
            if (parseJsonString(s, pos, v)) out.creator = v;
            else skipJsonValue(s, pos);
        } else if (key == "bpm") {
            double v = 0.0;
            if (parseJsonNumber(s, pos, v) && v > 0.0) out.bpm = static_cast<float>(v);
            else skipJsonValue(s, pos);
        } else if (key == "status" || key == "approved") {
            if (pos < s.size() && s[pos] == '"') {
                std::string st;
                if (parseJsonString(s, pos, st)) {
                    st = toLowerAscii(st);
                    if (st == "ranked" || st == "approved") out.status = 1;
                    else if (st == "loved") out.status = 4;
                    else if (st == "graveyard") out.status = -2;
                    else out.status = 0;
                }
            } else {
                double v = 0.0;
                if (parseJsonNumber(s, pos, v)) out.status = static_cast<int>(v);
                else skipJsonValue(s, pos);
            }
        } else if (key == "beatmaps" || key == "bid_data") {
            parseBeatmapsArrayStars(s, pos, out.minStars, out.maxStars);
        } else {
            skipJsonValue(s, pos);
        }

        skipJsonWs(s, pos);
        if (pos < s.size() && s[pos] == ',') pos++;
    }
    if (out.setId == 0) return false;
    if (out.title.empty()) out.title = "Beatmap #" + std::to_string(out.setId);
    if (out.artist.empty()) out.artist = "Unknown";
    return true;
}

OnlineBeatmapResult makeCatalogItem(uint32_t id, const char* title, const char* artist, const char* creator, float bpm = 0.0f) {
    OnlineBeatmapResult r;
    r.setId = id;
    r.title = title;
    r.artist = artist;
    r.creator = creator;
    r.bpm = bpm;
    r.status = 1;
    return r;
}

} // namespace

std::vector<OnlineBeatmapResult> getCuratedCatalog(const std::string& categoryId) {
    std::string cat = toLowerAscii(categoryId);
    std::vector<OnlineBeatmapResult> list;

    if (cat == "anime") {
        list.push_back(makeCatalogItem(826106,  "Fiction", "sumika", "Sotarks"));
        list.push_back(makeCatalogItem(1361589, "Kaibutsu (TV Size)", "YOASOBI", "Monstrata"));
        list.push_back(makeCatalogItem(961450,  "Gurenge (TV Size)", "LiSA", "Sotarks"));
        list.push_back(makeCatalogItem(1876402, "KICK BACK (TV Size)", "Kenshi Yonezu", "Kuki"));
        list.push_back(makeCatalogItem(236292,  "Silhouette", "KANA-BOON", "Kagetsu"));
        list.push_back(makeCatalogItem(593721,  "Shinzou wo Sasageyo! [TV Size]", "Linked Horizon", "Monstrata"));
    } else if (cat == "jrock") {
        list.push_back(makeCatalogItem(372851,  "Kyouran Hey Kids!!", "THE ORAL CIGARETTES", "monstrata"));
        list.push_back(makeCatalogItem(8168,    "Haruka Kanata", "ASIAN KUNG-FU GENERATION", "Dark_Aaron"));
        list.push_back(makeCatalogItem(595701,  "Baton Road", "KANA-BOON", "Sotarks"));
        list.push_back(makeCatalogItem(10609,   "Kanzen Kankaku Dreamer", "ONE OK ROCK", "val0108"));
        list.push_back(makeCatalogItem(1679093, "The Rumbling (TV Size)", "SiM", "Sotarks"));
        list.push_back(makeCatalogItem(1108263, "Black Catcher (TV Size)", "Vickeblanka", "Sotarks"));
    } else if (cat == "vocaloid") {
        list.push_back(makeCatalogItem(3860,    "Melt", "supercell", "Stepping_On_Legos"));
        list.push_back(makeCatalogItem(43701,   "Senbonzakura", "KurousaP feat. Hatsune Miku", "pkk"));
        list.push_back(makeCatalogItem(4867,    "World is Mine", "supercell", "ryuu"));
        list.push_back(makeCatalogItem(8404,    "The Disappearance of Hatsune Miku", "cosMo@BousouP", "DJPop"));
        list.push_back(makeCatalogItem(48259,   "Six Trillion Years and Overnight Story", "kemu", "Natsu"));
        list.push_back(makeCatalogItem(212588,  "Hibikase", "REOL", "Linada"));
    } else if (cat == "game") {
        list.push_back(makeCatalogItem(17500,   "Bad Apple!! feat. nomico", "Alstroemeria Records", "Ephemeral"));
        list.push_back(makeCatalogItem(9338,    "Tear Rain", "cYsmix", "jonathanlfj"));
        list.push_back(makeCatalogItem(24391,   "Chiisana Koi no Uta", "MONGOL800", "kors k"));
        list.push_back(makeCatalogItem(163112,  "My Love", "Kuba Oms", "Wamt"));
    } else if (cat == "tvsize") {
        list.push_back(makeCatalogItem(598717,  "Hitorigoto -TV MIX-", "ClariS", "Doormat"));
        list.push_back(makeCatalogItem(1361589, "Kaibutsu (TV Size)", "YOASOBI", "Monstrata"));
        list.push_back(makeCatalogItem(961450,  "Gurenge (TV Size)", "LiSA", "Sotarks"));
        list.push_back(makeCatalogItem(1876402, "KICK BACK (TV Size)", "Kenshi Yonezu", "Kuki"));
    } else {
        list.push_back(makeCatalogItem(17500,   "Bad Apple!! feat. nomico", "Alstroemeria Records", "Ephemeral"));
        list.push_back(makeCatalogItem(320118,  "No title", "Reol", "VINXIS"));
        list.push_back(makeCatalogItem(598717,  "Hitorigoto -TV MIX-", "ClariS", "Doormat"));
        list.push_back(makeCatalogItem(9338,    "Tear Rain", "cYsmix", "jonathanlfj"));
        list.push_back(makeCatalogItem(163112,  "My Love", "Kuba Oms", "Wamt"));
        list.push_back(makeCatalogItem(351630,  "Renai Circulation", "Kana Hanazawa", "allergy"));
    }

    return list;
}

std::vector<OnlineBeatmapResult> parseSearchResponseJson(const std::string& json) {
    std::vector<OnlineBeatmapResult> out;
    size_t pos = 0;
    skipJsonWs(json, pos);
    if (pos >= json.size()) return out;

    auto parseArrayAt = [&](size_t& p) {
        skipJsonWs(json, p);
        if (p >= json.size() || json[p] != '[') return;
        p++;
        while (p < json.size() && out.size() < 24) {
            skipJsonWs(json, p);
            if (p >= json.size() || json[p] == ']') break;
            if (json[p] == '{') {
                OnlineBeatmapResult item;
                if (parseBeatmapSetObject(json, p, item)) {
                    out.push_back(item);
                }
            } else {
                skipJsonValue(json, p);
            }
            skipJsonWs(json, p);
            if (p < json.size() && json[p] == ',') p++;
        }
    };

    if (json[pos] == '[') {
        parseArrayAt(pos);
        return out;
    }

    if (json[pos] == '{') {
        pos++;
        while (pos < json.size()) {
            skipJsonWs(json, pos);
            if (pos >= json.size() || json[pos] == '}') break;
            std::string key;
            if (!parseJsonString(json, pos, key)) break;
            skipJsonWs(json, pos);
            if (pos < json.size() && json[pos] == ':') pos++;
            skipJsonWs(json, pos);
            if ((key == "beatmapsets" || key == "data") && pos < json.size() && json[pos] == '[') {
                parseArrayAt(pos);
                if (!out.empty()) break;
            } else {
                skipJsonValue(json, pos);
            }
            skipJsonWs(json, pos);
            if (pos < json.size() && json[pos] == ',') pos++;
        }
    }

    return out;
}

std::string buildSetFolderName(uint32_t setId, const std::string& artist, const std::string& title) {
    std::string a = sanitizeFolderPart(artist, 20);
    std::string t = sanitizeFolderPart(title, 28);
    if (!a.empty() && !t.empty()) {
        return std::to_string(setId) + " " + a + " - " + t;
    }
    if (!t.empty()) {
        return std::to_string(setId) + " " + t;
    }
    return std::to_string(setId);
}

} // namespace DirectDownloader

#ifdef __3DS__

namespace {

static const u64 kHttpTimeoutNs = 15ULL * 1000000000ULL;

bool isValidSongDir(const std::string& folderPath) {
    DIR* d = opendir(folderPath.c_str());
    if (!d) return false;
    bool foundOsu = false;
    struct dirent* e;
    while ((e = readdir(d)) != nullptr) {
        std::string name = e->d_name;
        if (name.size() > 4) {
            std::string ext = name.substr(name.size() - 4);
            for (size_t i = 0; i < ext.size(); ++i) {
                if (ext[i] >= 'A' && ext[i] <= 'Z') ext[i] = static_cast<char>(ext[i] - 'A' + 'a');
            }
            if (ext == ".osu") {
                foundOsu = true;
                break;
            }
        }
    }
    closedir(d);
    return foundOsu;
}

void scanInstalledSetIdsInDir(const char* songsRoot, std::vector<uint32_t>& outIds) {
    DIR* d = opendir(songsRoot);
    if (!d) return;
    struct dirent* e;
    while ((e = readdir(d)) != nullptr) {
        if (e->d_name[0] == '.') continue;
        const char* p = e->d_name;
        uint32_t id = 0;
        bool anyDigit = false;
        while (*p >= '0' && *p <= '9') {
            if (id > 429496720u) { anyDigit = false; break; }
            id = id * 10u + static_cast<uint32_t>(*p - '0');
            anyDigit = true;
            p++;
        }
        if (anyDigit && id > 0 && (*p == '\0' || *p == ' ' || *p == '_' || *p == '-')) {
            std::string full = std::string(songsRoot) + e->d_name;
            if (isValidSongDir(full)) {
                outIds.push_back(id);
            }
        }
    }
    closedir(d);
}

bool safeCancelAndClose(httpcContext& ctx, bool& contextOpen, bool cancelFirst) {
    if (!contextOpen) return true;
    if (cancelFirst) {
        httpcCancelConnection(&ctx);
    }
    httpcCloseContext(&ctx);
    contextOpen = false;
    return true;
}

} // namespace

DirectDownloadManager::DirectDownloadManager() {
    LightLock_Init(&m_lock);
}

DirectDownloadManager::~DirectDownloadManager() {
    shutdown();
}

void DirectDownloadManager::init(bool isNew3DS) {
    m_isNew3DS = isNew3DS;
    if (!m_initialized) {
        m_initialized = true;
        loadCategory("popular");
    }
}

void DirectDownloadManager::shutdown() {
    m_cancelRequested = true;
    if (m_workerThread) {
        threadJoin(m_workerThread, U64_MAX);
        threadFree(m_workerThread);
        m_workerThread = nullptr;
    }
    m_workerRunning = false;
}

void DirectDownloadManager::cancel() {
    m_cancelRequested = true;
}

void DirectDownloadManager::joinFinishedWorker() {
    if (m_workerThread && !m_workerRunning) {
        threadJoin(m_workerThread, U64_MAX);
        threadFree(m_workerThread);
        m_workerThread = nullptr;
    }
}

void DirectDownloadManager::pollWorker() {
    joinFinishedWorker();
}

DirectDlState DirectDownloadManager::getState() {
    LightLock_Lock(&m_lock);
    DirectDlState st = m_state;
    LightLock_Unlock(&m_lock);
    return st;
}

void DirectDownloadManager::setStateAndStatus(DirectDlState st, const std::string& status, const std::string& err) {
    LightLock_Lock(&m_lock);
    m_state = st;
    m_statusMsg = status;
    m_errorMsg = err;
    LightLock_Unlock(&m_lock);
}

void DirectDownloadManager::updateProgress(float ratio, uint32_t recv, uint32_t total, float speedKbps, const std::string& mirror) {
    LightLock_Lock(&m_lock);
    m_progress = ratio;
    m_bytesReceived = recv;
    m_totalBytes = total;
    m_speedKbps = speedKbps;
    if (!mirror.empty()) m_activeMirror = mirror;
    LightLock_Unlock(&m_lock);
}

bool DirectDownloadManager::isSetInstalledOnSd(uint32_t setId) {
    if (setId == 0) return false;
    std::vector<uint32_t> ids;
    scanInstalledSetIdsInDir("sdmc:/3ds/circl3ds/songs/", ids);
    scanInstalledSetIdsInDir("sdmc:/circl3ds/songs/", ids);
    return std::find(ids.begin(), ids.end(), setId) != ids.end();
}

void DirectDownloadManager::refreshInstalledFlags() {
    std::vector<uint32_t> ids;
    scanInstalledSetIdsInDir("sdmc:/3ds/circl3ds/songs/", ids);
    scanInstalledSetIdsInDir("sdmc:/circl3ds/songs/", ids);
    std::sort(ids.begin(), ids.end());

    LightLock_Lock(&m_lock);
    for (size_t i = 0; i < m_results.size(); ++i) {
        m_results[i].installed = std::binary_search(ids.begin(), ids.end(), m_results[i].setId);
    }
    LightLock_Unlock(&m_lock);
}

void DirectDownloadManager::loadCategory(const std::string& categoryId) {
    activeCategory = categoryId;
    lastQuery.clear();
    std::vector<DirectDownloader::OnlineBeatmapResult> cat = DirectDownloader::getCuratedCatalog(categoryId);

    std::vector<uint32_t> ids;
    scanInstalledSetIdsInDir("sdmc:/3ds/circl3ds/songs/", ids);
    scanInstalledSetIdsInDir("sdmc:/circl3ds/songs/", ids);
    std::sort(ids.begin(), ids.end());
    for (size_t i = 0; i < cat.size(); ++i) {
        cat[i].installed = std::binary_search(ids.begin(), ids.end(), cat[i].setId);
    }

    LightLock_Lock(&m_lock);
    m_results = cat;
    m_usingFallbackCatalog = true;
    if (!m_workerRunning) {
        m_state = DDL_IDLE;
        m_errorMsg.clear();
        m_statusMsg.clear();
    }
    LightLock_Unlock(&m_lock);
}

DirectDlSnapshot DirectDownloadManager::getSnapshot() {
    LightLock_Lock(&m_lock);
    DirectDlSnapshot snap;
    snap.state = m_state;
    snap.progress = m_progress;
    snap.bytesReceived = m_bytesReceived;
    snap.totalBytes = m_totalBytes;
    snap.speedKbps = m_speedKbps;
    snap.activeSetId = m_activeSetId;
    snap.activeTitle = m_activeTitle;
    snap.activeMirror = m_activeMirror;
    snap.statusMsg = m_statusMsg;
    snap.errorMsg = m_errorMsg;
    snap.results = m_results;
    snap.usingFallbackCatalog = m_usingFallbackCatalog;
    LightLock_Unlock(&m_lock);
    return snap;
}

bool DirectDownloadManager::takePendingImport(std::string& outFolder, uint32_t& outSetId) {
    LightLock_Lock(&m_lock);
    if (!m_needsSongImport) {
        LightLock_Unlock(&m_lock);
        return false;
    }
    outFolder = m_lastExtractedFolder;
    outSetId = m_lastInstalledSetId;
    m_needsSongImport = false;
    m_lastExtractedFolder.clear();
    m_lastInstalledSetId = 0;
    LightLock_Unlock(&m_lock);
    return true;
}

void DirectDownloadManager::spawnWorker() {
    s32 mainPrio = 0x30;
    svcGetThreadPriority(&mainPrio, CUR_THREAD_HANDLE);
    s32 workerPrio = (mainPrio > 0x18) ? (mainPrio - 1) : mainPrio;

    m_workerRunning = true;
    if (m_isNew3DS) {
        m_workerThread = threadCreate(workerEntry, this, 64 * 1024, workerPrio, 1, false);
    }
    if (!m_workerThread) {
        m_workerThread = threadCreate(workerEntry, this, 64 * 1024, workerPrio, -2, false);
    }
    if (!m_workerThread) {
        m_workerRunning = false;
        setStateAndStatus(DDL_FAILED, LOC(STR_DIRECT_MIRROR_ERR), LOC(STR_DIRECT_WIFI_FALLBACK));
    }
}

bool DirectDownloadManager::startSearch(const std::string& query, int mode) {
    if (m_workerRunning) return false;
    joinFinishedWorker();

    if (osGetWifiStrength() == 0) {
        setStateAndStatus(DDL_FAILED, LOC(STR_DIRECT_NO_WIFI), LOC(STR_DIRECT_NO_WIFI));
        return false;
    }

    lastQuery = query;
    m_cancelRequested = false;
    m_jobType = JOB_SEARCH;
    m_jobQuery = query;
    m_jobMode = mode;

    LightLock_Lock(&m_lock);
    m_state = DDL_SEARCHING;
    m_statusMsg = LOC(STR_DIRECT_SEARCH);
    m_errorMsg.clear();
    m_activeMirror.clear();
    LightLock_Unlock(&m_lock);

    spawnWorker();
    return m_workerRunning;
}

bool DirectDownloadManager::startDownload(uint32_t setId, const std::string& artist, const std::string& title) {
    if (m_workerRunning) return false;
    joinFinishedWorker();

    if (setId == 0) {
        setStateAndStatus(DDL_FAILED, LOC(STR_DIRECT_INVALID_ID), LOC(STR_DIRECT_INVALID_ID));
        return false;
    }
    if (osGetWifiStrength() == 0) {
        setStateAndStatus(DDL_FAILED, LOC(STR_DIRECT_NO_WIFI), LOC(STR_DIRECT_NO_WIFI));
        return false;
    }

    m_cancelRequested = false;
    m_jobType = JOB_DOWNLOAD;
    m_jobSetId = setId;
    m_jobArtist = artist;
    m_jobTitle = title.empty() ? ("Set #" + std::to_string(setId)) : title;

    LightLock_Lock(&m_lock);
    m_state = DDL_DOWNLOADING;
    m_progress = 0.0f;
    m_bytesReceived = 0;
    m_totalBytes = 0;
    m_speedKbps = 0.0f;
    m_activeSetId = setId;
    m_activeTitle = m_jobTitle;
    m_activeMirror.clear();
    m_statusMsg = LOC(STR_DIRECT_DOWNLOADING);
    m_errorMsg.clear();
    LightLock_Unlock(&m_lock);

    spawnWorker();
    return m_workerRunning;
}

void DirectDownloadManager::workerEntry(void* arg) {
    DirectDownloadManager* self = static_cast<DirectDownloadManager*>(arg);
    if (self->m_jobType == JOB_SEARCH) {
        self->runSearchJob();
    } else if (self->m_jobType == JOB_DOWNLOAD) {
        self->runDownloadJob();
    }
    self->m_workerRunning = false;
}

bool DirectDownloadManager::openHttpGet(const std::string& startUrl,
                                        httpcContext& ctx,
                                        bool& contextOpen,
                                        uint32_t& outStatus,
                                        uint32_t& outContentSize,
                                        volatile bool* cancelFlag,
                                        std::string& outErr) {
    contextOpen = false;
    outStatus = 0;
    outContentSize = 0;
    std::string currentUrl = startUrl;
    std::vector<char> locBuf(2048, '\0');

    for (int redir = 0; redir < 6; ++redir) {
        if (cancelFlag && *cancelFlag) {
            outErr = LOC(STR_DIRECT_CANCELLED);
            return false;
        }
        Result res = httpcOpenContext(&ctx, HTTPC_METHOD_GET, currentUrl.c_str(), 1);
        if (R_FAILED(res)) {
            outErr = LOC(STR_DIRECT_MIRROR_ERR);
            return false;
        }
        contextOpen = true;

        httpcSetSSLOpt(&ctx, SSLCOPT_DisableVerify);
        httpcSetKeepAlive(&ctx, HTTPC_KEEPALIVE_DISABLED);
        httpcAddRequestHeaderField(&ctx, "User-Agent", "Circl3DS/4.2 (Nintendo 3DS)");
        httpcAddRequestHeaderField(&ctx, "Accept", "*/*");

        res = httpcBeginRequest(&ctx);
        if (R_FAILED(res)) {
            safeCancelAndClose(ctx, contextOpen, true);
            outErr = LOC(STR_DIRECT_MIRROR_ERR);
            return false;
        }

        u32 statusCode = 0;
        res = httpcGetResponseStatusCodeTimeout(&ctx, &statusCode, kHttpTimeoutNs);
        if (R_FAILED(res)) {
            safeCancelAndClose(ctx, contextOpen, true);
            outErr = LOC(STR_DIRECT_MIRROR_ERR);
            return false;
        }

        if ((statusCode >= 301 && statusCode <= 303) || statusCode == 307 || statusCode == 308) {
            std::memset(locBuf.data(), 0, locBuf.size());
            Result hRes = httpcGetResponseHeader(&ctx, "Location", locBuf.data(), static_cast<u32>(locBuf.size() - 1));
            safeCancelAndClose(ctx, contextOpen, true);
            if (R_SUCCEEDED(hRes) && locBuf[0] != '\0') {
                currentUrl = DirectDownloader::resolveRedirectUrl(currentUrl, locBuf.data());
                if (!currentUrl.empty()) continue;
            }
            outErr = LOC(STR_DIRECT_MIRROR_ERR);
            return false;
        }

        outStatus = statusCode;
        if (statusCode != 200) {
            safeCancelAndClose(ctx, contextOpen, true);
            char errBuf[96];
            std::snprintf(errBuf, sizeof(errBuf), LOC(STR_DIRECT_HTTP_ERR), static_cast<unsigned long>(statusCode));
            outErr = errBuf;
            return false;
        }

        u32 contentSize = 0;
        httpcGetDownloadSizeState(&ctx, nullptr, &contentSize);
        outContentSize = contentSize;
        return true;
    }

    safeCancelAndClose(ctx, contextOpen, true);
    outErr = LOC(STR_DIRECT_MIRROR_ERR);
    return false;
}

bool DirectDownloadManager::fetchJsonFromUrl(const std::string& url, std::string& outBody, std::string& outErr) {
    outBody.clear();
    httpcContext ctx;
    bool contextOpen = false;
    uint32_t status = 0;
    uint32_t contentSize = 0;

    if (!openHttpGet(url, ctx, contextOpen, status, contentSize, &m_cancelRequested, outErr)) {
        return false;
    }

    std::vector<u8> buf(16384);
    u32 prevDl = 0;
    u32 curDl = 0;
    u32 totalSize = 0;
    const size_t kMaxJsonBytes = 512 * 1024;
    bool cancelled = false;
    bool failed = false;

    while (true) {
        if (m_cancelRequested) {
            cancelled = true;
            break;
        }
        Result res = httpcReceiveDataTimeout(&ctx, buf.data(), static_cast<u32>(buf.size()), kHttpTimeoutNs);
        httpcGetDownloadSizeState(&ctx, &curDl, &totalSize);
        u32 delta = (curDl >= prevDl) ? (curDl - prevDl) : 0;
        if (delta > 0) {
            if (delta > buf.size()) delta = static_cast<u32>(buf.size());
            if (outBody.size() + delta <= kMaxJsonBytes) {
                outBody.append(reinterpret_cast<const char*>(buf.data()), delta);
            } else {
                break;
            }
            prevDl = curDl;
        }
        if (res == static_cast<Result>(HTTPC_RESULTCODE_DOWNLOADPENDING)) {
            continue;
        }
        if (R_FAILED(res)) {
            failed = true;
            break;
        }
        break;
    }

    safeCancelAndClose(ctx, contextOpen, cancelled || failed);
    if (cancelled) {
        outErr = LOC(STR_DIRECT_CANCELLED);
        return false;
    }
    if (failed || outBody.empty()) {
        outErr = LOC(STR_DIRECT_MIRROR_ERR);
        return false;
    }
    return true;
}

bool DirectDownloadManager::downloadFromMirror(const std::string& url,
                                               const std::string& mirrorLabel,
                                               const std::string& outOszPath,
                                               std::string& outErr) {
    httpcContext ctx;
    bool contextOpen = false;
    uint32_t status = 0;
    uint32_t contentSize = 0;

    updateProgress(0.0f, 0, 0, 0.0f, mirrorLabel);
    if (!openHttpGet(url, ctx, contextOpen, status, contentSize, &m_cancelRequested, outErr)) {
        return false;
    }

    FILE* fp = std::fopen(outOszPath.c_str(), "wb");
    if (!fp) {
        safeCancelAndClose(ctx, contextOpen, true);
        outErr = LOC(STR_DIRECT_SD_ERR);
        return false;
    }

    std::vector<u8> buf(32768);
    u32 prevDl = 0;
    u32 curDl = 0;
    u32 reportedTotal = contentSize;
    u32 totalWritten = 0;
    u64 startTick = osGetTime();
    u8 magicBytes[2] = {0, 0};
    int magicCount = 0;
    bool badMagic = false;
    bool writeErr = false;
    bool cancelled = false;
    bool netErr = false;

    while (true) {
        if (m_cancelRequested) {
            cancelled = true;
            break;
        }

        Result res = httpcReceiveDataTimeout(&ctx, buf.data(), static_cast<u32>(buf.size()), kHttpTimeoutNs);
        httpcGetDownloadSizeState(&ctx, &curDl, &reportedTotal);
        u32 delta = (curDl >= prevDl) ? (curDl - prevDl) : 0;
        if (delta > 0) {
            if (delta > buf.size()) delta = static_cast<u32>(buf.size());
            if (magicCount < 2) {
                for (u32 mi = 0; mi < delta && magicCount < 2; ++mi) {
                    magicBytes[magicCount++] = buf[mi];
                }
                if (magicCount == 2 && (magicBytes[0] != 0x50 || magicBytes[1] != 0x4B)) {
                    badMagic = true;
                    break;
                }
            }
            size_t wr = std::fwrite(buf.data(), 1, delta, fp);
            if (wr != delta) {
                writeErr = true;
                break;
            }
            totalWritten += delta;
            prevDl = curDl;

            u64 elapsedMs = osGetTime() - startTick;
            float speedKbps = (elapsedMs > 50) ? (static_cast<float>(totalWritten) / static_cast<float>(elapsedMs)) : 0.0f;
            float ratio = (reportedTotal > 0) ? std::min(1.0f, static_cast<float>(totalWritten) / static_cast<float>(reportedTotal)) : 0.0f;
            updateProgress(ratio, totalWritten, reportedTotal, speedKbps, mirrorLabel);
        }

        if (res == static_cast<Result>(HTTPC_RESULTCODE_DOWNLOADPENDING)) {
            continue;
        }
        if (R_FAILED(res)) {
            netErr = true;
            break;
        }
        break;
    }

    std::fclose(fp);
    bool needCancel = cancelled || badMagic || writeErr || netErr;
    safeCancelAndClose(ctx, contextOpen, needCancel);

    if (cancelled) {
        std::remove(outOszPath.c_str());
        outErr = LOC(STR_DIRECT_CANCELLED);
        return false;
    }
    if (writeErr) {
        std::remove(outOszPath.c_str());
        outErr = LOC(STR_DIRECT_SD_ERR);
        return false;
    }
    if (badMagic || netErr || totalWritten < 1024 || (reportedTotal > 0 && totalWritten < reportedTotal)) {
        std::remove(outOszPath.c_str());
        outErr = (badMagic || totalWritten < 1024) ? LOC(STR_DIRECT_EMPTY_ERR) : LOC(STR_DIRECT_MIRROR_ERR);
        return false;
    }

    updateProgress(1.0f, totalWritten, (reportedTotal > 0 ? reportedTotal : totalWritten), 0.0f, mirrorLabel);
    return true;
}

void DirectDownloadManager::runSearchJob() {
    Result httpRes = httpcInit(0);
    if (R_FAILED(httpRes)) {
        setStateAndStatus(DDL_FAILED, LOC(STR_DIRECT_MIRROR_ERR), LOC(STR_DIRECT_WIFI_FALLBACK));
        return;
    }

    std::string encQ = DirectDownloader::urlEncode(m_jobQuery);
    int mode = std::max(0, std::min(3, m_jobMode));

    struct SearchMirror {
        const char* label;
        std::string url;
    };
    std::vector<SearchMirror> mirrors;
    mirrors.push_back({"osu.direct", "https://osu.direct/api/v2/search?mode=" + std::to_string(mode) + "&amount=20&query=" + encQ});
    mirrors.push_back({"catboy.best", "https://catboy.best/api/v2/search?mode=" + std::to_string(mode) + "&limit=20&q=" + encQ});
    mirrors.push_back({"sayobot", "https://api.sayobot.cn/beatmaplist?0=20&1=0&2=4&3=" + encQ + "&5=1"});
    mirrors.push_back({"nerinyan", "https://api.nerinyan.moe/search?q=" + encQ + "&ps=20"});

    std::vector<DirectDownloader::OnlineBeatmapResult> parsed;
    std::string lastErr;
    bool gotResults = false;

    for (size_t i = 0; i < mirrors.size(); ++i) {
        if (m_cancelRequested) break;
        LightLock_Lock(&m_lock);
        m_activeMirror = mirrors[i].label;
        m_statusMsg = std::string(LOC(STR_DIRECT_SEARCH)) + " (" + mirrors[i].label + ")";
        LightLock_Unlock(&m_lock);

        std::string body;
        if (fetchJsonFromUrl(mirrors[i].url, body, lastErr)) {
            parsed = DirectDownloader::parseSearchResponseJson(body);
            if (!parsed.empty()) {
                gotResults = true;
                break;
            }
        }
    }

    httpcExit();

    if (m_cancelRequested) {
        setStateAndStatus(DDL_CANCELLED, LOC(STR_DIRECT_CANCELLED));
        return;
    }

    if (gotResults) {
        std::vector<uint32_t> ids;
        scanInstalledSetIdsInDir("sdmc:/3ds/circl3ds/songs/", ids);
        scanInstalledSetIdsInDir("sdmc:/circl3ds/songs/", ids);
        std::sort(ids.begin(), ids.end());
        for (size_t i = 0; i < parsed.size(); ++i) {
            parsed[i].installed = std::binary_search(ids.begin(), ids.end(), parsed[i].setId);
        }

        LightLock_Lock(&m_lock);
        m_results = parsed;
        m_usingFallbackCatalog = false;
        m_state = DDL_IDLE;
        m_statusMsg.clear();
        m_errorMsg.clear();
        LightLock_Unlock(&m_lock);
    } else {
        // Fallback: keep curated catalog available and report mirror hint
        setStateAndStatus(DDL_FAILED, LOC(STR_DIRECT_MIRROR_ERR), LOC(STR_DIRECT_WIFI_FALLBACK));
    }
}

void DirectDownloadManager::runDownloadJob() {
    Result httpRes = httpcInit(0);
    if (R_FAILED(httpRes)) {
        setStateAndStatus(DDL_FAILED, LOC(STR_DIRECT_MIRROR_ERR), LOC(STR_DIRECT_WIFI_FALLBACK));
        return;
    }

    OszExtractor::ensureDirectoryRecursive("sdmc:/3ds/circl3ds/songs");
    std::string idStr = std::to_string(m_jobSetId);
    std::string outOszPath = "sdmc:/3ds/circl3ds/songs/" + idStr + "_direct.osz";

    struct DlMirror {
        const char* label;
        std::string url;
    };
    std::vector<DlMirror> mirrors;
    mirrors.push_back({"catboy.best", "https://catboy.best/d/" + idStr + "n"});
    mirrors.push_back({"sayobot (HTTPS)", "https://txy1.sayobot.cn/beatmaps/download/novideo/" + idStr});
    mirrors.push_back({"sayobot (HTTP)", "http://txy1.sayobot.cn/beatmaps/download/novideo/" + idStr});
    mirrors.push_back({"dl.sayobot.cn", "https://dl.sayobot.cn/beatmaps/download/novideo/" + idStr});
    mirrors.push_back({"nerinyan.moe", "https://api.nerinyan.moe/d/" + idStr + "?noVideo=1"});
    mirrors.push_back({"osu.direct", "https://osu.direct/api/d/" + idStr + "?noVideo=1"});

    bool downloaded = false;
    std::string lastErr;

    for (size_t i = 0; i < mirrors.size(); ++i) {
        if (m_cancelRequested) {
            lastErr = LOC(STR_DIRECT_CANCELLED);
            break;
        }
        LightLock_Lock(&m_lock);
        m_statusMsg = std::string(LOC(STR_DIRECT_DOWNLOADING)) + " (" + mirrors[i].label + ")";
        m_activeMirror = mirrors[i].label;
        LightLock_Unlock(&m_lock);

        if (downloadFromMirror(mirrors[i].url, mirrors[i].label, outOszPath, lastErr)) {
            downloaded = true;
            break;
        }
    }

    httpcExit();

    if (m_cancelRequested) {
        std::remove(outOszPath.c_str());
        setStateAndStatus(DDL_CANCELLED, LOC(STR_DIRECT_CANCELLED));
        return;
    }

    if (!downloaded) {
        std::remove(outOszPath.c_str());
        setStateAndStatus(DDL_FAILED, lastErr.empty() ? LOC(STR_DIRECT_MIRROR_ERR) : lastErr, LOC(STR_DIRECT_WIFI_FALLBACK));
        return;
    }

    setStateAndStatus(DDL_EXTRACTING, LOC(STR_DIRECT_EXTRACTING));

    std::string folderName = DirectDownloader::buildSetFolderName(m_jobSetId, m_jobArtist, m_jobTitle);
    std::string destFolder = "sdmc:/3ds/circl3ds/songs/" + folderName;
    OszExtractor::ensureDirectoryRecursive(destFolder);

    bool ok = OszExtractor::extractOszFile(outOszPath, destFolder);
    std::remove(outOszPath.c_str());

    if (!ok) {
        setStateAndStatus(DDL_FAILED, LOC(STR_DIRECT_EXTRACT_ERR), LOC(STR_DIRECT_EXTRACT_ERR));
        return;
    }

    char succBuf[64];
    std::snprintf(succBuf, sizeof(succBuf), LOC(STR_DIRECT_SUCCESS_FMT), static_cast<unsigned long>(m_jobSetId));

    LightLock_Lock(&m_lock);
    m_state = DDL_COMPLETE;
    m_statusMsg = succBuf;
    m_errorMsg.clear();
    m_progress = 1.0f;
    m_needsSongImport = true;
    m_lastExtractedFolder = destFolder;
    m_lastInstalledSetId = m_jobSetId;
    anySongInstalledThisSession = true;
    for (size_t i = 0; i < m_results.size(); ++i) {
        if (m_results[i].setId == m_jobSetId) {
            m_results[i].installed = true;
        }
    }
    LightLock_Unlock(&m_lock);
}

#endif // __3DS__
