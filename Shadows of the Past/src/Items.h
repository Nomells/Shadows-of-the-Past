#pragma once
#include "raylib.h"
#include <string>
#include <vector>

enum class ItemCategory {
    Key,        // ключи, сюжетные
    Note,       // записки, дневники
    Consumable, // расходники
    Ammo,       // патроны/заряды
    Misc        // прочее
};

struct ItemInfo {
    std::string  id;
    std::string  name;        // полное имя в панели
    std::string  shortName;   // короткое имя в ячейке
    std::string  description; // многострочное описание
    ItemCategory category = ItemCategory::Misc;
    Color        color = { 200, 180, 140, 255 };
};

class ItemDB {
public:
    static const ItemInfo* find(const std::string& id);
    static const char* shortNameFor(const std::string& id);
    static Color           colorFor(const std::string& id);
    static const char* categoryName(ItemCategory c);
    static Color           categoryColor(ItemCategory c);
};