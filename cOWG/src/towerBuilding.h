
#ifndef TOWER_BUILDING_H
#define TOWER_BUILDING_H

#include "raylib.h"
#include "raymath.h"
#include "staticMesh.h"

/*
 * TowerBuilding
 * -------------
 * A tall glass-and-steel office tower (exterior shell + full interior:
 * lobby, elevator core, office floors with desks/chairs).
 *
 * All geometry is baked once into a single StaticMeshBatch at creation
 * time (CreateTowerBuilding), so at runtime DrawTowerBuilding() issues
 * exactly ONE draw call for the entire building, no matter how many
 * windows/desks/chairs/pillars it's made of.
 */
typedef struct TowerBuilding
{
    Vector3 position;

    float width;   /* footprint along X */
    float depth;   /* footprint along Z */
    float height;  /* body height (ground to roof underside) */

    StaticMeshBatch batch;
} TowerBuilding;

/* Creates and uploads a tower at `position`. Footprint/height are fixed
 * design constants inside towerBuilding.c (bigger + taller than the
 * original prototype) but exposed on the struct for gameplay use
 * (e.g. collision bounds, camera culling radius, entrance placement). */
TowerBuilding CreateTowerBuilding(Vector3 position);

/* Single draw call for the whole building. */
void DrawTowerBuilding(const TowerBuilding *tower);

/* Frees the batch's CPU + GPU resources. */
void UnloadTowerBuilding(TowerBuilding *tower);

#endif
