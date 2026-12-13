#include "Dialogue.h"
#include "Config.h"
#include "raylib.h"

void Dialogue::start(const std::string& t, const std::string& txt) {
    open = true;
    title = t;
    text = txt;
    charIndex = 0;
    timer = 0.0f;
}

void Dialogue::close() {
    open = false;
}

void Dialogue::skip() {
    charIndex = (int)text.size();
}

bool Dialogue::finished() const {
    return charIndex >= (int)text.size();
}

void Dialogue::update(float dt) {
    if (!open || finished()) return;
    timer += dt;
    int target = (int)(timer * charsPerSec);
    if (target > (int)text.size()) target = (int)text.size();
    charIndex = target;
}

void Dialogue::draw() const {
    if (!open) return;

    int margin = 40;
    int boxH = 200;
    Rectangle box = {
        (float)margin,
        (float)(Config::SCREEN_HEIGHT - boxH - margin),
        (float)(Config::SCREEN_WIDTH - margin * 2),
        (float)boxH
    };

    DrawRectangleRec(box, Config::DIALOG_BG);
    DrawRectangleLinesEx(box, 2.0f, Config::DIALOG_BORDER);

    DrawText(title.c_str(), (int)box.x + 20, (int)box.y + 15, 22,
        Config::DIALOG_TITLE);

    std::string visible = text.substr(0, charIndex);
    DrawText(visible.c_str(), (int)box.x + 20, (int)box.y + 55, 20,
        Config::DIALOG_TEXT);

    const char* hint = finished() ? "[E] Close" : "[E] Skip";
    DrawText(hint,
        (int)(box.x + box.width) - MeasureText(hint, 16) - 20,
        (int)box.y + boxH - 30, 16, GRAY);
}