#include "rlgl.h"
#include <math.h>
#include "raymath.h"
#include "stadium.h"
#include "staticMesh.h"

//-----------------------------------------------------------------------------
// Textured pieces (kept as regular Mesh/Material - StaticMeshBatch only
// carries per-vertex color, not UV-mapped textures, so these two stay
// outside the batch).
//-----------------------------------------------------------------------------
static Texture2D stadiumGrassTexture;
static Texture2D stadiumBoardTexture;

static Material stadiumGrassMat;
static Material stadiumScoreScreenMat;

static Mesh stadiumPitchMesh;
static Mesh stadiumBoardScreenMesh;

//-----------------------------------------------------------------------------
// Everything else: one static batch, one draw call.
//-----------------------------------------------------------------------------
static StaticMeshBatch stadiumBatch;

// Local-space offset of the scoreboard screen, needed again in DrawStadium()
// to place the textured screen mesh flush against the (batched) frame.
static const Vector3 STADIUM_SCOREBOARD_POS = { 0.0f, 28.0f, -78.0f };
#define STADIUM_SCOREBOARD_SCREEN_Z_OFFSET 0.55f

//-----------------------------------------------------------------------------
// Pitch dimensions (derived from the coordinates used in the original JS)
//-----------------------------------------------------------------------------
#define STADIUM_PITCH_WIDTH   84.0f   // X: outer side lines at -42 / 42
#define STADIUM_PITCH_LENGTH 128.0f   // Z: outer goal lines at -64 / 64
#define STADIUM_LINE_THICK     0.2f
#define STADIUM_LINE_HEIGHT    0.05f

//-----------------------------------------------------------------------------
// Colors (same values the original per-piece Materials used)
//-----------------------------------------------------------------------------
#define STADIUM_COLOR_LINE   WHITE
#define STADIUM_COLOR_STONE  LIGHTGRAY
#define STADIUM_COLOR_HALL   GRAY
#define STADIUM_COLOR_ROOF   DARKGRAY
#define STADIUM_COLOR_WALL   (Color){ 200, 200, 205, 255 }
#define STADIUM_COLOR_GATE   (Color){  90,  90,  95, 255 }
#define STADIUM_COLOR_POLE   DARKGRAY
#define STADIUM_COLOR_LAMP   (Color){ 245, 245, 220, 255 }
#define STADIUM_COLOR_CHROME (Color){ 210, 210, 215, 255 }
#define STADIUM_COLOR_AD     (Color){  30, 100, 200, 255 }
#define STADIUM_COLOR_ROAD   (Color){  60,  60,  60, 255 }
#define STADIUM_COLOR_GOAL   WHITE

//-----------------------------------------------------------------------------
// Small helpers - build-time equivalents of the old per-frame draw helpers.
// These run once, inside InitStadium(), appending geometry into the batch
// instead of issuing a DrawMesh() call.
//-----------------------------------------------------------------------------

// Equivalent of the old JS/legacy "line(geom, px, pz)" helper.
static void StadiumAddLine(Vector3 size, float px, float pz)
{
    StaticMeshAddCube(&stadiumBatch, (Vector3){ px, 0.18f, pz }, size, STADIUM_COLOR_LINE);
}

// Equivalent of the old "roof(geom, px, pz)" helper.
static void StadiumAddRoof(Vector3 size, float px, float pz)
{
    StaticMeshAddCube(&stadiumBatch, (Vector3){ px, 22.0f, pz }, size, STADIUM_COLOR_ROOF);
}

// Equivalent of the old "wall(geom, px, pz)" helper.
static void StadiumAddWall(Vector3 size, float px, float pz)
{
    StaticMeshAddCube(&stadiumBatch, (Vector3){ px, 4.0f, pz }, size, STADIUM_COLOR_WALL);
}

// Equivalent of the old "stand(pz)" helper (North/South stand, 10 stacked rows).
static void StadiumAddStand(float pz)
{
    float dir = (pz < 0.0f) ? -1.0f : 1.0f;

    for (int i = 0; i < 10; i++)
    {
        float py = 1.0f + i * 1.8f;
        float pzOff = pz + i * 1.5f * dir;
        StaticMeshAddCube(&stadiumBatch, (Vector3){ 0.0f, py, pzOff },
                           (Vector3){ 90.0f, 1.6f, 1.4f }, STADIUM_COLOR_STONE);
    }
}

// Equivalent of the old "sideStand(px)" helper (East/West stand, 10 stacked rows).
static void StadiumAddSideStand(float px)
{
    float dir = (px < 0.0f) ? -1.0f : 1.0f;

    for (int i = 0; i < 10; i++)
    {
        float pxOff = px + i * 1.8f * dir;
        float py = 1.0f + i * 1.8f;
        StaticMeshAddCube(&stadiumBatch, (Vector3){ pxOff, py, 0.0f },
                           (Vector3){ 1.4f, 1.6f, 130.0f }, STADIUM_COLOR_HALL);
    }
}

// Equivalent of the old "flood(px, pz)" helper (pole + lamp head).
static void StadiumAddFlood(float px, float pz)
{
    StaticMeshAddCylinder(&stadiumBatch, (Vector3){ px, 17.0f, pz },
                           0.3f, 0.3f, 34.0f, 8, STADIUM_COLOR_POLE);

    StaticMeshAddCube(&stadiumBatch, (Vector3){ px, 35.0f, pz },
                       (Vector3){ 3.0f, 1.5f, 1.5f }, STADIUM_COLOR_LAMP);
}

// Equivalent of the old "adBoard(geom, x, z)" helper.
static void StadiumAddAdBoard(Vector3 size, float x, float z)
{
    StaticMeshAddCube(&stadiumBatch, (Vector3){ x, 1.0f, z }, size, STADIUM_COLOR_AD);
}

// Equivalent of the old "goal(zPos)" helper.
static void StadiumAddGoal(float zPos)
{
    StaticMeshAddCube(&stadiumBatch, (Vector3){ -3.6f, 1.5f, zPos },
                       (Vector3){ 0.15f, 3.0f, 0.15f }, STADIUM_COLOR_GOAL);
    StaticMeshAddCube(&stadiumBatch, (Vector3){ 3.6f, 1.5f, zPos },
                       (Vector3){ 0.15f, 3.0f, 0.15f }, STADIUM_COLOR_GOAL);
    StaticMeshAddCube(&stadiumBatch, (Vector3){ 0.0f, 3.0f, zPos },
                       (Vector3){ 7.2f, 0.15f, 0.15f }, STADIUM_COLOR_GOAL);
}

//-----------------------------------------------------------------------------
// Init
//-----------------------------------------------------------------------------
void InitStadium(void)
{
    //-----------------------------
    // Textures & textured pieces (pitch + scoreboard screen)
    //-----------------------------
    stadiumGrassTexture = LoadTexture("../assets/stadioGrass.png");
    stadiumBoardTexture = LoadTexture("../assets/messi.png");

    stadiumGrassMat = LoadMaterialDefault();
    stadiumGrassMat.maps[MATERIAL_MAP_DIFFUSE].texture = stadiumGrassTexture;

    stadiumScoreScreenMat = LoadMaterialDefault();
    stadiumScoreScreenMat.maps[MATERIAL_MAP_DIFFUSE].texture = stadiumBoardTexture;

    stadiumPitchMesh = GenMeshPlane(STADIUM_PITCH_WIDTH, STADIUM_PITCH_LENGTH, 1, 1);
    UploadMesh(&stadiumPitchMesh, false);

    stadiumBoardScreenMesh = GenMeshCube(18.0f, 8.0f, 0.2f);
    UploadMesh(&stadiumBoardScreenMesh, false);

    //-----------------------------
    // Everything else -> one static batch
    //-----------------------------
    InitStaticMeshBatch(&stadiumBatch, 8192);

    // White lines
    StadiumAddLine((Vector3){ STADIUM_PITCH_WIDTH, STADIUM_LINE_HEIGHT, STADIUM_LINE_THICK }, 0, -64);
    StadiumAddLine((Vector3){ STADIUM_PITCH_WIDTH, STADIUM_LINE_HEIGHT, STADIUM_LINE_THICK }, 0,  64);
    StadiumAddLine((Vector3){ STADIUM_LINE_THICK, STADIUM_LINE_HEIGHT, STADIUM_PITCH_LENGTH }, -42, 0);
    StadiumAddLine((Vector3){ STADIUM_LINE_THICK, STADIUM_LINE_HEIGHT, STADIUM_PITCH_LENGTH },  42, 0);
    // Halfway line
    StadiumAddLine((Vector3){ STADIUM_PITCH_WIDTH, STADIUM_LINE_HEIGHT, STADIUM_LINE_THICK }, 0, 0);
    // Penalty areas
    StadiumAddLine((Vector3){ 40.0f, STADIUM_LINE_HEIGHT, STADIUM_LINE_THICK }, 0, -47);
    StadiumAddLine((Vector3){ STADIUM_LINE_THICK, STADIUM_LINE_HEIGHT, 16.0f }, -20, -55);
    StadiumAddLine((Vector3){ STADIUM_LINE_THICK, STADIUM_LINE_HEIGHT, 16.0f },  20, -55);
    StadiumAddLine((Vector3){ 40.0f, STADIUM_LINE_HEIGHT, STADIUM_LINE_THICK }, 0, 47);
    StadiumAddLine((Vector3){ STADIUM_LINE_THICK, STADIUM_LINE_HEIGHT, 16.0f }, -20, 55);
    StadiumAddLine((Vector3){ STADIUM_LINE_THICK, STADIUM_LINE_HEIGHT, 16.0f },  20, 55);
    // Goal boxes (six-yard boxes)
    StadiumAddLine((Vector3){ 18.0f, STADIUM_LINE_HEIGHT, STADIUM_LINE_THICK }, 0, -59);
    StadiumAddLine((Vector3){ STADIUM_LINE_THICK, STADIUM_LINE_HEIGHT, 6.0f }, -9, -61);
    StadiumAddLine((Vector3){ STADIUM_LINE_THICK, STADIUM_LINE_HEIGHT, 6.0f },  9, -61);
    StadiumAddLine((Vector3){ 18.0f, STADIUM_LINE_HEIGHT, STADIUM_LINE_THICK }, 0, 59);
    StadiumAddLine((Vector3){ STADIUM_LINE_THICK, STADIUM_LINE_HEIGHT, 6.0f }, -9, 61);
    StadiumAddLine((Vector3){ STADIUM_LINE_THICK, STADIUM_LINE_HEIGHT, 6.0f },  9, 61);

    // Center circle (flat disc)
    StaticMeshAddCylinder(&stadiumBatch, (Vector3){ 0.0f, 0.2f, 0.0f },
                           9.15f, 9.15f, 0.02f, 32, STADIUM_COLOR_LINE);

    // Main stands (North/South)
    StadiumAddStand(-78);
    StadiumAddStand( 78);

    // Side stands (East/West)
    StadiumAddSideStand(-55);
    StadiumAddSideStand( 55);

    // Roof
    StadiumAddRoof((Vector3){ 150.0f, 0.3f, 12.0f }, 0, -90);
    StadiumAddRoof((Vector3){ 150.0f, 0.3f, 12.0f }, 0,  90);
    StadiumAddRoof((Vector3){ 12.0f, 0.3f, 190.0f }, -70, 0);
    StadiumAddRoof((Vector3){ 12.0f, 0.3f, 190.0f },  70, 0);

    // Exterior walls
    StadiumAddWall((Vector3){ 150.0f, 8.0f, 0.5f }, 0, -105);
    StadiumAddWall((Vector3){ 150.0f, 8.0f, 0.5f }, 0,  105);
    StadiumAddWall((Vector3){ 0.5f, 8.0f, 220.0f }, -82, 0);
    StadiumAddWall((Vector3){ 0.5f, 8.0f, 220.0f },  82, 0);

    // Entrance gate
    StaticMeshAddCube(&stadiumBatch, (Vector3){ 0.0f, 4.0f, -104.0f },
                       (Vector3){ 10.0f, 8.0f, 0.5f }, STADIUM_COLOR_GATE);

    // Parking (was a rotated GenMeshPlane; a thin flat slab reproduces it)
    StaticMeshAddCube(&stadiumBatch, (Vector3){ 0.0f, 0.02f, -165.0f },
                       (Vector3){ 60.0f, 0.04f, 40.0f }, STADIUM_COLOR_GATE);

    // Access road (same treatment)
    StaticMeshAddCube(&stadiumBatch, (Vector3){ 0.0f, 0.01f, -120.0f },
                       (Vector3){ 20.0f, 0.02f, 80.0f }, STADIUM_COLOR_ROAD);

    // Floodlights
    StadiumAddFlood(-75, -95);
    StadiumAddFlood( 75, -95);
    StadiumAddFlood(-75,  95);
    StadiumAddFlood( 75,  95);

    // Scoreboard frame (screen stays textured/unbatched - added in DrawStadium)
    StaticMeshAddCube(&stadiumBatch, STADIUM_SCOREBOARD_POS,
                       (Vector3){ 20.0f, 10.0f, 1.0f }, STADIUM_COLOR_CHROME);

    // Advertisement boards
    StadiumAddAdBoard((Vector3){ STADIUM_PITCH_WIDTH, 1.5f, 0.2f }, 0, -66);
    StadiumAddAdBoard((Vector3){ STADIUM_PITCH_WIDTH, 1.5f, 0.2f }, 0,  66);
    StadiumAddAdBoard((Vector3){ 0.2f, 1.5f, STADIUM_PITCH_LENGTH }, -43, 0);
    StadiumAddAdBoard((Vector3){ 0.2f, 1.5f, STADIUM_PITCH_LENGTH },  43, 0);

    // Team benches: left out, matching the original where both calls
    // were commented out / unused.

    // Goals
    StadiumAddGoal(-60);
    StadiumAddGoal( 60);

    // One upload = one GPU mesh for the entire stadium (minus the two
    // textured pieces handled separately above).
    UploadStaticMeshBatch(&stadiumBatch);
}

//-----------------------------------------------------------------------------
// Draw
//-----------------------------------------------------------------------------
void DrawStadium(Vector3 position)
{
    //-----------------------------
    // Field (textured, own draw call)
    //-----------------------------
    DrawMesh(stadiumPitchMesh, stadiumGrassMat,
             MatrixTranslate(position.x, position.y + 0.05f, position.z));

    //-----------------------------
    // Everything batched (lines, stands, roof, walls, gate, parking,
    // road, floodlights, scoreboard frame, ad boards, goals)
    // - a single draw call, offset to 'position' via the rl matrix stack
    //   since DrawStaticMeshBatch() itself draws at identity.
    //-----------------------------
    rlPushMatrix();
    rlTranslatef(position.x, position.y, position.z);
    DrawStaticMeshBatch(&stadiumBatch);
    rlPopMatrix();

    //-----------------------------
    // Scoreboard screen (textured, own draw call)
    //-----------------------------
    DrawMesh(stadiumBoardScreenMesh, stadiumScoreScreenMat,
             MatrixTranslate(position.x + STADIUM_SCOREBOARD_POS.x,
                              position.y + STADIUM_SCOREBOARD_POS.y,
                              position.z + STADIUM_SCOREBOARD_POS.z + STADIUM_SCOREBOARD_SCREEN_Z_OFFSET));
}

//-----------------------------------------------------------------------------
// Unload
//-----------------------------------------------------------------------------
void UnloadStadium(void)
{
    UnloadTexture(stadiumGrassTexture);
    UnloadTexture(stadiumBoardTexture);

    UnloadMaterial(stadiumGrassMat);
    UnloadMaterial(stadiumScoreScreenMat);

    UnloadMesh(stadiumPitchMesh);
    UnloadMesh(stadiumBoardScreenMesh);

    UnloadStaticMeshBatch(&stadiumBatch);
}
