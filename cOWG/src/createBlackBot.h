#ifndef CREATE_BLACK_BOT_H
#define CREATE_BLACK_BOT_H

#include "raylib.h"

// ============================================================
// BLACKBOT
//
// A raylib/C port of astroBot.js, restyled: matte black shell,
// glowing red eyes, same stubby conical thighs / tapered forearm
// limbs and the same joint hierarchy (hip -> knee, shoulder -> elbow).
// Drop-in usable next to LegoBatman in gameMain.c:
//   BlackBot bot = CreateBlackBot(pos);
//   UpdateBlackBot(&bot, moveDir, IsKeyPressed(KEY_SPACE), IsKeyDown(KEY_LEFT_SHIFT),
//                  GetTerrainHeightAt, dt);
//   DrawBlackBot(&bot);
// ============================================================
bool flying=false ;
typedef enum {
    BLACKBOT_IDLE = 0,
    BLACKBOT_WALK,
    BLACKBOT_RUN,
    BLACKBOT_JUMP,
     BLACKBOT_FLY
} BlackBotAnimState;

typedef struct {
    // Root transform
    Vector3 position;
    float   yaw;      // facing angle, radians
    float   height;   // approx standing height (used for camera target, like batman.height)

    // Physics
    Vector3 velocity;
    bool    grounded;

    // Animation clock / state
    float   animTime;
    BlackBotAnimState state;
    float   jumpPhase;   // 0..1 progress through the jump arc

    // Joint rotations (radians) -- mirrors astroBot.js's userData.parts pose
    float hipL, hipR;
    float kneeL, kneeR;
    float shoulderL, shoulderR;
    float elbowL, elbowR;
    float antenna;

    // Palm-thruster / eye glow pulse, 0..1
    float eyeGlow;
} BlackBot;

// ---- Lifecycle (matches the CreateLegoBatman / UpdateLegoBatman / DrawLegoBatman shape) ----
BlackBot CreateBlackBot(Vector3 startPos);
void UpdateBlackBot(BlackBot *bot, Vector3 moveDir, bool jumpPressed, bool sprintDown,
                     float (*terrainHeightFunc)(float, float), float dt);
void DrawBlackBot(BlackBot *bot);

// ---- Direct pose functions -- 1:1 ports of astroBot.js's exported animation functions.
// Call these yourself if you want to drive the pose manually instead of via UpdateBlackBot.
void WalkBlackBot(BlackBot *bot, float time, float delta, float speed, float swing);
void RunBlackBot(BlackBot *bot, float time, float delta);
void JumpBlackBotPose(BlackBot *bot, float jumpPhase);
void PoseBlackBotFlying(BlackBot *bot, float amount);
void ResetBlackBotPose(BlackBot *bot, float delta);

#endif // CREATE_BLACK_BOT_H
