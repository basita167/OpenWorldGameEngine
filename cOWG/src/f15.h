#ifndef F15_H
#define F15_H

#include "raylib.h"

// Twin-engine, twin-tail counterpart to f16.h. Same minimal-state
// pattern as F16: no group.userData block, no scale parameter on the
// constructor -- the model bakes a fixed AIRCRAFT_SCALE internally
// (see f15.c), and only position + yaw are tracked per instance.
typedef struct F15 {
    Vector3 position;
    float   rotationY;
} F15;

// Equivalent of createF15(x, y, z, rotationY).
F15 CreateF15(Vector3 position, float rotationY);

// Equivalent of adding the group returned by createF15() to the scene.
void DrawF15(const F15 *jet);

void UnloadF15(void);

#endif // F15_H
