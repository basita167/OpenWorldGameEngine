#ifndef AIRPORT_H
#define AIRPORT_H

#include "raylib.h"

// ---------------------------------------------------------------------
// Airport landmark
//
// Ported from the airport.js (three.js) reference scene: a runway with
// centerline/threshold markings and edge lights, an apron with a
// terminal building, control tower, hangar, windsock, floodlights, and
// a landside parking lot. Everything is drawn with raylib primitive
// shapes (DrawCube / DrawCylinder / DrawSphere / DrawPlane) instead of
// custom meshes, so no model/texture loading is required to use it --
// InitAirport()/UnloadAirport() are provided for symmetry with the
// other landmarks (stadium, bank, university) and as a hook in case
// textures get added later.
// ---------------------------------------------------------------------

#define AIRPORT_DEFAULT_RUNWAY_LENGTH 260.0f
#define AIRPORT_DEFAULT_RUNWAY_WIDTH   20.0f

// One airport instance. Position is the runway center at ground level;
// the runway's long axis runs along local +Z before rotationY is applied
// (mirrors the three.js reference, where the runway is a Z-oriented plane).
typedef struct {
    Vector3 position;
    float   rotationY;     // yaw, radians
    float   runwayLength;
    float   runwayWidth;
} AirportRegion;

// Builds an AirportRegion descriptor. This does not allocate or load
// anything; it's just a small struct of layout parameters.
AirportRegion CreateAirport(Vector3 position, float rotationY, float runwayLength, float runwayWidth);

// Convenience wrapper for CreateAirport() using the default runway size
// and no rotation.
AirportRegion CreateAirportDefault(Vector3 position);

// Loads any shared resources the airport uses (currently none, reserved
// for future textures/models). Call once at startup, alongside
// InitStadium()/InitUniversity()/etc.
void InitAirport(void);

// Draws the full airport landmark: runway + markings + edge lights,
// apron, terminal building, control tower, hangar, windsock, floodlights,
// and the landside parking lot / access road / benches.
void DrawAirport(const AirportRegion *airport);

// Frees any resources loaded by InitAirport().
void UnloadAirport(void);

#endif // AIRPORT_H
