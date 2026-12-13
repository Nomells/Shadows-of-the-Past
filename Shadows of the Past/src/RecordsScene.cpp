#include "RecordsScene.h"
#include "Config.h"
#include "raylib.h"
#include <string>

RecordsScene::RecordsScene(GameContext& c, SceneId& next)
    : ctx(c), nextScene(next) {
    records = SaveManager::loadRecords();
}

void RecordsScene::update(float dt) {
    (void)dt;
    if (IsKeyPressed(KEY_ESCAPE) || IsKeyPressed(KEY_ENTER))
        nextScene = SceneId::Menu;
}

void RecordsScene::draw() {
    ClearBackground(Color{ 5, 5, 8, 255 });

    int fs = 48;
    const char* title = "RECORDS";
    int tw = MeasureText(title, fs);
    DrawText(title, Config::SCREEN_WIDTH / 2 - tw / 2, 80, fs,
        Color{ 200, 180, 150, 255 });

    int y = 200;
    DrawText("#", 200, y, 18, GRAY);
    DrawText("Name", 260, y, 18, GRAY);
    DrawText("Score", 700, y, 18, GRAY);
    DrawText("Time", 880, y, 18, GRAY);
    DrawText("Keys", 1050, y, 18, GRAY);
    DrawText("Ending", 1180, y, 18, GRAY);
    y += 30;

    if (records.empty()) {
        DrawText("No records yet. Finish the game once.",
            Config::SCREEN_WIDTH / 2 - 200, y, 20, GRAY);
    }
    else {
        for (int i = 0; i < (int)records.size(); i++) {
            const auto& r = records[i];

            Color col = (i == 0) ? Color{ 230, 210, 160, 255 }
            : Color{ 200, 190, 170, 255 };

            DrawText(TextFormat("%d", i + 1), 200, y, 18, col);

            std::string name = r.name.empty() ? "Anonymous" : r.name;
            DrawText(name.c_str(), 260, y, 18, col);
            DrawText(TextFormat("%d", r.score), 700, y, 18, col);

            int mins = r.timeSec / 60;
            int secs = r.timeSec % 60;
            DrawText(TextFormat("%d:%02d", mins, secs),
                880, y, 18, col);

            DrawText(TextFormat("%d/3", r.keysFound), 1050, y, 18, col);
            DrawText(r.ending.c_str(), 1180, y, 18, col);

            y += 30;
        }
    }

    DrawText("Esc: back",
        Config::SCREEN_WIDTH / 2 - 40,
        Config::SCREEN_HEIGHT - 50, 18, GRAY);
}