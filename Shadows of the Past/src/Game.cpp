#include "Game.h"
#include "Config.h"
#include "MenuScene.h"
#include "SettingsScene.h"
#include "RecordsScene.h"
#include "GameplayScene.h"
#include "raylib.h"

Game::Game() {
    InitWindow(Config::SCREEN_WIDTH, Config::SCREEN_HEIGHT,
        "Shadows of the Past");
    SetTargetFPS(Config::TARGET_FPS);

    SetExitKey(KEY_NULL);

    SaveManager::loadSettings(ctx.settings);

    if (ctx.settings.fullscreen) {
        int m = GetCurrentMonitor();
        SetWindowSize(GetMonitorWidth(m), GetMonitorHeight(m));
        ToggleFullscreen();
    }

    ctx.sounds.init();
    ctx.sounds.masterVolume = ctx.settings.masterVolume;
    ctx.sounds.sfxVolume = ctx.settings.sfxVolume;
    ctx.sounds.applyVolume();

    ctx.music.init();
    ctx.music.setVolume(ctx.settings.masterVolume * ctx.settings.musicVolume);
    ctx.music.play();

    switchScene(SceneId::Menu);
}

Game::~Game() {
    delete currentScene;
    ctx.sounds.shutdown();
    ctx.music.shutdown();
    CloseWindow();
}

void Game::switchScene(SceneId id) {
    delete currentScene;
    currentScene = nullptr;
    currentId = id;

    switch (id) {
    case SceneId::Menu:
        currentScene = new MenuScene(ctx, currentId);
        break;

    case SceneId::Settings:
        currentScene = new SettingsScene(ctx, currentId);
        break;

    case SceneId::Records:
        currentScene = new RecordsScene(ctx, currentId);
        break;

    case SceneId::Gameplay:
        currentScene = new GameplayScene(ctx, currentId);
        ctx.loadSave = false;
        break;
    }
}

void Game::run() {
    while (!ctx.shouldQuit) {
        float dt = GetFrameTime();
        if (dt > 0.05f) dt = 0.05f;

        if (WindowShouldClose()) {
            ctx.shouldQuit = true;
        }

        ctx.music.update();

        SceneId before = currentId;
        currentScene->update(dt);

        BeginDrawing();
        currentScene->draw();
        EndDrawing();

        if (currentId != before) {
            switchScene(currentId);
        }
    }
}