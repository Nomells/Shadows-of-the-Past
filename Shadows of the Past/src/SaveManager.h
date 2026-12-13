#pragma once
#include "raylib.h"
#include <string>
#include <vector>

struct GameSettings {
    float masterVolume = 0.7f;
    float musicVolume = 0.5f;
    float sfxVolume = 0.8f;
    bool  fullscreen = false;
};

struct RecordEntry {
    std::string name;
    int  score = 0;
    int  timeSec = 0;
    int  keysFound = 0;
    std::string ending;
};

class SaveManager {
public:
    static constexpr const char* PROGRESS_FILE = "save.txt";
    static constexpr const char* SETTINGS_FILE = "settings.txt";
    static constexpr const char* RECORDS_FILE = "records.txt";

    static void saveProgress(const std::string& loc, Vector2 pos,
        float hp, float sanity,
        const std::vector<std::string>& inv,
        int score, float gameTime);

    static bool hasProgress();
    static void deleteProgress();

    static void saveSettings(const GameSettings& s);
    static void loadSettings(GameSettings& s);

    static std::vector<RecordEntry> loadRecords();
    static void addRecord(const RecordEntry& e);
};