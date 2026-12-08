#include "f16.h"
#include "f16.c"
#include "f15.h"
#include "f15.c"
#include "rlgl.h"
#include <math.h>
#include "airport.h"
#include "staticMesh.h"
#include "raymath.h"

static const Color AIRPORT_ASPHALT    = { 55,  55,  60, 255 };
static const Color AIRPORT_APRON      = { 92,  92,  97, 255 };
static const Color AIRPORT_MARKING    = { 232, 232, 222, 255 };
static const Color AIRPORT_WALL       = { 222, 222, 228, 255 };
static const Color AIRPORT_GLASS      = { 130, 182, 214, 150 };
static const Color AIRPORT_GLASS_DARK = { 60,  70,  78, 170 };
static const Color AIRPORT_ROOF       = { 68,  68,  76, 255 };
static const Color AIRPORT_METAL      = { 150, 150, 156, 255 };
static const Color AIRPORT_CHROME     = { 205, 205, 210, 255 };
static const Color AIRPORT_STONE      = { 172, 160, 144, 255 };
static const Color AIRPORT_TOWER      = { 182, 182, 188, 255 };
static const Color AIRPORT_BEACON     = { 255, 40,  40,  255 };
static const Color AIRPORT_SIGN_FRAME = { 35,  35,  40,  255 };
static const Color AIRPORT_SIGN_SCR   = { 30,  150, 95,  255 };
static const Color AIRPORT_HANGAR     = { 112, 122, 128, 255 };
static const Color AIRPORT_WOOD       = { 120, 85,  55,  255 };
static const Color AIRPORT_LIGHT      = { 255, 244, 214, 255 };
static const Color AIRPORT_LEAF       = { 60,  110, 55,  255 };
static const Color AIRPORT_POT        = { 130, 90,  60,  255 };
static const Color AIRPORT_SEAT       = { 60,  70,  130, 255 };

typedef struct AirportSiteAssets
{
    StaticMeshBatch wall;
    StaticMeshBatch glass;
    StaticMeshBatch roof;
    StaticMeshBatch metal;
    StaticMeshBatch stone;
    StaticMeshBatch furniture;
    StaticMeshBatch lights;
    StaticMeshBatch plants;
    StaticMeshBatch hangarFloor;
	StaticMeshBatch hangarWall;
	StaticMeshBatch hangarRoof;
	StaticMeshBatch hangarMetal;
	StaticMeshBatch hangarGlass;
	StaticMeshBatch hangarFurniture;

    /*
     * Site-wide fixed-shape landmarks. Each of these is a single small
     * DrawMesh() call built once at InitAirport() time instead of the
     * handful of DrawCube()/DrawCylinder() immediate-mode calls that
     * used to run every frame. Only their *placement* (via rlTranslatef)
     * varies at draw time, never their shape, so they're a perfect fit
     * for StaticMeshBatch.
     */
    StaticMeshBatch apron;
    StaticMeshBatch tower;
    StaticMeshBatch windsock;
    StaticMeshBatch bench;       // one bench, instanced 4x in the parking lot
    StaticMeshBatch parkingLot;  // pad + lane markings

} AirportSiteAssets;

static AirportSiteAssets terminalAssets = { 0 };
static F16 airportF16 = { 0 };
static F15 airportF15 = { 0 };
static bool airportF16Initialized = false;
static bool airportF15Initialized = false;

static void BuildTerminalExterior(void);
static void BuildTerminalCurtainWalls(void);
static void BuildTerminalInterior(void);
static void BuildHangarGeometry(void);
static void BuildApron(void);
static void BuildControlTower(void);
static void BuildWindsock(void);
static void BuildBench(void);
static void BuildParkingLot(void);
// ---------------------------------------------------------------------
// CreateAirport / InitAirport / UnloadAirport
// ---------------------------------------------------------------------

AirportRegion CreateAirport(Vector3 position, float rotationY, float runwayLength, float runwayWidth)
{
    AirportRegion airport = { 0 };
    airport.position     = position;
    airport.rotationY    = rotationY;
    airport.runwayLength = runwayLength;
    airport.runwayWidth  = runwayWidth;
    return airport;
}

AirportRegion CreateAirportDefault(Vector3 position)
{
    return CreateAirport(position, 0.0f, AIRPORT_DEFAULT_RUNWAY_LENGTH, AIRPORT_DEFAULT_RUNWAY_WIDTH);
}

void InitAirport(void)
{
    InitStaticMeshBatch(&terminalAssets.wall,      512);
    InitStaticMeshBatch(&terminalAssets.glass,     512);
    InitStaticMeshBatch(&terminalAssets.roof,      256);
    InitStaticMeshBatch(&terminalAssets.metal,     512);
    InitStaticMeshBatch(&terminalAssets.stone,     256);
    InitStaticMeshBatch(&terminalAssets.furniture, 1024);
    InitStaticMeshBatch(&terminalAssets.lights,    256);
    InitStaticMeshBatch(&terminalAssets.plants,    256);

    InitStaticMeshBatch(&terminalAssets.hangarFloor,     128);
    InitStaticMeshBatch(&terminalAssets.hangarWall,      256);
    InitStaticMeshBatch(&terminalAssets.hangarRoof,      128);
    InitStaticMeshBatch(&terminalAssets.hangarMetal,     256);
    InitStaticMeshBatch(&terminalAssets.hangarGlass,      64);
    InitStaticMeshBatch(&terminalAssets.hangarFurniture, 128);

    InitStaticMeshBatch(&terminalAssets.apron,      64);
    InitStaticMeshBatch(&terminalAssets.tower,      128);
    InitStaticMeshBatch(&terminalAssets.windsock,    64);
    InitStaticMeshBatch(&terminalAssets.bench,       64);
    InitStaticMeshBatch(&terminalAssets.parkingLot, 128);


    /*
     * -------------------------------------------------------------
     * BUILD GEOMETRY ONCE
     * -------------------------------------------------------------
     */

    BuildTerminalExterior();
    BuildTerminalCurtainWalls();
    BuildTerminalInterior();
    BuildHangarGeometry();
    BuildApron();
    BuildControlTower();
    BuildWindsock();
    BuildBench();
    BuildParkingLot();
/* Create the F-16 once */
	airportF16 = CreateF16(
    (Vector3){ 25.0f, 4.0f, 10.0f },
    0.0f
	);
	airportF15 = CreateF15(
    (Vector3){ 25.0f, 4.0f, 80.0f },
    0.0f
	);
	airportF16Initialized = true;
	airportF15Initialized = true;
    /*
     * -------------------------------------------------------------
     * UPLOAD GEOMETRY ONCE
     * -------------------------------------------------------------
     */

    UploadStaticMeshBatch(&terminalAssets.wall);
    UploadStaticMeshBatch(&terminalAssets.glass);
    UploadStaticMeshBatch(&terminalAssets.roof);
    UploadStaticMeshBatch(&terminalAssets.metal);
    UploadStaticMeshBatch(&terminalAssets.stone);
    UploadStaticMeshBatch(&terminalAssets.furniture);
    UploadStaticMeshBatch(&terminalAssets.lights);
    UploadStaticMeshBatch(&terminalAssets.plants);

    UploadStaticMeshBatch(&terminalAssets.hangarFloor);
    UploadStaticMeshBatch(&terminalAssets.hangarWall);
    UploadStaticMeshBatch(&terminalAssets.hangarRoof);
    UploadStaticMeshBatch(&terminalAssets.hangarMetal);
    UploadStaticMeshBatch(&terminalAssets.hangarGlass);
    UploadStaticMeshBatch(&terminalAssets.hangarFurniture);

    UploadStaticMeshBatch(&terminalAssets.apron);
    UploadStaticMeshBatch(&terminalAssets.tower);
    UploadStaticMeshBatch(&terminalAssets.windsock);
    UploadStaticMeshBatch(&terminalAssets.bench);
    UploadStaticMeshBatch(&terminalAssets.parkingLot);
}
static void BuildTerminalExterior(void)
{
    /*
     * Main terminal shell
     */
    StaticMeshAddCube(
        &terminalAssets.wall,
        (Vector3){ 0.0f, 5.0f, 0.0f },
        (Vector3){ 60.0f, 10.0f, 22.0f },
        AIRPORT_WALL
    );

    /*
     * Stone foundation / floor edge
     */
    StaticMeshAddCube(
        &terminalAssets.stone,
        (Vector3){ 0.0f, 0.02f, 0.0f },
        (Vector3){ 60.4f, 0.05f, 22.4f },
        AIRPORT_STONE
    );

    /*
     * Roof
     */
    StaticMeshAddCube(
        &terminalAssets.roof,
        (Vector3){ 0.0f, 10.3f, 0.0f },
        (Vector3){ 62.0f, 0.7f, 24.0f },
        AIRPORT_ROOF
    );

    /*
     * Entrance canopy
     */
    StaticMeshAddCube(
        &terminalAssets.roof,
        (Vector3){ 0.0f, 8.4f, 13.3f },
        (Vector3){ 12.0f, 0.4f, 3.0f },
        AIRPORT_ROOF
    );

    /*
     * Canopy support columns
     */
    StaticMeshAddCylinder(
        &terminalAssets.metal,
        (Vector3){ -5.5f, 4.2f, 14.2f },
        0.15f,
        0.15f,
        8.4f,
        8,
        AIRPORT_CHROME
    );

    StaticMeshAddCylinder(
        &terminalAssets.metal,
        (Vector3){ 5.5f, 4.2f, 14.2f },
        0.15f,
        0.15f,
        8.4f,
        8,
        AIRPORT_CHROME
    );

    /*
     * Clerestory windows
     */
    for (float px = -24.0f; px <= 24.0f; px += 8.0f)
    {
        StaticMeshAddCube(
            &terminalAssets.glass,
            (Vector3){ px, 8.7f, -10.7f },
            (Vector3){ 3.0f, 1.0f, 0.15f },
            AIRPORT_GLASS
        );
    }
}

static void BuildTerminalCurtainWall(
    StaticMeshBatch *glassBatch,
    StaticMeshBatch *metalBatch,
    Vector3 pos,
    float width,
    float height,
    float rotationYDeg
)
{
    /*
     * For now we support the two orientations used by
     * the airport: 0 and 180 degrees.
     *
     * A 180-degree rotation doesn't change the rectangular
     * glass panel itself, but it reverses the placement of
     * the mullions.
     */

    bool reverse = fabsf(rotationYDeg) > 90.0f;

    /*
     * Main glass panel
     */
    StaticMeshAddCube(
        glassBatch,
        pos,
        (Vector3){ width, height * 0.82f, 0.15f },
        AIRPORT_GLASS
    );

    /*
     * Vertical mullions
     */
    int bays = 12;

    for (int i = 0; i <= bays; i++)
    {
        float mx =
            -width * 0.5f +
            (width / bays) * i;

        if (reverse)
            mx = -mx;

        StaticMeshAddCube(
            metalBatch,
            (Vector3){
                pos.x + mx,
                pos.y,
                pos.z + 0.06f
            },
            (Vector3){
                0.12f,
                height * 0.82f,
                0.2f
            },
            AIRPORT_CHROME
        );
    }

    /*
     * Top and bottom metal rails
     */
    StaticMeshAddCube(
        metalBatch,
        (Vector3){
            pos.x,
            pos.y + height * 0.47f,
            pos.z + 0.02f
        },
        (Vector3){
            width,
            height * 0.12f,
            0.25f
        },
        AIRPORT_METAL
    );

    StaticMeshAddCube(
        metalBatch,
        (Vector3){
            pos.x,
            pos.y - height * 0.47f,
            pos.z + 0.02f
        },
        (Vector3){
            width,
            height * 0.12f,
            0.25f
        },
        AIRPORT_METAL
    );
}




static void BuildTerminalCurtainWalls(void)
{
    BuildTerminalCurtainWall(
        &terminalAssets.glass,
        &terminalAssets.metal,
        (Vector3){ 0.0f, 5.0f, 11.05f },
        58.0f,
        8.0f,
        0.0f
    );

    BuildTerminalCurtainWall(
        &terminalAssets.glass,
        &terminalAssets.metal,
        (Vector3){ 0.0f, 5.0f, -11.05f },
        58.0f,
        8.0f,
        180.0f
    );
}

// ---------------------------------------------------------------------
// Cached terminal interior
// All geometry here is created once during InitAirport().
// ---------------------------------------------------------------------

static void BuildTerminalInterior(void)
{
    /*
     * -------------------------------------------------------------
     * Interior floor / ceiling
     * -------------------------------------------------------------
     */

    StaticMeshAddCube(
        &terminalAssets.furniture,
        (Vector3){ 0, 0.1f, 0 },
        (Vector3){ 58.0f, 0.2f, 20.0f },
        GRAY
    );

    StaticMeshAddCube(
        &terminalAssets.stone,
        (Vector3){ 0, 0.21f, 0 },
        (Vector3){ 6.0f, 0.05f, 20.0f },
        AIRPORT_STONE
    );

    StaticMeshAddCube(
        &terminalAssets.roof,
        (Vector3){ 0, 9.8f, 0 },
        (Vector3){ 58.0f, 0.2f, 20.0f },
        AIRPORT_ROOF
    );


    /*
     * -------------------------------------------------------------
     * Structural columns
     * -------------------------------------------------------------
     */

    for (float xPos = -25.0f; xPos <= 25.0f; xPos += 10.0f)
    {
        StaticMeshAddCylinder(
            &terminalAssets.metal,
            (Vector3){ xPos, 0.0f, 0.0f },
            0.55f,
            0.55f,
            9.0f,
            10,
            AIRPORT_CHROME
        );

        StaticMeshAddCube(
            &terminalAssets.metal,
            (Vector3){ xPos, 8.9f, 0.0f },
            (Vector3){ 0.7f, 0.15f, 0.7f },
            AIRPORT_CHROME
        );

        StaticMeshAddCube(
            &terminalAssets.metal,
            (Vector3){ xPos, 0.1f, 0.0f },
            (Vector3){ 0.7f, 0.15f, 0.7f },
            AIRPORT_CHROME
        );
    }


    /*
     * -------------------------------------------------------------
     * Information desk
     * -------------------------------------------------------------
     */

    StaticMeshAddCube(
        &terminalAssets.furniture,
        (Vector3){ 0, 0.6f, 5.5f },
        (Vector3){ 4.0f, 1.2f, 1.2f },
        AIRPORT_STONE
    );

    StaticMeshAddCube(
        &terminalAssets.metal,
        (Vector3){ 0, 1.22f, 5.5f },
        (Vector3){ 4.05f, 0.08f, 1.25f },
        AIRPORT_CHROME
    );

    /*
     * Information sign
     */
    StaticMeshAddCube(
        &terminalAssets.metal,
        (Vector3){ 0, 2.2f, 5.5f },
        (Vector3){ 2.6f, 0.6f, 0.4f },
        AIRPORT_SIGN_FRAME
    );

    StaticMeshAddCube(
        &terminalAssets.lights,
        (Vector3){ 0, 2.2f, 5.72f },
        (Vector3){ 2.3f, 0.45f, 0.05f },
        AIRPORT_SIGN_SCR
    );


    /*
     * -------------------------------------------------------------
     * Check-in counters
     * -------------------------------------------------------------
     */

    for (int i = -2; i <= 2; i++)
    {
        StaticMeshAddCube(
            &terminalAssets.furniture,
            (Vector3){ i * 10.0f, 1.0f, -7.0f },
            (Vector3){ 3.2f, 1.1f, 1.2f },
            AIRPORT_STONE
        );
    }


    /*
     * -------------------------------------------------------------
     * Waiting chairs
     * -------------------------------------------------------------
     */

    for (int row = -1; row <= 1; row++)
    {
        for (int i = -4; i <= 4; i++)
        {
            Vector3 seatPos = {
                i * 3.0f,
                0.55f,
                row * 4.0f
            };

            StaticMeshAddCube(
                &terminalAssets.furniture,
                seatPos,
                (Vector3){ 1.3f, 0.15f, 0.6f },
                AIRPORT_SEAT
            );

            StaticMeshAddCube(
                &terminalAssets.furniture,
                (Vector3){
                    seatPos.x,
                    1.0f,
                    seatPos.z - 0.35f
                },
                (Vector3){ 1.3f, 0.5f, 0.1f },
                AIRPORT_SEAT
            );
        }
    }


    /*
     * -------------------------------------------------------------
     * Lounge clusters
     * -------------------------------------------------------------
     */

    /*
     * Cluster 1
     */
    StaticMeshAddCube(
        &terminalAssets.furniture,
        (Vector3){ -22, 0.35f, -8 },
        (Vector3){ 3.0f, 0.5f, 1.1f },
        AIRPORT_SEAT
    );

    StaticMeshAddCube(
        &terminalAssets.furniture,
        (Vector3){ -22, 0.75f, -8.45f },
        (Vector3){ 3.0f, 0.9f, 0.2f },
        AIRPORT_SEAT
    );

    /*
     * Cluster 2
     */
    StaticMeshAddCube(
        &terminalAssets.furniture,
        (Vector3){ 22, 0.35f, -8 },
        (Vector3){ 3.0f, 0.5f, 1.1f },
        AIRPORT_SEAT
    );

    StaticMeshAddCube(
        &terminalAssets.furniture,
        (Vector3){ 22, 0.75f, -8.45f },
        (Vector3){ 3.0f, 0.9f, 0.2f },
        AIRPORT_SEAT
    );

    /*
     * Cluster 3
     */
    StaticMeshAddCube(
        &terminalAssets.furniture,
        (Vector3){ -22, 0.35f, 8 },
        (Vector3){ 3.0f, 0.5f, 1.1f },
        AIRPORT_SEAT
    );

    StaticMeshAddCube(
        &terminalAssets.furniture,
        (Vector3){ -22, 0.75f, 7.55f },
        (Vector3){ 3.0f, 0.9f, 0.2f },
        AIRPORT_SEAT
    );

    /*
     * Cluster 4
     */
    StaticMeshAddCube(
        &terminalAssets.furniture,
        (Vector3){ 22, 0.35f, 8 },
        (Vector3){ 3.0f, 0.5f, 1.1f },
        AIRPORT_SEAT
    );

    StaticMeshAddCube(
        &terminalAssets.furniture,
        (Vector3){ 22, 0.75f, 7.55f },
        (Vector3){ 3.0f, 0.9f, 0.2f },
        AIRPORT_SEAT
    );


    /*
     * Lounge wooden supports
     */
    float loungeX[] = { -22.0f, 22.0f, -22.0f, 22.0f };
    float loungeZ[] = { -8.0f, -8.0f, 8.0f, 8.0f };

    for (int i = 0; i < 4; i++)
    {
        StaticMeshAddCube(
            &terminalAssets.furniture,
            (Vector3){
                loungeX[i] - 1.5f,
                0.55f,
                loungeZ[i]
            },
            (Vector3){ 0.2f, 0.7f, 1.1f },
            AIRPORT_WOOD
        );

        StaticMeshAddCube(
            &terminalAssets.furniture,
            (Vector3){
                loungeX[i] + 1.5f,
                0.55f,
                loungeZ[i]
            },
            (Vector3){ 0.2f, 0.7f, 1.1f },
            AIRPORT_WOOD
        );
    }


    /*
     * -------------------------------------------------------------
     * Departure boards
     * -------------------------------------------------------------
     */

    for (int i = -1; i <= 1; i++)
    {
        StaticMeshAddCube(
            &terminalAssets.metal,
            (Vector3){ i * 10.0f, 7.0f, 10.7f },
            (Vector3){ 4.2f, 1.7f, 0.4f },
            AIRPORT_SIGN_FRAME
        );

        StaticMeshAddCube(
            &terminalAssets.lights,
            (Vector3){ i * 10.0f, 7.0f, 10.92f },
            (Vector3){ 3.7f, 1.25f, 0.05f },
            AIRPORT_SIGN_SCR
        );
    }


    /*
     * -------------------------------------------------------------
     * Glass partition
     * -------------------------------------------------------------
     */

    for (float px = -20.0f; px <= 20.0f; px += 10.0f)
    {
        StaticMeshAddCylinder(
            &terminalAssets.metal,
            (Vector3){ px, 1.05f, -3.3f },
            0.2f,
            0.2f,
            1.1f,
            8,
            AIRPORT_CHROME
        );
    }

    StaticMeshAddCube(
        &terminalAssets.glass,
        (Vector3){ 0, 1.6f, -3.3f },
        (Vector3){ 50.0f, 3.2f, 0.1f },
        AIRPORT_GLASS
    );


    /*
     * -------------------------------------------------------------
     * Ceiling light grid
     * -------------------------------------------------------------
     */

    for (float zPos = -8.0f; zPos <= 8.0f; zPos += 4.0f)
    {
        for (float xPos = -24.0f; xPos <= 24.0f; xPos += 8.0f)
        {
            StaticMeshAddCube(
                &terminalAssets.lights,
                (Vector3){ xPos, 9.6f, zPos },
                (Vector3){ 1.2f, 0.1f, 0.6f },
                AIRPORT_LIGHT
            );
        }
    }


    /*
     * -------------------------------------------------------------
     * Interior plants
     * -------------------------------------------------------------
     */

    StaticMeshAddCylinder(
        &terminalAssets.plants,
        (Vector3){ -24, 0.4f, 8 },
        0.7f,
        0.5f,
        0.8f,
        8,
        AIRPORT_POT
    );

    StaticMeshAddSphere(
        &terminalAssets.plants,
        (Vector3){ -24, 1.3f, 8 },
        0.9f,
        AIRPORT_LEAF
    );

    StaticMeshAddCylinder(
        &terminalAssets.plants,
        (Vector3){ 24, 0.4f, 8 },
        0.7f,
        0.5f,
        0.8f,
        8,
        AIRPORT_POT
    );

    StaticMeshAddSphere(
        &terminalAssets.plants,
        (Vector3){ 24, 1.3f, 8 },
        0.9f,
        AIRPORT_LEAF
    );
}


static void BuildHangarGeometry(void)
{
    /*
     * Floor
     */
    StaticMeshAddCube(
        &terminalAssets.hangarFloor,
        (Vector3){ 0, 0.1f, 0 },
        (Vector3){ 26, 0.2f, 32 },
        GRAY
    );

    /*
     * Taxi / center line
     */
    StaticMeshAddCube(
        &terminalAssets.hangarFloor,
        (Vector3){ 0, 0.12f, 0 },
        (Vector3){ 0.3f, 0.02f, 28 },
        AIRPORT_MARKING
    );

    /*
     * Rear wall
     */
    StaticMeshAddCube(
        &terminalAssets.hangarWall,
        (Vector3){ 0, 4.5f, -16 },
        (Vector3){ 26, 9, 0.4f },
        AIRPORT_HANGAR
    );

    /*
     * Side walls
     */
    StaticMeshAddCube(
        &terminalAssets.hangarWall,
        (Vector3){ -13, 4.5f, 0 },
        (Vector3){ 0.4f, 9, 32 },
        AIRPORT_HANGAR
    );

    StaticMeshAddCube(
        &terminalAssets.hangarWall,
        (Vector3){ 13, 4.5f, 0 },
        (Vector3){ 0.4f, 9, 32 },
        AIRPORT_HANGAR
    );

    /*
     * Roof
     */
    StaticMeshAddCube(
        &terminalAssets.hangarRoof,
        (Vector3){ 0, 9.0f, 0 },
        (Vector3){ 25.4f, 0.4f, 31.4f },
        AIRPORT_ROOF
    );

    /*
     * Steel ribs
     */
    for (float zPos = -14.0f; zPos <= 14.0f; zPos += 4.0f)
    {
        StaticMeshAddCube(
            &terminalAssets.hangarMetal,
            (Vector3){ -12.5f, 4.5f, zPos },
            (Vector3){ 0.3f, 9.0f, 0.3f },
            AIRPORT_METAL
        );

        StaticMeshAddCube(
            &terminalAssets.hangarMetal,
            (Vector3){ 12.5f, 4.5f, zPos },
            (Vector3){ 0.3f, 9.0f, 0.3f },
            AIRPORT_METAL
        );

        StaticMeshAddCube(
            &terminalAssets.hangarMetal,
            (Vector3){ 0, 8.2f, zPos },
            (Vector3){ 25.0f, 0.2f, 0.2f },
            AIRPORT_METAL
        );
    }

    /*
     * Ceiling lights
     */
    for (float zPos = -12.0f; zPos <= 12.0f; zPos += 6.0f)
    {
        StaticMeshAddCube(
            &terminalAssets.hangarMetal,
            (Vector3){ 0, 8.0f, zPos },
            (Vector3){ 3.0f, 0.1f, 3.0f },
            AIRPORT_LIGHT
        );
    }

    /*
     * Rear office
     */
    StaticMeshAddCube(
        &terminalAssets.hangarFurniture,
        (Vector3){ 0, 2.0f, -13 },
        (Vector3){ 10, 4, 4 },
        AIRPORT_WALL
    );

    StaticMeshAddCube(
        &terminalAssets.hangarGlass,
        (Vector3){ 0, 2.6f, -11.0f },
        (Vector3){ 8, 1.5f, 0.1f },
        AIRPORT_GLASS_DARK
    );

    StaticMeshAddCube(
        &terminalAssets.hangarRoof,
        (Vector3){ 0, 4.2f, -13 },
        (Vector3){ 10.5f, 0.3f, 4.5f },
        AIRPORT_ROOF
    );

    /*
     * Maintenance platforms
     */
    for (float zPos = -8.0f; zPos <= 8.0f; zPos += 8.0f)
    {
        StaticMeshAddCube(
            &terminalAssets.hangarMetal,
            (Vector3){ -10.5f, 0.8f, zPos },
            (Vector3){ 3.0f, 0.6f, 2.0f },
            AIRPORT_METAL
        );
    }

    /*
     * Tool stations
     */
    for (float zPos = -8.0f; zPos <= 8.0f; zPos += 8.0f)
    {
        StaticMeshAddCube(
            &terminalAssets.hangarFurniture,
            (Vector3){ 10.5f, 0.8f, zPos },
            (Vector3){ 2.4f, 0.6f, 1.8f },
            AIRPORT_STONE
        );
    }

    /*
     * Storage crates
     */
    for (int i = 0; i < 6; i++)
    {
        Vector3 cratePos = {
            8.0f + (i % 2) * 2.0f,
            0.7f,
            -12.0f + (i / 2) * 2.5f
        };

        StaticMeshAddCube(
            &terminalAssets.hangarFurniture,
            cratePos,
            (Vector3){ 1.4f, 1.4f, 1.4f },
            AIRPORT_WOOD
        );
    }

    /*
     * Side windows
     */
    for (float zPos = -10.0f; zPos <= 10.0f; zPos += 10.0f)
    {
        StaticMeshAddCube(
            &terminalAssets.hangarGlass,
            (Vector3){ -12.85f, 5.0f, zPos },
            (Vector3){ 0.1f, 2.0f, 3.0f },
            AIRPORT_GLASS_DARK
        );

        StaticMeshAddCube(
            &terminalAssets.hangarGlass,
            (Vector3){ 12.85f, 5.0f, zPos },
            (Vector3){ 0.1f, 2.0f, 3.0f },
            AIRPORT_GLASS_DARK
        );
    }

    /*
     * Front header beam
     */
    StaticMeshAddCube(
        &terminalAssets.hangarMetal,
        (Vector3){ 0, 8.7f, 15.8f },
        (Vector3){ 26, 0.5f, 0.4f },
        AIRPORT_METAL
    );
}

// ---------------------------------------------------------------------
// Site-wide fixed-shape landmarks
//
// These all used to be redrawn from scratch every frame with
// DrawCube()/DrawCylinder() immediate-mode calls. Their shape never
// changes at runtime (only where they get placed does), so - just
// like the terminal and hangar above - they're built once here and
// simply translated into place at draw time.
// ---------------------------------------------------------------------

static void BuildApron(void)
{
    StaticMeshAddCube(
        &terminalAssets.apron,
        (Vector3){ 0, 0, 0 },
        (Vector3){ 140, 0.02f, 100 },
        AIRPORT_APRON
    );
}

static void BuildControlTower(void)
{
    StaticMeshAddCylinder(&terminalAssets.tower, (Vector3){ 0, 13.0f, 0 },  4.8f, 3.3f,  1.0f, 12, AIRPORT_STONE);
    StaticMeshAddCylinder(&terminalAssets.tower, (Vector3){ 0, 0,    0 },  4.0f, 3.2f, 26.0f, 12, AIRPORT_TOWER);
    StaticMeshAddCylinder(&terminalAssets.tower, (Vector3){ 0, 16.0f, 0 }, 5.0f, 5.5f,  5.0f, 12, AIRPORT_GLASS_DARK);

    // Balcony ring at the cab base.
    StaticMeshAddCylinder(&terminalAssets.tower, (Vector3){ 0, 16.1f, 0 }, 5.7f, 5.7f, 0.15f, 16, AIRPORT_CHROME);
    StaticMeshAddCylinder(&terminalAssets.tower, (Vector3){ 0, 18.0f, 0 }, 5.8f, 5.8f, 0.6f,  12, AIRPORT_ROOF);

    StaticMeshAddCylinder(&terminalAssets.tower, (Vector3){ 0, 20.0f, 0 }, 0.08f, 0.08f, 3.0f, 6, AIRPORT_CHROME);
    StaticMeshAddSphere(&terminalAssets.tower, (Vector3){ 0, 21.7f, 0 }, 0.35f, AIRPORT_BEACON);
}

static void BuildWindsock(void)
{
    /*
     * Pole.
     */
    StaticMeshAddCylinder(
        &terminalAssets.windsock,
        (Vector3){ 0, 0, 0 },
        0.15f, 0.15f, 6.0f, 8,
        AIRPORT_METAL
    );

    /*
     * Sock. Previously this was a DrawCylinder() rotated 90 degrees
     * about Z via rlPushMatrix()/rlRotatef() to lay it on its side.
     * StaticMeshAddBranch() builds a cone directly between two points,
     * so the same shape can be baked without any matrix trick at all -
     * this is exactly the "handrail"-style primitive it's meant for.
     */
    StaticMeshAddBranch(
        &terminalAssets.windsock,
        (Vector3){ 1.2f, 5.7f, 0.0f },
        (Vector3){ 3.6f, 5.7f, 0.0f },
        0.6f, 0.05f, 10,
        ORANGE
    );
}

static void BuildBench(void)
{
    StaticMeshAddCube(&terminalAssets.bench, (Vector3){ 0,  0.3f,  0.0f  }, (Vector3){ 1.6f, 0.08f, 0.5f  }, AIRPORT_WOOD);
    StaticMeshAddCube(&terminalAssets.bench, (Vector3){ 0,  0.55f, -0.2f }, (Vector3){ 1.6f, 0.4f,  0.06f }, AIRPORT_WOOD);
    StaticMeshAddCube(&terminalAssets.bench, (Vector3){ -0.7f, 0.15f, 0.0f }, (Vector3){ 0.08f, 0.3f, 0.5f }, AIRPORT_METAL);
    StaticMeshAddCube(&terminalAssets.bench, (Vector3){  0.7f, 0.15f, 0.0f }, (Vector3){ 0.08f, 0.3f, 0.5f }, AIRPORT_METAL);
}

static void BuildParkingLot(void)
{
    /*
     * Pad.
     */
    StaticMeshAddCube(
        &terminalAssets.parkingLot,
        (Vector3){ 0, 0.06f, 0 },
        (Vector3){ 4.0f * 20.0f, 0.02f, 3.0f * 15.0f },
        AIRPORT_APRON
    );

    /*
     * Lane markings.
     */
    for (int row = -2; row <= 2; row++)
    {
        StaticMeshAddCube(
            &terminalAssets.parkingLot,
            (Vector3){ row * 10.0f, 0.02f, 0 },
            (Vector3){ 2.2f * 5.0f, 0.02f, 0.3f },
            AIRPORT_MARKING
        );
    }
}





void UnloadAirport(void)
{
    UnloadStaticMeshBatch(&terminalAssets.wall);
    UnloadStaticMeshBatch(&terminalAssets.glass);
    UnloadStaticMeshBatch(&terminalAssets.roof);
    UnloadStaticMeshBatch(&terminalAssets.metal);
    UnloadStaticMeshBatch(&terminalAssets.stone);
    UnloadStaticMeshBatch(&terminalAssets.furniture);
    UnloadStaticMeshBatch(&terminalAssets.lights);
    UnloadStaticMeshBatch(&terminalAssets.plants);
    
    UnloadStaticMeshBatch(&terminalAssets.hangarFloor);
	UnloadStaticMeshBatch(&terminalAssets.hangarWall);
	UnloadStaticMeshBatch(&terminalAssets.hangarRoof);
	UnloadStaticMeshBatch(&terminalAssets.hangarMetal);
	UnloadStaticMeshBatch(&terminalAssets.hangarGlass);
	UnloadStaticMeshBatch(&terminalAssets.hangarFurniture);

    UnloadStaticMeshBatch(&terminalAssets.apron);
    UnloadStaticMeshBatch(&terminalAssets.tower);
    UnloadStaticMeshBatch(&terminalAssets.windsock);
    UnloadStaticMeshBatch(&terminalAssets.bench);
    UnloadStaticMeshBatch(&terminalAssets.parkingLot);
}
// ---------------------------------------------------------------------
// Small reusable pieces (local-space helpers; all coordinates are
// relative to whatever transform is currently on the rlgl matrix stack)
//
// Windsock and bench now just place the StaticMeshBatch that was baked
// once in InitAirport() (see BuildWindsock()/BuildBench() above) rather
// than re-issuing DrawCube()/DrawCylinder() calls every frame. Bench in
// particular is a good example of *reuse*: one baked mesh, drawn from
// four different transforms in DrawParkingLot() below.
// ---------------------------------------------------------------------

static void DrawWindsockAt(Vector3 pos)
{
    rlPushMatrix();
        rlTranslatef(pos.x, pos.y, pos.z);
        DrawStaticMeshBatch(&terminalAssets.windsock);
    rlPopMatrix();
}

static void DrawBench(Vector3 pos)
{
    rlPushMatrix();
        rlTranslatef(pos.x, pos.y, pos.z);
        DrawStaticMeshBatch(&terminalAssets.bench);
    rlPopMatrix();
}

// ---------------------------------------------------------------------
// Runway: dashed centerline, threshold bars, and edge lights
// ---------------------------------------------------------------------

static void DrawRunway(float length, float width)
{
    DrawCube((Vector3){ 0, 0.01f, 0 }, width, 0.05f, length, AIRPORT_ASPHALT);

    // Dashed centerline.
    float dashLength = 6.0f, dashGap = 6.0f;
    float zCursor = -length * 0.5f + dashGap;
    while (zCursor < length * 0.5f - dashGap)
    {
        DrawCube((Vector3){ 0, 0.03f, zCursor + dashLength * 0.5f }, 1.2f, 0.02f, dashLength, AIRPORT_MARKING);
        zCursor += dashLength + dashGap;
    }

    // Threshold bars near each end.
    for (int dir = -1; dir <= 1; dir += 2)
    {
        DrawCube((Vector3){ 0, 0.03f, dir * (length * 0.5f - 6.0f) }, width - 2.0f, 0.02f, 3.0f, AIRPORT_MARKING);
    }

    // Edge lights.
    float spacing = 20.0f;
    int count = (int)(length / spacing);
    for (int i = 0; i < count; i++)
    {
        float zPos = -length * 0.5f + i * spacing;
        for (int side = -1; side <= 1; side += 2)
        {
            DrawSphere((Vector3){ side * (width * 0.5f + 0.5f), 0.25f, zPos }, 0.25f, AIRPORT_LIGHT);
        }
    }
}

// ---------------------------------------------------------------------
// Control tower
//
// The terminal building itself (exterior shell, curtain walls, and
// interior) is drawn straight from the cached StaticMeshBatch built in
// BuildTerminalExterior()/BuildTerminalCurtainWalls()/BuildTerminalInterior()
// - see the "cached terminal" block in DrawAirport() below - so there's
// no separate DrawTerminalBuilding() here anymore.
// ---------------------------------------------------------------------

static void DrawControlTower(Vector3 pos)
{
    rlPushMatrix();
        rlTranslatef(pos.x, pos.y+12, pos.z);
        DrawStaticMeshBatch(&terminalAssets.tower);
    rlPopMatrix();
}

// Hangar (with an F-16-shaped placeholder silhouette in place of the  external createF16() model referenced by the three.js version)

static void DrawHangarBuilding(Vector3 pos, float rotationYDeg)
{
    rlPushMatrix();
	rlTranslatef(pos.x, pos.y, pos.z);
    rlRotatef(rotationYDeg, 0.0f, 1.0f, 0.0f);
	/*
      STATIC HANGAR GEOMETRY
     */
	DrawStaticMeshBatch(&terminalAssets.hangarFloor);
    DrawStaticMeshBatch(&terminalAssets.hangarWall);
    DrawStaticMeshBatch(&terminalAssets.hangarRoof);
    DrawStaticMeshBatch(&terminalAssets.hangarMetal);
    DrawStaticMeshBatch(&terminalAssets.hangarGlass);
    DrawStaticMeshBatch(&terminalAssets.hangarFurniture);
    rlPopMatrix();
}


// ---------------------------------------------------------------------
// Landside: parking lot, access road, entrance gate sign, benches
// ---------------------------------------------------------------------

static void DrawParkingLot(Vector3 pos, Vector3 terminalPos)
{
    // Pad + lane markings never change shape, only where the lot sits,
    // so they're baked once (BuildParkingLot()) and just translated here.
    rlPushMatrix();
        rlTranslatef(pos.x, pos.y, pos.z);
        DrawStaticMeshBatch(&terminalAssets.parkingLot);
    rlPopMatrix();

    // The access road's length depends on both this lot's position and
    // the terminal's, so unlike the pad above it can't be baked as a
    // fixed-size mesh - it stays a plain immediate-mode draw.
    Vector3 roadCenter = { (terminalPos.x + 30.0f + pos.x - 36.0f) * 0.5f, 0.012f, pos.z };
    float roadLength = fabsf((terminalPos.x + 30.0f) - (pos.x - 36.0f));
    DrawCube(roadCenter, roadLength, 0.02f, 10.0f, AIRPORT_ASPHALT);

    // Entrance gate sign.
    DrawCube((Vector3){ pos.x, 2.4f, terminalPos.z - 22.0f }, 6.0f, 3.6f, 0.6f, AIRPORT_SIGN_FRAME);

    // Drop-off benches.
    float dxs[4] = { -15.0f, -5.0f, 5.0f, 15.0f };
    for (int i = 0; i < 4; i++)
        DrawBench((Vector3){ terminalPos.x + dxs[i], 0.0f, terminalPos.z + 18.0f });
         /* F-16 */
    if (airportF16Initialized)
    {
        DrawF16(&airportF16);
        DrawF15(&airportF15);
    }
}

// DrawAirport: assembles the pieces above, mirroring createAirport()
void DrawAirport(const AirportRegion *airport)
{
    if (airport == NULL) return;

    float runwayLength =
        (airport->runwayLength > 0.0f)
        ? airport->runwayLength
        : AIRPORT_DEFAULT_RUNWAY_LENGTH;

    float runwayWidth =
        (airport->runwayWidth > 0.0f)
        ? airport->runwayWidth
        : AIRPORT_DEFAULT_RUNWAY_WIDTH;

    rlPushMatrix();

    rlTranslatef(
        airport->position.x,
        airport->position.y,
        airport->position.z
    );

    rlRotatef(
        airport->rotationY * RAD2DEG,
        0.0f, 1.0f, 0.0f
    );

    DrawRunway(runwayLength, runwayWidth);
	float apronX = runwayWidth * 0.5f + 70.0f;
    float apronZ = runwayLength * 0.5f - 150.0f;

    rlPushMatrix();
        rlTranslatef(apronX, 0.015f, apronZ);
        DrawStaticMeshBatch(&terminalAssets.apron);
    rlPopMatrix();

    /* ... other airport objects ... */

    float terminalX = runwayWidth * 0.5f + 90.0f;
    float terminalZ = apronZ;

    /* NEW: cached terminal */
    rlPushMatrix();

    rlTranslatef(
        terminalX,
        0.0f,
        terminalZ
    );

    DrawStaticMeshBatch(&terminalAssets.wall);
    DrawStaticMeshBatch(&terminalAssets.glass);
    DrawStaticMeshBatch(&terminalAssets.roof);
    DrawStaticMeshBatch(&terminalAssets.metal);
    DrawStaticMeshBatch(&terminalAssets.stone);
	DrawStaticMeshBatch(&terminalAssets.furniture);
	DrawStaticMeshBatch(&terminalAssets.lights);
	DrawStaticMeshBatch(&terminalAssets.plants);
    rlPopMatrix();

    /* Control tower */
    DrawControlTower(
        (Vector3){
            runwayWidth * 0.5f + 55.0f,
            0,
            runwayLength * 0.5f - 190.0f
        }
    );

    /* Hangar */
    DrawHangarBuilding(
        (Vector3){
            runwayWidth * 0.5f + 60.0f,
            0,
            runwayLength * 0.5f - 60.0f
        },
        90.0f
    );

    /* Windsock */
    DrawWindsockAt(
        (Vector3){
            runwayWidth * 0.5f + 6.0f,
            0,
            runwayLength * 0.5f - 15.0f
        }
    );

    /* Parking */
    float parkingX = terminalX + 78.0f;
	DrawParkingLot(
        (Vector3){
            parkingX,
            0,
            terminalZ + 15.0f
        },
        (Vector3){
            terminalX,
            0,
            terminalZ
        }
    );

    rlPopMatrix();
}
