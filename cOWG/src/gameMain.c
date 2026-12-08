#include "tree.h"
#include "tree.c"
#include "bank.h"
#include "bank.c"
#include "chunk.h"
#include "chunk.c"
#include "village.h"
#include "village.c"
#include <stdlib.h>
#include <math.h>
#include "stadium.c"
#include "stadium.h"
#include "iceBerg.h"
#include "iceBerg.c"
#include "raylib.h"
#include "raymath.h"
#include "weather.h"
#include "weather.c"
#include "university.h"
#include "university.c"
#include "GraphicsConfig.h"
#include "GraphicsConfig.c"
#include "landcruiser.h"
#include "landcruiser.c"
#include "pedestrian.h"
#include "pedestrian.c"
#include "createBlackBot.h"
#include "createBlackBot.c"
#include "airport.h"
#include "airport.c"
#include "warehouse.h"
#include "warehouse.c"
#include "staticMesh.h"
#include "staticMesh.c"
#include "urban.h"
#include "urban.c"
#include "towerBuilding.h"
#include "towerBuilding.c"
#include "financialCity.h"
#include "financialCity.c"
#include "customTree.h"
#include "customTree.c"
#include "customTree2.h"
#include "customTree2.c"
#include "treeCluster.h"
#include "treeCluster.c"
#include "streetBoard.c"
#include "streetBoard.h"
#include "vehicalsCreation.h"
#include "vehicalsCreation.c"
#include "cementIndustry.h"
#include "cementIndustry.c"
#include "createLegoBatman.h"
#include "createLegoBatman.c"
#include "busStation.h"
#include "busStation.c"
// Terrain configuration
#define TERRAIN_SIZE      5200.0f   // World-space width/length of the terrain
#define TERRAIN_RES       200      // Number of grid subdivisions per side
#define TERRAIN_MAX_HEIGHT 8.0f    // Max height of hills
#define LANDMARK_CULL_DISTANCE 500.0f
#define MOUNTAINS_CULL_DISTANCE 900.0f
static const Vector3 STADIUM_POS    = { 900.0f, 0.0f, 300.0f };
static const Vector3 UNIVERSITY_POS = { -190.0f, 0.2f, 860.0f };
static const Vector3 UNI_GATE_POS   = { -220.0f, 2.5f, 310.0f };
static const Vector3 BANK_POS       = {  206.0f, 0.0f, -1031.0f };
static const Vector3 BLACKBOT_POS={ 500.0f, 0.0f, -400.0f  };
static const Vector3 FINANCIAL_DISTRICT_POS = { -900.0f, 0.0f, 400.0f };
static const Vector3 BUS_STATION_POS={20.0f, 0.0f, -100.0f };

static const Vector3 PETROL_PUMP_POS = {
    40.0f,
    0.0f,
    40.0f
};
static const Vector3 TOWER_POS = { +300.0f, 0.0f, 100.0f };
static const Vector3 STREETBOARD_POS = { 30.0f, 11.0f, -12.0f };
#define MAIN_ROAD_WIDTH 14.0f
static const Color MAIN_ROAD_COLOR   = { 45,  45,  48,  255 };
static const Color MAIN_ROAD_MARKING = { 230, 230, 220, 255 };

static void DrawCrossRoads(void)
{
    // North-South road (runs the full length along Z).
    DrawCube((Vector3){ 0.0f, 0.05f, 0.0f }, MAIN_ROAD_WIDTH, 0.1f, TERRAIN_SIZE, MAIN_ROAD_COLOR);
    // East-West road (runs the full length along X).
    DrawCube((Vector3){ 0.0f, 0.05f, 0.0f }, TERRAIN_SIZE, 0.1f, MAIN_ROAD_WIDTH, MAIN_ROAD_COLOR);

    // Dashed centerlines in all four directions, kept clear of the
    // crossing in the middle so the intersection reads as open pavement.
    float dash = 8.0f, gap = 6.0f, half = TERRAIN_SIZE * 0.5f;
    float clear = MAIN_ROAD_WIDTH * 0.5f + 4.0f;

    for (float d = clear; d < half - dash; d += dash + gap)
    {
        DrawCube((Vector3){ 0.0f, 0.11f,  d + dash * 0.5f }, 0.6f, 0.02f, dash, MAIN_ROAD_MARKING);
        DrawCube((Vector3){ 0.0f, 0.11f, -d - dash * 0.5f }, 0.6f, 0.02f, dash, MAIN_ROAD_MARKING);
        DrawCube((Vector3){  d + dash * 0.5f, 0.11f, 0.0f }, dash, 0.02f, 0.6f, MAIN_ROAD_MARKING);
        DrawCube((Vector3){ -d - dash * 0.5f, 0.11f, 0.0f }, dash, 0.02f, 0.6f, MAIN_ROAD_MARKING);
    }
}

// ---------------------------------------------------------------
// Shops lining the crossroads
//
// DrawElegantShop()'s local footprint is ~14 wide (X) x 10 deep (Z),
// with its "front" (glass/parking side) facing +Z at rotationY == 0.
//
// Rather than a fixed handful of shops, this scatters a whole strip of
// them along BOTH directions of BOTH roads (all four arms), out to
// CROSSROAD_SHOP_EXTENT from the intersection -- i.e. the half-length
// of each road arm, since the road already runs from -TERRAIN_SIZE/2
// to +TERRAIN_SIZE/2 through the crossing. CROSSROAD_SHOP_SPACING
// controls how "distant" consecutive shops in a row are from each
// other; CROSSROAD_SHOP_SETBACK controls how far they sit past the
// road edge. Tune those two to taste -- smaller spacing/extent = more
// shops, larger = fewer and further apart.
// ---------------------------------------------------------------
#define CROSSROAD_SHOP_SETBACK   14.0f                     // gap from road edge to shop front
#define CROSSROAD_SHOP_SPACING   120.0f                     // distance between shops along a road (keeps them well spread out)
#define CROSSROAD_SHOP_START     40.0f                     // first shop's offset from the intersection
#define CROSSROAD_SHOP_EXTENT    (TERRAIN_SIZE * 0.25f)     // how far out each row runs -- the half-length of a road arm
#define CROSSROAD_SHOP_MAX       256                        // hard cap on the placement array

typedef struct
{
    Vector3 position;
    float   rotationY;
} CrossroadShopPlacement;

static CrossroadShopPlacement crossroadShops[CROSSROAD_SHOP_MAX];
static int crossroadShopCount = 0;

// Lays down one row of shops running parallel to a road, on one side
// of the crossing road, extending in one direction away from the
// intersection.
//   axis     - 0: row runs along X (shops flank the East-West road)
//              1: row runs along Z (shops flank the North-South road)
//   sideSign - +1 or -1: which side of the crossing road the row sits on
//   dirSign  - +1 or -1: which direction along the road the row extends
static void AddCrossroadShopRow(int axis, float sideSign, float dirSign)
{
    float setback = MAIN_ROAD_WIDTH * 0.5f + CROSSROAD_SHOP_SETBACK;

    for (float d = CROSSROAD_SHOP_START; d <= CROSSROAD_SHOP_EXTENT; d += CROSSROAD_SHOP_SPACING)
    {
        if (crossroadShopCount >= CROSSROAD_SHOP_MAX)
            return;

        float along = d * dirSign;
        Vector3 pos;
        float rot;

        if (axis == 0)
        {
            // Row runs along X, beside the East-West road.
            pos = (Vector3){ along, 0.0f, sideSign * setback };
            rot = (sideSign > 0.0f) ? PI : 0.0f; // front faces back toward the road
        }
        else
        {
            // Row runs along Z, beside the North-South road.
            pos = (Vector3){ sideSign * setback, 0.0f, along };
            rot = (sideSign > 0.0f) ? -PI * 0.5f : PI * 0.5f;
        }

        crossroadShops[crossroadShopCount++] = (CrossroadShopPlacement){ pos, rot };
    }
}

static void InitCrossroadShops(void)
{
    crossroadShopCount = 0;

    // East-West road: rows on both sides of it (north and south),
    // each running both east and west out to CROSSROAD_SHOP_EXTENT.
    AddCrossroadShopRow(0,  1.0f,  1.0f);
    AddCrossroadShopRow(0,  1.0f, -1.0f);
    AddCrossroadShopRow(0, -1.0f,  1.0f);
    AddCrossroadShopRow(0, -1.0f, -1.0f);

    // North-South road: rows on both sides of it (east and west),
    // each running both north and south out to CROSSROAD_SHOP_EXTENT.
    AddCrossroadShopRow(1,  1.0f,  1.0f);
    AddCrossroadShopRow(1,  1.0f, -1.0f);
    AddCrossroadShopRow(1, -1.0f,  1.0f);
    AddCrossroadShopRow(1, -1.0f, -1.0f);
}

static void DrawCrossroadShops(Camera3D camera)
{
    for (int i = 0; i < crossroadShopCount; i++)
    {
        if (Vector3Distance(camera.position, crossroadShops[i].position) < LANDMARK_CULL_DISTANCE)
        {
            DrawElegantShop(crossroadShops[i].position, crossroadShops[i].rotationY);
        }
    }
}

static Mesh gateMesh;
static Material gateMat;
static Texture2D gateTex;
Color darkGreenGround  = { 0x35, 0x5c, 0x32, 255 };

// Snowy mountain/iceberg region -- created in main() via CreateIceBergRegion(),
// but declared here (global) so GetTerrainHeightAt() below can blend its
// height into the flat terrain's collision/movement height.
static IceBergRegion mountains;
#define MOUNTAINS_CENTER_X -600.0f
#define MOUNTAINS_CENTER_Z -700.0f


static float TerrainHeight(float x, float z)
{
    (void)x;
    (void)z;
    return 0.0f;
}
// Bilinear-interpolated height lookup so movement across the mesh is smooth
// instead of snapping between per-vertex heights.
static float GetTerrainHeightAt(float worldX, float worldZ)
{
    float flat = TerrainHeight(worldX, worldZ);
    float mountain = IceBergGetHeightAt(&mountains, worldX, worldZ);
    return (mountain > flat) ? mountain : flat;
}
// Build a Mesh for the terrain using the same height function used for
// collision, so the visual surface and the "walkable" surface always match.


int main(void)
{
    // Initialization
    const int screenWidth = 1280;
    const int screenHeight = 720;
	ConfigureGraphicsWindow();
	InitWindow(screenWidth, screenHeight, "raylib Terrain Demo - WASD to move, mouse to look");
	
	SetTargetFPS(50);
	InitGraphicsConfig(screenWidth, screenHeight);
	rlRenderBatch bigBatch = rlLoadRenderBatch(1, 8192 * 8); // 8x the default vertex capacity
	rlSetRenderBatchActive(&bigBatch);
	InitAirport();
	InitBank();

	// Forest: chunk-streamed like village.c's houses -- trees are only
	// generated/uploaded once the player is near their chunk, and
	// unloaded again once they're far away. Positions are spaced apart
	// (based on each tree's species/scale) instead of pure random scatter.
	TreeClusterSystem forest, forest2, smallForest;
	InitTreeClusterSystem(&forest);
	InitTreeClusterSystem(&forest2);
	InitTreeClusterSystem(&smallForest);
	ScatterTreeCluster(
	    &forest,
	    (Vector3){ -606.0f, 0.0f, -631.0f }, // cluster center
	    52,                                // requested tree count
	    55.0f,                              // nominal cluster radius (may expand under placement pressure)
	    4.0f,                               // spacingPadding -- extra gap beyond each pair's combined canopy
	    1001                                 // seed
	);

ScatterTreeCluster(
	    &forest2,
	    (Vector3){ 606.0f, 0.0f, 1031.0f }, // cluster center
	    152,                                // requested tree count
	    100.0f,                              // nominal cluster radius (may expand under placement pressure)
	    4.0f,                               // spacingPadding -- extra gap beyond each pair's combined canopy
	    1001                                 // seed
	);

ScatterTreeCluster(
	    &smallForest,
	    (Vector3){ -130.0f, 0.0f, -180.0f }, // cluster center
	    42,                                // requested tree count
	    45.0f,                              // nominal cluster radius (may expand under placement pressure)
	    1.0f,                               // spacingPadding -- extra gap beyond each pair's combined canopy
	    1001                                 // seed
	);



	InitStadium();
	InitUrban();
	InitCrossroadShops();
	mountains = CreateIceBergRegion(MOUNTAINS_CENTER_X, MOUNTAINS_CENTER_Z, ICEBERG_DEFAULT_SIZE, ICEBERG_DEFAULT_SEGMENTS);
	AirportRegion airport = CreateAirportDefault((Vector3){ 500.0f, 0.0f, -400.0f });
	Warehouse warehouse = CreateWarehouse((Vector3){ 60.0f, 0.0f, 60.0f });
	CementIndustry cementIndustry = CreateCementIndustry((Vector3){ 270.0f, 0.0f, 500.0f }, 0.0f);
	TowerBuilding tower = CreateTowerBuilding(TOWER_POS);
	FinancialCity financialCity = CreateFinancialCity(FINANCIAL_DISTRICT_POS);
	BusStation busStation = CreateBusStation(
			BUS_STATION_POS,
			0.0f,      // rotation Y
			2.3f,      // scale
			4,         // number of buses/bays
			(Color){ 10, 55, 70, 255 }
	);
	// Roadside billboard on the corner near the crossroads/warehouse.
	// rotY = 0 keeps the panel's default facing (+Z), which points
	// back across the road toward the intersection and the warehouse
	// beyond it -- swap in a real ad image path here.
	StreetBoard streetBoard;
	CreateRoadsideBillboard(
	    &streetBoard,
	    "/home/hitler/cLingoProj/assets/COD.png",
	    STREETBOARD_POS.x, STREETBOARD_POS.y, STREETBOARD_POS.z,
	    0.0f,
	    1.0f
	);
	
	//university MeshGate
	gateTex = LoadTexture("../assets/uniGate.png");
	ApplyPS1TextureFilter(gateTex);
	Material gateMat = LoadMaterialDefault();
    gateMat.maps[MATERIAL_MAP_DIFFUSE].texture = gateTex;
	gateMesh = GenMeshCube(20.6, 12.6, 0.2f);
	UploadMesh(&gateMesh, false);
	
//	InitTrees();
	InitUniversity();
	//InitPedestrians();
	
	
	Mesh groundMesh = GenMeshPlane(TERRAIN_SIZE, TERRAIN_SIZE, 1, 1);
	/* LoadModelFromMesh() uploads the mesh as needed. */
	Model groundModel = LoadModelFromMesh(groundMesh);
	DisableCursor(); // Lock + hide cursor for FPS-style mouse look
  
  //Tree Calls -- forest chunks upload themselves lazily in UpdateTreeClusterSystem() below
 
//weather init
InitWeather();
//village (chunk-streamed, like GTA3's zone loading)
InitVillage();
ScatterVillage(
    (Vector3){ 250.0f, 0.0f, 250.0f }, // center of the village
    18,                 // houseCount
    120.0f,             // radius
    GetTerrainHeightAt
);

   //BlackBot blackBot = CreateBlackBot((Vector3){ 5.0f, 0.0f, 0.0f });
   //BlackBot blackBot = CreateBlackBot((Vector3){0.0f, 0.0f, 0.0f});
   BlackBot blackBot = CreateBlackBot(  BLACKBOT_POS );
   //for stadium :  200.0f, 0.0f, -20.0f 
   //DrawUniversity((Vector3){-220.0f, 0.2f, 180.0f});			  
 //   blackBot.position.y = GetTerrainHeightAt(blackBot.position.x, blackBot.position.z);

	// landcruiser creation
	LandCruiser truck = CreateLandCruiser((Vector3){ 380.0f, 0.2f, -100.0f }, 0.0f, 1.0f, (Color){ 242, 242, 240, 255 });
	truck.position.y = GetTerrainHeightAt(truck.position.x, truck.position.z);

    // Third-person orbit camera state
    float camDistance   = 10.0f;
    float camYaw        = 0.0f;   // orbit around batman, radians
    float camPitch       = 0.35f;  // radians, clamped
    const float camPitchMin = -0.2f;
    const float camPitchMax = 1.3f;
    Camera3D camera = { 0 };
    camera.up = (Vector3){ 0.0f, 1.0f, 0.0f };
    camera.fovy = 60.0f;
    camera.projection = CAMERA_PERSPECTIVE;
    bool cursorLocked = true;
    // ---------------------------------------------------------------
    // Main game loop
    // ---------------------------------------------------------------
    while (!WindowShouldClose())
    {
        float dt = GetFrameTime();
        UpdateGraphicsConfig();

        // Toggle mouse capture with right-click/Tab, so the user can escape if needed.
        if (IsKeyPressed(KEY_TAB))
        {
            cursorLocked = !cursorLocked;
            if (cursorLocked) DisableCursor(); else EnableCursor();
        }

        // ---- Mouse look (orbit camera around batman) ----
        if (cursorLocked)
        {
            Vector2 mouseDelta = GetMouseDelta();
            camYaw   -= mouseDelta.x * 0.0035f;
            camPitch += mouseDelta.y * 0.0035f;
            if (camPitch < camPitchMin) camPitch = camPitchMin;
            if (camPitch > camPitchMax) camPitch = camPitchMax;
        }

        // Zoom with scroll wheel
        float wheel = GetMouseWheelMove();
        camDistance -= wheel * 1.0f;
        if (camDistance < 3.0f) camDistance = 3.0f;
        if (camDistance > 30.0f) camDistance = 30.0f;

        // Camera forward (flattened to XZ plane) defines "forward" for movement.
        // ---- WASD movement relative to camera facing ----
        Vector3 camForward = { -sinf(camYaw), 0.0f, -cosf(camYaw) };
        Vector3 camRight   = { cosf(camYaw), 0.0f, -sinf(camYaw) };

        Vector3 moveDir = { 0 };
        if (IsKeyDown(KEY_W)) moveDir = Vector3Add(moveDir, camForward);
        if (IsKeyDown(KEY_S)) moveDir = Vector3Subtract(moveDir, camForward);
        if (IsKeyDown(KEY_D)) moveDir = Vector3Add(moveDir, camRight);
        if (IsKeyDown(KEY_A)) moveDir = Vector3Subtract(moveDir, camRight);
        
        if (IsKeyPressed(KEY_F))
		{
			flying = !flying;

			if (!flying)
			{
				blackBot.grounded = true;
				blackBot.velocity.y = 0.0f;
				blackBot.jumpPhase = 0.0f;
			}
		}
		//update weather
		UpdateWeather(dt);
        UpdateBlackBot(&blackBot, moveDir, IsKeyPressed(KEY_SPACE), IsKeyDown(KEY_LEFT_SHIFT),
                          GetTerrainHeightAt, dt);
		UpdatePedestrians(dt, GetTerrainHeightAt);
		UpdateVillage(blackBot.position);
		UpdateTreeClusterSystem(&forest, blackBot.position);
		UpdateTreeClusterSystem(&forest2, blackBot.position);
		UpdateTreeClusterSystem(&smallForest, blackBot.position);
		
        // Clamp within terrain bounds
        float half = TERRAIN_SIZE * 0.5f - 1.0f;
        if (blackBot.position.x >  half) blackBot.position.x =  half;
        if (blackBot.position.x < -half) blackBot.position.x = -half;
        if (blackBot.position.z >  half) blackBot.position.z =  half;
        if (blackBot.position.z < -half) blackBot.position.z = -half;

        // ---- Update orbit camera to follow blackBot ----
        Vector3 target = blackBot.position;
        target.y += blackBot.height * 0.6f; // look roughly at chest/head height

        float cx = target.x + camDistance * cosf(camPitch) * sinf(camYaw);
        float cy = target.y + camDistance * sinf(camPitch);
        float cz = target.z + camDistance * cosf(camPitch) * cosf(camYaw);

        camera.position = (Vector3){ cx, cy, cz };
        camera.target = target;

        // ---------------------------------------------------------------
        // Draw
        // ---------------------------------------------------------------
				BeginDrawing();
				BeginPS1Frame();
				ClearBackground(GetWeatherSkyColor()); // driven by the current weather/day-night scenario
				BeginMode3D(camera);
				DrawModel(
						groundModel,
						(Vector3){0.0f,0.0f,0.0f},
						1.0f,
						darkGreenGround
			);
			
			if (Vector3Distance(camera.position, FINANCIAL_DISTRICT_POS) < MOUNTAINS_CULL_DISTANCE)
			DrawFinancialCity(&financialCity);
			
			if (Vector3Distance(camera.position, cementIndustry.position) < LANDMARK_CULL_DISTANCE)
			DrawCementIndustry(&cementIndustry);
			
			if (Vector3Distance(camera.position, TOWER_POS) < LANDMARK_CULL_DISTANCE)
			DrawTowerBuilding(&tower);
			
			if (Vector3Distance(camera.position, airport.position) < LANDMARK_CULL_DISTANCE)
						DrawAirport(&airport);
			
			if (Vector3Distance(camera.position, warehouse.position) < LANDMARK_CULL_DISTANCE)
			DrawWarehouse(&warehouse);
			
			if (Vector3Distance(camera.position, STREETBOARD_POS) < LANDMARK_CULL_DISTANCE)
			DrawRoadsideBillboard(&streetBoard);
			
			DrawCrossRoads();
			DrawCrossroadShops(camera);

				//university draw (landmark, single instance -- distance culled)
				if (Vector3Distance(camera.position, UNIVERSITY_POS) < LANDMARK_CULL_DISTANCE)
				{
					DrawUniversity(UNIVERSITY_POS);
					Matrix transform = MatrixTranslate(UNIVERSITY_POS.x, UNIVERSITY_POS.y+3, UNIVERSITY_POS.z+130);
					DrawMesh(gateMesh, gateMat, transform);
				}
				
				
				if (Vector3Distance(camera.position, BANK_POS) < LANDMARK_CULL_DISTANCE)
					DrawBank(BANK_POS);

				if (Vector3Distance(camera.position, STADIUM_POS) < LANDMARK_CULL_DISTANCE)
					DrawStadium(STADIUM_POS);

				if (Vector3Distance(camera.position, mountains.center) < MOUNTAINS_CULL_DISTANCE)
					DrawIceBergRegion(&mountains);
				
				if (Vector3Distance(camera.position, PETROL_PUMP_POS)< LANDMARK_CULL_DISTANCE)
			{
				DrawPetrolPump(
					PETROL_PUMP_POS,	0.0f			);
			}
				if (Vector3Distance(camera.position, BUS_STATION_POS) < LANDMARK_CULL_DISTANCE)
					DrawBusStation(&busStation);
			
			
				DrawTreeClusterSystem(&forest, camera);
				DrawTreeClusterSystem(&forest2, camera);
				DrawTreeClusterSystem(&smallForest, camera);
				DrawBlackBot(&blackBot);
				DrawTrees(camera);
				DrawPedestrians();
				DrawLandCruiser(&truck);
				DrawVillage(camera);
            //    DrawGrid(20, TERRAIN_SIZE / 20.0f); // faint reference grid
				DrawWeatherStars(camera);
				DrawWeatherRain(camera);
				EndMode3D();
				EndPS1Frame();
				DrawPS1FrameToScreen();

				DrawWeatherLightningFlash(screenWidth, screenHeight);
            // ---- UI overlay ----
				DrawRectangle(10, 10, 300, 118, Fade(BLACK, 0.5f));
				DrawText("WASD: move   SPACE: jump", 20, 20, 18, RAYWHITE);
				DrawText("Mouse: look around   Wheel: zoom", 20, 44, 18, RAYWHITE);
				DrawText("SHIFT: sprint   TAB: toggle mouse lock", 20, 68, 18, RAYWHITE);
				DrawText(TextFormat("Pos: (%.1f, %.1f, %.1f)", blackBot.position.x, blackBot.position.y, blackBot.position.z), 20, 96, 16, GREEN);
				DrawFPS(screenWidth - 100, 10);
				
				EndDrawing();
    }
    UnloadTexture(gateTex);
    UnloadMesh(gateMesh);
    UnloadMaterial(gateMat);
  //  UnloadTrees();
    UnloadVillage();
    UnloadTreeClusterSystem(&forest);
	UnloadTreeClusterSystem(&forest2);
	UnloadTreeClusterSystem(&smallForest);
	UnloadModel(groundModel);
    UnloadUniversity();
    UnloadFinancialCity(&financialCity);
    UnloadStadium();
    UnloadWeather();
    UnloadGraphicsConfig();
    UnloadCementIndustry(&cementIndustry);
    UnloadAirport();
    UnloadBank();
    UnloadTowerBuilding(&tower);
    UnloadIceBergRegion(&mountains);
    UnloadBusStation(&busStation);
    UnloadWarehouse(&warehouse);
    UnloadRoadsideBillboard(&streetBoard);
    rlSetRenderBatchActive(NULL); // hand control back to the default batch
	rlUnloadRenderBatch(bigBatch);
   //  UnloadUrban();
     CloseWindow();

    return 0;
}


//this the main file our game ;-)
