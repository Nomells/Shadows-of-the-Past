#pragma once
#include "raylib.h"
#include "NPC.h"
#include <vector>
#include <string>

enum class DecoType { Grass, Bush, Rock, Mushroom, Flower };

struct Decoration {
    Vector2  pos;
    DecoType type;
    float    size;
    float    seed;
};

struct Tree {
    Vector2 pos;
    float   trunkRadius, crownRadius, swaySeed;
    int     shade = 0;
};

struct House {
    Rectangle   rect;
    bool        doorOnBottom;
    bool        isMainBuilding;
    std::string name, target;
};

struct Fence { Rectangle rect; };
struct Well { Vector2 pos; float radius; };

struct Furniture {
    Rectangle   rect;
    Color       color;
    std::string label;
};

struct Wall {
    Rectangle rect;
    Color     color;
};

struct Item {
    Vector2     position;
    std::string id, displayName, note;
    int         scoreValue = 100;
    bool        collected = false;
};

struct Door {
    Vector2     position;
    std::string label, target;
    Vector2     spawnInTarget;
    std::string requiredKey;
    float       width = 160.0f;
    float       height = 80.0f;
};

struct Altar {
    Vector2   position;
    Rectangle rect;
    bool      used = false;
};

struct Enemy {
    Vector2 position;
    Vector2 facing{ 1.0f, 0.0f };
    int     state = 0;
    Vector2 patrolCenter, patrolTarget, lastKnownPlayer;
    float   patrolTimer = 0.0f;
    float   radius = 18.0f;
    bool    isWolf = false;
    int     hp = 0;
    float   attackTimer = 0.0f;

    void moveToward(Vector2 target, float speed, float dt, const class World& w);
    void update(float dt, const Vector2& playerPos, bool playerMoving,
        const class World& w);
};

struct Boss {
    Vector2 position;
    Vector2 facing{ 1.0f, 0.0f };
    int     hp = 200;
    int     maxHp = 200;
    float   radius = 40.0f;
    float   attackCooldown = 0.0f;
    float   minionTimer = 0.0f;
    bool    alive = true;
};

class World {
public:
    int width = 8000;
    int height = 8000;

    Texture2D groundTex{}, pathTex{};

    std::vector<Tree>       trees;
    std::vector<House>      houses;
    std::vector<Fence>      fences;
    std::vector<Well>       wells;
    std::vector<Door>       doors;
    std::vector<Furniture>  furniture;
    std::vector<Wall>       interiorWalls;
    std::vector<Item>       items;
    std::vector<Enemy>      enemies;
    std::vector<Altar>      altars;
    std::vector<NPC>        npcs;
    std::vector<Boss>       bosses;
    std::vector<Decoration> decorations;

    std::string locationName = "village";
    bool        isVillage = true;
    bool        isInterior = false;
    Color       interiorFloor = { 55, 42, 32, 255 };
    Color       interiorWallColor = { 62, 52, 42, 255 };

    void init();
    void shutdown();

    void clear();

    void buildFor(const std::string& name);

    void spawnBoss();

    void drawGround(const Camera2D& cam) const;
    void drawHouses(const Vector2& playerPos) const;
    void drawDoors(const Vector2& playerPos,
        const std::vector<std::string>& inv) const;
    void drawFurnitureAll() const;
    void drawEnemies(const Vector2& playerPos) const;
    void drawBosses(const Vector2& playerPos) const;
    void drawNPCs(const Vector2& playerPos) const;
    void drawTrees(const Vector2& playerPos) const;
    void drawDecorations(const Vector2& playerPos) const;

    bool collides(Vector2 pos, float radius) const;

    int doorNear(Vector2 pos) const;
    int itemNear(Vector2 pos) const;
    int houseDoorNear(Vector2 pos, Vector2& outDoor) const;
    int altarNear(Vector2 pos) const;
    int npcNear(Vector2 pos) const;

    Vector2 findFreeSpot(Vector2 around, float minR, float maxR,
        float bodyRadius) const;

private:
    void generateTextures();

    bool isOnPath(float x, float y) const;
    bool isInVillage(float x, float y) const;
    bool isMainBuildingArea(float x, float y) const;

    void placeTrees(int treeCount);
    void placeEnemies(int shadows, int wolves);
    void placeDecorations(int count);

    void placeVillage();
    void buildOutdoor(const std::string& baseName,
        const std::string& displayName);
    Vector2 getVillageGatePosition(const std::string& baseName) const;

    void addFurniture(Rectangle r, Color c, const std::string& label = "");
    void addWall(float x, float y, float w, float h, Color c);
    void addItem(Vector2 pos, const std::string& id,
        const std::string& name, const std::string& note = "",
        int scoreValue = 100);
    void addDoor(Vector2 pos, const std::string& label,
        const std::string& target, Vector2 spawnInTarget,
        const std::string& reqKey = "");
    void addNPC(Vector2 pos, const std::string& name,
        std::vector<std::string> lines, Color col,
        const std::string& loc);

    void buildRoom(float x, float y, float w, float h,
        float doorWidth, Color wallColor,
        float doorOffsetX = -1.0f);

    void buildHouseInterior();
    void buildSchoolInterior();
    void buildSchoolInterior2();
    void buildHospitalInterior();
    void buildHospitalInterior2();
    void buildChurchInterior();
    void buildHiddenRoom();
    void buildChurchCrypt();

    void buildVillageAll();

    Rectangle visibleRect(const Camera2D& cam) const;
    void drawHouse(const House& h) const;
    void drawFurniture(const Furniture& f) const;
    void drawWall(const Wall& w) const;
    void drawFence(const Fence& f) const;
    void drawWell(const Well& w) const;
    void drawDoor(const Door& d, bool hasKey) const;
    void drawItem(const Item& it) const;
    void drawEnemy(const Enemy& s) const;
    void drawBoss(const Boss& b) const;
    void drawNPC(const NPC& n) const;
    void drawAltar(const Altar& a) const;

    bool circleVsRect(Vector2 c, float r, Rectangle rect) const;
};