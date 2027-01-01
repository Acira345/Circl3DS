#pragma once
#include <string>
#include <vector>
#include <fstream>
#include <sstream>
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <cstdint>
#include <dirent.h>
#include <memory>
#include <new>

enum HitState {
    NOT_HIT,
    HIT_300,
    HIT_100,
    HIT_50,
    HIT_MISS
};

// Modificadores de juego (Mods) estilo osu!
enum OsuMods : uint32_t {
    MOD_NONE     = 0,
    MOD_NOFAIL   = (1u << 0),  // NF - Multiplicador Score: 0.50x
    MOD_NF       = MOD_NOFAIL,
    MOD_EASY     = (1u << 1),  // EZ - Multiplicador Score: 0.50x
    MOD_EZ       = MOD_EASY,
    MOD_HT       = (1u << 2),  // Half Time (0.30x, 0.75x velocidad)
    MOD_HARDROCK = (1u << 3),  // HR - Multiplicador Score: 1.06x
    MOD_HR       = MOD_HARDROCK,
    MOD_DT       = (1u << 4),  // Double Time (1.12x, 1.50x velocidad)
    MOD_HIDDEN   = (1u << 5),  // HD - Multiplicador Score: 1.06x
    MOD_HD       = MOD_HIDDEN,
    MOD_AUTO     = (1u << 6),  // Autoplay (0.00x)
    MOD_SD       = (1u << 7),  // Sudden Death (1.00x)
    MOD_PF       = (1u << 8),  // Perfect (1.00x)
    MOD_FL       = (1u << 9),  // Flashlight (1.12x)
    MOD_RX       = (1u << 10), // Relax
    MOD_AP       = (1u << 11), // AutoPilot
    MOD_SO       = (1u << 12), // Spun Out
    MOD_MR       = (1u << 13), // Mirror
    MOD_NC       = (1u << 14)  // Nightcore (1.12x)
};
typedef OsuMods ModFlags;

struct Vec2 {
    float x;
    float y;
    Vec2(float _x = 0.0f, float _y = 0.0f) : x(_x), y(_y) {}
};

struct RGBColor {
    uint8_t r, g, b;
    RGBColor(uint8_t _r = 255, uint8_t _g = 255, uint8_t _b = 255) : r(_r), g(_g), b(_b) {}
};

struct TimingPoint {
    double time = 0.0;
    float beatLength = 333.33f;
    bool uninherited = true;
    int volume = 100;
    bool kiai = false;
};

struct SliderTick {
    float x = 0.0f;
    float y = 0.0f;
    int time = 0;
    bool hit = false;
    SliderTick(float _x = 0.0f, float _y = 0.0f, int _t = 0)
        : x(_x), y(_y), time(_t), hit(false) {}
};

struct HitCircle {
    float x = 0.0f;
    float y = 0.0f;
    int time = 0;
    int endTime = 0;
    int hitSound = 0;
    int comboNumber = 1;
    int colorIndex = 0;

    bool isSlider = false;
    bool isSpinner = false;
    bool isHold = false;
    bool sliderDone = false;
    bool sliderTracking = false;
    int repeats = 1;
    int lastRepeatProcessed = 0;
    float pixelLength = 0.0f;
    std::vector<Vec2> sliderPath;
    std::vector<int> edgeHitSounds;
    std::vector<SliderTick> sliderTicks;

    // Estado para Spinners
    float spinnerProgress = 0.0f;
    float spinnerRequiredRads = 12.0f;
    float lastSpinnerAngle = 0.0f;
    float spinnerRotAngle = 0.0f;
    int spinnerBonusCount = 0;
    bool spinnerCleared = false;
    bool spinnerAngleInit = false;

    int stackCount = 0;
    HitState state = NOT_HIT;

    int getEdgeHitSound(int edgeIndex) const {
        if (edgeIndex >= 0 && static_cast<size_t>(edgeIndex) < edgeHitSounds.size()) {
            return edgeHitSounds[edgeIndex];
        }
        return hitSound;
    }

    Vec2 getSliderBallPos(int songTime) const {
        if (sliderPath.empty()) return Vec2(x, y);
        if (sliderPath.size() == 1 || endTime <= time) return sliderPath.front();

        float totalDuration = static_cast<float>(endTime - time);
        float slideDuration = totalDuration / static_cast<float>(repeats);
        float elapsed = static_cast<float>(songTime - time);

        if (elapsed <= 0.0f) return sliderPath.front();
        if (elapsed >= totalDuration) {
            return (repeats % 2 == 1) ? sliderPath.back() : sliderPath.front();
        }

        int currentRepeat = static_cast<int>(elapsed / slideDuration);
        if (currentRepeat >= repeats) currentRepeat = repeats - 1;
        float progress = (elapsed - (currentRepeat * slideDuration)) / slideDuration;
        if (currentRepeat % 2 == 1) {
            progress = 1.0f - progress;
        }

        float targetIndex = progress * static_cast<float>(sliderPath.size() - 1);
        size_t idx = static_cast<size_t>(targetIndex);
        float frac = targetIndex - static_cast<float>(idx);

        if (idx + 1 >= sliderPath.size()) return sliderPath.back();
        return Vec2(
            sliderPath[idx].x + (sliderPath[idx + 1].x - sliderPath[idx].x) * frac,
            sliderPath[idx].y + (sliderPath[idx + 1].y - sliderPath[idx].y) * frac
        );
    }

    Vec2 getEndPosition() const {
        if (isSlider && !sliderPath.empty()) {
            return (repeats % 2 == 1) ? sliderPath.back() : sliderPath.front();
        }
        return Vec2(x, y);
    }
};

struct BeatmapDifficulty {
    float hp = 5.0f;
    float cs = 4.0f;
    float ar = 5.0f;
    float od = 5.0f;
    bool hasExplicitAR = false;
    float sliderMultiplier = 1.4f;
    float sliderTickRate = 1.0f;
    float preempt = 1200.0f;
    float fadeIn = 800.0f;
    float hit50 = 150.0f;
    float hit100 = 100.0f;
    float hit300 = 50.0f;
    float radiusOsu = 36.48f;

    void calculateDerivedValues() {
        if (!hasExplicitAR) {
            ar = od;
        }
        radiusOsu = 54.4f - (4.48f * cs);
        if (radiusOsu < 10.0f) radiusOsu = 10.0f;

        if (ar < 5.0f) {
            preempt = 1200.0f + 600.0f * (5.0f - ar) / 5.0f;
            fadeIn  = 800.0f + 400.0f * (5.0f - ar) / 5.0f;
        } else if (ar == 5.0f) {
            preempt = 1200.0f;
            fadeIn  = 800.0f;
        } else {
            preempt = 1200.0f - 750.0f * (ar - 5.0f) / 5.0f;
            fadeIn  = 800.0f - 500.0f * (ar - 5.0f) / 5.0f;
        }

        hit300 = 80.0f - (6.0f * od);
        hit100 = 140.0f - (8.0f * od);
        hit50  = 200.0f - (10.0f * od);
    }
};

struct Beatmap {
    std::string filePath = "";
    std::string folderPath = "";
    std::string audioFilename = "audio.mp3";
    std::string fullAudioPath = "";
    std::string backgroundFilename = "";
    std::string fullBackgroundPath = "";
    std::string videoFilename = "";
    std::string fullVideoPath = "";
    int videoOffsetMs = 0;
    int audioLeadIn = 0;
    int previewTime = -1;
    float stackLeniency = 0.7f;
    int mode = 0;
    std::string sampleSetName = "Normal";

    std::string title = "Unknown";
    std::string artist = "Unknown Artist";
    std::string creator = "";
    std::string version = "Normal";

    BeatmapDifficulty diff;
    float starRating = 1.5f;
    int maxPossibleCombo = 0;
    float baseBeatLengthMs = 500.0f;
    float firstTimingOffsetMs = 0.0f;

    std::vector<TimingPoint> timingPoints;
    std::vector<RGBColor> customComboColors;
    std::vector<HitCircle> circles;

    struct BreakPeriod {
        int startTime = 0;
        int endTime = 0;
        BreakPeriod() = default;
        BreakPeriod(int s, int e) : startTime(s), endTime(e) {}
    };
    std::vector<BreakPeriod> breaks;

    int circleCount = 0;
    int sliderCount = 0;
    int spinnerCount = 0;
    int firstObjectTime = 0;
    int lastObjectTime = 0;
    std::vector<float> strainGraph;

    struct StrainSample {
        float x;
        float y;
        int time;
    };

    static inline std::string trim(const std::string& s) {
        size_t start = s.find_first_not_of(" \t\r\n");
        if (start == std::string::npos) return "";
        size_t end = s.find_last_not_of(" \t\r\n");
        return s.substr(start, end - start + 1);
    }

    static inline std::vector<std::string> split(const std::string& s, char delim) {
        std::vector<std::string> elems;
        std::stringstream ss(s);
        std::string item;
        while (std::getline(ss, item, delim)) {
            elems.push_back(item);
        }
        return elems;
    }

    static inline std::string toLower(std::string s) {
        for (char& c : s) {
            if (c >= 'A' && c <= 'Z') c = c - 'A' + 'a';
        }
        return s;
    }

    static std::string extractFolder(const std::string& path) {
        size_t slash = path.find_last_of("/\\");
        if (slash == std::string::npos) return "";
        return path.substr(0, slash + 1);
    }

    // Resuelve la ruta del archivo de audio (.mp3, .ogg, .wav) buscando coincidencia exacta o insensible a mayúsculas
    static std::string resolveAudioPath(const std::string& folder, const std::string& audioName) {
        std::string direct = folder + audioName;
        FILE* f = std::fopen(direct.c_str(), "rb");
        if (f) {
            std::fclose(f);
            return direct;
        }

        std::string dirPath = folder;
        if (dirPath.size() > 1 && dirPath.back() == '/' && dirPath.find(":/") != dirPath.size() - 2) {
            dirPath.pop_back();
        }
        DIR* dir = opendir(dirPath.c_str());
        if (dir) {
            std::string targetLower = toLower(audioName);
            std::string fallbackAudio = "";
            struct dirent* entry;
            while ((entry = readdir(dir)) != nullptr) {
                std::string candidate = entry->d_name;
                std::string candLower = toLower(candidate);
                if (candLower == targetLower) {
                    closedir(dir);
                    return folder + candidate;
                }
                if (fallbackAudio.empty() && candLower.size() > 4) {
                    std::string ext = candLower.substr(candLower.size() - 4);
                    if (ext == ".mp3" || ext == ".ogg") {
                        fallbackAudio = folder + candidate;
                    }
                }
            }
            closedir(dir);
            if (!fallbackAudio.empty()) return fallbackAudio;
        }

        return "romfs:/audio.mp3";
    }

    // Resuelve la ruta de la imagen de fondo (.jpg, .jpeg, .png) de la canción
    static std::string resolveBackgroundPath(const std::string& folder, const std::string& bgName) {
        if (folder.empty() || folder == "romfs:/") return "";

        if (!bgName.empty()) {
            std::string direct = folder + bgName;
            FILE* f = std::fopen(direct.c_str(), "rb");
            if (f) {
                std::fclose(f);
                return direct;
            }
        }

        std::string dirPath = folder;
        if (dirPath.size() > 1 && dirPath.back() == '/' && dirPath.find(":/") != dirPath.size() - 2) {
            dirPath.pop_back();
        }
        DIR* dir = opendir(dirPath.c_str());
        if (!dir) return "";

        std::string targetLower = toLower(bgName);
        std::string fallbackImg = "";
        struct dirent* entry;
        while ((entry = readdir(dir)) != nullptr) {
            std::string candidate = entry->d_name;
            std::string candLower = toLower(candidate);
            if (!targetLower.empty() && candLower == targetLower) {
                closedir(dir);
                return folder + candidate;
            }
            if (fallbackImg.empty() && candLower.size() > 4) {
                if (candLower.rfind(".jpg") == candLower.size() - 4 ||
                    candLower.rfind(".png") == candLower.size() - 4 ||
                    (candLower.size() > 5 && candLower.rfind(".jpeg") == candLower.size() - 5)) {
                    fallbackImg = folder + candidate;
                }
            }
        }
        closedir(dir);
        return fallbackImg;
    }

    // Resuelve la ruta del archivo de video optimizado para 3DS (.3dsv o .mjpg) en la carpeta de la canción
    static std::string resolveVideoPath(const std::string& folder, const std::string& vidName) {
        if (folder.empty() || folder == "romfs:/") return "";

        std::string stemLower = "";
        if (!vidName.empty()) {
            size_t dot = vidName.find_last_of('.');
            std::string stem = (dot != std::string::npos) ? vidName.substr(0, dot) : vidName;
            stemLower = toLower(stem);

            // Probar nombres directos comunes primero
            const char* exts[] = { ".3dsv", ".mjpg" };
            for (const char* ext : exts) {
                std::string tryPath = folder + stem + ext;
                FILE* f = std::fopen(tryPath.c_str(), "rb");
                if (f) { std::fclose(f); return tryPath; }
            }
        }

        // Probar video.3dsv / video.mjpg estandar generado por el gestor Wi-Fi
        {
            const char* defaults[] = { "video.3dsv", "video.mjpg" };
            for (const char* defName : defaults) {
                std::string tryPath = folder + defName;
                FILE* f = std::fopen(tryPath.c_str(), "rb");
                if (f) { std::fclose(f); return tryPath; }
            }
        }

        std::string dirPath = folder;
        if (dirPath.size() > 1 && dirPath.back() == '/' && dirPath.find(":/") != dirPath.size() - 2) {
            dirPath.pop_back();
        }
        DIR* dir = opendir(dirPath.c_str());
        if (!dir) return "";

        std::string fallbackVid = "";
        struct dirent* entry;
        while ((entry = readdir(dir)) != nullptr) {
            std::string candidate = entry->d_name;
            std::string candLower = toLower(candidate);
            bool isVideoExt = (candLower.size() > 5 && candLower.rfind(".3dsv") == candLower.size() - 5) ||
                              (candLower.size() > 5 && candLower.rfind(".mjpg") == candLower.size() - 5);
            if (!isVideoExt) continue;

            if (!stemLower.empty() && candLower.rfind(stemLower, 0) == 0) {
                closedir(dir);
                return folder + candidate;
            }
            if (fallbackVid.empty()) {
                fallbackVid = folder + candidate;
            }
        }
        closedir(dir);
        return fallbackVid;
    }

    // Calcula las Estrellas (★ Star Rating) estilo osu!standard analizando saltos (Aim) y velocidad (Speed)
    // y genera la curva de esfuerzo / densidad normalizada (strainGraph)
    float computeStarRatingFromSamples(const std::vector<StrainSample>& samples, std::vector<float>* outGraph = nullptr) const {
        if (samples.size() < 2) {
            if (outGraph) outGraph->assign(48, 0.08f);
            return 1.0f;
        }

        std::vector<float> aimPeaks;
        std::vector<float> speedPeaks;
        aimPeaks.reserve(64);
        speedPeaks.reserve(64);

        std::vector<float> rawStrains;
        if (outGraph) rawStrains.reserve(samples.size() / 2 + 16);

        const int sectionLen = 400;
        int currentSectionEnd = samples.front().time + sectionLen;
        float curAimStrain = 0.0f;
        float curSpeedStrain = 0.0f;
        float maxAimInSec = 0.0f;
        float maxSpeedInSec = 0.0f;
        float radius = std::max(22.0f, diff.radiusOsu);

        for (size_t i = 1; i < samples.size(); ++i) {
            int t = samples[i].time;
            int stepGuard = 0;
            while (t > currentSectionEnd && stepGuard < 20000) {
                aimPeaks.push_back(maxAimInSec);
                speedPeaks.push_back(maxSpeedInSec);
                if (outGraph) rawStrains.push_back(maxAimInSec + maxSpeedInSec);
                curAimStrain *= 0.35f;
                curSpeedStrain *= 0.35f;
                maxAimInSec = curAimStrain;
                maxSpeedInSec = curSpeedStrain;
                currentSectionEnd += sectionLen;
                stepGuard++;
            }
            if (stepGuard >= 20000) {
                currentSectionEnd = t + sectionLen;
            }

            float dt = std::max(25.0f, static_cast<float>(samples[i].time - samples[i - 1].time));
            float dx = samples[i].x - samples[i - 1].x;
            float dy = samples[i].y - samples[i - 1].y;
            float dist = std::sqrt(dx * dx + dy * dy);

            float decay = std::pow(0.18f, dt / 1000.0f);
            float normDist = dist / radius;

            float aimAdd = (std::pow(normDist, 0.92f) * 26.0f) / std::pow(dt, 0.56f);
            float speedAdd = 22.0f / std::pow(std::max(45.0f, dt), 0.58f);

            curAimStrain = curAimStrain * decay + aimAdd;
            curSpeedStrain = curSpeedStrain * decay + speedAdd;

            if (curAimStrain > maxAimInSec) maxAimInSec = curAimStrain;
            if (curSpeedStrain > maxSpeedInSec) maxSpeedInSec = curSpeedStrain;
        }
        aimPeaks.push_back(maxAimInSec);
        speedPeaks.push_back(maxSpeedInSec);
        if (outGraph) rawStrains.push_back(maxAimInSec + maxSpeedInSec);

        // Generar 48 puntos normalizados (0.0f..1.0f) para la curva de esfuerzo / densidad
        if (outGraph) {
            const int targetBins = 48;
            outGraph->assign(targetBins, 0.08f);
            if (!rawStrains.empty()) {
                float maxStrain = 0.001f;
                for (float s : rawStrains) {
                    if (s > maxStrain) maxStrain = s;
                }
                size_t numSrc = rawStrains.size();
                for (int b = 0; b < targetBins; ++b) {
                    float pos = (static_cast<float>(b) / static_cast<float>(targetBins - 1)) * static_cast<float>(numSrc - 1);
                    size_t idx = static_cast<size_t>(pos);
                    float frac = pos - static_cast<float>(idx);
                    float v0 = rawStrains[idx];
                    float v1 = (idx + 1 < numSrc) ? rawStrains[idx + 1] : v0;
                    float interp = (1.0f - frac) * v0 + frac * v1;
                    (*outGraph)[b] = std::max(0.04f, std::min(1.0f, interp / maxStrain));
                }
                // Filtro de suavizado de 3 puntos
                std::vector<float> smoothed = *outGraph;
                for (int b = 1; b < targetBins - 1; ++b) {
                    smoothed[b] = (*outGraph)[b - 1] * 0.22f + (*outGraph)[b] * 0.56f + (*outGraph)[b + 1] * 0.22f;
                }
                *outGraph = smoothed;
            }
        }

        std::sort(aimPeaks.begin(), aimPeaks.end(), std::greater<float>());
        std::sort(speedPeaks.begin(), speedPeaks.end(), std::greater<float>());

        float aimTotal = 0.0f, speedTotal = 0.0f;
        float w = 1.0f;
        for (size_t i = 0; i < aimPeaks.size() && i < 64; ++i) {
            aimTotal += aimPeaks[i] * w;
            speedTotal += speedPeaks[i] * w;
            w *= 0.90f;
        }

        float aimStars = std::sqrt(aimTotal) * 0.27f;
        float speedStars = std::sqrt(speedTotal) * 0.25f;
        float baseStars = aimStars + speedStars + std::fabs(aimStars - speedStars) * 0.35f;

        // Ajuste fino según AR, OD y CS del mapa
        float statFactor = 0.84f + (diff.od * 0.015f) + (diff.ar * 0.012f) + (diff.cs * 0.010f);
        float finalStars = baseStars * statFactor;
        return std::max(0.50f, std::min(12.0f, finalStars));
    }

    static Vec2 evalBezier(const std::vector<Vec2>& pts, float t) {
        int n = static_cast<int>(pts.size());
        if (n <= 0) return Vec2();
        if (n <= 64) {
            Vec2 tmp[64];
            for (int i = 0; i < n; ++i) tmp[i] = pts[i];
            const float oneMinusT = 1.0f - t;
            for (int r = 1; r < n; ++r) {
                for (int i = 0; i < n - r; ++i) {
                    tmp[i].x = oneMinusT * tmp[i].x + t * tmp[i + 1].x;
                    tmp[i].y = oneMinusT * tmp[i].y + t * tmp[i + 1].y;
                }
            }
            return tmp[0];
        }
        std::vector<Vec2> tmp = pts;
        const float oneMinusT = 1.0f - t;
        for (int r = 1; r < n; ++r) {
            for (int i = 0; i < n - r; ++i) {
                tmp[i].x = oneMinusT * tmp[i].x + t * tmp[i + 1].x;
                tmp[i].y = oneMinusT * tmp[i].y + t * tmp[i + 1].y;
            }
        }
        return tmp[0];
    }

    static Vec2 evalCatmull(const Vec2& p0, const Vec2& p1, const Vec2& p2, const Vec2& p3, float t) {
        float t2 = t * t;
        float t3 = t2 * t;
        float x = 0.5f * ((2.0f * p1.x) +
                          (-p0.x + p2.x) * t +
                          (2.0f * p0.x - 5.0f * p1.x + 4.0f * p2.x - p3.x) * t2 +
                          (-p0.x + 3.0f * p1.x - 3.0f * p2.x + p3.x) * t3);
        float y = 0.5f * ((2.0f * p1.y) +
                          (-p0.y + p2.y) * t +
                          (2.0f * p0.y - 5.0f * p1.y + 4.0f * p2.y - p3.y) * t2 +
                          (-p0.y + 3.0f * p1.y - 3.0f * p2.y + p3.y) * t3);
        return Vec2(x, y);
    }

    // Genera un arco circular perfecto que pasa por p0 -> p1 -> p2
    static void appendCircularArc(const Vec2& p0, const Vec2& p1, const Vec2& p2, std::vector<Vec2>& outPath) {
        float d = 2.0f * (p0.x * (p1.y - p2.y) + p1.x * (p2.y - p0.y) + p2.x * (p0.y - p1.y));
        if (std::fabs(d) < 1e-3f) {
            // Puntos colineales: degradar a segmentos lineales
            outPath.push_back(p1);
            outPath.push_back(p2);
            return;
        }

        float p0Sq = p0.x * p0.x + p0.y * p0.y;
        float p1Sq = p1.x * p1.x + p1.y * p1.y;
        float p2Sq = p2.x * p2.x + p2.y * p2.y;

        float cx = (p0Sq * (p1.y - p2.y) + p1Sq * (p2.y - p0.y) + p2Sq * (p0.y - p1.y)) / d;
        float cy = (p0Sq * (p2.x - p1.x) + p1Sq * (p0.x - p2.x) + p2Sq * (p1.x - p0.x)) / d;
        float r = std::sqrt((p0.x - cx) * (p0.x - cx) + (p0.y - cy) * (p0.y - cy));

        if (r > 5000.0f) {
            outPath.push_back(p1);
            outPath.push_back(p2);
            return;
        }

        float a0 = std::atan2(p0.y - cy, p0.x - cx);
        float a1 = std::atan2(p1.y - cy, p1.x - cx);
        float a2 = std::atan2(p2.y - cy, p2.x - cx);

        const float twoPi = 2.0f * static_cast<float>(M_PI);
        // Producto cruzado para saber el sentido de giro de p0 -> p1 -> p2
        float cross = (p1.x - p0.x) * (p2.y - p0.y) - (p1.y - p0.y) * (p2.x - p0.x);
        if (cross > 0.0f) {
            while (a1 < a0) a1 += twoPi;
            while (a2 < a1) a2 += twoPi;
        } else {
            while (a1 > a0) a1 -= twoPi;
            while (a2 > a1) a2 -= twoPi;
        }

        float totalAngle = std::fabs(a2 - a0);
        int steps = std::max(8, std::min(32, static_cast<int>((r * totalAngle) / 5.0f)));
        for (int i = 1; i <= steps; ++i) {
            float t = static_cast<float>(i) / static_cast<float>(steps);
            float ang = a0 + (a2 - a0) * t;
            outPath.push_back(Vec2(cx + std::cos(ang) * r, cy + std::sin(ang) * r));
        }
    }

    // Re-muestrea y recorta una polilínea para que tenga exactamente pixelLength y pasos uniformes
    static std::vector<Vec2> resampleToLength(const std::vector<Vec2>& rawPath, float targetLength) {
        if (rawPath.size() < 2 || targetLength <= 0.0f) return rawPath;

        std::vector<float> cumDist(rawPath.size(), 0.0f);
        for (size_t i = 1; i < rawPath.size(); ++i) {
            float dx = rawPath[i].x - rawPath[i - 1].x;
            float dy = rawPath[i].y - rawPath[i - 1].y;
            cumDist[i] = cumDist[i - 1] + std::sqrt(dx * dx + dy * dy);
        }

        float totalRawLen = cumDist.back();
        if (totalRawLen < 0.01f) return rawPath;

        // Elegir numero de segmentos adaptativo para curvas perfectamente suaves a 60 FPS en 3DS (max 54 segmentos)
        int numSegments = std::max(2, std::min(54, static_cast<int>(targetLength / 5.5f)));
        std::vector<Vec2> result;
        result.reserve(numSegments + 1);
        result.push_back(rawPath.front());

        size_t segIdx = 0;
        for (int s = 1; s <= numSegments; ++s) {
            float d = (targetLength * static_cast<float>(s)) / static_cast<float>(numSegments);
            if (d <= totalRawLen) {
                while (segIdx + 1 < rawPath.size() - 1 && cumDist[segIdx + 1] < d) {
                    segIdx++;
                }
                float segLen = cumDist[segIdx + 1] - cumDist[segIdx];
                float frac = (segLen > 1e-4f) ? ((d - cumDist[segIdx]) / segLen) : 0.0f;
                result.push_back(Vec2(
                    rawPath[segIdx].x + (rawPath[segIdx + 1].x - rawPath[segIdx].x) * frac,
                    rawPath[segIdx].y + (rawPath[segIdx + 1].y - rawPath[segIdx].y) * frac
                ));
            } else {
                // Extender en la dirección del último segmento si pixelLength supera la curva
                const Vec2& pA = rawPath[rawPath.size() - 2];
                const Vec2& pB = rawPath.back();
                float dx = pB.x - pA.x;
                float dy = pB.y - pA.y;
                float len = std::sqrt(dx * dx + dy * dy);
                if (len > 1e-4f) {
                    float extra = d - totalRawLen;
                    result.push_back(Vec2(pB.x + (dx / len) * extra, pB.y + (dy / len) * extra));
                } else {
                    result.push_back(pB);
                }
            }
        }
        return result;
    }

    // Obtiene el beatLength base (ms por beat) y el multiplicador SV activos en timeMs en O(log N)
    void getTimingAt(int timeMs, float& outBeatLength, float& outSvMult) const {
        outBeatLength = 333.33f;
        outSvMult = 1.0f;
        if (timingPoints.empty()) return;

        double cutoff = static_cast<double>(timeMs) + 1.0;
        auto it = std::upper_bound(
            timingPoints.begin(), timingPoints.end(), cutoff,
            [](double val, const TimingPoint& tp) { return val < tp.time; }
        );

        bool foundUninherited = false;
        bool foundInherited = false;
        size_t idx = static_cast<size_t>(it - timingPoints.begin());
        while (idx > 0) {
            --idx;
            const auto& tp = timingPoints[idx];
            if (tp.uninherited) {
                if (tp.beatLength > 0.0f) outBeatLength = tp.beatLength;
                foundUninherited = true;
                break;
            } else if (!foundInherited && tp.beatLength < 0.0f) {
                float mult = -100.0f / tp.beatLength;
                outSvMult = std::max(0.1f, std::min(10.0f, mult));
                foundInherited = true;
            }
        }

        if (!foundUninherited) {
            for (const auto& tp : timingPoints) {
                if (tp.uninherited && tp.beatLength > 0.0f) {
                    outBeatLength = tp.beatLength;
                    break;
                }
            }
        }
    }

    // Determina si el efecto Kiai Time está activo en el momento timeMs en O(log N)
    bool isKiaiAt(int timeMs) const {
        if (timingPoints.empty()) return false;
        double cutoff = static_cast<double>(timeMs) + 1.0;
        auto it = std::upper_bound(
            timingPoints.begin(), timingPoints.end(), cutoff,
            [](double val, const TimingPoint& tp) { return val < tp.time; }
        );
        if (it == timingPoints.begin()) return false;
        return (it - 1)->kiai;
    }

    // Obtiene el tiempo base y duracion del beat activo para ritmos y metronomos (Nightcore) en O(log N)
    bool getBeatInfoAt(int timeMs, double& outBeatTime, float& outBeatLength) const {
        if (timingPoints.empty()) {
            outBeatTime = 0.0;
            outBeatLength = baseBeatLengthMs > 0.0f ? baseBeatLengthMs : 500.0f;
            return false;
        }
        double cutoff = static_cast<double>(timeMs) + 1.0;
        auto it = std::upper_bound(
            timingPoints.begin(), timingPoints.end(), cutoff,
            [](double val, const TimingPoint& tp) { return val < tp.time; }
        );
        size_t idx = static_cast<size_t>(it - timingPoints.begin());
        while (idx > 0) {
            --idx;
            const auto& tp = timingPoints[idx];
            if (tp.uninherited && tp.beatLength > 0.0f) {
                outBeatTime = tp.time;
                outBeatLength = tp.beatLength;
                return true;
            }
        }
        outBeatTime = timingPoints.front().time;
        outBeatLength = baseBeatLengthMs > 0.0f ? baseBeatLengthMs : 500.0f;
        return true;
    }

    void applyStacking() {
        if (circles.size() < 2 || stackLeniency <= 0.0f) return;

        const float stackDistance = 3.0f;
        const float stackThreshold = diff.preempt * stackLeniency;
        const float stackOffset = diff.radiusOsu / 10.0f;

        for (auto& c : circles) c.stackCount = 0;

        for (int i = static_cast<int>(circles.size()) - 1; i > 0; --i) {
            int n = i;
            HitCircle* objI = &circles[i];
            if (objI->stackCount != 0 || objI->isSpinner) continue;

            if (!objI->isSlider) {
                while (--n >= 0) {
                    HitCircle& objN = circles[n];
                    if (objN.isSpinner) continue;
                    if (objI->time - objN.endTime > stackThreshold) break;

                    if (objN.isSlider) {
                        Vec2 endPos = objN.getEndPosition();
                        float dxEnd = endPos.x - objI->x;
                        float dyEnd = endPos.y - objI->y;
                        if (std::sqrt(dxEnd * dxEnd + dyEnd * dyEnd) < stackDistance) {
                            int offset = objI->stackCount - objN.stackCount + 1;
                            for (int j = n + 1; j <= i; ++j) {
                                float dx = endPos.x - circles[j].x;
                                float dy = endPos.y - circles[j].y;
                                if (std::sqrt(dx * dx + dy * dy) < stackDistance) {
                                    circles[j].stackCount -= offset;
                                }
                            }
                            break;
                        }
                    }

                    float dx = objN.x - objI->x;
                    float dy = objN.y - objI->y;
                    if (std::sqrt(dx * dx + dy * dy) < stackDistance) {
                        objN.stackCount = objI->stackCount + 1;
                        objI = &objN;
                    }
                }
            } else {
                while (--n >= 0) {
                    HitCircle& objN = circles[n];
                    if (objN.isSpinner) continue;
                    if (objI->time - objN.time > stackThreshold) break;

                    Vec2 endPos = objN.getEndPosition();
                    float dx = endPos.x - objI->x;
                    float dy = endPos.y - objI->y;
                    if (std::sqrt(dx * dx + dy * dy) < stackDistance) {
                        objN.stackCount = objI->stackCount + 1;
                        objI = &objN;
                    }
                }
            }
        }

        for (auto& c : circles) {
            if (c.stackCount != 0 && !c.isSpinner) {
                float shift = -static_cast<float>(c.stackCount) * stackOffset;
                c.x += shift;
                c.y += shift;
                for (auto& pt : c.sliderPath) {
                    pt.x += shift;
                    pt.y += shift;
                }
            }
        }
    }

    bool loadFromFile(const std::string& path, bool metadataOnly = false) {
        static constexpr size_t kIoBufSize = 16384;
        std::unique_ptr<char[]> iobuf(new (std::nothrow) char[kIoBufSize]);
        std::ifstream file;
        if (iobuf) {
            file.rdbuf()->pubsetbuf(iobuf.get(), static_cast<std::streamsize>(kIoBufSize));
        }
        file.open(path.c_str());
        if (!file.is_open()) return false;

        filePath = path;
        folderPath = extractFolder(path);
        audioFilename = "audio.mp3";
        backgroundFilename = "";
        fullBackgroundPath = "";
        videoFilename = "";
        fullVideoPath = "";
        videoOffsetMs = 0;
        audioLeadIn = 0;
        previewTime = -1;
        stackLeniency = 0.7f;
        mode = 0;
        title = "Unknown";
        artist = "Unknown Artist";
        creator = "";
        version = "Normal";
        sampleSetName = "Normal";
        diff = BeatmapDifficulty();
        starRating = 1.5f;
        maxPossibleCombo = 0;
        baseBeatLengthMs = 500.0f;
        firstTimingOffsetMs = 0.0f;
        firstObjectTime = 0;
        lastObjectTime = 0;
        strainGraph.clear();
        bool foundBaseBpm = false;

        timingPoints.clear();
        customComboColors.clear();
        circles.clear();
        breaks.clear();
        if (!metadataOnly) circles.reserve(1024);

        std::vector<StrainSample> strainSamples;
        strainSamples.reserve(512);

        circleCount = 0;
        sliderCount = 0;
        spinnerCount = 0;

        std::string line;
        std::string section = "";
        int currentComboNum = 1;
        int currentColorIdx = 0;
        bool timingPointsSorted = false;

        struct StrSpan {
            const char* ptr;
            size_t len;
        };
        auto splitLineSpans = [](const char* s, size_t sLen, char delim, std::vector<StrSpan>& out) {
            out.clear();
            const char* cur = s;
            const char* end = s + sLen;
            while (cur <= end) {
                const char* sep = cur;
                while (sep < end && *sep != delim) ++sep;
                out.push_back({ cur, static_cast<size_t>(sep - cur) });
                if (sep >= end) break;
                cur = sep + 1;
            }
        };
        std::vector<StrSpan> tokSpans;
        tokSpans.reserve(16);
        std::vector<Vec2> ctrlPts;
        ctrlPts.reserve(32);
        std::vector<Vec2> rawPoly;
        rawPoly.reserve(128);
        std::vector<Vec2> bezSub;
        bezSub.reserve(32);

        while (std::getline(file, line)) {
            if (line.size() >= 3 && (unsigned char)line[0] == 0xEF &&
                (unsigned char)line[1] == 0xBB && (unsigned char)line[2] == 0xBF) {
                line = line.substr(3);
            }

            line = trim(line);
            if (line.empty() || line.rfind("//", 0) == 0) continue;

            if (line.front() == '[' && line.back() == ']') {
                section = trim(line.substr(1, line.length() - 2));
                if (section == "HitObjects" && !metadataOnly && !timingPointsSorted && !timingPoints.empty()) {
                    std::stable_sort(timingPoints.begin(), timingPoints.end(), [](const TimingPoint& a, const TimingPoint& b) {
                        return a.time < b.time;
                    });
                    timingPointsSorted = true;
                }
                continue;
            }

            if (section == "General") {
                size_t sep = line.find(':');
                if (sep != std::string::npos) {
                    std::string key = trim(line.substr(0, sep));
                    std::string val = trim(line.substr(sep + 1));
                    if (key == "AudioFilename") {
                        if (val.size() >= 2 && val.front() == '"' && val.back() == '"') {
                            val = trim(val.substr(1, val.size() - 2));
                        }
                        audioFilename = val;
                    }
                    else if (key == "AudioLeadIn")   audioLeadIn = std::atoi(val.c_str());
                    else if (key == "PreviewTime")   previewTime = std::atoi(val.c_str());
                    else if (key == "StackLeniency") stackLeniency = std::strtof(val.c_str(), nullptr);
                    else if (key == "Mode")          mode = std::atoi(val.c_str());
                    else if (key == "SampleSet")     sampleSetName = val;
                }
            } else if (section == "Metadata") {
                size_t sep = line.find(':');
                if (sep != std::string::npos) {
                    std::string key = trim(line.substr(0, sep));
                    std::string val = trim(line.substr(sep + 1));
                    if (key == "Title" && !val.empty())   title = val;
                    else if (key == "Artist" && !val.empty())  artist = val;
                    else if (key == "Creator" && !val.empty()) creator = val;
                    else if (key == "Version" && !val.empty()) version = val;
                }
            } else if (section == "Difficulty") {
                size_t sep = line.find(':');
                if (sep != std::string::npos) {
                    std::string key = trim(line.substr(0, sep));
                    std::string val = trim(line.substr(sep + 1));
                    if (key == "HPDrainRate")       diff.hp = std::strtof(val.c_str(), nullptr);
                    else if (key == "CircleSize")        diff.cs = std::strtof(val.c_str(), nullptr);
                    else if (key == "OverallDifficulty") diff.od = std::strtof(val.c_str(), nullptr);
                    else if (key == "ApproachRate") {
                        diff.ar = std::strtof(val.c_str(), nullptr);
                        diff.hasExplicitAR = true;
                    }
                    else if (key == "SliderMultiplier")  diff.sliderMultiplier = std::strtof(val.c_str(), nullptr);
                    else if (key == "SliderTickRate")    diff.sliderTickRate = std::strtof(val.c_str(), nullptr);
                }
            } else if (section == "Events") {
                if (line.rfind("2,", 0) == 0 || line.rfind("Break,", 0) == 0) {
                    std::vector<std::string> ev = split(line, ',');
                    if (ev.size() >= 3) {
                        BreakPeriod bp;
                        bp.startTime = std::atoi(trim(ev[1]).c_str());
                        bp.endTime = std::atoi(trim(ev[2]).c_str());
                        if (bp.endTime > bp.startTime + 1500) {
                            breaks.push_back(bp);
                        }
                    }
                } else if (backgroundFilename.empty() && (line.rfind("0,", 0) == 0 || line.rfind("Image,", 0) == 0)) {
                    std::vector<std::string> ev = split(line, ',');
                    if (ev.size() >= 3) {
                        std::string bg = trim(ev[2]);
                        if (bg.size() >= 2 && bg.front() == '"' && bg.back() == '"') {
                            bg = bg.substr(1, bg.size() - 2);
                        }
                        size_t sl = bg.find_last_of("/\\");
                        if (sl != std::string::npos) bg = bg.substr(sl + 1);
                        if (!bg.empty()) backgroundFilename = bg;
                    }
                } else if (videoFilename.empty() && (line.rfind("1,", 0) == 0 || line.rfind("Video,", 0) == 0)) {
                    std::vector<std::string> ev = split(line, ',');
                    if (ev.size() >= 3) {
                        videoOffsetMs = std::atoi(trim(ev[1]).c_str());
                        std::string vid = trim(ev[2]);
                        if (vid.size() >= 2 && vid.front() == '"' && vid.back() == '"') {
                            vid = vid.substr(1, vid.size() - 2);
                        }
                        size_t sl = vid.find_last_of("/\\");
                        if (sl != std::string::npos) vid = vid.substr(sl + 1);
                        if (!vid.empty()) videoFilename = vid;
                    }
                }
            } else if (section == "Colours") {
                if (metadataOnly) continue;
                size_t sep = line.find(':');
                if (sep != std::string::npos) {
                    std::string key = trim(line.substr(0, sep));
                    std::string val = trim(line.substr(sep + 1));
                    if (key.rfind("Combo", 0) == 0) {
                        std::vector<std::string> rgb = split(val, ',');
                        if (rgb.size() >= 3) {
                            customComboColors.push_back(RGBColor(
                                static_cast<uint8_t>(std::atoi(rgb[0].c_str())),
                                static_cast<uint8_t>(std::atoi(rgb[1].c_str())),
                                static_cast<uint8_t>(std::atoi(rgb[2].c_str()))
                            ));
                        }
                    }
                }
            } else if (section == "TimingPoints") {
                if (metadataOnly && foundBaseBpm) continue;
                splitLineSpans(line.c_str(), line.size(), ',', tokSpans);
                if (tokSpans.size() >= 2) {
                    TimingPoint tp;
                    tp.time = tokSpans[0].len ? std::strtod(tokSpans[0].ptr, nullptr) : 0.0;
                    tp.beatLength = tokSpans[1].len ? std::strtof(tokSpans[1].ptr, nullptr) : 333.33f;
                    if (tokSpans.size() >= 7) {
                        tp.uninherited = (std::strtol(tokSpans[6].ptr, nullptr, 10) != 0);
                    } else {
                        tp.uninherited = (tp.beatLength > 0.0f);
                    }
                    if (tokSpans.size() >= 6) {
                        tp.volume = static_cast<int>(std::strtol(tokSpans[5].ptr, nullptr, 10));
                    }
                    if (tokSpans.size() >= 8) {
                        tp.kiai = (std::strtol(tokSpans[7].ptr, nullptr, 10) & 1) != 0;
                    }
                    if (!foundBaseBpm && tp.uninherited && tp.beatLength > 60.0f && tp.beatLength < 2000.0f) {
                        baseBeatLengthMs = tp.beatLength;
                        firstTimingOffsetMs = static_cast<float>(tp.time);
                        foundBaseBpm = true;
                    }
                    if (!metadataOnly) {
                        timingPoints.push_back(tp);
                        timingPointsSorted = false;
                    }
                }
            } else if (section == "HitObjects") {
                if (metadataOnly) {
                    const char* p = line.c_str();
                    char* end = nullptr;
                    float objX = std::strtof(p, &end);
                    if (!end || *end != ',') continue;
                    p = end + 1;
                    float objY = std::strtof(p, &end);
                    if (!end || *end != ',') continue;
                    p = end + 1;
                    int objTime = static_cast<int>(std::strtol(p, &end, 10));
                    if (!end || *end != ',') continue;
                    p = end + 1;
                    int type = static_cast<int>(std::strtol(p, &end, 10));

                    bool isCircle  = (type & 1) != 0;
                    bool isSlider  = (type & 2) != 0;
                    bool isSpinner = (type & 8) != 0;
                    bool isHold    = (type & 128) != 0;

                    if (isCircle)  { circleCount++;  maxPossibleCombo += 1; }
                    if (isSpinner) { spinnerCount++; maxPossibleCombo += 1; }
                    if (isHold)    { circleCount++;  maxPossibleCombo += 2; }
                    if (isSlider)  {
                        sliderCount++;
                        int reps = 1;
                        p = end;
                        int commaCount = 0;
                        while (*p && commaCount < 3) {
                            if (*p == ',') commaCount++;
                            p++;
                        }
                        if (commaCount == 3 && *p) {
                            reps = static_cast<int>(std::strtol(p, nullptr, 10));
                            if (reps < 1) reps = 1;
                        }
                        maxPossibleCombo += 1 + reps;
                    }

                    if (isCircle || isSlider || isHold) {
                        strainSamples.push_back({ objX, objY, objTime });
                    }
                    continue;
                }

                splitLineSpans(line.c_str(), line.size(), ',', tokSpans);
                if (tokSpans.size() < 5) continue;

                int type = static_cast<int>(std::strtol(tokSpans[3].ptr, nullptr, 10));
                bool isCircle  = (type & 1) != 0;
                bool isSlider  = (type & 2) != 0;
                bool isSpinner = (type & 8) != 0;
                bool isHold    = (type & 128) != 0;

                float hx = std::strtof(tokSpans[0].ptr, nullptr);
                float hy = std::strtof(tokSpans[1].ptr, nullptr);
                int htime = static_cast<int>(std::strtol(tokSpans[2].ptr, nullptr, 10));

                if (isCircle)  { circleCount++;  maxPossibleCombo += 1; }
                if (isSpinner) { spinnerCount++; maxPossibleCombo += 1; }
                if (isHold)    { circleCount++;  maxPossibleCombo += 2; }
                if (isSlider)  {
                    sliderCount++;
                    int reps = (tokSpans.size() >= 7) ? std::max(1, static_cast<int>(std::strtol(tokSpans[6].ptr, nullptr, 10))) : 1;
                    maxPossibleCombo += 1 + reps;
                }

                if (isCircle || isSlider || isHold) {
                    strainSamples.push_back({ hx, hy, htime });
                }

                if (isCircle || isSlider || isSpinner || isHold) {
                    int colorCount = customComboColors.empty() ? 4 : static_cast<int>(customComboColors.size());
                    if ((type & 4) || circles.empty() || isSpinner) {
                        currentComboNum = 1;
                        int skip = 1 + ((type >> 4) & 7);
                        currentColorIdx = (currentColorIdx + skip) % colorCount;
                    } else {
                        currentComboNum++;
                    }

                    HitCircle c;
                    c.x = hx;
                    c.y = hy;
                    c.time = htime;
                    c.endTime = c.time;
                    c.hitSound = static_cast<int>(std::strtol(tokSpans[4].ptr, nullptr, 10));
                    c.comboNumber = currentComboNum;
                    c.colorIndex = currentColorIdx;
                    c.state = NOT_HIT;
                    c.isSlider = isSlider;
                    c.isSpinner = isSpinner;
                    c.isHold = isHold;

                    if (isHold && tokSpans.size() >= 6) {
                        c.endTime = std::max(c.time + 30, static_cast<int>(std::strtol(tokSpans[5].ptr, nullptr, 10)));
                    } else if (isSpinner && tokSpans.size() >= 6) {
                        c.x = 256.0f;
                        c.y = 192.0f;
                        c.endTime = std::max(c.time + 100, static_cast<int>(std::strtol(tokSpans[5].ptr, nullptr, 10)));
                        float durSec = static_cast<float>(c.endTime - c.time) / 1000.0f;
                        c.spinnerRequiredRads = std::max(6.28f, durSec * 2.2f * 6.283185f);
                    } else if (isSlider && tokSpans.size() >= 8) {
                        const char* pCur = tokSpans[5].ptr;
                        const char* pEnd = tokSpans[5].ptr + tokSpans[5].len;
                        char curveType = (pCur < pEnd && *pCur != '|') ? *pCur : 'B';

                        ctrlPts.clear();
                        ctrlPts.push_back(Vec2(c.x, c.y));
                        while (pCur < pEnd && *pCur != '|') ++pCur;
                        while (pCur < pEnd) {
                            if (*pCur == '|') ++pCur;
                            if (pCur >= pEnd) break;
                            char* afterX = nullptr;
                            float px = std::strtof(pCur, &afterX);
                            if (afterX && afterX < pEnd && *afterX == ':') {
                                char* afterY = nullptr;
                                float py = std::strtof(afterX + 1, &afterY);
                                ctrlPts.push_back(Vec2(px, py));
                                pCur = (afterY && afterY <= pEnd) ? afterY : pEnd;
                            }
                            while (pCur < pEnd && *pCur != '|') ++pCur;
                        }

                        rawPoly.clear();
                        rawPoly.push_back(Vec2(c.x, c.y));

                        if (curveType == 'L') {
                            for (size_t i = 1; i < ctrlPts.size(); ++i) {
                                rawPoly.push_back(ctrlPts[i]);
                            }
                        } else if (curveType == 'P' && ctrlPts.size() == 3) {
                            appendCircularArc(ctrlPts[0], ctrlPts[1], ctrlPts[2], rawPoly);
                        } else if (curveType == 'C' && ctrlPts.size() >= 2) {
                            for (size_t i = 0; i + 1 < ctrlPts.size(); ++i) {
                                const Vec2& p0 = (i > 0) ? ctrlPts[i - 1] : ctrlPts[i];
                                const Vec2& p1 = ctrlPts[i];
                                const Vec2& p2 = ctrlPts[i + 1];
                                const Vec2& p3 = (i + 2 < ctrlPts.size()) ? ctrlPts[i + 2] : p2;
                                for (int s = 1; s <= 10; ++s) {
                                    rawPoly.push_back(evalCatmull(p0, p1, p2, p3, s / 10.0f));
                                }
                            }
                        } else {
                            bezSub.clear();
                            for (size_t i = 0; i < ctrlPts.size(); ++i) {
                                if (!bezSub.empty() && bezSub.back().x == ctrlPts[i].x && bezSub.back().y == ctrlPts[i].y) {
                                    if (bezSub.size() == 2) {
                                        rawPoly.push_back(bezSub.back());
                                    } else if (bezSub.size() > 2) {
                                        int steps = std::min(16, static_cast<int>(bezSub.size()) * 4);
                                        for (int s = 1; s <= steps; ++s) {
                                            rawPoly.push_back(evalBezier(bezSub, static_cast<float>(s) / steps));
                                        }
                                    }
                                    bezSub.clear();
                                }
                                bezSub.push_back(ctrlPts[i]);
                            }
                            if (bezSub.size() == 2) {
                                rawPoly.push_back(bezSub.back());
                            } else if (bezSub.size() > 2) {
                                int steps = std::min(16, static_cast<int>(bezSub.size()) * 4);
                                for (int s = 1; s <= steps; ++s) {
                                    rawPoly.push_back(evalBezier(bezSub, static_cast<float>(s) / steps));
                                }
                            }
                        }

                        c.repeats = std::max(1, static_cast<int>(std::strtol(tokSpans[6].ptr, nullptr, 10)));
                        c.pixelLength = std::strtof(tokSpans[7].ptr, nullptr);
                        c.sliderPath = resampleToLength(rawPoly, c.pixelLength);

                        if (tokSpans.size() >= 9 && tokSpans[8].len > 0) {
                            const char* eCur = tokSpans[8].ptr;
                            const char* eEnd = eCur + tokSpans[8].len;
                            while (eCur <= eEnd) {
                                char* afterE = nullptr;
                                int ehs = static_cast<int>(std::strtol(eCur, &afterE, 10));
                                c.edgeHitSounds.push_back(ehs);
                                if (!afterE || afterE >= eEnd) break;
                                const char* pipe = afterE;
                                while (pipe < eEnd && *pipe != '|') ++pipe;
                                if (pipe >= eEnd) break;
                                eCur = pipe + 1;
                            }
                        }

                        float beatLen = 333.33f;
                        float svMult = 1.0f;
                        getTimingAt(c.time, beatLen, svMult);

                        float safeSm = std::max(0.1f, diff.sliderMultiplier);
                        float safeSv = std::max(0.05f, svMult);
                        float slideDuration = (c.pixelLength / (100.0f * safeSm * safeSv)) * beatLen;
                        c.endTime = c.time + static_cast<int>(slideDuration * c.repeats);

                        float tickIntervalMs = (diff.sliderTickRate > 0.1f) ? (beatLen / diff.sliderTickRate) : beatLen;
                        if (tickIntervalMs >= 40.0f && slideDuration > tickIntervalMs * 1.15f) {
                            for (int rep = 0; rep < c.repeats; ++rep) {
                                int spanStart = c.time + static_cast<int>(rep * slideDuration);
                                int spanEnd   = c.time + static_cast<int>((rep + 1) * slideDuration);
                                for (float tOffset = tickIntervalMs; tOffset < slideDuration - 18.0f; tOffset += tickIntervalMs) {
                                    int tickTime = (rep % 2 == 0)
                                        ? (spanStart + static_cast<int>(tOffset))
                                        : (spanEnd - static_cast<int>(tOffset));
                                    Vec2 pos = c.getSliderBallPos(tickTime);
                                    c.sliderTicks.push_back(SliderTick(pos.x, pos.y, tickTime));
                                    maxPossibleCombo++;
                                }
                            }
                        }
                    }
                    circles.push_back(std::move(c));
                }
            }
        }

        diff.calculateDerivedValues();
        fullAudioPath = resolveAudioPath(folderPath, audioFilename);
        fullBackgroundPath = resolveBackgroundPath(folderPath, backgroundFilename);
        fullVideoPath = resolveVideoPath(folderPath, videoFilename);
        if (!strainSamples.empty()) {
            firstObjectTime = strainSamples.front().time;
            lastObjectTime = strainSamples.back().time;
        }
        starRating = computeStarRatingFromSamples(strainSamples, &strainGraph);

        if (!metadataOnly) {
            if (!timingPointsSorted) {
                std::stable_sort(timingPoints.begin(), timingPoints.end(), [](const TimingPoint& a, const TimingPoint& b) {
                    return a.time < b.time;
                });
            }
            applyStacking();

            // Auto-detección de descansos si existen huecos de más de 5.5 segundos entre notas
            if (circles.size() >= 2) {
                for (size_t i = 0; i + 1 < circles.size(); ++i) {
                    int gapStart = circles[i].endTime;
                    int gapEnd = circles[i + 1].time;
                    if (gapEnd - gapStart >= 5500) {
                        int bStart = gapStart + 500;
                        int bEnd = gapEnd - static_cast<int>(diff.preempt) - 500;
                        if (bEnd > bStart + 1800) {
                            bool covered = false;
                            for (const auto& brk : breaks) {
                                if (std::abs(brk.startTime - bStart) < 1500 || std::abs(brk.endTime - bEnd) < 1500) {
                                    covered = true;
                                    break;
                                }
                            }
                            if (!covered) {
                                breaks.push_back({bStart, bEnd});
                            }
                        }
                    }
                }
                std::sort(breaks.begin(), breaks.end(), [](const BreakPeriod& a, const BreakPeriod& b) {
                    return a.startTime < b.startTime;
                });
            }

            return !circles.empty();
        }
        return (circleCount + sliderCount + spinnerCount) > 0;
    }

    // Aplica modificadores de juego (EZ, HR, MR) sobre la dificultad y geometría
    void applyMods(uint32_t mods) {
        if (mods & MOD_EASY) { // MOD_EASY / MOD_EZ
            diff.cs *= 0.5f;
            diff.ar *= 0.5f;
            diff.od *= 0.5f;
            diff.hp *= 0.5f;
            diff.calculateDerivedValues();
        }
        if (mods & MOD_HARDROCK) { // MOD_HARDROCK / MOD_HR
            diff.cs = std::min(10.0f, diff.cs * 1.3f);
            diff.ar = std::min(10.0f, diff.ar * 1.4f);
            diff.od = std::min(10.0f, diff.od * 1.4f);
            diff.hp = std::min(10.0f, diff.hp * 1.4f);
            diff.calculateDerivedValues();

            for (auto& c : circles) {
                if (!c.isSpinner) {
                    c.y = 384.0f - c.y;
                    for (auto& pt : c.sliderPath) {
                        pt.y = 384.0f - pt.y;
                    }
                    for (auto& tk : c.sliderTicks) {
                        tk.y = 384.0f - tk.y;
                    }
                }
            }
        }
        if (mods & MOD_MR) { // MOD_MR (Mirror horizontal)
            for (auto& c : circles) {
                if (!c.isSpinner) {
                    c.x = 512.0f - c.x;
                    for (auto& pt : c.sliderPath) {
                        pt.x = 512.0f - pt.x;
                    }
                    for (auto& tk : c.sliderTicks) {
                        tk.x = 512.0f - tk.x;
                    }
                }
            }
        }
    }
};