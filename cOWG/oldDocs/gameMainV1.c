// no pixelated graphics 

#include "tree.h"
#include "tree.c"
#include "road.h"
#include "road.c"
#include "bank.h"
#include "bank.c"
#include "chunk.h"
#include "chunk.c"
#include "village.h"
#include "village.c"
#include "stadium.c"
#include "stadium.h"
#include "iceBerg.h"
#include "iceBerg.c"
#include "weather.h"
#include "weather.c"
#include "university.h"
#include "university.c"
#include "landcruiser.h"
#include "landcruiser.c"
#include "pedestrian.h"
#include "pedestrian.c"
#include "createLegoBatman.h"
#include "createLegoBatman.c"
#include "createBlackBot.h"
#include "createBlackBot.c"

#include "raylib.h"
#include "raymath.h"
#include <stdlib.h>
#include <math.h>

// Terrain configuration
#define TERRAIN_SIZE      3200.0f   // World-space width/length of the terrain
#define TERRAIN_RES       200      // Number of grid subdivisions per side
#define TERRAIN_MAX_HEIGHT 8.0f    // Max height of hills

#define LANDMARK_CULL_DISTANCE 500.0f
#define ROAD_CULL_DISTANCE     350.0f
#define MOUNTAINS_CULL_DISTANCE 900.0f
static const Vector3 STADIUM_POS    = { 200.0f, 0.0f, -20.0f };
static const Vector3 UNIVERSITY_POS = { -220.0f, 0.2f, 180.0f };
static const Vector3 UNI_GATE_POS   = { -220.0f, 2.5f, 310.0f };
static const Vector3 BANK_POS       = { -220.0f, 0.2f, 20.0f };

typedef struct {
    Vector3 position;
    float   rotation;
} RoadSegment;

static const RoadSegment ROAD_SEGMENTS[] = {
    { {  0, 0,   0 },  0.0f },
    { {  0, 0,  50 },  0.0f },
    { {  0, 0, 100 },  0.0f },
    { {  0, 0, 150 },  0.0f },
    { { 50, 0, 150 }, 90.0f },
};
#define ROAD_SEGMENT_COUNT (int)(sizeof(ROAD_SEGMENTS) / sizeof(ROAD_SEGMENTS[0]))

static const Vector3 ROAD_INTERSECTIONS[] = {
    { 100, 0, 150 },
};
#define ROAD_INTERSECTION_COUNT (int)(sizeof(ROAD_INTERSECTIONS) / sizeof(ROAD_INTERSECTIONS[0]))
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
	InitWindow(screenWidth, screenHeight, "raylib Terrain Demo - WASD to move, mouse to look");
	SetTargetFPS(50);
	
	InitStadium();
	mountains = CreateIceBergRegion(MOUNTAINS_CENTER_X, MOUNTAINS_CENTER_Z, ICEBERG_DEFAULT_SIZE, ICEBERG_DEFAULT_SEGMENTS);
	
	//university MeshGate
	gateTex = LoadTexture("../assets/uniGate.png");
	Material gateMat = LoadMaterialDefault();
    gateMat.maps[MATERIAL_MAP_DIFFUSE].texture = gateTex;
	gateMesh = GenMeshCube(20.6, 12.6, 0.2f);
	UploadMesh(&gateMesh, false);
	
	InitTrees();
	InitUniversity();
	InitPedestrians();
	
	
	Mesh groundMesh = GenMeshPlane(TERRAIN_SIZE, TERRAIN_SIZE, 1, 1);
	UploadMesh(&groundMesh, false);

	Model groundModel = LoadModelFromMesh(groundMesh);
	InitRoad();
    DisableCursor(); // Lock + hide cursor for FPS-style mouse look
  
  //Tree Calls  
  ScatterTreesAlongLine(
    (Vector3){0,0,0}, (Vector3){0,0,150},   // note: 150 is now in z, matching your road's (x,z,rot) convention
    14,                 // count
    8.0f,               // sideOffset
    14.0f,              // height -- same for every tree, bumped up from the old 3-5.5 range
    GetTerrainHeightAt
);

ScatterTreesClustered(
    550.0f,             // mapHalfSize
    20,                 // clusterCount
    4, 10,               // minPerCluster, maxPerCluster
    18.0f,              // clusterRadius
    14.0f,              // height -- same for every tree
    GetTerrainHeightAt
);

//pedestrians
ScatterPedestriansClustered(
    550.0f,             // mapHalfSize
    8,                  // clusterCount -- number of little "crowds"
    2, 5,               // minPerCluster, maxPerCluster
    20.0f,              // clusterRadius -- spread within each crowd
    15.0f,              // wanderRadius -- how far each one roams from its spot
    0.25f,              // joggerChance -- 25% jog instead of walk
    GetTerrainHeightAt
);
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
   BlackBot blackBot = CreateBlackBot((Vector3){ 200.0f, 0.0f, -20.0f });
   //for stadium :  200.0f, 0.0f, -20.0f 
   //DrawUniversity((Vector3){-220.0f, 0.2f, 180.0f});			  
    blackBot.position.y = GetTerrainHeightAt(blackBot.position.x, blackBot.position.z);

	// landcruiser creation
	LandCruiser truck = CreateLandCruiser((Vector3){ 15.0f, 0.0f, 0.0f }, 0.0f, 1.0f, (Color){ 242, 242, 240, 255 });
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
				ClearBackground(GetWeatherSkyColor()); // driven by the current weather/day-night scenario
				BeginMode3D(camera);
				DrawModel(
						groundModel,
						(Vector3){0.0f,0.0f,0.0f},
						1.0f,
						darkGreenGround
			);
          	//road segments drawing -- data-driven, see ROAD_SEGMENTS / ROAD_INTERSECTIONS above
			for (int i = 0; i < ROAD_SEGMENT_COUNT; i++)
			{
				const RoadSegment *seg = &ROAD_SEGMENTS[i];
				if (Vector3Distance(camera.position, seg->position) < ROAD_CULL_DISTANCE)
					DrawRoadSegment(seg->position.x, seg->position.z, seg->rotation);
			}
			for (int i = 0; i < ROAD_INTERSECTION_COUNT; i++)
			{
				Vector3 pos = ROAD_INTERSECTIONS[i];
				if (Vector3Distance(camera.position, pos) < ROAD_CULL_DISTANCE)
					DrawIntersection(pos.x, pos.z);
			}

				//university draw (landmark, single instance -- distance culled)
				if (Vector3Distance(camera.position, UNIVERSITY_POS) < LANDMARK_CULL_DISTANCE)
				{
					DrawUniversity(UNIVERSITY_POS);
					Matrix transform = MatrixTranslate(UNI_GATE_POS.x, UNI_GATE_POS.y, UNI_GATE_POS.z);
					DrawMesh(gateMesh, gateMat, transform);
				}

				if (Vector3Distance(camera.position, BANK_POS) < LANDMARK_CULL_DISTANCE)
					DrawBank(BANK_POS);

				if (Vector3Distance(camera.position, STADIUM_POS) < LANDMARK_CULL_DISTANCE)
					DrawStadium(STADIUM_POS);

				if (Vector3Distance(camera.position, mountains.center) < MOUNTAINS_CULL_DISTANCE)
					DrawIceBergRegion(&mountains);
				
				DrawBlackBot(&blackBot);
				DrawTrees(camera);
				DrawPedestrians();
				DrawLandCruiser(&truck);
				DrawVillage(camera);
            //    DrawGrid(20, TERRAIN_SIZE / 20.0f); // faint reference grid
				DrawWeatherStars(camera);
				DrawWeatherRain(camera);
				EndMode3D();
				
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

    // ---------------------------------------------------------------
    // De-Initialization
    // ---------------------------------------------------------------
    UnloadTexture(gateTex);
    UnloadMesh(gateMesh);
    UnloadMaterial(gateMat);
    UnloadTrees();
    UnloadRoad();
    UnloadVillage();
	UnloadModel(groundModel);
    UnloadUniversity();
    UnloadStadium();
    UnloadWeather();
    UnloadIceBergRegion(&mountains);
    //unloading peds is still remaining ..???
    CloseWindow();

    return 0;
}
