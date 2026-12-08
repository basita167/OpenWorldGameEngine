#ifndef TREE_CLUSTER_H
#define TREE_CLUSTER_H

#include "raylib.h"
#include "staticMesh.h"

/*
 * ============================================================
 * TREE CLUSTER / CHUNK STREAMING SYSTEM
 * ============================================================
 *
 * Scatters CreateCustomTree() / CreateCustomTree2() instances
 * across a circular area with minimum spacing enforced between
 * trees, then streams their geometry in and out in grid chunks
 * based on the player's position -- the same "only build/keep
 * what's nearby resident" idea village.c uses for houses, just
 * applied to trees.
 *
 * Each chunk owns its own StaticMeshBatch. A chunk's geometry is
 * only generated (CreateCustomTree*) and uploaded to the GPU the
 * first time the player comes within load range; it's unloaded
 * again once the player is far enough away. This keeps both the
 * CPU-side vertex buffers and the GPU meshes bounded by what's
 * actually near the player, instead of holding hundreds of large
 * trees resident (and drawing all of them) all the time.
 *
 * Usage (mirrors Init/Scatter/Update/Draw/Unload used elsewhere,
 * e.g. InitVillage/ScatterVillage/UpdateVillage/DrawVillage):
 *
 *     TreeClusterSystem forest;
 *     InitTreeClusterSystem(&forest);
 *     ScatterTreeCluster(&forest, center, treeCount, radius,
 *                        minSpacingPadding, seed);
 *     ...
 *     UpdateTreeClusterSystem(&forest, blackBot.position); // per frame
 *     ...
 *     DrawTreeClusterSystem(&forest, camera);              // per frame
 *     ...
 *     UnloadTreeClusterSystem(&forest);
 */

typedef struct TreeInstance
{
    Vector3      position;
    float        scale;
    unsigned int seed;
    bool         isConifer;
    float        footprintRadius; // used for spacing checks at scatter time
} TreeInstance;

typedef struct TreeChunk
{
    int chunkX, chunkZ;       // grid coordinates (world pos / TREE_CHUNK_SIZE)
    Vector3 center;           // world-space center of this chunk, for distance checks

    TreeInstance *instances;
    int instanceCount;
    int instanceCapacity;

    StaticMeshBatch batch;
    bool built;                // true while batch holds uploaded geometry
} TreeChunk;

typedef struct TreeClusterSystem
{
    TreeChunk *chunks;
    int chunkCount;
    int chunkCapacity;
} TreeClusterSystem;

/* Must be called once before Scatter/Update/Draw. */
void InitTreeClusterSystem(TreeClusterSystem *system);

/*
 * Scatter `treeCount` trees within `radius` of `center`, rejecting
 * candidate positions that would land closer than each pair's
 * combined canopy footprint plus `spacingPadding` to an
 * already-placed tree. If the requested count can't fit within
 * `radius` at that spacing, the search area is gradually allowed
 * to expand outward (up to 3x radius) so placement still succeeds
 * rather than silently dropping most of the requested trees.
 *
 * Deterministic for a given seed -- same layout every run.
 */
void ScatterTreeCluster(
    TreeClusterSystem *system,
    Vector3 center,
    int treeCount,
    float radius,
    float spacingPadding,
    unsigned int seed
);

/*
 * Call once per frame with the player/camera-follow-target position.
 * Builds (generates + uploads) any not-yet-built chunk within load
 * range, and unloads any built chunk that has drifted out of range.
 */
void UpdateTreeClusterSystem(
    TreeClusterSystem *system,
    Vector3 viewerPosition
);

/* Call once per frame to draw all currently-built, in-range chunks. */
void DrawTreeClusterSystem(
    const TreeClusterSystem *system,
    Camera3D camera
);

void UnloadTreeClusterSystem(TreeClusterSystem *system);

#endif /* TREE_CLUSTER_H */
