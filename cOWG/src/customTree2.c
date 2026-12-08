#include "customTree2.h"
#include "raymath.h"

#include <math.h>
#include <stdlib.h>

/*
 * ============================================================
 * COLORS
 * ============================================================
 *
 * Kept dark/desaturated to match the broadleaf tree's darkened
 * palette (see customTree.c) so a mixed forest reads as one
 * consistent lighting/mood, not two different art styles.
 */

#define TREE2_TRUNK_COLOR   (Color){50, 32, 20, 255}

#define TREE2_TIER_1        (Color){14, 46, 22, 255}
#define TREE2_TIER_2        (Color){18, 56, 26, 255}
#define TREE2_TIER_3        (Color){22, 64, 28, 255}
#define TREE2_TIER_DARK     (Color){10, 36, 17, 255}


/*
 * ============================================================
 * RANDOM HELPERS
 * ============================================================
 *
 * Same tiny deterministic RNG pattern as customTree.c, kept as
 * a separate local copy (with its own static state) so this
 * file has no dependency on customTree.c/.h.
 */

static unsigned int tree2Seed = 1;

static void Tree2Seed(unsigned int seed)
{
    tree2Seed = seed ? seed : 1;
}

static unsigned int Tree2Random(void)
{
    tree2Seed = tree2Seed * 1664525u + 1013904223u;
    return tree2Seed;
}

static float Tree2RandomFloat(float min, float max)
{
    float t = (float)(Tree2Random() & 0x00FFFFFF) /
              (float)0x01000000;

    return min + (max - min) * t;
}


/*
 * ============================================================
 * CREATE CUSTOM TREE 2 (CONIFER)
 * ============================================================
 */

void CreateCustomTree2(
    StaticMeshBatch *batch,
    Vector3 position,
    float scale,
    unsigned int seed
)
{
    if (!batch || scale <= 0.0f)
        return;

    Tree2Seed(seed);

    /*
     * --------------------------------------------------------
     * DIMENSIONS
     * --------------------------------------------------------
     */

    float trunkHeight = 13.0f * scale; // was 6.5f -- conifers read as tall, so push the stem way up
    float trunkRadius = 0.55f * scale; // was 0.30f -- thicker trunk to match

    /*
     * --------------------------------------------------------
     * TRUNK
     * --------------------------------------------------------
     *
     * position is the ground point. StaticMeshAddCylinder() uses
     * its position as the vertical center, so shift up by half
     * the trunk height.
     */

    StaticMeshAddCylinder(
        batch,
        (Vector3){
            position.x,
            position.y + trunkHeight * 0.5f,
            position.z
        },
        trunkRadius * 0.55f, // radiusTop -- slight taper
        trunkRadius,         // radiusBottom
        trunkHeight,
        9,
        TREE2_TRUNK_COLOR
    );

    /*
     * --------------------------------------------------------
     * FOLIAGE TIERS
     * --------------------------------------------------------
     *
     * A stack of shrinking cones (radiusTop = 0), each one
     * starting a bit lower than the previous tier's base so they
     * overlap slightly -- gives a dense, continuous silhouette
     * instead of visibly separate rings.
     *
     * The crown only occupies the top portion of the trunk
     * (starting at ~58% up), leaving a long, clear stem visible
     * beneath it -- rather than the crown swallowing most of the
     * trunk's height.
     *
     * Widest/lowest tier first, narrowing toward the top.
     */

    int tierCount = 8; // was 7 -- one more tier so the taller crown still reads as dense, not stretched-thin

    float baseY       = position.y + trunkHeight * 0.58f; // crown starts partway up the stem
    float topY        = position.y + trunkHeight + 6.0f * scale; // crown rises well above the trunk top
    float totalSpan   = topY - baseY;

    float baseRadius  = 3.4f * scale; // was 2.1f -- much thicker crown base

    Color tierColors[4] = {
        TREE2_TIER_1,
        TREE2_TIER_2,
        TREE2_TIER_3,
        TREE2_TIER_DARK
    };

    for (int i = 0; i < tierCount; i++)
    {
        float t = (float)i / (float)(tierCount - 1); // 0 (bottom) .. 1 (top)

        // Ease so tiers bunch up a bit more near the top, like a real conifer crown.
        float tEase = t * t;

        // Vertical gap between consecutive tier centers, used to size
        // each cone tall enough to always overlap its neighbors below --
        // guarantees a connected canopy with no gaps regardless of tierCount.
        float gapToNext = (totalSpan / (float)(tierCount - 1)) * (2.0f * t + 0.15f);

        float tierHeight = Lerp(2.35f, 1.35f, t) * scale; // thicker tiers, was Lerp(1.75f, 1.05f, t)
        float coneHeight = tierHeight + gapToNext * 1.6f; // generous overlap margin

        float centerY = baseY + tEase * totalSpan;

        float radiusBottom = Lerp(baseRadius, baseRadius * 0.16f, t);

        // Small per-tier jitter so it isn't perfectly symmetrical.
        float jitterX = Tree2RandomFloat(-0.12f, 0.12f) * scale;
        float jitterZ = Tree2RandomFloat(-0.12f, 0.12f) * scale;
        float radiusJitter = Tree2RandomFloat(0.92f, 1.08f);

        Color color = tierColors[i % 4];

        StaticMeshAddCylinder(
            batch,
            (Vector3){
                position.x + jitterX,
                centerY,
                position.z + jitterZ
            },
            0.0f, // radiusTop -- true cone point
            radiusBottom * radiusJitter,
            coneHeight,
            9,
            color
        );
    }
}


/*
 * ============================================================
 * SIMPLE TREE 2
 * ============================================================
 *
 * Useful when you don't need randomized tiers.
 */

void CreateSimpleTree2(
    StaticMeshBatch *batch,
    Vector3 position,
    float scale
)
{
    CreateCustomTree2(
        batch,
        position,
        scale,
        54321
    );
}
