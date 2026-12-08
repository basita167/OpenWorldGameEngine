#ifndef LANDCRUISER_H
#define LANDCRUISER_H

#include "raylib.h"

// Mirrors group.userData.parts / wheelRadius / isVehicle / type from
// 70LandCruiser.js so gameplay code (collision, wheel spin, etc.) can
// reach the same information it would in the JS version.
typedef struct LandCruiser {
    Vector3 position;      // world position (base of vehicle, y = ground level)
    float   rotationY;     // yaw, radians
    float   scale;         // uniform scale
    Color   bodyColor;      // main body panel color (roof / hood / lower body)

    float   wheelRadius;    // matches group.userData.wheelRadius (0.55)
    float   wheelSpin;       // accumulated wheel rotation, radians (for animation)

    bool    isVehicle;      // matches group.userData.isVehicle
    const char *type;       // matches group.userData.type ("landcruiser")
} LandCruiser;

// Equivalent of createLandcruiser(x, y, z, rotY, scale, opts) in the JS file.
// opts.bodyColor -> bodyColor here.
LandCruiser CreateLandCruiser(Vector3 position, float rotationY, float scale, Color bodyColor);

// Optional: advances wheelSpin based on distance travelled this frame
// (distanceDelta can be negative for reverse). Call before DrawLandCruiser
// if you want the wheels to visibly rotate.
void UpdateLandCruiser(LandCruiser *car, float distanceDelta);

// Equivalent of adding the group returned by createLandcruiser() to the scene.
void DrawLandCruiser(const LandCruiser *car);

void UnloadLandCruiser(void);

#endif // LANDCRUISER_H
