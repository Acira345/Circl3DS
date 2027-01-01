#pragma once
#include <cstdint>
#include <cstddef>
#include <string>
#include <vector>
#include <functional>

#ifdef __3DS__
#include <3ds.h>
#include "OszExtractor.hpp"
#include "../i18n/Localization.hpp"
#endif

namespace DirectDownloader {

struct OnlineBeatmapResult {
    uint32_t setId = 0;
    std::string title;
    std::string artist;
    std::string creator;
    float minStars = 0.0f;
    float maxStars = 0.0f;
    float bpm = 0.0f;
    int status = 1;
    bool installed = false;
};

// Parses a beatmapset ID from osu! URLs, mirror download URLs, or numeric text.
inline uint32_t parseSetId(const std::string& input) {
    if (input.empty()) return 0;

    auto extractDigitsAt = [&](size_t pos) -> uint32_t {
        uint32_t id = 0;
        bool any = false;
        while (pos < input.size() && input[pos] >= '0' && input[pos] <= '9') {
            uint32_t d = static_cast<uint32_t>(input[pos] - '0');
            if (id > 429496720u) return 0;
            id = id * 10u + d;
            any = true;
            pos++;
        }
        return any ? id : 0;
    };

    const char* prefixes[] = {
        "/beatmapsets/",
        "/beatmaps/",
        "/api/d/",
        "/novideo/",
        "/full/",
        "/s/",
        "/d/"
    };
    for (size_t i = 0; i < sizeof(prefixes) / sizeof(prefixes[0]); ++i) {
        size_t pos = input.find(prefixes[i]);
        if (pos != std::string::npos) {
            size_t len = 0;
            while (prefixes[i][len] != '\0') len++;
            uint32_t id = extractDigitsAt(pos + len);
            if (id > 0) return id;
        }
    }

    // Pure numeric input (allow leading/trailing whitespace and optional '#')
    uint32_t id = 0;
    bool any = false;
    bool seenDigit = false;
    for (size_t i = 0; i < input.size(); ++i) {
        char c = input[i];
        if (c >= '0' && c <= '9') {
            if (id > 429496720u) return 0;
            id = id * 10u + static_cast<uint32_t>(c - '0');
            any = true;
            seenDigit = true;
        } else if (c == ' ' || c == '\t' || c == '\r' || c == '\n') {
            if (seenDigit) {
                // Allow trailing whitespace only
                for (size_t j = i; j < input.size(); ++j) {
                    char t = input[j];
                    if (t != ' ' && t != '\t' && t != '\r' && t != '\n') return 0;
                }
                break;
            }
        } else if (c == '#' && !seenDigit) {
            continue;
        } else {
            return 0;
        }
    }
    return any ? id : 0;
}

inline std::string sanitizeFolderPart(const std::string& input, size_t maxLen = 40) {
    std::string out;
    out.reserve(std::min(input.size(), maxLen));
    for (size_t i = 0; i < input.size() && out.size() < maxLen; ++i) {
        unsigned char c = static_cast<unsigned char>(input[i]);
        if (c < 32 || c == '/' || c == '\\' || c == ':' || c == '*' ||
            c == '?' || c == '"' || c == '<' || c == '>' || c == '|') {
            out.push_back('_');
        } else {
            out.push_back(static_cast<char>(c));
        }
    }
    while (!out.empty() && (out.back() == ' ' || out.back() == '.')) {
        out.pop_back();
    }
    size_t start = 0;
    while (start < out.size() && out[start] == ' ') start++;
    if (start > 0) out.erase(0, start);
    return out;
}

inline std::string resolveRedirectUrl(const std::string& currentUrl, const std::string& location) {
    if (location.empty()) return "";
    if (location.find("http://") == 0 || location.find("https://") == 0) {
        return location;
    }
    size_t schemeEnd = currentUrl.find("://");
    if (schemeEnd == std::string::npos) return location;
    size_t hostStart = schemeEnd + 3;
    size_t pathStart = currentUrl.find('/', hostStart);
    std::string origin = (pathStart == std::string::npos) ? currentUrl : currentUrl.substr(0, pathStart);
    if (location[0] == '/') {
        return origin + location;
    }
    size_t lastSlash = currentUrl.rfind('/');
    if (lastSlash != std::string::npos && lastSlash > hostStart) {
        return currentUrl.substr(0, lastSlash + 1) + location;
    }
    return origin + "/" + location;
}

inline std::string urlEncode(const std::string& value) {
    static const char hex[] = "0123456789ABCDEF";
    std::string out;
    out.reserve(value.size() * 2);
    for (size_t i = 0; i < value.size(); ++i) {
        unsigned char c = static_cast<unsigned char>(value[i]);
        if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
            (c >= '0' && c <= '9') || c == '-' || c == '_' || c == '.' || c == '~') {
            out.push_back(static_cast<char>(c));
        } else if (c == ' ') {
            out.push_back('+');
        } else {
            out.push_back('%');
            out.push_back(hex[(c >> 4) & 0xF]);
            out.push_back(hex[c & 0xF]);
        }
    }
    return out;
}

std::vector<OnlineBeatmapResult> getCuratedCatalog(const std::string& categoryId);
std::vector<OnlineBeatmapResult> parseSearchResponseJson(const std::string& json);
std::string buildSetFolderName(uint32_t setId, const std::string& artist, const std::string& title);

} // namespace DirectDownloader

#ifdef __3DS__

enum DirectDlState {
    DDL_IDLE = 0,
    DDL_SEARCHING,
    DDL_DOWNLOADING,
    DDL_EXTRACTING,
    DDL_COMPLETE,
    DDL_FAILED,
    DDL_CANCELLED
};

struct DirectDlSnapshot {
    DirectDlState state = DDL_IDLE;
    float progress = 0.0f;
    uint32_t bytesReceived = 0;
    uint32_t totalBytes = 0;
    float speedKbps = 0.0f;
    uint32_t activeSetId = 0;
    std::string activeTitle;
    std::string activeMirror;
    std::string statusMsg;
    std::string errorMsg;
    std::vector<DirectDownloader::OnlineBeatmapResult> results;
    bool usingFallbackCatalog = false;
};

class DirectDownloadManager {
public:
    DirectDownloadManager();
    ~DirectDownloadManager();

    void init(bool isNew3DS);
    void shutdown();
    void cancel();
    void pollWorker();

    bool isBusy() const { return m_workerRunning; }
    DirectDlState getState();

    void loadCategory(const std::string& categoryId);
    bool startSearch(const std::string& query, int mode = 0);
    bool startDownload(uint32_t setId, const std::string& artist = "", const std::string& title = "");
    void refreshInstalledFlags();

    DirectDlSnapshot getSnapshot();
    bool takePendingImport(std::string& outFolder, uint32_t& outSetId);

    bool anySongInstalledThisSession = false;
    std::string activeCategory = "popular";
    std::string lastQuery;

private:
    enum JobType { JOB_NONE = 0, JOB_SEARCH, JOB_DOWNLOAD };

    LightLock m_lock;
    Thread m_workerThread = nullptr;
    volatile bool m_workerRunning = false;
    volatile bool m_cancelRequested = false;
    bool m_initialized = false;
    bool m_isNew3DS = false;

    JobType m_jobType = JOB_NONE;
    uint32_t m_jobSetId = 0;
    int m_jobMode = 0;
    std::string m_jobQuery;
    std::string m_jobArtist;
    std::string m_jobTitle;

    DirectDlState m_state = DDL_IDLE;
    float m_progress = 0.0f;
    uint32_t m_bytesReceived = 0;
    uint32_t m_totalBytes = 0;
    float m_speedKbps = 0.0f;
    uint32_t m_activeSetId = 0;
    std::string m_activeTitle;
    std::string m_activeMirror;
    std::string m_statusMsg;
    std::string m_errorMsg;
    std::vector<DirectDownloader::OnlineBeatmapResult> m_results;
    bool m_usingFallbackCatalog = false;

    bool m_needsSongImport = false;
    std::string m_lastExtractedFolder;
    uint32_t m_lastInstalledSetId = 0;

    static void workerEntry(void* arg);
    void runSearchJob();
    void runDownloadJob();
    void joinFinishedWorker();
    void spawnWorker();

    void setStateAndStatus(DirectDlState st, const std::string& status, const std::string& err = "");
    void updateProgress(float ratio, uint32_t recv, uint32_t total, float speedKbps, const std::string& mirror);

    static bool isSetInstalledOnSd(uint32_t setId);
    static bool openHttpGet(const std::string& startUrl,
                            httpcContext& ctx,
                            bool& contextOpen,
                            uint32_t& outStatus,
                            uint32_t& outContentSize,
                            volatile bool* cancelFlag,
                            std::string& outErr);
    bool downloadFromMirror(const std::string& url,
                            const std::string& mirrorLabel,
                            const std::string& outOszPath,
                            std::string& outErr);
    bool fetchJsonFromUrl(const std::string& url,
                          std::string& outBody,
                          std::string& outErr);
};

#endif // __3DS__
