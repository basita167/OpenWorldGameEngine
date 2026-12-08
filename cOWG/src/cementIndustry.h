#ifndef CEMENT_INDUSTRY_H
#define CEMENT_INDUSTRY_H

#include "raylib.h"

// A single cement-industry complex instance: production halls, silos,
// crusher, conveyors, chimneys, dispatch yard, and the perimeter
// wall/fence + entry gate. Ported from cementIndustry.js (three.js).
typedef struct
{
    Vector3 position;
    float rotationY;
    Mesh mainMesh;
    Mesh storageMesh;
    Mesh buildingsMesh;
    Mesh equipmentMesh;
    Mesh boundaryMesh;
    bool loaded;

} CementIndustry;

// Create a cement industry complex at the given world position/yaw.
// Pure data -- no textures/models are loaded, so this can't fail.
CementIndustry CreateCementIndustry(Vector3 position, float rotationY);

// Draw the full complex (buildings, silos, conveyors, pipes, chimneys,
// dispatch yard) INCLUDING the perimeter wall, entry gate, and gate
// support towers. Call inside BeginMode3D()/EndMode3D().
void DrawCementIndustry(const CementIndustry *industry);

// No textures/models are owned by this module currently, so this is a
// no-op today -- kept for API symmetry with the other landmark modules
// (Warehouse, Airport, ...) in case that changes later.
void UnloadCementIndustry(CementIndustry *industry);

#endif // CEMENT_INDUSTRY_H
