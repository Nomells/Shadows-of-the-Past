#pragma once
#include "raylib.h"

class MusicManager {
public:
    Music ambient{};
    float volume = 0.5f;

    void init();
    void shutdown();
    void update();
    void play();
    void stop();
    void setVolume(float v);

private:
    Wave makeAmbientWave(float seconds);
};