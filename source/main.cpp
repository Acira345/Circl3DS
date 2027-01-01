#include <3ds.h>
#include <citro2d.h>
#include <cstdio>
#include <memory>
#include <new>
#include "AppContext.hpp"
#include "MainMenuScreen.hpp"
#include "WifiTransferScreen.hpp"
#include "SettingsScreen.hpp"
#include "SongSelectScreen.hpp"
#include "ResultsScreen.hpp"
#include "MultiBrowserScreen.hpp"
#include "MultiLobbyScreen.hpp"
#include "ModsSelectScreen.hpp"
#include "MultiResultsScreen.hpp"
#include "MultiSyncScreen.hpp"
#include "GameplayScreen.hpp"
#include "SplashScreen.hpp"
#include "ProfileScreen.hpp"
#include "DirectDownloadScreen.hpp"

// Aumentar pila del hilo principal en la 3DS a 256 KB (por defecto libctru asigna solo 32 KB)
extern "C" {
    u32 __stacksize__ = 0x40000;
}

static void showStartupErrorAndWait(const char* stage, Result romfsRes, Result acRes) {
    gfxSet3D(false);
    consoleInit(GFX_TOP, nullptr);
    std::printf("\n  Circl3DS Startup Error\n");
    std::printf("  ----------------------\n");
    std::printf("  Failed stage: %s\n", stage ? stage : "unknown");
    std::printf("  romfsInit:    0x%08lX\n", static_cast<unsigned long>(romfsRes));
    std::printf("  acInit:       0x%08lX\n\n", static_cast<unsigned long>(acRes));
    std::printf("  Press START to exit.\n");

    while (aptMainLoop()) {
        hidScanInput();
        if (hidKeysDown() & KEY_START) break;
        gfxFlushBuffers();
        gfxSwapBuffers();
        gspWaitForVBlank();
    }
}

int main(int argc, char* argv[]) {
    osSetSpeedupEnable(true); // Activar 804 MHz + Cache L2 en consolas New Nintendo 3DS / New 2DS XL
    gfxInitDefault();
    gfxSet3D(false);          // Se activa dinamicamente solo cuando el slider 3D fisico > 0

    Result romfsRes = romfsInit();
    bool romfsReady = R_SUCCEEDED(romfsRes);
    Result acRes = acInit();
    bool acReady = R_SUCCEEDED(acRes);

    bool c3dReady = C3D_Init(C3D_DEFAULT_CMDBUF_SIZE * 4);
    if (!c3dReady) {
        c3dReady = C3D_Init(C3D_DEFAULT_CMDBUF_SIZE);
    }

    bool c2dReady = false;
    if (c3dReady) {
        c2dReady = C2D_Init(C2D_DEFAULT_MAX_OBJECTS * 4);
        if (!c2dReady) {
            c2dReady = C2D_Init(C2D_DEFAULT_MAX_OBJECTS);
        }
        if (c2dReady) {
            C2D_Prepare();
        }
    }

    std::unique_ptr<AppContext> ctx(new (std::nothrow) AppContext());
    bool ctxOk = (c3dReady && c2dReady && ctx) ? ctx->init() : false;

    if (!c3dReady || !c2dReady || !ctx || !ctxOk) {
        const char* failStage = !c3dReady ? "C3D_Init"
            : (!c2dReady ? "C2D_Init"
            : (!ctx ? "AppContext alloc" : "AppContext::init"));
        if (ctx) {
            ctx->shutdown();
            ctx.reset();
        }
        if (c2dReady) C2D_Fini();
        if (c3dReady) C3D_Fini();
        showStartupErrorAndWait(failStage, romfsRes, acRes);
        if (acReady) acExit();
        if (romfsReady) romfsExit();
        gfxExit();
        osSetSpeedupEnable(false);
        return 1;
    }

    if (argc > 0 && argv && argv[0]) {
        ctx->updater.setExecutablePath(argv[0]);
    }
    runSplashScreen(*ctx);

    while (aptMainLoop()) {
        ctx->beginFrame();

        switch (ctx->appState) {
            case STATE_MAIN_MENU:
                runMainMenuScreen(*ctx);
                break;
            case STATE_WIFI_TRANSFER:
                runWifiTransferScreen(*ctx);
                break;
            case STATE_SETTINGS:
                runSettingsScreen(*ctx);
                break;
            case STATE_SONG_SELECT:
                runSongSelectScreen(*ctx);
                break;
            case STATE_RESULTS:
                runResultsScreen(*ctx);
                break;
            case STATE_MULTI_BROWSER:
                runMultiBrowserScreen(*ctx);
                break;
            case STATE_MULTI_LOBBY:
                runMultiLobbyScreen(*ctx);
                break;
            case STATE_MODS_SELECT:
                runModsSelectScreen(*ctx);
                break;
            case STATE_MULTI_RESULTS:
                runMultiResultsScreen(*ctx);
                break;
            case STATE_MULTI_SYNC:
                runMultiSyncScreen(*ctx);
                break;
            case STATE_PLAYING:
                runGameplayScreen(*ctx);
                break;
            case STATE_PROFILE:
                runProfileScreen(*ctx);
                break;
            case STATE_DIRECT_DOWNLOAD:
                runDirectDownloadScreen(*ctx);
                break;
        }

        if (ctx->shouldQuit) {
            break;
        }
    }

    ctx->shutdown();
    ctx.reset();
    C2D_Fini();
    C3D_Fini();
    if (acReady) acExit();
    if (romfsReady) romfsExit();
    gfxExit();
    osSetSpeedupEnable(false);
    return 0;
}
