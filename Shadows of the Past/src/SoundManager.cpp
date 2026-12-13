#include "SoundManager.h"
#include <cmath>

void SoundManager::init() {
    stepSound = makeTone(220.0f, 0.06f, 0.5f);
    pickupSound = makeTone(880.0f, 0.15f, 0.7f);
    hitSound = makeTone(120.0f, 0.12f, 1.0f);
    doorSound = makeTone(330.0f, 0.10f, 0.6f);
    deathSound = makeTone(80.0f, 0.80f, 1.0f);
    painSound = makeTone(70.0f, 0.25f, 1.0f);
    bossDeathSound = makeTone(45.0f, 1.20f, 1.0f);
    applyVolume();
}

void SoundManager::shutdown() {
    UnloadSound(stepSound);
    UnloadSound(pickupSound);
    UnloadSound(hitSound);
    UnloadSound(doorSound);
    UnloadSound(deathSound);
    UnloadSound(painSound);
    UnloadSound(bossDeathSound);
}

void SoundManager::applyVolume() {
    float v = masterVolume * sfxVolume;
    SetSoundVolume(stepSound, v * 0.4f);
    SetSoundVolume(pickupSound, v);
    SetSoundVolume(hitSound, v);
    SetSoundVolume(doorSound, v * 0.8f);
    SetSoundVolume(deathSound, v);
    SetSoundVolume(painSound, v);
    SetSoundVolume(bossDeathSound, v);
}

void SoundManager::playStep() { play(stepSound); }
void SoundManager::playPickup() { play(pickupSound); }
void SoundManager::playHit() { play(hitSound); }
void SoundManager::playDoor() { play(doorSound); }
void SoundManager::playDeath() { play(deathSound); }
void SoundManager::playPain() { play(painSound); }
void SoundManager::playBossDeath() { play(bossDeathSound); }

void SoundManager::play(Sound s) {
    if (s.frameCount > 0) PlaySound(s);
}

Sound SoundManager::makeTone(float hz, float sec, float vol) {
    const int sampleRate = 44100;
    const int samples = (int)(sampleRate * sec);

    Wave w{};
    w.frameCount = samples;
    w.sampleRate = sampleRate;
    w.sampleSize = 16;
    w.channels = 1;

    short* data = (short*)MemAlloc(sizeof(short) * samples);
    for (int i = 0; i < samples; i++) {
        float t = (float)i / (float)sampleRate;
        float env = 1.0f - (float)i / (float)samples;
        float amp = sinf(2.0f * PI * hz * t) * env * vol;
        data[i] = (short)(amp * 32767.0f);
    }

    w.data = data;
    Sound s = LoadSoundFromWave(w);
    MemFree(data);
    return s;
}