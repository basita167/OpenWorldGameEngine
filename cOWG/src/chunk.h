#ifndef CHUNK_H
#define CHUNK_H

#include "raylib.h"
#include <stdbool.h>

// ---------------------------------------------------------------------
// GTA3-style world chunking.
//
// The world is cut into a fixed grid of square "chunks". Each chunk owns
// a small list of entities (houses, props, whatever) placed inside it by
// world position. Every frame we look at the player's position, work out
// which chunk they're standing in, and flip a chunk's `active` flag on
// if it's within CHUNK_LOAD_RADIUS chunks of the player -- otherwise it
// goes dormant. Gameplay/draw code only ever touches active chunks, which
// is the same trick GTA3 used to stream Liberty City in and out instead
// of holding the whole map "live" at once.
//
// This version keeps everything resident in memory (no disk streaming),
// since your assets are already loaded up front -- but the activation/
// deactivation logic and the win (skipping update+draw work for chunks
// far from the player) is the same idea.
// ---------------------------------------------------------------------

#define CHUNK_SIZE         100.0f  // world units per chunk edge
#define CHUNK_LOAD_RADIUS  2       // chunks around the player kept active
#define CHUNK_GRID_DIM     64      // grid is CHUNK_GRID_DIM x CHUNK_GRID_DIM chunks
#define CHUNK_MAX_ENTRIES  64      // max entities stored per chunk

typedef float (*HeightFunc)(float x, float z);

typedef enum {
    ENTITY_VILLAGE_HOUSE,
    ENTITY_VILLAGE_PROP,
    ENTITY_TREE,
    ENTITY_PEDESTRIAN,
    // add more entity kinds here as other systems adopt chunking
} ChunkEntityType;

typedef struct {
    ChunkEntityType type;
    Vector3 position;
    float   rotation;   // degrees, around Y
    float   scale;
    int     variant;    // lets the drawing code pick a style/color/mesh
} ChunkEntity;

typedef struct {
    int cx, cz;                          // chunk grid coordinates
    ChunkEntity entries[CHUNK_MAX_ENTRIES];
    int entryCount;
    bool active;                         // currently streamed in (near player)
} Chunk;

// Zeroes the whole grid. Call once at startup before populating chunks.
void InitChunkGrid(void);

// Resets every chunk to empty/inactive without freeing anything (grid is static).
void ChunkGridClear(void);

// Converts a single world-space coordinate to a chunk-grid coordinate.
int ChunkCoordFromWorld(float worldCoord);

// Returns the chunk at grid coords (cx, cz), or NULL if out of bounds.
Chunk *ChunkGet(int cx, int cz);

// Same as ChunkGet, but named for symmetry with a "real" streaming system
// where this would lazily allocate/load a chunk on first touch.
Chunk *ChunkGetOrCreate(int cx, int cz);

// Adds an entity to whichever chunk contains world position (worldX, worldZ).
// Returns false if that chunk is full or out of grid bounds.
bool ChunkAddEntity(float worldX, float worldZ, ChunkEntity entity);

// Call once per frame with the player's world position. Activates chunks
// within CHUNK_LOAD_RADIUS of the player's chunk and deactivates the rest.
void ChunkStreamUpdate(Vector3 playerPos);

// Fills outActive with pointers to all currently-active, non-empty chunks.
// Returns how many were written (capped at maxOut).
int ChunkGetActiveList(Chunk **outActive, int maxOut);

#endif // CHUNK_H
