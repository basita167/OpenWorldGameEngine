// staticMesh.h
//
// NOTE: this header was not part of the uploaded files. It is
// reconstructed from staticMesh.c's implementation so that bank.c
// has something concrete to include and compile against. If a real
// staticMesh.h already exists in your project, keep that one instead
// (as long as the struct layout / function signatures match).
#ifndef STATIC_MESH_H
#define STATIC_MESH_H

#include "raylib.h"
#include "raymath.h"
#include <stdbool.h>

// A CPU-side vertex buffer that geometry gets appended to with
// StaticMeshAdd*() calls, then uploaded once to the GPU as a single
// Mesh. Meant for level geometry that never changes at runtime, so
// the whole building can be drawn with one DrawMesh() call instead
// of hundreds of immediate-mode DrawCube()/DrawCylinder() calls.
typedef struct StaticMeshBatch
{
    Vector3        *vertices;
    Vector3        *normals;
    Vector2        *texcoords;
    unsigned char  *colors;

    int vertexCount;
    int vertexCapacity;

    Mesh     mesh;
    Material material;
    bool     initialized;
} StaticMeshBatch;

void InitStaticMeshBatch(StaticMeshBatch *batch, int initialCapacity);

void StaticMeshAddCube(
    StaticMeshBatch *batch,
    Vector3 position,
    Vector3 size,
    Color color
);

void StaticMeshAddCylinder(
    StaticMeshBatch *batch,
    Vector3 position,
    float radiusTop,
    float radiusBottom,
    float height,
    int slices,
    Color color
);

// General cone/cylinder "between two points" primitive (used for
// handrails, queue-barrier rails, etc.) - the StaticMeshBatch
// equivalent of raylib's DrawCylinderEx.
void StaticMeshAddBranch(
    StaticMeshBatch *batch,
    Vector3 start,
    Vector3 end,
    float radiusStart,
    float radiusEnd,
    int slices,
    Color color
);

void StaticMeshAddSphere(
    StaticMeshBatch *batch,
    Vector3 position,
    float radius,
    Color color
);

void UploadStaticMeshBatch(StaticMeshBatch *batch);
void DrawStaticMeshBatch(const StaticMeshBatch *batch);
void UnloadStaticMeshBatch(StaticMeshBatch *batch);

#endif
