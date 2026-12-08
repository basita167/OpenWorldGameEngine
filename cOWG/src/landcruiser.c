/*#include "landcruiser.h"
#include "raymath.h" // for PI, DEG2RAD, RAD2DEG
#include "rlgl.h"
#include <math.h>

// ---------------------------------------------------------------------
// Materials (equivalent of chromeMat/blackMat/headlightMat/taillightMat/
// pillarMat imported from mat.js). Kept as plain Colors since raylib
// draws flat-shaded primitives here instead of PBR materials.
// ---------------------------------------------------------------------
static const Color CHROME_COLOR     = (Color){ 200, 200, 205, 255 };
static const Color BLACK_COLOR      = (Color){ 25, 25, 25, 255 };
static const Color HEADLIGHT_COLOR  = (Color){ 245, 245, 220, 255 };
static const Color TAILLIGHT_COLOR  = (Color){ 180, 30, 30, 255 };
static const Color PILLAR_COLOR     = (Color){ 60, 60, 60, 255 };
static const Color GLASS_COLOR      = (Color){ 43, 50, 56, 160 }; // semi-transparent, like glassMat

LandCruiser CreateLandCruiser(Vector3 position, float rotationY, float scale, Color bodyColor)
{
    LandCruiser car = { 0 };
    car.position    = position;
    car.rotationY   = rotationY;
    car.scale       = scale;
    car.bodyColor   = bodyColor;
    car.wheelRadius = 0.55f;   // matches group.userData.wheelRadius
    car.wheelSpin   = 0.0f;
    car.isVehicle   = true;    // matches group.userData.isVehicle
    car.type        = "landcruiser"; // matches group.userData.type
    return car;
}

void UpdateLandCruiser(LandCruiser *car, float distanceDelta)
{
    if (car->wheelRadius > 0.0f)
    {
        car->wheelSpin += distanceDelta / car->wheelRadius;
    }
}

// ---------------------------------------------------------------------
// helper: box(mat, w, h, d) equivalent -- draws a cube of size (w,h,d)
// centered at (px,py,pz) in the current (already pushed) local matrix.
// ---------------------------------------------------------------------
static void box(float px, float py, float pz, float w, float h, float d, Color color)
{
    DrawCube((Vector3){ px, py, pz }, w, h, d, color);
}

// A box rotated about the X axis, used for the windshield / rear glass
// (which use rotation.x in the JS version).
static void boxRotX(float px, float py, float pz, float w, float h, float d, float rotXRad, Color color)
{
    rlPushMatrix();
        rlTranslatef(px, py, pz);
        rlRotatef(rotXRad * RAD2DEG, 1.0f, 0.0f, 0.0f);
        DrawCube((Vector3){ 0, 0, 0 }, w, h, d, color);
    rlPopMatrix();
}

// A box rotated about the Y axis, used for the mirrors (rotation.y = PI/2).
static void boxRotY(float px, float py, float pz, float w, float h, float d, float rotYRad, Color color)
{
    rlPushMatrix();
        rlTranslatef(px, py, pz);
        rlRotatef(rotYRad * RAD2DEG, 0.0f, 1.0f, 0.0f);
        DrawCube((Vector3){ 0, 0, 0 }, w, h, d, color);
    rlPopMatrix();
}

// ---------------------------------------------------------------------
// createWheelAssembly() equivalent -- tire + rim + hub, axle along X
// (matches wheelXX.rotation.z = PI/2 in the JS, which lays the cylinder
// on its side across the car's width).
// ---------------------------------------------------------------------
static void drawWheelAssembly(Vector3 center, float radius, float scaleMul, float spinRad)
{
    float r = radius * scaleMul;
    float tireWidth = 0.34f * scaleMul;
    float rimWidth  = 0.20f * scaleMul;
    float hubWidth  = 0.36f * scaleMul; // matches hub scale.y = 0.43 (axle length) in JS

    rlPushMatrix();
        rlTranslatef(center.x, center.y, center.z);
        rlRotatef(spinRad * RAD2DEG, 1.0f, 0.0f, 0.0f); // wheel spin about its own axle

        Vector3 start = { -tireWidth * 0.5f, 0, 0 };
        Vector3 end   = {  tireWidth * 0.5f, 0, 0 };
        DrawCylinderEx(start, end, r, r, 18, BLACK_COLOR);           // tire
        DrawCylinderWiresEx(start, end, r, r, 18, PILLAR_COLOR);

        Vector3 rimStart = { -rimWidth * 0.5f, 0, 0 };
        Vector3 rimEnd   = {  rimWidth * 0.5f, 0, 0 };
        DrawCylinderEx(rimStart, rimEnd, r * 0.55f, r * 0.55f, 14, CHROME_COLOR); // rim

        Vector3 hubStart = { -hubWidth * 0.5f, 0, 0 };
        Vector3 hubEnd   = {  hubWidth * 0.5f, 0, 0 };
        DrawCylinderEx(hubStart, hubEnd, r * 0.08f, r * 0.08f, 10, CHROME_COLOR); // hub
    rlPopMatrix();
}

// A slim strut/connector, equivalent of the shock absorber / tire
// connector meshes built from pillarGeom / rvTireGeom in the JS file.
static void strut(float px, float py, float pz, float length, float radius, Color color)
{
    Vector3 start = { px, py - length * 0.5f, pz };
    Vector3 end   = { px, py + length * 0.5f, pz };
    DrawCylinderEx(start, end, radius, radius, 8, color);
}

void DrawLandCruiser(const LandCruiser *car)
{
    rlPushMatrix();
        rlTranslatef(car->position.x, car->position.y, car->position.z);
        rlRotatef(car->rotationY * RAD2DEG, 0.0f, 1.0f, 0.0f);
        rlScalef(car->scale, car->scale, car->scale);

        const float chassisY = 0.72f; // ground clearance to underside of body

        // ---------------- LOWER BODY / CHASSIS TUB ----------------
        box(0, chassisY + 0.32f, 0, 2.0f, 0.65f, 4.6f, PILLAR_COLOR);

        // Roof
        box(0, chassisY + 1.66f, -0.6f, 2.0f, 0.12f, 3.0f, car->bodyColor);

        // Hood (+Z is "front")
        box(0, chassisY + 0.67f, 1.7f, 1.5f, 0.15f, 1.2f, car->bodyColor);

        // Front grille
        box(0, chassisY + 0.46f, 2.28f, 1.6f, 0.32f, 0.08f, BLACK_COLOR);

        // Front bumper
        box(0, chassisY + 0.12f, 2.4f, 2.08f, 0.28f, 0.17f, BLACK_COLOR);

        // Rear bumper
        box(0, chassisY + 0.12f, -2.38f, 2.08f, 0.28f, 0.3f, BLACK_COLOR);

        // Wheel-arch flares
        box(0, chassisY + 0.2f, 1.4f, 2.12f, 0.36f, 0.9f, BLACK_COLOR);
        box(0, chassisY + 0.2f, -1.4f, 2.12f, 0.36f, 0.9f, BLACK_COLOR);

        // Rocker panel / side steps
        box(-1.02f, chassisY, 0, 0.14f, 0.1f, 5.0f, BLACK_COLOR);
        box( 1.02f, chassisY, 0, 0.14f, 0.1f, 5.0f, BLACK_COLOR);

        // ---------------- WINDOWS ----------------
        boxRotX(0, chassisY + 1.15f, 1.0f,  1.9f, 0.9f, 0.05f, -0.18f, GLASS_COLOR); // windshield
        boxRotX(0, chassisY + 1.12f, -2.15f, 1.8f, 0.9f, 0.05f,  0.10f, GLASS_COLOR); // rear glass
        box(-0.97f, chassisY + 1.13f, -0.6f, 0.04f, 0.9f, 3.1f, GLASS_COLOR); // side L
        box( 0.97f, chassisY + 1.13f, -0.6f, 0.04f, 0.9f, 3.1f, GLASS_COLOR); // side R

        // Door seam lines
        {
            float sxs[2] = { -1.02f, 1.02f };
            float szs[2] = { 0.6f, -0.7f };
            for (int i = 0; i < 2; i++)
                for (int j = 0; j < 2; j++)
                    box(sxs[i], chassisY + 1.0f, szs[j] - 0.7f, 0.02f, 1.2f, 0.02f, PILLAR_COLOR);
        }

        // ---------------- MIRRORS ----------------
        boxRotY(-1.10f, chassisY + 0.9f, 1.0f, 0.05f, 0.18f, 0.26f, PI / 2.0f, BLACK_COLOR);
        boxRotY( 1.10f, chassisY + 0.9f, 1.0f, 0.05f, 0.18f, 0.26f, PI / 2.0f, BLACK_COLOR);

        // ---------------- HEADLIGHTS / TAILLIGHTS ----------------
        {
            float sxs[2] = { -0.64f, 0.64f };
            for (int i = 0; i < 2; i++)
            {
                Vector3 c = { sxs[i], chassisY + 0.52f, 2.33f };
                Vector3 s = { c.x, c.y, c.z - 0.05f };
                Vector3 e = { c.x, c.y, c.z + 0.05f };
                DrawCylinderEx(s, e, 0.14f, 0.14f, 14, HEADLIGHT_COLOR);
            }
        }
        {
            float sxs[2] = { -0.98f, 0.98f };
            for (int i = 0; i < 2; i++)
                box(sxs[i], chassisY + 0.5f, -2.3f, 0.12f, 0.5f, 0.06f, TAILLIGHT_COLOR);
        }

        // ---------------- ROOF RACK ----------------
        box(-0.72f, chassisY + 1.72f, -0.2f, 0.05f, 0.05f, 3.0f, BLACK_COLOR); // rail L
        box( 0.72f, chassisY + 1.72f, -0.2f, 0.05f, 0.05f, 3.0f, BLACK_COLOR); // rail R
        {
            float szs[3] = { 0.85f, -0.05f, -0.95f };
            for (int i = 0; i < 3; i++)
                box(0, chassisY + 1.72f, szs[i], 1.5f, 0.04f, 0.04f, BLACK_COLOR);
        }

        // ---------------- REAR SPARE TIRE ----------------
        drawWheelAssembly((Vector3){ 0, chassisY + 0.65f, -2.5f }, car->wheelRadius, 0.9f, 0.0f);
        box(0, chassisY + 0.65f, -2.38f, 0.5f, 0.5f, 0.08f, BLACK_COLOR); // spare bracket

        // ---------------- ROAD WHEELS (4x), spinning with wheelSpin ----------------
        drawWheelAssembly((Vector3){ -1.05f, 0.05f,  1.4f }, car->wheelRadius, 1.0f, car->wheelSpin);
        drawWheelAssembly((Vector3){  1.05f, 0.05f,  1.4f }, car->wheelRadius, 1.0f, car->wheelSpin);
        drawWheelAssembly((Vector3){ -1.05f, 0.05f, -1.4f }, car->wheelRadius, 1.0f, car->wheelSpin);
        drawWheelAssembly((Vector3){  1.05f, 0.05f, -1.4f }, car->wheelRadius, 1.0f, car->wheelSpin);

        // ---------------- Shock struts (front & rear, L & R) ----------------
        strut( 0.55f, 0.45f,  1.0f, 0.9f, 0.05f, PILLAR_COLOR);
        strut(-0.55f, 0.45f,  1.0f, 0.9f, 0.05f, PILLAR_COLOR);
        strut( 0.55f, 0.45f, -1.2f, 0.9f, 0.05f, PILLAR_COLOR);
        strut(-0.55f, 0.45f, -1.2f, 0.9f, 0.05f, PILLAR_COLOR);

        // ---------------- Wheel connector frames ----------------
        {
            Vector3 s = { -0.2f, 0.1f, 1.4f };
            Vector3 e = {  0.2f, 0.1f, 1.4f };
            DrawCylinderEx(s, e, 0.2f, 0.2f, 8, BLACK_COLOR);
        }
        {
            Vector3 s = { -0.2f, 0.1f, -1.4f };
            Vector3 e = {  0.2f, 0.1f, -1.4f };
            DrawCylinderEx(s, e, 0.2f, 0.2f, 8, BLACK_COLOR);
        }

    rlPopMatrix();
}

void UnloadLandCruiser(void)
{
    // Nothing is loaded on the heap (no textures/models allocated), kept
    // for API symmetry with the other Unload*() calls in gameMain.c.
}
*/



#include "landcruiser.h"
#include "raymath.h" // for PI, DEG2RAD, RAD2DEG
#include "rlgl.h"
#include <math.h>

// ---------------------------------------------------------------------
// Materials (equivalent of chromeMat/blackMat/headlightMat/taillightMat/
// pillarMat imported from mat.js). Kept as plain Colors since raylib
// draws flat-shaded primitives here instead of PBR materials.
// ---------------------------------------------------------------------
static const Color CHROME_COLOR     = (Color){ 200, 200, 205, 255 };
static const Color BLACK_COLOR      = (Color){ 25, 25, 25, 255 };
static const Color HEADLIGHT_COLOR  = (Color){ 245, 245, 220, 255 };
static const Color TAILLIGHT_COLOR  = (Color){ 180, 30, 30, 255 };
static const Color PILLAR_COLOR     = (Color){ 60, 60, 60, 255 };
static const Color GLASS_COLOR      = (Color){ 43, 50, 56, 160 }; // semi-transparent, like glassMat

LandCruiser CreateLandCruiser(Vector3 position, float rotationY, float scale, Color bodyColor)
{
    LandCruiser car = { 0 };
    car.position    = position;
    car.rotationY   = rotationY;
    car.scale       = scale;
    car.bodyColor   = bodyColor;
    car.wheelRadius = 0.55f;   // matches group.userData.wheelRadius
    car.wheelSpin   = 0.0f;
    car.isVehicle   = true;    // matches group.userData.isVehicle
    car.type        = "landcruiser"; // matches group.userData.type
    return car;
}

void UpdateLandCruiser(LandCruiser *car, float distanceDelta)
{
    if (car->wheelRadius > 0.0f)
    {
        car->wheelSpin += distanceDelta / car->wheelRadius;
    }
}

// ---------------------------------------------------------------------
// helper: box(mat, w, h, d) equivalent -- draws a cube of size (w,h,d)
// centered at (px,py,pz) in the current (already pushed) local matrix.
// ---------------------------------------------------------------------
static void box(float px, float py, float pz, float w, float h, float d, Color color)
{
    DrawCube((Vector3){ px, py, pz }, w, h, d, color);
}

// A box rotated about the X axis, used for the windshield / rear glass
// (which use rotation.x in the JS version).
static void boxRotX(float px, float py, float pz, float w, float h, float d, float rotXRad, Color color)
{
    rlPushMatrix();
        rlTranslatef(px, py, pz);
        rlRotatef(rotXRad * RAD2DEG, 1.0f, 0.0f, 0.0f);
        DrawCube((Vector3){ 0, 0, 0 }, w, h, d, color);
    rlPopMatrix();
}

// A box rotated about the Y axis, used for the mirrors (rotation.y = PI/2).
static void boxRotY(float px, float py, float pz, float w, float h, float d, float rotYRad, Color color)
{
    rlPushMatrix();
        rlTranslatef(px, py, pz);
        rlRotatef(rotYRad * RAD2DEG, 0.0f, 1.0f, 0.0f);
        DrawCube((Vector3){ 0, 0, 0 }, w, h, d, color);
    rlPopMatrix();
}

// ---------------------------------------------------------------------
// createWheelAssembly() equivalent -- tire + rim + hub, axle along X
// (matches wheelXX.rotation.z = PI/2 in the JS, which lays the cylinder
// on its side across the car's width).
// ---------------------------------------------------------------------
static void drawWheelAssembly(Vector3 center, float radius, float scaleMul, float spinRad)
{
    float r = radius * scaleMul;
    float tireWidth = 0.34f * scaleMul;
    float rimWidth  = 0.20f * scaleMul;
    float hubWidth  = 0.36f * scaleMul; // matches hub scale.y = 0.43 (axle length) in JS

    rlPushMatrix();
        rlTranslatef(center.x, center.y, center.z);
        rlRotatef(spinRad * RAD2DEG, 1.0f, 0.0f, 0.0f); // wheel spin about its own axle

        Vector3 start = { -tireWidth * 0.5f, 0, 0 };
        Vector3 end   = {  tireWidth * 0.5f, 0, 0 };
        DrawCylinderEx(start, end, r, r, 18, BLACK_COLOR);           // tire
        DrawCylinderWiresEx(start, end, r, r, 18, PILLAR_COLOR);

        Vector3 rimStart = { -rimWidth * 0.5f, 0, 0 };
        Vector3 rimEnd   = {  rimWidth * 0.5f, 0, 0 };
        DrawCylinderEx(rimStart, rimEnd, r * 0.55f, r * 0.55f, 14, CHROME_COLOR); // rim

        Vector3 hubStart = { -hubWidth * 0.5f, 0, 0 };
        Vector3 hubEnd   = {  hubWidth * 0.5f, 0, 0 };
        DrawCylinderEx(hubStart, hubEnd, r * 0.08f, r * 0.08f, 10, CHROME_COLOR); // hub
    rlPopMatrix();
}

// ---------------------------------------------------------------------
// Shock absorber assembly -- direct translation of the shockerLeft group
// from the JS file (shockbaseL + shockerstrutL, both offset (0.3,0,0)
// from the group origin, each with its own rotation.x). shockerRight,
// shockerRearRight and shockerRearLeft were built in JS by *cloning*
// shockerLeft and only overriding position.x/z (and rotation.y for the
// rear pair) -- so the base/strut pair, its internal offset, and the two
// literal rotation.x values (12 and 13 radians, unchanged from your
// code) are identical for all four; only the outer group's position and
// yaw differ, exactly like the four call sites below.
// ---------------------------------------------------------------------
static void drawShockerAssembly(Vector3 groupPos, float groupRotYRad, Color bodyColor)
{
    rlPushMatrix();
        rlTranslatef(groupPos.x, groupPos.y, groupPos.z);
        rlRotatef(groupRotYRad * RAD2DEG, 0.0f, 1.0f, 0.0f);

        // shockbaseL: pillarGeom, bodyMat, scale(0.1, 0.17, 0.1), pos(0.3,0,0), rotation.x = 12
        rlPushMatrix();
            rlTranslatef(0.3f, 0.0f, 0.0f);
            rlRotatef(12.0f * RAD2DEG, 1.0f, 0.0f, 0.0f);
            DrawCube((Vector3){ 0, 0, 0 }, 0.1f, 0.17f, 0.1f, bodyColor);
        rlPopMatrix();

        // shockerstrutL: rvTireGeom, blackMat, scale(0.1, 1.3, 0.1), pos(0.3,0,0), rotation.x = 13
        // (rvTireGeom reused as the strut shape in your JS; approximated here
        // as a thin cylinder since raylib has no ready-made torus draw call.)
        rlPushMatrix();
            rlTranslatef(0.3f, 0.0f, 0.0f);
            rlRotatef(13.0f * RAD2DEG, 1.0f, 0.0f, 0.0f);
            Vector3 s = { 0, -1.3f * 0.5f, 0 };
            Vector3 e = { 0,  1.3f * 0.5f, 0 };
            DrawCylinderEx(s, e, 0.1f, 0.1f, 10, BLACK_COLOR);
        rlPopMatrix();

    rlPopMatrix();
}

void DrawLandCruiser(const LandCruiser *car)
{
    rlPushMatrix();
        rlTranslatef(car->position.x, car->position.y, car->position.z);
        rlRotatef(car->rotationY * RAD2DEG, 0.0f, 1.0f, 0.0f);
        rlScalef(car->scale, car->scale, car->scale);

        const float chassisY = 0.72f; // ground clearance to underside of body

        // ---------------- LOWER BODY / CHASSIS TUB ----------------
        box(0, chassisY + 0.32f, 0, 2.0f, 0.65f, 4.6f, PILLAR_COLOR);

        // Roof
        box(0, chassisY + 1.66f, -0.6f, 2.0f, 0.12f, 3.0f, car->bodyColor);

        // Hood (+Z is "front")
        box(0, chassisY + 0.67f, 1.7f, 1.5f, 0.15f, 1.2f, car->bodyColor);

        // Front grille
        box(0, chassisY + 0.46f, 2.28f, 1.6f, 0.32f, 0.08f, BLACK_COLOR);

        // Front bumper
        box(0, chassisY + 0.12f, 2.4f, 2.08f, 0.28f, 0.17f, BLACK_COLOR);

        // Rear bumper
        box(0, chassisY + 0.12f, -2.38f, 2.08f, 0.28f, 0.3f, BLACK_COLOR);

        // Wheel-arch flares
        box(0, chassisY + 0.2f, 1.4f, 2.12f, 0.36f, 0.9f, BLACK_COLOR);
        box(0, chassisY + 0.2f, -1.4f, 2.12f, 0.36f, 0.9f, BLACK_COLOR);

        // Rocker panel / side steps
        box(-1.02f, chassisY, 0, 0.14f, 0.1f, 5.0f, BLACK_COLOR);
        box( 1.02f, chassisY, 0, 0.14f, 0.1f, 5.0f, BLACK_COLOR);

        // ---------------- WINDOWS ----------------
        boxRotX(0, chassisY + 1.15f, 1.0f,  1.9f, 0.9f, 0.05f, -0.18f, GLASS_COLOR); // windshield
        boxRotX(0, chassisY + 1.12f, -2.15f, 1.8f, 0.9f, 0.05f,  0.10f, GLASS_COLOR); // rear glass
        box(-0.97f, chassisY + 1.13f, -0.6f, 0.04f, 0.9f, 3.1f, GLASS_COLOR); // side L
        box( 0.97f, chassisY + 1.13f, -0.6f, 0.04f, 0.9f, 3.1f, GLASS_COLOR); // side R

        // Door seam lines
        {
            float sxs[2] = { -1.02f, 1.02f };
            float szs[2] = { 0.6f, -0.7f };
            for (int i = 0; i < 2; i++)
                for (int j = 0; j < 2; j++)
                    box(sxs[i], chassisY + 1.0f, szs[j] - 0.7f, 0.02f, 1.2f, 0.02f, PILLAR_COLOR);
        }

        // ---------------- MIRRORS ----------------
        boxRotY(-1.10f, chassisY + 0.9f, 1.0f, 0.05f, 0.18f, 0.26f, PI / 2.0f, BLACK_COLOR);
        boxRotY( 1.10f, chassisY + 0.9f, 1.0f, 0.05f, 0.18f, 0.26f, PI / 2.0f, BLACK_COLOR);

        // ---------------- HEADLIGHTS / TAILLIGHTS ----------------
        {
            float sxs[2] = { -0.64f, 0.64f };
            for (int i = 0; i < 2; i++)
            {
                Vector3 c = { sxs[i], chassisY + 0.52f, 2.33f };
                Vector3 s = { c.x, c.y, c.z - 0.05f };
                Vector3 e = { c.x, c.y, c.z + 0.05f };
                DrawCylinderEx(s, e, 0.14f, 0.14f, 14, HEADLIGHT_COLOR);
            }
        }
        {
            float sxs[2] = { -0.98f, 0.98f };
            for (int i = 0; i < 2; i++)
                box(sxs[i], chassisY + 0.5f, -2.3f, 0.12f, 0.5f, 0.06f, TAILLIGHT_COLOR);
        }

        // ---------------- ROOF RACK ----------------
        box(-0.72f, chassisY + 1.72f, -0.2f, 0.05f, 0.05f, 3.0f, BLACK_COLOR); // rail L
        box( 0.72f, chassisY + 1.72f, -0.2f, 0.05f, 0.05f, 3.0f, BLACK_COLOR); // rail R
        {
            float szs[3] = { 0.85f, -0.05f, -0.95f };
            for (int i = 0; i < 3; i++)
                box(0, chassisY + 1.72f, szs[i], 1.5f, 0.04f, 0.04f, BLACK_COLOR);
        }

        // ---------------- REAR SPARE TIRE ----------------
        drawWheelAssembly((Vector3){ 0, chassisY + 0.65f, -2.5f }, car->wheelRadius, 0.9f, 0.0f);
        box(0, chassisY + 0.65f, -2.38f, 0.5f, 0.5f, 0.08f, BLACK_COLOR); // spare bracket

        // ---------------- ROAD WHEELS (4x), spinning with wheelSpin ----------------
        drawWheelAssembly((Vector3){ -1.05f, 0.05f,  1.4f }, car->wheelRadius, 1.0f, car->wheelSpin);
        drawWheelAssembly((Vector3){  1.05f, 0.05f,  1.4f }, car->wheelRadius, 1.0f, car->wheelSpin);
        drawWheelAssembly((Vector3){ -1.05f, 0.05f, -1.4f }, car->wheelRadius, 1.0f, car->wheelSpin);
        drawWheelAssembly((Vector3){  1.05f, 0.05f, -1.4f }, car->wheelRadius, 1.0f, car->wheelSpin);

        // ---------------- Shock absorbers ----------------
        // shockerLeft: group at (0.25, 0.45, 1), no extra yaw
        drawShockerAssembly((Vector3){ 0.25f, 0.45f, 1.0f }, 0.0f, car->bodyColor);
        // shockerRight = shockerLeft.clone(); shockerRight.position.x = -0.8
        drawShockerAssembly((Vector3){ -0.8f, 0.45f, 1.0f }, 0.0f, car->bodyColor);
        // shockerRearRight = shockerRight.clone(); .position.z=-1.2; .rotation.y=PI; .position.x=0.9
        drawShockerAssembly((Vector3){ 0.9f, 0.45f, -1.2f }, PI, car->bodyColor);
        // shockerRearLeft = shockerRearRight.clone(); .position.x = -0.3
        drawShockerAssembly((Vector3){ -0.3f, 0.45f, -1.2f }, PI, car->bodyColor);

        // ---------------- Wheel connector frames ----------------
        {
            Vector3 s = { -0.2f, 0.1f, 1.4f };
            Vector3 e = {  0.2f, 0.1f, 1.4f };
            DrawCylinderEx(s, e, 0.2f, 0.2f, 8, BLACK_COLOR);
        }
        {
            Vector3 s = { -0.2f, 0.1f, -1.4f };
            Vector3 e = {  0.2f, 0.1f, -1.4f };
            DrawCylinderEx(s, e, 0.2f, 0.2f, 8, BLACK_COLOR);
        }

    rlPopMatrix();
}

void UnloadLandCruiser(void)
{
    // Nothing is loaded on the heap (no textures/models allocated), kept
    // for API symmetry with the other Unload*() calls in gameMain.c.
}
