#include "financialCity.h"
#include <math.h>

/* -------------------------------------------------------------------
 * Palette (vertex-colored, single default material -> one draw call)
 * ----------------------------------------------------------------- */
static const Color FC_GROUND_COLOR        = { 53,  92,  50,  255 };
static const Color FC_PLAZA_COLOR         = { 212, 206, 196, 255 };
static const Color FC_FOUNTAIN_COLOR      = { 120, 172, 200, 255 };
static const Color FC_ROAD_COLOR          = { 45,  45,  48,  255 };

static const Color FC_TOWER_GLASS_COLOR   = { 46,  76,  112, 220 };
static const Color FC_HOTEL_GLASS_COLOR   = { 96,  108, 128, 220 };
static const Color FC_ENTRANCE_GLASS      = { 150, 205, 225, 200 };
static const Color FC_ROOF_COLOR          = { 90,  90,  95,  255 };
static const Color FC_AC_COLOR            = { 120, 120, 125, 255 };

static const Color FC_STEEL_COLOR         = { 142, 146, 152, 255 };
static const Color FC_CONCRETE_COLOR      = { 128, 128, 132, 255 };

static const Color FC_TRUNK_COLOR         = { 96,  64,  42,  255 };
static const Color FC_FOLIAGE_COLOR       = { 46,  92,  46,  255 };

static const Color FC_LAMP_POLE_COLOR     = { 205, 208, 212, 255 };
static const Color FC_LAMP_LIGHT_COLOR    = { 250, 248, 235, 255 };

static const Color FC_BENCH_COLOR         = { 122, 82,  50,  255 };
static const Color FC_SCULPTURE_COLOR     = { 132, 132, 138, 255 };

/* Interior palette */
static const Color FC_MARBLE_FLOOR_COLOR  = { 227, 224, 216, 255 };
static const Color FC_FLOOR_TILE_COLOR    = { 200, 198, 192, 255 };
static const Color FC_ELEVATOR_CORE_COLOR = { 96,  98,  104, 255 };
static const Color FC_RECEPTION_COLOR     = { 92,  60,  40,  255 };
static const Color FC_RECEPTION_LIGHT     = { 132, 96,  62,  255 };
static const Color FC_COLUMN_COLOR        = { 236, 233, 226, 255 };
static const Color FC_COLUMN_LIGHT_COLOR  = { 216, 214, 208, 255 };
static const Color FC_CHANDELIER_COLOR    = { 232, 196, 112, 255 };
static const Color FC_CARPET_COLOR        = { 128, 26,  36,  255 };
static const Color FC_TELLER_COLOR        = { 78,  52,  32,  255 };

/* Interior tuning */
#define FC_LOBBY_CEIL       5.0f
#define FC_FLOOR_SPACING    10.0f
#define FC_FLOOR_SLAB_THICK 0.2f

/* -------------------------------------------------------------------
 * Small reusable dressing pieces
 * ----------------------------------------------------------------- */
static void AddRoad(StaticMeshBatch *batch, Vector3 pos, float sx, float sz)
{
    StaticMeshAddCube(batch, pos, (Vector3){ sx, 0.15f, sz }, FC_ROAD_COLOR);
}

static void AddFCTree(
    StaticMeshBatch *batch,
    Vector3 base,
    float trunkRadius,
    float trunkHeight,
    Color trunkColor,
    Color foliageColor
)
{
    StaticMeshAddCylinder(
        batch,
        (Vector3){ base.x, base.y + trunkHeight * 0.5f, base.z },
        trunkRadius, trunkRadius, trunkHeight, 8,
        trunkColor
    );

    StaticMeshAddSphere(
        batch,
        (Vector3){ base.x, base.y + trunkHeight + trunkRadius * 1.6f, base.z },
        trunkRadius * 2.4f,
        foliageColor
    );
}

static void AddPlanter(StaticMeshBatch *batch, Vector3 pos)
{
    StaticMeshAddCube(
        batch,
        (Vector3){ pos.x, pos.y + 0.4f, pos.z },
        (Vector3){ 4.0f, 0.8f, 4.0f },
        FC_CONCRETE_COLOR
    );

    AddFCTree(
        batch,
        (Vector3){ pos.x, pos.y + 0.8f, pos.z },
        0.35f, 4.6f,
        FC_TRUNK_COLOR, FC_FOLIAGE_COLOR
    );
}

static void AddLamp(StaticMeshBatch *batch, Vector3 base)
{
    StaticMeshAddCylinder(
        batch,
        (Vector3){ base.x, base.y + 3.5f, base.z },
        0.15f, 0.15f, 7.0f, 8,
        FC_LAMP_POLE_COLOR
    );

    StaticMeshAddSphere(
        batch,
        (Vector3){ base.x, base.y + 7.2f, base.z },
        0.4f,
        FC_LAMP_LIGHT_COLOR
    );
}

static void AddBench(StaticMeshBatch *batch, Vector3 pos)
{
    StaticMeshAddCube(batch, pos, (Vector3){ 3.0f, 0.4f, 1.0f }, FC_BENCH_COLOR);
}

/* -------------------------------------------------------------------
 * Elegant generic interior: marble/tile lobby, reception desk, two
 * flanking columns, a pendant light, an elevator core running the
 * full height, and slab "glimpses" of upper floors visible through
 * the curtain wall. Shared by every tower and office block so the
 * district reads as consistently furnished without per-building
 * bespoke work (bank HQ and hotel get their own richer interiors,
 * below).
 * ----------------------------------------------------------------- */
static void AddInteriorShell(
    StaticMeshBatch *batch,
    Vector3 pos,
    float w, float d, float h,
    float entranceZSign, /* +1 if entrance faces +Z, -1 if -Z */
    Color floorColor,
    Color deskColor,
    Color columnColor
)
{
    float innerW = w - 2.0f;
    float innerD = d - 2.0f;

    /* Lobby floor */
    StaticMeshAddCube(
        batch,
        (Vector3){ pos.x, pos.y + 0.12f, pos.z },
        (Vector3){ innerW, 0.24f, innerD },
        floorColor
    );

    /* Elevator core, full height */
    StaticMeshAddCube(
        batch,
        (Vector3){ pos.x, pos.y + h * 0.5f, pos.z },
        (Vector3){ w * 0.22f, h, d * 0.22f },
        FC_ELEVATOR_CORE_COLOR
    );

    /* Reception desk, set back from the entrance */
    float deskZ = entranceZSign * (d * 0.5f - 3.0f);

    StaticMeshAddCube(
        batch,
        (Vector3){ pos.x, pos.y + 0.6f, pos.z + deskZ },
        (Vector3){ w * 0.3f, 1.2f, 1.0f },
        deskColor
    );

    /* Flanking lobby columns */
    float colX = w * 0.28f;
    float colZ = deskZ + entranceZSign * 1.5f;

    StaticMeshAddCylinder(
        batch,
        (Vector3){ pos.x - colX, pos.y + FC_LOBBY_CEIL * 0.5f, pos.z + colZ },
        0.32f, 0.32f, FC_LOBBY_CEIL, 10,
        columnColor
    );

    StaticMeshAddCylinder(
        batch,
        (Vector3){ pos.x + colX, pos.y + FC_LOBBY_CEIL * 0.5f, pos.z + colZ },
        0.32f, 0.32f, FC_LOBBY_CEIL, 10,
        columnColor
    );

    /* Pendant light over the lobby */
    StaticMeshAddSphere(
        batch,
        (Vector3){ pos.x, pos.y + FC_LOBBY_CEIL - 0.3f, pos.z },
        0.3f,
        FC_CHANDELIER_COLOR
    );

    /* Glimpses of upper floors through the glass */
    for (float y = FC_LOBBY_CEIL + 4.0f; y < h - 4.0f; y += FC_FLOOR_SPACING)
    {
        StaticMeshAddCube(
            batch,
            (Vector3){ pos.x, pos.y + y, pos.z },
            (Vector3){ innerW, FC_FLOOR_SLAB_THICK, innerD },
            floorColor
        );
    }
}

/* -------------------------------------------------------------------
 * Generic skyscraper: body, roof, entrance, roof-mounted AC units,
 * plus the elegant interior shell above.
 * ----------------------------------------------------------------- */
static void AddTowerBuilding(
    StaticMeshBatch *batch,
    Vector3 pos,
    float width, float depth, float height,
    Color bodyColor
)
{
    /* Main core */
    StaticMeshAddCube(
        batch,
        (Vector3){ pos.x, pos.y + height * 0.5f, pos.z },
        (Vector3){ width, height, depth },
        bodyColor
    );

    /* Roof */
    StaticMeshAddCube(
        batch,
        (Vector3){ pos.x, pos.y + height + 0.5f, pos.z },
        (Vector3){ width + 1.0f, 1.0f, depth + 1.0f },
        FC_ROOF_COLOR
    );

    /* Entrance */
    StaticMeshAddCube(
        batch,
        (Vector3){ pos.x, pos.y + 2.5f, pos.z + depth * 0.5f + 1.0f },
        (Vector3){ width * 0.6f, 5.0f, depth + 2.0f },
        FC_ENTRANCE_GLASS
    );

    /* Roof equipment */
    for (int i = -1; i <= 1; i++)
    {
        StaticMeshAddCube(
            batch,
            (Vector3){ pos.x + i * 3.5f, pos.y + height + 1.1f, pos.z },
            (Vector3){ 2.5f, 1.2f, 2.5f },
            FC_AC_COLOR
        );
    }

    AddInteriorShell(
        batch, pos, width, depth, height,
        1.0f,
        FC_MARBLE_FLOOR_COLOR, FC_RECEPTION_COLOR, FC_COLUMN_COLOR
    );
}

/* -------------------------------------------------------------------
 * Generic office building: body, roof, plus the elegant interior
 * shell above (lighter palette than the towers).
 * ----------------------------------------------------------------- */
static void AddOfficeBuilding(
    StaticMeshBatch *batch,
    Vector3 pos,
    float width, float depth, float height
)
{
    StaticMeshAddCube(
        batch,
        (Vector3){ pos.x, pos.y + height * 0.5f, pos.z },
        (Vector3){ width, height, depth },
        FC_STEEL_COLOR
    );

    StaticMeshAddCube(
        batch,
        (Vector3){ pos.x, pos.y + height + 0.4f, pos.z },
        (Vector3){ width + 0.6f, 0.8f, depth + 0.6f },
        FC_CONCRETE_COLOR
    );

    AddInteriorShell(
        batch, pos, width, depth, height,
        1.0f,
        FC_FLOOR_TILE_COLOR, FC_RECEPTION_LIGHT, FC_COLUMN_LIGHT_COLOR
    );
}

/* -------------------------------------------------------------------
 * Bank Headquarters: office block + colonnaded portico outside, and
 * a grand marble hall inside -- teller counter, two rows of columns,
 * a chandelier, a mezzanine overlook, and its own elevator core.
 * ----------------------------------------------------------------- */
static void AddBankHeadquarters(StaticMeshBatch *batch, Vector3 pos)
{
    const float w = 34.0f, d = 26.0f, h = 44.0f;

    /* Body + roof */
    StaticMeshAddCube(
        batch,
        (Vector3){ pos.x, pos.y + h * 0.5f, pos.z },
        (Vector3){ w, h, d },
        FC_STEEL_COLOR
    );

    StaticMeshAddCube(
        batch,
        (Vector3){ pos.x, pos.y + h + 0.4f, pos.z },
        (Vector3){ w + 0.6f, 0.8f, d + 0.6f },
        FC_CONCRETE_COLOR
    );

    /* Front portico */
    StaticMeshAddCube(
        batch,
        (Vector3){ pos.x, pos.y + 5.0f, pos.z + 17.0f },
        (Vector3){ 20.0f, 5.0f, 8.0f },
        FC_CONCRETE_COLOR
    );

    for (int i = -3; i <= 3; i += 2)
    {
        StaticMeshAddCylinder(
            batch,
            (Vector3){ pos.x + i * 2.2f, pos.y + 2.5f, pos.z + 15.0f },
            0.6f, 0.6f, 5.0f, 10,
            FC_COLUMN_LIGHT_COLOR
        );
    }

    /* Grand marble hall floor */
    StaticMeshAddCube(
        batch,
        (Vector3){ pos.x, pos.y + 0.15f, pos.z },
        (Vector3){ w - 3.0f, 0.3f, d - 3.0f },
        FC_MARBLE_FLOOR_COLOR
    );

    /* Teller counter */
    StaticMeshAddCube(
        batch,
        (Vector3){ pos.x, pos.y + 0.9f, pos.z - 6.0f },
        (Vector3){ w * 0.5f, 1.8f, 1.4f },
        FC_TELLER_COLOR
    );

    /* Colonnade flanking the hall */
    for (float cz = -9.0f; cz <= 9.0f; cz += 6.0f)
    {
        StaticMeshAddCylinder(
            batch,
            (Vector3){ pos.x - (w * 0.5f - 2.5f), pos.y + 4.0f, pos.z + cz },
            0.5f, 0.5f, 8.0f, 12,
            FC_COLUMN_COLOR
        );

        StaticMeshAddCylinder(
            batch,
            (Vector3){ pos.x + (w * 0.5f - 2.5f), pos.y + 4.0f, pos.z + cz },
            0.5f, 0.5f, 8.0f, 12,
            FC_COLUMN_COLOR
        );
    }

    /* Grand chandelier */
    StaticMeshAddSphere(
        batch,
        (Vector3){ pos.x, pos.y + 8.0f, pos.z },
        0.6f,
        FC_CHANDELIER_COLOR
    );

    /* Mezzanine overlooking the hall */
    StaticMeshAddCube(
        batch,
        (Vector3){ pos.x, pos.y + 9.0f, pos.z - 6.0f },
        (Vector3){ w - 6.0f, 0.25f, 8.0f },
        FC_MARBLE_FLOOR_COLOR
    );

    /* Elevator core serving the upper office floors */
    StaticMeshAddCube(
        batch,
        (Vector3){ pos.x, pos.y + h * 0.5f, pos.z },
        (Vector3){ 6.0f, h, 5.0f },
        FC_ELEVATOR_CORE_COLOR
    );

    /* Upper-floor glimpses */
    for (float y = 14.0f; y < h - 4.0f; y += 10.0f)
    {
        StaticMeshAddCube(
            batch,
            (Vector3){ pos.x, pos.y + y, pos.z },
            (Vector3){ w - 3.0f, 0.2f, d - 3.0f },
            FC_FLOOR_TILE_COLOR
        );
    }
}

/* -------------------------------------------------------------------
 * Luxury Hotel: tower body + entrance canopy outside, and a red
 * carpet lobby inside -- reception desk, lounge seating, a
 * chandelier, and slab glimpses of the guest-room floors above.
 * ----------------------------------------------------------------- */
static void AddHotel(StaticMeshBatch *batch, Vector3 pos)
{
    const float w = 24.0f, d = 30.0f, h = 58.0f;

    /* Body */
    StaticMeshAddCube(
        batch,
        (Vector3){ pos.x, pos.y + h * 0.5f, pos.z },
        (Vector3){ w, h, d },
        FC_HOTEL_GLASS_COLOR
    );

    /* Roof */
    StaticMeshAddCube(
        batch,
        (Vector3){ pos.x, pos.y + h + 0.5f, pos.z },
        (Vector3){ w + 1.0f, 1.0f, d + 1.0f },
        FC_ROOF_COLOR
    );

    /* Entrance */
    StaticMeshAddCube(
        batch,
        (Vector3){ pos.x, pos.y + 2.5f, pos.z + d * 0.5f + 1.0f },
        (Vector3){ w * 0.6f, 5.0f, d + 2.0f },
        FC_ENTRANCE_GLASS
    );

    /* Roof equipment */
    for (int i = -1; i <= 1; i++)
    {
        StaticMeshAddCube(
            batch,
            (Vector3){ pos.x + i * 3.5f, pos.y + h + 1.1f, pos.z },
            (Vector3){ 2.5f, 1.2f, 2.5f },
            FC_AC_COLOR
        );
    }

    /* Entrance canopy */
    StaticMeshAddCube(
        batch,
        (Vector3){ pos.x, pos.y + 5.0f, pos.z + 20.0f },
        (Vector3){ 16.0f, 1.0f, 8.0f },
        FC_CONCRETE_COLOR
    );

    /* Marble lobby floor */
    StaticMeshAddCube(
        batch,
        (Vector3){ pos.x, pos.y + 0.12f, pos.z },
        (Vector3){ w - 2.0f, 0.24f, d - 2.0f },
        FC_MARBLE_FLOOR_COLOR
    );

    /* Red carpet runway to the entrance */
    StaticMeshAddCube(
        batch,
        (Vector3){ pos.x, pos.y + 0.15f, pos.z + d * 0.25f },
        (Vector3){ 3.0f, 0.02f, d * 0.5f },
        FC_CARPET_COLOR
    );

    /* Reception desk */
    StaticMeshAddCube(
        batch,
        (Vector3){ pos.x - w * 0.25f, pos.y + 0.6f, pos.z - d * 0.3f },
        (Vector3){ 4.0f, 1.2f, 1.0f },
        FC_RECEPTION_COLOR
    );

    /* Lounge seating */
    float seatOffsets[3] = { -4.0f, 0.0f, 4.0f };
    for (int i = 0; i < 3; i++)
    {
        StaticMeshAddCube(
            batch,
            (Vector3){ pos.x + seatOffsets[i], pos.y + 0.35f, pos.z - 2.0f },
            (Vector3){ 1.6f, 0.7f, 1.6f },
            FC_CARPET_COLOR
        );
    }

    /* Elevator core */
    StaticMeshAddCube(
        batch,
        (Vector3){ pos.x, pos.y + h * 0.5f, pos.z },
        (Vector3){ w * 0.22f, h, d * 0.22f },
        FC_ELEVATOR_CORE_COLOR
    );

    /* Grand chandelier */
    StaticMeshAddSphere(
        batch,
        (Vector3){ pos.x, pos.y + 6.5f, pos.z },
        0.55f,
        FC_CHANDELIER_COLOR
    );

    /* Guest-room floor glimpses */
    for (float y = 8.0f; y < h - 4.0f; y += 6.0f)
    {
        StaticMeshAddCube(
            batch,
            (Vector3){ pos.x, pos.y + y, pos.z },
            (Vector3){ w - 2.0f, 0.2f, d - 2.0f },
            FC_MARBLE_FLOOR_COLOR
        );
    }
}

/* -------------------------------------------------------------------
 * Assembly
 * ----------------------------------------------------------------- */
FinancialCity CreateFinancialCity(Vector3 position)
{
    FinancialCity city = { 0 };

    city.position = position;
    city.groundSize = 320.0f;

    /* Whole district: exterior + interior for ~21 buildings, roads,
     * trees, lamps, benches, sculptures. Batch grows automatically
     * (EnsureCapacity doubles) if this initial guess runs short. */
    InitStaticMeshBatch(&city.batch, 65536);
    StaticMeshBatch *b = &city.batch;

    /* Ground */
    StaticMeshAddCube(
        b,
        (Vector3){ position.x, position.y + 0.0005f, position.z },
        (Vector3){ 320.0f, 0.071f, 320.0f },
        FC_GROUND_COLOR
    );

    /* Central plaza */
    StaticMeshAddCylinder(
        b,
        (Vector3){ position.x, position.y + 0.02f, position.z },
        24.0f, 24.0f, 0.4f, 40,
        FC_PLAZA_COLOR
    );

    /* Fountain */
    StaticMeshAddCylinder(
        b,
        (Vector3){ position.x, position.y + 2.35f, position.z },
        7.0f, 7.0f, 5.7f, 32,
        FC_FOUNTAIN_COLOR
    );

    /* Roads: main boulevard + secondary cross streets */
    AddRoad(b, (Vector3){ position.x, position.y + 0.01f, position.z }, 300.0f, 24.0f);
    AddRoad(b, (Vector3){ position.x, position.y + 0.01f, position.z }, 24.0f, 300.0f);
    AddRoad(b, (Vector3){ position.x, position.y + 0.01f, position.z + 95.0f }, 300.0f, 18.0f);
    AddRoad(b, (Vector3){ position.x, position.y + 0.01f, position.z - 95.0f }, 300.0f, 18.0f);
    AddRoad(b, (Vector3){ position.x + 95.0f, position.y + 0.01f, position.z }, 18.0f, 300.0f);
    AddRoad(b, (Vector3){ position.x - 95.0f, position.y + 0.01f, position.z }, 18.0f, 300.0f);

    /* Corner towers A/B/C/D */
    AddTowerBuilding(b, (Vector3){ position.x - 70.0f, position.y, position.z - 70.0f }, 28.0f, 28.0f, 92.0f,  FC_TOWER_GLASS_COLOR);
    AddTowerBuilding(b, (Vector3){ position.x + 70.0f, position.y, position.z - 70.0f }, 24.0f, 24.0f, 118.0f, FC_TOWER_GLASS_COLOR);
    AddTowerBuilding(b, (Vector3){ position.x - 70.0f, position.y, position.z + 70.0f }, 26.0f, 26.0f, 84.0f,  FC_TOWER_GLASS_COLOR);
    AddTowerBuilding(b, (Vector3){ position.x + 70.0f, position.y, position.z + 70.0f }, 30.0f, 30.0f, 128.0f, FC_TOWER_GLASS_COLOR);

    /* Office ring */
    AddOfficeBuilding(b, (Vector3){ position.x - 110.0f, position.y, position.z - 18.0f }, 18.0f, 16.0f, 26.0f);
    AddOfficeBuilding(b, (Vector3){ position.x - 55.0f,  position.y, position.z + 40.0f }, 20.0f, 18.0f, 32.0f);
    AddOfficeBuilding(b, (Vector3){ position.x + 55.0f,  position.y, position.z + 40.0f }, 18.0f, 16.0f, 28.0f);
    AddOfficeBuilding(b, (Vector3){ position.x + 110.0f, position.y, position.z - 18.0f }, 20.0f, 18.0f, 30.0f);
    AddOfficeBuilding(b, (Vector3){ position.x - 112.0f, position.y, position.z + 18.0f }, 18.0f, 16.0f, 30.0f);
    AddOfficeBuilding(b, (Vector3){ position.x - 18.0f,  position.y, position.z + 112.0f }, 20.0f, 18.0f, 34.0f);
    AddOfficeBuilding(b, (Vector3){ position.x + 18.0f,  position.y, position.z + 112.0f }, 18.0f, 16.0f, 28.0f);
    AddOfficeBuilding(b, (Vector3){ position.x + 112.0f, position.y, position.z + 18.0f }, 20.0f, 18.0f, 32.0f);

    /* Plaza-facing offices */
    AddOfficeBuilding(b, (Vector3){ position.x - 32.0f, position.y, position.z - 8.0f },  14.0f, 14.0f, 18.0f);
    AddOfficeBuilding(b, (Vector3){ position.x + 32.0f, position.y, position.z - 8.0f },  14.0f, 14.0f, 18.0f);
    AddOfficeBuilding(b, (Vector3){ position.x - 35.0f, position.y, position.z + 35.0f }, 14.0f, 14.0f, 20.0f);
    AddOfficeBuilding(b, (Vector3){ position.x + 35.0f, position.y, position.z + 35.0f }, 14.0f, 14.0f, 20.0f);

    /* Corner buildings */
    const float cornerX[4] = { -135.0f, 135.0f, -135.0f, 135.0f };
    const float cornerZ[4] = { -135.0f, -135.0f, 135.0f, 135.0f };

    for (int i = 0; i < 4; i++)
    {
        AddOfficeBuilding(
            b,
            (Vector3){ position.x + cornerX[i], position.y, position.z + cornerZ[i] },
            16.0f, 16.0f, 22.0f
        );
    }

    /* Bank Headquarters + Luxury Hotel */
    AddBankHeadquarters(b, (Vector3){ position.x - 105.0f, position.y, position.z - 105.0f });
    AddHotel(b, (Vector3){ position.x + 105.0f, position.y, position.z - 105.0f });

    /* Decorative planters + trees around the plaza */
    for (float x = -24.0f; x <= 24.0f; x += 16.0f)
    {
        for (float z = -24.0f; z <= 24.0f; z += 16.0f)
        {
            AddPlanter(b, (Vector3){ position.x + x, position.y, position.z + z });
        }
    }

    /* Boulevard trees along the main roads */
    for (float i = -130.0f; i <= 130.0f; i += 20.0f)
    {
        if (fabsf(i) < 30.0f)
            continue;

        AddFCTree(b, (Vector3){ position.x - 12.0f, position.y, position.z + i }, 1.0f, 8.0f, FC_TRUNK_COLOR, FC_FOLIAGE_COLOR);
        AddFCTree(b, (Vector3){ position.x + 12.0f, position.y, position.z + i }, 1.0f, 8.0f, FC_TRUNK_COLOR, FC_FOLIAGE_COLOR);
        AddFCTree(b, (Vector3){ position.x + i, position.y, position.z - 12.0f }, 1.0f, 8.0f, FC_TRUNK_COLOR, FC_FOLIAGE_COLOR);
        AddFCTree(b, (Vector3){ position.x + i, position.y, position.z + 12.0f }, 1.0f, 8.0f, FC_TRUNK_COLOR, FC_FOLIAGE_COLOR);
    }

    /* Decorative sculptures. Note: staticMesh.c's cube primitive is
     * axis-aligned only (no rotation matrix support), so the 45-degree
     * yaw from the original JS version is omitted here. */
    for (int i = -2; i <= 2; i++)
    {
        StaticMeshAddCube(
            b,
            (Vector3){ position.x + i * 12.0f, position.y + 1.5f, position.z - 40.0f },
            (Vector3){ 3.0f, 3.0f, 3.0f },
            FC_SCULPTURE_COLOR
        );
    }

    /* Plaza lamps */
    for (int i = 0; i < 8; i++)
    {
        float a = (2.0f * PI / 8.0f) * (float)i;

        Vector3 base = {
            position.x + cosf(a) * 18.0f,
            position.y,
            position.z + sinf(a) * 18.0f
        };

        AddLamp(b, base);
    }

    /* Benches */
    for (int i = -2; i <= 2; i++)
    {
        AddBench(b, (Vector3){ position.x + i * 8.0f, position.y + 0.4f, position.z + 28.0f });
    }

    /* Bakes everything into one Mesh + uploads to the GPU once. */
    UploadStaticMeshBatch(&city.batch);

    return city;
}

void DrawFinancialCity(const FinancialCity *city)
{
    if (!city)
        return;

    /* One draw call for the entire district. */
    DrawStaticMeshBatch(&city->batch);
}

void UnloadFinancialCity(FinancialCity *city)
{
    if (!city)
        return;

    UnloadStaticMeshBatch(&city->batch);
}
