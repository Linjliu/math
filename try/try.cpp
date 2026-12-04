//
//#include "raylib.h"
//#include <cmath>
//#include <algorithm>
//
//constexpr float PI_F = 3.14159265f;
//constexpr float DURATION = 30.0f;
//
//// 火柴人数据
//struct Fighter
//{
//    float x = 0;
//    float z = 0;
//    float jump = 0;
//    float facing = 1;
//    float punch = 0;
//    float kick = 0;
//    float guard = 0;
//    float fall = 0;
//    float motion = 0;
//    Color color = BLUE;
//};
//
//// 把数值限制在0到1
//float Clamp01(float v)
//{
//
//
//
//    return std::clamp(v, 0.0f, 1.0f);
//}
//
//// 平滑过渡
//float Smooth(float v)
//{
//    v = Clamp01(v);
//    return v * v * (3 - 2 * v);
//}
//
//// 周期性攻击动作，范围0到1
//float Attack(float time, float speed, float offset = 0)
//{
//    return powf(
//        std::max(0.0f, sinf(time * speed + offset)),
//        3.0f
//    );
//}
//
//// 绘制一根3D圆柱形肢体
//void Bone(Vector3 a, Vector3 b, float radius, Color color)
//{
//    DrawCapsule(a, b, radius, 4, 10, color);
//}
//
//// 绘制3D火柴人
//void DrawFighter(const Fighter& f)
//{
//    float d = f.facing;
//
//    // 倒地时降低角色高度
//    float height = 1.0f - 0.78f * f.fall;
//
//    float sway = sinf(f.motion) * 0.15f;
//
//    auto P = [&](float x, float y, float z) -> Vector3
//        {
//            return
//            {
//                f.x + x * d,
//                f.jump + y * height,
//                f.z + z
//            };
//        };
//
//    Color c = f.color;
//
//    Vector3 hip = P(0, 0.95f, 0);
//    Vector3 chest = P(0.08f + sway, 1.72f, 0);
//    Vector3 head = P(0.12f + sway, 2.15f, 0);
//
//    // 身体和头
//    Bone(hip, chest, 0.11f, c);
//    DrawSphere(head, 0.22f, c);
//
//    // 发光眼睛
//    DrawSphere(P(0.30f + sway, 2.17f, -0.07f),
//        0.045f, WHITE);
//
//    // 双肩
//    Vector3 shoulderL = P(0.06f, 1.64f, -0.10f);
//    Vector3 shoulderR = P(0.06f, 1.64f, 0.10f);
//
//    // 前手攻击
//    Vector3 elbowL = P(
//        0.30f + f.punch * 0.30f,
//        1.35f + f.punch * 0.25f,
//        -0.14f
//    );
//
//    Vector3 handL = P(
//        0.40f + f.punch * 0.85f,
//        1.20f + f.punch * 0.48f,
//        -0.16f
//    );
//
//    // 后手格挡
//    Vector3 elbowR = P(-0.28f, 1.38f, 0.14f);
//
//    Vector3 handR = P(
//        0.22f + f.guard * 0.18, 1.30f + f.guard * 0.55f, 0.14f);
//
//    Bone(shoulderL, elbowL, 0.075f, c);
//    Bone(elbowL, handL, 0.07f, c);
//
//    Bone(shoulderR, elbowR, 0.075f, c);
//    Bone(elbowR, handR, 0.07f, c);
//
//    DrawSphere(handL, 0.11f, c);
//    DrawSphere(handR, 0.11f, c);
//
//    // 腿部
//    Vector3 kneeL = P(
//        0.12f + f.kick * 0.65f,
//        0.50f + f.kick * 0.20f,
//        -0.12f
//    );
//
//    Vector3 footL = P(
//        0.25f + f.kick * 1.15f,
//        0.06f + f.kick * 0.85f,
//        -0.13f
//    );
//
//    Vector3 kneeR = P(-0.22f - sway, 0.48f, 0.12f);
//    Vector3 footR = P(-0.30f - sway, 0.06f, 0.13f);
//
//    Bone(hip, kneeL, 0.09f, c);
//    Bone(kneeL, footL, 0.085f, c);
//
//    Bone(hip, kneeR, 0.09f, c);
//    Bone(kneeR, footR, 0.085f, c);
//}
//
//// 战斗动作编排
//void UpdateFight(float t, Fighter& a, Fighter& b)
//{
//    a = Fighter{};
//    b = Fighter{};
//
//    a.color = Color{ 40, 140, 255, 255 };
//    b.color = Color{ 255, 65, 80, 255 };
//
//    a.facing = 1;
//    b.facing = -1;
//
//    a.x = -2.3f;
//    b.x = 2.3f;
//
//    a.motion = t * 15;
//    b.motion = t * 15 + PI_F;
//
//    // 0-3秒：两人进入战场
//    if (t < 3)
//    {
//        float p = Smooth(t / 3);
//
//        a.x = -5 + p * 2.7f;
//        b.x = 5 - p * 2.7f;
//    }
//
//    // 3-12秒：高速拳击和踢腿
//    else if (t < 12)
//    {
//        float q = t - 3;
//
//        a.x = -1.15f + sinf(q * 3) * 0.35f;
//        b.x = 1.15f - sinf(q * 3) * 0.35f;
//
//        a.punch = Attack(q, 11);
//        b.punch = Attack(q, 11, PI_F);
//
//        a.kick = Attack(q, 5, 1.2f);
//        b.kick = Attack(q, 5, 4.0f);
//
//        a.guard = b.punch;
//        b.guard = a.punch;
//    }
//
//    // 12-20秒：空中格斗
//    else if (t < 20)
//    {
//        float q = t - 12;
//
//        a.x = -1.1f + sinf(q * 3) * 0.6f;
//        b.x = 1.1f - sinf(q * 3) * 0.6f;
//
//        a.jump = fabsf(sinf(q * 2.4f)) * 1.8f;
//        b.jump = fabsf(sinf(q * 2.4f + 1)) * 1.6f;
//
//        a.kick = Attack(q, 8);
//        b.kick = Attack(q, 8, PI_F);
//
//        a.punch = Attack(q, 12, 1);
//        b.punch = Attack(q, 12, 4);
//    }
//
//    // 20-27秒：反复冲刺交手
//    else if (t < 27)
//    {
//        float q = t - 20;
//
//        a.x = -1.1f + sinf(q * 5) * 1.15f;
//        b.x = 1.1f - sinf(q * 5) * 1.15f;
//
//        a.z = sinf(q * 3) * 0.65f;
//        b.z = -sinf(q * 3) * 0.65f;
//
//        a.punch = Attack(q, 17);
//        b.punch = Attack(q, 17, PI_F);
//
//        a.kick = Attack(q, 9, 1);
//        b.kick = Attack(q, 9, 4);
//    }
//
//    // 27-30秒：蓝色火柴人终结攻击
//    else
//    {
//        float q = t - 27;
//        float strike = Smooth(q / 0.65f);
//        float defeated = Smooth((q - 0.75f) / 1.0f);
//
//        a.x = -1.5f + strike * 1.15f;
//        a.punch = 1.0f - Smooth((q - 0.7f) / 0.4f);
//
//        b.x = 1.0f + defeated * 3.8f;
//        b.fall = defeated;
//        b.guard = 1.0f - defeated;
//    }
//}
//
//// 绘制攻击光效
//void DrawEffects(float t, const Fighter& a, const Fighter& b)
//{
//    if (t < 3)
//        return;
//
//    float power = 0;
//
//    if (t < 27)
//    {
//        power = Attack(t, t < 20 ? 11.0f : 17.0f);
//    }
//    else
//    {
//        power = 1.0f - Smooth((t - 27.45f) / 0.65f);
//    }
//
//    if (power > 0.35f)
//    {
//        Vector3 center = {
//            (a.x + b.x) * 0.5f,
//            1.55f + (a.jump + b.jump) * 0.5f,
//            (a.z + b.z) * 0.5f
//        };
//
//        float radius = 0.18f + power * 0.55f;
//
//        DrawSphere(center, radius,
//            Fade(YELLOW, 0.55f * power));
//
//        DrawSphereWires(center, radius * 1.5f,
//            10, 12, ORANGE);
//
//        // 放射状攻击光线
//        for (int i = 0; i < 12; ++i)
//        {
//            float angle = i * 2 * PI_F / 12;
//
//            Vector3 end = {
//                center.x + cosf(angle) * radius * 2,
//                center.y + sinf(angle) * radius * 2,
//                center.z + sinf(angle * 3) * 0.45f
//            };
//
//            DrawLine3D(center, end, YELLOW);
//        }
//    }
//}
//
//int main()
//{
//    InitWindow(1280, 720, "3D Stickman Battle - 30 Seconds");
//    SetTargetFPS(60);
//
//    Camera3D camera = {};
//    camera.position = { 0, 4.5f, 11 };
//    camera.target = { 0, 1.3f, 0 };
//    camera.up = { 0, 1, 0 };
//    camera.fovy = 50;
//    camera.projection = CAMERA_PERSPECTIVE;
//
//    float elapsed = 0;
//
//    while (!WindowShouldClose())
//    {
//        // P键暂停，R键重播
//        static bool paused = false;
//
//        if (IsKeyPressed(KEY_P))
//            paused = !paused;
//
//        if (IsKeyPressed(KEY_R))
//        {
//            elapsed = 0;
//            paused = false;
//        }
//
//        if (!paused && elapsed < DURATION)
//        {
//            elapsed += GetFrameTime();
//        }
//
//        float t = std::min(elapsed, DURATION);
//
//        Fighter blue, red;
//        UpdateFight(t, blue, red);
//
//        // 镜头在30秒内环绕战场
//        float angle = t * (2.0f * PI_F / 30.0f);
//
//        float radius = 9.5f;
//
//        // 最后3秒推进镜头
//        if (t >= 27)
//        {
//            radius -= Smooth((t - 27) / 3) * 3.0f;
//        }
//
//        camera.position = {
//            cosf(angle) * radius,
//            4.2f + sinf(t * 0.25f) * 0.7f,
//            sinf(angle) * radius
//        };
//
//        camera.target = {
//            (blue.x + red.x) * 0.25f,
//            1.35f,
//            0
//        };
//
//        BeginDrawing();
//
//        ClearBackground(Color{ 12, 16, 30, 255 });
//
//        BeginMode3D(camera);
//
//        // 战斗场地
//        DrawCylinder(
//            { 0, -0.18f, 0 },
//            8.0f, 8.0f, 0.30f, 64,
//            Color{ 28, 36, 57, 255 }
//        );
//
//        DrawCylinderWires(
//            { 0, -0.18f, 0 },
//            8.0f, 8.0f, 0.30f, 64,
//            SKYBLUE
//        );
//
//        DrawGrid(20, 1.0f);
//
//        // 两个3D火柴人
//        DrawFighter(blue);
//        DrawFighter(red);
//
//        // 打击特效
//        DrawEffects(t, blue, red);
//
//        EndMode3D();
//
//        // UI
//        DrawText("3D STICKMAN BATTLE", 30, 25, 30, WHITE);
//
//        DrawText(
//            TextFormat("TIME: %.1f / 30.0", t),
//            30, 65, 22, SKYBLUE
//        );
//
//        if (t < 3)
//            DrawText("ROUND START!", 500, 90, 35, WHITE);
//        else if (t < 12)
//            DrawText("COMBO FIGHT!", 500, 90, 35, ORANGE);
//        else if (t < 20)
//            DrawText("AIR BATTLE!", 500, 90, 35, YELLOW);
//        else if (t < 27)
//            DrawText("HIGH SPEED!", 500, 90, 35, RED);
//        else if (t < 30)
//            DrawText("FINAL STRIKE!", 500, 90, 35, GOLD);
//        else
//            DrawText("BLUE WINS!", 510, 90, 40, SKYBLUE);
//
//        DrawText("P - Pause | R - Replay | ESC - Exit",
//            30, 680, 20, LIGHTGRAY);
//
//        EndDrawing();
//    }
//
//    CloseWindow();
//    return 0;
//}