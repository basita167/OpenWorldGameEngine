#include "streetBoard.h"
#include "raymath.h"

#define BILLBOARD_PANEL_WIDTH      34.0f
#define BILLBOARD_PANEL_HEIGHT     22.0f
#define BILLBOARD_PANEL_THICKNESS  0.1f

#define BILLBOARD_POLE_RADIUS  1.25f
#define BILLBOARD_POLE_HEIGHT  20.0f
#define BILLBOARD_POLE_SLICES  12

// Matches "scale_value" (0.99) applied to the ad mesh in streetBoard.js.
static const float SCREEN_MESH_SCALE = 0.99f;

// Matches pole1.scale.set(0.63, 0.63, 0.63) in streetBoard.js.
static const float POLE_MESH_SCALE = 0.63f;

// Rotates a point around the Y axis, then translates it - the same
// transform order a THREE.Group applies (rotation, then position).
static Vector3 TransformPoint(Vector3 p, float rotY, Vector3 translate)
{
    Vector3 rotated = Vector3RotateByAxisAngle(
        p,
        (Vector3){0.0f, 1.0f, 0.0f},
        rotY
    );

    return Vector3Add(rotated, translate);
}

// Rotates a normal (direction only - no translation).
static Vector3 TransformNormal(Vector3 n, float rotY)
{
    return Vector3RotateByAxisAngle(
        n,
        (Vector3){0.0f, 1.0f, 0.0f},
        rotY
    );
}

// Applies TransformPoint/TransformNormal to every vertex a batch
// currently holds (from startVertex onward). Relies on
// StaticMeshBatch's vertex/normal arrays being public fields in
// staticMesh.h.
static void TransformBatch(
    StaticMeshBatch *batch,
    int startVertex,
    float rotY,
    Vector3 translate
)
{
    for (int i = startVertex; i < batch->vertexCount; i++)
    {
        batch->vertices[i] = TransformPoint(
            batch->vertices[i],
            rotY,
            translate
        );

        batch->normals[i] = TransformNormal(
            batch->normals[i],
            rotY
        );
    }
}

void CreateRoadsideBillboard(
    StreetBoard *board,
    const char *imgPath,
    float x, float y, float z,
    float rotY,
    float scale
)
{
    if (!board)
        return;

    InitStaticMeshBatch(&board->panelBatch, 64);
    InitStaticMeshBatch(&board->poleBatch, 128);

    Vector3 worldTranslate = { x, y, z };

    // -----------------------------------------------------------
    // Ad panel ("ad" mesh)
    //
    //   const ad = new THREE.Mesh(Geom.stadiumBoardScreenGeom, roadsideAdMat);
    //   ad.position.z = 0.51;
    //   ad.scale.set(scale_value * scale, scale_value * scale, scale_value * scale);
    // -----------------------------------------------------------
    Vector3 panelSize = {
        BILLBOARD_PANEL_WIDTH * SCREEN_MESH_SCALE * scale,
        BILLBOARD_PANEL_HEIGHT * SCREEN_MESH_SCALE * scale,
        BILLBOARD_PANEL_THICKNESS * SCREEN_MESH_SCALE * scale
    };

    Vector3 panelLocalPos = { 0.0f, 12.0f, 0.51f * scale };

    StaticMeshAddCube(
        &board->panelBatch,
        panelLocalPos,
        panelSize,
        WHITE   // left white so the ad texture shows unmodified
    );

    TransformBatch(&board->panelBatch, 0, rotY, worldTranslate);

    // -----------------------------------------------------------
    // Support pole ("pole1" mesh)
    //
    //   pole1.scale.set(0.63, 0.63, 0.63);
    //   pole1.position.set(1 * scale, -5 * scale, 0);
    // -----------------------------------------------------------
    Vector3 poleLocalPos = { 1.0f * scale, -5.0f * scale, 0.0f };
    float poleRadius = BILLBOARD_POLE_RADIUS * POLE_MESH_SCALE * scale;
    float poleHeight = BILLBOARD_POLE_HEIGHT * POLE_MESH_SCALE * scale;

    StaticMeshAddCylinder(
        &board->poleBatch,
        poleLocalPos,
        poleRadius,
        poleRadius,
        poleHeight,
        BILLBOARD_POLE_SLICES,
        DARKGRAY   // stand-in for Mat.stadiumPoleMat
    );

    TransformBatch(&board->poleBatch, 0, rotY, worldTranslate);

    // Upload both batches to the GPU (allocates default materials).
    UploadStaticMeshBatch(&board->panelBatch);
    UploadStaticMeshBatch(&board->poleBatch);

    // -----------------------------------------------------------
    // Ad texture ("roadsideAdTex" / "roadsideAdMat")
    // -----------------------------------------------------------
    board->hasTexture = false;

    if (imgPath != NULL)
    {
        Texture2D tex = LoadTexture(imgPath);

        if (tex.id != 0)
        {
            board->adTexture = tex;
            board->panelBatch.material.maps[MATERIAL_MAP_DIFFUSE].texture = tex;
            board->hasTexture = true;
        }
    }
}

void DrawRoadsideBillboard(const StreetBoard *board)
{
    if (!board)
        return;

    DrawStaticMeshBatch(&board->panelBatch);
    DrawStaticMeshBatch(&board->poleBatch);
}

void UnloadRoadsideBillboard(StreetBoard *board)
{
    if (!board)
        return;

    // UnloadStaticMeshBatch() -> UnloadMaterial() already frees any
    // non-default texture attached to the material (raylib skips the
    // shared default white texture, so this is safe even when
    // hasTexture is false and the map is still the default).
    UnloadStaticMeshBatch(&board->panelBatch);
    UnloadStaticMeshBatch(&board->poleBatch);

    board->hasTexture = false;
}
