#include "treeCluster.h"
#include "customTree.h"
#include "customTree2.h"
#include "raymath.h"

#include <stdlib.h>
#include <math.h>

/*
 * Grid cell size for chunking. Should comfortably fit several
 * trees per chunk without being so large that a lot of unrelated
 * geometry gets built/unloaded together.
 */
#define TREE_CHUNK_SIZE 150.0f

/* Build a chunk once the player is within this distance of its center. */
#define TREE_CHUNK_LOAD_DIST 550.0f

/*
 * Unload a chunk once the player is beyond this distance.
 * Kept larger than TREE_CHUNK_LOAD_DIST (hysteresis) so a player
 * oscillating right at the boundary doesn't repeatedly rebuild the
 * same chunk every frame.
 */
#define TREE_CHUNK_UNLOAD_DIST 750.0f


/* ============================================================
 * SMALL DYNAMIC ARRAY HELPERS (same growth pattern as
 * EnsureCapacity() in staticMesh.c, just for chunks/instances)
 * ============================================================
 */

static void EnsureChunkCapacity(TreeClusterSystem *system, int additional)
{
    int required = system->chunkCount + additional;

    if (required <= system->chunkCapacity)
        return;

    int newCapacity = (system->chunkCapacity < 1) ? 8 : system->chunkCapacity;

    while (newCapacity < required)
        newCapacity *= 2;

    system->chunks = realloc(system->chunks, sizeof(TreeChunk) * newCapacity);
    system->chunkCapacity = newCapacity;
}

static void EnsureInstanceCapacity(TreeChunk *chunk, int additional)
{
    int required = chunk->instanceCount + additional;

    if (required <= chunk->instanceCapacity)
        return;

    int newCapacity = (chunk->instanceCapacity < 1) ? 8 : chunk->instanceCapacity;

    while (newCapacity < required)
        newCapacity *= 2;

    chunk->instances = realloc(chunk->instances, sizeof(TreeInstance) * newCapacity);
    chunk->instanceCapacity = newCapacity;
}


/* ============================================================
 * INIT / UNLOAD
 * ============================================================
 */

void InitTreeClusterSystem(TreeClusterSystem *system)
{
    system->chunks = NULL;
    system->chunkCount = 0;
    system->chunkCapacity = 0;
}

void UnloadTreeClusterSystem(TreeClusterSystem *system)
{
    if (!system)
        return;

    for (int i = 0; i < system->chunkCount; i++)
    {
        TreeChunk *chunk = &system->chunks[i];

        if (chunk->built)
            UnloadStaticMeshBatch(&chunk->batch);

        free(chunk->instances);
    }

    free(system->chunks);
    system->chunks = NULL;
    system->chunkCount = 0;
    system->chunkCapacity = 0;
}


/* ============================================================
 * CHUNK LOOKUP
 * ============================================================
 */

static TreeChunk *FindOrCreateChunk(TreeClusterSystem *system, int chunkX, int chunkZ)
{
    for (int i = 0; i < system->chunkCount; i++)
    {
        if (system->chunks[i].chunkX == chunkX && system->chunks[i].chunkZ == chunkZ)
            return &system->chunks[i];
    }

    EnsureChunkCapacity(system, 1);

    TreeChunk *chunk = &system->chunks[system->chunkCount++];
    chunk->chunkX = chunkX;
    chunk->chunkZ = chunkZ;
    chunk->center = (Vector3){
        (chunkX + 0.5f) * TREE_CHUNK_SIZE,
        0.0f,
        (chunkZ + 0.5f) * TREE_CHUNK_SIZE
    };
    chunk->instances = NULL;
    chunk->instanceCount = 0;
    chunk->instanceCapacity = 0;
    chunk->built = false;

    return chunk;
}


/* ============================================================
 * SCATTER (with minimum spacing)
 * ============================================================
 */

/* Rough canopy radius used for spacing checks -- generous enough
 * to keep trunks/crowns from visibly overlapping without being so
 * conservative that clusters end up sparse. */
static float TreeFootprintRadius(bool isConifer, float scale)
{
    return isConifer ? (3.8f * scale) : (5.8f * scale);
}

/* Simple deterministic hash-based PRNG, same LCG pattern used
 * elsewhere in the tree code, kept local to this file. */
static unsigned int ScatterRandom(unsigned int *state)
{
    *state = *state * 1664525u + 1013904223u;
    return *state;
}

static float ScatterRandomFloat01(unsigned int *state)
{
    return (float)((ScatterRandom(state) >> 8) & 0xFFFF) / 65535.0f;
}

/* True if `candidate` is far enough from every already-placed
 * instance to satisfy both trees' combined footprint + padding. */
static bool CandidateFits(
    const TreeInstance *placed,
    int placedCount,
    Vector3 candidate,
    float candidateFootprint,
    float spacingPadding
)
{
    for (int i = 0; i < placedCount; i++)
    {
        float minDist = candidateFootprint + placed[i].footprintRadius + spacingPadding;

        float dx = candidate.x - placed[i].position.x;
        float dz = candidate.z - placed[i].position.z;

        if ((dx * dx + dz * dz) < (minDist * minDist))
            return false;
    }

    return true;
}

void ScatterTreeCluster(
    TreeClusterSystem *system,
    Vector3 center,
    int treeCount,
    float radius,
    float spacingPadding,
    unsigned int seed
)
{
    if (!system || treeCount <= 0 || radius <= 0.0f)
        return;

    TreeInstance *placed = malloc(sizeof(TreeInstance) * treeCount);
    int placedCount = 0;

    unsigned int state = seed ? seed : 1;

    /* Cap on total placement attempts so a too-tight request (huge
     * treeCount vs. radius/spacing) degrades to "place as many as
     * reasonably fit" instead of looping forever. */
    int maxAttempts = treeCount * 60;
    int attempts = 0;

    while (placedCount < treeCount && attempts < maxAttempts)
    {
        attempts++;

        /*
         * As placement pressure increases (more of the requested
         * count already placed, meaning the area is filling up),
         * gradually widen the search radius so later trees spill
         * outward instead of just failing over and over. Capped at
         * 3x the requested radius.
         */
        float pressure   = (float)placedCount / (float)treeCount;
        float searchRadius = radius * (1.0f + 2.0f * pressure);
        if (searchRadius > radius * 3.0f)
            searchRadius = radius * 3.0f;

        float rAngle = ScatterRandomFloat01(&state) * 2.0f * PI;
        float rDist  = sqrtf(ScatterRandomFloat01(&state)) * searchRadius; // even area distribution
        float rScale = ScatterRandomFloat01(&state);
        float rSpeciesRoll = ScatterRandomFloat01(&state);

        Vector3 candidatePos = {
            center.x + cosf(rAngle) * rDist,
            center.y,
            center.z + sinf(rAngle) * rDist
        };

        float candidateScale = 2.2f + rScale * 1.6f; // 2.2 .. 3.8
        bool candidateIsConifer = (rSpeciesRoll < (1.0f / 3.0f)); // ~1 in 3 conifers

        float candidateFootprint = TreeFootprintRadius(candidateIsConifer, candidateScale);

        if (!CandidateFits(placed, placedCount, candidatePos, candidateFootprint, spacingPadding))
            continue;

        placed[placedCount].position = candidatePos;
        placed[placedCount].scale = candidateScale;
        placed[placedCount].isConifer = candidateIsConifer;
        placed[placedCount].footprintRadius = candidateFootprint;
        /* Per-instance seed for branch/tier variation, independent of the placement RNG stream. */
        placed[placedCount].seed = seed + (unsigned int)placedCount * 101u + 1u;

        placedCount++;
    }

    /* Bucket the placed instances into their grid chunks. */
    for (int i = 0; i < placedCount; i++)
    {
        int chunkX = (int)floorf(placed[i].position.x / TREE_CHUNK_SIZE);
        int chunkZ = (int)floorf(placed[i].position.z / TREE_CHUNK_SIZE);

        TreeChunk *chunk = FindOrCreateChunk(system, chunkX, chunkZ);

        EnsureInstanceCapacity(chunk, 1);
        chunk->instances[chunk->instanceCount++] = placed[i];
    }

    free(placed);
}


/* ============================================================
 * UPDATE (build / unload chunks based on player distance)
 * ============================================================
 */

static void BuildChunk(TreeChunk *chunk)
{
    if (chunk->instanceCount <= 0)
        return;

    /* Rough vertex-count estimate per tree so we don't have to
     * grow-and-copy the batch buffers many times while building. */
    InitStaticMeshBatch(&chunk->batch, chunk->instanceCount * 4096);

    for (int i = 0; i < chunk->instanceCount; i++)
    {
        TreeInstance *inst = &chunk->instances[i];

        if (inst->isConifer)
        {
            CreateCustomTree2(&chunk->batch, inst->position, inst->scale, inst->seed);
        }
        else
        {
            CreateCustomTree(&chunk->batch, inst->position, inst->scale, inst->seed);
        }
    }

    UploadStaticMeshBatch(&chunk->batch);
    chunk->built = true;
}

static void ReleaseChunk(TreeChunk *chunk)
{
    if (!chunk->built)
        return;

    UnloadStaticMeshBatch(&chunk->batch);
    chunk->built = false;
}

void UpdateTreeClusterSystem(TreeClusterSystem *system, Vector3 viewerPosition)
{
    if (!system)
        return;

    for (int i = 0; i < system->chunkCount; i++)
    {
        TreeChunk *chunk = &system->chunks[i];

        if (chunk->instanceCount <= 0)
            continue;

        float dist = Vector3Distance(viewerPosition, chunk->center);

        if (!chunk->built && dist <= TREE_CHUNK_LOAD_DIST)
        {
            BuildChunk(chunk);
        }
        else if (chunk->built && dist > TREE_CHUNK_UNLOAD_DIST)
        {
            ReleaseChunk(chunk);
        }
    }
}


/* ============================================================
 * DRAW
 * ============================================================
 */

void DrawTreeClusterSystem(const TreeClusterSystem *system, Camera3D camera)
{
    if (!system)
        return;

    for (int i = 0; i < system->chunkCount; i++)
    {
        const TreeChunk *chunk = &system->chunks[i];

        if (!chunk->built)
            continue;

        /* Cheap extra cull: skip the draw call for chunks that are
         * technically still "loaded" but currently outside a tight
         * render distance (kept smaller than the unload distance so
         * we don't thrash geometry in/out just because the camera
         * orbit swings wide of the player for a moment). */
        if (Vector3Distance(camera.position, chunk->center) > TREE_CHUNK_UNLOAD_DIST)
            continue;

        DrawStaticMeshBatch(&chunk->batch);
    }
}
