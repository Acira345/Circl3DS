#include "Draw.hpp"
#include <cmath>
#include <cstring>
#include <cstdio>
#include <algorithm>
#include <unordered_map>

namespace {
    C2D_TextBuf s_staticTextBuf = nullptr;
    C2D_TextBuf s_measureBuf = nullptr;
    size_t s_staticGlyphCount = 0;
    std::unordered_map<std::string, C2D_Text> s_staticTextMap;
    std::unordered_map<std::string, C2D_Text> s_frameTextMap;
    C2D_TextBuf s_lastFrameBuf = nullptr;
    int s_fontScaleMode = 1; // 0 = Compact, 1 = Normal, 2 = Large

    inline size_t utf8CodepointLength(const std::string& str) {
        size_t count = 0;
        for (size_t i = 0; i < str.size(); ++i) {
            unsigned char c = static_cast<unsigned char>(str[i]);
            if ((c & 0xC0u) != 0x80u) {
                ++count;
            }
        }
        return count;
    }

    inline size_t utf8PrefixByteLen(const std::string& str, size_t maxCodepoints) {
        size_t count = 0;
        size_t i = 0;
        while (i < str.size()) {
            unsigned char c = static_cast<unsigned char>(str[i]);
            if ((c & 0xC0u) != 0x80u) {
                if (count >= maxCodepoints) break;
                ++count;
            }
            ++i;
        }
        return i;
    }

    float measureTextWidthRaw(const char* str, float rawScale) {
        if (!str || str[0] == '\0') return 0.0f;
        if (!s_measureBuf) {
            s_measureBuf = C2D_TextBufNew(1024);
        }
        if (!s_measureBuf) return 0.0f;
        C2D_TextBufClear(s_measureBuf);
        C2D_Text t;
        C2D_TextParse(&t, s_measureBuf, str);
        C2D_TextOptimize(&t);
        float w = 0.0f, h = 0.0f;
        C2D_TextGetDimensions(&t, rawScale, rawScale, &w, &h);
        return w;
    }

    std::string truncateTextToWidthRaw(const std::string& str, float rawScale, float maxWidth) {
        if (maxWidth <= 0.0f || str.empty()) return "";
        if (measureTextWidthRaw(str.c_str(), rawScale) <= maxWidth) return str;

        const std::string ellipsis = "...";
        if (measureTextWidthRaw(ellipsis.c_str(), rawScale) > maxWidth) return "";

        size_t totalCp = utf8CodepointLength(str);
        size_t lo = 0;
        size_t hi = totalCp;
        size_t best = 0;
        while (lo <= hi) {
            size_t mid = lo + (hi - lo) / 2;
            size_t byteLen = utf8PrefixByteLen(str, mid);
            std::string candidate = str.substr(0, byteLen) + ellipsis;
            if (measureTextWidthRaw(candidate.c_str(), rawScale) <= maxWidth) {
                best = mid;
                lo = mid + 1;
            } else {
                if (mid == 0) break;
                hi = mid - 1;
            }
        }
        return str.substr(0, utf8PrefixByteLen(str, best)) + ellipsis;
    }

    void drawTextRaw(C2D_TextBuf buf, float x, float y, float rawScale, u32 color, const char* str, float z) {
        if (!buf || !str || str[0] == '\0') return;
        C2D_Text text;
        drawCachedTextParse(&text, buf, str);
        float rx = std::round(x);
        float ry = std::round(y);
        C2D_DrawText(&text, C2D_WithColor, rx, ry, z, rawScale, rawScale, color);
    }

    void drawCenteredTextRaw(C2D_TextBuf buf, float cx, float cy, float rawScale, u32 color, const char* str, float z) {
        if (!buf || !str || str[0] == '\0') return;
        C2D_Text text;
        drawCachedTextParse(&text, buf, str);
        float w = 0.0f, h = 0.0f;
        C2D_TextGetDimensions(&text, rawScale, rawScale, &w, &h);
        float rx = std::round(cx - (w * 0.5f));
        float ry = std::round(cy - (h * 0.5f));
        C2D_DrawText(&text, C2D_WithColor, rx, ry, z, rawScale, rawScale, color);
    }

    void drawTextWithShadowRaw(C2D_TextBuf buf, float x, float y, float rawScale, u32 color, const char* str, float z, u32 shadowColor) {
        if (!buf || !str || str[0] == '\0') return;
        C2D_Text text;
        drawCachedTextParse(&text, buf, str);
        float rx = std::round(x);
        float ry = std::round(y);
        C2D_DrawText(&text, C2D_WithColor, rx + 1.0f, ry + 1.0f, z - 0.001f, rawScale, rawScale, shadowColor);
        C2D_DrawText(&text, C2D_WithColor, rx, ry, z, rawScale, rawScale, color);
    }

    void drawCenteredTextWithShadowRaw(C2D_TextBuf buf, float cx, float cy, float rawScale, u32 color, const char* str, float z, u32 shadowColor) {
        if (!buf || !str || str[0] == '\0') return;
        C2D_Text text;
        drawCachedTextParse(&text, buf, str);
        float w = 0.0f, h = 0.0f;
        C2D_TextGetDimensions(&text, rawScale, rawScale, &w, &h);
        float rx = std::round(cx - (w * 0.5f));
        float ry = std::round(cy - (h * 0.5f));
        C2D_DrawText(&text, C2D_WithColor, rx + 1.0f, ry + 1.0f, z - 0.001f, rawScale, rawScale, shadowColor);
        C2D_DrawText(&text, C2D_WithColor, rx, ry, z, rawScale, rawScale, color);
    }

    void drawRightAlignedTextRaw(C2D_TextBuf buf, float rx, float y, float rawScale, u32 color, const char* str, float z) {
        if (!buf || !str || str[0] == '\0') return;
        C2D_Text text;
        drawCachedTextParse(&text, buf, str);
        float w = 0.0f, h = 0.0f;
        C2D_TextGetDimensions(&text, rawScale, rawScale, &w, &h);
        float drawX = std::round(rx - w);
        float drawY = std::round(y);
        C2D_DrawText(&text, C2D_WithColor, drawX, drawY, z, rawScale, rawScale, color);
    }

    void fitText(const char* str, float requestedScale, float maxWidth, float& outRawScale, std::string& outStr) {
        float effScale = normalizeReadableScale(requestedScale);
        outStr = str ? str : "";
        outRawScale = effScale;
        if (maxWidth <= 0.0f || outStr.empty()) return;

        float w = measureTextWidthRaw(outStr.c_str(), effScale);
        if (w <= maxWidth) return;

        float minScale = std::min(effScale, 0.34f);
        float targetScale = effScale * (maxWidth / w);
        if (targetScale >= minScale) {
            outRawScale = targetScale;
        } else {
            outRawScale = minScale;
            outStr = truncateTextToWidthRaw(outStr, outRawScale, maxWidth);
        }
    }
}

void setGlobalFontScaleMode(int mode) {
    if (mode < 0) mode = 0;
    if (mode > 2) mode = 2;
    s_fontScaleMode = mode;
}

int getGlobalFontScaleMode() {
    return s_fontScaleMode;
}

float normalizeReadableScale(float requestedScale) {
    float clamped = std::max(0.20f, requestedScale);
    float lifted = (clamped < 0.48f)
        ? (0.36f + (clamped - 0.20f) * (0.12f / 0.28f))
        : clamped;

    float mult = 1.00f;
    if (s_fontScaleMode == 0) mult = 0.92f;
    else if (s_fontScaleMode == 2) mult = 1.12f;

    float effMult = (lifted > 0.65f) ? (1.0f + (mult - 1.0f) * 0.35f) : mult;
    return lifted * effMult;
}

float measureTextWidth(const char* str, float scale) {
    return measureTextWidthRaw(str, normalizeReadableScale(scale));
}

std::string truncateTextToWidth(const std::string& str, float scale, float maxWidth) {
    return truncateTextToWidthRaw(str, normalizeReadableScale(scale), maxWidth);
}

void resetDrawFrameTextCache() {
    s_frameTextMap.clear();
}

void clearDrawStaticTextCache() {
    s_frameTextMap.clear();
    s_staticTextMap.clear();
    if (s_staticTextBuf) {
        C2D_TextBufClear(s_staticTextBuf);
    }
    s_staticGlyphCount = 0;
}

void shutdownDrawTextCache() {
    s_frameTextMap.clear();
    s_staticTextMap.clear();
    if (s_staticTextBuf) {
        C2D_TextBufDelete(s_staticTextBuf);
        s_staticTextBuf = nullptr;
    }
    if (s_measureBuf) {
        C2D_TextBufDelete(s_measureBuf);
        s_measureBuf = nullptr;
    }
    s_staticGlyphCount = 0;
}

void drawCachedTextParse(C2D_Text* outText, C2D_TextBuf buf, const char* str) {
    if (!outText) return;
    const char* safeStr = str ? str : "";
    size_t len = std::strlen(safeStr);

    // 1. Caché estática entre fotogramas para etiquetas repetidas y números de combo cortos
    if (len > 0 && len <= 24) {
        auto it = s_staticTextMap.find(safeStr);
        if (it != s_staticTextMap.end()) {
            *outText = it->second;
            return;
        }
        if (!s_staticTextBuf) {
            s_staticTextBuf = C2D_TextBufNew(2048);
        }
        if (s_staticTextBuf && s_staticTextMap.size() < 160 && (s_staticGlyphCount + len + 4) < 1900) {
            C2D_Text t;
            C2D_TextParse(&t, s_staticTextBuf, safeStr);
            C2D_TextOptimize(&t);
            s_staticTextMap.emplace(safeStr, t);
            s_staticGlyphCount += len;
            *outText = t;
            return;
        }
    }

    // 2. Caché por fotograma (evita re-parsear el mismo HUD dos veces en modo 3D estereoscópico)
    if (buf) {
        if (s_lastFrameBuf != buf) {
            s_frameTextMap.clear();
            s_lastFrameBuf = buf;
        }
        if (len > 0 && len <= 96 && s_frameTextMap.size() < 96) {
            auto fit = s_frameTextMap.find(safeStr);
            if (fit != s_frameTextMap.end()) {
                *outText = fit->second;
                return;
            }
            C2D_Text t;
            C2D_TextParse(&t, buf, safeStr);
            C2D_TextOptimize(&t);
            s_frameTextMap.emplace(safeStr, t);
            *outText = t;
            return;
        }
    }

    C2D_TextParse(outText, buf, safeStr);
    C2D_TextOptimize(outText);
}

void drawRingZ(float x, float y, float z, float radius, float thickness, u32 color, int segments) {
    if (radius < 0.5f) return;
    int segs = std::max(12, std::min(segments, 36));
    const float step = (2.0f * static_cast<float>(M_PI)) / segs;
    const float cosS = std::cos(step);
    const float sinS = std::sin(step);
    float ux = 1.0f;
    float uy = 0.0f;
    float prevX = x + radius;
    float prevY = y;
    for (int i = 1; i < segs; ++i) {
        float nx = ux * cosS - uy * sinS;
        float ny = ux * sinS + uy * cosS;
        ux = nx;
        uy = ny;
        float curX = x + ux * radius;
        float curY = y + uy * radius;
        C2D_DrawLine(prevX, prevY, color, curX, curY, color, thickness, z);
        prevX = curX;
        prevY = curY;
    }
    C2D_DrawLine(prevX, prevY, color, x + radius, y, color, thickness, z);
}

void drawRing(float x, float y, float radius, float thickness, u32 color, int segments, float z) {
    drawRingZ(x, y, z, radius, thickness, color, segments);
}

void drawRectOutline(float x, float y, float w, float h, float thickness, u32 color, float z) {
    C2D_DrawLine(x, y, color, x + w, y, color, thickness, z);
    C2D_DrawLine(x + w, y, color, x + w, y + h, color, thickness, z);
    C2D_DrawLine(x + w, y + h, color, x, y + h, color, thickness, z);
    C2D_DrawLine(x, y + h, color, x, y, color, thickness, z);
}

void drawText(C2D_TextBuf buf, float x, float y, float scale, u32 color, const char* str, float z) {
    drawTextRaw(buf, x, y, normalizeReadableScale(scale), color, str, z);
}

void drawCenteredText(C2D_TextBuf buf, float cx, float cy, float scale, u32 color, const char* str, float z) {
    drawCenteredTextRaw(buf, cx, cy, normalizeReadableScale(scale), color, str, z);
}

void drawTextWithShadow(C2D_TextBuf buf, float x, float y, float scale, u32 color, const char* str, float z, u32 shadowColor) {
    drawTextWithShadowRaw(buf, x, y, normalizeReadableScale(scale), color, str, z, shadowColor);
}

void drawCenteredTextWithShadow(C2D_TextBuf buf, float cx, float cy, float scale, u32 color, const char* str, float z, u32 shadowColor) {
    drawCenteredTextWithShadowRaw(buf, cx, cy, normalizeReadableScale(scale), color, str, z, shadowColor);
}

void drawRightAlignedText(C2D_TextBuf buf, float rx, float y, float scale, u32 color, const char* str, float z) {
    drawRightAlignedTextRaw(buf, rx, y, normalizeReadableScale(scale), color, str, z);
}

void drawTextFit(C2D_TextBuf buf, float x, float y, float scale, u32 color, const char* str, float maxWidth, float z) {
    float rawScale = 0.0f;
    std::string fitted;
    fitText(str, scale, maxWidth, rawScale, fitted);
    drawTextRaw(buf, x, y, rawScale, color, fitted.c_str(), z);
}

void drawCenteredTextFit(C2D_TextBuf buf, float cx, float cy, float scale, u32 color, const char* str, float maxWidth, float z) {
    float rawScale = 0.0f;
    std::string fitted;
    fitText(str, scale, maxWidth, rawScale, fitted);
    drawCenteredTextRaw(buf, cx, cy, rawScale, color, fitted.c_str(), z);
}

void drawTextWithShadowFit(C2D_TextBuf buf, float x, float y, float scale, u32 color, const char* str, float maxWidth, float z, u32 shadowColor) {
    float rawScale = 0.0f;
    std::string fitted;
    fitText(str, scale, maxWidth, rawScale, fitted);
    drawTextWithShadowRaw(buf, x, y, rawScale, color, fitted.c_str(), z, shadowColor);
}

void drawCenteredTextWithShadowFit(C2D_TextBuf buf, float cx, float cy, float scale, u32 color, const char* str, float maxWidth, float z, u32 shadowColor) {
    float rawScale = 0.0f;
    std::string fitted;
    fitText(str, scale, maxWidth, rawScale, fitted);
    drawCenteredTextWithShadowRaw(buf, cx, cy, rawScale, color, fitted.c_str(), z, shadowColor);
}

void drawRightAlignedTextFit(C2D_TextBuf buf, float rx, float y, float scale, u32 color, const char* str, float maxWidth, float z) {
    float rawScale = 0.0f;
    std::string fitted;
    fitText(str, scale, maxWidth, rawScale, fitted);
    drawRightAlignedTextRaw(buf, rx, y, rawScale, color, fitted.c_str(), z);
}

void drawKeyBadge(C2D_TextBuf buf, float x, float y, const char* key, const char* label, u32 keyClr, u32 textClr, float z, float maxLabelW) {
    float rx = std::round(x);
    float ry = std::round(y);
    const char* safeKey = key ? key : "";
    int len = static_cast<int>(std::strlen(safeKey));
    float keyScale = (len > 3) ? 0.36f : 0.38f;
    float pillH = 17.0f;
    float kw = (len <= 1) ? 17.0f : std::round(std::max(20.0f, measureTextWidth(safeKey, keyScale) + 10.0f));
    float pillY = ry - 2.0f;
    Ui::pill(rx, pillY, kw, pillH, z - 0.005f, keyClr);
    drawCenteredText(buf, rx + kw * 0.5f, pillY + pillH * 0.5f, keyScale, Ui::rgba(0, 0, 0, 245), safeKey, z);
    if (label && label[0] != '\0') {
        if (maxLabelW > 0.0f) {
            drawTextWithShadowFit(buf, rx + kw + 4.0f, ry, 0.40f, textClr, label, maxLabelW, z);
        } else {
            drawTextWithShadow(buf, rx + kw + 4.0f, ry, 0.40f, textClr, label, z);
        }
    }
}

void drawReverseArrow(float cx, float cy, float targetX, float targetY, float size, u32 color, float z) {
    float angle = std::atan2(targetY - cy, targetX - cx);
    float tipX = cx + std::cos(angle) * (size * 0.48f);
    float tipY = cy + std::sin(angle) * (size * 0.48f);
    float wingAngle = 2.42f; // ~138 grados
    float w1X = tipX + std::cos(angle + wingAngle) * (size * 0.80f);
    float w1Y = tipY + std::sin(angle + wingAngle) * (size * 0.80f);
    float w2X = tipX + std::cos(angle - wingAngle) * (size * 0.80f);
    float w2Y = tipY + std::sin(angle - wingAngle) * (size * 0.80f);
    float notchX = cx - std::cos(angle) * (size * 0.05f);
    float notchY = cy - std::sin(angle) * (size * 0.05f);

    // Chevron solido estilizado de flecha de retorno
    C2D_DrawTriangle(tipX, tipY, color, w1X, w1Y, color, notchX, notchY, color, z);
    C2D_DrawTriangle(tipX, tipY, color, w2X, w2Y, color, notchX, notchY, color, z);
    C2D_DrawLine(w1X, w1Y, color, tipX, tipY, color, 2.2f, z + 0.0001f);
    C2D_DrawLine(w2X, w2Y, color, tipX, tipY, color, 2.2f, z + 0.0001f);
}

std::string truncateString(const std::string& str, size_t maxCodepoints) {
    if (utf8CodepointLength(str) <= maxCodepoints) return str;
    if (maxCodepoints <= 3) return str.substr(0, utf8PrefixByteLen(str, maxCodepoints));
    return str.substr(0, utf8PrefixByteLen(str, maxCodepoints - 3)) + "...";
}

std::string formatScoreThousands(int score) {
    std::string s = std::to_string(score);
    int n = static_cast<int>(s.length()) - 3;
    while (n > 0) {
        s.insert(n, ",");
        n -= 3;
    }
    return s;
}

u32 getScoreGradeColor(const std::string& grade, u32 cursorClr) {
    if (grade == "SS" || grade == "SSH") return Ui::rgba(255, 102, 171);
    if (grade == "S" || grade == "SH") return cursorClr;
    if (grade == "A") return Ui::rgba(110, 235, 110);
    if (grade == "B") return Ui::rgba(100, 180, 255);
    if (grade == "C") return Ui::rgba(195, 120, 255);
    return Ui::rgba(255, 80, 80);
}

void drawStatBar(C2D_TextBuf buf, float x, float y, const char* label, float val, u32 fillClr, u32 bgClr, u32 txtClr) {
    (void)bgClr;
    char str[32];
    std::snprintf(str, sizeof(str), "%s: %.1f", label, val);
    drawText(buf, x, y, 0.42f, txtClr, str);

    float barX = x + 58.0f;
    float barY = y + 3.0f;
    float barW = 92.0f;
    float barH = 6.5f;
    float fillRatio = std::max(0.0f, std::min(1.0f, val / 10.0f));

    Ui::statBar(barX, barY, barW, barH, 0.2f, fillRatio, fillClr);
}
