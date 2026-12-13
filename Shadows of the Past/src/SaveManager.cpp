#include "SaveManager.h"
#include <fstream>
#include <sstream>
#include <algorithm>
#include <cstdio>

void SaveManager::saveProgress(const std::string& loc, Vector2 pos,
    float hp, float sanity,
    const std::vector<std::string>& inv,
    int score, float gameTime) {
    std::ofstream f(PROGRESS_FILE);
    if (!f.is_open()) return;

    f << "location " << loc << "\n";
    f << "position " << pos.x << " " << pos.y << "\n";
    f << "hp " << hp << "\n";
    f << "sanity " << sanity << "\n";
    f << "score " << score << "\n";
    f << "time " << gameTime << "\n";
    f << "inventory";
    for (const auto& s : inv) f << " " << s;
    f << "\n";
}

bool SaveManager::hasProgress() {
    std::ifstream f(PROGRESS_FILE);
    return f.good();
}

void SaveManager::deleteProgress() {
    std::remove(PROGRESS_FILE);
}

void SaveManager::saveSettings(const GameSettings& s) {
    std::ofstream f(SETTINGS_FILE);
    if (!f.is_open()) return;

    f << "master " << s.masterVolume << "\n";
    f << "music " << s.musicVolume << "\n";
    f << "sfx " << s.sfxVolume << "\n";
    f << "fullscreen " << (s.fullscreen ? 1 : 0) << "\n";
}

void SaveManager::loadSettings(GameSettings& s) {
    std::ifstream f(SETTINGS_FILE);
    if (!f.is_open()) return;

    std::string key;
    while (f >> key) {
        if (key == "master") f >> s.masterVolume;
        else if (key == "music") f >> s.musicVolume;
        else if (key == "sfx")   f >> s.sfxVolume;
        else if (key == "fullscreen") {
            int fs;
            f >> fs;
            s.fullscreen = (fs != 0);
        }
    }
}

std::vector<RecordEntry> SaveManager::loadRecords() {
    std::vector<RecordEntry> out;
    std::ifstream f(RECORDS_FILE);
    if (!f.is_open()) return out;

    RecordEntry e;
    while (f >> e.score >> e.timeSec >> e.keysFound >> std::ws) {
        std::getline(f, e.ending, '|');
        std::getline(f, e.name);
        if (!e.ending.empty() || !e.name.empty())
            out.push_back(e);
    }
    return out;
}

void SaveManager::addRecord(const RecordEntry& e) {
    auto all = loadRecords();
    all.push_back(e);
    std::sort(all.begin(), all.end(),
        [](const RecordEntry& a, const RecordEntry& b) {
            return a.score > b.score;
        });
    if (all.size() > 10) all.resize(10);

    std::ofstream f(RECORDS_FILE);
    if (!f.is_open()) return;
    for (const auto& r : all)
        f << r.score << " " << r.timeSec << " " << r.keysFound
        << " " << r.ending << "|" << r.name << "\n";
}