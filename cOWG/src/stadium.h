#ifndef STADIUM_H
#define STADIUM_H
#include "raylib.h"

// Loads textures, builds all meshes/materials used by the stadium.
// Call once after InitWindow(), before the main loop.
void InitStadium(void);

// Draws a complete football stadium centered at 'position'.
// (x/z of 'position' offset every piece; y is treated as ground level.)
void DrawStadium(Vector3 position);

// Frees all textures, meshes and materials created in InitStadium().
void UnloadStadium(void);

#endif // STADIUM_H
