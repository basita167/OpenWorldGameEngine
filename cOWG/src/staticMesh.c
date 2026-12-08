#include "staticMesh.h"
#include <stdlib.h>
#include <string.h>
#include <math.h>

static void EnsureCapacity(
    StaticMeshBatch *batch,
    int additionalVertices
)
{
    int required = batch->vertexCount + additionalVertices;

    if (required <= batch->vertexCapacity)
        return;

    int newCapacity = batch->vertexCapacity;

    while (newCapacity < required)
        newCapacity *= 2;

    batch->vertices = realloc(
        batch->vertices,
        sizeof(Vector3) * newCapacity
    );

    batch->normals = realloc(
        batch->normals,
        sizeof(Vector3) * newCapacity
    );

    batch->texcoords = realloc(
        batch->texcoords,
        sizeof(Vector2) * newCapacity
    );

    batch->colors = realloc(
        batch->colors,
        sizeof(unsigned char) * newCapacity * 4
    );

    batch->vertexCapacity = newCapacity;
}

void InitStaticMeshBatch(
    StaticMeshBatch *batch,
    int initialCapacity
)
{
    memset(batch, 0, sizeof(StaticMeshBatch));

    if (initialCapacity < 1)
        initialCapacity = 256;

    batch->vertexCapacity = initialCapacity;

    batch->vertices = malloc(
        sizeof(Vector3) * initialCapacity
    );

    batch->normals = malloc(
        sizeof(Vector3) * initialCapacity
    );

    batch->texcoords = malloc(
        sizeof(Vector2) * initialCapacity
    );

    batch->colors = malloc(
        sizeof(unsigned char) * initialCapacity * 4
    );
}


static void AddVertex(
    StaticMeshBatch *batch,
    Vector3 position,
    Vector3 normal,
    Vector2 texcoord,
    Color color
)
{
    EnsureCapacity(batch, 1);

    int i = batch->vertexCount++;

    batch->vertices[i] = position;
    batch->normals[i] = normal;
    batch->texcoords[i] = texcoord;

    batch->colors[i * 4 + 0] = color.r;
    batch->colors[i * 4 + 1] = color.g;
    batch->colors[i * 4 + 2] = color.b;
    batch->colors[i * 4 + 3] = color.a;
}

static void AddQuad(
    StaticMeshBatch *batch,
    Vector3 a,
    Vector3 b,
    Vector3 c,
    Vector3 d,
    Vector3 normal,
    Color color
)
{
    AddVertex(batch, a, normal, (Vector2){0, 0}, color);
    AddVertex(batch, b, normal, (Vector2){1, 0}, color);
    AddVertex(batch, c, normal, (Vector2){1, 1}, color);

    AddVertex(batch, a, normal, (Vector2){0, 0}, color);
    AddVertex(batch, c, normal, (Vector2){1, 1}, color);
    AddVertex(batch, d, normal, (Vector2){0, 1}, color);
}

void StaticMeshAddCube(
    StaticMeshBatch *batch,
    Vector3 position,
    Vector3 size,
    Color color
)
{
    Vector3 h = {
        size.x * 0.5f,
        size.y * 0.5f,
        size.z * 0.5f
    };

    float x0 = position.x - h.x;
    float x1 = position.x + h.x;

    float y0 = position.y - h.y;
    float y1 = position.y + h.y;

    float z0 = position.z - h.z;
    float z1 = position.z + h.z;

    /* Front */
    AddQuad(
        batch,
        (Vector3){x0, y0, z1},
        (Vector3){x1, y0, z1},
        (Vector3){x1, y1, z1},
        (Vector3){x0, y1, z1},
        (Vector3){0, 0, 1},
        color
    );

    /* Back */
    AddQuad(
        batch,
        (Vector3){x1, y0, z0},
        (Vector3){x0, y0, z0},
        (Vector3){x0, y1, z0},
        (Vector3){x1, y1, z0},
        (Vector3){0, 0, -1},
        color
    );

    /* Right */
    AddQuad(
        batch,
        (Vector3){x1, y0, z1},
        (Vector3){x1, y0, z0},
        (Vector3){x1, y1, z0},
        (Vector3){x1, y1, z1},
        (Vector3){1, 0, 0},
        color
    );

    /* Left */
    AddQuad(
        batch,
        (Vector3){x0, y0, z0},
        (Vector3){x0, y0, z1},
        (Vector3){x0, y1, z1},
        (Vector3){x0, y1, z0},
        (Vector3){-1, 0, 0},
        color
    );

    /* Top */
    AddQuad(
        batch,
        (Vector3){x0, y1, z1},
        (Vector3){x1, y1, z1},
        (Vector3){x1, y1, z0},
        (Vector3){x0, y1, z0},
        (Vector3){0, 1, 0},
        color
    );

    /* Bottom */
    AddQuad(
        batch,
        (Vector3){x0, y0, z0},
        (Vector3){x1, y0, z0},
        (Vector3){x1, y0, z1},
        (Vector3){x0, y0, z1},
        (Vector3){0, -1, 0},
        color
    );
}


void UploadStaticMeshBatch(
    StaticMeshBatch *batch
)
{
    if (batch->vertexCount <= 0)
        return;

    memset(&batch->mesh, 0, sizeof(Mesh));

    batch->mesh.vertexCount = batch->vertexCount;
    batch->mesh.triangleCount = batch->vertexCount / 3;

    batch->mesh.vertices = malloc(
        sizeof(float) * batch->vertexCount * 3
    );

    batch->mesh.normals = malloc(
        sizeof(float) * batch->vertexCount * 3
    );

    batch->mesh.texcoords = malloc(
        sizeof(float) * batch->vertexCount * 2
    );

    batch->mesh.colors = malloc(
        sizeof(unsigned char) * batch->vertexCount * 4
    );

    for (int i = 0; i < batch->vertexCount; i++)
    {
        batch->mesh.vertices[i * 3 + 0] = batch->vertices[i].x;
        batch->mesh.vertices[i * 3 + 1] = batch->vertices[i].y;
        batch->mesh.vertices[i * 3 + 2] = batch->vertices[i].z;

        batch->mesh.normals[i * 3 + 0] = batch->normals[i].x;
        batch->mesh.normals[i * 3 + 1] = batch->normals[i].y;
        batch->mesh.normals[i * 3 + 2] = batch->normals[i].z;

        batch->mesh.texcoords[i * 2 + 0] =
            batch->texcoords[i].x;

        batch->mesh.texcoords[i * 2 + 1] =
            batch->texcoords[i].y;

        batch->mesh.colors[i * 4 + 0] =
            batch->colors[i * 4 + 0];

        batch->mesh.colors[i * 4 + 1] =
            batch->colors[i * 4 + 1];

        batch->mesh.colors[i * 4 + 2] =
            batch->colors[i * 4 + 2];

        batch->mesh.colors[i * 4 + 3] =
            batch->colors[i * 4 + 3];
    }

    UploadMesh(&batch->mesh, false);

    batch->material = LoadMaterialDefault();

    batch->initialized = true;
}

void DrawStaticMeshBatch(
    const StaticMeshBatch *batch
)
{
    if (!batch || !batch->initialized)
        return;

    DrawMesh(
        batch->mesh,
        batch->material,
        MatrixIdentity()
    );
}

void UnloadStaticMeshBatch(
    StaticMeshBatch *batch
)
{
    if (!batch)
        return;

    if (batch->initialized)
    {
        UnloadMesh(batch->mesh);
        UnloadMaterial(batch->material);
    }

    free(batch->vertices);
    free(batch->normals);
    free(batch->texcoords);
    free(batch->colors);

    memset(batch, 0, sizeof(StaticMeshBatch));
}


static void AddTriangle(
    StaticMeshBatch *batch,
    Vector3 a,
    Vector3 b,
    Vector3 c,
    Vector3 normal,
    Color color
)
{
    AddVertex(batch, a, normal, (Vector2){0, 0}, color);
    AddVertex(batch, b, normal, (Vector2){1, 0}, color);
    AddVertex(batch, c, normal, (Vector2){0.5f, 1}, color);
}

void StaticMeshAddCylinder(
    StaticMeshBatch *batch,
    Vector3 position,
    float radiusTop,
    float radiusBottom,
    float height,
    int slices,
    Color color
)
{
    if (!batch || slices < 3)
        return;

    float halfHeight = height * 0.5f;
    float step = 2.0f * PI / (float)slices;

    /*
     * Side faces
     *
     * We use two vertices at each angular segment:
     *
     * bottom ---- top
     *
     * The normals point radially outward.
     */
    for (int i = 0; i < slices; i++)
    {
        float a0 = i * step;
        float a1 = (i + 1) * step;

        float c0 = cosf(a0);
        float s0 = sinf(a0);

        float c1 = cosf(a1);
        float s1 = sinf(a1);

        Vector3 p0 = {
            position.x + c0 * radiusBottom,
            position.y - halfHeight,
            position.z + s0 * radiusBottom
        };

        Vector3 p1 = {
            position.x + c1 * radiusBottom,
            position.y - halfHeight,
            position.z + s1 * radiusBottom
        };

        Vector3 p2 = {
            position.x + c1 * radiusTop,
            position.y + halfHeight,
            position.z + s1 * radiusTop
        };

        Vector3 p3 = {
            position.x + c0 * radiusTop,
            position.y + halfHeight,
            position.z + s0 * radiusTop
        };

        Vector3 n0 = {
            c0,
            0.0f,
            s0
        };

        Vector3 n1 = {
            c1,
            0.0f,
            s1
        };

        /*
         * First triangle
         *
         * NOTE: vertex order is (p0, p2, p1), not (p0, p1, p2).
         * With raylib's default front face = CCW + backface culling,
         * the naive (p0, p1, p2) / (p0, p2, p3) ordering here computes
         * an inward-facing winding, so the side wall gets silently
         * culled and the cylinder renders hollow. This order makes
         * the winding face outward, matching n0/n1.
         */
        AddVertex(
            batch,
            p0,
            n0,
            (Vector2){0.0f, 0.0f},
            color
        );

        AddVertex(
            batch,
            p2,
            n1,
            (Vector2){1.0f, 1.0f},
            color
        );

        AddVertex(
            batch,
            p1,
            n1,
            (Vector2){1.0f, 0.0f},
            color
        );

        /*
         * Second triangle -- same reasoning, (p0, p3, p2).
         */
        AddVertex(
            batch,
            p0,
            n0,
            (Vector2){0.0f, 0.0f},
            color
        );

        AddVertex(
            batch,
            p3,
            n0,
            (Vector2){0.0f, 1.0f},
            color
        );

        AddVertex(
            batch,
            p2,
            n1,
            (Vector2){1.0f, 1.0f},
            color
        );
    }

    /*
     * Bottom cap
     */
    Vector3 bottomCenter = {
        position.x,
        position.y - halfHeight,
        position.z
    };

    Vector3 bottomNormal = {
        0.0f,
        -1.0f,
        0.0f
    };

    for (int i = 0; i < slices; i++)
    {
        float a0 = i * step;
        float a1 = (i + 1) * step;

        Vector3 p0 = {
            position.x + cosf(a0) * radiusBottom,
            position.y - halfHeight,
            position.z + sinf(a0) * radiusBottom
        };

        Vector3 p1 = {
            position.x + cosf(a1) * radiusBottom,
            position.y - halfHeight,
            position.z + sinf(a1) * radiusBottom
        };

        /* (center, p0, p1) -- not (center, p1, p0) -- so the winding
         * faces outward/down, matching bottomNormal. See the note on
         * the side-wall triangles above for why this matters. */
        AddTriangle(
            batch,
            bottomCenter,
            p0,
            p1,
            bottomNormal,
            color
        );
    }

    /*
     * Top cap
     */
    Vector3 topCenter = {
        position.x,
        position.y + halfHeight,
        position.z
    };

    Vector3 topNormal = {
        0.0f,
        1.0f,
        0.0f
    };

    for (int i = 0; i < slices; i++)
    {
        float a0 = i * step;
        float a1 = (i + 1) * step;

        Vector3 p0 = {
            position.x + cosf(a0) * radiusTop,
            position.y + halfHeight,
            position.z + sinf(a0) * radiusTop
        };

        Vector3 p1 = {
            position.x + cosf(a1) * radiusTop,
            position.y + halfHeight,
            position.z + sinf(a1) * radiusTop
        };

        /* (center, p1, p0) -- not (center, p0, p1) -- so the winding
         * faces outward/up, matching topNormal. */
        AddTriangle(
            batch,
            topCenter,
            p1,
            p0,
            topNormal,
            color
        );
    }
}



/*
 * ============================================================
 * BRANCH
 * ============================================================
 */
void StaticMeshAddBranch(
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
     * Pick a reference vector that isn't parallel to
     * the branch direction.
     */
    Vector3 reference;

    if (fabsf(direction.y) < 0.9f)
        reference = (Vector3){0.0f, 1.0f, 0.0f};
    else
        reference = (Vector3){1.0f, 0.0f, 0.0f};

    /*
     * Build an orthonormal basis around the branch.
     */
    Vector3 right = Vector3Normalize(
        Vector3CrossProduct(reference, direction)
    );

    Vector3 up = Vector3Normalize(
        Vector3CrossProduct(direction, right)
    );

    float step = 2.0f * PI / (float)slices;

    /*
     * --------------------------------------------------------
     * SIDE
     * --------------------------------------------------------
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
         * First triangle.
         *
         * Same winding convention used by the existing
         * cylinder implementation.
         */
        AddVertex(
            batch,
            p0,
            n0,
            (Vector2){0.0f, 0.0f},
            color
        );

        AddVertex(
            batch,
            p2,
            n1,
            (Vector2){1.0f, 1.0f},
            color
        );

        AddVertex(
            batch,
            p1,
            n1,
            (Vector2){1.0f, 0.0f},
            color
        );

        /*
         * Second triangle.
         */
        AddVertex(
            batch,
            p0,
            n0,
            (Vector2){0.0f, 0.0f},
            color
        );

        AddVertex(
            batch,
            p3,
            n0,
            (Vector2){0.0f, 1.0f},
            color
        );

        AddVertex(
            batch,
            p2,
            n1,
            (Vector2){1.0f, 1.0f},
            color
        );
    }

    /*
     * --------------------------------------------------------
     * START CAP
     * --------------------------------------------------------
     */

    Vector3 startNormal = Vector3Scale(direction, -1.0f);

    for (int i = 0; i < slices; i++)
    {
        float a0 = i * step;
        float a1 = (i + 1) * step;

        Vector3 radial0 = Vector3Add(
            Vector3Scale(right, cosf(a0)),
            Vector3Scale(up, sinf(a0))
        );

        Vector3 radial1 = Vector3Add(
            Vector3Scale(right, cosf(a1)),
            Vector3Scale(up, sinf(a1))
        );

        Vector3 p0 = Vector3Add(
            start,
            Vector3Scale(radial0, radiusStart)
        );

        Vector3 p1 = Vector3Add(
            start,
            Vector3Scale(radial1, radiusStart)
        );

        /*
         * Reverse winding so the cap faces outward.
         */
        AddTriangle(
            batch,
            start,
            p1,
            p0,
            startNormal,
            color
        );
    }

    /*
     * --------------------------------------------------------
     * END CAP
     * --------------------------------------------------------
     */

    for (int i = 0; i < slices; i++)
    {
        float a0 = i * step;
        float a1 = (i + 1) * step;

        Vector3 radial0 = Vector3Add(
            Vector3Scale(right, cosf(a0)),
            Vector3Scale(up, sinf(a0))
        );

        Vector3 radial1 = Vector3Add(
            Vector3Scale(right, cosf(a1)),
            Vector3Scale(up, sinf(a1))
        );

        Vector3 p0 = Vector3Add(
            end,
            Vector3Scale(radial0, radiusEnd)
        );

        Vector3 p1 = Vector3Add(
            end,
            Vector3Scale(radial1, radiusEnd)
        );

        AddTriangle(
            batch,
            end,
            p0,
            p1,
            direction,
            color
        );
    }
}




static void AddSphereVertex(
    StaticMeshBatch *batch,
    Vector3 position,
    Vector3 center,
    float radius,
    Color color
)
{
    Vector3 normal = Vector3Normalize(
        Vector3Subtract(position, center)
    );

    AddVertex(
        batch,
        position,
        normal,
        (Vector2){0.0f, 0.0f},
        color
    );
}


void StaticMeshAddSphere(
    StaticMeshBatch *batch,
    Vector3 position,
    float radius,
    Color color
)
{
    if (!batch || radius <= 0.0f)
        return;

    const int rings = 12;
    const int slices = 16;

    for (int ring = 0; ring < rings; ring++)
    {
        float phi0 = PI * (float)ring / (float)rings;
        float phi1 = PI * (float)(ring + 1) / (float)rings;

        float sinPhi0 = sinf(phi0);
        float cosPhi0 = cosf(phi0);

        float sinPhi1 = sinf(phi1);
        float cosPhi1 = cosf(phi1);

        for (int slice = 0; slice < slices; slice++)
        {
            float theta0 =
                2.0f * PI * (float)slice / (float)slices;

            float theta1 =
                2.0f * PI * (float)(slice + 1) / (float)slices;

            float cosTheta0 = cosf(theta0);
            float sinTheta0 = sinf(theta0);

            float cosTheta1 = cosf(theta1);
            float sinTheta1 = sinf(theta1);

            Vector3 p0 = {
                position.x + radius * sinPhi0 * cosTheta0,
                position.y + radius * cosPhi0,
                position.z + radius * sinPhi0 * sinTheta0
            };

            Vector3 p1 = {
                position.x + radius * sinPhi0 * cosTheta1,
                position.y + radius * cosPhi0,
                position.z + radius * sinPhi0 * sinTheta1
            };

            Vector3 p2 = {
                position.x + radius * sinPhi1 * cosTheta1,
                position.y + radius * cosPhi1,
                position.z + radius * sinPhi1 * sinTheta1
            };

            Vector3 p3 = {
                position.x + radius * sinPhi1 * cosTheta0,
                position.y + radius * cosPhi1,
                position.z + radius * sinPhi1 * sinTheta0
            };

            Vector3 n0 = Vector3Normalize(
                Vector3Subtract(p0, position)
            );

            Vector3 n1 = Vector3Normalize(
                Vector3Subtract(p1, position)
            );

            Vector3 n2 = Vector3Normalize(
                Vector3Subtract(p2, position)
            );

            Vector3 n3 = Vector3Normalize(
                Vector3Subtract(p3, position)
            );

            /*
             * Triangle 1
             */
            AddVertex(
                batch,
                p0,
                n0,
                (Vector2){
                    (float)slice / slices,
                    (float)ring / rings
                },
                color
            );

            AddVertex(
                batch,
                p1,
                n1,
                (Vector2){
                    (float)(slice + 1) / slices,
                    (float)ring / rings
                },
                color
            );

            AddVertex(
                batch,
                p2,
                n2,
                (Vector2){
                    (float)(slice + 1) / slices,
                    (float)(ring + 1) / rings
                },
                color
            );

            /*
             * Triangle 2
             */
            AddVertex(
                batch,
                p0,
                n0,
                (Vector2){
                    (float)slice / slices,
                    (float)ring / rings
                },
                color
            );

            AddVertex(
                batch,
                p2,
                n2,
                (Vector2){
                    (float)(slice + 1) / slices,
                    (float)(ring + 1) / rings
                },
                color
            );

            AddVertex(
                batch,
                p3,
                n3,
                (Vector2){
                    (float)slice / slices,
                    (float)(ring + 1) / rings
                },
                color
            );
        }
    }
}
