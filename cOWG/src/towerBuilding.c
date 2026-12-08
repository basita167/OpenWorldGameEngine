#include "towerBuilding.h"

#define TB_WIDTH        27.0f   /* footprint X (was 18) */
#define TB_DEPTH        27.0f   /* footprint Z (was 18) */
#define TB_BODY_HEIGHT  104.0f  /* body height (was 70) */

#define TB_HALF_W       (TB_WIDTH  * 0.5f)
#define TB_HALF_D       (TB_DEPTH  * 0.5f)

/* Colors (vertex-colored, single default material -> one draw call) */
static const Color TB_WALL_COLOR      = { 196, 199, 204, 255 };
static const Color TB_GLASS_COLOR     = { 150, 205, 225, 200 };
static const Color TB_PILLAR_COLOR    = { 58,  60,  66,  255 };
static const Color TB_FLOOR_COLOR     = { 182, 180, 174, 255 };
static const Color TB_WOOD_COLOR      = { 122, 84,  52,  255 };
static const Color TB_DARK_COLOR      = { 40,  40,  44,  255 };
static const Color TB_CONCRETE_COLOR  = { 128, 128, 132, 255 };
static const Color TB_ROOF_COLOR      = { 43,  43,  43,  255 };
static const Color TB_CANOPY_COLOR    = { 34,  34,  34,  255 };
static const Color TB_ANTENNA_COLOR   = { 153, 153, 153, 255 };
static const Color TB_LIGHT_COLOR     = { 255, 68,  68,  255 };

/* -------------------------------------------------------------------
 * Exterior shell: body, curtain-wall glass bands, corner pillars,
 * entrance, canopy, roof, antenna, beacon lights.
 * ----------------------------------------------------------------- */
static void AddExterior(StaticMeshBatch *batch, Vector3 pos)
{
    /* Main body */
    StaticMeshAddCube(
        batch,
        (Vector3){ pos.x, pos.y + TB_BODY_HEIGHT * 0.5f, pos.z },
        (Vector3){ TB_WIDTH, TB_BODY_HEIGHT, TB_DEPTH },
        TB_WALL_COLOR
    );

    /* Glass curtain wall bands, one ring every 4 units up the shaft */
    float glassZOffset = TB_HALF_D + 0.15f;
    float glassXOffset = TB_HALF_W + 0.15f;
    float bandWidthXZ  = TB_WIDTH - 6.0f;  /* leave wall margin at corners */
    float bandDepthXZ  = TB_DEPTH - 6.0f;

    for (float y = 4.0f; y < TB_BODY_HEIGHT - 2.0f; y += 4.0f)
    {
        /* Front / back */
        StaticMeshAddCube(
            batch,
            (Vector3){ pos.x, pos.y + y, pos.z + glassZOffset },
            (Vector3){ bandWidthXZ, 2.5f, 0.15f },
            TB_GLASS_COLOR
        );

        StaticMeshAddCube(
            batch,
            (Vector3){ pos.x, pos.y + y, pos.z - glassZOffset },
            (Vector3){ bandWidthXZ, 2.5f, 0.15f },
            TB_GLASS_COLOR
        );

        /* Left / right */
        StaticMeshAddCube(
            batch,
            (Vector3){ pos.x - glassXOffset, pos.y + y, pos.z },
            (Vector3){ 0.15f, 2.5f, bandDepthXZ },
            TB_GLASS_COLOR
        );

        StaticMeshAddCube(
            batch,
            (Vector3){ pos.x + glassXOffset, pos.y + y, pos.z },
            (Vector3){ 0.15f, 2.5f, bandDepthXZ },
            TB_GLASS_COLOR
        );
    }

    /* Corner pillars, full height */
    float pillarX = TB_HALF_W - 0.75f;
    float pillarZ = TB_HALF_D - 0.75f;

    Vector3 pillarOffsets[4] = {
        { -pillarX, 0.0f, -pillarZ },
        {  pillarX, 0.0f, -pillarZ },
        { -pillarX, 0.0f,  pillarZ },
        {  pillarX, 0.0f,  pillarZ },
    };

    for (int i = 0; i < 4; i++)
    {
        StaticMeshAddCube(
            batch,
            (Vector3){
                pos.x + pillarOffsets[i].x,
                pos.y + TB_BODY_HEIGHT * 0.5f,
                pos.z + pillarOffsets[i].z
            },
            (Vector3){ 0.7f, TB_BODY_HEIGHT, 0.7f },
            TB_PILLAR_COLOR
        );
    }

    /* Entrance */
    float entranceZ = TB_HALF_D + 0.15f;

    StaticMeshAddCube(
        batch,
        (Vector3){ pos.x, pos.y + 3.75f, pos.z + entranceZ },
        (Vector3){ 9.0f, 7.5f, 1.0f },
        TB_GLASS_COLOR
    );

    /* Canopy above entrance */
    StaticMeshAddCube(
        batch,
        (Vector3){ pos.x, pos.y + 8.1f, pos.z + TB_HALF_D + 2.9f },
        (Vector3){ 12.0f, 0.6f, 4.5f },
        TB_CANOPY_COLOR
    );

    /* Roof slab */
    float roofY = TB_BODY_HEIGHT + 1.1f;
    StaticMeshAddCube(
        batch,
        (Vector3){ pos.x, pos.y + roofY, pos.z },
        (Vector3){ TB_WIDTH + 2.0f, 2.2f, TB_DEPTH + 2.0f },
        TB_ROOF_COLOR
    );

    /* Antenna */
    float antennaHeight = 18.0f;
    float antennaY = roofY + 1.1f + antennaHeight * 0.5f;
    StaticMeshAddCylinder(
        batch,
        (Vector3){ pos.x, pos.y + antennaY, pos.z },
        0.18f, 0.18f, antennaHeight,
        10,
        TB_ANTENNA_COLOR
    );

    /* Beacon lights near the antenna top */
    float lightY = antennaY + antennaHeight * 0.5f + 2.0f;
    for (int i = -1; i <= 1; i += 2)
    {
        StaticMeshAddSphere(
            batch,
            (Vector3){ pos.x + i * 2.5f, pos.y + lightY, pos.z },
            0.5f,
            TB_LIGHT_COLOR
        );
    }
}

/* -------------------------------------------------------------------
 * Interior: lobby floor, reception desk, side walls, elevator core,
 * repeating office floors (floor/ceiling/corridor/desks/chairs),
 * lobby columns.
 * ----------------------------------------------------------------- */
static void AddInterior(StaticMeshBatch *batch, Vector3 pos)
{
    float interiorW = TB_WIDTH  - 1.5f; /* inset from outer shell */
    float interiorD = TB_DEPTH  - 1.5f;

    /* Lobby floor */
    StaticMeshAddCube(
        batch,
        (Vector3){ pos.x, pos.y + 0.15f, pos.z },
        (Vector3){ interiorW, 0.25f, interiorD },
        TB_FLOOR_COLOR
    );

    /* Reception desk */
    StaticMeshAddCube(
        batch,
        (Vector3){ pos.x, pos.y + 0.6f, pos.z + 7.5f },
        (Vector3){ 6.0f, 1.2f, 1.2f },
        TB_WOOD_COLOR
    );

    /* Side walls of the lobby (two runs, left & right) */
    float sideWallX = interiorW * 0.5f - 0.15f;
    float sideWallSpan = 12.0f;

    float sideWallZ[2] = { -6.0f, 6.0f };
    for (int i = 0; i < 2; i++)
    {
        StaticMeshAddCube(
            batch,
            (Vector3){ pos.x - sideWallX, pos.y + 1.5f, pos.z + sideWallZ[i] },
            (Vector3){ 0.25f, 3.0f, sideWallSpan },
            TB_WALL_COLOR
        );

        StaticMeshAddCube(
            batch,
            (Vector3){ pos.x + sideWallX, pos.y + 1.5f, pos.z + sideWallZ[i] },
            (Vector3){ 0.25f, 3.0f, sideWallSpan },
            TB_WALL_COLOR
        );
    }

    /* Elevator core, runs full height */
    StaticMeshAddCube(
        batch,
        (Vector3){ pos.x, pos.y + TB_BODY_HEIGHT * 0.5f, pos.z },
        (Vector3){ 6.0f, TB_BODY_HEIGHT, 6.0f },
        TB_CONCRETE_COLOR
    );

    /* Office floors, stacked every 8 units up the shaft */
    float deskSideX = interiorW * 0.5f - 2.5f;
    float deskZOffsets[3] = { -8.0f, 0.0f, 8.0f };
    float deskSide[2] = { -deskSideX, deskSideX };

    for (float y = 6.0f; y < TB_BODY_HEIGHT - 4.0f; y += 8.0f)
    {
        /* Floor slab */
        StaticMeshAddCube(
            batch,
            (Vector3){ pos.x, pos.y + y, pos.z },
            (Vector3){ interiorW, 0.25f, interiorD },
            TB_FLOOR_COLOR
        );

        /* Ceiling slab */
        StaticMeshAddCube(
            batch,
            (Vector3){ pos.x, pos.y + y + 3.8f, pos.z },
            (Vector3){ interiorW, 0.25f, interiorD },
            TB_FLOOR_COLOR
        );

        /* Corridor strip flanking the elevator core */
        StaticMeshAddCube(
            batch,
            (Vector3){ pos.x, pos.y + y + 1.5f, pos.z },
            (Vector3){ 3.0f, 3.0f, interiorD - 2.0f },
            TB_FLOOR_COLOR
        );

        /* Offices: desks + chairs on both sides, three bays deep */
        for (int side = 0; side < 2; side++)
        {
            for (int zi = 0; zi < 3; zi++)
            {
                float sx = deskSide[side];
                float sz = deskZOffsets[zi];

                StaticMeshAddCube(
                    batch,
                    (Vector3){ pos.x + sx, pos.y + y + 0.8f, pos.z + sz },
                    (Vector3){ 1.7f, 0.12f, 0.85f },
                    TB_WOOD_COLOR
                );

                float chairX = sx + (sx > 0 ? -1.0f : 1.0f);

                StaticMeshAddCube(
                    batch,
                    (Vector3){ pos.x + chairX, pos.y + y + 0.4f, pos.z + sz },
                    (Vector3){ 0.45f, 0.55f, 0.45f },
                    TB_DARK_COLOR
                );
            }
        }
    }

    /* Lobby columns, four around the elevator core */
    float colX = 8.5f;
    float colZ = 8.5f;
    float colOffsets[4][2] = {
        { -colX, -colZ }, {  colX, -colZ },
        { -colX,  colZ }, {  colX,  colZ },
    };

    for (int i = 0; i < 4; i++)
    {
        StaticMeshAddCube(
            batch,
            (Vector3){
                pos.x + colOffsets[i][0],
                pos.y + 3.75f,
                pos.z + colOffsets[i][1]
            },
            (Vector3){ 0.7f, 7.5f, 0.7f },
            TB_PILLAR_COLOR
        );
    }
}

TowerBuilding CreateTowerBuilding(Vector3 position)
{
    TowerBuilding tower = { 0 };

    tower.position = position;
    tower.width    = TB_WIDTH;
    tower.depth    = TB_DEPTH;
    tower.height   = TB_BODY_HEIGHT;

    /* Rough vertex budget: exterior bands + interior floors, comfortably
     * fits in one growable batch; EnsureCapacity will resize if needed. */
    InitStaticMeshBatch(&tower.batch, 16384);

    AddExterior(&tower.batch, position);
    AddInterior(&tower.batch, position);

    /* Bakes everything into one Mesh + uploads to the GPU once. */
    UploadStaticMeshBatch(&tower.batch);

    return tower;
}

void DrawTowerBuilding(const TowerBuilding *tower)
{
    if (!tower)
        return;

    /* One draw call for the entire building. */
    DrawStaticMeshBatch(&tower->batch);
}

void UnloadTowerBuilding(TowerBuilding *tower)
{
    if (!tower)
        return;

    UnloadStaticMeshBatch(&tower->batch);
}
