#include "GameplayScene.h"
#include "Config.h"
#include "SaveManager.h"
#include "raymath.h"
#include <algorithm>
#include <fstream>
#include <sstream>
#include <cmath>

const char* POST_FRAG = R"(
#version 330
in vec2 fragTexCoord;
in vec4 fragColor;
out vec4 finalColor;
uniform sampler2D texture0;
uniform vec2  resolution;
uniform float time;
uniform float sanity;
uniform float aberration;
uniform float vignetteStrength;
uniform float grainStrength;

void main() {
    vec2 uv = fragTexCoord;
    vec2 center = vec2(0.5);
    vec2 dir = uv - center;
    float dist = length(dir);

    float ab = aberration * (0.5 + dist);
    vec2 ruv = uv + dir * ab;
    vec2 buv = uv - dir * ab;
    float r = texture(texture0, ruv).r;
    float g = texture(texture0, uv).g;
    float b = texture(texture0, buv).b;
    vec3 col = vec3(r, g, b);

    float vig = 1.0 - dist * dist * vignetteStrength;
    col *= clamp(vig, 0.0, 1.0);

    float n = fract(sin(dot(uv * resolution + time * 100.0, vec2(12.9898, 78.233))) * 43758.5453);
    col += (n - 0.5) * grainStrength;

    float gray = dot(col, vec3(0.299, 0.587, 0.114));
    float desat = clamp(1.0 - sanity / 100.0, 0.0, 1.0) * 0.7;
    col = mix(col, vec3(gray), desat);

    finalColor = vec4(col, 1.0);
}
)";

GameplayScene::GameplayScene(GameContext& c, SceneId& next)
    : ctx(c), nextScene(next) {

    world.init();
    buildDialogueTrees();

    if (ctx.loadSave && SaveManager::hasProgress()) {
        loadProgress();
    }
    else {
        player.position = world.findFreeSpot(
            { Config::VILLAGE_CENTER.x + 200,
              Config::VILLAGE_CENTER.y + 400 },
            0.0f, 80.0f, Config::PLAYER_RADIUS + 4.0f);

        camera.target = player.position;
        camera.offset = { GetScreenWidth() / 2.0f,
                          GetScreenHeight() / 2.0f };
        camera.zoom = 1.0f;

        locationTitle = "Village";
        phase = GamePhase::Intro;
        introPage = 0;
        introTimer = 0.0f;
    }

    lastScreenW = GetScreenWidth();
    lastScreenH = GetScreenHeight();

    target = LoadRenderTexture(lastScreenW, lastScreenH);
    lightMaskRT = LoadRenderTexture(lastScreenW, lastScreenH);
    postShader = LoadShaderFromMemory(nullptr, POST_FRAG);

    SetTextureFilter(lightMaskRT.texture, TEXTURE_FILTER_BILINEAR);

    uResolution = GetShaderLocation(postShader, "resolution");
    uTime = GetShaderLocation(postShader, "time");
    uSanity = GetShaderLocation(postShader, "sanity");
    uAberration = GetShaderLocation(postShader, "aberration");
    uVignette = GetShaderLocation(postShader, "vignetteStrength");
    uGrain = GetShaderLocation(postShader, "grainStrength");

    if (camera.offset.x == 0.0f && camera.offset.y == 0.0f) {
        camera.offset = { GetScreenWidth() / 2.0f,
                          GetScreenHeight() / 2.0f };
        camera.zoom = 1.0f;
    }

    lastSeenTasks = buildCurrentTasks();
    showTaskPopup = false;
    taskPopupTimer = 0.0f;
}

GameplayScene::~GameplayScene() {
    UnloadShader(postShader);
    UnloadRenderTexture(target);
    UnloadRenderTexture(lightMaskRT);
    world.shutdown();
}

void GameplayScene::updateRenderTargets() {
    int sw = GetScreenWidth();
    int sh = GetScreenHeight();
    if (sw == lastScreenW && sh == lastScreenH) return;

    UnloadRenderTexture(target);
    UnloadRenderTexture(lightMaskRT);

    target = LoadRenderTexture(sw, sh);
    lightMaskRT = LoadRenderTexture(sw, sh);
    SetTextureFilter(lightMaskRT.texture, TEXTURE_FILTER_BILINEAR);

    camera.offset = { sw / 2.0f, sh / 2.0f };

    lastScreenW = sw;
    lastScreenH = sh;
}

void GameplayScene::tickTaskPopup(float dt) {
    if (showTaskPopup) {
        taskPopupTimer -= dt;
        if (taskPopupTimer <= 0.0f) {
            showTaskPopup = false;
            taskPopupTimer = 0.0f;
        }
    }

    auto tasks = buildCurrentTasks();
    bool hasNew = false;
    for (const auto& t : tasks) {
        bool found = false;
        for (const auto& p : lastSeenTasks) {
            if (p == t) { found = true; break; }
        }
        if (!found) { hasNew = true; break; }
    }
    lastSeenTasks = tasks;

    if (hasNew) {
        showTaskPopup = true;
        taskPopupTimer = 6.0f;
    }
}

void GameplayScene::shake(float intensity, float duration) {
    if (intensity > shakeIntensity) {
        shakeIntensity = intensity;
        shakeTime = duration;
    }
}

bool GameplayScene::hasFlag(const std::string& f) const {
    for (const auto& s : flags) if (s == f) return true;
    return false;
}

void GameplayScene::setFlag(const std::string& f) {
    if (!hasFlag(f)) flags.push_back(f);
}

bool GameplayScene::hasItem(const std::string& id) const {
    for (const auto& s : inventory) if (s == id) return true;
    return false;
}

void GameplayScene::addItem(const std::string& id) {
    inventory.push_back(id);
}

int GameplayScene::keysCount() const {
    int n = 0;
    if (hasItem("key_rusty"))  n++;
    if (hasItem("key_school")) n++;
    if (hasItem("key_church")) n++;
    return n;
}

int GameplayScene::notesCount() const {
    const char* notes[] = {
        "diary_grandma", "photo_family", "school_note",
        "school_draw", "school_diary", "hospital_note",
        "medical_card", "church_book", "church_note"
    };
    int n = 0;
    for (const auto& id : notes) if (hasItem(id)) n++;
    return n;
}

std::string GameplayScene::titleFor(const std::string& n) const {
    if (n == "village")          return "Village";
    if (n == "school_grounds")   return "School Yard";
    if (n == "school_inside")    return "School - 1st Floor";
    if (n == "school_inside_2")  return "School - 2nd Floor";
    if (n == "hospital_grounds") return "Hospital Yard";
    if (n == "hospital_inside")  return "Hospital";
    if (n == "church_grounds")   return "Church Yard";
    if (n == "church_inside")    return "Church";
    if (n == "house_inside")     return "Grandma's House";
    if (n == "hidden_room")      return "Hidden Chamber";
    return n;
}

void GameplayScene::changeLocation(const std::string& target,
    Vector2 spawn) {
    closeAnyDialogue();
    world.buildFor(target);

    if (world.collides(spawn, Config::PLAYER_RADIUS + 2.0f))
        spawn = world.findFreeSpot(spawn, 0.0f, 400.0f,
            Config::PLAYER_RADIUS + 4.0f);

    player.position = spawn;
    player.facing = { 0, 1 };
    camera.target = spawn;
    locationTitle = titleFor(target);

    hiddenRoomUnlocked = hasItem("holy_symbol") && notesCount() >= 9;

    if (target == "church_inside" && keysCount() >= 3 && !bossSpawned) {
        world.spawnBoss();
        bossSpawned = true;
        pickupText = "The Shadow awakens...";
        pickupTimer = 3.0f;
    }

    ctx.sounds.playDoor();
}

void GameplayScene::loadProgress() {
    std::ifstream f(SaveManager::PROGRESS_FILE);
    if (!f.is_open()) return;

    std::string key, loc = "village";
    Vector2 pos = { Config::VILLAGE_CENTER.x, Config::VILLAGE_CENTER.y };
    float hp = Config::HP_MAX;
    float sanity = Config::SANITY_MAX;
    int   sc = 0;
    float tm = 0.0f;

    inventory.clear();

    while (f >> key) {
        if (key == "location") f >> loc;
        else if (key == "position") f >> pos.x >> pos.y;
        else if (key == "hp") f >> hp;
        else if (key == "sanity") f >> sanity;
        else if (key == "score") f >> sc;
        else if (key == "time")  f >> tm;
        else if (key == "inventory") {
            std::string line;
            std::getline(f, line);
            std::istringstream iss(line);
            std::string item;
            while (iss >> item) inventory.push_back(item);
        }
    }

    world.buildFor(loc);

    player.position = pos;
    player.hp = hp;
    player.sanity = sanity;
    score = sc;
    gameTime = tm;

    camera.target = pos;
    camera.offset = { GetScreenWidth() / 2.0f,
                      GetScreenHeight() / 2.0f };
    camera.zoom = 1.0f;

    locationTitle = titleFor(loc);
    hiddenRoomUnlocked = hasItem("holy_symbol") && notesCount() >= 9;

    if (loc == "church_inside" && keysCount() >= 3) {
        bossSpawned = true;
        if (world.bosses.empty()) world.spawnBoss();
    }

    phase = GamePhase::Playing;

    lastSeenTasks = buildCurrentTasks();
    showTaskPopup = false;
    taskPopupTimer = 0.0f;
    talkingToNpcIndex = -1;
}

void GameplayScene::buildDialogueTrees() {
    dialogueTrees.clear();

    {
        DialogueTree t;
        t.addNode(
            "Stranger:\n"
            "You came for her. Like all the others.",
            {
                { "Who are you?", 1, "", "" },
                { "Where is Anna?", 2, "", "" }
            });
        t.addNode(
            "Stranger:\n"
            "I am what remains of this place.\n"
            "A witness. Nothing more.",
            {
                { "Tell me about the keys.", 3, "", "" },
                { "Leave.", -1, "", "" }
            });
        t.addNode(
            "Stranger:\n"
            "Closer than you think. And further\n"
            "than you can bear.",
            {
                { "Tell me about the keys.", 3, "", "" },
                { "Leave.", -1, "", "" }
            });
        t.addNode(
            "Stranger:\n"
            "Three keys. Past, fear, truth.\n"
            "Every key has its price.",
            {
                { "I am not afraid.", 4, "", "" },
                { "I will pay it.", -1, "", "" }
            });
        t.addNode(
            "Stranger:\n"
            "Then you are a fool. Or a hero.\n"
            "Hard to tell the difference.",
            {
                { "Leave.", -1, "", "" }
            });
        dialogueTrees.push_back(t);
    }

    {
        DialogueTree t;
        t.addNode(
            "Priest:\n"
            "You have come to the end.\n"
            "Anna is here. But the Shadow\n"
            "will not let go without a price.",
            {
                { "What must I do?", 1, "", "" },
                { "I want to save her.", 2, "", "" }
            });
        t.addNode(
            "Priest:\n"
            "Two paths.\n"
            "Save her - and lose what you love.\n"
            "Or close the curse - and lose her.",
            {
                { "Save Anna.", 2, "chose_save", "" },
                { "Close the curse.", 3, "chose_close", "" }
            });
        t.addNode(
            "Priest:\n"
            "Then the holy symbol must be yours.\n"
            "Take it. And pray you are strong enough.",
            {
                { "Thank you.", -1, "", "holy_symbol" }
            });
        t.addNode(
            "Priest:\n"
            "Then you must accept her fate\n"
            "as your own. Leave the symbol.\n"
            "The curse must close.",
            {
                { "I understand.", -1, "", "" }
            });
        dialogueTrees.push_back(t);
    }
}

void GameplayScene::applyOptionEffect(const DialogueOption& opt) {
    if (!opt.setFlag.empty()) setFlag(opt.setFlag);
    if (!opt.giveItem.empty()) addItem(opt.giveItem);
}

void GameplayScene::closeAnyDialogue() {
    if (dialogue.open) dialogue.close();
    if (activeTreeIndex >= 0 &&
        activeTreeIndex < (int)dialogueTrees.size()) {
        dialogueTrees[activeTreeIndex].close();
    }
    activeTreeIndex = -1;
    talkingToNpcIndex = -1;
}

void GameplayScene::updateTreeDialogue(float dt) {
    (void)dt;
    if (activeTreeIndex < 0) return;

    DialogueTree& tree = dialogueTrees[activeTreeIndex];
    const DialogueNode& node = tree.node();
    int optCount = (int)node.options.size();

    if (optCount == 0) {
        if (IsKeyPressed(KEY_E) || IsKeyPressed(KEY_ENTER) ||
            IsKeyPressed(KEY_SPACE)) {
            tree.close();
            activeTreeIndex = -1;
            talkingToNpcIndex = -1;
        }
        return;
    }

    if (IsKeyPressed(KEY_DOWN) || IsKeyPressed(KEY_S))
        selectedOption = (selectedOption + 1) % optCount;

    if (IsKeyPressed(KEY_UP) || IsKeyPressed(KEY_W))
        selectedOption = (selectedOption + optCount - 1) % optCount;

    if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_E) ||
        IsKeyPressed(KEY_SPACE)) {
        DialogueOption opt = node.options[selectedOption];
        applyOptionEffect(opt);

        if (opt.nextNode < 0) {
            tree.close();
            activeTreeIndex = -1;
            talkingToNpcIndex = -1;
        }
        else {
            tree.currentNode = opt.nextNode;
            selectedOption = 0;
        }
    }
}

void GameplayScene::triggerEnding() {
    if (keysCount() < 3) return;

    bool choseSave = hasFlag("chose_save");
    bool choseClose = hasFlag("chose_close");
    bool sym = hasItem("holy_symbol");
    bool all = notesCount() >= 9;

    score += Config::SCORE_FINALE;
    int timeBonus = std::max(0, 5000 - (int)gameTime * 5);
    score += timeBonus;

    if (choseClose) {
        endingName = "SACRIFICE";
        endingColor = { 230, 200, 90, 255 };
        endingBody =
            "You close the curse. Anna is gone forever.\n"
            "The forest is silent. The fog lifts.\n\n"
            "You walk away, but the shadow stays with you.";
    }
    else if (choseSave && sym) {
        endingName = "REDEMPTION";
        endingColor = { 80, 220, 120, 255 };
        endingBody =
            "You use the holy symbol. The Shadow returns to the stone,\n"
            "but takes your memory of Anna. You leave the forest,\n"
            "not knowing who you searched for.\n\n"
            "Anna is alive. She does not remember you.\n"
            "The village wakes up. The fog clears.\n\n"
            "Sometimes to save someone, you must let go of the past.";
    }
    else if (choseSave && !sym) {
        endingName = "SACRIFICE";
        endingColor = { 230, 200, 90, 255 };
        endingBody =
            "You cannot save Anna. You take her place,\n"
            "becoming the new guide of the Shadow.\n"
            "Anna walks out of the forest alone, with tears.\n\n"
            "She hears your voice: 'Run. And do not look back.'";
    }
    else if (sym && all) {
        endingName = "TRUTH";
        endingColor = { 200, 200, 200, 255 };
        endingBody =
            "In the hidden chamber under the church,\n"
            "you find old chronicles: Anna died in 2003.\n"
            "Everything you saw was your own delusion,\n"
            "born of guilt.\n\n"
            "A white ward. A barred window.\n"
            "A doctor looks at you: 'Slava, did you see her again?'\n\n"
            "Some shadows live only in our minds.\n"
            "But that does not make them less real.";
    }
    else if (sym) {
        endingName = "REDEMPTION";
        endingColor = { 80, 220, 120, 255 };
        endingBody =
            "You use the holy symbol. The Shadow returns to the stone,\n"
            "but takes your memory of Anna. You leave the forest,\n"
            "not knowing who you searched for.\n\n"
            "Anna is alive. She does not remember you.\n"
            "The village wakes up. The fog clears.\n\n"
            "Sometimes to save someone, you must let go of the past.";
    }
    else {
        endingName = "SACRIFICE";
        endingColor = { 230, 200, 90, 255 };
        endingBody =
            "You cannot save Anna. You take her place,\n"
            "becoming the new guide of the Shadow.\n"
            "Anna walks out of the forest alone, with tears.\n\n"
            "She hears your voice: 'Run. And do not look back.'\n\n"
            "He paid a price that no one should pay.";
    }

    RecordEntry rec;
    rec.name = "Slava";
    rec.score = score;
    rec.timeSec = (int)gameTime;
    rec.keysFound = keysCount();
    rec.ending = endingName;
    SaveManager::addRecord(rec);

    phase = GamePhase::Ending;
}

void GameplayScene::gameOver() {
    deathTimer = 0.0f;

    endingName = "MADNESS";
    endingColor = { 220, 60, 60, 255 };
    endingBody =
        "Your mind breaks. You lose all sense of reality.\n"
        "You remain in the forest forever.\n"
        "The Shadow fully takes you.\n\n"
        "You become a new monster - a faceless creature\n"
        "that will hunt the next wanderers.\n\n"
        "He sought the truth. And the truth consumed him.";

    RecordEntry rec;
    rec.name = "Slava";
    rec.score = score;
    rec.timeSec = (int)gameTime;
    rec.keysFound = keysCount();
    rec.ending = endingName;
    SaveManager::addRecord(rec);

    phase = GamePhase::Dead;
    ctx.sounds.playDeath();
    shake(40.0f, 1.5f);
}

void GameplayScene::handleInteractions() {
    hintText.clear();

    int dIdx = world.doorNear(player.position);
    int iIdx = world.itemNear(player.position);
    int aIdx = world.altarNear(player.position);
    int nIdx = world.npcNear(player.position);

    if (aIdx >= 0) {
        if (!world.bosses.empty()) {
            hintText = "[E] The Shadow blocks the Altar";
            if (IsKeyPressed(KEY_E)) {
                lockedMessage = "The Shadow stands between you and the Altar.";
                lockedTimer = 3.0f;
            }
            return;
        }

        int kc = keysCount();
        if (kc < 3) {
            hintText = TextFormat("[E] Altar (needs 3 keys - %d/3)", kc);
            if (IsKeyPressed(KEY_E)) {
                lockedMessage = "The Altar is silent. Find all three keys.";
                lockedTimer = 3.0f;
            }
        }
        else {
            hintText = "[E] Touch the Altar (final choice)";
            if (IsKeyPressed(KEY_E)) { triggerEnding(); return; }
        }
        return;
    }

    if (nIdx >= 0 && activeTreeIndex < 0) {
        NPC& n = world.npcs[nIdx];

        if (n.name == "Anna" && keysCount() < 3) return;

        hintText = "[E] Talk to " + n.name;
        if (IsKeyPressed(KEY_E)) {
            talkingToNpcIndex = nIdx;

            if (n.name == "Stranger") {
                activeTreeIndex = 0;
                selectedOption = 0;
                dialogueTrees[0].start();
            }
            else if (n.name == "Priest") {
                activeTreeIndex = 1;
                selectedOption = 0;
                dialogueTrees[1].start();
            }
            else {
                int line = n.currentLine % (int)n.lines.size();
                dialogue.start(n.name, n.lines[line]);
                n.currentLine++;
                n.hasSpoken = true;
            }
        }
        return;
    }

    Vector2 dummy;
    int hIdx = world.houseDoorNear(player.position, dummy);
    if (hIdx >= 0) {
        const House& h = world.houses[hIdx];
        hintText = "[E] " + h.name;
        if (IsKeyPressed(KEY_E)) {
            changeLocation(h.target, { 800, 1100 });
            return;
        }
    }

    if (dIdx >= 0) {
        const Door& d = world.doors[dIdx];

        if (d.target == "hidden_room" && !hiddenRoomUnlocked) {
            hintText = "[Locked] Hidden Passage (gather all notes + symbol)";
            if (IsKeyPressed(KEY_E)) {
                lockedMessage = "Sealed. Gather every note and the holy symbol.";
                lockedTimer = 3.0f;
            }
            return;
        }

        bool hasKey = d.requiredKey.empty() || hasItem(d.requiredKey);
        if (hasKey) {
            hintText = "[E] " + d.label;
            if (IsKeyPressed(KEY_E)) {
                changeLocation(d.target, d.spawnInTarget);
                return;
            }
        }
        else {
            hintText = "[Locked] " + d.label;
            if (IsKeyPressed(KEY_E)) {
                lockedMessage = "Locked. Requires: " + d.requiredKey;
                lockedTimer = 2.5f;
            }
        }
    }

    if (iIdx >= 0) {
        const Item& it = world.items[iIdx];
        hintText = "[E] Pick up: " + it.displayName;
        if (IsKeyPressed(KEY_E)) {
            world.items[iIdx].collected = true;
            addItem(it.id);
            score += it.scoreValue;
            pickupText = TextFormat("+%d  %s",
                it.scoreValue,
                it.displayName.c_str());
            pickupTimer = 3.0f;
            ctx.sounds.playPickup();

            if (!it.note.empty())
                dialogue.start(it.displayName, it.note);

            if (it.id == "photo_family") {
                photoFlashActive = true;
                photoFlashTimer = 1.5f;
            }

            hiddenRoomUnlocked = hasItem("holy_symbol") && notesCount() >= 9;
        }
    }
}

void GameplayScene::updateIntro(float dt) {
    introTimer += dt;

    const int TOTAL_SCENES = 7;

    if (IsKeyPressed(KEY_E) || IsKeyPressed(KEY_ENTER) ||
        IsKeyPressed(KEY_SPACE)) {
        introPage++;
        introTimer = 0.0f;
        if (introPage >= TOTAL_SCENES) phase = GamePhase::Playing;
        return;
    }

    if (introTimer > 5.0f) {
        introPage++;
        introTimer = 0.0f;
        if (introPage >= TOTAL_SCENES) phase = GamePhase::Playing;
    }
}

void GameplayScene::updateSanity(float dt) {
    if (world.isInterior) {
        player.sanity = Clamp(player.sanity +
            Config::SANITY_REGEN_SAFE * dt,
            0.0f, player.sanityMax);
        return;
    }

    bool near = false;
    for (const auto& s : world.enemies)
        if (Vector2Distance(s.position, player.position) <
            Config::SHADOW_DAMAGE_RANGE) {
            near = true;
            break;
        }

    if (near)
        player.sanity = Clamp(player.sanity -
            Config::SANITY_DRAIN_ENEMY * dt,
            0.0f, player.sanityMax);
    else if (world.isVillage)
        player.sanity = Clamp(player.sanity +
            Config::SANITY_REGEN_VILLAGE * dt,
            0.0f, player.sanityMax);
    else
        player.sanity = Clamp(player.sanity -
            Config::SANITY_DRAIN_DARK * dt,
            0.0f, player.sanityMax);

    if (player.sanity <= 0.0f) gameOver();
}

void GameplayScene::updateEnemies(float dt) {
    for (auto& s : world.enemies) {
        if (s.hp <= 0) continue;

        s.update(dt, player.position, player.moving, world);

        float d = Vector2Distance(s.position, player.position);

        if (s.isWolf) {
            if (d < Config::WOLF_ATTACK_RANGE && s.attackTimer <= 0) {
                player.hp -= Config::WOLF_DAMAGE;
                s.attackTimer = Config::WOLF_ATTACK_COOLDOWN;
                ctx.sounds.playPain();
                shake(12.0f, 0.25f);
                damageFlashTimer = 0.4f;
                if (player.hp <= 0) { player.hp = 0; gameOver(); return; }
            }
        }
        else {
            if (d < Config::SHADOW_DAMAGE_RANGE && s.attackTimer <= 0) {
                player.hp -= Config::SHADOW_HP_DAMAGE;
                s.attackTimer = 1.0f;
                ctx.sounds.playPain();
                shake(8.0f, 0.2f);
                damageFlashTimer = 0.3f;
                if (player.hp <= 0) { player.hp = 0; gameOver(); return; }
            }
        }
    }

    world.enemies.erase(
        std::remove_if(world.enemies.begin(), world.enemies.end(),
            [](const Enemy& s) { return s.hp <= 0; }),
        world.enemies.end());
}

void GameplayScene::updateBosses(float dt) {
    for (auto& b : world.bosses) {
        if (!b.alive || b.hp <= 0) { b.alive = false; continue; }

        float dist = Vector2Distance(b.position, player.position);

        Vector2 dir = Vector2Subtract(player.position, b.position);
        if (Vector2Length(dir) > 0.1f) {
            dir = Vector2Normalize(dir);
            b.facing = dir;

            float speed = 55.0f + (1.0f - (float)b.hp / b.maxHp) * 90.0f;
            Vector2 delta = { dir.x * speed * dt, dir.y * speed * dt };

            Vector2 np = b.position;
            np.x += delta.x;
            if (!world.collides(np, b.radius)) b.position.x = np.x;

            np = b.position;
            np.y += delta.y;
            if (!world.collides(np, b.radius)) b.position.y = np.y;
        }

        b.attackCooldown -= dt;
        if (dist < b.radius + Config::PLAYER_RADIUS + 10 &&
            b.attackCooldown <= 0.0f) {
            player.hp -= 25;
            b.attackCooldown = 1.5f;
            ctx.sounds.playPain();
            shake(18.0f, 0.35f);
            damageFlashTimer = 0.5f;
            if (player.hp <= 0) { player.hp = 0; gameOver(); return; }
        }

        if (b.hp < b.maxHp / 2) {
            b.minionTimer -= dt;
            if (b.minionTimer <= 0.0f) {
                b.minionTimer = 8.0f;
                for (int i = 0; i < 2; i++) {
                    Enemy m;
                    m.position = { b.position.x + (float)GetRandomValue(-80, 80),
                                   b.position.y + (float)GetRandomValue(-80, 80) };
                    m.patrolCenter = m.position;
                    m.patrolTarget = m.position;
                    m.state = 2;
                    m.lastKnownPlayer = player.position;
                    m.hp = 30;
                    world.enemies.push_back(m);
                }
                pickupText = "Shadows emerge from the dark!";
                pickupTimer = 2.0f;
            }
        }
    }

    size_t before = world.bosses.size();

    world.bosses.erase(
        std::remove_if(world.bosses.begin(), world.bosses.end(),
            [](const Boss& b) { return !b.alive || b.hp <= 0; }),
        world.bosses.end());

    if (world.bosses.size() < before) {
        ctx.sounds.playBossDeath();
        shake(30.0f, 1.2f);
        bossKillFlashTimer = 1.5f;
        pickupText = "The Shadow is defeated!";
        pickupTimer = 4.0f;
    }
}

float GameplayScene::nearestThreatDistance(Vector2 from) const {
    float best = 1e9f;
    for (const auto& e : world.enemies) {
        float d = Vector2Distance(e.position, from);
        if (d < best) best = d;
    }
    for (const auto& b : world.bosses) {
        if (!b.alive) continue;
        float d = Vector2Distance(b.position, from);
        if (d < best) best = d;
    }
    return best;
}

Vector2 GameplayScene::pickFleeTarget(const NPC& npc) const {
    Vector2 doorPos;
    int hIdx = world.houseDoorNear(npc.position, doorPos);
    if (hIdx >= 0) {
        float d = Vector2Distance(doorPos, npc.position);
        if (d < 800.0f) return doorPos;
    }

    Vector2 threatPos{ 0.0f, 0.0f };
    float best = 1e9f;
    for (const auto& e : world.enemies) {
        float d = Vector2Distance(e.position, npc.position);
        if (d < best) { best = d; threatPos = e.position; }
    }
    for (const auto& b : world.bosses) {
        if (!b.alive) continue;
        float d = Vector2Distance(b.position, npc.position);
        if (d < best) { best = d; threatPos = b.position; }
    }

    Vector2 dir = Vector2Subtract(npc.position, threatPos);
    if (Vector2Length(dir) < 0.1f) dir = { 1.0f, 0.0f };
    dir = Vector2Normalize(dir);

    return { npc.position.x + dir.x * 500.0f,
             npc.position.y + dir.y * 500.0f };
}

void GameplayScene::updateNPCs(float dt) {
    for (int i = 0; i < (int)world.npcs.size(); i++) {
        NPC& n = world.npcs[i];

        if (!n.initialized) {
            n.homePosition = n.position;
            n.initialized = true;
            n.idleTimer = 1.0f + GetRandomValue(0, 200) / 100.0f;
        }

        if (n.activity == 3) {
            n.hideTimer -= dt;
            if (n.hideTimer <= 0.0f) {
                float nd = nearestThreatDistance(n.homePosition);
                if (nd > NPC_SAFE_RADIUS) {
                    n.position = n.homePosition;
                    n.activity = 0;
                    n.idleTimer = 2.0f;
                }
                else {
                    n.hideTimer = 2.0f;
                }
            }
            continue;
        }

        float nd = nearestThreatDistance(n.position);
        bool threatened = (nd < NPC_FLEE_RADIUS);

        if (threatened && n.activity != 2) {
            n.activity = 2;
            n.moveTarget = pickFleeTarget(n);

            if (talkingToNpcIndex == i) {
                closeAnyDialogue();
                pickupText = n.name + " runs away!";
                pickupTimer = 2.0f;
            }
        }

        if (n.activity == 0) {
            n.idleTimer -= dt;
            if (n.idleTimer <= 0.0f) {
                float ang = (float)GetRandomValue(0, 359) * DEG2RAD;
                float dist = (float)GetRandomValue(40, (int)NPC_WANDER_RADIUS);
                Vector2 t = { n.homePosition.x + cosf(ang) * dist,
                               n.homePosition.y + sinf(ang) * dist };
                if (!world.collides(t, NPC_BODY_RADIUS)) {
                    n.moveTarget = t;
                    n.activity = 1;
                }
                else {
                    n.idleTimer = 1.0f;
                }
            }
        }
        else if (n.activity == 1) {
            Vector2 d = { n.moveTarget.x - n.position.x,
                          n.moveTarget.y - n.position.y };
            float len = sqrtf(d.x * d.x + d.y * d.y);
            if (len < 6.0f) {
                n.activity = 0;
                n.idleTimer = 2.0f + GetRandomValue(0, 200) / 100.0f;
            }
            else {
                d.x /= len; d.y /= len;
                float step = NPC_SPEED * dt;
                Vector2 np = n.position;
                np.x += d.x * step;
                if (!world.collides(np, NPC_BODY_RADIUS)) n.position.x = np.x;
                np = n.position;
                np.y += d.y * step;
                if (!world.collides(np, NPC_BODY_RADIUS)) n.position.y = np.y;
            }
        }
        else if (n.activity == 2) {
            if (nd > NPC_SAFE_RADIUS) {
                n.activity = 0;
                n.idleTimer = 3.0f;
                continue;
            }

            Vector2 d = { n.moveTarget.x - n.position.x,
                          n.moveTarget.y - n.position.y };
            float len = sqrtf(d.x * d.x + d.y * d.y);
            if (len < 10.0f) {
                n.position = { -99999.0f, -99999.0f };
                n.activity = 3;
                n.hideTimer = NPC_HIDE_TIME;
            }
            else {
                d.x /= len; d.y /= len;
                float step = NPC_FLEE_SPEED * dt;
                Vector2 np = n.position;
                np.x += d.x * step;
                if (!world.collides(np, NPC_BODY_RADIUS)) n.position.x = np.x;
                np = n.position;
                np.y += d.y * step;
                if (!world.collides(np, NPC_BODY_RADIUS)) n.position.y = np.y;
            }
        }
    }
}

void GameplayScene::handlePlayerAttack() {
    if (player.attackCooldown > 0.0f) return;

    bool attackKey = IsMouseButtonPressed(MOUSE_BUTTON_LEFT) ||
        IsKeyPressed(KEY_SPACE);
    if (!attackKey) return;

    player.attackCooldown = 0.4f;

    Vector2 attackCenter = {
        player.position.x + player.facing.x * 45.0f,
        player.position.y + player.facing.y * 45.0f
    };
    const float ATTACK_RADIUS = 60.0f;
    const int   ATTACK_DAMAGE = 15;

    bool hitSomething = false;

    for (auto& b : world.bosses) {
        if (!b.alive) continue;
        if (Vector2Distance(attackCenter, b.position) <
            ATTACK_RADIUS + b.radius) {
            b.hp -= ATTACK_DAMAGE;
            hitSomething = true;
        }
    }

    for (auto& e : world.enemies) {
        if (e.hp <= 0) continue;
        if (Vector2Distance(attackCenter, e.position) <
            ATTACK_RADIUS + e.radius) {
            e.hp -= ATTACK_DAMAGE;
            hitSomething = true;

            if (e.hp <= 0 && e.isWolf) {
                score += Config::SCORE_WOLF;
                pickupText = "+200 Wolf slain";
                pickupTimer = 2.0f;
            }
        }
    }

    if (hitSomething) {
        ctx.sounds.playHit();
        shake(4.0f, 0.1f);
    }
}

void GameplayScene::updatePlaying(float dt) {
    if (showJournal) {
        journalOpenTime += dt;

        auto currentTasks = buildCurrentTasks();
        for (const auto& task : currentTasks) {
            bool known = false;
            for (const auto& kt : knownTasks)
                if (kt == task) { known = true; break; }

            if (!known) {
                knownTasks.push_back(task);
                taskAppearTime.push_back(journalOpenTime);
            }
        }

        if (IsKeyPressed(KEY_ESCAPE) || IsKeyPressed(KEY_J))
            showJournal = false;
        return;
    }

    if (IsKeyPressed(KEY_ESCAPE)) {
        phase = GamePhase::Paused;
        pauseSelection = 0;
        return;
    }

    if (IsKeyPressed(KEY_I)) {
        phase = GamePhase::Inventory;
        invSelection = 0;
        invOpenTime = 0.0f;
        return;
    }

    if (IsKeyPressed(KEY_TAB)) {
        showMap = !showMap;
    }

    if (IsKeyPressed(KEY_J)) {
        showJournal = true;
        journalOpenTime = 0.0f;

        auto currentTasks = buildCurrentTasks();
        for (const auto& task : currentTasks) {
            bool known = false;
            for (const auto& kt : knownTasks)
                if (kt == task) { known = true; break; }

            if (!known) {
                knownTasks.push_back(task);
                taskAppearTime.push_back(journalOpenTime);
            }
        }
        return;
    }

    if (IsKeyPressed(KEY_F5)) {
        SaveManager::saveProgress(world.locationName, player.position,
            player.hp, player.sanity, inventory,
            score, gameTime);
        pickupText = "Game Saved";
        pickupTimer = 2.0f;
    }

    updateNPCs(dt);

    if (activeTreeIndex >= 0) {
        updateTreeDialogue(dt);
        return;
    }

    if (dialogue.open) {
        dialogue.update(dt);
        if ((IsKeyPressed(KEY_E) || IsKeyPressed(KEY_SPACE)) &&
            dialogue.finished()) {
            dialogue.close();
            talkingToNpcIndex = -1;
        }
        else if (IsKeyPressed(KEY_E) || IsKeyPressed(KEY_SPACE)) {
            dialogue.skip();
        }
        return;
    }

    gameTime += dt;

    player.update(dt, world);

    if (player.moving) {
        stepAccum -= dt;
        if (stepAccum <= 0.0f) {
            stepAccum = 0.38f;
            ctx.sounds.playStep();
        }
    }
    else {
        stepAccum = 0.0f;
    }

    Vector2 mw = GetScreenToWorld2D(GetMousePosition(), camera);
    player.updateFacing(mw);

    updateEnemies(dt);
    updateBosses(dt);
    updateSanity(dt);
    handlePlayerAttack();

    Vector2 des = player.position;
    float t = Config::CAMERA_LERP_SPEED * dt;
    if (t > 1.0f) t = 1.0f;
    camera.target.x += (des.x - camera.target.x) * t;
    camera.target.y += (des.y - camera.target.y) * t;

    handleInteractions();

    if (pickupTimer > 0) pickupTimer -= dt;
    if (lockedTimer > 0) lockedTimer -= dt;

    if (photoFlashTimer > 0) {
        photoFlashTimer -= dt;
        if (photoFlashTimer <= 0) photoFlashActive = false;
    }

    if (damageFlashTimer > 0)   damageFlashTimer -= dt;
    if (bossKillFlashTimer > 0) bossKillFlashTimer -= dt;

    if (shakeTime > 0) {
        shakeTime -= dt;
        if (shakeTime <= 0) shakeIntensity = 0;
    }

    tickTaskPopup(dt);
}

std::vector<std::string> GameplayScene::buildInventorySlots() const {
    std::vector<std::string> slots(24, "");
    int idx = 0;
    for (const auto& id : inventory) {
        if (idx >= 24) break;
        slots[idx++] = id;
    }
    return slots;
}

void GameplayScene::updateInventory(float dt) {
    invOpenTime += dt;

    if (IsKeyPressed(KEY_I) || IsKeyPressed(KEY_ESCAPE)) {
        phase = GamePhase::Playing;
        return;
    }

    int col = invSelection % 6;
    int row = invSelection / 6;

    if (IsKeyPressed(KEY_D) || IsKeyPressed(KEY_RIGHT)) {
        col = (col + 1) % 6;
        invSelection = row * 6 + col;
    }
    if (IsKeyPressed(KEY_A) || IsKeyPressed(KEY_LEFT)) {
        col = (col + 5) % 6;
        invSelection = row * 6 + col;
    }
    if (IsKeyPressed(KEY_S) || IsKeyPressed(KEY_DOWN)) {
        row = (row + 1) % 4;
        invSelection = row * 6 + col;
    }
    if (IsKeyPressed(KEY_W) || IsKeyPressed(KEY_UP)) {
        row = (row + 3) % 4;
        invSelection = row * 6 + col;
    }
}

void GameplayScene::update(float dt) {
    shaderTime += dt;
    updateRenderTargets();

    if (phase == GamePhase::Playing && showTaskPopup) {
        taskPopupTimer -= dt;
        if (taskPopupTimer <= 0.0f) {
            showTaskPopup = false;
            taskPopupTimer = 0.0f;
        }
    }

    switch (phase) {
    case GamePhase::Intro:   updateIntro(dt);   break;
    case GamePhase::Playing: updatePlaying(dt); break;

    case GamePhase::Paused: {
        if (IsKeyPressed(KEY_DOWN) || IsKeyPressed(KEY_S))
            pauseSelection = (pauseSelection + 1) % 3;
        if (IsKeyPressed(KEY_UP) || IsKeyPressed(KEY_W))
            pauseSelection = (pauseSelection + 2) % 3;

        if (IsKeyPressed(KEY_F5)) {
            SaveManager::saveProgress(world.locationName,
                player.position,
                player.hp, player.sanity,
                inventory, score, gameTime);
        }

        if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE)) {
            if (pauseSelection == 0) {
                phase = GamePhase::Playing;
            }
            else if (pauseSelection == 1) {
                SaveManager::saveProgress(world.locationName,
                    player.position,
                    player.hp, player.sanity,
                    inventory, score, gameTime);
                pickupText = "Game Saved";
                pickupTimer = 2.0f;
                phase = GamePhase::Playing;
            }
            else if (pauseSelection == 2) {
                SaveManager::saveProgress(world.locationName,
                    player.position,
                    player.hp, player.sanity,
                    inventory, score, gameTime);
                nextScene = SceneId::Menu;
            }
        }

        if (IsKeyPressed(KEY_ESCAPE)) {
            phase = GamePhase::Playing;
        }
        break;
    }

    case GamePhase::Inventory:
        updateInventory(dt);
        break;

    case GamePhase::Ending:
        if (IsKeyPressed(KEY_ESCAPE))
            nextScene = SceneId::Menu;
        break;

    case GamePhase::Dead:
        deathTimer += dt;
        if (deathTimer > 5.0f && IsKeyPressed(KEY_ESCAPE))
            nextScene = SceneId::Menu;
        break;

    default: break;
    }
}

void GameplayScene::drawSky() const {
    int SW = GetScreenWidth();
    int SH = GetScreenHeight();

    for (int y = 0; y < SH; y++) {
        float t = (float)y / (float)SH;
        float r = Lerp((float)Config::SKY_TOP.r,
            (float)Config::SKY_BOTTOM.r, t);
        float g = Lerp((float)Config::SKY_TOP.g,
            (float)Config::SKY_BOTTOM.g, t);
        float b = Lerp((float)Config::SKY_TOP.b,
            (float)Config::SKY_BOTTOM.b, t);
        Color c = { (unsigned char)r, (unsigned char)g,
                    (unsigned char)b, 255 };
        DrawRectangle(0, y, SW, 1, c);
    }
}

std::vector<Rectangle> GameplayScene::buildObstacles() const {
    std::vector<Rectangle> result;

    Vector2 pScreen = GetWorldToScreen2D(player.position, camera);

    Rectangle lightBounds = {
        pScreen.x - Config::CONE_LENGTH,
        pScreen.y - Config::CONE_LENGTH,
        Config::CONE_LENGTH * 2,
        Config::CONE_LENGTH * 2
    };

    auto addWorldRect = [&](Rectangle worldRect) {
        Vector2 tl = GetWorldToScreen2D(
            { worldRect.x, worldRect.y }, camera);
        Rectangle screenRect = {
            tl.x, tl.y, worldRect.width, worldRect.height
        };
        if (CheckCollisionRecs(lightBounds, screenRect))
            result.push_back(screenRect);
        };

    if (world.isInterior) {
        for (const auto& w : world.interiorWalls) addWorldRect(w.rect);
        for (const auto& f : world.furniture)    addWorldRect(f.rect);
    }
    else {
        for (const auto& h : world.houses)       addWorldRect(h.rect);

        const float PLAYER_RANGE = 1200.0f;

        for (const auto& t : world.trees) {
            if (fabsf(t.pos.x - player.position.x) > PLAYER_RANGE) continue;
            if (fabsf(t.pos.y - player.position.y) > PLAYER_RANGE) continue;

            float s = t.trunkRadius * 1.6f;
            Rectangle trunkBox = {
                t.pos.x - s * 0.5f,
                t.pos.y - s * 0.5f,
                s, s
            };
            addWorldRect(trunkBox);
        }
    }

    return result;
}

void GameplayScene::drawLightMask() {
    Vector2 p = GetWorldToScreen2D(player.position, camera);
    float ad = atan2f(player.facing.y, player.facing.x) * RAD2DEG;
    float ha = Config::CONE_ANGLE * 0.5f;

    if (player.sanity < 40.0f) {
        float sh = (40.0f - player.sanity) * 0.3f;
        p.x += (float)GetRandomValue(-100, 100) / 100.0f * sh;
        p.y += (float)GetRandomValue(-100, 100) / 100.0f * sh;
    }

    std::vector<Rectangle> obstacles = buildObstacles();

    shadowCaster.compute(p, Config::CONE_LENGTH, obstacles);

    BeginTextureMode(lightMaskRT);
    ClearBackground(BLACK);

    BeginBlendMode(BLEND_ADDITIVE);
    DrawCircleV(p, Config::LIGHT_RADIUS,
        Color{ 90, 90, 90, 255 });
    DrawCircleSector(p, Config::CONE_LENGTH,
        ad - ha, ad + ha, 48,
        Color{ 200, 200, 200, 255 });
    DrawCircleSector(p, Config::CONE_LENGTH * 0.55f,
        ad - ha * 0.6f, ad + ha * 0.6f, 32,
        Color{ 255, 255, 255, 255 });
    EndBlendMode();

    BeginBlendMode(BLEND_MULTIPLIED);
    shadowCaster.drawToMask();
    EndBlendMode();

    EndTextureMode();

    Rectangle src = { 0, 0,
                      (float)lightMaskRT.texture.width,
                      -(float)lightMaskRT.texture.height };
    BeginBlendMode(BLEND_MULTIPLIED);
    DrawTextureRec(lightMaskRT.texture, src, { 0, 0 }, WHITE);
    EndBlendMode();
}

void GameplayScene::renderWorld() {
    if (!world.isInterior) drawSky();
    else ClearBackground(Config::WALL_INTERIOR);

    Camera2D shakyCam = camera;
    if (shakeTime > 0 && shakeIntensity > 0) {
        shakyCam.offset.x +=
            (float)GetRandomValue(-100, 100) / 100.0f * shakeIntensity;
        shakyCam.offset.y +=
            (float)GetRandomValue(-100, 100) / 100.0f * shakeIntensity;
    }

    BeginMode2D(shakyCam);
    world.drawGround(camera);
    world.drawDecorations(player.position);

    if (world.isVillage || !world.isInterior)
        world.drawHouses(player.position);

    if (world.isInterior)
        world.drawFurnitureAll();

    world.drawDoors(player.position, inventory);

    if (!world.isInterior) {
        world.drawTrees(player.position);
        world.drawEnemies(player.position);
    }

    world.drawBosses(player.position);
    world.drawNPCs(player.position);
    player.draw();
    EndMode2D();

    drawLightMask();

    if (!world.isInterior) {
        int SW = GetScreenWidth();
        int SH = GetScreenHeight();
        for (int i = 0; i < 30; i++) {
            float t = (float)GetTime() * 0.1f + i * 0.4f;
            float x = fmodf(sinf(t) * 2000 + 800, (float)SW);
            float y = fmodf(cosf(t * 0.7f) * 1500 + 400, (float)SH);
            DrawCircleV({ x, y }, 100.0f,
                Color{ 200, 200, 180, 6 });
        }
    }

    if (photoFlashActive) {
        float a = photoFlashTimer / 1.5f;
        DrawRectangle(0, 0, GetScreenWidth(), GetScreenHeight(),
            Color{ 255, 240, 200,
                   (unsigned char)(a * 200) });
    }
}

void GameplayScene::drawHUD() const {
    hud.draw(player);

    int SW = GetScreenWidth();
    int SH = GetScreenHeight();

    DrawText(TextFormat("SCORE: %d", score),
        20, 120, 20, Color{ 230, 210, 160, 255 });

    int mins = (int)gameTime / 60;
    int secs = (int)gameTime % 60;
    DrawText(TextFormat("TIME: %d:%02d", mins, secs),
        20, 148, 20, Color{ 230, 210, 160, 255 });

    DrawText("[TAB] Map  [J] Journal  [I] Inventory  [F5] Save  [LMB] Attack",
        20, 176, 14, Color{ 180, 170, 140, 255 });

    int fs = 28;
    int tw = MeasureText(locationTitle.c_str(), fs);
    DrawText(locationTitle.c_str(),
        SW / 2 - tw / 2, 30, fs,
        Color{ 220, 200, 170, 220 });

    int x = SW - 320;
    int y = 20;
    int w = 300;
    int h = 40 + std::max((int)inventory.size(), 1) * 26;

    DrawRectangle(x, y, w, h, Config::JOURNAL_BG);
    DrawRectangleLines(x, y, w, h, Config::JOURNAL_BORDER);
    DrawText("Inventory", x + 15, y + 10, 20,
        Color{ 230, 215, 180, 255 });

    if (inventory.empty()) {
        DrawText("empty", x + 15, y + 40, 16, GRAY);
    }
    else {
        for (int i = 0; i < (int)inventory.size(); i++) {
            DrawText(("- " + inventory[i]).c_str(),
                x + 15, y + 40 + i * 26, 15,
                Color{ 200, 180, 140, 255 });
        }
    }

    int jx = 20, jy = SH - 160;
    int jw = 460, jh = 120;
    DrawRectangle(jx, jy, jw, jh, Config::JOURNAL_BG);
    DrawRectangleLines(jx, jy, jw, jh, Config::JOURNAL_BORDER);
    DrawText("OBJECTIVE", jx + 15, jy + 8, 16,
        Color{ 240, 220, 150, 255 });

    int kc = keysCount();
    std::string goal = (kc < 3)
        ? TextFormat("Find 3 keys (%d/3)", kc)
        : "Go to the Church. Touch the Altar.";
    DrawText(goal.c_str(), jx + 15, jy + 34, 16,
        Color{ 220, 200, 170, 255 });

    const char* h1 = hasItem("key_rusty") ? "Rusty Key - OK"
        : "Rusty Key - in Grandma's House";
    const char* h2 = hasItem("key_school") ? "Hospital Key - OK"
        : "Hospital Key - in the School";
    const char* h3 = hasItem("key_church") ? "Church Key - OK"
        : "Church Key - in the Hospital";
    DrawText(h1, jx + 15, jy + 58, 14,
        hasItem("key_rusty") ? GREEN : GRAY);
    DrawText(h2, jx + 15, jy + 76, 14,
        hasItem("key_school") ? GREEN : GRAY);
    DrawText(h3, jx + 15, jy + 94, 14,
        hasItem("key_church") ? GREEN : GRAY);
}

void GameplayScene::drawHint() const {
    if (hintText.empty()) return;

    int SW = GetScreenWidth();
    int SH = GetScreenHeight();

    int fs = 22;
    int tw = MeasureText(hintText.c_str(), fs);
    int pad = 20;
    int x = (SW - tw) / 2 - pad;
    int y = SH - 110;
    int w = tw + pad * 2;
    int h = 46;

    DrawRectangle(x, y, w, h, Color{ 0, 0, 0, 180 });
    DrawRectangleLines(x, y, w, h, Color{ 180, 150, 100, 255 });
    DrawText(hintText.c_str(), x + pad, y + 12, fs,
        Color{ 230, 215, 180, 255 });
}

void GameplayScene::drawPickup() const {
    if (pickupTimer <= 0) return;

    int SW = GetScreenWidth();

    int fs = 24;
    int tw = MeasureText(pickupText.c_str(), fs);
    unsigned char a =
        (unsigned char)(255 * std::min(pickupTimer, 1.0f));
    DrawText(pickupText.c_str(),
        (SW - tw) / 2, 100,
        fs, Color{ 255, 230, 140, a });
}

void GameplayScene::drawLocked() const {
    if (lockedTimer <= 0) return;

    int SW = GetScreenWidth();

    int fs = 22;
    int tw = MeasureText(lockedMessage.c_str(), fs);
    unsigned char a =
        (unsigned char)(255 * std::min(lockedTimer, 1.0f));
    DrawText(lockedMessage.c_str(),
        (SW - tw) / 2, 140,
        fs, Color{ 255, 130, 130, a });
}

void GameplayScene::drawScreenEffects() const {
    int SW = GetScreenWidth();
    int SH = GetScreenHeight();

    if (damageFlashTimer > 0.0f) {
        float a = damageFlashTimer / 0.5f;
        if (a > 1.0f) a = 1.0f;
        if (a < 0.0f) a = 0.0f;

        for (int i = 0; i < 40; i++) {
            float t = (float)i / 40.0f;
            unsigned char alpha =
                (unsigned char)(a * 60 * (1.0f - t));
            DrawRectangle(0, i,
                SW, 1,
                Color{ 180, 0, 0, alpha });
            DrawRectangle(0, SH - 1 - i,
                SW, 1,
                Color{ 180, 0, 0, alpha });
        }
    }

    if (bossKillFlashTimer > 0.0f) {
        float a = bossKillFlashTimer / 1.5f;
        if (a > 1.0f) a = 1.0f;

        unsigned char alpha = (unsigned char)(a * 120);
        DrawRectangle(0, 0, SW, SH,
            Color{ 255, 220, 130, alpha });
    }
}

void GameplayScene::drawTaskPopup() const {
    if (!showTaskPopup) return;

    int SW = GetScreenWidth();

    float elapsed = taskPopupTimer;
    float totalDuration = 6.0f;
    float progress = 1.0f - (elapsed / totalDuration);

    float alpha = 1.0f;
    float slideX = 0.0f;

    if (progress < 0.1f) {
        float f = progress / 0.1f;
        alpha = f;
        slideX = (1.0f - f) * 400.0f;
    }
    else if (progress > 0.9f) {
        float f = (1.0f - progress) / 0.1f;
        alpha = f;
        slideX = (1.0f - f) * 400.0f;
    }

    if (alpha < 0.0f) alpha = 0.0f;
    if (alpha > 1.0f) alpha = 1.0f;

    int panelW = 380;
    int panelH = 260;
    int px = SW - panelW - 30 + (int)slideX;
    int py = 100;

    unsigned char a = (unsigned char)(alpha * 255);

    DrawRectangle(px + 4, py + 4, panelW, panelH,
        Color{ 0, 0, 0, (unsigned char)(alpha * 100) });
    DrawRectangle(px, py, panelW, panelH,
        Color{ 15, 12, 10, (unsigned char)(alpha * 240) });
    DrawRectangleLines(px, py, panelW, panelH,
        Color{ 180, 150, 100, a });

    DrawText("TASKS",
        px + 20, py + 15, 24,
        Color{ 240, 220, 150, a });

    DrawRectangle(px + 20, py + 48, panelW - 40, 1,
        Color{ 180, 150, 100, a });

    auto tasks = buildCurrentTasks();
    int count = std::min((int)tasks.size(), 5);

    for (int i = 0; i < count; i++) {
        int cardY = py + 62 + i * 36;
        int cardH = 32;

        bool isMain = (tasks[i].find("DEFEAT") != std::string::npos ||
            tasks[i].find("Altar") != std::string::npos ||
            tasks[i].find("final") != std::string::npos);

        Color barColor = isMain
            ? Color{ 230, 190, 80, a }
        : Color{ 160, 110, 200, a };

        DrawRectangle(px + 18, cardY, 4, cardH, barColor);

        DrawText(tasks[i].c_str(),
            px + 34, cardY + 6, 18,
            Color{ 220, 210, 190, a });
    }

    DrawText("[J] Open Journal",
        px + 20, py + panelH - 30, 14,
        Color{ 140, 130, 110, (unsigned char)(alpha * 200) });
}

void GameplayScene::drawInventory() const {
    int SW = GetScreenWidth();
    int SH = GetScreenHeight();

    DrawRectangle(0, 0, SW, SH,
        Color{ 0, 0, 0, 225 });

    const char* title = "INVENTORY";
    int tfs = 52;
    int tw = MeasureText(title, tfs);
    DrawText(title, SW / 2 - tw / 2, 80, tfs,
        Color{ 240, 220, 150, 255 });

    const char* sub = "CASE  /  PERSONAL BELONGINGS";
    int sw = MeasureText(sub, 16);
    DrawText(sub, SW / 2 - sw / 2, 145, 16,
        Color{ 140, 120, 100, 255 });

    const int COLS = 6;
    const int ROWS = 4;
    const int CELL = 96;
    const int GAP = 8;

    int gridW = COLS * CELL + (COLS - 1) * GAP;
    int gridH = ROWS * CELL + (ROWS - 1) * GAP;

    int panelW = 500;
    int totalW = gridW + 40 + panelW;
    int startX = (SW - totalW) / 2;
    int startY = 220;

    int gridX = startX;
    int panelX = startX + gridW + 40;

    auto slots = buildInventorySlots();

    for (int i = 0; i < 24; i++) {
        int col = i % COLS;
        int row = i / COLS;

        int cx = gridX + col * (CELL + GAP);
        int cy = startY + row * (CELL + GAP);

        Rectangle cell = { (float)cx, (float)cy,
                           (float)CELL, (float)CELL };

        bool selected = (i == invSelection);
        const std::string& id = slots[i];

        DrawRectangleRec(cell, Color{ 22, 18, 14, 240 });

        Color borderCol = selected
            ? Color{ 230, 210, 160, 255 }
        : Color{ 70, 55, 40, 255 };
        DrawRectangleLinesEx(cell, selected ? 3.0f : 1.5f, borderCol);

        if (id.empty()) {
            if (selected) {
                float glow = 0.4f + 0.3f * sinf(invOpenTime * 4.0f);
                unsigned char a = (unsigned char)(glow * 60);
                DrawRectangleRec(cell,
                    Color{ 230, 210, 160, a });
            }
            continue;
        }

        Color catCol = ItemDB::colorFor(id);
        DrawRectangle(cx + 4, cy + CELL - 8,
            CELL - 8, 4, catCol);

        const char* shortName = ItemDB::shortNameFor(id);
        int snfs = 18;
        int snw = MeasureText(shortName, snfs);
        DrawText(shortName,
            cx + CELL / 2 - snw / 2,
            cy + CELL / 2 - snfs / 2 - 4,
            snfs,
            selected
            ? Color{ 240, 220, 160, 255 }
        : Color{ 200, 180, 150, 255 });

        if (selected) {
            float glow = 0.5f + 0.5f * sinf(invOpenTime * 5.0f);
            unsigned char a = (unsigned char)(glow * 100);
            DrawRectangleLinesEx(
                { cell.x - 2, cell.y - 2,
                  cell.width + 4, cell.height + 4 },
                2.0f, Color{ 255, 240, 180, a });
        }
    }

    Rectangle panel = {
        (float)panelX, (float)startY,
        (float)panelW, (float)gridH
    };

    DrawRectangleRec(panel, Color{ 14, 12, 10, 245 });
    DrawRectangleLinesEx(panel, 2.0f, Color{ 100, 80, 55, 255 });

    const std::string& selId = slots[invSelection];

    if (selId.empty()) {
        const char* empty = "EMPTY SLOT";
        int efs = 22;
        int ew = MeasureText(empty, efs);
        DrawText(empty,
            panelX + panelW / 2 - ew / 2,
            startY + gridH / 2 - efs / 2,
            efs,
            Color{ 100, 90, 80, 255 });

        const char* hint = "No item selected.";
        int hw2 = MeasureText(hint, 16);
        DrawText(hint,
            panelX + panelW / 2 - hw2 / 2,
            startY + gridH / 2 + 30,
            16, Color{ 80, 70, 60, 200 });
    }
    else {
        const ItemInfo* info = ItemDB::find(selId);

        if (!info) {
            const char* name = selId.c_str();
            DrawText(name, panelX + 30, startY + 30, 28,
                Color{ 220, 200, 170, 255 });
        }
        else {
            DrawText(info->name.c_str(),
                panelX + 30, startY + 30, 30,
                Color{ 240, 220, 150, 255 });

            const char* catName = ItemDB::categoryName(info->category);
            Color catCol = ItemDB::categoryColor(info->category);
            DrawText(catName, panelX + 30, startY + 72, 14, catCol);

            DrawRectangle(panelX + 30, startY + 100,
                panelW - 60, 1,
                Color{ 100, 80, 55, 255 });

            std::string desc = info->description;
            int dx = panelX + 30;
            int dy = startY + 130;
            int maxW = panelW - 60;
            int fontS = 18;
            int lineH = fontS + 6;

            std::string word;
            std::string line;
            for (size_t i = 0; i <= desc.size(); i++) {
                char c = (i < desc.size()) ? desc[i] : ' ';
                if (c == ' ' || i == desc.size()) {
                    if (!word.empty()) {
                        std::string test = line.empty()
                            ? word
                            : line + " " + word;
                        if (MeasureText(test.c_str(), fontS) > maxW
                            && !line.empty()) {
                            DrawText(line.c_str(), dx, dy,
                                fontS,
                                Color{ 210, 200, 180, 255 });
                            dy += lineH;
                            line = word;
                        }
                        else {
                            line = test;
                        }
                        word.clear();
                    }
                    if (i == desc.size() && !line.empty()) {
                        DrawText(line.c_str(), dx, dy,
                            fontS,
                            Color{ 210, 200, 180, 255 });
                    }
                }
                else {
                    word += c;
                }
            }
        }
    }

    const char* controls =
        "[WASD] Navigate     [I/Esc] Close";
    int cfs = 18;
    int cw = MeasureText(controls, cfs);
    DrawText(controls,
        SW / 2 - cw / 2,
        startY + gridH + 60,
        cfs,
        Color{ 140, 120, 100, 220 });

    int count = 0;
    for (const auto& s : slots) if (!s.empty()) count++;

    const char* counter = TextFormat("Items: %d / 24", count);
    int cow = MeasureText(counter, 16);
    DrawText(counter,
        gridX + gridW / 2 - cow / 2,
        startY - 30, 16,
        Color{ 140, 120, 100, 200 });
}

void GameplayScene::drawIntro() const {
    ClearBackground(Color{ 5, 5, 8, 255 });

    int SW = GetScreenWidth();
    int SH = GetScreenHeight();

    const char* texts[7] = {
        "The envelope had no return address.",
        "Only your name, written in a child's hand.",
        "I am still here. I wait where we were happy.",
        "Come, before it is too late.",
        "But remember: not everything you see is true.",
        "You are Slava. You are going home.",
        "WASD - walk   Shift - run   E - interact\n"
        "Mouse - look   LMB / Space - attack\n"
        "Tab - map   J - journal   I - inventory   F5 - save"
    };

    if (introPage < 0 || introPage >= 7) return;

    float t = introTimer;
    float fadeIn = 1.0f;
    float fadeOut = 1.0f;

    if (t < 0.8f)       fadeIn = t / 0.8f;
    if (t > 4.2f)       fadeOut = 1.0f - (t - 4.2f) / 0.8f;

    if (fadeIn < 0.0f)  fadeIn = 0.0f;
    if (fadeOut < 0.0f) fadeOut = 0.0f;
    if (fadeIn > 1.0f)  fadeIn = 1.0f;
    if (fadeOut > 1.0f) fadeOut = 1.0f;

    float alpha = fadeIn * fadeOut;
    unsigned char a = (unsigned char)(alpha * 255);

    int yOffset = (int)((1.0f - fadeIn) * 20.0f);

    const char* line = texts[introPage];
    int fs = (introPage == 6) ? 24 : 30;
    int tw = MeasureText(line, fs);
    int tx = SW / 2 - tw / 2;
    int ty = SH / 2 - fs / 2 + yOffset;

    DrawText(line, tx + 2, ty + 2, fs, Color{ 0, 0, 0, a });
    DrawText(line, tx, ty, fs, Color{ 220, 210, 190, a });

    if (introPage < 6) {
        int lineW = tw + 40;
        int lineY = ty + fs + 20;
        int lineX = SW / 2 - lineW / 2;

        DrawRectangle(lineX, lineY, lineW, 1,
            Color{ 180, 150, 100, (unsigned char)(alpha * 120) });
    }

    for (int i = 0; i < 7; i++) {
        Color c = (i == introPage)
            ? Color{ 230, 210, 160, a }
        : Color{ 60, 60, 70, 150 };
        DrawCircle(SW / 2 - 54 + i * 18,
            SH - 40, 5, c);
    }

    if (introPage < 6) {
        const char* h = "[E] Skip";
        DrawText(h,
            SW - 120,
            SH - 60,
            18, Color{ 100, 100, 110, 200 });
    }
    else {
        const char* h = "[E] Begin";
        DrawText(h,
            SW - 140,
            SH - 60,
            20, Color{ 230, 210, 160, 230 });
    }
}

void GameplayScene::drawPaused() const {
    int SW = GetScreenWidth();
    int SH = GetScreenHeight();

    DrawRectangle(0, 0, SW, SH,
        Color{ 0, 0, 0, 220 });

    const char* t = "PAUSED";
    int fs = 56;
    int tw = MeasureText(t, fs);
    DrawText(t,
        SW / 2 - tw / 2,
        SH / 2 - 140,
        fs, RAYWHITE);

    const char* items[3] = {
        "Resume",
        "Save Game",
        "Exit to Menu"
    };

    int yStart = SH / 2 - 20;
    int ifs = 26;

    for (int i = 0; i < 3; i++) {
        Color col = (i == pauseSelection)
            ? Color{ 230, 210, 160, 255 }
        : Color{ 150, 140, 120, 255 };

        int w = MeasureText(items[i], ifs);
        DrawText(items[i],
            SW / 2 - w / 2,
            yStart + i * 50, ifs, col);

        if (i == pauseSelection) {
            DrawText(">",
                SW / 2 - w / 2 - 30,
                yStart + i * 50, ifs, col);
        }
    }

    const char* hint = "Arrows: navigate | Enter: select | Esc: resume";
    int hw = MeasureText(hint, 16);
    DrawText(hint,
        SW / 2 - hw / 2,
        SH - 60, 16, DARKGRAY);
}

void GameplayScene::drawEndingScreen() const {
    int SW = GetScreenWidth();
    int SH = GetScreenHeight();

    ClearBackground(Color{ 0, 0, 0, 255 });

    int fs = 48;
    int tw = MeasureText(endingName.c_str(), fs);
    DrawText(endingName.c_str(),
        SW / 2 - tw / 2,
        120, fs, endingColor);

    DrawText(endingBody.c_str(), 160, 260, 22,
        Color{ 220, 210, 190, 255 });

    DrawText(TextFormat("Final score: %d", score),
        160, SH - 120, 20,
        Color{ 230, 210, 160, 255 });

    int mins = (int)gameTime / 60;
    int secs = (int)gameTime % 60;
    DrawText(TextFormat("Time: %d:%02d  |  Keys: %d/3",
        mins, secs, keysCount()),
        160, SH - 90, 20, LIGHTGRAY);

    const char* s = "[ESC] Exit to menu";
    DrawText(s,
        SW / 2 - MeasureText(s, 20) / 2,
        SH - 50,
        20, GRAY);
}

void GameplayScene::drawDeadScreen() const {
    int SW = GetScreenWidth();
    int SH = GetScreenHeight();

    float t = deathTimer;

    float fadeIn = t / 2.0f;
    if (fadeIn > 1.0f) fadeIn = 1.0f;

    unsigned char blackAlpha = (unsigned char)(fadeIn * 255);
    DrawRectangle(0, 0, SW, SH,
        Color{ 0, 0, 0, blackAlpha });

    if (t > 1.5f) {
        float textT = (t - 1.5f) / 2.5f;
        if (textT > 1.0f) textT = 1.0f;

        int fs = 92;
        const char* msg = "YOU DIED";
        int tw = MeasureText(msg, fs);

        int yOffset = (int)((1.0f - textT) * 24.0f);
        int yBase = SH / 2 - fs / 2 + yOffset;

        unsigned char textAlpha = (unsigned char)(textT * 255);

        DrawText(msg,
            SW / 2 - tw / 2 + 4,
            yBase + 4,
            fs, Color{ 0, 0, 0, textAlpha });

        DrawText(msg,
            SW / 2 - tw / 2,
            yBase,
            fs, Color{ 130, 12, 12, textAlpha });

        DrawText(msg,
            SW / 2 - tw / 2 - 1,
            yBase - 1,
            fs, Color{ 180, 30, 30, (unsigned char)(textT * 60) });
    }

    if (t > 5.0f) {
        float hintT = (t - 5.0f) / 1.5f;
        if (hintT > 1.0f) hintT = 1.0f;

        unsigned char a = (unsigned char)(hintT * 200);
        const char* hint = "[ESC] Exit to menu";
        int hw = MeasureText(hint, 20);
        DrawText(hint,
            SW / 2 - hw / 2,
            SH - 80,
            20, Color{ 180, 180, 180, a });
    }
}

void GameplayScene::drawBossHUD() const {
    if (world.bosses.empty()) return;

    int SW = GetScreenWidth();

    const Boss& b = world.bosses[0];
    if (!b.alive) return;

    int barW = 500;
    int barH = 20;
    int x = (SW - barW) / 2;
    int y = 70;

    DrawText("THE SHADOW", x, y - 25, 20,
        Color{ 240, 140, 140, 255 });

    DrawRectangle(x, y, barW, barH, Color{ 30, 15, 20, 240 });

    float ratio = (float)b.hp / b.maxHp;
    if (ratio < 0.0f) ratio = 0.0f;
    if (ratio > 1.0f) ratio = 1.0f;

    DrawRectangle(x, y, (int)(barW * ratio), barH,
        Color{ 180, 40, 60, 255 });
    DrawRectangleLines(x, y, barW, barH,
        Color{ 220, 180, 180, 255 });

    DrawText(TextFormat("%d / %d", b.hp, b.maxHp),
        x + barW + 15, y + 2, 16,
        Color{ 220, 200, 200, 255 });
}

Color GameplayScene::colorForLocation(const std::string& loc) const {
    if (loc == "village")          return { 200, 180, 120, 255 };
    if (loc == "house_inside")     return { 120, 80, 60, 255 };
    if (loc == "school_grounds")   return { 100, 140, 200, 255 };
    if (loc == "school_inside")    return { 80, 110, 170, 255 };
    if (loc == "school_inside_2")  return { 60, 90, 150, 255 };
    if (loc == "hospital_grounds") return { 200, 100, 100, 255 };
    if (loc == "hospital_inside")  return { 160, 80, 80, 255 };
    if (loc == "church_grounds")   return { 200, 180, 220, 255 };
    if (loc == "church_inside")    return { 160, 140, 200, 255 };
    if (loc == "hidden_room")      return { 80, 40, 120, 255 };
    return GRAY;
}

void GameplayScene::drawMiniMap() const {
    int SW = GetScreenWidth();

    int mapSize = 300;
    int px = SW - mapSize - 40;
    int py = 100;

    DrawRectangle(px - 10, py - 40, mapSize + 20, mapSize + 60,
        Color{ 0, 0, 0, 220 });
    DrawRectangleLines(px - 10, py - 40, mapSize + 20, mapSize + 60,
        Config::JOURNAL_BORDER);

    DrawText("MAP", px, py - 32, 22, Config::DIALOG_TITLE);

    if (world.isInterior) {
        Rectangle box = {
            (float)px + 20, (float)py + 40,
            (float)(mapSize - 40), (float)(mapSize - 40)
        };
        DrawRectangleRec(box, Color{ 20, 20, 25, 255 });
        DrawRectangleLinesEx(box, 2.0f, colorForLocation(world.locationName));

        DrawText(locationTitle.c_str(),
            px + 20, py + 60, 18, RAYWHITE);

        float cx = box.x + box.width / 2;
        float cy = box.y + box.height / 2;
        DrawCircleV({ cx, cy }, 6, GREEN);

        DrawText("(interior - no map)",
            px + 20, py + mapSize + 10, 14, GRAY);
        return;
    }

    if (world.isVillage) {
        float cx = (float)px + mapSize / 2.0f;
        float cy = (float)py + mapSize / 2.0f;
        float scale = mapSize / 1000.0f;

        Rectangle plaza = {
            cx - Config::VILLAGE_HALF * scale,
            cy - Config::VILLAGE_HALF * scale,
            Config::VILLAGE_HALF * scale * 2,
            Config::VILLAGE_HALF * scale * 2
        };
        DrawRectangleRec(plaza, Color{ 60, 50, 40, 255 });
        DrawRectangleLinesEx(plaza, 1.0f, Color{ 100, 80, 50, 255 });

        for (const auto& h : world.houses) {
            float hx = cx + (h.rect.x + h.rect.width / 2
                - Config::VILLAGE_CENTER.x) * scale;
            float hy = cy + (h.rect.y + h.rect.height / 2
                - Config::VILLAGE_CENTER.y) * scale;
            float hw = h.rect.width * scale;
            float hh = h.rect.height * scale;
            Color hc = h.name.empty()
                ? Color{ 80, 60, 45, 255 }
            : Color{ 200, 170, 120, 255 };
            DrawRectangleRec({ hx - hw / 2, hy - hh / 2, hw, hh }, hc);
            DrawRectangleLinesEx({ hx - hw / 2, hy - hh / 2, hw, hh },
                1.0f, Color{ 30, 20, 15, 255 });
        }

        float gateRadius = Config::GATE_DISTANCE * scale;
        struct Gate { Vector2 dir; Color col; const char* label; };
        Gate gates[3] = {
            { { 0, -1 }, { 100, 140, 200, 255 }, "School" },
            { { -1, 0 }, { 200, 100, 100, 255 }, "Hospital" },
            { { 1, 0 },  { 200, 180, 220, 255 }, "Church" }
        };

        for (int i = 0; i < 3; i++) {
            float gx = cx + gates[i].dir.x * gateRadius;
            float gy = cy + gates[i].dir.y * gateRadius;

            if (gx < px + 10 || gx > px + mapSize - 10) continue;
            if (gy < py + 10 || gy > py + mapSize - 10) continue;

            DrawRectangle((int)gx - 4, (int)gy - 4, 8, 8, gates[i].col);
            DrawText(gates[i].label, (int)gx - 20, (int)gy - 22,
                12, gates[i].col);
        }

        float pxx = cx + (player.position.x - Config::VILLAGE_CENTER.x) * scale;
        float pyy = cy + (player.position.y - Config::VILLAGE_CENTER.y) * scale;
        DrawCircleV({ pxx, pyy }, 7, GREEN);
        DrawCircleLinesV({ pxx, pyy }, 9, WHITE);
    }
    else {
        float scale = mapSize / 3000.0f;
        float cx = (float)px + mapSize / 2.0f;
        float cy = (float)py + mapSize / 2.0f;

        Rectangle box = { (float)px + 10, (float)py + 10,
                          (float)mapSize - 20, (float)mapSize - 20 };
        DrawRectangleRec(box, Color{ 40, 50, 40, 255 });
        DrawRectangleLinesEx(box, 1.0f, Color{ 80, 100, 80, 255 });

        float wx = cx + (player.position.x - world.width / 2.0f) * scale;
        float wy = cy + (player.position.y - world.height / 2.0f) * scale;
        DrawCircleV({ wx, wy }, 7, GREEN);
        DrawCircleLinesV({ wx, wy }, 9, WHITE);

        for (const auto& d : world.doors) {
            float dx = cx + (d.position.x - world.width / 2.0f) * scale;
            float dy = cy + (d.position.y - world.height / 2.0f) * scale;
            if (dx < px + 10 || dx > px + mapSize - 10) continue;
            if (dy < py + 10 || dy > py + mapSize - 10) continue;
            DrawRectangle((int)dx - 3, (int)dy - 3, 6, 6,
                Color{ 200, 180, 140, 255 });
        }
    }

    DrawText(locationTitle.c_str(),
        px, py + mapSize + 5, 16, Color{ 220, 200, 170, 255 });
}

std::vector<std::string> GameplayScene::buildCurrentTasks() const {
    std::vector<std::string> tasks;

    bool hasRusty = hasItem("key_rusty");
    bool hasSchool = hasItem("key_school");
    bool hasChurch = hasItem("key_church");
    bool sym = hasItem("holy_symbol");
    bool bossAlive = !world.bosses.empty();

    if (!hasRusty && !hasSchool && !hasChurch) {
        tasks.push_back("Explore Grandma's House");
        tasks.push_back("Find the first key");
    }
    else if (!hasSchool && !hasChurch) {
        tasks.push_back("Go to the School (north gate)");
        tasks.push_back("Find the Hospital Key");
        tasks.push_back("Search the 2nd floor");
    }
    else if (!hasChurch) {
        tasks.push_back("Go to the Hospital (west gate)");
        tasks.push_back("Find the Church Key");
        tasks.push_back("Talk to the Doctor");
    }
    else if (world.locationName == "church_inside" && bossAlive) {
        tasks.push_back("DEFEAT THE SHADOW");
        tasks.push_back("Use LMB / SPACE to attack");
    }
    else if (world.locationName == "church_inside" && !sym) {
        tasks.push_back("Speak with the Priest");
        tasks.push_back("Take the Holy Symbol");
    }
    else if (world.locationName == "church_inside" && sym) {
        tasks.push_back("Touch the Altar");
        tasks.push_back("Make the final choice");
    }
    else {
        tasks.push_back("Go to the Church (east gate)");
        tasks.push_back("Defeat the Shadow");
        tasks.push_back("Make the final choice");
    }

    if (hasItem("holy_symbol") && notesCount() < 9) {
        int missing = 9 - notesCount();
        tasks.push_back(TextFormat("Find %d more notes (%d/9)",
            missing, notesCount()));
    }

    if (hiddenRoomUnlocked && world.locationName == "church_inside") {
        tasks.push_back("Enter the Hidden Passage");
    }

    if (hasItem("holy_symbol") && notesCount() >= 9 &&
        world.locationName != "church_inside") {
        tasks.push_back("Return to the Church");
        tasks.push_back("Enter the Hidden Chamber");
    }

    return tasks;
}

void GameplayScene::drawJournalScreen() const {
    int SW = GetScreenWidth();
    int SH = GetScreenHeight();

    DrawRectangle(0, 0, SW, SH,
        Color{ 0, 0, 0, 220 });

    int margin = 80;
    Rectangle panel = {
        (float)margin,
        (float)margin,
        (float)(SW - margin * 2),
        (float)(SH - margin * 2)
    };
    DrawRectangleRec(panel, Color{ 12, 10, 8, 245 });
    DrawRectangleLinesEx(panel, 3.0f, Config::JOURNAL_BORDER);

    const char* title = "JOURNAL";
    int tfs = 44;
    int tw = MeasureText(title, tfs);
    DrawText(title,
        SW / 2 - tw / 2,
        (int)panel.y + 30, tfs,
        Config::DIALOG_TITLE);

    std::string sub = "Location: " + locationTitle;
    int sw = MeasureText(sub.c_str(), 20);
    DrawText(sub.c_str(),
        SW / 2 - sw / 2,
        (int)panel.y + 90, 20,
        Color{ 180, 160, 130, 255 });

    int leftX = (int)panel.x + 50;
    int leftY = (int)panel.y + 160;

    DrawText("CURRENT TASKS",
        leftX, leftY - 30, 22,
        Color{ 230, 210, 160, 255 });

    auto tasks = buildCurrentTasks();
    for (int i = 0; i < (int)tasks.size(); i++) {
        const std::string& t = tasks[i];

        Color baseCol = Color{ 220, 210, 190, 255 };
        if (t.find("DEFEAT") != std::string::npos)
            baseCol = Color{ 255, 100, 100, 255 };
        if (t.find("final choice") != std::string::npos)
            baseCol = Color{ 240, 220, 130, 255 };
        if (t.find("Hidden") != std::string::npos)
            baseCol = Color{ 200, 150, 240, 255 };

        float appearT = journalOpenTime;
        for (int k = 0; k < (int)knownTasks.size(); k++) {
            if (knownTasks[k] == t) {
                appearT = taskAppearTime[k];
                break;
            }
        }

        float age = journalOpenTime - appearT;
        const float ANIM_DURATION = 0.5f;

        float animT = 1.0f;
        if (age < ANIM_DURATION) {
            animT = age / ANIM_DURATION;
        }
        if (animT < 0.0f) animT = 0.0f;
        if (animT > 1.0f) animT = 1.0f;

        int slideX = (int)((1.0f - animT) * 60.0f);
        unsigned char alpha = (unsigned char)(animT * baseCol.a);

        Color col = { baseCol.r, baseCol.g, baseCol.b, alpha };

        if (age < ANIM_DURATION * 1.5f && age >= 0.0f) {
            float glowT = 1.0f - (age / (ANIM_DURATION * 1.5f));
            unsigned char glowA = (unsigned char)(glowT * 80);
            Color glowCol = { 255, 240, 180, glowA };

            std::string line = "> " + t;
            DrawText(line.c_str(),
                leftX + slideX + 1, leftY + i * 34 + 1,
                20, glowCol);
        }

        std::string line = "> " + t;
        DrawText(line.c_str(),
            leftX + slideX, leftY + i * 34, 20, col);
    }

    int rightX = (int)panel.x + 750;
    int rightY = (int)panel.y + 160;

    DrawText("PROGRESS",
        rightX, rightY - 30, 22,
        Color{ 230, 210, 160, 255 });

    auto drawCheck = [&](int y, const char* label, bool ok) {
        Color col = ok ? Color{ 100, 220, 130, 255 }
        : Color{ 130, 120, 110, 255 };
        DrawText(ok ? "[X]" : "[ ]", rightX, y, 20, col);
        DrawText(label, rightX + 45, y, 20, col);
        };

    drawCheck(rightY, "Rusty Key", hasItem("key_rusty"));
    drawCheck(rightY + 34, "Hospital Key", hasItem("key_school"));
    drawCheck(rightY + 68, "Church Key", hasItem("key_church"));
    drawCheck(rightY + 102, "Holy Symbol", hasItem("holy_symbol"));

    int nc = notesCount();
    DrawText(TextFormat("Notes: %d / 9", nc),
        rightX, rightY + 150, 20,
        nc >= 9 ? Color{ 100, 220, 130, 255 }
    : Color{ 180, 170, 150, 255 });

    DrawText(TextFormat("Score: %d", score),
        rightX, rightY + 190, 20,
        Color{ 230, 210, 160, 255 });

    int mins = (int)gameTime / 60;
    int secs = (int)gameTime % 60;
    DrawText(TextFormat("Time: %d:%02d", mins, secs),
        rightX, rightY + 224, 20,
        Color{ 230, 210, 160, 255 });

    const char* hint = "[J] or [ESC] to close";
    int hw = MeasureText(hint, 18);
    DrawText(hint,
        SW / 2 - hw / 2,
        SH - 90, 18,
        GRAY);
}

void GameplayScene::drawTreeDialogue() const {
    if (activeTreeIndex < 0) return;
    if (activeTreeIndex >= (int)dialogueTrees.size()) return;

    int SW = GetScreenWidth();
    int SH = GetScreenHeight();

    const DialogueTree& tree = dialogueTrees[activeTreeIndex];
    const DialogueNode& node = tree.node();

    int margin = 40;
    int boxH = 260;
    Rectangle box = {
        (float)margin,
        (float)(SH - boxH - margin),
        (float)(SW - margin * 2),
        (float)boxH
    };

    DrawRectangleRec(box, Config::DIALOG_BG);
    DrawRectangleLinesEx(box, 2.0f, Config::DIALOG_BORDER);

    DrawText(node.text.c_str(),
        (int)box.x + 20, (int)box.y + 20, 20,
        Config::DIALOG_TEXT);

    int yStart = (int)box.y + 120;
    for (int i = 0; i < (int)node.options.size(); i++) {
        Color col = (i == selectedOption)
            ? Color{ 230, 210, 160, 255 }
        : Color{ 160, 150, 130, 255 };

        std::string label = "> " + node.options[i].text;
        DrawText(label.c_str(),
            (int)box.x + 40, yStart + i * 30, 20, col);
    }

    DrawText("[UP/DOWN] choose  [Enter/E] select",
        (int)(box.x + box.width) - 340,
        (int)(box.y + boxH - 30), 16, GRAY);
}

void GameplayScene::draw() {
    if (phase == GamePhase::Intro) {
        drawIntro();
        return;
    }
    if (phase == GamePhase::Ending) {
        drawEndingScreen();
        return;
    }

    updateRenderTargets();

    BeginTextureMode(target);
    ClearBackground(BLACK);
    renderWorld();
    EndTextureMode();

    float res[2] = { (float)GetScreenWidth(),
                     (float)GetScreenHeight() };
    float sanityV = player.sanity;
    float aber = (player.sanity < 50.0f)
        ? ((50.0f - player.sanity) / 50.0f) * 0.006f
        : 0.0f;
    float vig = 1.6f;
    float grain = 0.03f + (player.sanity < 40.0f
        ? (40.0f - player.sanity) / 40.0f * 0.06f
        : 0.0f);

    SetShaderValue(postShader, uResolution, res, SHADER_UNIFORM_VEC2);
    SetShaderValue(postShader, uTime, &shaderTime, SHADER_UNIFORM_FLOAT);
    SetShaderValue(postShader, uSanity, &sanityV, SHADER_UNIFORM_FLOAT);
    SetShaderValue(postShader, uAberration, &aber, SHADER_UNIFORM_FLOAT);
    SetShaderValue(postShader, uVignette, &vig, SHADER_UNIFORM_FLOAT);
    SetShaderValue(postShader, uGrain, &grain, SHADER_UNIFORM_FLOAT);

    ClearBackground(BLACK);
    BeginShaderMode(postShader);
    Rectangle src = { 0, 0,
                      (float)target.texture.width,
                      -(float)target.texture.height };
    Rectangle dst = { 0, 0,
                      (float)GetScreenWidth(),
                      (float)GetScreenHeight() };
    DrawTexturePro(target.texture, src, dst, { 0, 0 }, 0.0f, WHITE);
    EndShaderMode();

    if (phase != GamePhase::Dead) {
        drawHUD();
        drawBossHUD();
        drawHint();
        drawPickup();
        drawLocked();
    }

    if (dialogue.open) dialogue.draw();
    if (activeTreeIndex >= 0) drawTreeDialogue();
    if (phase == GamePhase::Paused) drawPaused();
    if (showMap && phase == GamePhase::Playing && !showJournal)
        drawMiniMap();
    if (showJournal && phase == GamePhase::Playing)
        drawJournalScreen();
    if (showTaskPopup && phase == GamePhase::Playing &&
        !showJournal && !dialogue.open && activeTreeIndex < 0) {
        drawTaskPopup();
    }

    if (phase == GamePhase::Inventory) drawInventory();

    if (phase == GamePhase::Dead)
        drawDeadScreen();

    drawScreenEffects();

    DrawFPS(10, 10);
    DrawText(TextFormat("Loc: %s  Keys: %d/3  Notes: %d/9",
        world.locationName.c_str(),
        keysCount(), notesCount()),
        10, 190, 16, LIGHTGRAY);
}

bool GameplayScene::isFinished() const {
    return phase == GamePhase::Ending &&
        IsKeyPressed(KEY_ESCAPE);
}