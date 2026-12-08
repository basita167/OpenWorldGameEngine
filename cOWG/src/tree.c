#include "tree.h"
#include <stdlib.h>
#include <math.h>

static Texture2D treeTextures[TREE_VARIANT_COUNT];
static Tree       trees[MAX_TREES];
static int        treeCount = 0;

void InitTrees(void)
{
    for (int i = 3; i < TREE_VARIANT_COUNT; i++)
    {
        // 1-based filenames: treeSprites1.png, treeSprites2.png, treeSprites3.png ...
        treeTextures[i] = LoadTexture(TextFormat("../assets/treeSprites%d.png", i + 1));
    }
    treeCount = 0;
}

void UnloadTrees(void)
{
    for (int i = 0; i < TREE_VARIANT_COUNT; i++)
    {
        UnloadTexture(treeTextures[i]);
    }
    treeCount = 0;
}

void AddTree(Vector3 position, float height, int variant)
{
    if (treeCount >= MAX_TREES) return;

    if (variant < 0) variant = 0;
    if (variant >= TREE_VARIANT_COUNT) variant = TREE_VARIANT_COUNT - 1;

    trees[treeCount].position = position;
    trees[treeCount].height   = height;
    trees[treeCount].variant  = variant;
    treeCount++;
}

void ScatterTreesAlongLine(Vector3 start, Vector3 end, int count,
                            float sideOffset, float height,
                            float (*terrainHeightFunc)(float, float))
{
    Vector3 dir = { end.x - start.x, 0.0f, end.z - start.z };
    float len = sqrtf(dir.x * dir.x + dir.z * dir.z);
    Vector3 perp = (len > 0.0001f) ? (Vector3){ -dir.z / len, 0.0f, dir.x / len } : (Vector3){ 1.0f, 0.0f, 0.0f };

    for (int i = 0; i < count; i++)
    {
        float t = (count > 1) ? (float)i / (float)(count - 1) : 0.0f;

        // Only x/z are interpolated -- any y on start/end is intentionally ignored
        float baseX = start.x + (end.x - start.x) * t;
        float baseZ = start.z + (end.z - start.z) * t;

        // Alternate left/right of the line, with a little jitter so it doesn't look gridded
        float side   = (i % 2 == 0) ? sideOffset : -sideOffset;
        float jitter = ((float)(rand() % 100) / 100.0f - 0.5f) * (sideOffset * 0.4f);
        float offset = side + jitter;

        float x = baseX + perp.x * offset;
        float z = baseZ + perp.z * offset;
        float y = terrainHeightFunc ? terrainHeightFunc(x, z) : 0.0f;

        int variant = rand() % TREE_VARIANT_COUNT;

        AddTree((Vector3){ x, y, z }, height, variant);
    }
}

void ScatterTreesClustered(float mapHalfSize, int clusterCount,
                            int minPerCluster, int maxPerCluster,
                            float clusterRadius, float height,
                            float (*terrainHeightFunc)(float, float))
{
    if (maxPerCluster < minPerCluster) maxPerCluster = minPerCluster;

    for (int c = 0; c < clusterCount; c++)
    {
        // Random cluster center somewhere on the plain
        float centerX = ((float)rand() / (float)RAND_MAX) * 2.0f * mapHalfSize - mapHalfSize;
        float centerZ = ((float)rand() / (float)RAND_MAX) * 2.0f * mapHalfSize - mapHalfSize;

        int spread = maxPerCluster - minPerCluster;
        int treesInCluster = minPerCluster + (spread > 0 ? (rand() % (spread + 1)) : 0);

        for (int i = 0; i < treesInCluster; i++)
        {
            // Random point within the cluster disc (denser near the center,
            // which reads as a natural clump rather than an even ring)
            float angle  = ((float)rand() / (float)RAND_MAX) * 2.0f * PI;
            float radius = ((float)rand() / (float)RAND_MAX) * clusterRadius;

            float x = centerX + cosf(angle) * radius;
            float z = centerZ + sinf(angle) * radius;
            float y = terrainHeightFunc ? terrainHeightFunc(x, z) : 0.0f;

            int variant = rand() % TREE_VARIANT_COUNT;

            AddTree((Vector3){ x, y, z }, height, variant);
        }
    }
}

void DrawTree(Vector3 position, float height, int variant, Camera3D camera)
{
    if (variant < 0) variant = 0;
    if (variant >= TREE_VARIANT_COUNT) variant = TREE_VARIANT_COUNT - 1;

    Texture2D tex = treeTextures[variant];
    if (tex.id == 0) return; // failed to load -- skip rather than draw a blank quad

    Rectangle source = { 0.0f, 0.0f, (float)tex.width, (float)tex.height };

    float   aspect = (tex.height > 0) ? ((float)tex.width / (float)tex.height) : 1.0f;
    Vector2 size   = { height * aspect, height };

    // Billboard position is the sprite's *center*, so lift it half a height
    // up from the ground so the tree's feet -- not its middle -- sit on the terrain.
    Vector3 billboardPos = { position.x, position.y + height * 0.5f, position.z };

    DrawBillboardRec(camera, tex, source, billboardPos, size, WHITE);
}

void DrawTrees(Camera3D camera)
{
    for (int i = 0; i < treeCount; i++)
    {
        DrawTree(trees[i].position, trees[i].height, trees[i].variant, camera);
    }
}
