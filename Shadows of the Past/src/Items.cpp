#include "Items.h"

static const std::vector<ItemInfo> DATABASE = {
    // ── Ключи ─────────────────────────────────────
    {
        "key_rusty", "Rusty Key", "KEY",
        "An old iron key, red with rust. "
        "Probably opens the basement in Grandma's house. "
        "Smells faintly of oil and time.",
        ItemCategory::Key, { 230, 190, 80, 255 }
    },
    {
        "key_school", "Hospital Key", "KEY",
        "Heavy steel key with a faded red tag. "
        "Found in the school's headmaster office. "
        "It still opens the hospital's front door.",
        ItemCategory::Key, { 230, 190, 80, 255 }
    },
    {
        "key_church", "Church Key", "KEY",
        "Cold iron key. The handle is shaped like a cross. "
        "It smells of incense and something older.",
        ItemCategory::Key, { 230, 190, 80, 255 }
    },
    {
        "holy_symbol", "Holy Symbol", "SYMB",
        "A silver cross given by the Priest. "
        "It feels warm when the Shadow is near. "
        "Maybe it can help with the final choice.",
        ItemCategory::Key, { 230, 210, 130, 255 }
    },
    {
        "amulet", "Amulet", "AMU",
        "A small stone amulet found in the forest. "
        "There is a faint pulse inside, like a heartbeat. "
        "It could set Anna free... at a price.",
        ItemCategory::Key, { 200, 160, 230, 255 }
    },

    // ── Записки ───────────────────────────────────
    {
        "diary_grandma", "Grandma's Diary", "DIARY",
        "Last entries are unsettling. "
        "'She comes in dreams. She calls me. "
        "I can no longer resist.' "
        "'We should never have touched that stone.'",
        ItemCategory::Note, { 220, 210, 190, 255 }
    },
    {
        "photo_family", "Family Photograph", "PHOTO",
        "You, Anna, Grandma and Grandpa on the porch. "
        "Grandpa's face is scratched out. "
        "On the back: 'August 17, 2003.'",
        ItemCategory::Note, { 220, 210, 190, 255 }
    },
    {
        "school_note", "Anna's Notebook", "NOTE",
        "A child's notebook. Drawings of the forest. "
        "One page has a stone, and next to it: "
        "'Do not touch. It dreams.'",
        ItemCategory::Note, { 220, 210, 190, 255 }
    },
    {
        "school_draw", "Child's Drawing", "DRAW",
        "A circle of children. In the middle: Anna. "
        "Above them — a dark shape. "
        "It has too many eyes.",
        ItemCategory::Note, { 220, 210, 190, 255 }
    },
    {
        "school_diary", "Children's Diary", "DIAR",
        "Several children wrote here on the same day. "
        "The same sentence repeats: "
        "'The sky went dark. Anna is not Anna.'",
        ItemCategory::Note, { 220, 210, 190, 255 }
    },
    {
        "hospital_note", "Doctor's Note", "NOTE",
        "A clinical description of a patient who "
        "sees 'people without faces.' "
        "Signed: Dr. V. — the same name on the ward door.",
        ItemCategory::Note, { 220, 210, 190, 255 }
    },
    {
        "medical_card", "Anna's Medical Card", "CARD",
        "Patient: Anna Sokolova, 9 years old. "
        "Diagnosis: dissociative disorder, hallucinations. "
        "Note: 'Claims she sees a shadow following her.'",
        ItemCategory::Note, { 220, 210, 190, 255 }
    },
    {
        "church_book", "Book of Legends", "BOOK",
        "Old book from the church altar. "
        "The Shadow was sealed in a stone. "
        "Whoever frees it must give a guide in return.",
        ItemCategory::Note, { 220, 210, 190, 255 }
    },
    {
        "church_note", "Priest's Letter", "LETTR",
        "A short letter, hand-written. "
        "'If you read this, Slava, the Shadow is close. "
        "Save her or end it. There is no third path.'",
        ItemCategory::Note, { 220, 210, 190, 255 }
    },

    // ── Расходники ────────────────────────────────
    {
        "meat", "Raw Meat", "MEAT",
        "Torn from a wolf. Restores 20 HP if eaten.",
        ItemCategory::Consumable, { 120, 200, 120, 255 }
    },
    {
        "pill", "Pills", "PILL",
        "Old sedatives. Restores 30 Sanity. "
        "Tastes like dust.",
        ItemCategory::Consumable, { 120, 200, 120, 255 }
    },
    {
        "candle", "Candle", "CNDL",
        "A stub of candle. Burns for 60 seconds, "
        "keeping the darkness away.",
        ItemCategory::Consumable, { 240, 200, 100, 255 }
    },
};

const ItemInfo* ItemDB::find(const std::string& id) {
    for (const auto& it : DATABASE)
        if (it.id == id) return &it;
    return nullptr;
}

const char* ItemDB::shortNameFor(const std::string& id) {
    const ItemInfo* it = find(id);
    return it ? it->shortName.c_str() : "???";
}

Color ItemDB::colorFor(const std::string& id) {
    const ItemInfo* it = find(id);
    return it ? it->color : Color{ 140, 120, 100, 255 };
}

const char* ItemDB::categoryName(ItemCategory c) {
    switch (c) {
    case ItemCategory::Key:        return "KEY ITEM";
    case ItemCategory::Note:       return "DOCUMENT";
    case ItemCategory::Consumable: return "CONSUMABLE";
    case ItemCategory::Ammo:       return "AMMUNITION";
    default:                       return "MISCELLANEOUS";
    }
}

Color ItemDB::categoryColor(ItemCategory c) {
    switch (c) {
    case ItemCategory::Key:        return { 230, 190, 80, 255 };
    case ItemCategory::Note:       return { 200, 200, 200, 255 };
    case ItemCategory::Consumable: return { 120, 200, 120, 255 };
    case ItemCategory::Ammo:       return { 240, 170, 80, 255 };
    default:                       return { 150, 140, 130, 255 };
    }
}