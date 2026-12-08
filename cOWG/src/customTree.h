#ifndef CUSTOM_TREE_H
#define CUSTOM_TREE_H

#include "raylib.h"
#include "staticMesh.h"

/*
 * ============================================================
 * CUSTOM TREE
 * ============================================================
 *
 * Creates a stylized large tree using the StaticMeshBatch system.
 *
 * Structure:
 *
 *                 LEAF CLUSTERS
 *              oooooooooooooooo
 *           ooooooooooooooooooooo
 *              \     |     /
 *               \    |    /
 *            ----\---|---/----
 *                  \ |
 *                   ||
 *             ======||======
 *                \  ||  /
 *                 \ || /
 *                   ||
 *                   ||
 *                  /  \
 *                 /    \
 *
 * Everything is added to the supplied StaticMeshBatch.
 */

/*
 * Create a complete custom tree.
 *
 * position  = bottom/ground position of the tree
 * scale     = overall tree size
 * seed      = controls branch/leaf variation
 */
void CreateCustomTree(
    StaticMeshBatch *batch,
    Vector3 position,
    float scale,
    unsigned int seed
);

/*
 * Create a simpler tree without random variation.
 */
void CreateSimpleTree(
    StaticMeshBatch *batch,
    Vector3 position,
    float scale
);

#endif /* CUSTOM_TREE_H */
