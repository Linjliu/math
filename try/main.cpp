#include "raylib.h"
#include <vector>
#include <cmath>
#include <algorithm>
#include <initializer_list>


// 编译示例 (Windows MinGW):
// g++ stickman_duel_p2_numpad.cpp -o stickman_duel.exe -lraylib -lopengl32 -lgdi32 -lwinmm

#ifndef DEBUG_HITBOX
#define DEBUG_HITBOX 0
#endif

constexpr int SCREEN_W = 1280;
constexpr int SCREEN_H = 720;
constexpr float GROUND_Y = 580.0f;
constexpr float GRAVITY = 2100.0f;

enum class ActionState {
    IDLE,
    RUN,
    JUMP,
    ATTACK_LIGHT,
    DASH_KICK, // 高难度动作：高速突进飞踢（带残影与击飞）
    SKILL_BLAST, // 技能：发射能量波
    HURT,
    KO
};

struct AfterImage {
    Vector2 pos;
    int facing;
    float alpha;
    Color color;
};

struct Particle {
    Vector2 pos;
    Vector2 vel;
    float life;
    float maxLife;
    float radius;
    Color color;
};

struct Projectile {
    Vector2 pos;
    Vector2 vel;
    float radius;
    float damage;
    float knockback;
    int ownerIndex;
    Color color;
    bool active = true;
};

struct KeyBinding {
    int left, right, up, down;
    std::vector<int> lightAttackKeys;
    std::vector<int> hardMoveKeys; // 高难度动作键列表
    std::vector<int> skillMoveKeys; // 技能键列表
};

struct Fighter {
    int id;
    const char* name;
    Color primaryColor;
    Color accentColor;

    Vector2 pos;
    Vector2 vel;
    int facing = 1; // 1 = 右, -1 = 左
    bool onGround = true;

    float hp = 100.0f;
    float maxHp = 100.0f;
    float displayHp = 100.0f; // 用于血条缓动

    float energy = 100.0f;
    float maxEnergy = 100.0f;

    ActionState state = ActionState::IDLE;
    float stateTimer = 0.0f;
    float actionCooldown = 0.0f;
    float hardMoveCooldown = 0.0f;
    float skillCooldown = 0.0f;
    float hurtFlashTimer = 0.0f;
    float animPhase = 0.0f;

    bool hasDealtDamageInAction = false;
    KeyBinding keys;
    std::vector<AfterImage> trail;
};

static bool IsAnyKeyPressed(const std::vector<int>& keyList) {
    for (int k : keyList) {
        if (IsKeyPressed(k)) return true;
    }
    return false;
}

static Rectangle GetFighterHurtbox(const Fighter& f) {
    return { f.pos.x - 24.0f, f.pos.y - 96.0f, 48.0f, 96.0f };
}

static bool GetActiveAttackHitbox(const Fighter& f, Rectangle& outBox, float& outDamage, float& outKnockback, bool& isHeavy) {
    outDamage = 0.0f;
    outKnockback = 0.0f;
    isHeavy = false;

    if (f.state == ActionState::ATTACK_LIGHT && f.stateTimer >= 0.06f && f.stateTimer <= 0.20f) {
        float w = 52.0f;
        float h = 36.0f;
        float x = (f.facing == 1) ? (f.pos.x + 12.0f) : (f.pos.x - 12.0f - w);
        outBox = { x, f.pos.y - 76.0f, w, h };
        outDamage = 10.0f;
        outKnockback = 260.0f;
        return true;
    }

    if (f.state == ActionState::DASH_KICK && f.stateTimer >= 0.04f && f.stateTimer <= 0.30f) {
        float w = 68.0f;
        float h = 48.0f;
        float x = (f.facing == 1) ? (f.pos.x + 8.0f) : (f.pos.x - 8.0f - w);
        outBox = { x, f.pos.y - 72.0f, w, h };
        outDamage = 22.0f;
        outKnockback = 680.0f;
        isHeavy = true;
        return true;
    }

    return false;
}

static void SpawnBurstParticles(std::vector<Particle>& particles, Vector2 origin, Color color, int count, float speedMin, float speedMax) {
    for (int i = 0; i < count; ++i) 
    {
        float angle = ((float)(GetRandomValue(0, 360))) * DEG2RAD;
        float speed = (float)GetRandomValue((int)speedMin, (int)speedMax);
        float maxLife = (float)GetRandomValue(18, 45) / 100.0f;
        particles.push_back({ origin,
            { cosf(angle) * speed, sinf(angle) * speed - 60.0f },
            maxLife,
            maxLife,
            (float)GetRandomValue(3, 8),
            color
            });
    }
}

static void ApplyHit(Fighter& attacker, Fighter& defender, float damage, float knockback, bool heavy,
    std::vector<Particle>& particles, float& hitstopTimer, float& screenShake) {
    if (defender.state == ActionState::KO) return;

    defender.hp = std::max(0.0f, defender.hp - damage);
    defender.hurtFlashTimer = 0.14f;
    defender.vel.x = attacker.facing * knockback;
    defender.vel.y = heavy ? -420.0f : -160.0f;
    defender.onGround = false;

    attacker.energy = std::min(attacker.maxEnergy, attacker.energy + (heavy ? 12.0f : 8.0f));

    if (defender.hp <= 0.0f) {
        defender.state = ActionState::KO;
        defender.stateTimer = 0.0f;
        hitstopTimer = 0.12f;
        screenShake = 16.0f;
    }
    else {
        defender.state = ActionState::HURT;
        defender.stateTimer = 0.0f;
        hitstopTimer = heavy ? 0.075f : 0.035f;
        screenShake = heavy ? 11.0f : 4.5f;
    }

    Vector2 impactPos = { defender.pos.x, defender.pos.y - 52.0f };
    SpawnBurstParticles(particles, impactPos, heavy ? YELLOW : attacker.accentColor, heavy ? 24 : 12, 120.0f, 520.0f);
}

static void UpdateFighter(Fighter& f, Fighter& opponent, std::vector<Projectile>& projectiles,
    std::vector<Particle>& particles, float dt) {
    f.actionCooldown = std::max(0.0f, f.actionCooldown - dt);
    f.hardMoveCooldown = std::max(0.0f, f.hardMoveCooldown - dt);
    f.skillCooldown = std::max(0.0f, f.skillCooldown - dt);
    f.hurtFlashTimer = std::max(0.0f, f.hurtFlashTimer - dt);
    f.energy = std::min(f.maxEnergy, f.energy + 14.0f * dt);

    // 血条平滑过渡
    f.displayHp += (f.hp - f.displayHp) * std::min(1.0f, 10.0f * dt);

    // 更新残影
    for (auto& img : f.trail) {
        img.alpha -= 3.8f * dt;
    }
    f.trail.erase(std::remove_if(f.trail.begin(), f.trail.end(),
        [](const AfterImage& a) { return a.alpha <= 0.0f; }),
        f.trail.end());

    f.stateTimer += dt;
    bool canAct = (f.state == ActionState::IDLE || f.state == ActionState::RUN || f.state == ActionState::JUMP);

    if (canAct) {
        if (f.onGround && fabs(opponent.pos.x - f.pos.x) > 10.0f) {
            f.facing = (opponent.pos.x >= f.pos.x) ? 1 : -1;
        }

        bool pressHard = IsAnyKeyPressed(f.keys.hardMoveKeys);
        bool pressSkill = IsAnyKeyPressed(f.keys.skillMoveKeys);
        bool pressLight = IsAnyKeyPressed(f.keys.lightAttackKeys);

        // 触发高难度动作：旋风飞踢突进（消耗 25 能量，冷却 1.2s）
        if (pressHard && f.hardMoveCooldown <= 0.0f && f.energy >= 25.0f) {
            f.energy -= 25.0f;
            f.hardMoveCooldown = 1.2f;
            f.state = ActionState::DASH_KICK;
            f.stateTimer = 0.0f;
            f.hasDealtDamageInAction = false;
            f.vel.x = f.facing * 860.0f;
            f.vel.y = -220.0f;
            f.onGround = false;
            SpawnBurstParticles(particles, { f.pos.x, f.pos.y - 45.0f }, f.accentColor, 14, 80.0f, 280.0f);
        }
        // 触发技能：能量气功波（消耗 35 能量，冷却 1.4s）
        else if (pressSkill && f.skillCooldown <= 0.0f && f.energy >= 35.0f) {
            f.energy -= 35.0f;
            f.skillCooldown = 1.4f;
            f.state = ActionState::SKILL_BLAST;
            f.stateTimer = 0.0f;
            f.vel.x = -f.facing * 140.0f;
            Vector2 spawnPos = { f.pos.x + f.facing * 42.0f, f.pos.y - 54.0f };
            projectiles.push_back({
                spawnPos,
                { f.facing * 760.0f, 0.0f },
                18.0f,
                16.0f,
                380.0f,
                f.id,
                f.accentColor,
                true
                });
            SpawnBurstParticles(particles, spawnPos, f.accentColor, 16, 90.0f, 320.0f);
        }
        // 普通攻击
        else if (pressLight && f.actionCooldown <= 0.0f) {
            f.actionCooldown = 0.24f;
            f.state = ActionState::ATTACK_LIGHT;
            f.stateTimer = 0.0f;
            f.hasDealtDamageInAction = false;
            if (f.onGround) f.vel.x = f.facing * 160.0f;
        }
        // 左右移动与跳跃
        else {
            float moveDir = 0.0f;
            if (IsKeyDown(f.keys.left)) moveDir -= 1.0f;
            if (IsKeyDown(f.keys.right)) moveDir += 1.0f;

            float moveSpeed = 380.0f;
            if (f.onGround) {
                f.vel.x = moveDir * moveSpeed;
                if (IsKeyPressed(f.keys.up)) {
                    f.vel.y = -760.0f;
                    f.onGround = false;
                    f.state = ActionState::JUMP;
                    f.stateTimer = 0.0f;
                }
                else {
                    f.state = (fabs(moveDir) > 0.01f) ? ActionState::RUN : ActionState::IDLE;
                }
            }
            else {
                f.vel.x += moveDir * 950.0f * dt;
                f.vel.x = std::clamp(f.vel.x, -moveSpeed * 1.15f, moveSpeed * 1.15f);
                f.state = ActionState::JUMP;
            }
        }
    }
    else {
        if (f.state == ActionState::ATTACK_LIGHT && f.stateTimer >= 0.26f) {
            f.state = f.onGround ? ActionState::IDLE : ActionState::JUMP;
            f.stateTimer = 0.0f;
        }
        else if (f.state == ActionState::DASH_KICK) {
            if ((int)(f.stateTimer * 60.0f) % 2 == 0) {
                f.trail.push_back({ f.pos, f.facing, 0.55f, f.accentColor });
            }
            f.vel.x *= powf(0.18f, dt);
            if (f.stateTimer >= 0.36f) {
                f.state = f.onGround ? ActionState::IDLE : ActionState::JUMP;
                f.stateTimer = 0.0f;
            }
        }
        else if (f.state == ActionState::SKILL_BLAST && f.stateTimer >= 0.28f) {
            f.state = f.onGround ? ActionState::IDLE : ActionState::JUMP;
            f.stateTimer = 0.0f;
        }
        else if (f.state == ActionState::HURT) {
            f.vel.x *= powf(0.08f, dt);
            if (f.stateTimer >= 0.24f && f.onGround) {
                f.state = ActionState::IDLE;
                f.stateTimer = 0.0f;
            }
        }
    }

    if (!f.onGround) {
        f.vel.y += GRAVITY * dt;
    }
    f.pos.x += f.vel.x * dt;
    f.pos.y += f.vel.y * dt;

    if (f.pos.y >= GROUND_Y) {
        f.pos.y = GROUND_Y;
        f.vel.y = 0.0f;
        if (!f.onGround && f.state != ActionState::HURT && f.state != ActionState::KO &&
            f.state != ActionState::DASH_KICK && f.state != ActionState::ATTACK_LIGHT) {
            f.state = ActionState::IDLE;
        }
        f.onGround = true;
    }
    f.pos.x = std::clamp(f.pos.x, 70.0f, (float)SCREEN_W - 70.0f);

    if (f.state == ActionState::RUN || (f.state == ActionState::DASH_KICK && f.onGround)) {
        f.animPhase += 14.0f * dt;
    }
    else {
        f.animPhase += 4.0f * dt;
    }
}

static void DrawStickmanPose(Vector2 pos, int facing, ActionState state, float timer, float phase,
    Color bodyColor, Color accentColor, float alpha = 1.0f, bool flashWhite = false) {
    Color c = flashWhite ? WHITE : Fade(bodyColor, alpha);
    Color acc = flashWhite ? WHITE : Fade(accentColor, alpha);
    float dir = (float)facing;

    if (state == ActionState::KO) {
        Vector2 hip = { pos.x, pos.y - 12.0f };
        Vector2 head = { hip.x - dir * 56.0f, hip.y - 4.0f };
        DrawLineEx(hip, head, 6.0f, c);
        DrawCircleV({ head.x - dir * 10.0f, head.y - 4.0f }, 13.0f, c);
        DrawLineEx(hip, { hip.x + dir * 48.0f, hip.y }, 6.0f, c);
        return;
    }

    float bob = (state == ActionState::IDLE) ? sinf(phase) * 3.0f : 0.0f;
    Vector2 hip = { pos.x, pos.y - 42.0f + bob };
    Vector2 shoulder = { hip.x + dir * 3.0f, hip.y - 34.0f };
    Vector2 head = { shoulder.x + dir * 4.0f, shoulder.y - 18.0f };

    if (state == ActionState::HURT) {
        shoulder.x -= dir * 12.0f;
        head.x -= dir * 18.0f;
        head.y += 4.0f;
    }

    DrawCircleV(head, 13.0f, c);
    DrawLineEx({ head.x - 12.0f, head.y - 3.0f }, { head.x + 12.0f, head.y - 3.0f }, 3.5f, acc);
    DrawLineEx(hip, shoulder, 6.0f, c);

    Vector2 footL = { pos.x - dir * 16.0f, pos.y };
    Vector2 footR = { pos.x + dir * 16.0f, pos.y };
    Vector2 handF = { shoulder.x + dir * 24.0f, shoulder.y + 14.0f };
    Vector2 handB = { shoulder.x - dir * 14.0f, shoulder.y + 16.0f };

    if (state == ActionState::RUN) {
        float swing = sinf(phase) * 24.0f;
        footL = { pos.x - swing, pos.y - std::max(0.0f, cosf(phase) * 14.0f) };
        footR = { pos.x + swing, pos.y - std::max(0.0f, -cosf(phase) * 14.0f) };
        handF = { shoulder.x + swing * 0.8f, shoulder.y + 14.0f };
        handB = { shoulder.x - swing * 0.8f, shoulder.y + 14.0f };
    }
    else if (state == ActionState::JUMP) {
        footL = { pos.x - dir * 14.0f, pos.y - 14.0f };
        footR = { pos.x + dir * 18.0f, pos.y - 22.0f };
    }
    else if (state == ActionState::ATTACK_LIGHT) {
        float ext = sinf(std::min(1.0f, timer / 0.22f) * PI) * 34.0f;
        handF = { shoulder.x + dir * (16.0f + ext), shoulder.y + 2.0f };
        DrawCircleV(handF, 6.5f, acc);
    }
    else if (state == ActionState::DASH_KICK) {
        hip.y -= 6.0f;
        shoulder.x += dir * 10.0f;
        head.x += dir * 12.0f;
        footR = { pos.x + dir * 56.0f, pos.y - 44.0f };
        footL = { pos.x - dir * 22.0f, pos.y - 20.0f };
        handB = { shoulder.x - dir * 24.0f, shoulder.y - 8.0f };
        DrawCircleSector({ pos.x + dir * 20.0f, pos.y - 44.0f }, 42.0f,
            (dir > 0) ? -55.0f : 125.0f, (dir > 0) ? 35.0f : 215.0f, 16, Fade(acc, 0.45f * alpha));
    }
    else if (state == ActionState::SKILL_BLAST) {
        handF = { shoulder.x + dir * 32.0f, shoulder.y + 2.0f };
        handB = { shoulder.x + dir * 28.0f, shoulder.y + 8.0f };
        DrawCircleV(handF, 11.0f, Fade(acc, 0.7f * alpha));
    }

    DrawLineEx(hip, footL, 5.5f, c);
    DrawLineEx(hip, footR, 5.5f, c);
    DrawLineEx(shoulder, handB, 5.0f, c);
    DrawLineEx(shoulder, handF, 5.0f, c);
}

static void DrawFighter(const Fighter& f) {
    for (const auto& img : f.trail) {
        DrawStickmanPose(img.pos, img.facing, ActionState::DASH_KICK, 0.15f, 0.0f,
            img.color, WHITE, img.alpha * 0.55f, false);
    }

    float groundDist = std::max(0.0f, GROUND_Y - f.pos.y);
    float shadowScale = std::clamp(1.0f - groundDist / 350.0f, 0.25f, 1.0f);
    DrawEllipse(f.pos.x, GROUND_Y + 4.0f, 28.0f * shadowScale, 7.0f * shadowScale, Fade(BLACK, 0.35f));

    DrawStickmanPose(f.pos, f.facing, f.state, f.stateTimer, f.animPhase,
        f.primaryColor, f.accentColor, 1.0f, f.hurtFlashTimer > 0.0f);

    DrawText(f.name, (int)f.pos.x - MeasureText(f.name, 16) / 2, (int)f.pos.y - 122, 16, f.accentColor);

#if DEBUG_HITBOX
    Rectangle hb = GetFighterHurtbox(f);
    DrawRectangleLinesEx(hb, 2.0f, GREEN);
    Rectangle ab{};
    float dmg = 0.0f, kb = 0.0f;
    bool heavy = false;
    if (GetActiveAttackHitbox(f, ab, dmg, kb, heavy)) {
        DrawRectangleLinesEx(ab, 2.0f, RED);
    }
#endif
}

static void DrawHud(const Fighter& p1, const Fighter& p2) {
    DrawRectangle(40, 32, 460, 26, DARKGRAY);
    DrawRectangle(40, 32, (int)(460.0f * (p1.displayHp / p1.maxHp)), 26, Fade(YELLOW, 0.7f));
    DrawRectangle(40, 32, (int)(460.0f * (p1.hp / p1.maxHp)), 26, SKYBLUE);
    DrawRectangleLines(40, 32, 460, 26, WHITE);
    DrawText(TextFormat("%s HP: %.0f", p1.name, p1.hp), 48, 36, 18, WHITE);

    DrawRectangle(40, 64, 300, 12, DARKGRAY);
    DrawRectangle(40, 64, (int)(300.0f * (p1.energy / p1.maxEnergy)), 12, Color{ 0, 220, 255, 255 });
    DrawRectangleLines(40, 64, 300, 12, LIGHTGRAY);

    DrawRectangle(SCREEN_W - 500, 32, 460, 26, DARKGRAY);
    float p2DispW = 460.0f * (p2.displayHp / p2.maxHp);
    float p2HpW = 460.0f * (p2.hp / p2.maxHp);
    DrawRectangle(SCREEN_W - 40 - (int)p2DispW, 32, (int)p2DispW, 26, Fade(YELLOW, 0.7f));
    DrawRectangle(SCREEN_W - 40 - (int)p2HpW, 32, (int)p2HpW, 26, Color{ 255, 75, 75, 255 });
    DrawRectangleLines(SCREEN_W - 500, 32, 460, 26, WHITE);
    DrawText(TextFormat("HP: %.0f %s", p2.hp, p2.name), SCREEN_W - 492, 36, 18, WHITE);

    int p2EnW = (int)(300.0f * (p2.energy / p2.maxEnergy));
    DrawRectangle(SCREEN_W - 340, 64, 300, 12, DARKGRAY);
    DrawRectangle(SCREEN_W - 40 - p2EnW, 64, p2EnW, 12, ORANGE);
    DrawRectangleLines(SCREEN_W - 340, 64, 300, 12, LIGHTGRAY);

    DrawRectangle(0, SCREEN_H - 42, SCREEN_W, 42, Fade(BLACK, 0.65f));
    DrawText("P1 (WASD): J=普攻 | K=飞踢突进(高难度,25能) | L=气功波(35能)", 20, SCREEN_H - 30, 15, SKYBLUE);
    DrawText("P2 (方向键): 数字1=普攻 | 数字2=飞踢突进(高难度,25能) | 数字3=气功波(35能) | R=重开",
        SCREEN_W - 675, SCREEN_H - 30, 15, Color{ 255, 130, 110, 255 });
}

int main() 
{
    InitWindow(SCREEN_W, SCREEN_H, "C++ Stickman Duel - 单键盘双人火柴人对战");
    SetTargetFPS(60);

    KeyBinding p1Keys{
        KEY_A, KEY_D, KEY_W, KEY_S,
        { KEY_J },
        { KEY_K },
        { KEY_L }
    };

    KeyBinding p2Keys{
        KEY_LEFT, KEY_RIGHT, KEY_UP, KEY_DOWN,
        { KEY_KP_1, KEY_ONE },
        { KEY_KP_2, KEY_TWO },
        { KEY_KP_3, KEY_THREE }
    };

    auto resetMatch = [&](Fighter& a, Fighter& b) {
        a = Fighter{};
        a.id = 0;
        a.name = "P1 (WASD + JKL)";
        a.primaryColor = Color{ 220, 240, 255, 255 };
        a.accentColor = SKYBLUE;
        a.pos = { 340.0f, GROUND_Y };
        a.facing = 1;
        a.keys = p1Keys;

        b = Fighter{};
        b.id = 1;
        b.name = "P2 (Arrows + 123)";
        b.primaryColor = Color{ 255, 230, 225, 255 };
        b.accentColor = Color{ 255, 95, 80, 255 };
        b.pos = { SCREEN_W - 340.0f, GROUND_Y };
        b.facing = -1;
        b.keys = p2Keys;
        };

    Fighter p1, p2;
    resetMatch(p1, p2);

    std::vector<Projectile> projectiles;
    std::vector<Particle> particles;
    float hitstopTimer = 0.0f;
    float screenShake = 0.0f;

    while (!WindowShouldClose()) {
        if (IsKeyPressed(KEY_R)) {
            resetMatch(p1, p2);
            projectiles.clear();
            particles.clear();
            hitstopTimer = 0.0f;
            screenShake = 0.0f;
        }

        float rawDt = GetFrameTime();
        screenShake = std::max(0.0f, screenShake - 38.0f * rawDt);

        for (auto& pt : particles) {
            pt.life -= rawDt;
            pt.vel.y += 900.0f * rawDt;
            pt.pos.x += pt.vel.x * rawDt;
            pt.pos.y += pt.vel.y * rawDt;
        }
        particles.erase(std::remove_if(particles.begin(), particles.end(),
            [](const Particle& pt) { return pt.life <= 0.0f; }),
            particles.end());

        if (hitstopTimer > 0.0f) {
            hitstopTimer -= rawDt;
        }
        else {
            float dt = std::min(rawDt, 0.05f);
            bool gameOver = (p1.state == ActionState::KO || p2.state == ActionState::KO);

            if (!gameOver) {
                UpdateFighter(p1, p2, projectiles, particles, dt);
                UpdateFighter(p2, p1, projectiles, particles, dt);

                Rectangle box1{}, box2{};
                float dmg1 = 0.0f, kb1 = 0.0f, dmg2 = 0.0f, kb2 = 0.0f;
                bool heavy1 = false, heavy2 = false;

                if (!p1.hasDealtDamageInAction && GetActiveAttackHitbox(p1, box1, dmg1, kb1, heavy1)) {
                    if (CheckCollisionRecs(box1, GetFighterHurtbox(p2))) {
                        p1.hasDealtDamageInAction = true;
                        ApplyHit(p1, p2, dmg1, kb1, heavy1, particles, hitstopTimer, screenShake);
                    }
                }
                if (!p2.hasDealtDamageInAction && GetActiveAttackHitbox(p2, box2, dmg2, kb2, heavy2)) {
                    if (CheckCollisionRecs(box2, GetFighterHurtbox(p1))) {
                        p2.hasDealtDamageInAction = true;
                        ApplyHit(p2, p1, dmg2, kb2, heavy2, particles, hitstopTimer, screenShake);
                    }
                }
            }
            else {
                for (Fighter* f : { &p1, &p2 }) {
                    if (!f->onGround) {
                        f->vel.y += GRAVITY * dt;
                        f->pos.x += f->vel.x * dt;
                        f->pos.y += f->vel.y * dt;
                        f->vel.x *= powf(0.15f, dt);
                        if (f->pos.y >= GROUND_Y) {
                            f->pos.y = GROUND_Y;
                            f->vel.y = 0.0f;
                            f->onGround = true;
                        }
                        f->pos.x = std::clamp(f->pos.x, 70.0f, (float)SCREEN_W - 70.0f);
                    }
                }
            }

            for (auto& proj : projectiles) {
                if (!proj.active) continue;
                proj.pos.x += proj.vel.x * dt;
                proj.pos.y += proj.vel.y * dt;

                if ((int)(GetTime() * 120.0) % 2 == 0) {
                    particles.push_back({
                        proj.pos,
                        { -proj.vel.x * 0.15f + GetRandomValue(-40, 40), (float)GetRandomValue(-80, 80) },
                        0.18f, 0.18f, 4.5f, proj.color
                        });
                }

                if (proj.pos.x < -60.0f || proj.pos.x > SCREEN_W + 60.0f) {
                    proj.active = false;
                    continue;
                }

                Fighter& target = (proj.ownerIndex == 0) ? p2 : p1;
                Fighter& attacker = (proj.ownerIndex == 0) ? p1 : p2;
                if (target.state != ActionState::KO && CheckCollisionCircleRec(proj.pos, proj.radius, GetFighterHurtbox(target))) {
                    proj.active = false;
                    int pushDir = (proj.vel.x >= 0.0f) ? 1 : -1;
                    int oldFacing = attacker.facing;
                    attacker.facing = pushDir;
                    ApplyHit(attacker, target, proj.damage, proj.knockback, true, particles, hitstopTimer, screenShake);
                    attacker.facing = oldFacing;
                }
            }
            projectiles.erase(std::remove_if(projectiles.begin(), projectiles.end(),
                [](const Projectile& p) { return !p.active; }),
                projectiles.end());
        }

        Vector2 shakeOffset = { 0.0f, 0.0f };
        if (screenShake > 0.1f) {
            shakeOffset.x = (float)GetRandomValue(-(int)screenShake, (int)screenShake);
            shakeOffset.y = (float)GetRandomValue(-(int)screenShake, (int)screenShake);
        }

        static bool logged = false;
        if (!logged) {
            TraceLog(LOG_INFO, "DRAW LOOP REACHED");
            logged = true;
        }
        
        BeginDrawing();
        ClearBackground(BLACK);
        DrawText("RAYLIB TEST", 100, 100, 40, RED);
        EndDrawing();
        //BeginDrawing();
        ////ClearBackground(Color{ 22, 26, 36, 255 });
        //ClearBackground(BLACK);

        //for (int gx = 0; gx < SCREEN_W; gx += 64) {
        //    DrawLine(gx + (int)shakeOffset.x, 0, gx + (int)shakeOffset.x, (int)GROUND_Y, Color{ 32, 38, 52, 255 });
        //}
        //DrawRectangle(0, (int)GROUND_Y + (int)shakeOffset.y, SCREEN_W, SCREEN_H - (int)GROUND_Y, Color{ 42, 48, 64, 255 });
        //DrawLine(0, (int)GROUND_Y + (int)shakeOffset.y, SCREEN_W, (int)GROUND_Y + (int)shakeOffset.y, LIGHTGRAY);

        //p1.pos.x += shakeOffset.x; p1.pos.y += shakeOffset.y;
        //p2.pos.x += shakeOffset.x; p2.pos.y += shakeOffset.y;
        //DrawFighter(p1);
        //DrawFighter(p2);
        //p1.pos.x -= shakeOffset.x; p1.pos.y -= shakeOffset.y;
        //p2.pos.x -= shakeOffset.x; p2.pos.y -= shakeOffset.y;

        //for (const auto& proj : projectiles) {
        //    Vector2 pPos = { proj.pos.x + shakeOffset.x, proj.pos.y + shakeOffset.y };
        //    DrawCircleV(pPos, proj.radius + 7.0f, Fade(proj.color, 0.28f));
        //    DrawCircleV(pPos, proj.radius, proj.color);
        //    DrawCircleV(pPos, proj.radius * 0.45f, WHITE);
        //}

        //for (const auto& pt : particles) {
        //    float t = std::clamp(pt.life / pt.maxLife, 0.0f, 1.0f);
        //    DrawCircleV({ pt.pos.x + shakeOffset.x, pt.pos.y + shakeOffset.y }, pt.radius * t, Fade(pt.color, t));
        //}

        //DrawHud(p1, p2);

        //if (p1.state == ActionState::KO || p2.state == ActionState::KO) {
        //    const char* winText = (p1.hp <= 0.0f && p2.hp <= 0.0f) ? "DOUBLE KO!" :
        //        (p1.hp > 0.0f ? "PLAYER 1 WINS!" : "PLAYER 2 WINS!");
        //    int tw = MeasureText(winText, 54);
        //    DrawText(winText, SCREEN_W / 2 - tw / 2, SCREEN_H / 2 - 70, 54, GOLD);
        //    const char* sub = "按 R 重新开始对战";
        //    int sw = MeasureText(sub, 24);
        //    DrawText(sub, SCREEN_W / 2 - sw / 2, SCREEN_H / 2, 24, WHITE);
        //}

        //EndDrawing();
    }

    CloseWindow();
    return 0;
}
