#include "warehouse.h"
#include "raymath.h"
#include <math.h>

static const Color WAREHOUSE_WALL      = { 170, 170, 165, 255 };
static const Color WAREHOUSE_CONCRETE  = { 125, 125, 120, 255 };
static const Color WAREHOUSE_FLOOR     = { 105, 105, 100, 255 };
static const Color WAREHOUSE_ROOF      = { 75,  78,  82,  255 };
static const Color WAREHOUSE_METAL     = { 90,  95, 100, 255 };
static const Color WAREHOUSE_WOOD      = { 130, 85, 45, 255 };
static const Color WAREHOUSE_PARKING   = { 85,  85, 82, 255 };
static const Color WAREHOUSE_LINE      = { 220, 220, 205, 255 };

/* ------------------------------------------------------------------------- */
/* Small helpers                                                             */
/* ------------------------------------------------------------------------- */

static void DrawBoxAt(Vector3 center, float width, float height, float depth,
                      Color color)
{
    DrawCube(center, width, height, depth, color);
}

static void DrawPallet(Vector3 basePos, int boxCount)
{
    /* Pallet */
    DrawBoxAt(
        (Vector3){ basePos.x, basePos.y + 0.18f, basePos.z },
        1.8f, 0.35f, 1.2f,
        WAREHOUSE_WOOD
    );

    /* Stacked goods: 2 boxes per layer, matching the JS layout. */
    for (int i = 0; i < boxCount; ++i) {
        int row = i % 2;
        int layer = i / 2;

        Vector3 boxPos = {
            basePos.x - 0.45f + row * 0.9f,
            basePos.y + 0.70f + layer * 0.82f,
            basePos.z
        };

        DrawBoxAt(boxPos, 0.75f, 0.72f, 1.0f, WAREHOUSE_WOOD);
    }
}

static void DrawStorageCrate(Vector3 position)
{
    DrawBoxAt(position, 2.4f, 2.4f, 2.4f, WAREHOUSE_WOOD);

    /* Simple crate cross-bracing. */
    DrawCubeWires(
        position,
        2.4f, 2.4f, 2.4f,
        WAREHOUSE_CONCRETE
    );
}


static void DrawSecurityWalls(void)
{
    /*
     * The JS version uses repeated/scaled BoxGeometry pieces for the
     * security perimeter. Here they are represented directly with cubes.
     */

    const float wallH = 2.35f;
    const float wallT = 0.45f;
    const float wallW = 72.0f;
    const float wallD = 66.0f;
    const float wallCenterZ = 7.0f;

    /* Back security wall */
    for (float xx = -wallW / 2.0f; xx < wallW / 2.0f; xx += 4.0f) {
        DrawBoxAt(
            (Vector3){
                xx + 17.5f,
                wallH / 2.0f,
                wallCenterZ + wallD / 2.0f
            },
            20.0f, wallH * 4.0f, wallT,
            WAREHOUSE_WALL
        );
    }

    /* Left security wall */
    DrawBoxAt(
        (Vector3){ -28.5f, wallH / 2.0f, -10.0f },
        wallT, wallH * 3.4f, 10.0f,
        WAREHOUSE_WALL
    );

    /* Right security wall */
    DrawBoxAt(
        (Vector3){ 59.5f, wallH / 2.0f, -10.0f },
        wallT, wallH * 3.4f, 10.0f,
        WAREHOUSE_WALL
    );
}

/* ------------------------------------------------------------------------- */
/* Public API                                                                */
/* ------------------------------------------------------------------------- */

Warehouse CreateWarehouse(Vector3 position)
{
    Warehouse warehouse = { 0 };
    warehouse.position = position;
    return warehouse;
}

void DrawWarehouse(const Warehouse *warehouse)
{
    if (!warehouse) return;

    /*
     * Draw everything in local warehouse coordinates by temporarily
     * translating every primitive with warehouse->position.
     *
     * The original JS dimensions:
     * W = 42, D = 28, H = 9, T = 0.4
     */
    const float W = 42.0f;
    const float D = 28.0f;
    const float H = 9.0f;
    const float T = 0.4f;

    const float HALF_W = W / 2.0f;
    const float HALF_D = D / 2.0f;
    const float FRONT_Z = -HALF_D;
    const float BACK_Z  = HALF_D;

    const Vector3 O = warehouse->position;

    /* ------------------------------------------------------------------ */
    /* FOUNDATION                                                         */
    /* ------------------------------------------------------------------ */

    DrawBoxAt(
        (Vector3){ O.x, O.y + 0.2f, O.z },
        W + 1.0f, 0.4f, D + 1.0f,
        WAREHOUSE_CONCRETE
    );

    /* ------------------------------------------------------------------ */
    /* FLOOR                                                              */
    /* ------------------------------------------------------------------ */

    DrawBoxAt(
        (Vector3){ O.x, O.y + 0.41f, O.z },
        W - 2.0f, 0.04f, D - 2.0f,
        WAREHOUSE_FLOOR
    );

    /* ------------------------------------------------------------------ */
    /* BACK WALL                                                          */
    /* ------------------------------------------------------------------ */

    DrawBoxAt(
        (Vector3){ O.x, O.y + H / 2.0f, O.z + BACK_Z },
        W, H, T,
        WAREHOUSE_WALL
    );

    /* ------------------------------------------------------------------ */
    /* SIDE WALLS                                                         */
    /* ------------------------------------------------------------------ */

    DrawBoxAt(
        (Vector3){ O.x - HALF_W, O.y + H / 2.0f, O.z },
        T, H, D,
        WAREHOUSE_WALL
    );

    DrawBoxAt(
        (Vector3){ O.x + HALF_W, O.y + H / 2.0f, O.z },
        T, H, D,
        WAREHOUSE_WALL
    );

    /* ------------------------------------------------------------------ */
    /* FRONT WALL FRAME                                                   */
    /* Large open loading area                                            */
    /* ------------------------------------------------------------------ */

    DrawBoxAt(
        (Vector3){ O.x - 19.0f, O.y + H / 2.0f, O.z + FRONT_Z },
        4.0f, H, T,
        WAREHOUSE_WALL
    );

    DrawBoxAt(
        (Vector3){ O.x + 19.0f, O.y + H / 2.0f, O.z + FRONT_Z },
        4.0f, H, T,
        WAREHOUSE_WALL
    );

    /* Center structural pillar */
    DrawBoxAt(
        (Vector3){ O.x, O.y + H / 2.0f, O.z + FRONT_Z },
        2.0f, H, T,
        WAREHOUSE_WALL
    );

    /* Front top beam */
    DrawBoxAt(
        (Vector3){ O.x, O.y + 8.0f, O.z + FRONT_Z },
        W, 2.0f, T,
        WAREHOUSE_WALL
    );

    /* ------------------------------------------------------------------ */
    /* LOADING SHUTTERS                                                   */
    /* ------------------------------------------------------------------ */

    for (int s = 0; s < 2; ++s) {
        float sx = (s == 0) ? -9.0f : 9.0f;

        DrawBoxAt(
            (Vector3){ O.x + sx, O.y + 3.55f, O.z + FRONT_Z - 0.25f },
            16.0f, 6.3f, 0.15f,
            WAREHOUSE_METAL
        );

        /* Shutter ribs */
        for (float yy = 1.2f; yy < 6.4f; yy += 0.65f) {
            DrawBoxAt(
                (Vector3){
                    O.x + sx,
                    O.y + yy,
                    O.z + FRONT_Z - 0.35f
                },
                15.6f, 0.08f, 0.08f,
                WAREHOUSE_CONCRETE
            );
        }
    }

    /* ------------------------------------------------------------------ */
    /* PERSONNEL DOOR                                                     */
    /* ------------------------------------------------------------------ */

    DrawBoxAt(
        (Vector3){ O.x + 19.5f, O.y + 2.25f, O.z + FRONT_Z - 0.3f },
        1.5f, 4.5f, 0.18f,
        WAREHOUSE_WOOD
    );

    /* ------------------------------------------------------------------ */
    /* ROOF                                                               */
    /* ------------------------------------------------------------------ */

    DrawBoxAt(
        (Vector3){ O.x, O.y + 9.15f, O.z },
        W + 1.0f, 0.45f, D + 1.0f,
        WAREHOUSE_ROOF
    );

    /* Roof edge */
    DrawBoxAt(
        (Vector3){ O.x, O.y + 9.55f, O.z + FRONT_Z },
        W + 1.5f, 0.55f, 0.35f,
        WAREHOUSE_ROOF
    );

    DrawBoxAt(
        (Vector3){ O.x, O.y + 9.55f, O.z + BACK_Z },
        W + 1.5f, 0.55f, 0.35f,
        WAREHOUSE_ROOF
    );

    /* ------------------------------------------------------------------ */
    /* LOADING DOCK                                                       */
    /* ------------------------------------------------------------------ */

    DrawBoxAt(
        (Vector3){ O.x, O.y + 0.45f, O.z + FRONT_Z - 2.0f },
        W - 6.0f, 0.45f, 4.0f,
        WAREHOUSE_CONCRETE
    );

    /* ------------------------------------------------------------------ */
    /* LOADING YARD                                                       */
    /* ------------------------------------------------------------------ */

    DrawBoxAt(
        (Vector3){ O.x, O.y + 0.025f, O.z + FRONT_Z - 12.0f },
        W - 6.0f, 0.05f, 18.0f,
        WAREHOUSE_PARKING
    );

    /* ------------------------------------------------------------------ */
    /* PARKING AREA                                                       */
    /* ------------------------------------------------------------------ */

    DrawBoxAt(
        (Vector3){ O.x + 32.0f, O.y + 0.03f, O.z },
        22.0f, 0.05f, 30.0f,
        WAREHOUSE_PARKING
    );

    /* Parking separator */
    DrawBoxAt(
        (Vector3){ O.x + 21.0f, O.y + 0.08f, O.z },
        0.5f, 0.16f, 30.0f,
        WAREHOUSE_CONCRETE
    );

    
    /* ------------------------------------------------------------------ */
    /* GOODS / PALLETS                                                    */
    /* ------------------------------------------------------------------ */

    DrawPallet((Vector3){ O.x - 14.0f, O.y, O.z + 7.0f }, 4);
    DrawPallet((Vector3){ O.x - 9.0f,  O.y, O.z + 7.0f }, 6);

    DrawPallet((Vector3){ O.x + 8.0f,  O.y, O.z + 7.0f }, 5);
    DrawPallet((Vector3){ O.x + 14.0f, O.y, O.z + 7.0f }, 4);

    DrawPallet((Vector3){ O.x - 14.0f, O.y, O.z - 5.0f }, 6);
    DrawPallet((Vector3){ O.x + 14.0f, O.y, O.z - 5.0f }, 5);

    /* ------------------------------------------------------------------ */
    /* LARGE STORAGE CRATES                                               */
    /* ------------------------------------------------------------------ */

    const Vector2 cratePositions[] = {
        { -5.0f, 5.0f },
        {  2.0f, 5.0f },
        { -5.0f, 0.0f },
        {  2.0f, 0.0f },
        {  9.0f, 0.0f }
    };

    for (unsigned int i = 0; i < sizeof(cratePositions) / sizeof(cratePositions[0]); ++i) {
        DrawStorageCrate(
            (Vector3){
                O.x + cratePositions[i].x,
                O.y + 1.5f,
                O.z + cratePositions[i].y
            }
        );
    }

   
    /* ------------------------------------------------------------------ */
    /* LOW CONCRETE SECURITY WALL                                         */
    /* ------------------------------------------------------------------ */

    const float wallH = 2.35f;
    const float wallT = 0.45f;
    const float wallW = 72.0f;
    const float wallD = 66.0f;
    const float wallCenterZ = 7.0f;

    for (float xx = -wallW / 2.0f; xx < wallW / 2.0f; xx += 4.0f) {
        DrawBoxAt(
            (Vector3){
                O.x + xx + 17.5f,
                O.y + wallH / 2.0f,
                O.z + wallCenterZ + wallD / 2.0f
            },
            20.0f, wallH * 4.0f, wallT,
            WAREHOUSE_WALL
        );
    }

    DrawBoxAt(
        (Vector3){ O.x - 28.5f, O.y + wallH / 2.0f, O.z  },
        wallT, wallH * 3.4f, 80.0f,
        WAREHOUSE_WALL
    );

    DrawBoxAt(
        (Vector3){ O.x + 59.5f, O.y + wallH / 2.0f, O.z },
        wallT, wallH * 3.4f, 80.0f,
        WAREHOUSE_WALL
    );
}

void UnloadWarehouse(Warehouse *warehouse)
{
    (void)warehouse;
}
