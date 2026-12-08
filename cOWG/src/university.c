#include "university.h"
#include "raylib.h"
#include "raymath.h"
#include <math.h>
#include <stdbool.h>

static Material wallMat;
static Material roofMat;
static Material glassMat;
static Material floorMat;
static Material roadMat;
static Material grassMat;
static Material concreteMat;
static Material doorMat;
static Material pillarMat;


/* Shorthand so call sites don't repeat mat.maps[MATERIAL_MAP_DIFFUSE].color */
static inline Color MatColor(Material mat)
{
    return mat.maps[MATERIAL_MAP_DIFFUSE].color;
}

/* ==========================================================================
 * LAYOUT CONSTANTS
 * ========================================================================== */

#define WING_OFFSET_X       55.0f   /* left/right wing distance from center */
#define CLASSROOM_FRONT_Z  -35.0f   /* z offset of the front classroom in each wing */
#define CLASSROOM_REAR_Z   -55.0f   /* z offset of the rear classroom in each wing */
#define HALL_HALF_WIDTH      4.0f   /* half width of the main hall (x-axis) */
#define REAR_BLOCK_BACK_Z   -86.0f  /* exterior back face of the rear block */

/* ==========================================================================
 * FORWARD DECLARATIONS
 * (grouped by area, in the same order they are defined and drawn)
 * ========================================================================== */

/* ---- Site / grounds -------------------------------------------------- */
static void DrawCampusGround(Vector3 pos);
static void DrawBoundaryWalls(Vector3 pos);
static void DrawMainGate(Vector3 pos);
static void DrawRoads(Vector3 pos);
static void DrawParking(Vector3 pos);
static void DrawGardens(Vector3 pos);
static void DrawFountain(Vector3 pos);
static void DrawStreetLights(Vector3 pos);

/* ---- Main building shell ---------------------------------------------- */
static void DrawMainBuilding(Vector3 pos);
static void DrawEntrance(Vector3 pos);
static void DrawRoof(Vector3 pos);
static void DrawWindows(Vector3 pos);
static void DrawRearDoor(Vector3 pos);

/* ---- Lobby -------------------------------------------------------------- */
static void DrawLobby(Vector3 pos);
static void DrawReception(Vector3 pos);
static void DrawLobbyFurniture(Vector3 pos);
static void DrawLobbyLights(Vector3 pos);

/* ---- Circulation: hall + wing hallways --------------------------------- */
static void DrawHall(Vector3 pos);
static void DrawLeftWingHallway(Vector3 pos);
static void DrawRightWingHallway(Vector3 pos);

/* ---- Classrooms -------------------------------------------------------- */
static void DrawStudentDesk(Vector3 pos);
static void DrawClassroom(Vector3 c, bool doorOnEast);


/* ==========================================================================
 * LIFECYCLE
 * ========================================================================== */

void InitUniversity(void)
{
    wallMat = LoadMaterialDefault();
    wallMat.maps[MATERIAL_MAP_DIFFUSE].color = (Color){226, 223, 216, 255};

    roofMat = LoadMaterialDefault();
    roofMat.maps[MATERIAL_MAP_DIFFUSE].color = (Color){85, 85, 90, 255};

    glassMat = LoadMaterialDefault();
    glassMat.maps[MATERIAL_MAP_DIFFUSE].color = (Color){110, 180, 255, 255};

    floorMat = LoadMaterialDefault();
    floorMat.maps[MATERIAL_MAP_DIFFUSE].color = (Color){200, 200, 200, 255};

    roadMat = LoadMaterialDefault();
    roadMat.maps[MATERIAL_MAP_DIFFUSE].color = DARKGRAY;

    grassMat = LoadMaterialDefault();
    grassMat.maps[MATERIAL_MAP_DIFFUSE].color = (Color){70, 150, 70, 255};

    concreteMat = LoadMaterialDefault();
    concreteMat.maps[MATERIAL_MAP_DIFFUSE].color = LIGHTGRAY;

    doorMat = LoadMaterialDefault();
    doorMat.maps[MATERIAL_MAP_DIFFUSE].color = BROWN;

    pillarMat = LoadMaterialDefault();
    pillarMat.maps[MATERIAL_MAP_DIFFUSE].color = GRAY;
	


}

void UnloadUniversity(void)
{
    UnloadMaterial(wallMat);
    UnloadMaterial(roofMat);
    UnloadMaterial(glassMat);
    UnloadMaterial(floorMat);
    UnloadMaterial(roadMat);
    UnloadMaterial(grassMat);
    UnloadMaterial(concreteMat);
    UnloadMaterial(doorMat);
    UnloadMaterial(pillarMat);
    
    
}


/* ==========================================================================
 * SITE / GROUNDS
 * ========================================================================== */

static void DrawCampusGround(Vector3 pos)
{
    /* Grass base */
    DrawCubeV(
        (Vector3){pos.x, pos.y - 0.5f, pos.z},
        (Vector3){320.0f, 1.0f, 260.0f},
        MatColor(grassMat)
    );

    /* Central entrance strip */
    DrawCubeV(
        (Vector3){pos.x, pos.y - 0.45f, pos.z + 85.0f},
        (Vector3){18.0f, 0.15f, 170.0f},
        MatColor(roadMat)
    );
}

static void DrawBoundaryWalls(Vector3 pos)
{
    Color c = MatColor(wallMat);

    /* Front wall */
    DrawCubeV((Vector3){pos.x, pos.y + 2.5f, pos.z - 130}, (Vector3){320, 5, 2}, c);
    
    /* Back wall */
    DrawCubeV((Vector3){pos.x-86, pos.y + 2.5f, pos.z + 130}, (Vector3){146, 5, 2}, c);
    
     DrawCubeV((Vector3){pos.x+86, pos.y + 2.5f, pos.z + 130}, (Vector3){146, 5, 2}, c);
   /* Left wall */
    DrawCubeV((Vector3){pos.x - 160, pos.y + 2.5f, pos.z}, (Vector3){2, 5, 260}, c);
    /* Right wall */
    DrawCubeV((Vector3){pos.x + 160, pos.y + 2.5f, pos.z}, (Vector3){2, 5, 260}, c);
}


static void DrawMainGate(Vector3 pos)
{
    
    Color pillar = MatColor(pillarMat);

    // Pillars
    DrawCubeV((Vector3){pos.x - 12, pos.y + 5, pos.z + 130}, (Vector3){3, 10, 3}, pillar);
    DrawCubeV((Vector3){pos.x + 12, pos.y + 5, pos.z + 130}, (Vector3){3, 10, 3}, pillar);

    // Lintel
    DrawCubeV((Vector3){pos.x, pos.y + 10, pos.z + 130}, (Vector3){30, 2, 3}, pillar);

//     gate


  
}



static void DrawRoads(Vector3 pos)
{
    Color road     = MatColor(roadMat);
    Color concrete = MatColor(concreteMat);

    /* Main entrance road */
    DrawCubeV((Vector3){pos.x, pos.y - 0.02f, pos.z + 65}, (Vector3){14, 0.15f, 130}, road);

    /* Loop road */
    DrawCubeV((Vector3){pos.x, pos.y - 0.02f, pos.z - 100}, (Vector3){180, 0.15f, 14}, road);

    /* Left road */
    DrawCubeV((Vector3){pos.x - 83, pos.y - 0.02f, pos.z - 34}, (Vector3){14, 0.15f, 124}, road);

    /* Right road */
    DrawCubeV((Vector3){pos.x + 83, pos.y - 0.02f, pos.z - 34}, (Vector3){14, 0.15f, 124}, road);

    /* Sidewalk */
    DrawCubeV((Vector3){pos.x, pos.y - 0.02f, pos.z + 42}, (Vector3){40, 0.1f, 70}, concrete);
}

static void DrawParking(Vector3 pos)
{
    const Color asphalt   = (Color){55, 55, 60, 255};
    const int   numSpaces = 7;
    const float spacing   = 8.0f;
    const float startX    = pos.x + 67;

    /* Parking lot surface */
    DrawCubeV(
        (Vector3){pos.x + 95, pos.y - 0.05f, pos.z + 52},
        (Vector3){72, 0.15f, 48},
        asphalt
    );

    /* Painted parking-space dividers, two rows */
    for (int i = 0; i < numSpaces; i++)
    {
        float x = startX + i * spacing;

        DrawCube((Vector3){x, pos.y - 0.03f, pos.z + 34}, 0.25f, 0.15f, 12, WHITE);
        DrawCube((Vector3){x, pos.y - 0.03f, pos.z + 70}, 0.25f, 0.15f, 12, WHITE);
    }
}

static void DrawGardens(Vector3 pos)
{
    const Color green    = (Color){40, 150, 55, 255};
    const int   numTrees = 6;

    /* Left garden bed */
    DrawCubeV((Vector3){pos.x - 70, pos.y - 0.4f, pos.z + 30}, (Vector3){45, 0.1f, 35}, green);
    /* Right garden bed */
    DrawCubeV((Vector3){pos.x + 70, pos.y - 0.4f, pos.z + 30}, (Vector3){45, 0.1f, 35}, green);
    /* Rear garden strip */
    DrawCubeV((Vector3){pos.x, pos.y - 0.4f, pos.z - 45}, (Vector3){120, 0.1f, 32}, green);

    /* Row of trees along the rear garden strip */
    for (int i = 0; i < numTrees; i++)
    {
        float x = pos.x - 55 + i * 22;

        DrawCylinder((Vector3){x, pos.y, pos.z - 45}, 0.45f, 0.45f, 4, 8, BROWN);
        DrawSphere((Vector3){x, pos.y + 5, pos.z - 45}, 2.2f, DARKGREEN);
    }
}

static void DrawFountain(Vector3 pos)
{
    /* Outer basin */
    DrawCylinder((Vector3){pos.x, pos.y, pos.z + 25}, 7, 7, 0.8f, 24, LIGHTGRAY);
    /* Water */
    DrawCylinder((Vector3){pos.x, pos.y + 0.3f, pos.z + 25}, 5.7f, 5.7f, 0.6f, 24, SKYBLUE);
    
}

static void DrawStreetLights(Vector3 pos)
{
    const int   numLights = 6;
    const float spacing   = 28.0f;

    for (int i = 0; i < numLights; i++)
    {
        float z = pos.z + 70 - i * spacing;

        /* Left-side lamp post + light */
        DrawCylinder((Vector3){pos.x - 18, pos.y, z}, 0.15f, 0.15f, 6, 8, GRAY);
        DrawSphere((Vector3){pos.x - 18, pos.y + 6.2f, z}, 0.35f, YELLOW);

        /* Right-side lamp post + light */
        DrawCylinder((Vector3){pos.x + 18, pos.y, z}, 0.15f, 0.15f, 6, 8, GRAY);
        DrawSphere((Vector3){pos.x + 18, pos.y + 6.2f, z}, 0.35f, YELLOW);
    }
}


/* ==========================================================================
 * MAIN BUILDING SHELL
 * ========================================================================== */

static void DrawMainBuilding(Vector3 pos)
{
    Color wall = MatColor(wallMat);

    /* Center block */
    DrawCubeV((Vector3){pos.x, pos.y + 12, pos.z - 25}, (Vector3){70, 24, 42}, wall);

    /* Left wing */
    DrawCubeV((Vector3){pos.x - WING_OFFSET_X, pos.y + 10, pos.z - 25}, (Vector3){38, 20, 40}, wall);

    /* Right wing */
    DrawCubeV((Vector3){pos.x + WING_OFFSET_X, pos.y + 10, pos.z - 25}, (Vector3){38, 20, 40}, wall);

    /* Rear block */
    DrawCubeV((Vector3){pos.x, pos.y + 10, pos.z - 72}, (Vector3){120, 20, 28}, wall);
}

static void DrawEntrance(Vector3 pos)
{
    Color pillar         = MatColor(pillarMat);
    const int numSteps   = 3;
    const int numPillars = 4;

    /* Stairs */
    for (int i = 0; i < numSteps; i++)
    {
        DrawCubeV(
            (Vector3){pos.x, pos.y + (i * 0.25f), pos.z + 2 - (i * 2.0f)},
            (Vector3){24.0f, 0.25f, 2.0f},
            LIGHTGRAY
        );
    }

    /* Pillars */
    for (int i = 0; i < numPillars; i++)
    {
        float x = pos.x - 6.0f + i * 4.0f;

        DrawCylinder((Vector3){x, pos.y, pos.z}, 0.55f, 0.55f, 10.0f, 16, pillar);
    }

    /* Entrance canopy */
    DrawCubeV((Vector3){pos.x, pos.y + 11, pos.z - 3}, (Vector3){28, 1.2f, 8}, DARKGRAY);
}

static void DrawRoof(Vector3 pos)
{
    Color roof = MatColor(roofMat);

    /* Center block roof */
    DrawCubeV((Vector3){pos.x, pos.y + 24.8f, pos.z - 25}, (Vector3){72, 1.2f, 44}, roof);

    /* Left wing roof */
    DrawCubeV((Vector3){pos.x - WING_OFFSET_X, pos.y + 20.8f, pos.z - 25}, (Vector3){40, 1.2f, 42}, roof);

    /* Right wing roof */
    DrawCubeV((Vector3){pos.x + WING_OFFSET_X, pos.y + 20.8f, pos.z - 25}, (Vector3){40, 1.2f, 42}, roof);

    /* Rear block roof */
    DrawCubeV((Vector3){pos.x, pos.y + 20.8f, pos.z - 72}, (Vector3){122, 1.2f, 30}, roof);
}

static void DrawWindows(Vector3 pos)
{
    Color glass = MatColor(glassMat);

    /* Center block windows (2 floors x 7 columns) */
    for (int floor = 0; floor < 2; floor++)
    {
        float y = pos.y + 6 + floor * 8;

        for (int i = 0; i < 7; i++)
        {
            float x = pos.x - 24 + i * 8;

            DrawCubeV((Vector3){x, y, pos.z - 3.8f}, (Vector3){4.5f, 5, 0.15f}, glass);
        }
    }

    /* Left wing windows (2 floors x 4 columns) */
    for (int floor = 0; floor < 2; floor++)
    {
        float y = pos.y + 5 + floor * 7.5f;

        for (int i = 0; i < 4; i++)
        {
            float x = pos.x - 67 + i * 8;

            DrawCubeV((Vector3){x, y, pos.z - 4}, (Vector3){4, 4.5f, 0.15f}, glass);
        }
    }

    /* Right wing windows (2 floors x 4 columns) */
    for (int floor = 0; floor < 2; floor++)
    {
        float y = pos.y + 5 + floor * 7.5f;

        for (int i = 0; i < 4; i++)
        {
            float x = pos.x + 43 + i * 8;

            DrawCubeV((Vector3){x, y, pos.z - 4}, (Vector3){4, 4.5f, 0.15f}, glass);
        }
    }
}

/* Exterior door at the far (rear) end of the hall. Reached by walking the
 * full length of the hall past the wing hallways and out through the back
 * of the rear block. Uses doorMat, which was previously loaded but never
 * actually used anywhere in the file. */
static void DrawRearDoor(Vector3 pos)
{
    Color door       = MatColor(glassMat);
    Color frame      = MatColor(pillarMat);
    float rearFaceZ  = pos.z + REAR_BLOCK_BACK_Z;

    /* Door leaf, mounted flush on the exterior face */
    DrawCubeV((Vector3){pos.x, pos.y + 3.5f, rearFaceZ - 0.15f}, (Vector3){6, 7, 0.2f}, door);

    /* Header/frame above the door */
    DrawCubeV((Vector3){pos.x, pos.y + 7.2f, rearFaceZ - 0.15f}, (Vector3){7, 0.6f, 0.3f}, frame);

    /* Small exterior landing */
    DrawCubeV((Vector3){pos.x, pos.y + 0.1f, rearFaceZ - 1.2f}, (Vector3){8, 0.2f, 2}, LIGHTGRAY);
}


/* ==========================================================================
 * LOBBY
 * ========================================================================== */

static void DrawLobby(Vector3 pos)
{
    Color floor = (Color){212, 212, 212, 255};

    /* Floor */
    DrawCubeV((Vector3){pos.x, pos.y + 0.05f, pos.z - 19}, (Vector3){32, 0.1f, 24}, floor);

    /* Ceiling */
    DrawCubeV((Vector3){pos.x, pos.y + 8, pos.z - 19}, (Vector3){32, 0.25f, 24}, LIGHTGRAY);

    /* Left wall */
    DrawCubeV((Vector3){pos.x - 16, pos.y + 4, pos.z - 19}, (Vector3){0.5f, 8, 24}, RAYWHITE);

    /* Right wall */
    DrawCubeV((Vector3){pos.x + 16, pos.y + 4, pos.z - 19}, (Vector3){0.5f, 8, 24}, RAYWHITE);

    /* Rear wall - split around a doorway opening into the hall, so the
     * lobby and hall are actually connected instead of sealed off. The
     * opening lines up exactly with the hall's width (HALL_HALF_WIDTH). */
    {
        float wallZ    = pos.z - 29;
        float openLeft  = pos.x - HALL_HALF_WIDTH;
        float openRight = pos.x + HALL_HALF_WIDTH;

        /* Segment left of the opening: from x-16 to openLeft */
        DrawCubeV(
            (Vector3){(pos.x - 16 + openLeft) * 0.5f, pos.y + 4, wallZ},
            (Vector3){openLeft - (pos.x - 16), 8, 0.5f},
            RAYWHITE
        );

        /* Segment right of the opening: from openRight to x+16 */
        DrawCubeV(
            (Vector3){(openRight + pos.x + 16) * 0.5f, pos.y + 4, wallZ},
            (Vector3){(pos.x + 16) - openRight, 8, 0.5f},
            RAYWHITE
        );
    }
}

static void DrawReception(Vector3 pos)
{
    Color wood = (Color){118, 82, 54, 255};

    /* Main desk */
    DrawCubeV((Vector3){pos.x, pos.y + 1.2f, pos.z - 18}, (Vector3){10, 2.4f, 2}, wood);

    /* Counter top */
    DrawCubeV((Vector3){pos.x, pos.y + 2.5f, pos.z - 17.3f}, (Vector3){11, 0.3f, 1}, DARKBROWN);

    /* Reception chair */
    DrawCubeV((Vector3){pos.x, pos.y + 0.5f, pos.z - 20}, (Vector3){1, 1, 1}, BLACK);

    /* Computer monitor */
    DrawCubeV((Vector3){pos.x, pos.y + 2.2f, pos.z - 18}, (Vector3){0.8f, 0.6f, 0.15f}, BLACK);
}

static void DrawLobbyFurniture(Vector3 pos)
{
    const Color sofa      = (Color){58, 86, 160, 255};
    const int   numPlants = 4;

    /* Left sofa (seat + backrest) */
    DrawCubeV((Vector3){pos.x - 7, pos.y + 0.6f, pos.z - 8}, (Vector3){4, 1.2f, 2}, sofa);
    DrawCubeV((Vector3){pos.x - 7, pos.y + 1.3f, pos.z - 9}, (Vector3){4, 1, 0.4f}, sofa);

    /* Right sofa (seat + backrest) */
    DrawCubeV((Vector3){pos.x + 7, pos.y + 0.6f, pos.z - 8}, (Vector3){4, 1.2f, 2}, sofa);
    DrawCubeV((Vector3){pos.x + 7, pos.y + 1.3f, pos.z - 9}, (Vector3){4, 1, 0.4f}, sofa);

    /* Coffee table */
    DrawCubeV((Vector3){pos.x, pos.y + 0.45f, pos.z - 8}, (Vector3){3, 0.5f, 2}, BROWN);

    /* Potted plants in the four lobby corners */
    for (int i = 0; i < numPlants; i++)
    {
        float x = (i < 2) ? -13 : 13;
        float z = (i % 2 == 0) ? -4 : -18;

        DrawCylinder((Vector3){pos.x + x, pos.y, pos.z + z}, 0.45f, 0.45f, 1.0f, 10, BROWN);
        DrawSphere((Vector3){pos.x + x, pos.y + 2, pos.z + z}, 1.2f, DARKGREEN);
    }
}

static void DrawLobbyLights(Vector3 pos)
{
    /* Ceiling light grid */
    for (int x = -12; x <= 12; x += 6)
    {
        for (int z = -18; z <= -4; z += 6)
        {
            DrawSphere((Vector3){pos.x + x, pos.y + 7.6f, pos.z + z}, 0.35f, YELLOW);
        }
    }

    
    /* Wall-mounted display screen */
    DrawCubeV((Vector3){pos.x + 8, pos.y + 4, pos.z - 29.6f}, (Vector3){6.5f, 3.5f, 0.15f}, BLACK);

    /* Freestanding info kiosk */
    DrawCubeV((Vector3){pos.x - 12, pos.y + 1, pos.z - 16}, (Vector3){1.2f, 2, 1.2f}, DARKGRAY);
}


/* ==========================================================================
 * CIRCULATION: HALL + WING HALLWAYS
 *
 * Route: Lobby --(doorway)--> Hall --(wing hallway)--> Classroom door
 *        Hall --(continues to the end)--> Rear door (exterior exit)
 * ========================================================================== */

static void DrawHall(Vector3 pos)
{
    Color floor = (Color){190, 190, 190, 255};
    const int   numLights = 8;
    const float width     = HALL_HALF_WIDTH * 2.0f;

    /* Floor */
    DrawCubeV((Vector3){pos.x, pos.y + 0.05f, pos.z - 35}, (Vector3){width, 0.1f, 55}, floor);

    /* Ceiling (fixed: a proper horizontal slab, not a vertical partition) */
    DrawCubeV((Vector3){pos.x, pos.y + 8, pos.z - 35}, (Vector3){width, 0.2f, 55}, LIGHTGRAY);

    /* Ceiling lights */
    for (int i = 0; i < numLights; i++)
    {
        DrawSphere((Vector3){pos.x, pos.y + 7.5f, pos.z - 12 - i * 6}, 0.25f, YELLOW);
    }
}

/* Shared implementation for both wings: draws one hallway arm per classroom,
 * running from the hall out to that classroom's door-side wall. */
static void DrawWingHallway(Vector3 pos, bool isLeftWing)
{
    const float doorWallX = isLeftWing
        ? pos.x - (WING_OFFSET_X - 8.0f)   /* east wall of left-wing classrooms */
        : pos.x + (WING_OFFSET_X - 8.0f);  /* west wall of right-wing classrooms */
    const float hallEdgeX = isLeftWing
        ? pos.x - HALL_HALF_WIDTH
        : pos.x + HALL_HALF_WIDTH;

    const float armCenterX = (doorWallX + hallEdgeX) * 0.5f;
    const float armSpan    = fabsf(hallEdgeX - doorWallX);
    const float armZ[2]    = {pos.z + CLASSROOM_FRONT_Z, pos.z + CLASSROOM_REAR_Z};

    for (int i = 0; i < 2; i++)
    {
        /* Floor */
        DrawCubeV((Vector3){armCenterX, pos.y + 0.05f, armZ[i]}, (Vector3){armSpan, 0.1f, 6}, LIGHTGRAY);
        /* Ceiling */
        DrawCubeV((Vector3){armCenterX, pos.y + 8, armZ[i]}, (Vector3){armSpan, 0.2f, 6}, RAYWHITE);
    }
}

static void DrawLeftWingHallway(Vector3 pos)
{
    DrawWingHallway(pos, true);
}

static void DrawRightWingHallway(Vector3 pos)
{
    DrawWingHallway(pos, false);
}


/* ==========================================================================
 * CLASSROOMS
 * ========================================================================== */

static void DrawStudentDesk(Vector3 pos)
{
    Color wood = (Color){135, 90, 55, 255};

    /* Desktop */
    DrawCubeV((Vector3){pos.x, pos.y + 0.75f, pos.z}, (Vector3){1.3f, 0.08f, 0.7f}, wood);
    /* Backrest */
    DrawCubeV((Vector3){pos.x, pos.y + 0.4f, pos.z - 0.45f}, (Vector3){0.6f, 0.8f, 0.08f}, DARKBROWN);
}

/* doorOnEast: true if the classroom's door faces +x (east wall, x = c.x+8) -
 * used for left-wing classrooms, which sit west of the hall. false puts the
 * door on the west wall (x = c.x-8) - used for right-wing classrooms. */
static void DrawClassroom(Vector3 c, bool doorOnEast)
{
    const int   deskRows  = 3;
    const int   deskCols  = 4;
    const float doorWidth = 4.0f;

    /* Floor */
    DrawCubeV((Vector3){c.x, c.y + 0.05f, c.z}, (Vector3){16, 0.1f, 14}, LIGHTGRAY);

    /* Near wall (fixed: now sits on the actual room boundary at c.z+7,
     * instead of cutting through the middle of the room) */
    DrawCubeV((Vector3){c.x, c.y + 4, c.z + 7}, (Vector3){16, 8, 0.25f}, RAYWHITE);

    /* Far wall, opposite the door - holds the whiteboard */
    DrawCubeV((Vector3){c.x, c.y + 4, c.z - 7}, (Vector3){16, 8, 0.25f}, RAYWHITE);

    /* Side walls: one is solid, the other has a doorway facing the wing
     * hallway, split into two segments around the gap. */
    {
        float doorWallX  = doorOnEast ? (c.x + 8) : (c.x - 8);
        float solidWallX = doorOnEast ? (c.x - 8) : (c.x + 8);

        float wallZMin = c.z - 7.0f;
        float wallZMax = c.z + 7.0f;
        float doorZMin = c.z - doorWidth * 0.5f;
        float doorZMax = c.z + doorWidth * 0.5f;

        float backDepth  = doorZMin - wallZMin;
        float frontDepth = wallZMax - doorZMax;
        float backCenterZ  = (wallZMin + doorZMin) * 0.5f;
        float frontCenterZ = (doorZMax + wallZMax) * 0.5f;

        /* Solid wall, no door */
        DrawCubeV((Vector3){solidWallX, c.y + 4, c.z}, (Vector3){0.25f, 8, 14}, RAYWHITE);

        /* Door-side wall, split around the opening */
        DrawCubeV((Vector3){doorWallX, c.y + 4, backCenterZ}, (Vector3){0.25f, 8, backDepth}, RAYWHITE);
        DrawCubeV((Vector3){doorWallX, c.y + 4, frontCenterZ}, (Vector3){0.25f, 8, frontDepth}, RAYWHITE);

        /* Door leaf, swung open into the room */
        float leafX = doorOnEast ? (doorWallX - 1.75f) : (doorWallX + 1.75f);
        DrawCubeV((Vector3){leafX, c.y + 3.5f, c.z - 2.0f}, (Vector3){3.5f, 7, 0.15f}, MatColor(doorMat));
    }

    /* Whiteboard */
    DrawCubeV((Vector3){c.x, c.y + 4, c.z - 6.8f}, (Vector3){6, 2.5f, 0.05f}, DARKGREEN);

    /* Teacher's desk */
    DrawCubeV((Vector3){c.x, c.y + 1, c.z - 5.8f}, (Vector3){2, 1.2f, 1}, BROWN);

    /* Student desks, grid layout */
    for (int r = 0; r < deskRows; r++)
    {
        for (int col = 0; col < deskCols; col++)
        {
            DrawStudentDesk((Vector3){c.x - 5 + col * 3.2f, c.y, c.z + 3 - r * 3});
        }
    }
}


/* ==========================================================================
 * PUBLIC ENTRY POINT
 *
 * Draw order follows the building's circulation:
 *   grounds -> shell -> lobby -> hall -> wing hallways -> classrooms
 * with the rear door drawn as part of the shell (it's an exterior feature
 * at the far end of the hall).
 * ========================================================================== */

void DrawUniversity(Vector3 position)
{
    /* Site / grounds */
    DrawCampusGround(position);
    DrawBoundaryWalls(position);
    DrawMainGate(position);
    DrawRoads(position);
    DrawParking(position);
    DrawGardens(position);
    DrawFountain(position);
    DrawStreetLights(position);

    /* Main building shell */
    DrawMainBuilding(position);
    DrawEntrance(position);
    DrawRoof(position);
    DrawWindows(position);
    DrawRearDoor(position);

    /* Lobby */
    DrawLobby(position);
    DrawReception(position);
    DrawLobbyFurniture(position);
    DrawLobbyLights(position);

    /* Hall (connected to the lobby via a doorway) and the wing hallways
     * branching off it toward the classrooms */
    DrawHall(position);
    DrawLeftWingHallway(position);
    DrawRightWingHallway(position);

    /* Classrooms: two per wing, each with a door opening onto its wing
     * hallway so the whole route (lobby -> hall -> classroom) connects. */
    typedef struct
    {
        float xOffset;
        float zOffset;
        bool  doorOnEast;
    } ClassroomSpec;

    const ClassroomSpec classrooms[] = {
        {-WING_OFFSET_X, CLASSROOM_FRONT_Z, true},
        {-WING_OFFSET_X, CLASSROOM_REAR_Z,  true},
        { WING_OFFSET_X, CLASSROOM_FRONT_Z, false},
        { WING_OFFSET_X, CLASSROOM_REAR_Z,  false},
    };
    const int numClassrooms = sizeof(classrooms) / sizeof(classrooms[0]);

    for (int i = 0; i < numClassrooms; i++)
    {
        DrawClassroom(
            (Vector3){
                position.x + classrooms[i].xOffset,
                position.y,
                position.z + classrooms[i].zOffset
            },
            classrooms[i].doorOnEast
        );
    }
}
