#include "customTree.h"
#include "raymath.h"
#include <math.h>
#include <stdlib.h>

/*
#define TREE_TRUNK_COLOR   (Color){92, 58, 32, 255}
#define TREE_BRANCH_COLOR  (Color){82, 52, 28, 255}
#define TREE_LEAF_1        (Color){35, 105, 38, 255}
#define TREE_LEAF_2        (Color){42, 125, 43, 255}
#define TREE_LEAF_3        (Color){55, 140, 48, 255}
#define TREE_LEAF_DARK     (Color){28, 85, 32, 255}
*/

#define TREE_TRUNK_COLOR   (Color){55, 34, 18, 255}
#define TREE_BRANCH_COLOR  (Color){48, 30, 16, 255}
#define TREE_LEAF_1        (Color){18, 62, 22, 255}
#define TREE_LEAF_2        (Color){22, 74, 25, 255}
#define TREE_LEAF_3        (Color){30, 84, 27, 255}
#define TREE_LEAF_DARK     (Color){14, 50, 18, 255}
 



/*
 * ============================================================
 * RANDOM HELPERS
 * ============================================================
 *
 * We use our own tiny deterministic RNG instead of rand()
 * so the same seed always produces the same tree.
 */

static unsigned int treeSeed = 1;

static void TreeSeed(unsigned int seed)
{
    treeSeed = seed ? seed : 1;
}

static unsigned int TreeRandom(void)
{
    treeSeed = treeSeed * 1664525u + 1013904223u;
    return treeSeed;
}

static float TreeRandomFloat(float min, float max)
{
    float t = (float)(TreeRandom() & 0x00FFFFFF) /
              (float)0x01000000;

    return min + (max - min) * t;
}


/*
 * ============================================================
 * BRANCH GEOMETRY
 * ============================================================
 *
 * StaticMeshAddCylinder() creates a vertical cylinder.
 *
 * Branches need to point from START to END, so we construct
 * the tapered cylinder directly between those two points.
 */

static void AddBranchVertex(
    StaticMeshBatch *batch,
    Vector3 position,
    Vector3 normal,
    Color color
)
{
    /*
     * We cannot access AddVertex() because it is private
     * inside staticMesh.c.
     *
     * Therefore use the public cylinder function for the
     * vertical case elsewhere, while branches are generated
     * with this local geometry helper.
     *
     * This function is intentionally left unused.
     */
    (void)batch;
    (void)position;
    (void)normal;
    (void)color;
}


/*
 * Add a tapered branch between two arbitrary points.
 *
 * radiusStart = thickness at start
 * radiusEnd   = thickness at end
 */
static void AddBranch(
    StaticMeshBatch *batch,
    Vector3 start,
    Vector3 end,
    float radiusStart,
    float radiusEnd,
    int slices,
    Color color
)
{
    if (!batch || slices < 3)
        return;

    Vector3 direction = Vector3Subtract(end, start);
    float length = Vector3Length(direction);

    if (length <= 0.001f)
        return;

    direction = Vector3Normalize(direction);

    /*
     * Find a vector perpendicular to the branch direction.
     */
    Vector3 reference;

    if (fabsf(direction.y) < 0.9f)
        reference = (Vector3){0.0f, 1.0f, 0.0f};
    else
        reference = (Vector3){1.0f, 0.0f, 0.0f};

    Vector3 right = Vector3Normalize(
        Vector3CrossProduct(reference, direction)
    );

    Vector3 up = Vector3Normalize(
        Vector3CrossProduct(direction, right)
    );

    float step = 2.0f * PI / (float)slices;

    /*
     * Side faces.
     */
    for (int i = 0; i < slices; i++)
    {
        float a0 = i * step;
        float a1 = (i + 1) * step;

        float c0 = cosf(a0);
        float s0 = sinf(a0);

        float c1 = cosf(a1);
        float s1 = sinf(a1);

        Vector3 radial0 = Vector3Add(
            Vector3Scale(right, c0),
            Vector3Scale(up, s0)
        );

        Vector3 radial1 = Vector3Add(
            Vector3Scale(right, c1),
            Vector3Scale(up, s1)
        );

        Vector3 p0 = Vector3Add(
            start,
            Vector3Scale(radial0, radiusStart)
        );

        Vector3 p1 = Vector3Add(
            start,
            Vector3Scale(radial1, radiusStart)
        );

        Vector3 p2 = Vector3Add(
            end,
            Vector3Scale(radial1, radiusEnd)
        );

        Vector3 p3 = Vector3Add(
            end,
            Vector3Scale(radial0, radiusEnd)
        );

        Vector3 n0 = Vector3Normalize(radial0);
        Vector3 n1 = Vector3Normalize(radial1);

        /*
         * Triangle 1
         */
        EnsureCapacity(batch, 3);

        int index = batch->vertexCount;

        batch->vertices[index + 0] = p0;
        batch->normals[index + 0] = n0;
        batch->texcoords[index + 0] = (Vector2){0, 0};

        batch->vertices[index + 1] = p2;
        batch->normals[index + 1] = n1;
        batch->texcoords[index + 1] = (Vector2){1, 1};

        batch->vertices[index + 2] = p1;
        batch->normals[index + 2] = n1;
        batch->texcoords[index + 2] = (Vector2){1, 0};

        batch->colors[(index + 0) * 4 + 0] = color.r;
        batch->colors[(index + 0) * 4 + 1] = color.g;
        batch->colors[(index + 0) * 4 + 2] = color.b;
        batch->colors[(index + 0) * 4 + 3] = color.a;

        batch->colors[(index + 1) * 4 + 0] = color.r;
        batch->colors[(index + 1) * 4 + 1] = color.g;
        batch->colors[(index + 1) * 4 + 2] = color.b;
        batch->colors[(index + 1) * 4 + 3] = color.a;

        batch->colors[(index + 2) * 4 + 0] = color.r;
        batch->colors[(index + 2) * 4 + 1] = color.g;
        batch->colors[(index + 2) * 4 + 2] = color.b;
        batch->colors[(index + 2) * 4 + 3] = color.a;

        batch->vertexCount += 3;

        /*
         * Triangle 2
         */
        EnsureCapacity(batch, 3);

        index = batch->vertexCount;

        batch->vertices[index + 0] = p0;
        batch->normals[index + 0] = n0;
        batch->texcoords[index + 0] = (Vector2){0, 0};

        batch->vertices[index + 1] = p3;
        batch->normals[index + 1] = n0;
        batch->texcoords[index + 1] = (Vector2){0, 1};

        batch->vertices[index + 2] = p2;
        batch->normals[index + 2] = n1;
        batch->texcoords[index + 2] = (Vector2){1, 1};

        batch->colors[(index + 0) * 4 + 0] = color.r;
        batch->colors[(index + 0) * 4 + 1] = color.g;
        batch->colors[(index + 0) * 4 + 2] = color.b;
        batch->colors[(index + 0) * 4 + 3] = color.a;

        batch->colors[(index + 1) * 4 + 0] = color.r;
        batch->colors[(index + 1) * 4 + 1] = color.g;
        batch->colors[(index + 1) * 4 + 2] = color.b;
        batch->colors[(index + 1) * 4 + 3] = color.a;

        batch->colors[(index + 2) * 4 + 0] = color.r;
        batch->colors[(index + 2) * 4 + 1] = color.g;
        batch->colors[(index + 2) * 4 + 2] = color.b;
        batch->colors[(index + 2) * 4 + 3] = color.a;

        batch->vertexCount += 3;
    }
}


/*
 * ============================================================
 * LEAF CLUSTER
 * ============================================================
 */

static void AddLeafCluster(
    StaticMeshBatch *batch,
    Vector3 position,
    float radius,
    Color color
)
{
    StaticMeshAddSphere(
        batch,
        position,
        radius,
        color
    );

    StaticMeshAddSphere(
        batch,
        Vector3Add(
            position,
            (Vector3){
                radius * 0.60f,
                radius * 0.08f,
                radius * 0.10f
            }
        ),
        radius * 0.70f,
        color
    );

    StaticMeshAddSphere(
        batch,
        Vector3Add(
            position,
            (Vector3){
                -radius * 0.55f,
                radius * 0.10f,
                radius * 0.15f
            }
        ),
        radius * 0.72f,
        color
    );

    StaticMeshAddSphere(
        batch,
        Vector3Add(
            position,
            (Vector3){
                radius * 0.10f,
                radius * 0.55f,
                -radius * 0.35f
            }
        ),
        radius * 0.65f,
        color
    );
}

/*
 * ============================================================
 * CREATE CUSTOM TREE
 * ============================================================
 */

void CreateCustomTree(
    StaticMeshBatch *batch,
    Vector3 position,
    float scale,
    unsigned int seed
)
{
    if (!batch || scale <= 0.0f)
        return;

    TreeSeed(seed);

    /*
     * --------------------------------------------------------
     * DIMENSIONS
     * --------------------------------------------------------
     */

    float trunkHeight = 9.5f * scale; // was 7.5f -- taller tree overall

    float trunkBottom = 1.15f * scale; // thicker trunk to match the bigger canopy
    float trunkTop    = 0.50f * scale;

    /*
     * --------------------------------------------------------
     * MAIN TRUNK
     * --------------------------------------------------------
     *
     * position is the ground point.
     *
     * StaticMeshAddCylinder() uses its position as the center,
     * so move it upward by half the height.
     */

    StaticMeshAddCylinder(
        batch,
        (Vector3){
            position.x,
            position.y + trunkHeight * 0.5f,
            position.z
        },
        trunkTop,
        trunkBottom,
        trunkHeight,
        10,
        TREE_TRUNK_COLOR
    );


    /*
     * --------------------------------------------------------
     * MAIN BRANCHES
     * --------------------------------------------------------
     */

    Vector3 trunkCenter = {
        position.x,
        position.y + trunkHeight * 0.55f,
        position.z
    };

    Vector3 branch1Start = {
        position.x,
        position.y + trunkHeight * 0.42f,
        position.z
    };

    Vector3 branch2Start = {
        position.x,
        position.y + trunkHeight * 0.57f,
        position.z
    };

    Vector3 branch3Start = {
        position.x,
        position.y + trunkHeight * 0.68f,
        position.z
    };

    Vector3 branch4Start = {
        position.x,
        position.y + trunkHeight * 0.78f,
        position.z
    };


    /*
     * Four major branches.
     */

    float angle1 = TreeRandomFloat(0.0f, 2.0f * PI);
    float angle2 = angle1 + PI * 0.5f;
    float angle3 = angle2 + PI * 0.55f;
    float angle4 = angle3 + PI * 0.45f;

    float branchLength = 4.4f * scale; // was 3.4f -- reach further out to fill the wider canopy


    Vector3 branch1End = {
        branch1Start.x + cosf(angle1) * branchLength,
        branch1Start.y + 1.8f * scale,
        branch1Start.z + sinf(angle1) * branchLength
    };

    Vector3 branch2End = {
        branch2Start.x + cosf(angle2) * branchLength * 0.95f,
        branch2Start.y + 2.0f * scale,
        branch2Start.z + sinf(angle2) * branchLength * 0.95f
    };

    Vector3 branch3End = {
        branch3Start.x + cosf(angle3) * branchLength * 0.90f,
        branch3Start.y + 1.7f * scale,
        branch3Start.z + sinf(angle3) * branchLength * 0.90f
    };

    Vector3 branch4End = {
        branch4Start.x + cosf(angle4) * branchLength * 0.75f,
        branch4Start.y + 1.5f * scale,
        branch4Start.z + sinf(angle4) * branchLength * 0.75f
    };


    AddBranch(
        batch,
        branch1Start,
        branch1End,
        0.48f * scale,
        0.24f * scale,
        8,
        TREE_BRANCH_COLOR
    );

    AddBranch(
        batch,
        branch2Start,
        branch2End,
        0.45f * scale,
        0.22f * scale,
        8,
        TREE_BRANCH_COLOR
    );

    AddBranch(
        batch,
        branch3Start,
        branch3End,
        0.40f * scale,
        0.19f * scale,
        8,
        TREE_BRANCH_COLOR
    );

    AddBranch(
        batch,
        branch4Start,
        branch4End,
        0.34f * scale,
        0.16f * scale,
        8,
        TREE_BRANCH_COLOR
    );


    /*
     * --------------------------------------------------------
     * SECONDARY BRANCHES
     * --------------------------------------------------------
     */

    Vector3 secondary1 = {
        branch1End.x + cosf(angle1 + 0.7f) * 1.7f * scale,
        branch1End.y + 1.0f * scale,
        branch1End.z + sinf(angle1 + 0.7f) * 1.7f * scale
    };

    Vector3 secondary2 = {
        branch1End.x + cosf(angle1 - 0.8f) * 1.5f * scale,
        branch1End.y + 0.9f * scale,
        branch1End.z + sinf(angle1 - 0.8f) * 1.5f * scale
    };

    Vector3 secondary3 = {
        branch2End.x + cosf(angle2 + 0.8f) * 1.5f * scale,
        branch2End.y + 1.0f * scale,
        branch2End.z + sinf(angle2 + 0.8f) * 1.5f * scale
    };

    Vector3 secondary4 = {
        branch3End.x + cosf(angle3 - 0.7f) * 1.4f * scale,
        branch3End.y + 1.0f * scale,
        branch3End.z + sinf(angle3 - 0.7f) * 1.4f * scale
    };


    AddBranch(
        batch,
        branch1End,
        secondary1,
        0.22f * scale,
        0.09f * scale,
        7,
        TREE_BRANCH_COLOR
    );

    AddBranch(
        batch,
        branch1End,
        secondary2,
        0.20f * scale,
        0.08f * scale,
        7,
        TREE_BRANCH_COLOR
    );

    AddBranch(
        batch,
        branch2End,
        secondary3,
        0.19f * scale,
        0.075f * scale,
        7,
        TREE_BRANCH_COLOR
    );

    AddBranch(
        batch,
        branch3End,
        secondary4,
        0.17f * scale,
        0.07f * scale,
        7,
        TREE_BRANCH_COLOR
    );


    /*
     * --------------------------------------------------------
     * TOP BRANCHES
     * --------------------------------------------------------
     */

    Vector3 topStart = {
        position.x,
        position.y + trunkHeight * 0.82f,
        position.z
    };

    Vector3 topEnd = {
        position.x + TreeRandomFloat(-0.5f, 0.5f) * scale,
        position.y + trunkHeight + 2.3f * scale,
        position.z + TreeRandomFloat(-0.5f, 0.5f) * scale
    };

    AddBranch(
        batch,
        topStart,
        topEnd,
        0.32f * scale,
        0.10f * scale,
        8,
        TREE_BRANCH_COLOR
    );


    /*
     * --------------------------------------------------------
     * LEAF CANOPY
     * --------------------------------------------------------
     *
     * Several large clusters instead of one sphere.
     */

    float leafRadius = 3.1f * scale; // was 1.9f -- much bigger base canopy

    Vector3 canopyCenter = {
        position.x,
        position.y + trunkHeight + 1.9f * scale,
        position.z
    };

    // Central mass -- large overlapping clusters instead of one dominant sphere.
    AddLeafCluster(
        batch,
        canopyCenter,
        leafRadius,
        TREE_LEAF_2
    );

    AddLeafCluster(
        batch,
        Vector3Add(
            canopyCenter,
            (Vector3){
                2.20f * scale,
                0.25f * scale,
                0.35f * scale
            }
        ),
        leafRadius * 0.88f,
        TREE_LEAF_1
    );

    AddLeafCluster(
        batch,
        Vector3Add(
            canopyCenter,
            (Vector3){
                -2.05f * scale,
                0.15f * scale,
                -0.45f * scale
            }
        ),
        leafRadius * 0.86f,
        TREE_LEAF_3
    );

    AddLeafCluster(
        batch,
        Vector3Add(
            canopyCenter,
            (Vector3){
                0.30f * scale,
                1.85f * scale,
                0.95f * scale
            }
        ),
        leafRadius * 0.80f,
        TREE_LEAF_2
    );

    AddLeafCluster(
        batch,
        Vector3Add(
            canopyCenter,
            (Vector3){
                -0.30f * scale,
                0.35f * scale,
                -2.05f * scale
            }
        ),
        leafRadius * 0.78f,
        TREE_LEAF_DARK
    );

    // Extra outer clusters -- pushes the canopy wider and fuller so it
    // reads as one big mass of foliage instead of a handful of spheres.
    AddLeafCluster(
        batch,
        Vector3Add(
            canopyCenter,
            (Vector3){
                1.30f * scale,
                -0.55f * scale,
                -1.75f * scale
            }
        ),
        leafRadius * 0.72f,
        TREE_LEAF_1
    );

    AddLeafCluster(
        batch,
        Vector3Add(
            canopyCenter,
            (Vector3){
                -1.55f * scale,
                -0.45f * scale,
                1.60f * scale
            }
        ),
        leafRadius * 0.70f,
        TREE_LEAF_3
    );

    AddLeafCluster(
        batch,
        Vector3Add(
            canopyCenter,
            (Vector3){
                0.10f * scale,
                2.65f * scale,
                -0.60f * scale
            }
        ),
        leafRadius * 0.60f,
        TREE_LEAF_2
    );

    AddLeafCluster(
        batch,
        Vector3Add(
            canopyCenter,
            (Vector3){
                2.55f * scale,
                1.20f * scale,
                1.35f * scale
            }
        ),
        leafRadius * 0.55f,
        TREE_LEAF_DARK
    );

    AddLeafCluster(
        batch,
        Vector3Add(
            canopyCenter,
            (Vector3){
                -2.45f * scale,
                1.10f * scale,
                -1.20f * scale
            }
        ),
        leafRadius * 0.55f,
        TREE_LEAF_1
    );
}


/*
 * ============================================================
 * SIMPLE TREE
 * ============================================================
 *
 * Useful when you don't need randomized trees.
 */

void CreateSimpleTree(
    StaticMeshBatch *batch,
    Vector3 position,
    float scale
)
{
    CreateCustomTree(
        batch,
        position,
        scale,
        12345
    );
}
