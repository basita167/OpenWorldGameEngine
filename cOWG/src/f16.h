#ifndef F16_H
#define F16_H

#include "raylib.h"

// f16.js has NO group.userData block at all (unlike the ground vehicles),
// and its create function takes no `scale` parameter either -- the JS
// bakes a fixed f16.scale.set(0.9,0.9,0.9) at the very end. This struct
// mirrors that: no scale field, no metadata fields, just what the JS
// actually exposes (position + yaw).
typedef struct F16 {
    Vector3 position;
    float   rotationY;
} F16;

// Equivalent of createF16(x, y, z, rotationY) in f16.js.
F16 CreateF16(Vector3 position, float rotationY);

// Equivalent of adding the group returned by createF16() to the scene.
void DrawF16(const F16 *jet);

void UnloadF16(void);

#endif // F16_H
