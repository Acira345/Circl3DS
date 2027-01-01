#include "MultiBrowserScreen.hpp"
#include "backend/i18n/Localization.hpp"

void runMultiBrowserScreen(AppContext& ctx) {
    ctx.audio.update();
    if (ctx.settings.songPreview && !ctx.audio.isPreviewLoading() && ctx.audio.isSongFinished()) {
        ctx.rotateMenuSong();
    }
    ctx.multiMgr.updateBrowser();

    auto isOnlineMode = [&]() {
        return ctx.multiMgr.netMode == MultiNetworkMode::NET_MODE_ONLINE;
    };

    auto editOnlineServer = [&]() {
        std::string currentVal = ctx.settings.onlineServerHost;
        if (ctx.settings.onlineServerPort != 0 && ctx.settings.onlineServerPort != 34567) {
            currentVal += ":" + std::to_string(ctx.settings.onlineServerPort);
        }
        std::string edited = currentVal;
        if (ctx.editTextWithSwkbd(edited, 63, "host[:port]")) {
            std::string newHost = Beatmap::trim(edited);
            uint16_t newPort = ctx.settings.onlineServerPort;
            size_t colonPos = newHost.rfind(':');
            if (colonPos != std::string::npos && newHost.find(':') == colonPos) {
                std::string portStr = Beatmap::trim(newHost.substr(colonPos + 1));
                char* endPtr = nullptr;
                long parsed = std::strtol(portStr.c_str(), &endPtr, 10);
                if (endPtr != portStr.c_str() && *endPtr == '\0' && parsed >= 1 && parsed <= 65535) {
                    newPort = static_cast<uint16_t>(parsed);
                    newHost = Beatmap::trim(newHost.substr(0, colonPos));
                }
            }
            ctx.settings.onlineServerHost = newHost;
            ctx.settings.onlineServerPort = newPort;
            ctx.settings.clampValues();
            ctx.settings.save();
            ctx.multiMgr.setOnlineServer(ctx.settings.onlineServerHost, ctx.settings.onlineServerPort);
            ctx.multiMgr.startBrowser(ctx.sysUser);
            ctx.audio.playHitSound(2);
        } else {
            ctx.audio.playHitSound(0);
        }
    };

    auto tryCreateRoom = [&]() {
        QueuedBeatmap initMap;
        if (!ctx.songMgr.sets.empty()) {
            const auto& s = ctx.songMgr.sets[ctx.selectedSet % ctx.songMgr.sets.size()];
            if (!s.difficulties.empty()) {
                const auto& d = s.difficulties[ctx.selectedDiff % s.difficulties.size()];
                initMap = QueuedBeatmap(s.title, s.artist, d.version, d.creator, s.folderPath, d.osuPath, d.audioPath, d.starRating, d.getBPM(), 90, 0);
            }
        }
        ctx.multiMgr.setOnlineServer(ctx.settings.onlineServerHost, ctx.settings.onlineServerPort);
        if (ctx.multiMgr.startHost(ctx.sysUser, initMap)) {
            ctx.audio.playHitSound(2);
            ctx.appState = STATE_MULTI_LOBBY;
            return true;
        }
        ctx.audio.playHitSound(4);
        if (!ctx.multiMgr.inBrowserMode) {
            ctx.multiMgr.startBrowser(ctx.sysUser, true);
        }
        return false;
    };

    auto tryJoinSelected = [&]() {
        if (ctx.multiMgr.discoveredRooms.empty()) return false;
        int idx = ctx.multiMgr.selectedRoomIndex;
        if (idx < 0 || idx >= static_cast<int>(ctx.multiMgr.discoveredRooms.size())) return false;
        const auto& rm = ctx.multiMgr.discoveredRooms[idx];
        if (rm.playerCount >= rm.maxPlayers) {
            ctx.multiMgr.setToastNotice(LOC(STR_MULTI_ERR_ROOM_FULL), 3500);
            ctx.audio.playHitSound(4);
            return false;
        }
        ctx.multiMgr.setOnlineServer(ctx.settings.onlineServerHost, ctx.settings.onlineServerPort);
        if (ctx.multiMgr.joinSelectedRoom()) {
            ctx.audio.playHitSound(2);
            ctx.appState = STATE_MULTI_LOBBY;
            return true;
        }
        ctx.audio.playHitSound(4);
        if (!ctx.multiMgr.inBrowserMode) {
            ctx.multiMgr.startBrowser(ctx.sysUser, true);
        }
        return false;
    };

    // 1. Controles Físicos
    if (ctx.kDown & KEY_B) {
        ctx.audio.playHitSound(0);
        ctx.audio.setLoop(false);
        ctx.multiMgr.stop();
        ctx.appState = STATE_MAIN_MENU;
        return;
    }
    if (ctx.kDown & KEY_SELECT) {
        ctx.audio.playHitSound(1);
        ctx.multiMgr.setOnlineServer(ctx.settings.onlineServerHost, ctx.settings.onlineServerPort);
        ctx.multiMgr.toggleNetworkMode();
    }
    if ((ctx.kDown & KEY_START) && isOnlineMode()) {
        editOnlineServer();
        return;
    }
    if (ctx.kDown & KEY_Y) {
        ctx.audio.playHitSound(1);
        ctx.multiMgr.refreshBrowser();
    }
    if (ctx.kDown & KEY_X) {
        if (tryCreateRoom()) return;
    }
    if (ctx.kNavDown & (KEY_DUP | KEY_CPAD_UP)) {
        if (ctx.multiMgr.selectedRoomIndex > 0) {
            ctx.multiMgr.selectedRoomIndex--;
            ctx.audio.playHitSound(0);
        }
    }
    if (ctx.kNavDown & (KEY_DDOWN | KEY_CPAD_DOWN)) {
        if (ctx.multiMgr.selectedRoomIndex + 1 < static_cast<int>(ctx.multiMgr.discoveredRooms.size())) {
            ctx.multiMgr.selectedRoomIndex++;
            ctx.audio.playHitSound(0);
        }
    }
    if (ctx.kDown & KEY_A) {
        if (tryJoinSelected()) return;
    }

    bool isOnline = isOnlineMode();
    float listTop = isOnline ? 88.0f : 62.0f;
    float listCardStep = isOnline ? 34.0f : 42.0f;
    float listCardH = isOnline ? 31.0f : 38.0f;

    // 2. Entradas Táctiles
    if (ctx.touchJustDown) {
        // Selector de Modo de Red (UDS, LAN, ONLINE) en la barra táctil superior
        if (ctx.touch.py >= 32.0f && ctx.touch.py <= 58.0f) {
            if (ctx.touch.px >= 10.0f && ctx.touch.px <= 106.0f) {
                if (ctx.multiMgr.netMode != MultiNetworkMode::NET_MODE_UDS) {
                    ctx.audio.playHitSound(1);
                    ctx.multiMgr.setNetworkMode(MultiNetworkMode::NET_MODE_UDS);
                }
            } else if (ctx.touch.px >= 112.0f && ctx.touch.px <= 208.0f) {
                if (ctx.multiMgr.netMode != MultiNetworkMode::NET_MODE_LAN) {
                    ctx.audio.playHitSound(1);
                    ctx.multiMgr.setNetworkMode(MultiNetworkMode::NET_MODE_LAN);
                }
            } else if (ctx.touch.px >= 214.0f && ctx.touch.px <= 310.0f) {
                if (ctx.multiMgr.netMode != MultiNetworkMode::NET_MODE_ONLINE) {
                    ctx.audio.playHitSound(1);
                    ctx.multiMgr.setOnlineServer(ctx.settings.onlineServerHost, ctx.settings.onlineServerPort);
                    ctx.multiMgr.setNetworkMode(MultiNetworkMode::NET_MODE_ONLINE);
                }
            }
        }

        // Pill editable de servidor Online
        if (isOnline && ctx.touch.px >= 10.0f && ctx.touch.px <= 310.0f && ctx.touch.py >= 62.0f && ctx.touch.py <= 84.0f) {
            editOnlineServer();
            return;
        }

        // Tocar botón refrescar
        if (ctx.touch.px >= 238.0f && ctx.touch.px <= 312.0f && ctx.touch.py >= 4.0f && ctx.touch.py <= 28.0f) {
            ctx.audio.playHitSound(1);
            ctx.multiMgr.refreshBrowser();
        }

        // Tocar tarjetas de salas en la lista
        int startIdx = 0;
        if (ctx.multiMgr.selectedRoomIndex >= 3) startIdx = ctx.multiMgr.selectedRoomIndex - 2;
        for (int k = 0; k < 3 && (startIdx + k) < static_cast<int>(ctx.multiMgr.discoveredRooms.size()); ++k) {
            float cy = listTop + k * listCardStep;
            if (ctx.touch.px >= 10.0f && ctx.touch.px <= 310.0f && ctx.touch.py >= cy && ctx.touch.py <= cy + listCardH) {
                int idx = startIdx + k;
                if (ctx.multiMgr.selectedRoomIndex == idx) {
                    if (tryJoinSelected()) return;
                } else {
                    ctx.multiMgr.selectedRoomIndex = idx;
                    ctx.audio.playHitSound(1);
                }
            }
        }

        // Botón Volver [B] (inferior izquierdo)
        if (ctx.touch.px >= 10.0f && ctx.touch.px <= 86.0f && ctx.touch.py >= 196.0f && ctx.touch.py <= 234.0f) {
            ctx.audio.playHitSound(0);
            ctx.multiMgr.stop();
            ctx.appState = STATE_MAIN_MENU;
            return;
        }

        // Botón + CREAR SALA NUEVA [X] (inferior derecho)
        if (ctx.touch.px >= 94.0f && ctx.touch.px <= 310.0f && ctx.touch.py >= 196.0f && ctx.touch.py <= 234.0f) {
            if (tryCreateRoom()) return;
        }
    }

    // Recomputar métricas por si cambió netMode arriba
    isOnline = isOnlineMode();
    listTop = isOnline ? 88.0f : 62.0f;
    listCardStep = isOnline ? 34.0f : 42.0f;
    listCardH = isOnline ? 31.0f : 38.0f;
    bool serverUnconfigured = isOnline && (ctx.settings.onlineServerHost.empty() || ctx.settings.onlineServerHost == "127.0.0.1");
    int wifiBars = (ctx.multiMgr.netMode == MultiNetworkMode::NET_MODE_UDS)
        ? 3
        : std::min(3, static_cast<int>(osGetWifiStrength()));

    // 3. Renderizado Gráfico (Top & Bottom Screens)
    C3D_FrameBegin(C3D_FRAME_SYNCDRAW);

    for (int eye = 0; eye < (ctx.stereoActive ? 2 : 1); ++eye) {
        C3D_RenderTarget* curTop = (eye == 0) ? ctx.topScreen : ctx.topScreenRight;
        float eyeSign = ctx.stereoActive ? ((eye == 0) ? 1.0f : -1.0f) : 0.0f;
        C2D_TargetClear(curTop, ctx.clrBgDark);
        ctx.beginTopScene(curTop);
        auto depthShift = [&](float px) { return eyeSign * ctx.slider3D * px; };

        Ui::backdrop(400.0f, 240.0f, static_cast<float>(ctx.animTick), Ui::rgba(18, 14, 30), Ui::rgba(10, 8, 18), ctx.clrPrimary, 0.01f);

        // Barra Superior estilizada
        float dBar = depthShift(1.8f);
        Ui::slantRectGrad(8.0f + dBar, 4.0f, 82.0f, 20.0f, -4.0f, 0.25f, Ui::rgba(255, 42, 133), Ui::rgba(215, 25, 105));
        drawCenteredTextWithShadowFit(ctx.textBuf, 49.0f + dBar, 14.0f, 0.38f, ctx.clrWhite, "Circl3DS", 74.0f, 0.30f);

        const char* topTitle = (ctx.multiMgr.netMode == MultiNetworkMode::NET_MODE_UDS)
            ? LOC(STR_MULTI_TITLE_UDS)
            : (isOnline ? LOC(STR_MULTI_TITLE_ONLINE) : LOC(STR_MULTI_TITLE_LAN));
        drawTextWithShadowFit(ctx.textBuf, 98.0f + dBar, 8.0f, 0.40f, ctx.clrWhite, topTitle, isOnline ? 108.0f : 196.0f, 0.30f);

        if (isOnline) {
            char srvStatus[48];
            u32 srvClr;
            u32 srvBg;
            if (ctx.multiMgr.serverReachable) {
                std::snprintf(srvStatus, sizeof(srvStatus), LOC(STR_MULTI_SERVER_ONLINE_FMT), static_cast<unsigned int>(ctx.multiMgr.serverPingMs));
                srvClr = Ui::rgba(74, 222, 128);
                srvBg = Ui::rgba(14, 42, 28, 230);
            } else {
                std::snprintf(srvStatus, sizeof(srvStatus), "%s", LOC(STR_MULTI_SERVER_OFFLINE));
                srvClr = Ui::rgba(255, 110, 120);
                srvBg = Ui::rgba(46, 18, 24, 230);
            }
            Ui::pill(210.0f + dBar, 5.0f, 84.0f, 18.0f, 0.25f, srvBg);
            drawRectOutline(210.0f + dBar, 5.0f, 84.0f, 18.0f, 1.0f, srvClr, 0.26f);
            drawCenteredTextFit(ctx.textBuf, 252.0f + dBar, 14.0f, 0.34f, srvClr, srvStatus, 76.0f, 0.30f);
        }

        char roomBadge[32];
        std::snprintf(roomBadge, sizeof(roomBadge), LOC(STR_MULTI_ROOMS_COUNT), static_cast<int>(ctx.multiMgr.discoveredRooms.size()));
        Ui::pill(298.0f + dBar, 5.0f, 58.0f, 18.0f, 0.25f, Ui::rgba(0, 229, 255));
        drawCenteredTextFit(ctx.textBuf, 327.0f + dBar, 14.0f, 0.34f, Ui::rgba(0, 0, 0, 240), roomBadge, 52.0f, 0.30f);

        Ui::pill(360.0f + dBar, 5.0f, 32.0f, 18.0f, 0.25f, Ui::rgba(30, 25, 45, 220));
        renderWifiBars(370.0f + dBar, 8.0f, wifiBars, Ui::rgba(0, 229, 255), Ui::rgba(80, 80, 100));

        // Si no hay salas descubiertas
        if (ctx.multiMgr.discoveredRooms.empty()) {
            float radAnim = 16.0f + 12.0f * (0.5f + 0.5f * std::sin(ctx.animTick * 0.08f));
            float cx = 200.0f + depthShift(1.5f);
            float cy = 84.0f;
            Ui::glow(cx, cy, 0.15f, radAnim * 2.2f, Ui::rgba(0, 229, 255, 60), 4);
            Ui::panel(cx - 24.0f, cy - 24.0f, 48.0f, 48.0f, 0.20f, Ui::rgba(25, 22, 42, 235), Ui::rgba(0, 229, 255));
            renderWifiBars(cx - 9.0f, cy - 6.0f, wifiBars, Ui::rgba(0, 229, 255), Ui::rgba(70, 70, 95));

            if (ctx.multiMgr.netMode == MultiNetworkMode::NET_MODE_UDS) {
                drawCenteredTextFit(ctx.textBuf, cx, 124.0f, 0.42f, ctx.clrWhite, LOC(STR_MULTI_SEARCH_UDS), 372.0f, 0.25f);
                drawCenteredTextFit(ctx.textBuf, cx, 144.0f, 0.36f, ctx.clrMuted, LOC(STR_MULTI_NO_NET_REQ), 372.0f, 0.25f);
                drawCenteredTextFit(ctx.textBuf, cx, 164.0f, 0.36f, Ui::rgba(255, 209, 102), LOC(STR_MULTI_PRESS_X_CREATE), 372.0f, 0.25f);
                drawCenteredTextFit(ctx.textBuf, cx, 182.0f, 0.34f, ctx.clrMuted, LOC(STR_MULTI_ANY_JOIN), 372.0f, 0.25f);
            } else if (isOnline) {
                char hostPort[96];
                std::snprintf(hostPort, sizeof(hostPort), "%s:%u", ctx.settings.onlineServerHost.c_str(), static_cast<unsigned int>(ctx.settings.onlineServerPort));
                drawCenteredTextFit(ctx.textBuf, cx, 124.0f, 0.42f, ctx.clrWhite, LOC(STR_MULTI_SEARCHING_ONLINE), 372.0f, 0.25f);
                drawCenteredTextFit(ctx.textBuf, cx, 144.0f, 0.36f, Ui::rgba(0, 229, 255), hostPort, 372.0f, 0.25f);
                drawCenteredTextFit(ctx.textBuf, cx, 164.0f, 0.36f, Ui::rgba(255, 209, 102), LOC(STR_MULTI_PRESS_X_CREATE), 372.0f, 0.25f);
                drawCenteredTextFit(ctx.textBuf, cx, 182.0f, 0.34f, ctx.clrMuted, LOC(STR_MULTI_ROOM_WILL_APPEAR), 372.0f, 0.25f);
            } else {
                drawCenteredTextFit(ctx.textBuf, cx, 124.0f, 0.42f, ctx.clrWhite, LOC(STR_MULTI_SEARCH_LAN), 372.0f, 0.25f);
                drawCenteredTextFit(ctx.textBuf, cx, 144.0f, 0.36f, ctx.clrMuted, LOC(STR_MULTI_NO_ACTIVE_ROOMS), 372.0f, 0.25f);
                drawCenteredTextFit(ctx.textBuf, cx, 164.0f, 0.36f, Ui::rgba(255, 209, 102), LOC(STR_MULTI_PRESS_X_CREATE), 372.0f, 0.25f);
                drawCenteredTextFit(ctx.textBuf, cx, 182.0f, 0.34f, ctx.clrMuted, LOC(STR_MULTI_ROOM_WILL_APPEAR), 372.0f, 0.25f);
            }
        } else {
            // Columna Izquierda: Tarjetas de Salas (hasta 4 horizontales bien ordenadas)
            int startIdx = 0;
            if (ctx.multiMgr.selectedRoomIndex >= 4) startIdx = ctx.multiMgr.selectedRoomIndex - 3;
            for (int r = 0; r < 4 && (startIdx + r) < static_cast<int>(ctx.multiMgr.discoveredRooms.size()); ++r) {
                int idx = startIdx + r;
                const auto& rm = ctx.multiMgr.discoveredRooms[idx];
                bool isSel = (idx == ctx.multiMgr.selectedRoomIndex);
                float ry = 30.0f + r * 44.0f;
                float rx = 10.0f + depthShift(isSel ? 3.0f : 1.5f);
                float rw = 226.0f;
                float rh = 40.0f;

                u32 borderClr = isSel ? Ui::rgba(0, 229, 255) : Ui::rgba(45, 38, 65);
                u32 bgClr = isSel ? Ui::rgba(20, 34, 58, 255) : Ui::rgba(18, 22, 38, 230);
                Ui::panel(rx, ry, rw, rh, 0.20f, bgClr, borderClr);

                if (isSel) {
                    C2D_DrawRectSolid(rx, ry, 0.25f, 4.0f, rh, Ui::rgba(0, 229, 255));
                }

                drawTextWithShadowFit(ctx.textBuf, rx + 10.0f, ry + 4.0f, 0.38f, ctx.clrWhite, rm.roomTitle.c_str(), 126.0f, 0.25f);

                char subLine[96];
                std::snprintf(subLine, sizeof(subLine), "Host: %s · %s", rm.hostName.c_str(), rm.mapTitle.c_str());
                drawTextFit(ctx.textBuf, rx + 10.0f, ry + 22.0f, 0.34f, ctx.clrMuted, subLine, rw - 16.0f, 0.25f);

                char starsBuf[16];
                std::snprintf(starsBuf, sizeof(starsBuf), "%.2f*", rm.mapStars);
                u32 sClr = getStarRatingColor(rm.mapStars);
                Ui::pill(rx + 142.0f, ry + 4.0f, 40.0f, 15.0f, 0.26f, sClr);
                drawCenteredTextFit(ctx.textBuf, rx + 162.0f, ry + 11.5f, 0.34f, Ui::rgba(0, 0, 0, 240), starsBuf, 36.0f, 0.28f);

                char plyBuf[16];
                std::snprintf(plyBuf, sizeof(plyBuf), "%d/%d", rm.playerCount, rm.maxPlayers);
                u32 pClr = (rm.playerCount >= rm.maxPlayers) ? Ui::rgba(215, 50, 60) : Ui::rgba(74, 222, 128);
                Ui::pill(rx + rw - 38.0f, ry + 4.0f, 32.0f, 15.0f, 0.26f, pClr);
                drawCenteredTextFit(ctx.textBuf, rx + rw - 22.0f, ry + 11.5f, 0.34f, Ui::rgba(0, 0, 0, 240), plyBuf, 28.0f, 0.28f);
            }

            // Columna Derecha: Panel de Detalles de la Sala Seleccionada
            float px = 242.0f + depthShift(2.0f);
            float py = 30.0f;
            float pw = 148.0f;
            float ph = serverUnconfigured ? 160.0f : 176.0f;
            Ui::panel(px, py, pw, ph, 0.20f, Ui::rgba(13, 17, 31, 255), Ui::rgba(0, 229, 255));

            int selIdx = std::max(0, std::min(ctx.multiMgr.selectedRoomIndex, static_cast<int>(ctx.multiMgr.discoveredRooms.size()) - 1));
            const auto& selRm = ctx.multiMgr.discoveredRooms[selIdx];
            drawTextWithShadowFit(ctx.textBuf, px + 8.0f, py + 5.0f, 0.38f, Ui::rgba(0, 229, 255), LOC(STR_MULTI_DETAILS_HEADER), pw - 16.0f, 0.25f);
            drawTextFit(ctx.textBuf, px + 8.0f, py + 22.0f, 0.34f, ctx.clrWhite, ("Host: " + selRm.hostName).c_str(), pw - 16.0f, 0.25f);

            const char* wcStr = (selRm.winCondition == WIN_SCORE) ? LOC(STR_MULTI_WIN_SCORE) :
                                ((selRm.winCondition == WIN_ACCURACY) ? LOC(STR_MULTI_WIN_ACC) : LOC(STR_MULTI_WIN_COMBO));
            char ruleLine[64];
            std::snprintf(ruleLine, sizeof(ruleLine), LOC(STR_MULTI_RULE_FMT), wcStr);
            drawTextFit(ctx.textBuf, px + 8.0f, py + 37.0f, 0.34f, ctx.clrMuted, ruleLine, pw - 16.0f, 0.25f);

            const char* mmStr = (selRm.modMode == MODS_HOST_ONLY) ? "Host Only" : "FreeMod";
            char modsLine[64];
            std::snprintf(modsLine, sizeof(modsLine), "%s %s", LOC(STR_MULTI_MODS_LABEL), mmStr);
            drawTextFit(ctx.textBuf, px + 8.0f, py + 52.0f, 0.34f, ctx.clrMuted, modsLine, pw - 16.0f, 0.25f);

            drawTextFit(ctx.textBuf, px + 8.0f, py + 69.0f, 0.34f, Ui::rgba(255, 209, 102), LOC(STR_MULTI_ACTIVE_MAP), pw - 16.0f, 0.25f);
            drawTextWithShadowFit(ctx.textBuf, px + 8.0f, py + 84.0f, 0.36f, ctx.clrWhite, selRm.mapTitle.c_str(), pw - 16.0f, 0.25f);
            drawTextFit(ctx.textBuf, px + 8.0f, py + 99.0f, 0.33f, ctx.clrMuted, selRm.mapArtist.c_str(), pw - 16.0f, 0.25f);
            drawTextFit(ctx.textBuf, px + 8.0f, py + 113.0f, 0.33f, ctx.clrMuted, selRm.mapVersion.c_str(), pw - 16.0f, 0.25f);

            char pingStr[32];
            std::snprintf(pingStr, sizeof(pingStr), (selRm.mode == MultiNetworkMode::NET_MODE_UDS) ? LOC(STR_MULTI_PING_UDS_FMT) : ((selRm.mode == MultiNetworkMode::NET_MODE_ONLINE) ? LOC(STR_MULTI_PING_ONLINE_FMT) : LOC(STR_MULTI_PING_LAN_FMT)), selRm.pingMs);
            drawTextFit(ctx.textBuf, px + 8.0f, py + (serverUnconfigured ? 126.0f : 132.0f), 0.34f, Ui::rgba(74, 222, 128), pingStr, pw - 16.0f, 0.25f);

            const char* joinHint = (selRm.playerCount >= selRm.maxPlayers) ? LOC(STR_MULTI_ROOM_FULL) : LOC(STR_MULTI_TAP_ENTER);
            u32 hintClr = (selRm.playerCount >= selRm.maxPlayers) ? Ui::rgba(215, 50, 60) : Ui::rgba(0, 229, 255);
            float pillY = py + ph - 22.0f;
            Ui::pill(px + 8.0f, pillY, pw - 16.0f, 18.0f, 0.25f, Ui::rgba(20, 25, 45));
            drawCenteredTextFit(ctx.textBuf, px + pw * 0.5f, pillY + 9.0f, 0.34f, hintClr, joinHint, pw - 24.0f, 0.28f);
        }

        if (serverUnconfigured) {
            float dWarn = depthShift(2.2f);
            Ui::panel(10.0f + dWarn, 194.0f, 380.0f, 18.0f, 0.45f, Ui::rgba(52, 38, 12, 240), Ui::rgba(255, 209, 102));
            drawCenteredTextFit(ctx.textBuf, 200.0f + dWarn, 203.0f, 0.34f, Ui::rgba(255, 220, 130), LOC(STR_MULTI_SERVER_UNCONFIGURED), 368.0f, 0.48f);
        }

        // Barra Inferior de Atajos
        Ui::gradV(0.0f, 214.0f, 400.0f, 26.0f, 0.3f, Ui::rgba(14, 11, 26, 120), Ui::rgba(14, 11, 26, 250));
        float byY = 219.0f;
        drawKeyBadge(ctx.textBuf, 6.0f + dBar, byY, "A", LOC(STR_MULTI_BADGE_JOIN), Ui::rgba(0, 229, 255), Ui::rgba(255, 255, 255), 0.85f, 48.0f);
        drawKeyBadge(ctx.textBuf, 80.0f + dBar, byY, "X", LOC(STR_MULTI_BADGE_CREATE), Ui::rgba(255, 209, 102), Ui::rgba(255, 255, 255), 0.85f, 48.0f);
        drawKeyBadge(ctx.textBuf, 154.0f + dBar, byY, "Y", LOC(STR_MULTI_BADGE_REFRESH), Ui::rgba(74, 222, 128), Ui::rgba(255, 255, 255), 0.85f, 48.0f);
        drawKeyBadge(ctx.textBuf, 228.0f + dBar, byY, "SELECT", LOC(STR_MULTI_BADGE_NETMODE), Ui::rgba(255, 102, 170), Ui::rgba(255, 255, 255), 0.85f, 46.0f);
        drawKeyBadge(ctx.textBuf, 330.0f + dBar, byY, "B", LOC(STR_MULTI_BADGE_BACK), Ui::rgba(148, 163, 184), Ui::rgba(255, 255, 255), 0.85f, 44.0f);

        if (ctx.multiMgr.hasToastNotice()) {
            float dToast = depthShift(4.0f);
            Ui::panel(30.0f + dToast, 212.0f, 340.0f, 24.0f, 0.90f, Ui::rgba(180, 20, 40, 240), Ui::rgba(255, 100, 120));
            drawCenteredTextWithShadowFit(ctx.textBuf, 200.0f + dToast, 224.0f, 0.36f, Ui::rgba(255, 230, 230), ctx.multiMgr.toastNotice.c_str(), 326.0f, 0.95f);
        }

        Ui::drawTransition(400.0f, 240.0f, ctx.screenFade, ctx.clrPrimary);
    }

    // PANTALLA INFERIOR TÁCTIL (320x240)
    C2D_TargetClear(ctx.bottomScreen, ctx.clrTabletBg);
    ctx.beginBottomScene();

    Ui::backdrop(320.0f, 240.0f, static_cast<float>(ctx.animTick), Ui::rgba(15, 11, 26), Ui::rgba(10, 7, 18), ctx.clrPrimary, 0.02f);

    drawTextWithShadowFit(ctx.textBuf, 10.0f, 7.0f, 0.40f, Ui::rgba(0, 229, 255), LOC(STR_MULTI_BROWSER_TITLE), 222.0f, 0.20f);
    Ui::button(238.0f, 4.0f, 74.0f, 22.0f, 0.20f, Ui::rgba(22, 28, 48), Ui::rgba(0, 229, 255), false);
    drawCenteredTextWithShadowFit(ctx.textBuf, 275.0f, 15.0f, 0.34f, Ui::rgba(0, 229, 255), LOC(STR_MULTI_BADGE_REFRESH), 66.0f, 0.25f);

    // Selector Táctil de Modo de Red (3 Modos: UDS, LAN, ONLINE)
    bool isUds = (ctx.multiMgr.netMode == MultiNetworkMode::NET_MODE_UDS);
    bool isLan = (ctx.multiMgr.netMode == MultiNetworkMode::NET_MODE_LAN);

    Ui::panel(10.0f, 32.0f, 96.0f, 24.0f, 0.20f, isUds ? Ui::rgba(0, 229, 255) : Ui::rgba(20, 25, 45), isUds ? Ui::rgba(255, 255, 255) : 0);
    drawCenteredTextWithShadowFit(ctx.textBuf, 58.0f, 44.0f, 0.34f, isUds ? Ui::rgba(0, 0, 0, 240) : ctx.clrWhite, "UDS Local", 88.0f, 0.25f);

    Ui::panel(112.0f, 32.0f, 96.0f, 24.0f, 0.20f, isLan ? Ui::rgba(0, 229, 255) : Ui::rgba(20, 25, 45), isLan ? Ui::rgba(255, 255, 255) : 0);
    drawCenteredTextWithShadowFit(ctx.textBuf, 160.0f, 44.0f, 0.34f, isLan ? Ui::rgba(0, 0, 0, 240) : ctx.clrWhite, "Wi-Fi LAN", 88.0f, 0.25f);

    Ui::panel(214.0f, 32.0f, 96.0f, 24.0f, 0.20f, isOnline ? Ui::rgba(0, 229, 255) : Ui::rgba(20, 25, 45), isOnline ? Ui::rgba(255, 255, 255) : 0);
    drawCenteredTextWithShadowFit(ctx.textBuf, 262.0f, 44.0f, 0.34f, isOnline ? Ui::rgba(0, 0, 0, 240) : ctx.clrWhite, "Online Relay", 88.0f, 0.25f);

    if (isOnline) {
        u32 srvBorder = serverUnconfigured ? Ui::rgba(255, 209, 102) : Ui::rgba(0, 229, 255);
        u32 srvBg = serverUnconfigured ? Ui::rgba(46, 34, 14, 240) : Ui::rgba(18, 28, 48, 240);
        Ui::panel(10.0f, 62.0f, 300.0f, 22.0f, 0.20f, srvBg, srvBorder);
        char srvLine[96];
        std::snprintf(srvLine, sizeof(srvLine), "%s:%u", ctx.settings.onlineServerHost.c_str(), static_cast<unsigned int>(ctx.settings.onlineServerPort));
        drawTextFit(ctx.textBuf, 18.0f, 66.0f, 0.34f, ctx.clrWhite, srvLine, 198.0f, 0.25f);
        drawRightAlignedTextFit(ctx.textBuf, 302.0f, 66.0f, 0.33f, srvBorder, LOC(STR_MULTI_EDIT_SERVER), 86.0f, 0.25f);
    }

    // Lista táctil de salas encontradas
    if (ctx.multiMgr.discoveredRooms.empty()) {
        float boxH = 190.0f - listTop;
        Ui::panel(10.0f, listTop, 300.0f, boxH, 0.15f, Ui::rgba(18, 22, 38, 230), Ui::rgba(45, 38, 65));
        float midY = listTop + boxH * 0.5f;
        drawCenteredTextWithShadowFit(ctx.textBuf, 160.0f, midY - 12.0f, 0.38f, ctx.clrMuted, LOC(STR_MULTI_SEARCHING_NEARBY), 282.0f, 0.25f);
        drawCenteredTextWithShadowFit(ctx.textBuf, 160.0f, midY + 10.0f, 0.36f, Ui::rgba(255, 209, 102), LOC(STR_MULTI_CREATE_ROOM_PROMPT), 282.0f, 0.25f);
    } else {
        int startIdx = 0;
        if (ctx.multiMgr.selectedRoomIndex >= 3) startIdx = ctx.multiMgr.selectedRoomIndex - 2;
        for (int k = 0; k < 3 && (startIdx + k) < static_cast<int>(ctx.multiMgr.discoveredRooms.size()); ++k) {
            int idx = startIdx + k;
            float cy = listTop + k * listCardStep;
            bool isSel = (idx == ctx.multiMgr.selectedRoomIndex);
            const auto& rm = ctx.multiMgr.discoveredRooms[idx];

            u32 bColor = isSel ? Ui::rgba(0, 229, 255) : Ui::rgba(35, 30, 55);
            u32 cColor = isSel ? Ui::rgba(20, 34, 58) : Ui::rgba(18, 22, 38);
            Ui::panel(10.0f, cy, 300.0f, listCardH, 0.20f, cColor, bColor);

            drawTextWithShadowFit(ctx.textBuf, 18.0f, cy + (isOnline ? 2.0f : 4.0f), isOnline ? 0.36f : 0.38f, ctx.clrWhite, rm.roomTitle.c_str(), 234.0f, 0.25f);
            char infBuf[96];
            std::snprintf(infBuf, sizeof(infBuf), "Host: %s · %s", rm.hostName.c_str(), rm.mapTitle.c_str());
            drawTextFit(ctx.textBuf, 18.0f, cy + (isOnline ? 16.0f : 20.0f), 0.33f, ctx.clrMuted, infBuf, 234.0f, 0.25f);

            char plPill[16];
            std::snprintf(plPill, sizeof(plPill), "%d/%d", rm.playerCount, rm.maxPlayers);
            u32 fullClr = (rm.playerCount >= rm.maxPlayers) ? Ui::rgba(215, 50, 60) : (isSel ? Ui::rgba(0, 229, 255) : Ui::rgba(30, 40, 65));
            Ui::pill(258.0f, cy + (listCardH - 20.0f) * 0.5f, 44.0f, 20.0f, 0.25f, fullClr);
            drawCenteredTextFit(ctx.textBuf, 280.0f, cy + listCardH * 0.5f, 0.34f, (isSel && rm.playerCount < rm.maxPlayers) ? Ui::rgba(0, 0, 0, 240) : ctx.clrWhite, plPill, 38.0f, 0.28f);
        }
    }

    // Botones de acción inferior
    Ui::button(10.0f, 196.0f, 76.0f, 38.0f, 0.20f, Ui::rgba(28, 22, 38), Ui::rgba(148, 163, 184), false);
    drawCenteredTextWithShadowFit(ctx.textBuf, 48.0f, 215.0f, 0.36f, ctx.clrWhite, LOC(STR_MULTI_BACK_ARROW), 68.0f, 0.25f);

    Ui::button(94.0f, 196.0f, 216.0f, 38.0f, 0.20f, Ui::rgba(255, 209, 102), Ui::rgba(255, 240, 160), true);
    drawCenteredTextWithShadowFit(ctx.textBuf, 202.0f, 215.0f, 0.40f, Ui::rgba(0, 0, 0, 240), LOC(STR_MULTI_BTN_CREATE_ROOM), 200.0f, 0.25f);

    if (ctx.isTouching) {
        Ui::glow(ctx.touch.px, ctx.touch.py, 0.95f, 10.0f, Ui::withAlpha(Ui::rgba(0, 229, 255), 130), 3);
        C2D_DrawCircleSolid(ctx.touch.px, ctx.touch.py, 0.96f, 4.0f, Ui::rgba(0, 229, 255));
    }
    Ui::drawTransition(320.0f, 240.0f, ctx.screenFade, ctx.clrPrimary);

    C3D_FrameEnd(0);
}

