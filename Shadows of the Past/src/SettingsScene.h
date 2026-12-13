#pragma once
#include "Scene.h"
#include "GameContext.h"

class SettingsScene : public Scene {
public:
    GameContext& ctx;
    SceneId& nextScene;

    int selected = 0;
    const int ITEMS = 4;

    SettingsScene(GameContext& c, SceneId& next);

    void update(float dt) override;
    void draw() override;

private:
    void drawSlider(int y, const char* label, float value, bool active);
};