#include "World.h"
#include "Config.h"
#include "Utils.h"
#include "raymath.h"
#include <algorithm>
#include <cmath>

void World::init() {
    generateTextures();
    buildVillageAll();
}

void World::shutdown() {
    UnloadTexture(groundTex);
    UnloadTexture(pathTex);
}

void World::clear() {
    trees.clear(); houses.clear(); fences.clear(); wells.clear();
    doors.clear(); furniture.clear(); interiorWalls.clear();
    items.clear(); enemies.clear(); altars.clear(); npcs.clear();
    bosses.clear();
    decorations.clear();
}

void World::generateTextures() {
    const int S = 512;
    {
        Image base = GenImageColor(S, S, Config::GROUND_BASE);
        Image noise = GenImagePerlinNoise(S, S, 0, 0, 8.0f);
        for (int y = 0; y < S; y++)
            for (int x = 0; x < S; x++) {
                Color b = GetImageColor(base, x, y);
                Color n = GetImageColor(noise, x, y);
                float f = 0.6f + (n.r / 255.0f) * 0.4f;
                ImageDrawPixel(&base, x, y, {
                    (unsigned char)(b.r * f),
                    (unsigned char)(b.g * f),
                    (unsigned char)(b.b * f), 255 });
            }
        for (int i = 0; i < 200; i++)
            Utils::DrawCircleOnImage(&base,
                GetRandomValue(0, S - 1), GetRandomValue(0, S - 1),
                GetRandomValue(1, 3), Config::GROUND_DARK);
        groundTex = LoadTextureFromImage(base);
        UnloadImage(base); UnloadImage(noise);
        SetTextureWrap(groundTex, TEXTURE_WRAP_REPEAT);
        SetTextureFilter(groundTex, TEXTURE_FILTER_BILINEAR);
    }
    {
        Image base = GenImageColor(S, S, Config::PATH_BASE);
        Image noise = GenImagePerlinNoise(S, S, 100, 100, 4.0f);
        for (int y = 0; y < S; y++)
            for (int x = 0; x < S; x++) {
                Color b = GetImageColor(base, x, y);
                Color n = GetImageColor(noise, x, y);
                float f = 0.75f + (n.r / 255.0f) * 0.25f;
                ImageDrawPixel(&base, x, y, {
                    (unsigned char)(b.r * f),
                    (unsigned char)(b.g * f),
                    (unsigned char)(b.b * f), 255 });
            }
        pathTex = LoadTextureFromImage(base);
        UnloadImage(base); UnloadImage(noise);
        SetTextureWrap(pathTex, TEXTURE_WRAP_REPEAT);
        SetTextureFilter(pathTex, TEXTURE_FILTER_BILINEAR);
    }
}

bool World::isOnPath(float x, float y) const {
    float m = 60.0f;
    float hw = Config::PATH_WIDTH / 2.0f + m;
    if (isVillage) {
        float cx = Config::VILLAGE_CENTER.x, cy = Config::VILLAGE_CENTER.y;
        if (fabsf(x - cx) < hw) return true;
        if (fabsf(y - cy) < hw) return true;
        return false;
    }
    if (isInterior) return false;
    float cx = width / 2.0f;
    if (fabsf(x - cx) < hw && y > height / 2.0f - 200.0f) return true;
    return false;
}

bool World::isInVillage(float x, float y) const {
    if (!isVillage) return false;
    return fabsf(x - Config::VILLAGE_CENTER.x) < Config::VILLAGE_HALF &&
        fabsf(y - Config::VILLAGE_CENTER.y) < Config::VILLAGE_HALF;
}

bool World::isMainBuildingArea(float x, float y) const {
    for (const auto& h : houses)
        if (h.isMainBuilding)
            if (x > h.rect.x - 300 && x < h.rect.x + h.rect.width + 300 &&
                y > h.rect.y - 300 && y < h.rect.y + h.rect.height + 300)
                return true;
    return false;
}

void World::placeTrees(int count) {
    int attempts = 0, maxA = count * 6;
    while ((int)trees.size() < count && attempts < maxA) {
        attempts++;
        float x = (float)GetRandomValue(0, width);
        float y = (float)GetRandomValue(0, height);
        if (isInVillage(x, y)) continue;
        if (isOnPath(x, y)) continue;
        if (isInterior) continue;
        if (isMainBuildingArea(x, y)) continue;
        bool close = false;
        for (const auto& t : trees)
            if (Vector2Distance(t.pos, { x, y }) < 60.0f) { close = true; break; }
        if (close) continue;
        Tree t;
        t.pos = { x, y };
        t.trunkRadius = (float)GetRandomValue(14, 22);
        t.crownRadius = (float)GetRandomValue(70, 120);
        t.swaySeed = (float)GetRandomValue(0, 1000) / 100.0f;
        t.shade = GetRandomValue(0, 2);
        trees.push_back(t);
    }
}

void World::placeEnemies(int shadows, int wolves) {
    if (isInterior) return;
    Vector2 around = isVillage ? Config::VILLAGE_CENTER
        : Vector2{ width / 2.0f, height / 2.0f };
    for (int i = 0; i < shadows; i++) {
        Vector2 p = findFreeSpot(around, 700.0f, 1500.0f,
            Config::SHADOW_RADIUS + 8.0f);
        Enemy s;
        s.position = p; s.patrolCenter = p; s.patrolTarget = p;
        s.patrolTimer = (float)GetRandomValue(100, 400) / 100.0f;
        s.hp = 30;
        enemies.push_back(s);
    }
    for (int i = 0; i < wolves; i++) {
        Vector2 p = findFreeSpot(around, 900.0f, 1800.0f,
            Config::WOLF_RADIUS + 8.0f);
        Enemy w;
        w.position = p; w.patrolCenter = p; w.patrolTarget = p;
        w.patrolTimer = (float)GetRandomValue(100, 400) / 100.0f;
        w.radius = Config::WOLF_RADIUS;
        w.isWolf = true;
        w.hp = Config::WOLF_HP;
        enemies.push_back(w);
    }
}

void World::placeDecorations(int count) {
    if (isInterior) return;

    int attempts = 0;
    int maxA = count * 4;

    while ((int)decorations.size() < count && attempts < maxA) {
        attempts++;

        float x = (float)GetRandomValue(0, width);
        float y = (float)GetRandomValue(0, height);

        if (isOnPath(x, y)) continue;
        if (isMainBuildingArea(x, y)) continue;

        bool tooClose = false;
        for (const auto& t : trees) {
            if (Vector2Distance(t.pos, { x, y }) < 70.0f) {
                tooClose = true;
                break;
            }
        }
        if (tooClose) continue;

        Decoration d;
        d.pos = { x, y };
        d.type = (DecoType)GetRandomValue(0, 4);
        d.size = 4.0f + (float)GetRandomValue(0, 24) / 4.0f;
        d.seed = (float)GetRandomValue(0, 1000) / 100.0f;
        decorations.push_back(d);
    }
}

void World::placeVillage() {
    const float cx = Config::VILLAGE_CENTER.x;
    const float cy = Config::VILLAGE_CENTER.y;

    House grandma;
    grandma.rect = { cx - 120, cy - 380, 240, 200 };
    grandma.doorOnBottom = true;
    grandma.isMainBuilding = false;
    grandma.name = "Enter Grandma's House";
    grandma.target = "house_inside";
    houses.push_back(grandma);

    House h1; h1.rect = { cx - 700, cy - 700, 220, 200 };
    h1.doorOnBottom = true; h1.isMainBuilding = false; houses.push_back(h1);
    House h2; h2.rect = { cx + 480, cy - 700, 220, 200 };
    h2.doorOnBottom = true; h2.isMainBuilding = false; houses.push_back(h2);
    House h3; h3.rect = { cx - 700, cy + 500, 220, 200 };
    h3.doorOnBottom = false; h3.isMainBuilding = false; houses.push_back(h3);
    House h4; h4.rect = { cx + 480, cy + 500, 220, 200 };
    h4.doorOnBottom = false; h4.isMainBuilding = false; houses.push_back(h4);

    Well w; w.pos = { cx, cy + 200 }; w.radius = 34.0f; wells.push_back(w);

    auto addFence = [&](float x, float y, float w_, float h_) {
        Fence f; f.rect = { x, y, w_, h_ }; fences.push_back(f);
        };
    addFence(cx - 900, cy - 900, 600, 16);
    addFence(cx + 300, cy - 900, 600, 16);
    addFence(cx - 900, cy + 900, 600, 16);
    addFence(cx + 300, cy + 900, 600, 16);
    addFence(cx - 900, cy - 900, 16, 400);
    addFence(cx - 900, cy + 500, 16, 400);
    addFence(cx + 900, cy - 900, 16, 400);
    addFence(cx + 900, cy + 500, 16, 400);

    const float d = Config::GATE_DISTANCE;

    Door gSchool;
    gSchool.position = { cx, cy - d };
    gSchool.label = "School (needs Rusty Key)";
    gSchool.target = "school_grounds";
    gSchool.spawnInTarget = { 4000.0f, 7600.0f };
    gSchool.requiredKey = "key_rusty";
    doors.push_back(gSchool);

    Door gHospital;
    gHospital.position = { cx - d, cy };
    gHospital.label = "Hospital (needs Hospital Key)";
    gHospital.target = "hospital_grounds";
    gHospital.spawnInTarget = { 4000.0f, 7600.0f };
    gHospital.requiredKey = "key_school";
    doors.push_back(gHospital);

    Door gChurch;
    gChurch.position = { cx + d, cy };
    gChurch.label = "Church (needs Church Key)";
    gChurch.target = "church_grounds";
    gChurch.spawnInTarget = { 4000.0f, 7600.0f };
    gChurch.requiredKey = "key_church";
    doors.push_back(gChurch);

    addNPC({ cx + 250, cy + 100 }, "Stranger",
        { "You came for her. Like all the others who have been here.",
          "They searched too. And you know what happened? They found. And cursed themselves for eternity.",
          "Three keys open the gates: one into the past, one into fear, one into truth.",
          "But be careful: every key has its price." },
        Config::NPC_STRANGER, "village");
}

void World::buildOutdoor(const std::string& baseName, const std::string& displayName) {
    isVillage = false; isInterior = false;
    width = Config::OUTDOOR_W; height = Config::OUTDOOR_H;
    locationName = baseName + "_grounds";

    const float cx = width / 2.0f;
    const float cy = height / 2.0f;

    House main;
    main.rect = { cx - 250, cy - 200, 500, 400 };
    main.doorOnBottom = true;
    main.isMainBuilding = true;
    houses.push_back(main);

    Door enter;
    enter.position = { cx, cy + 240 };
    enter.label = "Enter: " + displayName;
    enter.target = baseName + "_inside";
    enter.spawnInTarget = { 800.0f, 1400.0f };
    enter.width = 180.0f;
    enter.height = 100.0f;
    doors.push_back(enter);

    Door back;
    back.position = { cx, (float)height - 300.0f };
    back.label = "Return to Village";
    back.target = "village";
    back.spawnInTarget = getVillageGatePosition(baseName);
    doors.push_back(back);

    placeTrees(2500);
    placeEnemies(6, 3);
    placeDecorations(500);
}

Vector2 World::getVillageGatePosition(const std::string& baseName) const {
    const float cx = Config::VILLAGE_CENTER.x;
    const float cy = Config::VILLAGE_CENTER.y;
    const float d = Config::GATE_DISTANCE;
    if (baseName == "school")   return { cx, cy - d + 100 };
    if (baseName == "hospital") return { cx - d + 100, cy };
    if (baseName == "church")   return { cx + d - 100, cy };
    return { cx, cy };
}

void World::addFurniture(Rectangle r, Color c, const std::string& label) {
    furniture.push_back({ r, c, label });
}

void World::addWall(float x, float y, float w, float h, Color c) {
    interiorWalls.push_back({ { x, y, w, h }, c });
}

void World::addItem(Vector2 pos, const std::string& id,
    const std::string& name, const std::string& note,
    int scoreValue) {
    Item it;
    it.position = pos; it.id = id;
    it.displayName = name; it.note = note;
    it.scoreValue = scoreValue;
    items.push_back(it);
}

void World::addDoor(Vector2 pos, const std::string& label,
    const std::string& target, Vector2 spawnInTarget,
    const std::string& reqKey) {
    Door d;
    d.position = pos; d.label = label; d.target = target;
    d.spawnInTarget = spawnInTarget; d.requiredKey = reqKey;
    doors.push_back(d);
}

void World::addNPC(Vector2 pos, const std::string& name,
    std::vector<std::string> lines, Color col,
    const std::string& loc) {
    NPC n;
    n.position = pos; n.name = name; n.lines = lines;
    n.color = col; n.spawnLocation = loc;
    npcs.push_back(n);
}

void World::buildRoom(float x, float y, float w, float h,
    float doorWidth, Color wallColor,
    float doorOffsetX) {
    const float T = 20.0f;
    float dx = (doorOffsetX < 0.0f) ? (x + w / 2.0f - doorWidth / 2.0f)
        : (x + doorOffsetX);
    addWall(x, y, w, T, wallColor);
    addWall(x, y + T, T, h - 2 * T, wallColor);
    addWall(x + w - T, y + T, T, h - 2 * T, wallColor);
    addWall(x, y + h - T, dx - x, T, wallColor);
    addWall(dx + doorWidth, y + h - T,
        x + w - dx - doorWidth, T, wallColor);
}

void World::buildVillageAll() {
    clear();
    isVillage = true; isInterior = false;
    width = Config::OUTDOOR_W; height = Config::OUTDOOR_H;
    locationName = "village";
    placeVillage();
    placeTrees(2500);
    placeEnemies(10, 0);
    placeDecorations(350);
}

void World::buildFor(const std::string& name) {
    if (name == "village")              buildVillageAll();
    else if (name == "school_grounds") { clear(); buildOutdoor("school", "School"); }
    else if (name == "school_inside") { clear(); buildSchoolInterior(); }
    else if (name == "school_inside_2") { clear(); buildSchoolInterior2(); }
    else if (name == "hospital_grounds") { clear(); buildOutdoor("hospital", "Hospital"); }
    else if (name == "hospital_inside") { clear(); buildHospitalInterior(); }
    else if (name == "hospital_inside_2") { clear(); buildHospitalInterior2(); }    
    else if (name == "church_grounds") { clear(); buildOutdoor("church", "Church"); }
    else if (name == "church_inside") { clear(); buildChurchInterior(); }
    elseвыф if (name == "church_crypt") { clear(); buildChurchCrypt(); }
    else if (name == "house_inside") { clear(); buildHouseInterior(); }
    else if (name == "hidden_room") { clear(); buildHiddenRoom(); }
    else                                 buildVillageAll();
}

void World::buildHouseInterior() {
    isVillage = false; isInterior = true;
    width = 1600; height = 1200;
    locationName = "house_inside";
    interiorFloor = Config::FLOOR_HOUSE;
    interiorWallColor = Config::WALL_INNER;

    addDoor({ 800, 1120 }, "Go Outside", "village",
        { Config::VILLAGE_CENTER.x + 200,
          Config::VILLAGE_CENTER.y - 100 });

    Color wc = Config::WALL_INNER;

    buildRoom(60, 60, 640, 480, 100, wc);
    addFurniture({ 120, 200, 200, 100 }, Config::FURNITURE_WOOD, "Table");
    addFurniture({ 400, 150, 120, 180 }, Config::FURNITURE_DARK, "Cabinet");
    addFurniture({ 200, 400, 140, 80 }, Config::FURNITURE_WOOD, "Chair");
    addItem({ 220, 240 }, "diary_grandma", "Grandma's Diary",
        "She comes in dreams. She calls. I can no longer resist.\n"
        "We should not have touched that stone.\n"
        "If you read this, Slava - run. But if you stay - find three keys.\n"
        "And do not trust the angels.");
    addItem({ 450, 220 }, "photo_family", "Old Photograph",
        "You and Anna on the porch. Summer 2003.\n"
        "Grandfather's face is missing.");

    buildRoom(760, 60, 780, 480, 100, wc);
    addFurniture({ 850, 150, 160, 90 }, Config::FURNITURE_BED, "Bed");
    addFurniture({ 1300, 150, 120, 220 }, Config::FURNITURE_DARK, "Wardrobe");
    addFurniture({ 1000, 350, 100, 60 }, Config::FURNITURE_WOOD, "Nightstand");
    addItem({ 1000, 220 }, "key_rusty", "Rusty Key",
        "A rusty key. It looks like it could open an old gate.",
        Config::SCORE_KEY);

    buildRoom(60, 600, 640, 480, 100, wc);
    addFurniture({ 120, 700, 220, 80 }, Config::FURNITURE_WOOD, "Stove");
    addFurniture({ 400, 700, 240, 100 }, Config::FURNITURE_WOOD, "Table");
    addItem({ 300, 800 }, "old_letter", "Old Letter",
        "The last letter from Anna. It is dated the day before she vanished.");
    NPC grandma;
    grandma.position = { 200, 850 };
    grandma.name = "Grandma";
    grandma.color = { 180, 160, 140, 180 };
    grandma.isGhost = true;
    grandma.lines = {
        "Grandma:\n"
        "Slava... you came back.",
        "Grandma:\n"
        "I tried to warn you in the diary.\n"
        "The stone is not for the living.",
        "Grandma:\n"
        "Find the three keys.\n"
        "And whatever you do -\n"
        "do not trust the angels."
    };
    npcs.push_back(grandma);
}

void World::buildSchoolInterior() {
    isVillage = false; isInterior = true;
    width = 2400; height = 1700;
    locationName = "school_inside";
    interiorFloor = Config::FLOOR_SCHOOL;
    interiorWallColor = Config::WALL_SCHOOL;
    Color wc = Config::WALL_SCHOOL;

    addDoor({ 1200, 1640 }, "Go Outside", "school_grounds",
        { Config::OUTDOOR_W / 2.0f, Config::OUTDOOR_H / 2.0f + 300.0f });
    addDoor({ 2260, 1450 }, "Upstairs", "school_inside_2", { 1200, 1450 });

    buildRoom(100, 100, 700, 500, 100, wc);
    addFurniture({ 150, 180, 500, 40 }, Config::FURNITURE_DARK, "Blackboard");
    for (int r = 0; r < 3; r++)
        for (int c = 0; c < 4; c++)
            addFurniture({ 180.0f + c * 130.0f, 280.0f + r * 100.0f, 80, 50 },
                Config::FURNITURE_WOOD, "Desk");
    addItem({ 400, 350 }, "school_note", "Anna's Notebook",
        "Anna always sat by the window. She liked to watch the sun.");

    buildRoom(850, 100, 700, 500, 100, wc);
    addFurniture({ 900, 180, 500, 40 }, Config::FURNITURE_DARK, "Blackboard");
    for (int r = 0; r < 3; r++)
        for (int c = 0; c < 4; c++)
            addFurniture({ 930.0f + c * 130.0f, 280.0f + r * 100.0f, 80, 50 },
                Config::FURNITURE_WOOD, "Desk");
    addItem({ 1100, 350 }, "school_draw", "Drawing",
        "A child's drawing. A big stone in the forest.\n"
        "A small figure touching it. The figure is crying.");

    buildRoom(1600, 100, 700, 500, 100, wc);
    addFurniture({ 1650, 180, 500, 40 }, Config::FURNITURE_DARK, "Blackboard");
    for (int r = 0; r < 3; r++)
        for (int c = 0; c < 4; c++)
            addFurniture({ 1680.0f + c * 130.0f, 280.0f + r * 100.0f, 80, 50 },
                Config::FURNITURE_WOOD, "Desk");
    addItem({ 1850, 350 }, "school_diary", "Child's Diary",
        "We played in the forest. We found something old.\n"
        "She touched it first. And it woke up.");

    buildRoom(100, 700, 600, 500, 100, wc);
    addFurniture({ 150, 780, 300, 100 }, Config::FURNITURE_DARK, "Director's Desk");
    addFurniture({ 500, 780, 120, 240 }, Config::FURNITURE_WOOD, "Cabinet");
    addItem({ 350, 900 }, "key_school", "Hospital Key",
        "A key from the school. It says 'Hospital' on the tag.",
        Config::SCORE_KEY);

    buildRoom(750, 700, 700, 500, 100, wc);
    addFurniture({ 800, 800, 500, 100 }, Config::FURNITURE_WOOD, "Table");
    addFurniture({ 1300, 800, 100, 200 }, Config::FURNITURE_DARK, "Shelf");

    buildRoom(1500, 700, 800, 500, 100, wc);
    addFurniture({ 1550, 800, 700, 80 }, Config::FURNITURE_METAL, "Lab Table");
    addFurniture({ 1550, 1000, 700, 80 }, Config::FURNITURE_METAL, "Lab Table");
}

void World::buildSchoolInterior2() {
    isVillage = false; isInterior = true;
    width = 2400; height = 1700;
    locationName = "school_inside_2";
    interiorFloor = Config::FLOOR_SCHOOL2;
    interiorWallColor = Config::WALL_SCHOOL;
    Color wc = Config::WALL_SCHOOL;

    addDoor({ 2260, 1450 }, "Downstairs", "school_inside", { 2260, 1450 });

    buildRoom(100, 100, 700, 500, 100, wc);
    addFurniture({ 150, 180, 500, 40 }, Config::FURNITURE_DARK, "Blackboard");
    for (int r = 0; r < 3; r++)
        for (int c = 0; c < 4; c++)
            addFurniture({ 180.0f + c * 130.0f, 280.0f + r * 100.0f, 80, 50 },
                Config::FURNITURE_WOOD, "Desk");
    addItem({ 400, 350 }, "note_upper1", "Old Note",
        "The kids were acting strange after that day in the forest.");

    buildRoom(850, 100, 700, 500, 100, wc);
    addFurniture({ 900, 180, 500, 40 }, Config::FURNITURE_DARK, "Blackboard");
    for (int r = 0; r < 3; r++)
        for (int c = 0; c < 4; c++)
            addFurniture({ 930.0f + c * 130.0f, 280.0f + r * 100.0f, 80, 50 },
                Config::FURNITURE_WOOD, "Desk");
    addItem({ 1100, 350 }, "note_upper2", "Diary Page",
        "I saw a shadow in the corner of the class. It had Anna's face.");

    buildRoom(1600, 100, 700, 500, 100, wc);
    addFurniture({ 1650, 180, 500, 40 }, Config::FURNITURE_DARK, "Blackboard");

    buildRoom(100, 700, 1000, 500, 100, wc);
    for (int i = 0; i < 5; i++)
        addFurniture({ 150.0f + i * 180.0f, 800, 140, 40 },
            Config::FURNITURE_DARK, "Shelf");
    for (int i = 0; i < 5; i++)
        addFurniture({ 150.0f + i * 180.0f, 1000, 140, 40 },
            Config::FURNITURE_DARK, "Shelf");
    addItem({ 700, 950 }, "school_archive", "School Archive",
        "In 2003, several children went missing in the forest.\n"
        "Only one returned - Anna Sokolova.");

    buildRoom(1150, 700, 1150, 500, 100, wc);
    addFurniture({ 1200, 800, 200, 200 }, Config::FURNITURE_WOOD, "Crate");
    addFurniture({ 1500, 800, 200, 200 }, Config::FURNITURE_WOOD, "Crate");
    addItem({ 1400, 900 }, "torn_photo", "Torn Photo",
        "Half of a photo. Anna's smiling face is cut off.");
    NPC child;
    child.position = { 400, 900 };
    child.name = "Child";
    child.color = { 160, 180, 200, 170 };
    child.isGhost = true;
    child.lines = {
        "Child:\n"
        "You are Anna's brother.\n"
        "She talked about you all the time.",
        "Child:\n"
        "We were playing in the forest\n"
        "when she found the stone.",
        "Child:\n"
        "She touched it first.\n"
        "And then... the sky went dark."
    };
    npcs.push_back(child);
}

void World::buildHospitalInterior() {
    isVillage = false; isInterior = true;
    width = 2400; height = 1500;
    locationName = "hospital_inside";
    interiorFloor = Config::FLOOR_HOSPITAL;
    interiorWallColor = Config::WALL_HOSPITAL;
    Color wc = Config::WALL_HOSPITAL;

    addDoor({ 1200, 1440 }, "Go Outside", "hospital_grounds",
        { Config::OUTDOOR_W / 2.0f, Config::OUTDOOR_H / 2.0f + 300.0f });
    addDoor({ 2260, 1450 }, "Upstairs", "hospital_inside_2", { 1200, 1450 });

    buildRoom(1500, 100, 800, 400, 100, wc);
    addFurniture({ 1550, 180, 140, 80 }, Config::FURNITURE_BED, "Bed");
    addFurniture({ 1750, 180, 140, 80 }, Config::FURNITURE_BED, "Bed");
    addFurniture({ 1950, 180, 140, 80 }, Config::FURNITURE_BED, "Bed");
    addItem({ 1700, 300 }, "hospital_note", "Doctor's Note",
        "Patient: Anna Sokolova, 9 years old.\n"
        "Diagnosis: dissociative disorder, hallucinations, night terrors.\n"
        "She claims to see 'people without faces'.\n"
        "She mentions 'a shadow that follows her'.");

    buildRoom(1500, 550, 800, 400, 100, wc);
    addFurniture({ 1550, 630, 140, 80 }, Config::FURNITURE_BED, "Bed");
    addFurniture({ 1750, 630, 140, 80 }, Config::FURNITURE_BED, "Bed");
    addFurniture({ 1950, 630, 140, 80 }, Config::FURNITURE_BED, "Bed");
    addItem({ 1700, 750 }, "medical_card", "Anna's Medical Record",
        "After they found her, she spoke in a foreign voice.\n"
        "She predicted deaths. A month later she vanished again.");

    buildRoom(1500, 1000, 800, 400, 100, wc);
    addFurniture({ 1550, 1080, 140, 80 }, Config::FURNITURE_BED, "Bed");
    addFurniture({ 1750, 1080, 140, 80 }, Config::FURNITURE_BED, "Bed");

    buildRoom(100, 100, 1300, 400, 100, wc);
    addFurniture({ 200, 200, 300, 120 }, Config::FURNITURE_METAL, "Doctor's Desk");
    addFurniture({ 700, 200, 120, 240 }, Config::FURNITURE_METAL, "Cabinet");
    addFurniture({ 1000, 200, 120, 240 }, Config::FURNITURE_METAL, "Cabinet");
    addItem({ 350, 260 }, "key_church", "Church Key",
        "A heavy iron key. It smells of incense.",
        Config::SCORE_KEY);

    buildRoom(100, 550, 1300, 400, 100, wc);
    addFurniture({ 200, 650, 1000, 80 }, Config::FURNITURE_METAL, "Mortuary Slab");
    addItem({ 700, 800 }, "cold_note", "Cold Note",
        "Body 07. Unknown. Anna's name was crossed out and rewritten 13 times.");

    buildRoom(100, 1000, 1300, 400, 100, wc);
    for (int i = 0; i < 4; i++)
        addFurniture({ 200.0f + i * 300.0f, 1100, 200, 40 },
            Config::FURNITURE_DARK, "Shelf");

    addNPC({ 400, 250 }, "Doctor",
        { "You created her. You created this world. You created us.",
          "All this is a prison you built to avoid looking at the truth.",
          "Anna was never here. You came alone. You always came alone." },
        Config::NPC_DOCTOR, "hospital_inside");
}
void World::buildHospitalInterior2() {
    isVillage = false; isInterior = true;
    width = 2400; height = 1500;
    locationName = "hospital_inside_2";
    interiorFloor = { 50, 52, 56, 255 };
    interiorWallColor = Config::WALL_HOSPITAL;
    Color wc = Config::WALL_HOSPITAL;

    addDoor({ 1200, 1440 }, "Downstairs", "hospital_inside", { 1200, 1440 });

    // Психиатрическое отделение
    buildRoom(100, 100, 600, 500, 100, wc);
    addFurniture({ 150, 180, 140, 80 }, Config::FURNITURE_BED, "Bed");
    addFurniture({ 350, 180, 140, 80 }, Config::FURNITURE_BED, "Bed");
    addFurniture({ 550, 180, 140, 80 }, Config::FURNITURE_BED, "Bed");
    addItem({ 400, 350 }, "psychiatric_note", "Psychiatric File",
        "Patient: Slava, 7 years old.\n"
        "He insists his sister is alive.\n"
        "He says she visits him at night.");

    // Медкартотека
    buildRoom(850, 100, 700, 500, 100, wc);
    for (int i = 0; i < 4; i++)
        addFurniture({ 900.0f + i * 150.0f, 180, 120, 60 },
            Config::FURNITURE_METAL, "Filing Cabinet");
    addItem({ 1100, 350 }, "anna_full_file", "Anna's Full File",
        "Anna survived the forest.\n"
        "But she never spoke again.\n"
        "Only wrote: 'He is coming. He is not ready.'");

    // Операционная
    buildRoom(1600, 100, 700, 500, 100, wc);
    addFurniture({ 1700, 250, 400, 100 }, Config::FURNITURE_METAL, "Operating Table");
    addFurniture({ 1650, 180, 80, 120 }, Config::FURNITURE_METAL, "Lamp Stand");
    addItem({ 1900, 300 }, "surgery_note", "Surgeon's Note",
        "The girl has no pulse, but she moves.\n"
        "The stone is not natural. Not human.");

    // Детская палата
    buildRoom(100, 700, 1000, 700, 100, wc);
    for (int i = 0; i < 6; i++)
        addFurniture({ 150.0f + (i % 3) * 300.0f,
                       800.0f + (i / 3) * 250.0f, 140, 80 },
            Config::FURNITURE_BED, "Child's Bed");
    addItem({ 500, 1100 }, "children_report", "Children Report",
        "After the incident, 7 children stopped sleeping.\n"
        "They drew the same picture: a stone, and a girl with no face.");

    // Архив
    buildRoom(1150, 700, 1150, 700, 100, wc);
    addFurniture({ 1250, 800, 200, 500 }, Config::FURNITURE_DARK, "Archive Shelf");
    addFurniture({ 1550, 800, 200, 500 }, Config::FURNITURE_DARK, "Archive Shelf");
    addFurniture({ 1850, 800, 200, 500 }, Config::FURNITURE_DARK, "Archive Shelf");
    addItem({ 1400, 1100 }, "hidden_truth", "Sealed Document",
        "OFFICIAL: Anna Sokolova was declared dead\n"
        "on August 20, 2003.\n"
        "The boy Slava was committed\n"
        "to a psychiatric facility.");
}

void World::buildChurchInterior() {
    isVillage = false; isInterior = true;
    width = 1400; height = 1800;
    locationName = "church_inside";
    interiorFloor = Config::FLOOR_CHURCH;
    interiorWallColor = Config::WALL_CHURCH;
    Color wc = Config::WALL_CHURCH;

    addDoor({ 700, 1740 }, "Go Outside", "church_grounds",
        { Config::OUTDOOR_W / 2.0f, Config::OUTDOOR_H / 2.0f + 300.0f });
    addDoor({ 700, 60 }, "Hidden Passage", "hidden_room", { 700, 900 });
    addDoor({ 200, 1740 }, "Crypt", "church_crypt", { 700, 1000 });

    for (int i = 0; i < 8; i++) {
        float y = 200.0f + i * 180.0f;
        addFurniture({ 300, y, 200, 60 }, Config::FURNITURE_WOOD, "Pew");
        addFurniture({ 900, y, 200, 60 }, Config::FURNITURE_WOOD, "Pew");
    }

    Rectangle altarRect = { 550, 100, 300, 100 };
    addFurniture(altarRect, Config::FURNITURE_DARK, "Altar");
    Altar al;
    al.position = { 700, 220 };
    al.rect = altarRect;
    altars.push_back(al);

    addItem({ 700, 1500 }, "church_book", "Book of Legends",
        "The Shadow feeds on fear and pain.\n"
        "It was sealed in a stone. If disturbed, it takes the first victim\n"
        "as its 'guide'. Anna touched the stone first.");
    addItem({ 400, 1500 }, "church_note", "Old Note",
        "Anna is not gone. She became the guide of the Shadow.\n"
        "She is still here - in the forest.");
    addItem({ 1000, 1500 }, "holy_symbol", "Holy Symbol",
        "A small wooden cross. It gives you a faint warmth.\n"
        "Use it at the Altar to save Anna.");

    addNPC({ 400, 400 }, "Priest",
        { "The Shadow does not let go just like that.",
          "To save Anna, you must give something in return.",
          "Ask yourself: is saving her worth what you will lose?" },
        Config::NPC_PRIEST, "church_inside");

    addNPC({ 950, 400 }, "Anna",
        { "You left me. You left me here alone.",
          "Now you have returned - but too late.",
          "I became part of this place. I am no longer human." },
        Config::NPC_ANNA, "church_inside");
}

void World::buildHiddenRoom() {
    isVillage = false; isInterior = true;
    width = 1400; height = 1000;
    locationName = "hidden_room";
    interiorFloor = Config::FLOOR_HIDDEN;
    interiorWallColor = Config::WALL_HIDDEN;
    Color wc = Config::WALL_HIDDEN;

    addDoor({ 700, 940 }, "Back to Church", "church_inside", { 700, 200 });

    addFurniture({ 200, 200, 1000, 60 }, Config::FURNITURE_DARK, "Shelf");
    addFurniture({ 200, 400, 1000, 60 }, Config::FURNITURE_DARK, "Shelf");

    addItem({ 400, 600 }, "chronicle_1", "Old Chronicle",
        "Anna Sokolova, 9 years old. Died August 17, 2003.\n"
        "The body was never found. The case was closed.");
    addItem({ 700, 600 }, "chronicle_2", "Police Report",
        "The boy, Slava, was found alone at the forest edge.\n"
        "He kept repeating: 'She is still here. She is waiting.'");
    addItem({ 1000, 600 }, "chronicle_3", "Medical File",
        "Patient: Slava. Diagnosis: severe trauma, hallucinations.\n"
        "Subject believes his sister is alive. Reality testing impaired.");
}

void World::buildChurchCrypt() {
    isVillage = false; isInterior = true;
    width = 1400; height = 1200;
    locationName = "church_crypt";
    interiorFloor = { 25, 20, 30, 255 };
    interiorWallColor = { 45, 35, 50, 255 };
    Color wc = { 45, 35, 50, 255 };

    addDoor({ 700, 1140 }, "Upstairs", "church_inside", { 700, 1600 });

    // Коридор со склепами
    for (int i = 0; i < 4; i++) {
        float x = 150.0f + i * 300.0f;
        addFurniture({ x, 300, 200, 100 }, Config::FURNITURE_DARK, "Sarcophagus");
        addFurniture({ x, 700, 200, 100 }, Config::FURNITURE_DARK, "Sarcophagus");
    }

    // Книга в центре
    addFurniture({ 550, 450, 300, 150 }, Config::FURNITURE_DARK, "Altar");

    addItem({ 700, 500 }, "crypt_book", "Book of the Dead",
        "Names of every victim.\n"
        "The list is not finished.\n"
        "Someone keeps adding names.");

    addItem({ 400, 500 }, "crypt_note_1", "Torn Page",
        "The stone was buried by the church.\n"
        "But the girl dug it up.");

    addItem({ 1000, 500 }, "crypt_note_2", "Child's Drawing",
        "A circle of children.\n"
        "In the middle: Anna.");

    // Свечи — декоративные точки
    addFurniture({ 200, 200, 20, 20 }, Color{ 240, 200, 100, 255 }, "Candle");
    addFurniture({ 1200, 200, 20, 20 }, Color{ 240, 200, 100, 255 }, "Candle");
    addFurniture({ 200, 1000, 20, 20 }, Color{ 240, 200, 100, 255 }, "Candle");
    addFurniture({ 1200, 1000, 20, 20 }, Color{ 240, 200, 100, 255 }, "Candle");
}

Rectangle World::visibleRect(const Camera2D& cam) const {
    Vector2 tl = GetScreenToWorld2D({ 0, 0 }, cam);
    Vector2 br = GetScreenToWorld2D(
        { (float)Config::SCREEN_WIDTH, (float)Config::SCREEN_HEIGHT }, cam);
    Rectangle r = { tl.x, tl.y, br.x - tl.x, br.y - tl.y };
    r.x = std::max(r.x, 0.0f);
    r.y = std::max(r.y, 0.0f);
    if (r.x > width)  r.x = (float)width;
    if (r.y > height) r.y = (float)height;
    r.width = std::min(r.width, (float)width - r.x);
    r.height = std::min(r.height, (float)height - r.y);
    return r;
}

void World::drawGround(const Camera2D& cam) const {
    Rectangle src = { 0, 0, (float)groundTex.width, (float)groundTex.height };
    Rectangle vis = visibleRect(cam);

    if (isInterior) {
        DrawRectangle(0, 0, width, height, interiorFloor);
        for (int x = 0; x < width; x += 80)
            DrawRectangle(x, 0, 1, height, Color{ 0, 0, 0, 25 });
        for (int y = 0; y < height; y += 80)
            DrawRectangle(0, y, width, 1, Color{ 0, 0, 0, 25 });
        int t = 30;
        DrawRectangle(0, 0, width, t, Config::WALL_INTERIOR);
        DrawRectangle(0, height - t, width, t, Config::WALL_INTERIOR);
        DrawRectangle(0, 0, t, height, Config::WALL_INTERIOR);
        DrawRectangle(width - t, 0, t, height, Config::WALL_INTERIOR);
        return;
    }

    Utils::DrawTextureTiled(groundTex, src, vis, { 0, 0 }, 0.0f, 2.0f, WHITE);

    if (isVillage) {
        float cx = Config::VILLAGE_CENTER.x, cy = Config::VILLAGE_CENTER.y;
        float hw = Config::PATH_WIDTH / 2.0f;

        Rectangle vPath = { cx - hw, 0, Config::PATH_WIDTH, (float)height };
        Rectangle vv = {
            vPath.x, std::max(vis.y, vPath.y), vPath.width,
            std::min(vis.y + vis.height, vPath.y + vPath.height) -
                std::max(vis.y, vPath.y)
        };
        if (vv.height > 0)
            Utils::DrawTextureTiled(pathTex, src, vv, { 0, 0 }, 0, 2, WHITE);

        Rectangle hPath = { 0, cy - hw, (float)width, Config::PATH_WIDTH };
        Rectangle hv = {
            std::max(vis.x, hPath.x), hPath.y,
            std::min(vis.x + vis.width, hPath.x + hPath.width) -
                std::max(vis.x, hPath.x),
            hPath.height
        };
        if (hv.width > 0)
            Utils::DrawTextureTiled(pathTex, src, hv, { 0, 0 }, 0, 2, WHITE);

        Rectangle plaza = {
            cx - Config::VILLAGE_HALF, cy - Config::VILLAGE_HALF,
            Config::VILLAGE_HALF * 2, Config::VILLAGE_HALF * 2
        };
        Rectangle pv = {
            std::max(vis.x, plaza.x), std::max(vis.y, plaza.y),
            std::min(vis.x + vis.width, plaza.x + plaza.width) -
                std::max(vis.x, plaza.x),
            std::min(vis.y + vis.height, plaza.y + plaza.height) -
                std::max(vis.y, plaza.y)
        };
        if (pv.width > 0 && pv.height > 0)
            Utils::DrawTextureTiled(pathTex, src, pv, { 0, 0 }, 0, 2,
                Color{ 180, 180, 180, 255 });
    }
    else {
        float cx = width / 2.0f;
        Rectangle path = { cx - Config::PATH_WIDTH / 2.0f,
                           height / 2.0f - 200.0f,
                           Config::PATH_WIDTH, (float)height };
        Rectangle pv = {
            path.x, std::max(vis.y, path.y), path.width,
            std::min(vis.y + vis.height, path.y + path.height) -
                std::max(vis.y, path.y)
        };
        if (pv.height > 0)
            Utils::DrawTextureTiled(pathTex, src, pv, { 0, 0 }, 0, 2, WHITE);
    }
}

void World::drawHouse(const House& h) const {
    Rectangle r = h.rect;
    DrawRectangle((int)(r.x - 8), (int)(r.y + r.height - 4),
        (int)(r.width + 16), 14, Color{ 0, 0, 0, 80 });
    DrawRectangleRec(r, Config::HOUSE_WALL);

    Rectangle roof = { r.x - 8, r.y - 8, r.width + 16, r.height + 12 };
    DrawRectangleRec(roof, Config::HOUSE_ROOF);

    Rectangle ridge = { roof.x, roof.y + roof.height * 0.35f,
                        roof.width, roof.height * 0.3f };
    DrawRectangleRec(ridge, Config::HOUSE_ROOF_TOP);
    DrawRectangleLinesEx(roof, 2.0f, Color{ 15, 10, 8, 255 });

    float doorW = 44, doorH = 22;
    Rectangle door;
    if (h.doorOnBottom)
        door = { r.x + r.width / 2 - doorW / 2,
                 r.y + r.height - doorH + 8, doorW, doorH };
    else
        door = { r.x + r.width / 2 - doorW / 2, r.y - 6, doorW, doorH };

    DrawRectangleRec(door, Config::HOUSE_DOOR);
    DrawRectangleLinesEx(door, 2.0f, Color{ 20, 15, 8, 255 });

    DrawRectangle((int)(r.x + 30), (int)(r.y + 50), 30, 30,
        Config::HOUSE_WINDOW);
    DrawRectangleLines((int)(r.x + 30), (int)(r.y + 50), 30, 30,
        Color{ 20, 15, 8, 255 });

    DrawRectangle((int)(r.x + r.width - 60), (int)(r.y + 50), 30, 30,
        Config::HOUSE_WINDOW);
    DrawRectangleLines((int)(r.x + r.width - 60), (int)(r.y + 50), 30, 30,
        Color{ 20, 15, 8, 255 });

    if (!h.name.empty()) {
        int tw = MeasureText(h.name.c_str(), 16);
        DrawText(h.name.c_str(), (int)(r.x + r.width / 2 - tw / 2),
            (int)(r.y - 26), 16, Color{ 230, 200, 140, 255 });
    }
}

void World::drawFurniture(const Furniture& f) const {
    DrawRectangle((int)f.rect.x, (int)(f.rect.y + f.rect.height - 4),
        (int)f.rect.width, 6, Color{ 0, 0, 0, 70 });
    DrawRectangleRec(f.rect, f.color);
    DrawRectangleLinesEx(f.rect, 2.0f, Color{ 15, 10, 8, 255 });
}

void World::drawWall(const Wall& w) const {
    DrawRectangle((int)(w.rect.x + 4), (int)(w.rect.y + 4),
        (int)w.rect.width, (int)w.rect.height,
        Color{ 0, 0, 0, 100 });
    DrawRectangleRec(w.rect, w.color);
    DrawRectangleLinesEx(w.rect, 2.0f, Config::WALL_INNER_EDGE);
}

void World::drawFence(const Fence& f) const {
    DrawRectangleRec(f.rect, Config::FENCE_COLOR);
    DrawRectangleLinesEx(f.rect, 1.0f, Color{ 10, 8, 6, 255 });
}

void World::drawWell(const Well& w) const {
    DrawCircleV({ w.pos.x, w.pos.y + 4 }, w.radius + 4,
        Color{ 0, 0, 0, 80 });
    DrawCircleV(w.pos, w.radius, Config::WELL_COLOR);
    DrawCircleV(w.pos, w.radius * 0.55f, Config::WELL_DARK);
    DrawCircleLinesV(w.pos, w.radius, Color{ 15, 12, 10, 255 });
    DrawCircleLinesV(w.pos, w.radius * 0.55f, Color{ 15, 12, 10, 255 });
}

void World::drawDoor(const Door& d, bool hasKey) const {
    float w = d.width, h = d.height;
    Rectangle r = { d.position.x - w / 2, d.position.y - h / 2, w, h };

    DrawRectangle((int)(r.x - 4), (int)(r.y + r.height - 2),
        (int)(r.width + 8), 10, Color{ 0, 0, 0, 100 });

    Color base = Config::GATE_COLOR, dark = Config::GATE_DARK;
    if (!hasKey && !d.requiredKey.empty()) {
        base = Config::GATE_LOCKED;
        dark = Color{ 30, 20, 15, 255 };
    }

    DrawRectangleRec(r, base);
    DrawRectangleLinesEx(r, 3.0f, dark);

    for (int i = 0; i < 4; i++) {
        float x = r.x + 12 + i * (w - 24) / 3.0f;
        DrawRectangle((int)x, (int)r.y + 8, 3, (int)r.height - 16, dark);
    }

    if (!hasKey && !d.requiredKey.empty()) {
        DrawCircle((int)(r.x + w - 22), (int)(r.y + h / 2), 6, YELLOW);
        DrawCircleLines((int)(r.x + w - 22), (int)(r.y + h / 2), 6, DARKBROWN);
    }

    int tw = MeasureText(d.label.c_str(), 16);
    Color lc = (!hasKey && !d.requiredKey.empty())
        ? Color{ 200, 120, 100, 255 } : Color{ 200, 180, 140, 255 };
    DrawText(d.label.c_str(), (int)(r.x + w / 2 - tw / 2),
        (int)(r.y - 28), 16, lc);
}

void World::drawItem(const Item& it) const {
    if (it.collected) return;
    float t = (float)GetTime();
    float bob = sinf(t * 3.0f) * 2.0f;
    DrawCircleV({ it.position.x, it.position.y + bob + 8 },
        18, Color{ 0, 0, 0, 80 });
    DrawCircleV({ it.position.x, it.position.y + bob },
        12, Config::ITEM_GLOW);
    DrawCircleV({ it.position.x, it.position.y + bob },
        7, Config::ITEM_COLOR);
}

void World::drawEnemy(const Enemy& s) const {
    float t = (float)GetTime();

    DrawEllipse((int)s.position.x, (int)(s.position.y + s.radius * 0.9f),
        s.radius * 1.0f, s.radius * 0.4f, Color{ 0, 0, 0, 120 });

    if (s.isWolf) {
        
        float angle = atan2f(s.facing.y, s.facing.x) * RAD2DEG;
        Vector2 perp = { -s.facing.y, s.facing.x };

        
        DrawRectanglePro(
            { s.position.x, s.position.y, s.radius * 2.2f, s.radius * 1.1f },
            { s.radius * 1.1f, s.radius * 0.55f },
            angle, Config::WOLF_COLOR);

        
        Vector2 headPos = {
            s.position.x + s.facing.x * s.radius * 0.9f,
            s.position.y + s.facing.y * s.radius * 0.9f
        };
        DrawCircleV(headPos, s.radius * 0.55f, Config::WOLF_COLOR);

        
        Vector2 earL = {
            headPos.x + perp.x * s.radius * 0.35f - s.facing.x * s.radius * 0.15f,
            headPos.y + perp.y * s.radius * 0.35f - s.facing.y * s.radius * 0.15f
        };
        Vector2 earR = {
            headPos.x - perp.x * s.radius * 0.35f - s.facing.x * s.radius * 0.15f,
            headPos.y - perp.y * s.radius * 0.35f - s.facing.y * s.radius * 0.15f
        };
        DrawCircleV(earL, s.radius * 0.2f, Config::WOLF_COLOR);
        DrawCircleV(earR, s.radius * 0.2f, Config::WOLF_COLOR);

        
        DrawCircleV(headPos, s.radius * 0.1f, Config::WOLF_EYE);
        DrawCircleV({ headPos.x + s.facing.x * s.radius * 0.25f,
                      headPos.y + s.facing.y * s.radius * 0.25f },
            s.radius * 0.08f, Config::WOLF_EYE);
    }
    else {
        float wave = sinf(t * 2.0f + s.position.x * 0.01f) * 2.0f;

       
        Vector2 bodyPos = { s.position.x, s.position.y + wave * 0.5f };
        DrawCircleV(bodyPos, s.radius, Config::SHADOW_COLOR);

        
        for (int i = 0; i < 3; i++) {
            float a = t * 3.0f + i * 2.0f;
            Vector2 drip = {
                bodyPos.x + cosf(a) * s.radius * 0.4f,
                bodyPos.y + s.radius * 0.6f + sinf(a) * 3.0f
            };
            DrawCircleV(drip, s.radius * 0.4f, Config::SHADOW_COLOR);
        }

        
        DrawCircleLinesV(bodyPos, s.radius, Config::SHADOW_EDGE);

       
        Color eyeCol = (s.state == 2) ? Config::SHADOW_EYE_CHASE
            : Config::SHADOW_EYE_CALM;
        Vector2 perp = { -s.facing.y, s.facing.x };
        Vector2 eyeCenter = {
            bodyPos.x + s.facing.x * s.radius * 0.3f,
            bodyPos.y + s.facing.y * s.radius * 0.3f
        };
        DrawCircleV({ eyeCenter.x + perp.x * s.radius * 0.3f,
                      eyeCenter.y + perp.y * s.radius * 0.3f },
            s.radius * 0.13f, eyeCol);
        DrawCircleV({ eyeCenter.x - perp.x * s.radius * 0.3f,
                      eyeCenter.y - perp.y * s.radius * 0.3f },
            s.radius * 0.13f, eyeCol);
    }
}

void World::drawNPC(const NPC& n) const {
    float t = (float)GetTime();
    Vector2 pos = n.position;


    if (n.isGhost) {
        pos.y += sinf(t * 1.5f + n.position.x * 0.01f) * 3.0f;
    }

    DrawEllipse((int)pos.x, (int)(pos.y + n.radius * 0.9f),
        n.radius * 0.9f, n.radius * 0.35f, Color{ 0, 0, 0, 90 });


    DrawRectanglePro(
        { pos.x, pos.y, n.radius * 1.3f, n.radius * 1.8f },
        { n.radius * 0.65f, n.radius * 0.9f },
        0.0f, n.color);

    
    DrawCircleV({ pos.x, pos.y - n.radius * 0.35f },
        n.radius * 0.75f, n.color);


    DrawCircleLinesV({ pos.x, pos.y - n.radius * 0.35f },
        n.radius * 0.75f, Color{ 15, 10, 20, 200 });


    Color eye = n.isGhost
        ? Color{ 220, 220, 255, 220 }
    : Color{ 20, 15, 25, 255 };
    DrawCircleV({ pos.x - n.radius * 0.2f, pos.y - n.radius * 0.4f },
        n.radius * 0.1f, eye);
    DrawCircleV({ pos.x + n.radius * 0.2f, pos.y - n.radius * 0.4f },
        n.radius * 0.1f, eye);

    int tw = MeasureText(n.name.c_str(), 14);
    DrawText(n.name.c_str(),
        (int)(pos.x - tw / 2),
        (int)(pos.y - n.radius * 1.6f), 14,
        Color{ 220, 200, 170, 220 });
}

void World::drawAltar(const Altar& a) const {
    float t = (float)GetTime();
    float pulse = 0.5f + 0.5f * sinf(t * 2.0f);
    float r = 40.0f + pulse * 12.0f;
    DrawCircleV(a.position, r, Config::ALTAR_GLOW);
    DrawRectangleRec(a.rect, Config::FURNITURE_DARK);
    DrawRectangleLinesEx(a.rect, 3.0f, Config::ALTAR_COLOR);
    Color glow = { 200, 140, 240,
                   (unsigned char)(150 + pulse * 100) };
    DrawCircleV(a.position, 12.0f, glow);
}

void World::drawHouses(const Vector2& p) const {
    auto sorted = houses;
    std::sort(sorted.begin(), sorted.end(),
        [](const House& a, const House& b) {
            return a.rect.y < b.rect.y;
        });
    for (const auto& h : sorted) {
        if (fabsf(h.rect.x - p.x) > 1500) continue;
        if (fabsf(h.rect.y - p.y) > 1500) continue;
        drawHouse(h);
    }
    for (const auto& f : fences) {
        if (fabsf(f.rect.x - p.x) > 1500) continue;
        if (fabsf(f.rect.y - p.y) > 1500) continue;
        drawFence(f);
    }
    for (const auto& w : wells) {
        if (fabsf(w.pos.x - p.x) > 1500) continue;
        if (fabsf(w.pos.y - p.y) > 1500) continue;
        drawWell(w);
    }
}

void World::drawDoors(const Vector2& p,
    const std::vector<std::string>& inv) const {
    auto has = [&](const std::string& k) {
        for (const auto& s : inv) if (s == k) return true;
        return false;
        };
    for (const auto& d : doors) {
        if (fabsf(d.position.x - p.x) > 1500) continue;
        if (fabsf(d.position.y - p.y) > 1500) continue;
        drawDoor(d, d.requiredKey.empty() || has(d.requiredKey));
    }
}

void World::drawFurnitureAll() const {
    for (const auto& w : interiorWalls) drawWall(w);
    for (const auto& f : furniture)     drawFurniture(f);
    for (const auto& it : items)        drawItem(it);
    for (const auto& a : altars)        drawAltar(a);
}

void World::drawEnemies(const Vector2& p) const {
    auto sorted = enemies;
    std::sort(sorted.begin(), sorted.end(),
        [](const Enemy& a, const Enemy& b) {
            return a.position.y < b.position.y;
        });
    for (const auto& s : sorted) {
        if (fabsf(s.position.x - p.x) > 1500) continue;
        if (fabsf(s.position.y - p.y) > 1500) continue;
        drawEnemy(s);
    }
}

void World::drawNPCs(const Vector2& p) const {
    for (const auto& n : npcs) {
        if (fabsf(n.position.x - p.x) > 1500) continue;
        if (fabsf(n.position.y - p.y) > 1500) continue;
        drawNPC(n);
    }
}

void World::drawTrees(const Vector2& p) const {
    auto sorted = trees;
    std::sort(sorted.begin(), sorted.end(),
        [](const Tree& a, const Tree& b) { return a.pos.y < b.pos.y; });

    const Color leafShades[3] = {
        { 12, 20, 14, 255 },
        { 22, 34, 18, 255 },
        { 34, 44, 22, 255 },
    };

    for (const auto& t : sorted) {
        if (fabsf(t.pos.x - p.x) > 1500) continue;
        if (fabsf(t.pos.y - p.y) > 1500) continue;

        Color leaf = leafShades[t.shade % 3];

        DrawEllipse((int)t.pos.x, (int)(t.pos.y + 8),
            t.crownRadius * 0.75f, t.crownRadius * 0.4f,
            Color{ 0, 0, 0, 90 });

        for (int i = 0; i < 4; i++) {
            float a = i * 1.57f + t.swaySeed;
            Vector2 rootEnd = {
                t.pos.x + cosf(a) * t.trunkRadius * 1.5f,
                t.pos.y + sinf(a) * t.trunkRadius * 0.4f + 4
            };
            DrawLineEx(t.pos, rootEnd, 3.0f,
                Color{ 10, 8, 6, 200 });
        }

        DrawCircleV(t.pos, t.trunkRadius, Config::TREE_TRUNK);
        DrawCircleLinesV(t.pos, t.trunkRadius,
            Color{ 8, 6, 4, 255 });

        for (int i = 0; i < 5; i++) {
            float angle = (float)i * 1.256f + t.swaySeed;
            float r = t.crownRadius * 0.55f;
            Vector2 off = { cosf(angle) * r * 0.6f,
                            sinf(angle) * r * 0.6f };
            DrawCircleV({ t.pos.x + off.x,
                          t.pos.y - t.crownRadius * 0.3f + off.y },
                t.crownRadius * 0.55f, leaf);
        }

        for (int i = 0; i < 5; i++) {
            float angle = (float)i * 1.256f + t.swaySeed;
            float r = t.crownRadius * 0.55f;
            Vector2 off = { cosf(angle) * r * 0.6f,
                            sinf(angle) * r * 0.6f };
            DrawCircleLinesV({ t.pos.x + off.x,
                               t.pos.y - t.crownRadius * 0.3f + off.y },
                t.crownRadius * 0.55f,
                Color{ 8, 12, 8, 200 });
        }
    }
}

void World::drawDecorations(const Vector2& p) const {
    for (const auto& d : decorations) {
        if (fabsf(d.pos.x - p.x) > 1500) continue;
        if (fabsf(d.pos.y - p.y) > 1500) continue;

        switch (d.type) {
        case DecoType::Grass: {
            Color c = { 32, 62, 26, 255 };
            for (int i = 0; i < 5; i++) {
                float a = d.seed + i * 0.4f;
                float dx = cosf(a) * d.size * 0.3f;
                DrawLineEx(
                    { d.pos.x + dx, d.pos.y + d.size * 0.2f },
                    { d.pos.x + dx + sinf(a) * d.size,
                      d.pos.y - d.size },
                    1.2f, c);
            }
            break;
        }

        case DecoType::Bush: {
            Color c1 = { 22, 40, 18, 255 };
            Color c2 = { 32, 52, 22, 255 };
            DrawCircleV(d.pos, d.size, c1);
            DrawCircleV({ d.pos.x + d.size * 0.35f,
                          d.pos.y + d.size * 0.15f },
                d.size * 0.7f, c2);
            DrawCircleV({ d.pos.x - d.size * 0.35f,
                          d.pos.y + d.size * 0.1f },
                d.size * 0.6f, c2);
            DrawCircleLinesV(d.pos, d.size,
                Color{ 8, 16, 8, 200 });
            break;
        }

        case DecoType::Rock: {
            Color base = { 82, 80, 78, 255 };
            Color hi = { 105, 102, 98, 255 };
            Color lo = { 50, 48, 46, 255 };
            DrawCircleV({ d.pos.x + 1, d.pos.y + 2 },
                d.size, Color{ 0, 0, 0, 100 });
            DrawCircleV(d.pos, d.size, base);
            DrawCircleV({ d.pos.x - d.size * 0.35f,
                          d.pos.y - d.size * 0.35f },
                d.size * 0.5f, hi);
            DrawCircleV({ d.pos.x + d.size * 0.3f,
                          d.pos.y + d.size * 0.3f },
                d.size * 0.4f, lo);
            DrawCircleLinesV(d.pos, d.size,
                Color{ 30, 28, 26, 255 });
            break;
        }

        case DecoType::Mushroom: {
            DrawRectangle((int)(d.pos.x - 1),
                (int)(d.pos.y),
                3, (int)d.size,
                Color{ 210, 200, 180, 255 });
            DrawCircleV(d.pos, d.size * 0.75f,
                Color{ 150, 45, 45, 255 });
            DrawCircleV({ d.pos.x - d.size * 0.25f,
                          d.pos.y - d.size * 0.25f },
                d.size * 0.2f,
                Color{ 230, 210, 190, 255 });
            DrawCircleV({ d.pos.x + d.size * 0.2f,
                          d.pos.y - d.size * 0.1f },
                d.size * 0.15f,
                Color{ 230, 210, 190, 255 });
            break;
        }

        case DecoType::Flower: {
            Color petal;
            int k = (int)d.seed % 3;
            if (k == 0)      petal = { 210, 170, 70, 255 };
            else if (k == 1) petal = { 190, 110, 170, 255 };
            else             petal = { 210, 200, 210, 255 };

            for (int i = 0; i < 5; i++) {
                float a = (float)i * 1.256f + d.seed;
                DrawCircleV({
                    d.pos.x + cosf(a) * d.size * 0.35f,
                    d.pos.y + sinf(a) * d.size * 0.35f },
                    d.size * 0.32f, petal);
            }
            DrawCircleV(d.pos, d.size * 0.18f,
                Color{ 240, 220, 130, 255 });
            break;
        }
        }
    }
}

bool World::circleVsRect(Vector2 c, float r, Rectangle rect) const {
    float cx = std::max(rect.x, std::min(c.x, rect.x + rect.width));
    float cy = std::max(rect.y, std::min(c.y, rect.y + rect.height));
    float dx = c.x - cx, dy = c.y - cy;
    return (dx * dx + dy * dy) < r * r;
}

bool World::collides(Vector2 pos, float radius) const {
    if (pos.x < radius || pos.y < radius) return true;
    if (pos.x > width - radius) return true;
    if (pos.y > height - radius) return true;

    for (const auto& t : trees) {
        if (fabsf(t.pos.x - pos.x) > 100) continue;
        if (fabsf(t.pos.y - pos.y) > 100) continue;
        if (Vector2Distance(pos, t.pos) < radius + t.trunkRadius) return true;
    }
    for (const auto& h : houses)
        if (circleVsRect(pos, radius, h.rect)) return true;
    for (const auto& f : fences)
        if (circleVsRect(pos, radius, f.rect)) return true;
    for (const auto& w : wells)
        if (Vector2Distance(pos, w.pos) < radius + w.radius) return true;
    for (const auto& f : furniture)
        if (circleVsRect(pos, radius, f.rect)) return true;
    for (const auto& w : interiorWalls)
        if (circleVsRect(pos, radius, w.rect)) return true;
    return false;
}

int World::doorNear(Vector2 pos) const {
    for (int i = 0; i < (int)doors.size(); i++)
        if (Vector2Distance(pos, doors[i].position) < Config::INTERACT_RADIUS)
            return i;
    return -1;
}

int World::itemNear(Vector2 pos) const {
    for (int i = 0; i < (int)items.size(); i++) {
        if (items[i].collected) continue;
        if (Vector2Distance(pos, items[i].position) < Config::INTERACT_RADIUS)
            return i;
    }
    return -1;
}

int World::houseDoorNear(Vector2 pos, Vector2& outDoor) const {
    for (int i = 0; i < (int)houses.size(); i++) {
        const House& h = houses[i];
        if (h.name.empty()) continue;
        float dx = h.rect.x + h.rect.width / 2;
        float dy = h.doorOnBottom ? h.rect.y + h.rect.height + 20
            : h.rect.y - 20;
        Vector2 dp = { dx, dy };
        if (Vector2Distance(pos, dp) < Config::INTERACT_RADIUS) {
            outDoor = dp;
            return i;
        }
    }
    return -1;
}

int World::altarNear(Vector2 pos) const {
    for (int i = 0; i < (int)altars.size(); i++)
        if (Vector2Distance(pos, altars[i].position) < 140.0f) return i;
    return -1;
}

int World::npcNear(Vector2 pos) const {
    for (int i = 0; i < (int)npcs.size(); i++)
        if (Vector2Distance(pos, npcs[i].position) <
            Config::INTERACT_RADIUS + 20.0f)
            return i;
    return -1;
}

Vector2 World::findFreeSpot(Vector2 around, float minR, float maxR,
    float bodyRadius) const {
    for (int i = 0; i < 300; i++) {
        float angle = (float)GetRandomValue(0, 359) * DEG2RAD;
        float r = (float)GetRandomValue((int)minR, (int)maxR);
        Vector2 p = { around.x + cosf(angle) * r,
                      around.y + sinf(angle) * r };
        if (p.x < 200 || p.y < 200 ||
            p.x > width - 200 || p.y > height - 200) continue;
        if (!collides(p, bodyRadius)) return p;
    }
    return around;
}

void Enemy::moveToward(Vector2 target, float speed, float dt, const World& w) {
    Vector2 dir = Vector2Subtract(target, position);
    if (Vector2Length(dir) < 0.1f) return;
    dir = Vector2Normalize(dir);
    facing = dir;
    Vector2 delta = { dir.x * speed * dt, dir.y * speed * dt };

    bool movedX = false, movedY = false;

    Vector2 np = position;
    np.x += delta.x;
    if (!w.collides(np, radius)) { position.x = np.x; movedX = true; }

    np = position;
    np.y += delta.y;
    if (!w.collides(np, radius)) { position.y = np.y; movedY = true; }

    if (!movedX && !movedY) {
        for (int i = 0; i < 8; i++) {
            float a = (float)i * 45.0f * DEG2RAD;
            Vector2 tryP = { position.x + cosf(a) * speed * dt,
                             position.y + sinf(a) * speed * dt };
            if (!w.collides(tryP, radius)) {
                position = tryP;
                break;
            }
        }
    }
}

void Enemy::update(float dt, const Vector2& playerPos, bool playerMoving,
    const World& w) {
    if (hp <= 0) return;
    float dist = Vector2Distance(position, playerPos);
    float sight = isWolf ? Config::WOLF_SIGHT
        : (playerMoving ? Config::SHADOW_SIGHT
            : Config::SHADOW_HEAR);

    if (dist < sight) { state = 2; lastKnownPlayer = playerPos; }
    else if (state == 2 && dist > sight * 1.4f) state = 1;
    else if (state == 1 &&
        Vector2Distance(position, lastKnownPlayer) < 30.0f) {
        state = 0; patrolTimer = 1.0f;
    }

    float chaseSpeed = isWolf ? Config::WOLF_CHASE_SPEED
        : Config::SHADOW_CHASE_SPEED;
    float patrolSpeed = isWolf ? 90.0f : Config::SHADOW_PATROL_SPEED;

    if (state == 0) {
        patrolTimer -= dt;
        if (patrolTimer <= 0.0f ||
            Vector2Distance(position, patrolTarget) < 20.0f) {
            float a = (float)GetRandomValue(0, 359) * DEG2RAD;
            float r = (float)GetRandomValue(80, 220);
            patrolTarget = { patrolCenter.x + cosf(a) * r,
                             patrolCenter.y + sinf(a) * r };
            patrolTimer = (float)GetRandomValue(2, 5);
        }
        moveToward(patrolTarget, patrolSpeed, dt, w);
    }
    else if (state == 1) {
        moveToward(lastKnownPlayer, patrolSpeed * 1.4f, dt, w);
    }
    else {
        moveToward(playerPos, chaseSpeed, dt, w);
    }

    attackTimer -= dt;
}

void World::spawnBoss() {
    Boss b;
    b.position = { width / 2.0f, 400.0f };
    b.hp = b.maxHp = 200;
    b.radius = 40.0f;
    b.attackCooldown = 0.0f;
    b.minionTimer = 6.0f;
    b.alive = true;
    bosses.push_back(b);
}

void World::drawBoss(const Boss& b) const {
    if (!b.alive) return;

    float t = (float)GetTime();
    float pulse = 0.5f + 0.5f * sinf(t * 2.5f);

    float auraR = b.radius * 1.8f + pulse * 8.0f;
    DrawCircleV(b.position, auraR,
        Color{ 90, 30, 130,
               (unsigned char)(40 + pulse * 40) });

    DrawCircleV({ b.position.x, b.position.y + 8 },
        b.radius * 1.3f, Color{ 0, 0, 0, 120 });

    DrawCircleV(b.position, b.radius, Config::SHADOW_COLOR);
    DrawCircleLinesV(b.position, b.radius, Config::SHADOW_EDGE);
    DrawCircleLinesV(b.position, b.radius * 0.7f, Config::SHADOW_EDGE);

    float ex = b.facing.x * 10.0f;
    float ey = b.facing.y * 8.0f;
    Vector2 perp = { -b.facing.y, b.facing.x };

    float eyeR = 5.0f + pulse * 2.0f;
    DrawCircleV({ b.position.x - 10 + ex + perp.x * 8,
                  b.position.y - 5 + ey + perp.y * 8 },
        eyeR, Color{ 255, 60, 60, 255 });
    DrawCircleV({ b.position.x + 10 + ex + perp.x * 8,
                  b.position.y - 5 + ey + perp.y * 8 },
        eyeR, Color{ 255, 60, 60, 255 });

    int tw = MeasureText("THE SHADOW", 18);
    DrawText("THE SHADOW",
        (int)(b.position.x - tw / 2),
        (int)(b.position.y - b.radius - 30),
        18, Color{ 220, 140, 140, 255 });
}

void World::drawBosses(const Vector2& playerPos) const {
    for (const auto& b : bosses) {
        if (fabsf(b.position.x - playerPos.x) > 1500) continue;
        if (fabsf(b.position.y - playerPos.y) > 1500) continue;
        drawBoss(b);
    }
}