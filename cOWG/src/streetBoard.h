#ifndef STREET_BOARD_H
#define STREET_BOARD_H

#include "raylib.h"
#include <stdbool.h>
#include "staticMesh.h"

typedef struct StreetBoard
{
    StaticMeshBatch panelBatch;   // "ad" mesh: textured screen quad/box
    StaticMeshBatch poleBatch;    // "pole1" mesh: support pole
    Texture2D       adTexture;    // loaded from imgPath, owned by panelBatch.material
    bool            hasTexture;   // true if adTexture was loaded successfully
} StreetBoard;

void CreateRoadsideBillboard(
    StreetBoard *board,
    const char *imgPath,
    float x, float y, float z,
    float rotY,
    float scale
);

// Draws both the ad panel and the support pole.
void DrawRoadsideBillboard(const StreetBoard *board);

// Frees the panel/pole batches (and the ad texture that hangs off
// the panel's material) and zeroes out the struct.
void UnloadRoadsideBillboard(StreetBoard *board);

#endif
