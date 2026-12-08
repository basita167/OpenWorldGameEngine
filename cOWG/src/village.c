#include "village.h"
#include "rlgl.h"
#include <stdlib.h>
#include <math.h>

#define VILLAGE_MAX_ACTIVE_CHUNKS 256

static const Color houseWallColors[3] = {
    { 214, 178, 130, 255 }, // sandstone
    { 191, 158, 118, 255 }, // clay
    { 168, 140, 102, 255 }, // weathered wood
};

static const Color houseRoofColors[3] = {
    { 120, 60,  40, 255 },
    { 100, 50,  35, 255 },
    { 80,  45,  30, 255 },
};

void InitVillage(void)
{
    InitChunkGrid();
}

static void AddHouse(float x, float z, HeightFunc heightFn)
{
    ChunkEntity house = { 0 };
    house.type = ENTITY_VILLAGE_HOUSE;
    house.position = (Vector3){ x, heightFn(x, z), z };
    house.rotation = (float)GetRandomValue(0, 359);
    house.scale = 0.85f + (GetRandomValue(0, 100) / 100.0f) * 0.6f; // 0.85 - 1.45
    house.variant = GetRandomValue(0, 2);

    ChunkAddEntity(x, z, house);
}

static void AddProp(float x, float z, HeightFunc heightFn)
{
    ChunkEntity prop = { 0 };
    prop.type = ENTITY_VILLAGE_PROP;
    prop.position = (Vector3){ x, heightFn(x, z), z };
    prop.rotation = (float)GetRandomValue(0, 359);
    prop.scale = 0.7f + (GetRandomValue(0, 100) / 100.0f) * 0.5f;
    prop.variant = GetRandomValue(0, 1); // 0 = well, 1 = fence post

    ChunkAddEntity(x, z, prop);
}

void ScatterVillage(Vector3 center, int houseCount, float radius, HeightFunc heightFn)
{
    for (int i = 0; i < houseCount; i++)
    {
        float angle = (float)GetRandomValue(0, 360) * DEG2RAD;
        float dist  = sqrtf((float)GetRandomValue(0, 10000) / 10000.0f) * radius;

        float x = center.x + cosf(angle) * dist;
        float z = center.z + sinf(angle) * dist;

        AddHouse(x, z, heightFn);
    }

    // Sprinkle in some incidental props at roughly half the house density.
    int propCount = houseCount / 2;
    for (int i = 0; i < propCount; i++)
    {
        float angle = (float)GetRandomValue(0, 360) * DEG2RAD;
        float dist  = sqrtf((float)GetRandomValue(0, 10000) / 10000.0f) * radius;

        float x = center.x + cosf(angle) * dist;
        float z = center.z + sinf(angle) * dist;

        AddProp(x, z, heightFn);
    }
}

void UpdateVillage(Vector3 playerPos)
{
    ChunkStreamUpdate(playerPos);
}

static void DrawHouse(const ChunkEntity *e)
{
    Color wallColor = houseWallColors[e->variant % 3];
    Color roofColor = houseRoofColors[e->variant % 3];

    float bodyW = 8.0f * e->scale;
    float bodyH = 6.0f * e->scale;
    float bodyD = 8.0f * e->scale;
    float roofH = 4.0f * e->scale;

    rlPushMatrix();
    rlTranslatef(e->position.x, e->position.y, e->position.z);
    rlRotatef(e->rotation, 0.0f, 1.0f, 0.0f);

    // Walls
    DrawCube((Vector3){ 0, bodyH * 0.5f, 0 }, bodyW, bodyH, bodyD, wallColor);
    DrawCubeWires((Vector3){ 0, bodyH * 0.5f, 0 }, bodyW, bodyH, bodyD, BLACK);

    // Pyramid-ish roof (4-sided cone approximates a peaked roof).
    // radiusBottom = wide base matching the walls, radiusTop = 0 for the peak,
    // so it tapers upward instead of flaring out like an inverted funnel.
    DrawCylinder((Vector3){ 0, bodyH, 0 }, 0.0f, bodyW * 0.75f, roofH, 4, roofColor);
    DrawCylinderWires((Vector3){ 0, bodyH, 0 }, 0.0f, bodyW * 0.75f, roofH, 4, BLACK);

    rlPopMatrix();
}

static void DrawProp(const ChunkEntity *e)
{
    rlPushMatrix();
    rlTranslatef(e->position.x, e->position.y, e->position.z);
    rlRotatef(e->rotation, 0.0f, 1.0f, 0.0f);

    if (e->variant == 0)
    {
        // Well: stone ring + small roof post
        float r = 0.8f * e->scale;
        DrawCylinder((Vector3){ 0, 0.5f * e->scale, 0 }, r, r, 1.0f * e->scale, 10, GRAY);
        DrawCylinderWires((Vector3){ 0, 0.5f * e->scale, 0 }, r, r, 1.0f * e->scale, 10, BLACK);
    }
    else
    {
        // Fence post
        DrawCube((Vector3){ 0, 0.6f * e->scale, 0 }, 0.2f * e->scale, 1.2f * e->scale, 0.2f * e->scale, BROWN);
    }

    rlPopMatrix();
}

void DrawVillage(Camera3D camera)
{
    (void)camera; // reserved for future frustum-based culling on top of chunk streaming

    Chunk *activeChunks[VILLAGE_MAX_ACTIVE_CHUNKS];
    int count = ChunkGetActiveList(activeChunks, VILLAGE_MAX_ACTIVE_CHUNKS);

    for (int i = 0; i < count; i++)
    {
        Chunk *chunk = activeChunks[i];
        for (int j = 0; j < chunk->entryCount; j++)
        {
            const ChunkEntity *e = &chunk->entries[j];
            switch (e->type)
            {
                case ENTITY_VILLAGE_HOUSE: DrawHouse(e); break;
                case ENTITY_VILLAGE_PROP:  DrawProp(e);  break;
                default: break;
            }
        }
    }
}

void UnloadVillage(void)
{
    ChunkGridClear();
}
