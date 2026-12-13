#pragma once
#include "Scene.h"
#include "GameContext.h"
#include "SaveManager.h"
#include <vector>

class RecordsScene : public Scene {
public:
    GameContext& ctx;
    SceneId& nextScene;
    std::vector<RecordEntry> records;

    RecordsScene(GameContext& c, SceneId& next);

    void update(float dt) override;
    void draw() override;
};