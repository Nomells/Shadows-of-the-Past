#include "MenuScene.h"
#include "Config.h"
#include "raylib.h"
#include <string>

MenuScene::MenuScene(GameContext& c, SceneId& next)
    : ctx(c), nextScene(next) {
    hasSave = SaveManager::hasProgress();

    if (hasSave) {
        items.push_back("Continue");
        items.push_back("New Game");
    }
    else {
        items.push_back("New Game");
    }

    items.push_back("Settings");
    items.push_back("Records");
    items.push_back("Exit");
}

void MenuScene::update(float dt) {
    (void)dt;

    ctx.music.play();

    int n = (int)items.size();
    if (n == 0) return;

    if (IsKeyPressed(KEY_DOWN) || IsKeyPressed(KEY_S))
        selected = (selected + 1) % n;
    if (IsKeyPressed(KEY_UP) || IsKeyPressed(KEY_W))
        selected = (selected + n - 1) % n;

    if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE)) {
        const std::string& choice = items[selected];

        if (choice == "Continue") {
            ctx.loadSave = true;
            nextScene = SceneId::Gameplay;
        }
        else if (choice == "New Game") {
            SaveManager::deleteProgress();
            ctx.loadSave = false;
            nextScene = SceneId::Gameplay;
        }
        else if (choice == "Settings") {
            nextScene = SceneId::Settings;
        }
        else if (choice == "Records") {
            nextScene = SceneId::Records;
        }
        else if (choice == "Exit") {
            ctx.shouldQuit = true;
        }
    }
}

void MenuScene::draw() {
    ClearBackground(Color{ 5, 5, 8, 255 });

    int fs = 64;
    const char* title = "SHADOWS OF THE PAST";
    int tw = MeasureText(title, fs);
    DrawText(title, Config::SCREEN_WIDTH / 2 - tw / 2, 180, fs,
        Color{ 200, 180, 150, 255 });

    const char* sub = "a psychological horror";
    int sw = MeasureText(sub, 18);
    DrawText(sub, Config::SCREEN_WIDTH / 2 - sw / 2, 260, 18,
        Color{ 140, 120, 100, 255 });

    int mfs = 26;
    int startY = 380;

    for (int i = 0; i < (int)items.size(); i++) {
        Color col = (i == selected)
            ? Color{ 230, 210, 160, 255 }
        : Color{ 150, 140, 120, 255 };

        int w = MeasureText(items[i].c_str(), mfs);
        DrawText(items[i].c_str(),
            Config::SCREEN_WIDTH / 2 - w / 2,
            startY + i * 50, mfs, col);

        if (i == selected) {
            DrawText(">",
                Config::SCREEN_WIDTH / 2 - w / 2 - 30,
                startY + i * 50, mfs, col);
        }
    }

    const char* hint = "Arrows: navigate | Enter: select";
    int hw2 = MeasureText(hint, 16);
    DrawText(hint, Config::SCREEN_WIDTH / 2 - hw2 / 2,
        Config::SCREEN_HEIGHT - 40, 16, DARKGRAY);

    DrawFPS(10, 10);
}