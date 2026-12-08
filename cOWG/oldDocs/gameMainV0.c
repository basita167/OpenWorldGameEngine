/*******************************************************************************************
*
*   Terrain Demo - raylib
*
*   A basic 3D scene with:
*     - Procedurally generated terrain (heightmap-based)
*     - LegoBatman walks on the terrain surface
*     - WASD movement relative to camera direction
*     - A third-person camera that follows and orbits LegoBatman (mouse to look around)
*
*   createLegoBatman.c is #included directly below, so only main.c needs to
*   be compiled (do NOT also pass createLegoBatman.c to gcc separately, or
*   its functions will be defined twice and you'll get a linker error).
*
*   Build (Linux/Mac, with raylib installed):
*       gcc main.c -o terrain_demo -lraylib -lGL -lm -lpthread -ldl -lrt -lX11
*
*   Build (Windows, mingw):
*       gcc main.c -o terrain_demo.exe -lraylib -lopengl32 -lgdi32 -lwinmm
*
*   Controls:
*       W A S D      - Move (relative to camera facing)
*       Mouse        - Look around / orbit camera
*       Space        - Jump
*       Scroll wheel - Zoom camera in/out
*       Esc          - Quit
*
********************************************************************************************/

#include "raylib.h"
#include "raymath.h"
#include <stdlib.h>
#include <math.h>
#include "createLegoBatman.h"
#include "createLegoBatman.c"

//----------------------------------------------------------------------------------
// Terrain configuration
//----------------------------------------------------------------------------------
#define TERRAIN_SIZE      400.0f   // World-space width/length of the terrain
#define TERRAIN_RES       200      // Number of grid subdivisions per side
#define TERRAIN_MAX_HEIGHT 8.0f    // Max height of hills

// Simple deterministic pseudo-noise used to build rolling hills.
// (Avoids needing an external Perlin noise library.)
static float TerrainHeight(float x, float z)
{
    float h = 0.0f;
    h += sinf(x * 0.15f) * cosf(z * 0.15f) * 1.0f;
    h += sinf(x * 0.05f + 1.3f) * cosf(z * 0.08f) * 2.5f;
    h += sinf(x * 0.3f + z * 0.2f) * 0.5f;
    h += cosf(x * 0.02f) * sinf(z * 0.025f) * 3.0f;
    return h * (TERRAIN_MAX_HEIGHT / 6.0f);
}

// Bilinear-interpolated height lookup so movement across the mesh is smooth
// instead of snapping between per-vertex heights.
static float GetTerrainHeightAt(float worldX, float worldZ)
{
    return TerrainHeight(worldX, worldZ);
}

// Build a Mesh for the terrain using the same height function used for
// collision, so the visual surface and the "walkable" surface always match.
static Mesh GenTerrainMesh(void)
{
    int resX = TERRAIN_RES;
    int resZ = TERRAIN_RES;
    int vertCount = (resX + 1) * (resZ + 1);
    int triCount = resX * resZ * 2;

    Mesh mesh = { 0 };
    mesh.vertexCount = vertCount;
    mesh.triangleCount = triCount;
    mesh.vertices  = (float *)MemAlloc(vertCount * 3 * sizeof(float));
    mesh.normals   = (float *)MemAlloc(vertCount * 3 * sizeof(float));
    mesh.texcoords = (float *)MemAlloc(vertCount * 2 * sizeof(float));
    mesh.indices   = (unsigned short *)MemAlloc(triCount * 3 * sizeof(unsigned short));

    float half = TERRAIN_SIZE * 0.5f;

    // Vertices
    for (int zi = 0; zi <= resZ; zi++)
    {
        for (int xi = 0; xi <= resX; xi++)
        {
            int idx = zi * (resX + 1) + xi;

            float x = -half + (TERRAIN_SIZE * ((float)xi / resX));
            float z = -half + (TERRAIN_SIZE * ((float)zi / resZ));
            float y = TerrainHeight(x, z);

            mesh.vertices[idx * 3 + 0] = x;
            mesh.vertices[idx * 3 + 1] = y;
            mesh.vertices[idx * 3 + 2] = z;

            mesh.texcoords[idx * 2 + 0] = (float)xi / resX;
            mesh.texcoords[idx * 2 + 1] = (float)zi / resZ;

            // Normal computed later
            mesh.normals[idx * 3 + 0] = 0.0f;
            mesh.normals[idx * 3 + 1] = 1.0f;
            mesh.normals[idx * 3 + 2] = 0.0f;
        }
    }

    // Indices (two triangles per quad)
    int t = 0;
    for (int zi = 0; zi < resZ; zi++)
    {
        for (int xi = 0; xi < resX; xi++)
        {
            int topLeft     = zi * (resX + 1) + xi;
            int topRight    = topLeft + 1;
            int bottomLeft  = (zi + 1) * (resX + 1) + xi;
            int bottomRight = bottomLeft + 1;

            mesh.indices[t++] = (unsigned short)topLeft;
            mesh.indices[t++] = (unsigned short)bottomLeft;
            mesh.indices[t++] = (unsigned short)topRight;

            mesh.indices[t++] = (unsigned short)topRight;
            mesh.indices[t++] = (unsigned short)bottomLeft;
            mesh.indices[t++] = (unsigned short)bottomRight;
        }
    }

    // Compute proper per-vertex normals by averaging triangle normals
    for (int i = 0; i < triCount; i++)
    {
        unsigned short i0 = mesh.indices[i * 3 + 0];
        unsigned short i1 = mesh.indices[i * 3 + 1];
        unsigned short i2 = mesh.indices[i * 3 + 2];

        Vector3 v0 = { mesh.vertices[i0*3], mesh.vertices[i0*3+1], mesh.vertices[i0*3+2] };
        Vector3 v1 = { mesh.vertices[i1*3], mesh.vertices[i1*3+1], mesh.vertices[i1*3+2] };
        Vector3 v2 = { mesh.vertices[i2*3], mesh.vertices[i2*3+1], mesh.vertices[i2*3+2] };

        Vector3 n = Vector3CrossProduct(Vector3Subtract(v1, v0), Vector3Subtract(v2, v0));
        n = Vector3Normalize(n);

        mesh.normals[i0*3+0] += n.x; mesh.normals[i0*3+1] += n.y; mesh.normals[i0*3+2] += n.z;
        mesh.normals[i1*3+0] += n.x; mesh.normals[i1*3+1] += n.y; mesh.normals[i1*3+2] += n.z;
        mesh.normals[i2*3+0] += n.x; mesh.normals[i2*3+1] += n.y; mesh.normals[i2*3+2] += n.z;
    }
    for (int i = 0; i < vertCount; i++)
    {
        Vector3 n = { mesh.normals[i*3], mesh.normals[i*3+1], mesh.normals[i*3+2] };
        n = Vector3Normalize(n);
        mesh.normals[i*3+0] = n.x;
        mesh.normals[i*3+1] = n.y;
        mesh.normals[i*3+2] = n.z;
    }

    UploadMesh(&mesh, false);
    return mesh;
}

int main(void)
{
    // ---------------------------------------------------------------
    // Initialization
    // ---------------------------------------------------------------
    const int screenWidth = 1280;
    const int screenHeight = 720;

    InitWindow(screenWidth, screenHeight, "raylib Terrain Demo - WASD to move, mouse to look");
    SetTargetFPS(60);
    DisableCursor(); // Lock + hide cursor for FPS-style mouse look

    Mesh terrainMesh = GenTerrainMesh();
    Model terrainModel = LoadModelFromMesh(terrainMesh);

    // Give the terrain a simple green/brown shaded look using a procedural checker-ish texture.
    Image terrainImg = GenImageColor(256, 256, (Color){ 90, 140, 70, 255 });
    for (int y = 0; y < 256; y++)
    {
        for (int x = 0; x < 256; x++)
        {
            if (((x / 16) + (y / 16)) % 2 == 0)
                ImageDrawPixel(&terrainImg, x, y, (Color){ 100, 150, 80, 255 });
            else
                ImageDrawPixel(&terrainImg, x, y, (Color){ 80, 130, 60, 255 });
        }
    }
    Texture2D terrainTex = LoadTextureFromImage(terrainImg);
    UnloadImage(terrainImg);
    SetTextureFilter(terrainTex, TEXTURE_FILTER_TRILINEAR);
    GenTextureMipmaps(&terrainTex);
    terrainModel.materials[0].maps[MATERIAL_MAP_DIFFUSE].texture = terrainTex;

    // LegoBatman setup — the only controlled character now
    LegoBatman batman = CreateLegoBatman((Vector3){ 0.0f, 0.0f, 0.0f });
    batman.position.y = GetTerrainHeightAt(batman.position.x, batman.position.z);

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

        // ---- WASD movement relative to camera facing ----
        // Camera forward (flattened to XZ plane) defines "forward" for movement.
        Vector3 camForward = { -sinf(camYaw), 0.0f, -cosf(camYaw) };
        Vector3 camRight   = { cosf(camYaw), 0.0f, -sinf(camYaw) };

        Vector3 moveDir = { 0 };
        if (IsKeyDown(KEY_W)) moveDir = Vector3Add(moveDir, camForward);
        if (IsKeyDown(KEY_S)) moveDir = Vector3Subtract(moveDir, camForward);
        if (IsKeyDown(KEY_D)) moveDir = Vector3Add(moveDir, camRight);
        if (IsKeyDown(KEY_A)) moveDir = Vector3Subtract(moveDir, camRight);

        UpdateLegoBatman(&batman, moveDir, IsKeyPressed(KEY_SPACE), IsKeyDown(KEY_LEFT_SHIFT),
                          GetTerrainHeightAt, dt);

        // Clamp within terrain bounds
        float half = TERRAIN_SIZE * 0.5f - 1.0f;
        if (batman.position.x >  half) batman.position.x =  half;
        if (batman.position.x < -half) batman.position.x = -half;
        if (batman.position.z >  half) batman.position.z =  half;
        if (batman.position.z < -half) batman.position.z = -half;

        // ---- Update orbit camera to follow batman ----
        Vector3 target = batman.position;
        target.y += batman.height * 0.6f; // look roughly at chest/head height

        float cx = target.x + camDistance * cosf(camPitch) * sinf(camYaw);
        float cy = target.y + camDistance * sinf(camPitch);
        float cz = target.z + camDistance * cosf(camPitch) * cosf(camYaw);

        camera.position = (Vector3){ cx, cy, cz };
        camera.target = target;

        // ---------------------------------------------------------------
        // Draw
        // ---------------------------------------------------------------
        BeginDrawing();
            ClearBackground((Color){ 135, 206, 235, 255 }); // sky blue

            BeginMode3D(camera);

                DrawModel(terrainModel, (Vector3){ 0, 0, 0 }, 1.0f, WHITE);

                DrawLegoBatman(&batman);

                DrawGrid(20, TERRAIN_SIZE / 20.0f); // faint reference grid

            EndMode3D();

            // ---- UI overlay ----
            DrawRectangle(10, 10, 300, 118, Fade(BLACK, 0.5f));
            DrawText("WASD: move   SPACE: jump", 20, 20, 18, RAYWHITE);
            DrawText("Mouse: look around   Wheel: zoom", 20, 44, 18, RAYWHITE);
            DrawText("SHIFT: sprint   TAB: toggle mouse lock", 20, 68, 18, RAYWHITE);
            DrawText(TextFormat("Pos: (%.1f, %.1f, %.1f)", batman.position.x, batman.position.y, batman.position.z), 20, 96, 16, GREEN);

            DrawFPS(screenWidth - 100, 10);

        EndDrawing();
    }

    // ---------------------------------------------------------------
    // De-Initialization
    // ---------------------------------------------------------------
    UnloadTexture(terrainTex);
    UnloadModel(terrainModel); // Also unloads the mesh
    CloseWindow();

    return 0;
}
