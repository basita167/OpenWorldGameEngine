#ifndef CUSTOM_TREE_2_H
#define CUSTOM_TREE_2_H

#include "raylib.h"
#include "staticMesh.h"

/*
 * ============================================================
 * CUSTOM TREE 2 -- CONIFER / PINE
 * ============================================================
 *
 * A second tree species for the StaticMeshBatch system.
 *
 * Unlike CreateCustomTree() (customTree.c/.h), which builds a
 * broadleaf tree out of a trunk + branches + round leaf-sphere
 * clusters, this builds a conifer: a straight trunk with several
 * stacked, shrinking cone "tiers" for foliage. No branch geometry,
 * no spheres -- deliberately a different silhouette so a mixed
 * forest doesn't look like one tree type recolored.
 *
 * Structure:
 *
 *                    /\
 *                   /  \
 *                  /----\
 *                 /      \
 *                /--------\
 *               /          \
 *              /------------\
 *                    ||
 *                    ||
 *                    ||
 *
 * Everything is added to the supplied StaticMeshBatch.
 */

/*
 * Create a complete conifer tree.
 *
 * position = bottom/ground position of the tree
 * scale    = overall tree size
 * seed     = controls tier/taper variation
 */
void CreateCustomTree2(
    StaticMeshBatch *batch,
    Vector3 position,
    float scale,
    unsigned int seed
);

/*
 * Create a simpler conifer without random variation.
 */
void CreateSimpleTree2(
    StaticMeshBatch *batch,
    Vector3 position,
    float scale
);

#endif /* CUSTOM_TREE_2_H */
