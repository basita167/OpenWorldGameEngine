

#include "bank.h"
#include "staticMesh.h"
#include "raymath.h"
#include "rlgl.h"
#include <math.h>

//===========================================================
// Palette
//===========================================================

static Color WALL      = (Color){232,228,220,255};
static Color TRIM      = (Color){182,176,166,255};
static Color GLASS     = (Color){110,170,215,180};
static Color ROOF      = (Color){58,60,66,255};
static Color FLOOR     = (Color){120,120,125,255};
static Color DARK      = (Color){45,45,48,255};
static Color BANKGOLD  = (Color){220,185,60,255};
static Color CONCRETE  = (Color){170,170,170,255};
static Color ROAD      = (Color){41,41,41,255};

static Color SOFA_FABRIC  = (Color){70,84,96,255};
static Color SOFA_CUSHION = (Color){196,150,90,255};
static Color RUG          = (Color){96,40,42,255};

//===========================================================
// Batches
//===========================================================

// Everything solid: walls, floors, roof, furniture, columns...
static StaticMeshBatch g_bankOpaque;

// Anything that needs alpha blending: windows, the entrance door,
// teller/ATM screens, the coffee table top.
static StaticMeshBatch g_bankGlass;

//===========================================================
// Small reusable builders
//===========================================================

static void BuildGlassPanel(
    StaticMeshBatch *glass,
    float x, float y, float z,
    float w, float h
)
{
    StaticMeshAddCube(glass, (Vector3){x,y,z}, (Vector3){w,h,0.14f}, GLASS);
}

static void BuildColumn(StaticMeshBatch *opaque, float x, float y, float z)
{
    StaticMeshAddCylinder(
        opaque, (Vector3){x, y+3.0f, z},
        0.42f, 0.42f, 6.0f, 16, TRIM
    );

    StaticMeshAddCube(
        opaque, (Vector3){x, y+6.25f, z},
        (Vector3){0.95f, 0.45f, 0.95f}, CONCRETE
    );

    StaticMeshAddCube(
        opaque, (Vector3){x, y-0.1f, z},
        (Vector3){1.05f, 0.25f, 1.05f}, CONCRETE
    );
}

static void BuildLight(StaticMeshBatch *opaque, float x, float y, float z)
{
    StaticMeshAddSphere(opaque, (Vector3){x,y,z}, 0.28f, RAYWHITE);
}

//---------------------------------------------------------
// Teller Counter
//---------------------------------------------------------

static void BuildTellerCounter(
    StaticMeshBatch *opaque, StaticMeshBatch *glass,
    float x, float z
)
{
    StaticMeshAddCube(opaque, (Vector3){x,1.15f,z}, (Vector3){6.0f,1.2f,0.8f}, DARK);
    StaticMeshAddCube(opaque, (Vector3){x,1.85f,z-0.15f}, (Vector3){6.0f,0.35f,1.4f}, WALL);
    BuildGlassPanel(glass, x, 2.55f, z+0.25f, 5.3f, 1.4f);
    StaticMeshAddCube(opaque, (Vector3){x,2.0f,z+0.2f}, (Vector3){5.3f,0.08f,0.12f}, BANKGOLD);
}

//---------------------------------------------------------
// ATM
//---------------------------------------------------------

static void BuildATM(
    StaticMeshBatch *opaque, StaticMeshBatch *glass,
    float x, float z
)
{
    StaticMeshAddCube(opaque, (Vector3){x,1.0f,z}, (Vector3){1.2f,2.0f,0.6f}, CONCRETE);
    BuildGlassPanel(glass, x, 1.55f, z-0.32f, 0.55f, 0.40f);
    StaticMeshAddCube(opaque, (Vector3){x,1.10f,z-0.34f}, (Vector3){0.45f,0.08f,0.25f}, TRIM);
}

//---------------------------------------------------------
// Queue Barrier
//---------------------------------------------------------

static void BuildQueueBarrier(StaticMeshBatch *opaque, float x, float z)
{
    StaticMeshAddCylinder(opaque, (Vector3){x,0.5f,z}, 0.08f,0.08f,1.0f,16, BANKGOLD);
    StaticMeshAddCylinder(opaque, (Vector3){x+2.2f,0.5f,z}, 0.08f,0.08f,1.0f,16, BANKGOLD);

    StaticMeshAddBranch(
        opaque,
        (Vector3){x, 0.5f, z},
        (Vector3){x + 2.2f, 0.5f, z},
        0.04f, 0.04f, 12, BANKGOLD
    );
}

//---------------------------------------------------------
// Office Desk (floorY lifts the whole desk+chair onto the
// correct floor slab -- previously desks on floors 2 & 3
// were built at ground-floor height regardless of which
// floor they were placed on)
//---------------------------------------------------------

static void BuildOfficeDesk(
    StaticMeshBatch *opaque,
    float x, float floorY, float z
)
{
    StaticMeshAddCube(opaque, (Vector3){x,1.25f+floorY,z}, (Vector3){3.0f,0.15f,1.2f}, DARK);

    const float lx = 1.35f;
    const float lz = 0.50f;

    StaticMeshAddCube(opaque, (Vector3){x-lx,0.6f+floorY,z-lz}, (Vector3){0.12f,1.2f,0.12f}, TRIM);
    StaticMeshAddCube(opaque, (Vector3){x+lx,0.6f+floorY,z-lz}, (Vector3){0.12f,1.2f,0.12f}, TRIM);
    StaticMeshAddCube(opaque, (Vector3){x-lx,0.6f+floorY,z+lz}, (Vector3){0.12f,1.2f,0.12f}, TRIM);
    StaticMeshAddCube(opaque, (Vector3){x+lx,0.6f+floorY,z+lz}, (Vector3){0.12f,1.2f,0.12f}, TRIM);

    StaticMeshAddCube(opaque, (Vector3){x,0.65f+floorY,z+1.5f}, (Vector3){0.75f,0.12f,0.75f}, DARK);
    StaticMeshAddCube(opaque, (Vector3){x,1.10f+floorY,z+2.0f}, (Vector3){0.75f,0.90f,0.10f}, DARK);
}

//---------------------------------------------------------
// Lounge: sofas facing each other + a glass-top coffee table
// (new)
//---------------------------------------------------------

static void BuildSofa(
    StaticMeshBatch *opaque,
    float x, float z,
    float facing // +1 = backrest toward -z, -1 = backrest toward +z
)
{
    StaticMeshAddCube(opaque, (Vector3){x,0.35f,z}, (Vector3){2.4f,0.5f,0.9f}, SOFA_FABRIC);

    StaticMeshAddCube(
        opaque,
        (Vector3){x, 0.75f, z - 0.45f*facing},
        (Vector3){2.4f, 0.7f, 0.2f},
        SOFA_FABRIC
    );

    StaticMeshAddCube(opaque, (Vector3){x-1.15f,0.55f,z}, (Vector3){0.2f,0.6f,0.9f}, SOFA_FABRIC);
    StaticMeshAddCube(opaque, (Vector3){x+1.15f,0.55f,z}, (Vector3){0.2f,0.6f,0.9f}, SOFA_FABRIC);

    // Cushions
    StaticMeshAddCube(
        opaque,
        (Vector3){x-0.55f, 0.62f, z + 0.05f*facing},
        (Vector3){1.0f, 0.15f, 0.7f},
        SOFA_CUSHION
    );
    StaticMeshAddCube(
        opaque,
        (Vector3){x+0.55f, 0.62f, z + 0.05f*facing},
        (Vector3){1.0f, 0.15f, 0.7f},
        SOFA_CUSHION
    );

    // Legs
    const float lx = 1.0f, lz = 0.35f;
    StaticMeshAddCube(opaque, (Vector3){x-lx,0.14f,z-lz}, (Vector3){0.1f,0.28f,0.1f}, TRIM);
    StaticMeshAddCube(opaque, (Vector3){x+lx,0.14f,z-lz}, (Vector3){0.1f,0.28f,0.1f}, TRIM);
    StaticMeshAddCube(opaque, (Vector3){x-lx,0.14f,z+lz}, (Vector3){0.1f,0.28f,0.1f}, TRIM);
    StaticMeshAddCube(opaque, (Vector3){x+lx,0.14f,z+lz}, (Vector3){0.1f,0.28f,0.1f}, TRIM);
}

static void BuildLounge(
    StaticMeshBatch *opaque, StaticMeshBatch *glass,
    float x, float z
)
{
    // Area rug under the whole seating group
    StaticMeshAddCube(opaque, (Vector3){x,0.02f,z}, (Vector3){4.4f,0.03f,6.4f}, RUG);

    BuildSofa(opaque, x, z - 2.6f, +1.0f);
    BuildSofa(opaque, x, z + 2.6f, -1.0f);

    // Glass-top coffee table between them
    const float legx = 0.7f, legz = 0.35f, legY = 0.25f;
    StaticMeshAddCube(opaque, (Vector3){x-legx,legY,z-legz}, (Vector3){0.08f,0.5f,0.08f}, TRIM);
    StaticMeshAddCube(opaque, (Vector3){x+legx,legY,z-legz}, (Vector3){0.08f,0.5f,0.08f}, TRIM);
    StaticMeshAddCube(opaque, (Vector3){x-legx,legY,z+legz}, (Vector3){0.08f,0.5f,0.08f}, TRIM);
    StaticMeshAddCube(opaque, (Vector3){x+legx,legY,z+legz}, (Vector3){0.08f,0.5f,0.08f}, TRIM);

    BuildGlassPanel(glass, x, 0.52f, z, 1.6f, 0.06f);
}

//===========================================================
// Vault
//===========================================================

static void BuildBankVault(StaticMeshBatch *opaque)
{
    StaticMeshAddCube(opaque, (Vector3){17.0f,2.5f,-17.0f}, (Vector3){12.0f,5.0f,0.5f}, TRIM);
    StaticMeshAddCube(opaque, (Vector3){23.0f,2.5f,-12.0f}, (Vector3){0.5f,5.0f,10.0f}, TRIM);
    StaticMeshAddCube(opaque, (Vector3){11.0f,2.5f,-12.0f}, (Vector3){0.5f,5.0f,10.0f}, TRIM);

    StaticMeshAddCube(opaque, (Vector3){17.0f,2.25f,-17.3f}, (Vector3){4.0f,4.5f,0.8f}, CONCRETE);
    StaticMeshAddCube(opaque, (Vector3){17.0f,2.8f,-11.8f}, (Vector3){7.0f,5.5f,0.7f}, CONCRETE);

    StaticMeshAddCylinder(opaque, (Vector3){17.0f,2.3f,-17.82f}, 0.65f,0.65f,0.12f,24, BANKGOLD);
    StaticMeshAddCylinder(opaque, (Vector3){17.0f,2.3f,-17.78f}, 0.45f,0.45f,0.15f,24, CONCRETE);

    StaticMeshAddSphere(opaque, (Vector3){17.0f,2.3f,-17.65f}, 0.18f, BANKGOLD);
}

//===========================================================
// Security Room
//===========================================================

static void BuildSecurityRoom(StaticMeshBatch *opaque, StaticMeshBatch *glass)
{
    StaticMeshAddCube(opaque, (Vector3){-17.0f,2.25f,-17.0f}, (Vector3){10.0f,4.5f,0.4f}, TRIM);

    BuildOfficeDesk(opaque, -17.0f, 0.0f, -13.0f);

    BuildGlassPanel(glass, -18.0f, 2.0f, -13.8f, 1.2f, 0.8f);
    BuildGlassPanel(glass, -16.0f, 2.0f, -13.8f, 1.2f, 0.8f);

    StaticMeshAddCube(opaque, (Vector3){-18.0f,1.45f,-13.55f}, (Vector3){0.18f,0.25f,0.18f}, DARK);
    StaticMeshAddCube(opaque, (Vector3){-16.0f,1.45f,-13.55f}, (Vector3){0.18f,0.25f,0.18f}, DARK);
}

//===========================================================
// Staircase
//===========================================================

static void BuildBankStairs(StaticMeshBatch *opaque)
{
    for (int i = 0; i < 10; i++)
    {
        StaticMeshAddCube(
            opaque,
            (Vector3){-27.0f, 0.25f + i*0.42f, 10.0f + i*1.05f},
            (Vector3){4.0f, 0.5f, 1.2f},
            WALL
        );
    }

    for (int i = 0; i < 10; i++)
    {
        StaticMeshAddCylinder(
            opaque,
            (Vector3){-29.0f, 0.5f + i*0.42f, 10.0f + i*1.05f},
            0.08f, 0.08f, 1.0f, 8, BANKGOLD
        );
    }

    for (int i = 0; i < 9; i++)
    {
        StaticMeshAddBranch(
            opaque,
            (Vector3){-29.0f, 1.0f  + i*0.42f, 10.0f  + i*1.05f},
            (Vector3){-29.0f, 1.42f + i*0.42f, 11.05f + i*1.05f},
            0.04f, 0.04f, 8, BANKGOLD
        );
    }

    StaticMeshAddCube(opaque, (Vector3){-27.0f,4.45f,20.8f}, (Vector3){6.0f,0.35f,4.0f}, FLOOR);
}

//===========================================================
// Second Floor
//===========================================================

static void BuildSecondFloor(StaticMeshBatch *opaque)
{
    const float floorY = 8.2f;
    const float deskY  = 8.4f; // slab top -- fixes desks rendering at ground height

    StaticMeshAddCube(opaque, (Vector3){0,floorY,0}, (Vector3){64.0f,0.35f,40.0f}, FLOOR);

    BuildOfficeDesk(opaque, -18.0f, deskY, -5.0f);
    BuildOfficeDesk(opaque,  -6.0f, deskY, -5.0f);
    BuildOfficeDesk(opaque,   7.0f, deskY, -5.0f);

    BuildOfficeDesk(opaque, -18.0f, deskY, 8.0f);
    BuildOfficeDesk(opaque,  -6.0f, deskY, 8.0f);
    BuildOfficeDesk(opaque,   7.0f, deskY, 8.0f);

    StaticMeshAddCube(opaque, (Vector3){12.0f,9.4f,-5.0f}, (Vector3){12.0f,0.35f,4.0f}, DARK);

    for (int i = -2; i <= 2; i++)
    {
        StaticMeshAddCube(opaque, (Vector3){12.0f + i*2.2f, 8.8f, -8.0f}, (Vector3){1.0f,0.18f,1.0f}, DARK);
        StaticMeshAddCube(opaque, (Vector3){12.0f + i*2.2f, 8.8f, -2.0f}, (Vector3){1.0f,0.18f,1.0f}, DARK);
    }

    BuildLight(opaque, -18.0f, 15.8f, -8.0f);
    BuildLight(opaque,   0.0f, 15.8f, -8.0f);
    BuildLight(opaque,  18.0f, 15.8f, -8.0f);

    BuildLight(opaque, -18.0f, 15.8f, 8.0f);
    BuildLight(opaque,   0.0f, 15.8f, 8.0f);
    BuildLight(opaque,  18.0f, 15.8f, 8.0f);
}

//===========================================================
// Third Floor
//===========================================================

static void BuildThirdFloor(StaticMeshBatch *opaque)
{
    StaticMeshAddCube(opaque, (Vector3){0,16.2f,0}, (Vector3){64.0f,0.35f,40.0f}, FLOOR);
    StaticMeshAddCube(opaque, (Vector3){0,16.45f,-5.0f}, (Vector3){20.0f,0.20f,14.0f}, DARK);

    BuildOfficeDesk(opaque, 0.0f, 16.6f, -5.0f);

    StaticMeshAddCube(opaque, (Vector3){0,17.0f,6.0f}, (Vector3){12.0f,0.25f,3.0f}, WALL);
    StaticMeshAddCube(opaque, (Vector3){18.0f,16.45f,4.0f}, (Vector3){18.0f,0.25f,12.0f}, DARK);

    BuildLight(opaque, -18.0f, 23.8f, -8.0f);
    BuildLight(opaque,   0.0f, 23.8f, -8.0f);
    BuildLight(opaque,  18.0f, 23.8f, -8.0f);
}

//===========================================================
// Sign
//===========================================================

static void BuildBankSign(StaticMeshBatch *opaque)
{
    StaticMeshAddCube(opaque, (Vector3){0,28.0f,-23.3f}, (Vector3){20.0f,4.0f,0.5f}, BLUE);
    StaticMeshAddCube(opaque, (Vector3){0,28.8f,-23.6f}, (Vector3){18.0f,0.25f,0.55f}, BANKGOLD);
    StaticMeshAddCube(opaque, (Vector3){-6.5f,28.0f,-23.7f}, (Vector3){2.8f,2.8f,0.2f}, BANKGOLD);
}

//===========================================================
// Entrance -- simplified to a single frameless glass door
// (previous version had a canopy, two double dark doors,
// gold handles, and two separate flanking windows; now it's
// one clean glass opening under the canopy)
//===========================================================

static void BuildBankEntrance(StaticMeshBatch *opaque, StaticMeshBatch *glass)
{
    // Canopy
    StaticMeshAddCube(opaque, (Vector3){0,8.5f,-28.0f}, (Vector3){16.0f,0.5f,8.0f}, ROOF);

    BuildColumn(opaque, -7.0f, 0.0f, -27.0f);
    BuildColumn(opaque,  7.0f, 0.0f, -27.0f);

    // One wide frameless glass door -- no dark double-doors, no side windows
    BuildGlassPanel(glass, 0.0f, 4.0f, -23.2f, 7.6f, 7.2f);

    // Minimal top/bottom trim only, so it still reads as an opening
    StaticMeshAddCube(opaque, (Vector3){0,0.05f,-23.2f}, (Vector3){7.8f,0.10f,0.06f}, BANKGOLD);
    StaticMeshAddCube(opaque, (Vector3){0,7.62f,-23.2f}, (Vector3){7.8f,0.12f,0.06f}, TRIM);

    // Single slim pull handle
    StaticMeshAddCube(opaque, (Vector3){1.3f,2.8f,-23.42f}, (Vector3){0.06f,1.0f,0.06f}, BANKGOLD);
}

//===========================================================
// Exterior shell (the ONE building shell -- 3 stories)
//===========================================================

static void BuildBankExterior(StaticMeshBatch *opaque, StaticMeshBatch *glass)
{
    StaticMeshAddCube(opaque, (Vector3){0,0,0}, (Vector3){70.0f,0.35f,46.0f}, FLOOR);

    // Front lower walls (gap between them is the entrance)
    StaticMeshAddCube(opaque, (Vector3){-22.0f,4.0f,-23.0f}, (Vector3){25.0f,8.0f,0.5f}, WALL);
    StaticMeshAddCube(opaque, (Vector3){ 22.0f,4.0f,-23.0f}, (Vector3){25.0f,8.0f,0.5f}, WALL);

    BuildGlassPanel(glass, -10.0f, 4.0f, -23.1f, 18.0f, 7.2f);
    BuildGlassPanel(glass,  10.0f, 4.0f, -23.1f, 18.0f, 7.2f);

    // Side walls
    StaticMeshAddCube(opaque, (Vector3){-35.0f,12.0f,0}, (Vector3){0.5f,24.0f,46.0f}, TRIM);
    StaticMeshAddCube(opaque, (Vector3){ 35.0f,12.0f,0}, (Vector3){0.5f,24.0f,46.0f}, TRIM);

    // Rear wall
    StaticMeshAddCube(opaque, (Vector3){0,12.0f,23.0f}, (Vector3){70.0f,24.0f,0.5f}, WALL);

    // Vertical marble columns, one row per story
    BuildColumn(opaque, -31.0f, 0.0f,  -23.8f);
    BuildColumn(opaque,  31.0f, 0.0f,  -23.8f);
    BuildColumn(opaque, -31.0f, 8.0f,  -23.8f);
    BuildColumn(opaque,  31.0f, 8.0f,  -23.8f);
    BuildColumn(opaque, -31.0f, 16.0f, -23.8f);
    BuildColumn(opaque,  31.0f, 16.0f, -23.8f);

    // Gold floor bands
    StaticMeshAddCube(opaque, (Vector3){0,8.0f,-23.4f}, (Vector3){70.0f,0.45f,0.8f}, BANKGOLD);
    StaticMeshAddCube(opaque, (Vector3){0,16.0f,-23.4f}, (Vector3){70.0f,0.45f,0.8f}, BANKGOLD);

    // Roof
    StaticMeshAddCube(opaque, (Vector3){0,24.4f,0}, (Vector3){72.0f,0.7f,48.0f}, ROOF);

    BuildBankEntrance(opaque, glass);
    BuildBankSign(opaque);
}

//===========================================================
// Front Plaza
//===========================================================

static void BuildBankPlaza(StaticMeshBatch *opaque)
{
    StaticMeshAddCube(opaque, (Vector3){0,-0.05f,-38.0f}, (Vector3){85.0f,0.25f,30.0f}, CONCRETE);
    StaticMeshAddCube(opaque, (Vector3){0, 0.10f,-38.0f}, (Vector3){18.0f,0.30f,30.0f}, WALL);
    StaticMeshAddCube(opaque, (Vector3){-9.0f,0.15f,-38.0f}, (Vector3){0.25f,0.32f,30.0f}, BANKGOLD);
    StaticMeshAddCube(opaque, (Vector3){ 9.0f,0.15f,-38.0f}, (Vector3){0.25f,0.32f,30.0f}, BANKGOLD);
}

//===========================================================
// Access Road
//===========================================================

static void BuildBankAccessRoad(StaticMeshBatch *opaque)
{
    StaticMeshAddCube(opaque, (Vector3){0,0.03f,-413.0f}, (Vector3){120.0f,0.08f,18.0f}, ROAD);
    StaticMeshAddCube(opaque, (Vector3){0,0.03f,-95.0f}, (Vector3){18.0f,0.08f,120.0f}, ROAD);

    for (int i = -55; i <= 55; i += 10)
    {
        StaticMeshAddCube(opaque, (Vector3){(float)i,0.05f,-413.0f}, (Vector3){4.0f,0.02f,0.35f}, RAYWHITE);
    }

    for (int i = -55; i <= 55; i += 10)
    {
        StaticMeshAddCube(opaque, (Vector3){0,0.05f,-95.0f+(float)i}, (Vector3){0.35f,0.02f,4.0f}, RAYWHITE);
    }
}

//===========================================================
// Lobby (floor, carpet, teller line, queue, ATMs, reception,
// lounge, ceiling lights)
//===========================================================

static void BuildLobby(StaticMeshBatch *opaque, StaticMeshBatch *glass)
{
    StaticMeshAddCube(opaque, (Vector3){0,0.18f,0}, (Vector3){62.0f,0.25f,39.0f}, WALL);
    StaticMeshAddCube(opaque, (Vector3){0,0.35f,3.0f}, (Vector3){24.0f,0.06f,18.0f}, DARK);

    BuildTellerCounter(opaque, glass, -18.0f, 8.0f);
    BuildTellerCounter(opaque, glass,  -6.0f, 8.0f);
    BuildTellerCounter(opaque, glass,   6.0f, 8.0f);
    BuildTellerCounter(opaque, glass,  18.0f, 8.0f);

    BuildQueueBarrier(opaque, -20.0f, 2.0f);
    BuildQueueBarrier(opaque, -10.0f, 2.0f);
    BuildQueueBarrier(opaque,   0.0f, 2.0f);
    BuildQueueBarrier(opaque,  10.0f, 2.0f);

    BuildATM(opaque, glass, 27.0f, -8.0f);
    BuildATM(opaque, glass, 27.0f, -2.0f);
    BuildATM(opaque, glass, 27.0f,  4.0f);

    // Reception desk
    StaticMeshAddCube(opaque, (Vector3){0,1.0f,-8.0f}, (Vector3){8.0f,1.2f,2.0f}, DARK);
    StaticMeshAddCube(opaque, (Vector3){0,1.65f,-8.0f}, (Vector3){8.5f,0.25f,2.3f}, WALL);

    // Waiting lounge -- open floor area on the left side, clear of the
    // stairs, security room and vault
    BuildLounge(opaque, glass, -24.0f, 2.0f);

    // Ceiling lights
    BuildLight(opaque, -20.0f, 7.6f, -10.0f);
    BuildLight(opaque,   0.0f, 7.6f, -10.0f);
    BuildLight(opaque,  20.0f, 7.6f, -10.0f);

    BuildLight(opaque, -20.0f, 7.6f, 8.0f);
    BuildLight(opaque,   0.0f, 7.6f, 8.0f);
    BuildLight(opaque,  20.0f, 7.6f, 8.0f);
}

//===========================================================
// Public API
//===========================================================

void InitBank(void)
{
    InitStaticMeshBatch(&g_bankOpaque, 16384);
    InitStaticMeshBatch(&g_bankGlass, 1024);

    BuildBankExterior(&g_bankOpaque, &g_bankGlass);
    BuildLobby(&g_bankOpaque, &g_bankGlass);

    BuildBankVault(&g_bankOpaque);
    BuildSecurityRoom(&g_bankOpaque, &g_bankGlass);
    BuildBankStairs(&g_bankOpaque);

    BuildSecondFloor(&g_bankOpaque);
    BuildThirdFloor(&g_bankOpaque);

    BuildBankPlaza(&g_bankOpaque);
    BuildBankAccessRoad(&g_bankOpaque);

    UploadStaticMeshBatch(&g_bankOpaque);
    UploadStaticMeshBatch(&g_bankGlass);
}

void DrawBank(Vector3 position)
{
    rlPushMatrix();
    rlTranslatef(position.x, position.y, position.z);

    DrawStaticMeshBatch(&g_bankOpaque);

    BeginBlendMode(BLEND_ALPHA);
    rlDisableBackfaceCulling(); // glass should read from both sides (doors, windows)
    DrawStaticMeshBatch(&g_bankGlass);
    rlEnableBackfaceCulling();
    EndBlendMode();

    rlPopMatrix();
}

void UnloadBank(void)
{
    UnloadStaticMeshBatch(&g_bankOpaque);
    UnloadStaticMeshBatch(&g_bankGlass);
}
