#pragma once
#include "Scene.h"
#include "GameContext.h"
#include "World.h"
#include "Player.h"
#include "Dialogue.h"
#include "HUD.h"
#include "DialogueTree.h"
#include "ShadowCaster.h"
#include "Items.h"
#include <string>
#include <vector>

enum class GamePhase { Intro, Playing, Paused, Ending, Dead, Inventory };

class GameplayScene : public Scene {
public:
    static constexpr float NPC_SPEED = 75.0f;
    static constexpr float NPC_FLEE_SPEED = 165.0f;
    static constexpr float NPC_FLEE_RADIUS = 300.0f;
    static constexpr float NPC_SAFE_RADIUS = 520.0f;
    static constexpr float NPC_WANDER_RADIUS = 130.0f;
    static constexpr float NPC_HIDE_TIME = 6.0f;
    static constexpr float NPC_BODY_RADIUS = 18.0f;

    GameContext& ctx;
    SceneId& nextScene;

    World    world;
    Player   player;
    Dialogue dialogue;
    HUD      hud;

    GamePhase phase = GamePhase::Intro;
    int       introPage = 0;
    float     introTimer = 0.0f;

    std::vector<std::string> knownTasks;
    std::vector<float>       taskAppearTime;
    float                    journalOpenTime = 0.0f;

    bool  showTaskPopup = false;
    float taskPopupTimer = 0.0f;
    std::vector<std::string> lastSeenTasks;

    std::vector<std::string> inventory;

    int   score = 0;
    float gameTime = 0.0f;

    std::string hintText, locationTitle;
    std::string pickupText, lockedMessage;
    float       pickupTimer = 0.0f, lockedTimer = 0.0f;

    bool  photoFlashActive = false;
    float photoFlashTimer = 0.0f;

    float shakeTime = 0.0f;
    float shakeIntensity = 0.0f;
    float damageFlashTimer = 0.0f;
    float bossKillFlashTimer = 0.0f;
    float deathTimer = 0.0f;

    bool hiddenRoomUnlocked = false;

    std::string endingName;
    Color       endingColor = WHITE;
    std::string endingBody;

    Camera2D camera{};

    RenderTexture2D target{};
    RenderTexture2D lightMaskRT{};
    ShadowCaster    shadowCaster;
    Shader  postShader{};
    int     uResolution, uTime, uSanity, uAberration, uVignette, uGrain;
    float   shaderTime = 0.0f;

    int lastScreenW = 0;
    int lastScreenH = 0;

    float stepAccum = 0.0f;
    bool  showMap = false;
    bool  showJournal = false;
    bool  bossSpawned = false;
    int   pauseSelection = 0;

    int   invSelection = 0;
    float invOpenTime = 0.0f;

    std::vector<DialogueTree> dialogueTrees;
    int activeTreeIndex = -1;
    int selectedOption = 0;
    int talkingToNpcIndex = -1;

    std::vector<std::string> flags;

    GameplayScene(GameContext& c, SceneId& next);
    ~GameplayScene();

    void update(float dt) override;
    void draw() override;
    bool isFinished() const override;

    bool hasFlag(const std::string& f) const;
    void setFlag(const std::string& f);

    void shake(float intensity, float duration);

private:
    bool hasItem(const std::string& id) const;
    void addItem(const std::string& id);
    int  keysCount() const;
    int  notesCount() const;

    std::string titleFor(const std::string& n) const;
    void changeLocation(const std::string& target, Vector2 spawn);
    void loadProgress();

    void triggerEnding();
    void gameOver();

    void handleInteractions();

    void updateIntro(float dt);
    void updatePlaying(float dt);
    void updateInventory(float dt);
    void updateSanity(float dt);
    void updateEnemies(float dt);
    void updateBosses(float dt);
    void updateNPCs(float dt);
    void handlePlayerAttack();

    void closeAnyDialogue();
    float nearestThreatDistance(Vector2 from) const;
    Vector2 pickFleeTarget(const NPC& npc) const;

    void buildDialogueTrees();
    void updateTreeDialogue(float dt);
    void drawTreeDialogue() const;
    void applyOptionEffect(const DialogueOption& opt);

    void drawSky() const;
    void drawLightMask();
    void renderWorld();

    std::vector<Rectangle> buildObstacles() const;

    void drawHUD() const;
    void drawHint() const;
    void drawPickup() const;
    void drawLocked() const;
    void drawBossHUD() const;
    void drawMiniMap() const;
    void drawJournalScreen() const;
    void drawScreenEffects() const;
    void drawTaskPopup() const;
    void drawInventory() const;
    Color colorForLocation(const std::string& loc) const;

    std::vector<std::string> buildCurrentTasks() const;
    std::vector<std::string> buildInventorySlots() const;

    void drawIntro() const;
    void drawPaused() const;
    void drawEndingScreen() const;
    void drawDeadScreen() const;

    void updateRenderTargets();
    void tickTaskPopup(float dt);
};