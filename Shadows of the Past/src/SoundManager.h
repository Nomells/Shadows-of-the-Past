#pragma once
#include "raylib.h"

class SoundManager {
public:
    Sound stepSound{};
    Sound pickupSound{};
    Sound hitSound{};
    Sound doorSound{};
    Sound deathSound{};
    Sound painSound{};
    Sound bossDeathSound{};

    float masterVolume = 0.7f;
    float musicVolume = 0.5f;
    float sfxVolume = 0.8f;

    void init();
    void shutdown();
    void applyVolume();

    void playStep();
    void playPickup();
    void playHit();
    void playDoor();
    void playDeath();
    void playPain();
    void playBossDeath();

private:
    Sound makeTone(float hz, float sec, float vol);
    void  play(Sound s);
};