#include <math.h>
#include "rlgl.h"
#include "createBlackBot.h"
#include "raymath.h"
#define BB_SCALE        2.6f   // uniform scale-up from astroBot's original ~0.9-unit-tall proportions
#define BB_WALK_SPEED   12.5f
#define BB_RUN_SPEED    20.0f
#define BB_JUMP_FORCE   4.2f
#define BB_GRAVITY      3.0f
#define BB_JUMP_DURATION 0.65f // seconds spent traversing the takeoff->apex->landing arc

// PALETTE -- matte black shell, gunmetal trim, glowing red eyes
static const Color BB_BODY     = (Color){ 18,  32,  72, 255 };   // dark blue shell / thighs / forearms
static const Color BB_SHADE    = (Color){ 10,  18,  45, 255 };   // dark blue pelvis / visor recess / neck
static const Color BB_TRIM     = (Color){ 42,  68, 120, 255 };   // blue accent band, wrist/knee tips
static const Color BB_EYE      = (Color){ 35,  85, 180, 255 };   // glowing dark blue eye
static const Color BB_EYE_CORE = (Color){110, 170, 255, 255 };   // bright blue eye core / antenna tip
/*
static const Color BB_BODY     = (Color){ 16, 16, 19, 255 };   // shell / thighs / forearms
static const Color BB_SHADE    = (Color){  6,  6,  8, 255 };   // pelvis / visor recess / neck
static const Color BB_TRIM     = (Color){ 55, 55, 60, 255 };   // gunmetal accent band, wrist/knee tips
static const Color BB_EYE      = (Color){ 220, 15, 15, 255 };  // glowing red eye
static const Color BB_EYE_CORE = (Color){ 255, 90, 55, 255 };  // hot core of the eye / antenna tip
*/

// Cone tapering to a point `height` below `topCenter`, wide (radius) at the top.
// Mirrors astroBot.js's conePart() + rotation.x = PI (thigh/forearm taper).
static void DrawTaperedLimb(Vector3 topCenter, float radius, float height, Color color)
{
    Vector3 base = { topCenter.x, topCenter.y - height, topCenter.z };
    DrawCylinder(base, radius, 0.0f, height, 12, color);
}

// Constant-radius cylinder centered on `center` (matches Three.js's centered CylinderGeometry).
static void DrawCylCentered(Vector3 center, float radius, float height, Color color)
{
    Vector3 base = { center.x, center.y - height * 0.5f, center.z };
    DrawCylinder(base, radius, radius, height, 12, color);
}

// Flat disc facing +Z, used for the palm/boot thruster glow.
static void DrawDisc(Vector3 center, float radius, Color color)
{
    rlPushMatrix();
        rlTranslatef(center.x, center.y, center.z);
        rlRotatef(90.0f, 1.0f, 0.0f, 0.0f);
        DrawCylinder((Vector3){ 0, -0.002f, 0 }, radius, radius, 0.004f, 16, color);
    rlPopMatrix();
}

// Rounded blob (ellipsoid) -- mirrors astroBot.js's rockPart() used for pelvis/torso/head.
static void DrawRockPart(Vector3 localPos, float sx, float sy, float sz, Color color)
{
    rlPushMatrix();
        rlTranslatef(localPos.x, localPos.y, localPos.z);
        rlScalef(sx, sy, sz);
        DrawSphere((Vector3){ 0, 0, 0 }, 1.0f, color);
    rlPopMatrix();
}

// Box -- mirrors astroBot.js's boxPart().
static void DrawBoxPart(Vector3 localPos, float sx, float sy, float sz, Color color)
{
    DrawCube(localPos, sx, sy, sz, color);
}

static Color EyeGlowColor(float glow, Color base)
{
    float g = Clamp(glow, 0.0f, 1.0f);
    Color c;
    c.r = (unsigned char)Lerp((float)base.r * 0.6f, (float)base.r, g);
    c.g = (unsigned char)Lerp((float)base.g * 0.6f, (float)base.g, g);
    c.b = (unsigned char)Lerp((float)base.b * 0.6f, (float)base.b, g);
    c.a = 255;
    return c;
}

// ============================================================
// LIFECYCLE
// ============================================================

BlackBot CreateBlackBot(Vector3 startPos)
{
    BlackBot bot = { 0 };
    bot.position = startPos;
    bot.yaw      = 0.0f;
    bot.height   = 0.95f * BB_SCALE; // approx crown height above the feet, for camera targeting
    bot.velocity = (Vector3){ 0, 0, 0 };
    bot.grounded = true;
    bot.animTime = 0.0f;
    bot.state    = BLACKBOT_IDLE;
    bot.jumpPhase = 0.0f;
    bot.eyeGlow  = 1.0f;
    return bot;
}

// ============================================================
// ANIMATION -- direct ports of astroBot.js's exported pose functions
// ============================================================

void WalkBlackBot(BlackBot *bot, float time, float delta, float speed, float swing)
{
	speed=9.5f;
    if (!bot) return;
    (void)delta;

    float phase    = time * speed;
    float legSwing = sinf(phase) * swing;

    bot->hipL = legSwing;
    bot->hipR = -legSwing;

    bot->shoulderL = -legSwing * 0.68f;
    bot->shoulderR =  legSwing * 0.68f;

    bot->kneeL = fmaxf(0.0f, sinf(phase + PI / 2.0f)) * 0.82f;
    bot->kneeR = fmaxf(0.0f, sinf(phase - PI / 2.0f)) * 0.82f;

    bot->elbowL = fmaxf(0.0f, -sinf(phase)) * 0.28f;
    bot->elbowR = fmaxf(0.0f,  sinf(phase)) * 0.28f;

    bot->antenna = sinf(phase) * 0.12f;
}

void RunBlackBot(BlackBot *bot, float time, float delta)
{
    if (!bot) return;
    (void)delta;

    float phase    = time * 9.0f;
    float legSwing = sinf(phase) * 0.85f;

    bot->hipL = legSwing;
    bot->hipR = -legSwing;

    bot->shoulderL = -legSwing * 0.75f;
    bot->shoulderR =  legSwing * 0.75f;

    bot->kneeL = fmaxf(0.0f, sinf(phase + PI / 2.0f)) * 1.15f;
    bot->kneeR = fmaxf(0.0f, sinf(phase - PI / 2.0f)) * 1.15f;

    bot->elbowL = -0.45f + fmaxf(0.0f,  sinf(phase)) * 0.25f;
    bot->elbowR = -0.45f + fmaxf(0.0f, -sinf(phase)) * 0.25f;

    bot->antenna = sinf(phase * 2.0f) * 0.25f;
}

void JumpBlackBotPose(BlackBot *bot, float jumpPhase)
{
    if (!bot) return;
    jumpPhase = Clamp(jumpPhase, 0.0f, 1.0f);

    // 0 = takeoff, 0.5 = apex, 1 = landing
    if (jumpPhase < 0.25f)
    {
        float t = jumpPhase / 0.25f;
        bot->hipL  = Lerp(0.0f, -0.65f, t);
        bot->hipR  = Lerp(0.0f, -0.65f, t);
        bot->kneeL = Lerp(0.0f,  0.9f,  t);
        bot->kneeR = Lerp(0.0f,  0.9f,  t);
    }
    else if (jumpPhase < 0.75f)
    {
        bot->hipL  = -0.25f;
        bot->hipR  = -0.25f;
        bot->kneeL =  0.35f;
        bot->kneeR =  0.35f;
    }
    else
    {
        float t = (jumpPhase - 0.75f) / 0.25f;
        bot->hipL  = Lerp(-0.25f, 0.0f, t);
        bot->hipR  = Lerp(-0.25f, 0.0f, t);
        bot->kneeL = Lerp(0.35f, 0.8f, 1.0f - t);
        bot->kneeR = Lerp(0.35f, 0.8f, 1.0f - t);
    }

    // Arms brace for thruster landing/takeoff
    bot->shoulderL = -1.0f;
    bot->shoulderR = -1.0f;
    bot->elbowL    = -0.25f;
    bot->elbowR    = -0.25f;

    if (jumpPhase < 0.25f)      bot->antenna = -0.3f;
    else if (jumpPhase < 0.75f) bot->antenna =  0.05f;
    else                        bot->antenna =  0.4f;
}

void PoseBlackBotFlying(BlackBot *bot, float amount)
{
    if (!bot) return;
    amount = Clamp(amount, 0.0f, 1.0f);

    bot->hipL  = -0.35f * amount;
    bot->hipR  = -0.35f * amount;
    bot->kneeL =  0.12f * amount;
    bot->kneeR =  0.12f * amount;

    bot->shoulderL = -1.05f * amount;
    bot->shoulderR = -1.05f * amount;
    bot->elbowL    = -0.18f * amount;
    bot->elbowR    = -0.18f * amount;

    bot->antenna = -0.5f * amount;
}

void ResetBlackBotPose(BlackBot *bot, float delta)
{
    if (!bot) return;
    float ease = fminf(1.0f, delta * 10.0f);

    bot->hipL      += (0.0f - bot->hipL)      * ease;
    bot->hipR      += (0.0f - bot->hipR)      * ease;
    bot->kneeL     += (0.0f - bot->kneeL)     * ease;
    bot->kneeR     += (0.0f - bot->kneeR)     * ease;
    bot->shoulderL += (0.0f - bot->shoulderL) * ease;
    bot->shoulderR += (0.0f - bot->shoulderR) * ease;
    bot->elbowL    += (0.0f - bot->elbowL)    * ease;
    bot->elbowR    += (0.0f - bot->elbowR)    * ease;
    bot->antenna   += (0.0f - bot->antenna)   * ease;
}

// ============================================================
// UPDATE -- movement/physics + picks which pose function drives the frame
// ============================================================

void UpdateBlackBot(BlackBot *bot, Vector3 moveDir, bool jumpPressed, bool sprintDown,
                     float (*terrainHeightFunc)(float, float), float dt)
{
    if (!bot) return;

    float len = Vector3Length(moveDir);
    bool  isMoving = (len > 0.0001f);
    Vector3 dir = isMoving ? Vector3Scale(moveDir, 1.0f / len) : (Vector3){ 0, 0, 0 };

    float moveSpeed = sprintDown ? BB_RUN_SPEED : BB_WALK_SPEED;

    if (isMoving) bot->yaw = atan2f(dir.x, dir.z);

    bot->position.x += dir.x * moveSpeed * dt;
    bot->position.z += dir.z * moveSpeed * dt;

if (flying)
{
    // Flying pose
    PoseBlackBotFlying(bot, 1.0f);

    // Up
    if (IsKeyDown(KEY_SPACE))
        bot->position.y += 8.0f * dt;

    // Down
    if (IsKeyDown(KEY_LEFT_CONTROL))
        bot->position.y -= 8.0f * dt;

    bot->state = BLACKBOT_FLY;
    bot->grounded = false;
    bot->velocity.y = 0.0f;
	
    return;    // Skip jump/gravity while flying
}



    // Jump trigger
    if (jumpPressed && bot->grounded)
    {
        bot->velocity.y = BB_JUMP_FORCE;
        bot->grounded   = false;
        bot->jumpPhase  = 0.0f;
    }

    // Vertical physics against the supplied terrain height function
    float groundY = terrainHeightFunc ? terrainHeightFunc(bot->position.x, bot->position.z) : 0.0f;

    if (!bot->grounded)
    {
        bot->velocity.y -= BB_GRAVITY * dt;
        bot->position.y += bot->velocity.y * dt;

        if (bot->position.y <= groundY)
        {
            bot->position.y = groundY;
            bot->velocity.y = 0.0f;
            bot->grounded   = true;
        }
    }
    else
    {
        bot->position.y = groundY;
    }

    // Drive the pose from whichever animation applies this frame
    if (!bot->grounded)
    {
        bot->jumpPhase += dt / BB_JUMP_DURATION;
        if (bot->jumpPhase > 1.0f) bot->jumpPhase = 1.0f;
        bot->state = BLACKBOT_JUMP;
        JumpBlackBotPose(bot, bot->jumpPhase);
    }
    else if (isMoving)
    {
        bot->animTime += dt;
        if (sprintDown)
        {
            bot->state = BLACKBOT_RUN;
            RunBlackBot(bot, bot->animTime, dt);
        }
        else
        {
            bot->state = BLACKBOT_WALK;
            WalkBlackBot(bot, bot->animTime, dt, 3.5f, 0.48f);
        }
    }
    else
    {
        bot->state = BLACKBOT_IDLE;
        ResetBlackBotPose(bot, dt);
    }

    // Eyes idle-pulse regardless of state, flare a bit harder mid-jump
    float pulse = 0.75f + 0.25f * sinf(bot->animTime * 4.0f);
    bot->eyeGlow = (bot->state == BLACKBOT_JUMP) ? 1.0f : pulse;
}

// ============================================================
// DRAW
// ============================================================

void DrawBlackBot(BlackBot *bot)
{
    if (!bot) return;
    const float s = BB_SCALE;
    const Color eye     = EyeGlowColor(bot->eyeGlow, BB_EYE);
    const Color eyeCore = EyeGlowColor(bot->eyeGlow, BB_EYE_CORE);

    rlPushMatrix();
        rlTranslatef(bot->position.x, bot->position.y, bot->position.z);
        rlRotatef(bot->yaw * RAD2DEG, 0.0f, 1.0f, 0.0f);

        // ---- LEGS (short, stubby, conical thigh tapering to a knee tip) ----
        for (int i = 0; i < 2; i++)
        {
            float side    = (i == 0) ? -1.0f : 1.0f;
            float hipRot  = (i == 0) ? bot->hipL  : bot->hipR;
            float kneeRot = (i == 0) ? bot->kneeL : bot->kneeR;

            rlPushMatrix();
                rlTranslatef(side * 0.10f * s, 0.335f * s, 0.0f);
                rlRotatef(hipRot * RAD2DEG, 1.0f, 0.0f, 0.0f);

                // Thigh -- wide at the hip, tapering down (black)
                DrawTaperedLimb((Vector3){ 0, 0, 0 }, 0.07f * s, 0.2f * s, BB_BODY);

                // Knee joint -- lower leg continues the taper (gunmetal trim tip)
                rlPushMatrix();
                    rlTranslatef(0.0f, -0.14f * s, 0.0f);
                    rlRotatef(kneeRot * RAD2DEG, 1.0f, 0.0f, 0.0f);
                    DrawTaperedLimb((Vector3){ 0, 0, 0 }, 0.045f * s, 0.20f * s, BB_TRIM);
                rlPopMatrix();
            rlPopMatrix();
        }

        // ---- PELVIS ----
        DrawRockPart((Vector3){ 0, 0.335f * s, 0 }, 0.115f * s, 0.08f * s, 0.07f * s, BB_SHADE);

        // ---- HIP TRIM BAND ----
        DrawBoxPart((Vector3){ 0, 0.375f * s, 0.012f * s }, 0.125f * s, 0.022f * s, 0.10f * s, BB_TRIM);

        // ---- TORSO ----
        DrawRockPart((Vector3){ 0, 0.535f * s, 0 }, 0.145f * s, 0.16f * s, 0.1f * s, BB_BODY);

        // ---- CHEST ACCENT (off-center trim patch) ----
        rlPushMatrix();
            rlTranslatef(0.0f, 0.545f * s, 0.08f * s);
            rlRotatef(-0.3f * RAD2DEG, 1.0f, 0.0f, 0.0f);
            DrawRockPart((Vector3){ 0, 0, 0 }, 0.1f * s, 0.10f * s, 0.02f * s, BB_TRIM);
        rlPopMatrix();

        // ---- ARMS (short, tapered forearm, cylindrical fist, red thruster) ----
        for (int i = 0; i < 2; i++)
        {
            float side       = (i == 0) ? -1.0f : 1.0f;
            float shoulderRot = (i == 0) ? bot->shoulderL : bot->shoulderR;
            float elbowRot    = (i == 0) ? bot->elbowL    : bot->elbowR;

            rlPushMatrix();
                rlTranslatef(side * 0.185f * s, 0.615f * s, 0.0f);
                rlRotatef(shoulderRot * RAD2DEG, 1.0f, 0.0f, 0.0f);

                // Shoulder cap
                DrawCylCentered((Vector3){ 0, -0.002f * s, 0 }, 0.035f * s, 0.052f * s, BB_BODY);

                rlPushMatrix();
                    rlTranslatef(0.0f, -0.155f * s, 0.0f);
                    rlRotatef(elbowRot * RAD2DEG, 1.0f, 0.0f, 0.0f);

                    // Forearm
                    DrawCylCentered((Vector3){ 0, 0, 0 }, 0.034f * s, 0.22f * s, BB_BODY);
                    // Wrist tip taper (trim)
                    DrawTaperedLimb((Vector3){ 0, 0, 0 }, 0.04f * s, 0.15f * s, BB_TRIM);
                    // Fist
                    DrawCylCentered((Vector3){ 0, -0.12f * s, 0 }, 0.05f * s, 0.095f * s, BB_BODY);

                    // Palm thruster -- glowing red disc, brightens with eyeGlow
                    DrawDisc((Vector3){ 0, -0.001f * s, 0.001f * s }, 0.03f * s, eyeCore);
                rlPopMatrix();
            rlPopMatrix();
        }

        // ---- SHOULDER FIN (single trim stabilizer fin) ----
        rlPushMatrix();
            rlTranslatef(0.175f * s, 0.585f * s, -0.035f * s);
            rlRotatef(-0.35f * RAD2DEG, 0.0f, 0.0f, 1.0f);
            rlRotatef(0.25f * RAD2DEG, 1.0f, 0.0f, 0.0f);
            DrawBoxPart((Vector3){ 0, 0, 0 }, 0.012f * s, 0.075f * s, 0.065f * s, BB_TRIM);
        rlPopMatrix();

        // ---- NECK ----
        DrawCylCentered((Vector3){ 0, 0.65f * s, 0 }, 0.045f * s, 0.025f * s, BB_SHADE);

        // ---- HEAD (large round dome) ----
        DrawRockPart((Vector3){ 0, 0.79f * s, 0 }, 0.145f * s, 0.145f * s, 0.145f * s, BB_BODY);

        // ---- VISOR RECESS ----
        DrawRockPart((Vector3){ 0, 0.785f * s, 0.105f * s }, 0.115f * s, 0.075f * s, 0.05f * s, BB_SHADE);

        // ---- VISOR TRIM RING ----
        rlPushMatrix();
            rlTranslatef(0.0f, 0.785f * s, 0.125f * s);
            rlRotatef(90.0f, 1.0f, 0.0f, 0.0f);
            DrawCylinder((Vector3){ 0, -0.004f * s, 0 }, 0.10f * s, 0.10f * s, 0.008f * s, 16, BB_TRIM);
        rlPopMatrix();

        // ---- EYES (glowing red, close-set) ----
        for (int i = 0; i < 2; i++)
        {
            float side = (i == 0) ? -1.0f : 1.0f;
            DrawBoxPart((Vector3){ side * 0.04f * s, 0.785f * s, 0.15f * s },
                        0.028f * s, 0.045f * s, 0.012f * s, eye);
            DrawBoxPart((Vector3){ side * 0.04f * s, 0.782f * s, 0.153f * s },
                        0.014f * s, 0.026f * s, 0.014f * s, eyeCore);
        }

        // ---- ANTENNA (thin stalk + glowing red tip) ----
        rlPushMatrix();
            rlTranslatef(-0.045f * s, 0.885f * s, 0.01f * s);
            rlRotatef(bot->antenna * RAD2DEG, 0.0f, 0.0f, 1.0f);

            rlPushMatrix();
                rlRotatef(0.15f * RAD2DEG, 0.0f, 0.0f, 1.0f);
                DrawCylCentered((Vector3){ 0, 0.07f * s, 0 }, 0.008f * s, 0.075f * s, BB_SHADE);
            rlPopMatrix();

            DrawRockPart((Vector3){ -0.022f * s, 0.14f * s, 0 }, 0.02f * s, 0.02f * s, 0.02f * s, eyeCore);
        rlPopMatrix();

    rlPopMatrix();
}
