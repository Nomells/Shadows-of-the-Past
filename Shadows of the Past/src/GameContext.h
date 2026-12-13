#pragma once
#include "SoundManager.h"
#include "MusicManager.h"
#include "SaveManager.h"

enum class SceneId { Menu, Settings, Records, Gameplay };

struct GameContext {
    GameSettings  settings;
    SoundManager  sounds;
    MusicManager  music;
    bool          shouldQuit = false;
    bool          loadSave = false;
};