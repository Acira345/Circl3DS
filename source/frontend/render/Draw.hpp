#pragma once
#include <3ds.h>
#include <citro2d.h>
#include <string>
#include "UiKit.hpp"

void drawRingZ(float x, float y, float z, float radius, float thickness, u32 color, int segments = 24);
void drawRing(float x, float y, float radius, float thickness, u32 color, int segments = 24, float z = 0.5f);
void drawRectOutline(float x, float y, float w, float h, float thickness, u32 color, float z = 0.5f);
void drawCachedTextParse(C2D_Text* outText, C2D_TextBuf buf, const char* str);
void resetDrawFrameTextCache();
void clearDrawStaticTextCache();
void shutdownDrawTextCache();

void setGlobalFontScaleMode(int mode);
int getGlobalFontScaleMode();
float normalizeReadableScale(float requestedScale);
float measureTextWidth(const char* str, float scale);
std::string truncateString(const std::string& str, size_t maxCodepoints);
std::string truncateTextToWidth(const std::string& str, float scale, float maxWidth);

void drawText(C2D_TextBuf buf, float x, float y, float scale, u32 color, const char* str, float z = 0.85f);
void drawCenteredText(C2D_TextBuf buf, float cx, float cy, float scale, u32 color, const char* str, float z = 0.85f);
void drawTextWithShadow(C2D_TextBuf buf, float x, float y, float scale, u32 color, const char* str, float z = 0.85f, u32 shadowColor = Ui::rgba(0, 0, 0, 220));
void drawCenteredTextWithShadow(C2D_TextBuf buf, float cx, float cy, float scale, u32 color, const char* str, float z = 0.85f, u32 shadowColor = Ui::rgba(0, 0, 0, 220));
void drawRightAlignedText(C2D_TextBuf buf, float rx, float y, float scale, u32 color, const char* str, float z = 0.85f);

void drawTextFit(C2D_TextBuf buf, float x, float y, float scale, u32 color, const char* str, float maxWidth, float z = 0.85f);
void drawCenteredTextFit(C2D_TextBuf buf, float cx, float cy, float scale, u32 color, const char* str, float maxWidth, float z = 0.85f);
void drawTextWithShadowFit(C2D_TextBuf buf, float x, float y, float scale, u32 color, const char* str, float maxWidth, float z = 0.85f, u32 shadowColor = Ui::rgba(0, 0, 0, 220));
void drawCenteredTextWithShadowFit(C2D_TextBuf buf, float cx, float cy, float scale, u32 color, const char* str, float maxWidth, float z = 0.85f, u32 shadowColor = Ui::rgba(0, 0, 0, 220));
void drawRightAlignedTextFit(C2D_TextBuf buf, float rx, float y, float scale, u32 color, const char* str, float maxWidth, float z = 0.85f);

void drawKeyBadge(C2D_TextBuf buf, float x, float y, const char* key, const char* label, u32 keyClr, u32 textClr = Ui::rgba(255, 255, 255), float z = 0.85f, float maxLabelW = 0.0f);
void drawReverseArrow(float cx, float cy, float targetX, float targetY, float size, u32 color, float z = 0.42f);
std::string formatScoreThousands(int score);
u32 getScoreGradeColor(const std::string& grade, u32 cursorClr);
void drawStatBar(C2D_TextBuf buf, float x, float y, const char* label, float val, u32 fillClr, u32 bgClr, u32 txtClr);
