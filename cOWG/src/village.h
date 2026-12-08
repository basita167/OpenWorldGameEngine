#ifndef VILLAGE_H
#define VILLAGE_H

#include "raylib.h"
#include "chunk.h"

// Village houses and props are stored as ChunkEntity records inside the
// chunk grid (see chunk.h). ScatterVillage places them; UpdateVillage
// just drives the chunk streaming off the player position; DrawVillage
// only ever iterates chunks the streaming system marked active, so
// houses far away cost nothing per frame.

// Prepares the chunk grid for use. Call once before ScatterVillage.
// Safe to call even if InitChunkGrid() was already called elsewhere.
void InitVillage(void);

// Scatters `houseCount` houses (plus some incidental props like wells and
// fences) randomly within `radius` of `center`, snapped to terrain height
// via heightFn. Call after InitVillage().
void ScatterVillage(Vector3 center, int houseCount, float radius, HeightFunc heightFn);

// Call once per frame with the player's world position to stream
// nearby village chunks in/out.
void UpdateVillage(Vector3 playerPos);

// Draws every village entity in currently-active chunks.
void DrawVillage(Camera3D camera);

// No dynamic allocations to free today (grid is static), but kept for
// symmetry with the rest of the module API and future-proofing.
void UnloadVillage(void);

#endif // VILLAGE_H
