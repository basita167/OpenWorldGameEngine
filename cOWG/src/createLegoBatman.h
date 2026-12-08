
/*******************************************************************************************
*
*   createLegoBatman.h
*
*   A small, self-contained "brick-style" caped hero character (blocky minifig
*   proportions, built entirely from raylib primitives — no external models or
*   textures needed) that can be moved around and stuck to a terrain surface.
*
*   Drop createLegoBatman.h / createLegoBatman.c next to main.c and it plugs
*   straight into the terrain demo: it uses the same "height function" pattern
*   as the existing Player struct (GetTerrainHeightAt), so it will walk over
*   hills exactly like the player does.
*
********************************************************************************************/

#ifndef CREATE_LEGO_BATMAN_H
#define CREATE_LEGO_BATMAN_H

#include "raylib.h"
#include <stdbool.h>

// Signature must match your terrain's height lookup, e.g.:
//   float GetTerrainHeightAt(float worldX, float worldZ);
typedef float (*TerrainHeightFunc)(float x, float z);

typedef struct LegoBatman {
    Vector3 position;       // Feet position (sits ON the terrain surface)
    float   yaw;            // Facing direction, radians
    float   verticalVel;    // For jump / gravity
    float   height;         // Overall standing height (world units)
    float   radius;         // Rough collision/body radius
    float   moveSpeed;       // Base movement speed (units/sec)
    bool    onGround;       // True when standing on the terrain
    float   walkCycle;      // Internal timer used to animate arms/legs while moving
} LegoBatman;

// Creates a new character standing at startPosition.x/z, with Y snapped
// to whatever height you pass in (usually your terrain height at that point).
LegoBatman CreateLegoBatman(Vector3 startPosition);

// Advances the character one frame:
//   moveDir     - desired movement direction in world space (Y ignored, need not be normalized)
//   jumpPressed - true on the frame jump was pressed
//   sprintHeld  - true while sprint modifier is held
//   getHeight   - pointer to your terrain height function (e.g. GetTerrainHeightAt)
//   deltaTime   - GetFrameTime()
void UpdateLegoBatman(LegoBatman *batman, Vector3 moveDir, bool jumpPressed,
                      bool sprintHeld, TerrainHeightFunc getHeight, float deltaTime);

// Draws the character at its current position/orientation using only
// DrawCube/DrawCylinder/DrawSphere calls (no assets required).
void DrawLegoBatman(const LegoBatman *batman);

#endif // CREATE_LEGO_BATMAN_H
