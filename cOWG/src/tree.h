#ifndef TREE_H
#define TREE_H

#include "raylib.h"

// ============================================================
// TREE SPRITES
//
// Camera-facing billboard trees. Each variant is its own standalone
// cutout PNG (RGBA, transparent background) at:
//   ../assets/treeSprites1.png
//   ../assets/treeSprites2.png
//   ../assets/treeSprites3.png
//   ... up to TREE_VARIANT_COUNT
// Add or remove image files and adjust TREE_VARIANT_COUNT to match.
//
// Both scatter helpers below ALWAYS place trees on the ground via the
// terrainHeightFunc callback (e.g. GetTerrainHeightAt) -- any y-component
// you pass into `start`/`end` positions is ignored on purpose, so a stray
// non-zero y can't send trees floating into the air. Pass NULL for the
// callback to place trees flat at y = 0.
//
// Usage (same module shape as InitRoad / DrawRoadSegment / UnloadRoad):
//   InitTrees();
//   ScatterTreesClustered(550.0f, 20, 4, 10, 18.0f, 14.0f, GetTerrainHeightAt);
//   ...
//   DrawTrees(camera);   // inside BeginMode3D()
//   ...
//   UnloadTrees();
// ============================================================

#define MAX_TREES          256
#define TREE_VARIANT_COUNT 6   // number of treeSpritesN.png files -- set to 1 for a single sprite

typedef struct {
    Vector3 position;  // ground-level position (feet of the tree)
    float   height;    // world-space height of the billboard
    int     variant;   // which treeSpritesN.png to use
} Tree;

void InitTrees(void);
void UnloadTrees(void);

// Registers one tree in the draw list. `position.y` should already be the
// ground height at that (x, z) -- AddTree does not re-snap it.
void AddTree(Vector3 position, float height, int variant);

// Convenience scatter helper -- lays `count` trees along the line from
// (start.x, start.z) to (end.x, end.z), offset to alternating sides by
// `sideOffset`. All trees get the same `height` and a random variant.
// y is always taken from terrainHeightFunc(x, z) -- start.y/end.y are ignored.
void ScatterTreesAlongLine(Vector3 start, Vector3 end, int count,
                            float sideOffset, float height,
                            float (*terrainHeightFunc)(float, float));

// Scatters trees across the whole plain in random clumps -- picks
// `clusterCount` random cluster centers within [-mapHalfSize, mapHalfSize]
// on both X and Z, and drops [minPerCluster, maxPerCluster] trees around
// each center within `clusterRadius`. All trees get the same `height` and
// a random variant. y is always taken from terrainHeightFunc(x, z).
void ScatterTreesClustered(float mapHalfSize, int clusterCount,
                            int minPerCluster, int maxPerCluster,
                            float clusterRadius, float height,
                            float (*terrainHeightFunc)(float, float));

// Draws every registered tree as a camera-facing billboard.
void DrawTrees(Camera3D camera);

// Draws a single tree sprite directly, bypassing the registered list.
void DrawTree(Vector3 position, float height, int variant, Camera3D camera);

#endif // TREE_H
