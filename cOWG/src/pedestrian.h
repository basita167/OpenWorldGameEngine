#ifndef PEDESTRIAN_H
#define PEDESTRIAN_H

#include "raylib.h"
#include "createLegoBatman.h"

// ============================================================
// PEDESTRIANS
//
// Wraps LegoBatman with a tiny wander AI: each pedestrian picks a random
// point within `wanderRadius` of its spawn ("home"), walks there, pauses
// for a random beat, then picks a new point -- repeat forever. It drives
// the exact same UpdateLegoBatman/DrawLegoBatman calls gameMain.c already
// uses for the player, just feeding a computed moveDir instead of WASD.
//
// Usage:
//   InitPedestrians();
//   ScatterPedestriansClustered(550.0f, 8, 2, 5, 20.0f, 15.0f, 0.25f, GetTerrainHeightAt);
//   ...
//   UpdatePedestrians(dt, GetTerrainHeightAt);   // once per frame
//   ...
//   DrawPedestrians();                            // inside BeginMode3D()
// ============================================================

#define MAX_PEDESTRIANS 64

typedef struct {
    LegoBatman batman;

    Vector3 home;          // spawn point this pedestrian wanders around
    Vector3 target;         // current wander destination
    float   wanderRadius;   // max distance from home
    float   waitTimer;      // seconds left standing idle before picking a new target
    bool    jogger;         // true = always sprintDown (faster walk / jog animation)
} Pedestrian;

void InitPedestrians(void);

// Registers one pedestrian at `position` (y should already be ground height),
// wandering within `wanderRadius` of it. `jogger` = true makes it move at
// LegoBatman's sprint pace/animation instead of its regular walk.
void SpawnPedestrian(Vector3 position, float wanderRadius, bool jogger);

// Convenience bulk-spawn, same clustering shape as ScatterTreesClustered:
// picks `clusterCount` random centers across [-mapHalfSize, mapHalfSize] and
// drops [minPerCluster, maxPerCluster] pedestrians around each, snapped to
// the ground via terrainHeightFunc. `joggerChance` in [0,1] is the odds any
// given pedestrian spawns as a jogger.
void ScatterPedestriansClustered(float mapHalfSize, int clusterCount,
                                  int minPerCluster, int maxPerCluster,
                                  float clusterRadius, float wanderRadius,
                                  float joggerChance,
                                  float (*terrainHeightFunc)(float, float));

// Advances every pedestrian's wander AI + LegoBatman movement/animation.
// Call once per frame, before drawing.
void UpdatePedestrians(float dt, float (*terrainHeightFunc)(float, float));

// Draws every pedestrian.
void DrawPedestrians(void);

#endif // PEDESTRIAN_H
