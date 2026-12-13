#include "MusicManager.h"
#include <cmath>
#include <vector>

void MusicManager::init() {
    Wave w = makeAmbientWave(20.0f);
    ambient = LoadMusicStreamFromMemory(".wav",
        (unsigned char*)w.data,
        w.frameCount * w.sampleSize / 8);
    ambient.looping = true;
    SetMusicVolume(ambient, volume);
    UnloadWave(w);
}

void MusicManager::shutdown() {
    UnloadMusicStream(ambient);
}

void MusicManager::update() {
    UpdateMusicStream(ambient);
}

void MusicManager::play() {
    if (!IsMusicStreamPlaying(ambient)) PlayMusicStream(ambient);
}

void MusicManager::stop() {
    StopMusicStream(ambient);
}

void MusicManager::setVolume(float v) {
    volume = v;
    SetMusicVolume(ambient, v);
}

Wave MusicManager::makeAmbientWave(float seconds) {
    const int sampleRate = 22050;
    const int samples = (int)(sampleRate * seconds);

    std::vector<short> temp(samples);

    float f1 = 55.0f;
    float f2 = 82.5f;
    float f3 = 110.0f;
    float f4 = 137.0f;

    for (int i = 0; i < samples; i++) {
        float t = (float)i / sampleRate;

        float bass = sinf(2.0f * PI * f1 * t) * 0.35f;
        float fifth = sinf(2.0f * PI * f2 * t) * 0.20f;
        float oct = sinf(2.0f * PI * f3 * t) * 0.15f;
        float min3 = sinf(2.0f * PI * f4 * t) * 0.08f;

        float breath = 0.7f + 0.3f * sinf(2.0f * PI * 0.05f * t);
        float slow = 0.85f + 0.15f * sinf(2.0f * PI * 0.013f * t);

        float noise = (sinf(2.0f * PI * 3000.0f * t) +
            sinf(2.0f * PI * 5000.0f * t)) * 0.02f;

        float mix = (bass + fifth + oct + min3 + noise) * breath * slow;

        if (mix > 1.0f) mix = 1.0f;
        if (mix < -1.0f) mix = -1.0f;

        temp[i] = (short)(mix * 32767.0f * 0.7f);
    }

    short* heap = (short*)MemAlloc(sizeof(short) * samples);
    for (int i = 0; i < samples; i++) heap[i] = temp[i];

    Wave w{};
    w.frameCount = samples;
    w.sampleRate = sampleRate;
    w.sampleSize = 16;
    w.channels = 1;
    w.data = heap;

    return w;
}