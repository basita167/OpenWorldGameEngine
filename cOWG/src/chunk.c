#include "chunk.h"
#include <math.h>

// Grid is centered on world origin: index 0 corresponds to the most
// negative chunk coordinate the grid can hold.
#define CHUNK_GRID_HALF (CHUNK_GRID_DIM / 2)

static Chunk chunkGrid[CHUNK_GRID_DIM][CHUNK_GRID_DIM];
static bool  gridInitialized = false;

void InitChunkGrid(void)
{
    ChunkGridClear();
    gridInitialized = true;
}

void ChunkGridClear(void)
{
    for (int x = 0; x < CHUNK_GRID_DIM; x++)
    {
        for (int z = 0; z < CHUNK_GRID_DIM; z++)
        {
            chunkGrid[x][z].cx = x - CHUNK_GRID_HALF;
            chunkGrid[x][z].cz = z - CHUNK_GRID_HALF;
            chunkGrid[x][z].entryCount = 0;
            chunkGrid[x][z].active = false;
        }
    }
}

int ChunkCoordFromWorld(float worldCoord)
{
    return (int)floorf(worldCoord / CHUNK_SIZE);
}

static bool ChunkIndexInBounds(int ix, int iz)
{
    return (ix >= 0 && ix < CHUNK_GRID_DIM && iz >= 0 && iz < CHUNK_GRID_DIM);
}

Chunk *ChunkGet(int cx, int cz)
{
    int ix = cx + CHUNK_GRID_HALF;
    int iz = cz + CHUNK_GRID_HALF;
    if (!ChunkIndexInBounds(ix, iz)) return NULL;
    return &chunkGrid[ix][iz];
}

Chunk *ChunkGetOrCreate(int cx, int cz)
{
    // Grid is preallocated statically, so "create" is just "get" here.
    // Kept as a separate call so a future disk-backed version can slot in
    // real lazy loading without changing call sites.
    return ChunkGet(cx, cz);
}

bool ChunkAddEntity(float worldX, float worldZ, ChunkEntity entity)
{
    int cx = ChunkCoordFromWorld(worldX);
    int cz = ChunkCoordFromWorld(worldZ);

    Chunk *chunk = ChunkGetOrCreate(cx, cz);
    if (chunk == NULL) return false;
    if (chunk->entryCount >= CHUNK_MAX_ENTRIES) return false;

    chunk->entries[chunk->entryCount] = entity;
    chunk->entryCount++;
    return true;
}

void ChunkStreamUpdate(Vector3 playerPos)
{
    int pcx = ChunkCoordFromWorld(playerPos.x);
    int pcz = ChunkCoordFromWorld(playerPos.z);

    for (int x = 0; x < CHUNK_GRID_DIM; x++)
    {
        for (int z = 0; z < CHUNK_GRID_DIM; z++)
        {
            Chunk *chunk = &chunkGrid[x][z];
            int dx = chunk->cx - pcx;
            int dz = chunk->cz - pcz;
            if (dx < 0) dx = -dx;
            if (dz < 0) dz = -dz;

            chunk->active = (dx <= CHUNK_LOAD_RADIUS && dz <= CHUNK_LOAD_RADIUS);
        }
    }
}

int ChunkGetActiveList(Chunk **outActive, int maxOut)
{
    int count = 0;
    for (int x = 0; x < CHUNK_GRID_DIM && count < maxOut; x++)
    {
        for (int z = 0; z < CHUNK_GRID_DIM && count < maxOut; z++)
        {
            Chunk *chunk = &chunkGrid[x][z];
            if (chunk->active && chunk->entryCount > 0)
            {
                outActive[count] = chunk;
                count++;
            }
        }
    }
    return count;
}
