#include "SettingsScene.h"
#include "Config.h"
#include "raylib.h"
#include <algorithm>
#include <string>

SettingsScene::SettingsScene(GameContext& c, SceneId& next)
    : ctx(c), nextScene(next) {
}

void SettingsScene::update(float dt) {
    (void)dt;

    if (IsKeyPressed(KEY_DOWN) || IsKeyPressed(KEY_S))
        selected = (selected + 1) % ITEMS;
    if (IsKeyPressed(KEY_UP) || IsKeyPressed(KEY_W))
        selected = (selected + ITEMS - 1) % ITEMS;

    float step = 0.05f;

    if (selected == 0) {
        if (IsKeyPressed(KEY_LEFT) || IsKeyPressed(KEY_A))
            ctx.settings.masterVolume =
            std::max(0.0f, ctx.settings.masterVolume - step);
        if (IsKeyPressed(KEY_RIGHT) || IsKeyPressed(KEY_D))
            ctx.settings.masterVolume =
            std::min(1.0f, ctx.settings.masterVolume + step);
    }
    else if (selected == 1) {
        if (IsKeyPressed(KEY_LEFT) || IsKeyPressed(KEY_A))
            ctx.settings.sfxVolume =
            std::max(0.0f, ctx.settings.sfxVolume - step);
        if (IsKeyPressed(KEY_RIGHT) || IsKeyPressed(KEY_D))
            ctx.settings.sfxVolume =
            std::min(1.0f, ctx.settings.sfxVolume + step);
    }
    else if (selected == 2) {
        if (IsKeyPressed(KEY_LEFT) || IsKeyPressed(KEY_A) ||
            IsKeyPressed(KEY_RIGHT) || IsKeyPressed(KEY_D) ||
            IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE)) {

            ctx.settings.fullscreen = !ctx.settings.fullscreen;

            if (ctx.settings.fullscreen) {
                int m = GetCurrentMonitor();
                SetWindowSize(GetMonitorWidth(m), GetMonitorHeight(m));
                ToggleFullscreen();
            }
            else {
                ToggleFullscreen();
                SetWindowSize(Config::SCREEN_WIDTH, Config::SCREEN_HEIGHT);
            }
        }
    }
    else if (selected == 3) {
        if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE)) {
            SaveManager::saveSettings(ctx.settings);
            ctx.sounds.masterVolume = ctx.settings.masterVolume;
            ctx.sounds.sfxVolume = ctx.settings.sfxVolume;
            ctx.sounds.applyVolume();

            ctx.music.setVolume(ctx.settings.masterVolume *
                ctx.settings.musicVolume);

            nextScene = SceneId::Menu;
        }
    }

    if (IsKeyPressed(KEY_ESCAPE)) {
        SaveManager::saveSettings(ctx.settings);
        nextScene = SceneId::Menu;
    }
}

void SettingsScene::drawSlider(int y, const char* label,
    float value, bool active) {
    int x = 400, w = 500, h = 24;

    Color col = active ? Color{ 230, 210, 160, 255 }
    : Color{ 150, 140, 120, 255 };

    DrawText(label, x - 220, y, 22, col);

    DrawRectangle(x, y, w, h, Color{ 30, 30, 40, 255 });
    DrawRectangle(x, y, (int)(w * value), h, Color{ 130, 180, 220, 255 });
    DrawRectangleLines(x, y, w, h, Color{ 100, 100, 100, 255 });

    DrawText(TextFormat("%d%%", (int)(value * 100)),
        x + w + 20, y, 20, col);
}

void SettingsScene::draw() {
    ClearBackground(Color{ 5, 5, 8, 255 });

    int fs = 48;
    const char* title = "SETTINGS";
    int tw = MeasureText(title, fs);
    DrawText(title, Config::SCREEN_WIDTH / 2 - tw / 2, 100, fs,
        Color{ 200, 180, 150, 255 });

    drawSlider(250, "Master Volume", ctx.settings.masterVolume,
        selected == 0);
    drawSlider(330, "SFX Volume", ctx.settings.sfxVolume,
        selected == 1);

    Color fsCol = (selected == 2) ? Color{ 230, 210, 160, 255 }
    : Color{ 150, 140, 120, 255 };
    DrawText("Fullscreen", 180, 420, 22, fsCol);
    DrawText(ctx.settings.fullscreen ? "[ ON ]" : "[ OFF ]",
        420, 420, 22, fsCol);

    Color btnCol = (selected == 3) ? Color{ 230, 210, 160, 255 }
    : Color{ 150, 140, 120, 255 };
    const char* btn = "[ Save & Back ]";
    int bw = MeasureText(btn, 24);
    DrawText(btn, Config::SCREEN_WIDTH / 2 - bw / 2, 520, 24, btnCol);

    DrawText("Esc: back without saving",
        Config::SCREEN_WIDTH / 2 - 130,
        Config::SCREEN_HEIGHT - 60, 16, DARKGRAY);
}