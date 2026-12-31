#include "DirectDownloadScreen.hpp"
#include "backend/i18n/Localization.hpp"

namespace {

struct CategoryDef {
    const char* id;
    const char* label;
};

static const CategoryDef kCategories[6] = {
    {"popular",  "Popular"},
    {"anime",    "Anime"},
    {"jrock",    "J-Rock"},
    {"vocaloid", "Vocaloid"},
    {"game",     "Game"},
    {"tvsize",   "TV Size"}
};

static int s_selectedIndex = 0;
static int s_scrollOffset = 0;
static int s_categoryIndex = 0;
static bool s_initialized = false;

} // namespace

void runDirectDownloadScreen(AppContext& ctx) {
    ctx.audio.update();
    ctx.directDl.pollWorker();

    if (!s_initialized) {
        s_initialized = true;
        ctx.directDl.init(ctx.isNew3DS);
        if (!ctx.songMgr.searchQuery.empty() && ctx.directReturnState == STATE_SONG_SELECT) {
            ctx.directDl.startSearch(ctx.songMgr.searchQuery, ctx.settings.gameMode);
        } else {
            ctx.directDl.loadCategory(kCategories[s_categoryIndex].id);
        }
        s_selectedIndex = 0;
        s_scrollOffset = 0;
    }

    // Main-thread incremental import after extraction completes (avoids 32KB stack risk on worker)
    std::string importedFolder;
    uint32_t importedSetId = 0;
    if (ctx.directDl.takePendingImport(importedFolder, importedSetId)) {
        if (!importedFolder.empty()) {
            ctx.songMgr.addBeatmapFolder(importedFolder, &ctx.scoreMgr);
        }
        ctx.audio.playHitSound(2);
        ctx.directDl.refreshInstalledFlags();
    }

    DirectDlSnapshot snap = ctx.directDl.getSnapshot();
    bool busy = ctx.directDl.isBusy();
    int totalResults = static_cast<int>(snap.results.size());
    if (totalResults == 0) {
        s_selectedIndex = 0;
        s_scrollOffset = 0;
    } else if (s_selectedIndex >= totalResults) {
        s_selectedIndex = totalResults - 1;
    }
    if (s_selectedIndex < 0) s_selectedIndex = 0;

    auto leaveToReturnState = [&]() {
        ctx.directDl.cancel();
        ctx.directDl.pollWorker();
        if (ctx.directDl.anySongInstalledThisSession) {
            ctx.songMgr.initAndScan(&ctx.scoreMgr);
            ctx.directDl.anySongInstalledThisSession = false;
            ctx.selectedSet = 0;
            ctx.selectedDiff = 0;
        }
        s_initialized = false;
        ctx.audio.playHitSound(0);
        ctx.appState = (ctx.directReturnState == STATE_DIRECT_DOWNLOAD) ? STATE_MAIN_MENU : ctx.directReturnState;
        if (ctx.appState == STATE_SONG_SELECT) ctx.updateSongPreview();
    };

    auto openWifiHub = [&]() {
        if (ctx.directDl.isBusy()) {
            ctx.audio.playHitSound(4);
            return;
        }
        ctx.directDl.pollWorker();
        if (ctx.directDl.anySongInstalledThisSession) {
            ctx.songMgr.initAndScan(&ctx.scoreMgr);
            ctx.directDl.anySongInstalledThisSession = false;
        }
        s_initialized = false;
        ctx.audio.playHitSound(1);
        ctx.wifiReturnState = (ctx.directReturnState == STATE_DIRECT_DOWNLOAD) ? STATE_MAIN_MENU : ctx.directReturnState;
        ctx.wifiServer.start();
        ctx.appState = STATE_WIFI_TRANSFER;
    };

    auto triggerSearch = [&]() {
        if (busy) return;
        std::string q = ctx.directDl.lastQuery;
        if (ctx.editTextWithSwkbd(q, 48, LOC(STR_DIRECT_SEARCH))) {
            std::string trimmed = Beatmap::trim(q);
            uint32_t parsedId = DirectDownloader::parseSetId(trimmed);
            if (parsedId > 0 && trimmed.find(' ') == std::string::npos) {
                ctx.directDl.startDownload(parsedId, "", "Set #" + std::to_string(parsedId));
                ctx.audio.playHitSound(2);
            } else if (!trimmed.empty()) {
                s_selectedIndex = 0;
                s_scrollOffset = 0;
                ctx.directDl.startSearch(trimmed, ctx.settings.gameMode);
                ctx.audio.playHitSound(2);
            }
        } else {
            ctx.audio.playHitSound(0);
        }
    };

    auto triggerEnterId = [&]() {
        if (busy) return;
        std::string idText;
        if (ctx.editTextWithSwkbd(idText, 96, LOC(STR_DIRECT_ENTER_ID))) {
            uint32_t setId = DirectDownloader::parseSetId(Beatmap::trim(idText));
            if (setId > 0) {
                ctx.directDl.startDownload(setId, "", "Set #" + std::to_string(setId));
                ctx.audio.playHitSound(2);
            } else {
                ctx.audio.playHitSound(4);
            }
        } else {
            ctx.audio.playHitSound(0);
        }
    };

    auto triggerDownloadSelected = [&]() {
        if (busy || snap.results.empty()) return;
        const auto& r = snap.results[s_selectedIndex];
        ctx.directDl.startDownload(r.setId, r.artist, r.title);
        ctx.audio.playHitSound(2);
    };

    // 1. Physical Controls
    if (ctx.kDown & KEY_B) {
        if (busy) {
            ctx.directDl.cancel();
            ctx.audio.playHitSound(0);
        } else {
            leaveToReturnState();
            return;
        }
    }
    if (ctx.kDown & KEY_Y) {
        openWifiHub();
        return;
    }
    if (ctx.kDown & KEY_X) {
        triggerSearch();
    }
    if (ctx.kDown & KEY_START) {
        triggerEnterId();
    }
    if (ctx.kDown & KEY_A) {
        triggerDownloadSelected();
    }
    if (ctx.kNavDown & (KEY_DUP | KEY_CPAD_UP)) {
        if (s_selectedIndex > 0) {
            s_selectedIndex--;
            ctx.audio.playHitSound(0);
        }
    }
    if (ctx.kNavDown & (KEY_DDOWN | KEY_CPAD_DOWN)) {
        if (s_selectedIndex + 1 < totalResults) {
            s_selectedIndex++;
            ctx.audio.playHitSound(0);
        }
    }
    if (!busy && (ctx.kNavDown & (KEY_L | KEY_DLEFT))) {
        s_categoryIndex = (s_categoryIndex + 5) % 6;
        s_selectedIndex = 0;
        s_scrollOffset = 0;
        ctx.directDl.loadCategory(kCategories[s_categoryIndex].id);
        ctx.audio.playHitSound(1);
    }
    if (!busy && (ctx.kNavDown & (KEY_R | KEY_DRIGHT))) {
        s_categoryIndex = (s_categoryIndex + 1) % 6;
        s_selectedIndex = 0;
        s_scrollOffset = 0;
        ctx.directDl.loadCategory(kCategories[s_categoryIndex].id);
        ctx.audio.playHitSound(1);
    }

    const int kVisibleRows = 4;
    if (s_selectedIndex < s_scrollOffset) s_scrollOffset = s_selectedIndex;
    if (s_selectedIndex >= s_scrollOffset + kVisibleRows) s_scrollOffset = s_selectedIndex - kVisibleRows + 1;
    if (s_scrollOffset < 0) s_scrollOffset = 0;

    // 2. Touch Input
    if (ctx.touchJustDown) {
        float px = ctx.touch.px;
        float py = ctx.touch.py;

        // Top Search + ID/URL buttons (y: 4..26)
        if (py >= 4.0f && py <= 28.0f) {
            if (px >= 10.0f && px <= 198.0f) {
                triggerSearch();
            } else if (px >= 204.0f && px <= 310.0f) {
                triggerEnterId();
            }
        }
        // Category chips row (y: 31..53)
        else if (!busy && py >= 31.0f && py <= 55.0f) {
            float chipW = 48.0f;
            float gap = 2.4f;
            for (int c = 0; c < 6; ++c) {
                float cx = 10.0f + c * (chipW + gap);
                if (px >= cx && px <= cx + chipW) {
                    s_categoryIndex = c;
                    s_selectedIndex = 0;
                    s_scrollOffset = 0;
                    ctx.directDl.loadCategory(kCategories[c].id);
                    ctx.audio.playHitSound(1);
                    break;
                }
            }
        }
        // Beatmap list rows (y: 59..195)
        else if (py >= 59.0f && py <= 195.0f) {
            for (int r = 0; r < kVisibleRows; ++r) {
                int idx = s_scrollOffset + r;
                if (idx >= totalResults) break;
                float ry = 59.0f + r * 34.0f;
                if (py >= ry && py <= ry + 31.0f) {
                    if (idx == s_selectedIndex) {
                        triggerDownloadSelected();
                    } else {
                        s_selectedIndex = idx;
                        ctx.audio.playHitSound(0);
                    }
                    break;
                }
            }
        }
        // Bottom action bar (y: 199..236)
        else if (py >= 199.0f && py <= 236.0f) {
            if (px >= 10.0f && px <= 116.0f) {
                triggerDownloadSelected();
            } else if (px >= 122.0f && px <= 214.0f) {
                if (busy) {
                    ctx.directDl.cancel();
                    ctx.audio.playHitSound(0);
                } else {
                    leaveToReturnState();
                    return;
                }
            } else if (px >= 220.0f && px <= 310.0f) {
                openWifiHub();
                return;
            }
        }
    }

    // Re-read snapshot in case touch triggered a state change
    snap = ctx.directDl.getSnapshot();
    busy = ctx.directDl.isBusy();

    // 3. Render Top Screen (400x240)
    C3D_FrameBegin(C3D_FRAME_SYNCDRAW);
    for (int eye = 0; eye < (ctx.stereoActive ? 2 : 1); ++eye) {
        C3D_RenderTarget* curTop = (eye == 0) ? ctx.topScreen : ctx.topScreenRight;
        float eyeSign = ctx.stereoActive ? ((eye == 0) ? 1.0f : -1.0f) : 0.0f;
        float dCard = eyeSign * ctx.slider3D * 2.5f;

        C2D_TargetClear(curTop, ctx.clrBgDark);
        ctx.beginTopScene(curTop);

        Ui::backdrop(400.0f, 240.0f, static_cast<float>(ctx.animTick), Ui::rgba(15, 11, 26), Ui::rgba(8, 6, 16), ctx.clrPrimary, 0.01f);

        // Header
        Ui::gradV(0.0f, 0.0f, 400.0f, 26.0f, 0.10f, Ui::rgba(27, 20, 45, 255), Ui::rgba(20, 15, 34, 255));
        C2D_DrawRectSolid(0.0f, 25.0f, 0.15f, 400.0f, 1.0f, Ui::rgba(0, 229, 255));
        Ui::slantRectGrad(8.0f + dCard, 3.5f, 82.0f, 19.0f, -4.0f, 0.25f, Ui::rgba(255, 42, 133), Ui::rgba(215, 25, 105));
        drawCenteredTextWithShadowFit(ctx.textBuf, 49.0f + dCard, 13.0f, 0.36f, ctx.clrWhite, "Circl3DS", 72.0f, 0.30f);
        drawTextWithShadowFit(ctx.textBuf, 98.0f + dCard, 6.0f, 0.38f, ctx.clrWhite, LOC(STR_DIRECT_TITLE), 232.0f, 0.30f);

        int wifiSig = std::min(3, static_cast<int>(osGetWifiStrength()));
        Ui::pill(342.0f + dCard, 4.0f, 50.0f, 18.0f, 0.25f, Ui::rgba(25, 22, 42, 230));
        renderWifiBars(358.0f + dCard, 7.0f, wifiSig, Ui::rgba(74, 222, 128), Ui::rgba(80, 75, 100));

        // Details card for selected beatmap
        Ui::panel(10.0f + dCard, 32.0f, 380.0f, 92.0f, 0.20f, Ui::rgba(18, 22, 40, 245), Ui::rgba(0, 229, 255));
        if (!snap.results.empty() && s_selectedIndex >= 0 && s_selectedIndex < static_cast<int>(snap.results.size())) {
            const auto& sel = snap.results[s_selectedIndex];
            drawTextWithShadowFit(ctx.textBuf, 20.0f + dCard, 40.0f, 0.48f, ctx.clrWhite, sel.title.c_str(), 290.0f, 0.25f);
            drawTextFit(ctx.textBuf, 20.0f + dCard, 64.0f, 0.36f, Ui::rgba(185, 180, 210), sel.artist.c_str(), 290.0f, 0.25f);

            char metaLine[128];
            if (sel.maxStars > 0.0f) {
                std::snprintf(metaLine, sizeof(metaLine), "Set #%lu  ·  Mapper: %s  ·  %.2f*",
                              static_cast<unsigned long>(sel.setId), sel.creator.c_str(), sel.maxStars);
            } else {
                std::snprintf(metaLine, sizeof(metaLine), "Set #%lu  ·  Mapper: %s",
                              static_cast<unsigned long>(sel.setId), sel.creator.c_str());
            }
            drawTextFit(ctx.textBuf, 20.0f + dCard, 84.0f, 0.34f, Ui::rgba(0, 229, 255), metaLine, 356.0f, 0.25f);

            if (sel.bpm > 0.0f) {
                char bpmBuf[24];
                std::snprintf(bpmBuf, sizeof(bpmBuf), "%.0f BPM", sel.bpm);
                drawTextFit(ctx.textBuf, 20.0f + dCard, 102.0f, 0.34f, Ui::rgba(255, 209, 102), bpmBuf, 120.0f, 0.25f);
            }

            if (sel.installed) {
                Ui::pill(314.0f + dCard, 39.0f, 66.0f, 19.0f, 0.26f, Ui::rgba(20, 62, 38, 240));
                drawRectOutline(314.0f + dCard, 39.0f, 66.0f, 19.0f, 1.0f, Ui::rgba(74, 222, 128), 0.27f);
                drawCenteredTextFit(ctx.textBuf, 347.0f + dCard, 48.5f, 0.34f, Ui::rgba(74, 222, 128), LOC(STR_DIRECT_INSTALLED), 58.0f, 0.28f);
            }
        } else {
            drawCenteredTextFit(ctx.textBuf, 200.0f + dCard, 78.0f, 0.38f, ctx.clrMuted, LOC(STR_DIRECT_ENTER_ID), 350.0f, 0.25f);
        }

        // Progress / Status Panel
        u32 statusBorder = (snap.state == DDL_FAILED) ? Ui::rgba(255, 90, 110)
                         : ((snap.state == DDL_COMPLETE) ? Ui::rgba(74, 222, 128) : Ui::rgba(0, 229, 255));
        Ui::panel(10.0f + dCard, 130.0f, 380.0f, 76.0f, 0.20f, Ui::rgba(13, 17, 31, 250), statusBorder);

        const char* statusLine = snap.statusMsg.empty()
            ? (snap.usingFallbackCatalog ? kCategories[s_categoryIndex].label : ctx.directDl.lastQuery.c_str())
            : snap.statusMsg.c_str();
        drawTextWithShadowFit(ctx.textBuf, 20.0f + dCard, 137.0f, 0.35f,
                              (snap.state == DDL_FAILED) ? Ui::rgba(255, 130, 145) : ctx.clrWhite,
                              statusLine, 268.0f, 0.25f);

        if (!snap.activeMirror.empty()) {
            drawRightAlignedTextFit(ctx.textBuf, 380.0f + dCard, 137.0f, 0.33f, Ui::rgba(255, 209, 102), snap.activeMirror.c_str(), 96.0f, 0.25f);
        }

        Ui::statBar(20.0f + dCard, 159.0f, 360.0f, 12.0f, 0.28f,
                    (snap.state == DDL_COMPLETE) ? 1.0f : snap.progress,
                    (snap.state == DDL_COMPLETE) ? Ui::rgba(74, 222, 128) : Ui::rgba(0, 229, 255));

        if (snap.state == DDL_DOWNLOADING || snap.state == DDL_EXTRACTING) {
            char dlStats[96];
            float mbRecv = static_cast<float>(snap.bytesReceived) / (1024.0f * 1024.0f);
            float mbTot = static_cast<float>(snap.totalBytes) / (1024.0f * 1024.0f);
            if (snap.totalBytes > 0) {
                std::snprintf(dlStats, sizeof(dlStats), "%.2f / %.2f MB (%.0f%%)  ·  %.0f KB/s",
                              mbRecv, mbTot, snap.progress * 100.0f, snap.speedKbps);
            } else {
                std::snprintf(dlStats, sizeof(dlStats), "%.2f MB  ·  %.0f KB/s", mbRecv, snap.speedKbps);
            }
            drawTextFit(ctx.textBuf, 20.0f + dCard, 178.0f, 0.34f, Ui::rgba(0, 229, 255), dlStats, 360.0f, 0.25f);
        } else if (snap.state == DDL_FAILED) {
            drawTextFit(ctx.textBuf, 20.0f + dCard, 178.0f, 0.33f, Ui::rgba(255, 209, 102),
                        snap.errorMsg.empty() ? LOC(STR_DIRECT_WIFI_FALLBACK) : snap.errorMsg.c_str(), 360.0f, 0.25f);
        } else {
            drawTextFit(ctx.textBuf, 20.0f + dCard, 178.0f, 0.33f, ctx.clrMuted, LOC(STR_DIRECT_WIFI_FALLBACK), 360.0f, 0.25f);
        }

        // Top Footer
        Ui::gradV(0.0f, 214.0f, 400.0f, 26.0f, 0.30f, Ui::rgba(14, 11, 26, 120), Ui::rgba(14, 11, 26, 250));
        float byY = 219.0f;
        drawKeyBadge(ctx.textBuf, 8.0f + dCard, byY, "A", "Download", Ui::rgba(0, 229, 255), Ui::rgba(255, 255, 255), 0.85f, 58.0f);
        drawKeyBadge(ctx.textBuf, 102.0f + dCard, byY, "X", LOC(STR_SEARCH), Ui::rgba(255, 209, 102), Ui::rgba(255, 255, 255), 0.85f, 52.0f);
        drawKeyBadge(ctx.textBuf, 190.0f + dCard, byY, "Y", "Wi-Fi", Ui::rgba(74, 222, 128), Ui::rgba(255, 255, 255), 0.85f, 44.0f);
        drawKeyBadge(ctx.textBuf, 268.0f + dCard, byY, "L/R", "Cat", Ui::rgba(180, 110, 255), Ui::rgba(255, 255, 255), 0.85f, 34.0f);
        drawKeyBadge(ctx.textBuf, 340.0f + dCard, byY, "B", busy ? "Stop" : LOC(STR_BACK), Ui::rgba(148, 163, 184), Ui::rgba(255, 255, 255), 0.85f, 38.0f);

        Ui::drawTransition(400.0f, 240.0f, ctx.screenFade, ctx.clrPrimary);
    }

    // 4. Render Bottom Screen (320x240 Touch)
    C2D_TargetClear(ctx.bottomScreen, ctx.clrTabletBg);
    ctx.beginBottomScene();
    Ui::backdrop(320.0f, 240.0f, static_cast<float>(ctx.animTick), Ui::rgba(15, 11, 26), Ui::rgba(8, 6, 16), ctx.clrPrimary, 0.02f);

    // Search + ID/URL buttons
    Ui::button(10.0f, 4.0f, 188.0f, 24.0f, 0.20f, Ui::rgba(22, 28, 48), Ui::rgba(0, 229, 255), false);
    drawCenteredTextWithShadowFit(ctx.textBuf, 104.0f, 16.0f, 0.34f, ctx.clrWhite,
                                  ctx.directDl.lastQuery.empty() ? LOC(STR_DIRECT_SEARCH) : ctx.directDl.lastQuery.c_str(), 174.0f, 0.25f);

    Ui::button(204.0f, 4.0f, 106.0f, 24.0f, 0.20f, Ui::rgba(36, 26, 48), Ui::rgba(255, 209, 102), false);
    drawCenteredTextWithShadowFit(ctx.textBuf, 257.0f, 16.0f, 0.34f, Ui::rgba(255, 209, 102), "ID / URL", 94.0f, 0.25f);

    // Category chips
    float chipW = 48.0f;
    float gap = 2.4f;
    for (int c = 0; c < 6; ++c) {
        float cx = 10.0f + c * (chipW + gap);
        bool active = (c == s_categoryIndex && snap.usingFallbackCatalog);
        Ui::panel(cx, 32.0f, chipW, 22.0f, 0.20f, active ? Ui::rgba(0, 229, 255) : Ui::rgba(22, 24, 42), active ? Ui::rgba(255, 255, 255) : 0);
        drawCenteredTextFit(ctx.textBuf, cx + chipW * 0.5f, 43.0f, 0.33f, active ? Ui::rgba(0, 0, 0, 240) : ctx.clrMuted, kCategories[c].label, chipW - 4.0f, 0.25f);
    }

    // Results list (4 rows)
    if (snap.results.empty()) {
        Ui::panel(10.0f, 59.0f, 300.0f, 134.0f, 0.18f, Ui::rgba(18, 22, 38, 235), Ui::rgba(45, 38, 65));
        drawCenteredTextFit(ctx.textBuf, 160.0f, 126.0f, 0.36f, ctx.clrMuted, LOC(STR_DIRECT_EMPTY_ERR), 280.0f, 0.25f);
    } else {
        for (int r = 0; r < kVisibleRows; ++r) {
            int idx = s_scrollOffset + r;
            if (idx >= totalResults) break;
            const auto& item = snap.results[idx];
            bool isSel = (idx == s_selectedIndex);
            float ry = 59.0f + r * 34.0f;
            Ui::panel(10.0f, ry, 300.0f, 31.0f, 0.20f,
                      isSel ? Ui::rgba(24, 38, 62, 250) : Ui::rgba(18, 22, 38, 235),
                      isSel ? Ui::rgba(0, 229, 255) : Ui::rgba(45, 38, 65));

            drawTextWithShadowFit(ctx.textBuf, 16.0f, ry + 2.0f, 0.36f, ctx.clrWhite, item.title.c_str(), item.installed ? 226.0f : 284.0f, 0.25f);
            drawTextFit(ctx.textBuf, 16.0f, ry + 16.0f, 0.32f, Ui::rgba(170, 165, 200), item.artist.c_str(), item.installed ? 226.0f : 284.0f, 0.25f);

            if (item.installed) {
                Ui::pill(250.0f, ry + 6.0f, 54.0f, 18.0f, 0.25f, Ui::rgba(20, 62, 38));
                drawCenteredTextFit(ctx.textBuf, 277.0f, ry + 15.0f, 0.32f, Ui::rgba(74, 222, 128), LOC(STR_DIRECT_INSTALLED), 48.0f, 0.28f);
            }
        }
    }

    // Bottom buttons
    Ui::button(10.0f, 199.0f, 106.0f, 35.0f, 0.20f, busy ? Ui::rgba(45, 45, 60) : Ui::rgba(0, 175, 215), Ui::rgba(160, 240, 255), !busy);
    drawCenteredTextWithShadowFit(ctx.textBuf, 63.0f, 216.5f, 0.36f, ctx.clrWhite, busy ? LOC(STR_DIRECT_DOWNLOADING) : "Download [A]", 94.0f, 0.25f);

    Ui::button(122.0f, 199.0f, 92.0f, 35.0f, 0.20f, Ui::rgba(48, 20, 30), Ui::rgba(255, 90, 110), false);
    drawCenteredTextWithShadowFit(ctx.textBuf, 168.0f, 216.5f, 0.36f, ctx.clrWhite, busy ? "Stop [B]" : LOC(STR_BACK), 82.0f, 0.25f);

    Ui::button(220.0f, 199.0f, 90.0f, 35.0f, 0.20f, Ui::rgba(20, 48, 34), Ui::rgba(74, 222, 128), false);
    drawCenteredTextWithShadowFit(ctx.textBuf, 265.0f, 216.5f, 0.36f, Ui::rgba(74, 222, 128), "Wi-Fi QR", 80.0f, 0.25f);

    if (ctx.isTouching) {
        Ui::glow(ctx.touch.px, ctx.touch.py, 0.95f, 10.0f, Ui::withAlpha(Ui::rgba(0, 229, 255), 130), 3);
        C2D_DrawCircleSolid(ctx.touch.px, ctx.touch.py, 0.96f, 4.0f, Ui::rgba(0, 229, 255));
    }
    Ui::drawTransition(320.0f, 240.0f, ctx.screenFade, ctx.clrPrimary);

    C3D_FrameEnd(0);
}
