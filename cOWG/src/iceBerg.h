#ifndef ICEBERG_H
#define ICEBERG_H

#include "raylib.h"

// ---------------------------------------------------------------------
// Snowy mountainous / iceberg terrain region, ported from
// mountaineousRegion.js. Unlike the single fixed-instance landmarks
// (stadium/university/bank), this is a factory -- exactly like the JS
// createMountaineousRegion() -- so you can drop as many of these as you
// want at different world centers.
// ---------------------------------------------------------------------

#define ICEBERG_DEFAULT_SIZE      1100.0f
#define ICEBERG_DEFAULT_SEGMENTS  80

// How far above the flat ground plane the mountain mesh sits. The mountain's
// height field returns 0 across most of its footprint (the valley interior,
// and the faded-out edges), which puts it almost exactly coplanar with the
// flat ground there -- that near-zero gap is what causes z-fighting/flicker.
// This offset must be applied identically to BOTH the rendered mesh
// (DrawIceBergRegion) and the height lookup (IceBergGetHeightAt), or the
// player/props will end up floating above or sinking into the visible
// surface by the difference.
#define ICEBERG_SURFACE_OFFSET 0.75f

typedef struct {
    Vector3  center;    // world position (centerX, 0, centerZ)
    float    size;      // region width/length in world units
    int      segments;  // mesh subdivisions per side
    Mesh     mesh;       // generated, vertex-colored terrain mesh
    Material material;   // snow-textured material (owns the texture)
} IceBergRegion;

// Builds a mountain/iceberg terrain region centered at (centerX, centerZ).
// Pass 0 for size/segments to use ICEBERG_DEFAULT_SIZE/ICEBERG_DEFAULT_SEGMENTS.
IceBergRegion CreateIceBergRegion(float centerX, float centerZ, float size, int segments);

// Draws the region. Call between BeginMode3D()/EndMode3D().
void DrawIceBergRegion(const IceBergRegion *region);

// Height lookup, equivalent to the JS group.userData.getHeightAt().
// Returns 0 for any world position outside the region's bounds.
float IceBergGetHeightAt(const IceBergRegion *region, float worldX, float worldZ);

// Frees the mesh and material (and its texture).
void UnloadIceBergRegion(IceBergRegion *region);

#endif // ICEBERG_H
