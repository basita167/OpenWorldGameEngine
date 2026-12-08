/*******************************************************************************************
*
*   createLegoBatman.c
*
*   Implementation of a blocky, brick-figure-style caped character built purely
*   from raylib primitive shapes. Proportions and colors are original (dark
*   suit, cape, utility belt, pointed cowl) rather than a reproduction of any
*   specific licensed character design, so there's nothing to load/import —
*   just drop this file in and go.
*
********************************************************************************************/

#include "createLegoBatman.h"
#include "raymath.h"
#include "rlgl.h"
#include <math.h>


// ---- Tunable proportions (world units) ------------------------------------------------
#define BM_LEG_HEIGHT     0.55f
#define BM_TORSO_HEIGHT   0.55f
#define BM_HEAD_HEIGHT    0.35f
#define BM_BODY_WIDTH     0.55f
#define BM_BODY_DEPTH     0.35f
#define BM_ARM_WIDTH      0.18f
#define BM_LEG_WIDTH      0.22f

#define EAR_BASE_RADIUS(h) ((h) * 0.055f)
#define EAR_LENGTH(h)      ((h) * 1.10f)
#define EAR_FORWARD_TILT_DEG 6.0f
#define EAR_INWARD_TILT_DEG  4.0f

static const Color COL_SUIT   = (Color){ 35, 38, 45, 255 };   // near-black suit
#define COL_SUIT_LIGHT ((Color){ 55, 58, 68, 255 })          // slight highlight for chest
#define COL_BELT       ((Color){ 210, 180, 40, 255 })        // yellow-ish belt
#define COL_SKIN       ((Color){ 235, 200, 165, 255 })       // jaw/chin peeking under cowl
#define COL_CAPE       ((Color){ 20, 22, 28, 255 })          // near-black cape
#define COL_EYES       ((Color){ 245, 245, 255, 255 })       // pale mask eyes

LegoBatman CreateLegoBatman(Vector3 startPosition)
{
    LegoBatman bm = { 0 };
    bm.position    = startPosition;
    bm.yaw         = 0.0f;
    bm.verticalVel = 0.0f;
    bm.height      = BM_LEG_HEIGHT + BM_TORSO_HEIGHT + BM_HEAD_HEIGHT;
    bm.radius      = 0.4f;
    bm.moveSpeed   = 7.0f;
    bm.onGround    = true;
    bm.walkCycle   = 0.0f;
    return bm;
}

void UpdateLegoBatman(LegoBatman *batman, Vector3 moveDir, bool jumpPressed,
                      bool sprintHeld, TerrainHeightFunc getHeight, float deltaTime)
{
    if (batman == NULL || getHeight == NULL) return;

    moveDir.y = 0.0f;
    float moveLen = Vector3Length(moveDir);

    float speed = batman->moveSpeed * (sprintHeld ? 1.8f : 1.0f);

    if (moveLen > 0.0001f)
    {
        moveDir = Vector3Scale(moveDir, 1.0f / moveLen); // normalize
        batman->position.x += moveDir.x * speed * deltaTime;
        batman->position.z += moveDir.z * speed * deltaTime;
        batman->yaw = atan2f(moveDir.x, moveDir.z);
        batman->walkCycle += deltaTime * speed * 1.5f;
    }

    // Snap to terrain with simple gravity/jump, same pattern as the main Player.
    float groundY = getHeight(batman->position.x, batman->position.z);
    batman->onGround = (batman->position.y <= groundY + 0.01f);

    if (batman->onGround && jumpPressed)
    {
        batman->verticalVel = 6.0f;
    }

    batman->verticalVel -= 18.0f * deltaTime; // gravity
    batman->position.y += batman->verticalVel * deltaTime;

    if (batman->position.y < groundY)
    {
        batman->position.y = groundY;
        batman->verticalVel = 0.0f;
    }
}

// Small helper: draws a cube centered at 'center' with given size and color,
// then a slightly darker wireframe edge so the "brick" look reads clearly.
static void DrawBrick(Vector3 center, Vector3 size, Color color)
{
    DrawCube(center, size.x, size.y, size.z, color);
    DrawCubeWires(center, size.x, size.y, size.z, Fade(BLACK, 0.35f));
}

void DrawLegoBatman(const LegoBatman *batman)
{
    if (batman == NULL) return;

    // Simple two-frame leg swing while moving, so it doesn't look like it's gliding.
    float swing = sinf(batman->walkCycle) * 0.35f;

    // Draw the whole figure as one rigid body: translate to the character's
    // position, then rotate everything that follows around the vertical (Y)
    // axis by its facing angle. Because every part below is drawn in LOCAL
    // space (relative to the origin, with +Z = "forward" and +X = "right"),
    // the chest, cape, arms and ears all turn together as a single unit —
    // and since the rotation axis is Y, the ears never tilt off-vertical.
    rlPushMatrix();
        rlTranslatef(batman->position.x, batman->position.y, batman->position.z);
        rlRotatef(batman->yaw * RAD2DEG, 0.0f, 1.0f, 0.0f);

        // ---- Legs ----
        float legY = BM_LEG_HEIGHT * 0.5f;
        Vector3 legL = { -BM_LEG_WIDTH * 0.6f, legY,  swing * 0.15f };
        Vector3 legR = {  BM_LEG_WIDTH * 0.6f, legY, -swing * 0.15f };
        DrawBrick(legL, (Vector3){ BM_LEG_WIDTH, BM_LEG_HEIGHT, BM_LEG_WIDTH }, COL_SUIT);
        DrawBrick(legR, (Vector3){ BM_LEG_WIDTH, BM_LEG_HEIGHT, BM_LEG_WIDTH }, COL_SUIT);

        // ---- Torso ----
        float torsoY = BM_LEG_HEIGHT + BM_TORSO_HEIGHT * 0.5f;
        Vector3 torsoCenter = { 0.0f, torsoY, 0.0f };
        DrawBrick(torsoCenter, (Vector3){ BM_BODY_WIDTH, BM_TORSO_HEIGHT, BM_BODY_DEPTH }, COL_SUIT_LIGHT);

        // Utility belt band across the waist
        Vector3 beltCenter = { 0.0f, BM_LEG_HEIGHT + 0.06f, 0.0f };
        DrawBrick(beltCenter, (Vector3){ BM_BODY_WIDTH + 0.02f, 0.12f, BM_BODY_DEPTH + 0.02f }, COL_BELT);

        // ---- Arms (angled slightly out, alternating with the leg swing) ----
        float armY = torsoY + BM_TORSO_HEIGHT * 0.15f;
        float armOffsetX = (BM_BODY_WIDTH * 0.5f) + (BM_ARM_WIDTH * 0.5f);
        Vector3 armL = { -armOffsetX, armY, -swing * 0.15f };
        Vector3 armR = {  armOffsetX, armY,  swing * 0.15f };
        DrawBrick(armL, (Vector3){ BM_ARM_WIDTH, BM_TORSO_HEIGHT * 0.9f, BM_ARM_WIDTH }, COL_SUIT);
        DrawBrick(armR, (Vector3){ BM_ARM_WIDTH, BM_TORSO_HEIGHT * 0.9f, BM_ARM_WIDTH }, COL_SUIT);

        
        // ---- Head + cowl with pointed ears ----
        float headY = BM_LEG_HEIGHT + BM_TORSO_HEIGHT + BM_HEAD_HEIGHT * 0.5f;
        Vector3 headCenter = { 0.0f, headY, 0.0f };
        DrawBrick(headCenter, (Vector3){ BM_HEAD_HEIGHT, BM_HEAD_HEIGHT, BM_HEAD_HEIGHT }, COL_SUIT);

        // Chin peeking out beneath the cowl (local +Z = forward)
        Vector3 chin = { 0.0f, headY - BM_HEAD_HEIGHT * 0.3f, BM_HEAD_HEIGHT * 0.25f };
        DrawBrick(chin, (Vector3){ BM_HEAD_HEIGHT * 0.55f, BM_HEAD_HEIGHT * 0.3f, BM_HEAD_HEIGHT * 0.4f }, COL_SKIN);

        // Mask eyes on the front face
        Vector3 eyeL = { -BM_HEAD_HEIGHT * 0.18f, headY + BM_HEAD_HEIGHT * 0.08f, BM_HEAD_HEIGHT * 0.5f + 0.01f };
        Vector3 eyeR = {  BM_HEAD_HEIGHT * 0.18f, headY + BM_HEAD_HEIGHT * 0.08f, BM_HEAD_HEIGHT * 0.5f + 0.01f };
        DrawCube(eyeL, 0.07f, 0.05f, 0.02f, COL_EYES);
        DrawCube(eyeR, 0.07f, 0.05f, 0.02f, COL_EYES);

        // Two pointed, cone-shaped ears (smooth cones, tapered to a sharp
        // point, leaning slightly forward and inward like a classic bat
        // cowl). Each is drawn in its own nested transform so the lean is
        // fixed relative to the head — as the whole body yaws, both ears
        // still turn together with it, they just aren't perfectly vertical
        // anymore.
Vector3 earBaseL = {
    -BM_HEAD_HEIGHT * 0.20f,
     headY + BM_HEAD_HEIGHT * 0.47f,
    -BM_HEAD_HEIGHT * 0.14f
};

Vector3 earBaseR = {
     BM_HEAD_HEIGHT * 0.20f,
     headY + BM_HEAD_HEIGHT * 0.47f,
    -BM_HEAD_HEIGHT * 0.14f
};


        rlPushMatrix();
        rlTranslatef(earBaseL.x, earBaseL.y, earBaseL.z);
        DrawCylinder((Vector3){ 0, 0, 0 }, EAR_BASE_RADIUS(BM_HEAD_HEIGHT), 0.0f, EAR_LENGTH(BM_HEAD_HEIGHT), 8, COL_SUIT);
        rlPopMatrix();
		rlPushMatrix();
         rlTranslatef(earBaseR.x, earBaseR.y, earBaseR.z);
         DrawCylinder((Vector3){ 0, 0, 0 }, EAR_BASE_RADIUS(BM_HEAD_HEIGHT), 0.0f, EAR_LENGTH(BM_HEAD_HEIGHT), 8, COL_SUIT);
        rlPopMatrix();

    rlPopMatrix();
}
