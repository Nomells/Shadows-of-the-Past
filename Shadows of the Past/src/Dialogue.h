#pragma once
#include <string>

struct Dialogue {
    bool        open = false;
    std::string title, text;
    int         charIndex = 0;
    float       timer = 0.0f;
    float       charsPerSec = 55.0f;

    void start(const std::string& t, const std::string& txt);
    void close();
    void skip();

    bool finished() const;
    void update(float dt);
    void draw() const;
};