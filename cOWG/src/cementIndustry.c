#include "rlgl.h"
#include <stdlib.h>
#include <string.h>
#include "raymath.h"
#include <stdbool.h>
#include <stdint.h>
#include <limits.h>
#include "cementIndustry.h"

#define CEMENT_SILO_Y_OFFSET     15.0f
#define CEMENT_UNIT_RADIUS_SCALE      1.0f
#define CEMENT_CYL_SLICES              10
#define CEMENT_INITIAL_VERTEX_CAPACITY 256
#define CEMENT_INITIAL_INDEX_CAPACITY  512
static const Color CEM_DARK_CYAN_BLUE = { 0, 45, 70, 255 };
static const Color CEM_CONCRETE   = { 180, 178, 172, 255 };
static const Color CEM_FLOOR      = { 150, 148, 142, 255 };
static const Color CEM_CARPETBLUE = {  40,  70, 110, 255 };
static const Color CEM_HALL       = { 130, 128, 124, 255 };
static const Color CEM_HANGAR     = { 110, 108, 104, 255 };
static const Color CEM_METAL      = { 120, 124, 130, 255 };
static const Color CEM_CHROME     = { 200, 205, 210, 255 };
static const Color CEM_WOOD       = { 130,  90,  55, 255 };
static const Color CEM_CUSHION    = {  90,  95, 100, 255 };
static const Color CEM_CEILING    = { 160, 160, 155, 255 };
static const Color CEM_APRON      = { 170, 168, 160, 255 };
static const Color CEM_STONE      = { 140, 135, 125, 255 };

/* ============================================================
   STATIC MESH BUILDER
   ============================================================ */

typedef struct
{
    float *vertices;
    float *normals;
    unsigned char *colors;
    unsigned short *indices;
    int vertexCount;
    int indexCount;
    int vertexCapacity;
    int indexCapacity;
} MeshBuilder;

static void MeshBuilder_Init(MeshBuilder *builder)
{
    memset(builder, 0, sizeof(*builder));
	builder->vertexCapacity = CEMENT_INITIAL_VERTEX_CAPACITY;
    builder->indexCapacity  = CEMENT_INITIAL_INDEX_CAPACITY;
	builder->vertices = malloc(
        builder->vertexCapacity * 3 * sizeof(float)
    );

    builder->normals = malloc(
     builder->vertexCapacity * 3 * sizeof(float)
    );

    builder->colors = malloc(
     builder->vertexCapacity * 4 * sizeof(unsigned char)
    );

    builder->indices = malloc(
     builder->indexCapacity * sizeof(unsigned short)
    );
}

static bool MeshBuilder_EnsureCapacity(
    MeshBuilder *builder,
    int additionalVertices,
    int additionalIndices
)
{
    if (!builder || additionalVertices < 0 || additionalIndices < 0)
        return false;

    if (additionalVertices > INT_MAX - builder->vertexCount ||
        additionalIndices > INT_MAX - builder->indexCount)
        return false;

    const int requiredVertices = builder->vertexCount + additionalVertices;
    const int requiredIndices  = builder->indexCount + additionalIndices;

    if (requiredVertices > USHRT_MAX)
    {
        TraceLog(LOG_ERROR, "CEMENT: mesh exceeds 65535 vertices");
        return false;
    }

    int newVertexCapacity = builder->vertexCapacity;
    int newIndexCapacity  = builder->indexCapacity;

    while (newVertexCapacity < requiredVertices)
    {
        if (newVertexCapacity > INT_MAX / 2)
            return false;
        newVertexCapacity *= 2;
    }

    while (newIndexCapacity < requiredIndices)
    {
        if (newIndexCapacity > INT_MAX / 2)
            return false;
        newIndexCapacity *= 2;
    }

    /*
     * Do NOT perform several realloc() calls on the live builder.
     * If one succeeds and another fails, the builder can contain a
     * stale pointer to memory already moved/freed by realloc().
     * That was the source of the heap-corruption risk here.
     *
     * Allocate replacement buffers first, copy the old contents,
     * then free the old buffers only after every allocation succeeds.
     */
    if (newVertexCapacity != builder->vertexCapacity)
    {
        size_t vertexBytes = (size_t)newVertexCapacity * 3u * sizeof(float);
        size_t colorBytes  = (size_t)newVertexCapacity * 4u * sizeof(unsigned char);

        float *newVertices = malloc(vertexBytes);
        float *newNormals  = malloc(vertexBytes);
        unsigned char *newColors = malloc(colorBytes);

        if (!newVertices || !newNormals || !newColors)
        {
            free(newVertices);
            free(newNormals);
            free(newColors);
            TraceLog(LOG_ERROR, "CEMENT: vertex buffer allocation failed");
            return false;
        }

        if (builder->vertexCount > 0)
        {
            memcpy(newVertices, builder->vertices,
                   (size_t)builder->vertexCount * 3u * sizeof(float));
            memcpy(newNormals, builder->normals,
                   (size_t)builder->vertexCount * 3u * sizeof(float));
            memcpy(newColors, builder->colors,
                   (size_t)builder->vertexCount * 4u * sizeof(unsigned char));
        }

        free(builder->vertices);
        free(builder->normals);
        free(builder->colors);

        builder->vertices = newVertices;
        builder->normals  = newNormals;
        builder->colors   = newColors;
        builder->vertexCapacity = newVertexCapacity;
    }

    if (newIndexCapacity != builder->indexCapacity)
    {
        size_t indexBytes = (size_t)newIndexCapacity * sizeof(unsigned short);
        unsigned short *newIndices = malloc(indexBytes);

        if (!newIndices)
        {
            TraceLog(LOG_ERROR, "CEMENT: index buffer allocation failed");
            return false;
        }

        if (builder->indexCount > 0)
        {
            memcpy(newIndices, builder->indices,
                   (size_t)builder->indexCount * sizeof(unsigned short));
        }

        free(builder->indices);
        builder->indices = newIndices;
        builder->indexCapacity = newIndexCapacity;
    }

    return true;
}

static bool MeshBuilder_AddVertex(
    MeshBuilder *builder,
    Vector3 position,
    Vector3 normal,
    Color color
)
{
    if (!builder || !MeshBuilder_EnsureCapacity(builder, 1, 0))
        return false;

    int v = builder->vertexCount;

    builder->vertices[v * 3 + 0] = position.x;
    builder->vertices[v * 3 + 1] = position.y;
    builder->vertices[v * 3 + 2] = position.z;

    builder->normals[v * 3 + 0] = normal.x;
    builder->normals[v * 3 + 1] = normal.y;
    builder->normals[v * 3 + 2] = normal.z;

    builder->colors[v * 4 + 0] = color.r;
    builder->colors[v * 4 + 1] = color.g;
    builder->colors[v * 4 + 2] = color.b;
    builder->colors[v * 4 + 3] = color.a;

    builder->vertexCount++;
    return true;
}

static bool MeshBuilder_AddTriangle(
    MeshBuilder *builder,
    unsigned short a,
    unsigned short b,
    unsigned short c
)
{
    if (!builder || a >= builder->vertexCount ||
        b >= builder->vertexCount || c >= builder->vertexCount ||
        !MeshBuilder_EnsureCapacity(builder, 0, 3))
        return false;

    builder->indices[builder->indexCount++] = a;
    builder->indices[builder->indexCount++] = b;
    builder->indices[builder->indexCount++] = c;
    return true;
}


static void MeshBuilder_AddBox(
    MeshBuilder *builder,
    float px,
    float py,
    float pz,
    float sx,
    float sy,
    float sz,
    Color color,
    float rotY
)
{
    if (!MeshBuilder_EnsureCapacity(builder, 24, 36))
        return;

    float hx = sx * 0.5f;
    float hy = sy * 0.5f;
    float hz = sz * 0.5f;

    float c = cosf(rotY);
    float s = sinf(rotY);

    /*
     * Convert a local position into world position
     * relative to the box center.
     */
    #define TRANSFORM_VERTEX(x, y, z)                     \
        (Vector3){                                        \
            px + (x * c - z * s),                        \
            py + y,                                      \
            pz + (x * s + z * c)                         \
        }

    /*
     * Each face gets its own four vertices.
     *
     * This is intentional.
     *
     * We need separate vertices so each face can have
     * its own normal, producing proper flat lighting.
     */

    Vector3 positions[24];
    Vector3 normals[6];

    /* Front */
    normals[0] = (Vector3){ 0, 0, 1 };
    positions[0] = TRANSFORM_VERTEX(-hx, -hy,  hz);
    positions[1] = TRANSFORM_VERTEX( hx, -hy,  hz);
    positions[2] = TRANSFORM_VERTEX( hx,  hy,  hz);
    positions[3] = TRANSFORM_VERTEX(-hx,  hy,  hz);

    /* Back */
    normals[1] = (Vector3){ 0, 0, -1 };
    positions[4] = TRANSFORM_VERTEX( hx, -hy, -hz);
    positions[5] = TRANSFORM_VERTEX(-hx, -hy, -hz);
    positions[6] = TRANSFORM_VERTEX(-hx,  hy, -hz);
    positions[7] = TRANSFORM_VERTEX( hx,  hy, -hz);

    /* Right */
    normals[2] = (Vector3){ 1, 0, 0 };
    positions[8]  = TRANSFORM_VERTEX( hx, -hy,  hz);
    positions[9]  = TRANSFORM_VERTEX( hx, -hy, -hz);
    positions[10] = TRANSFORM_VERTEX( hx,  hy, -hz);
    positions[11] = TRANSFORM_VERTEX( hx,  hy,  hz);

    /* Left */
    normals[3] = (Vector3){ -1, 0, 0 };
    positions[12] = TRANSFORM_VERTEX(-hx, -hy, -hz);
    positions[13] = TRANSFORM_VERTEX(-hx, -hy,  hz);
    positions[14] = TRANSFORM_VERTEX(-hx,  hy,  hz);
    positions[15] = TRANSFORM_VERTEX(-hx,  hy, -hz);

    /* Top */
    normals[4] = (Vector3){ 0, 1, 0 };
    positions[16] = TRANSFORM_VERTEX(-hx, hy,  hz);
    positions[17] = TRANSFORM_VERTEX( hx, hy,  hz);
    positions[18] = TRANSFORM_VERTEX( hx, hy, -hz);
    positions[19] = TRANSFORM_VERTEX(-hx, hy, -hz);

    /* Bottom */
    normals[5] = (Vector3){ 0, -1, 0 };
    positions[20] = TRANSFORM_VERTEX(-hx, -hy, -hz);
    positions[21] = TRANSFORM_VERTEX( hx, -hy, -hz);
    positions[22] = TRANSFORM_VERTEX( hx, -hy,  hz);
    positions[23] = TRANSFORM_VERTEX(-hx, -hy,  hz);

    /*
     * Add all vertices.
     */
    for (int face = 0; face < 6; face++)
    {
        for (int i = 0; i < 4; i++)
        {
            MeshBuilder_AddVertex(
                builder,
                positions[face * 4 + i],
                normals[face],
                color
            );
        }
    }

    /*
     * Add two triangles per face.
     */
    for (int face = 0; face < 6; face++)
    {
        unsigned short base =
            (unsigned short)(builder->vertexCount - 24 + face * 4);

        MeshBuilder_AddTriangle(
            builder,
            base + 0,
            base + 1,
            base + 2
        );

        MeshBuilder_AddTriangle(
            builder,
            base + 0,
            base + 2,
            base + 3
        );
    }

    #undef TRANSFORM_VERTEX
}

static Mesh MeshBuilder_Build(MeshBuilder *builder)
{
    Mesh mesh = {0};

    if (!builder || builder->vertexCount <= 0 || builder->indexCount <= 0)
        return mesh;

    mesh.vertexCount = builder->vertexCount;
    mesh.triangleCount = builder->indexCount / 3;

    mesh.vertices = builder->vertices;
    mesh.normals = builder->normals;
    mesh.colors = builder->colors;
    mesh.indices = builder->indices;

    /* Hand ownership of the arrays to the Mesh. */
    builder->vertices = NULL;
    builder->normals = NULL;
    builder->colors = NULL;
    builder->indices = NULL;

    builder->vertexCount = 0;
    builder->indexCount = 0;

    /* This is the only UploadMesh() in this module.
       Do not call UploadMesh() on these meshes again elsewhere. */
    UploadMesh(&mesh, false);

    return mesh;
}

static void MeshBuilder_Free(MeshBuilder *builder)
{
    free(builder->vertices);
    free(builder->normals);
    free(builder->colors);
    free(builder->indices);

    memset(builder, 0, sizeof(*builder));
}

/* ============================================================
   CYLINDER GEOMETRY
   ============================================================ */

static void MeshBuilder_AddCylinder(
    MeshBuilder *builder,
    float px,
    float py,
    float pz,
    float sx,
    float sy,
    float sz,
    Color color
)
{
    /*
     * Match the dimensions used by the existing Cylinder()
     * helper.
     *
     * The original helper uses the average of X/Z as radius.
     */
    float radius =
        ((sx + sz) * 0.5f) * CEMENT_UNIT_RADIUS_SCALE;

    float halfHeight = sy * 0.5f;

    const int sides = CEMENT_CYL_SLICES;

    /*
     * Each side has four vertices:
     *
     *   bottom-left
     *   bottom-right
     *   top-right
     *   top-left
     *
     * We also create separate center vertices for the
     * top and bottom caps.
     *
     * Maximum:
     *
     *   sides * 4 + 2
     */
    if (!MeshBuilder_EnsureCapacity(
        builder, sides * 4 + 2, sides * 6 + sides * 3))
        return;

    float angleStep = (2.0f * PI) / (float)sides;

    int sideStart = builder->vertexCount;

    /* --------------------------------------------------------
       Cylinder side vertices
       -------------------------------------------------------- */

    for (int i = 0; i < sides; i++)
    {
        float a0 = angleStep * i;
        float a1 = angleStep * (i + 1);

        float c0 = cosf(a0);
        float s0 = sinf(a0);

        float c1 = cosf(a1);
        float s1 = sinf(a1);

        Vector3 p0 = {
            px + c0 * radius,
            py - halfHeight,
            pz + s0 * radius
        };

        Vector3 p1 = {
            px + c1 * radius,
            py - halfHeight,
            pz + s1 * radius
        };

        Vector3 p2 = {
            px + c1 * radius,
            py + halfHeight,
            pz + s1 * radius
        };

        Vector3 p3 = {
            px + c0 * radius,
            py + halfHeight,
            pz + s0 * radius
        };

        /*
         * Flat-shaded side normal.
         *
         * Using the midpoint angle gives the correct
         * outward-facing normal for this polygon.
         */
        float midAngle = (a0 + a1) * 0.5f;

        Vector3 normal = {
            cosf(midAngle),
            0.0f,
            sinf(midAngle)
        };

        MeshBuilder_AddVertex(
            builder, p0, normal, color
        );

        MeshBuilder_AddVertex(
            builder, p1, normal, color
        );

        MeshBuilder_AddVertex(
            builder, p2, normal, color
        );

        MeshBuilder_AddVertex(
            builder, p3, normal, color
        );

        unsigned short base =
            (unsigned short)(
                sideStart + i * 4
            );

        /*
         * Side quad.
         */
        MeshBuilder_AddTriangle(
            builder,
            base + 0,
            base + 1,
            base + 2
        );

        MeshBuilder_AddTriangle(
            builder,
            base + 0,
            base + 2,
            base + 3
        );
    }

    /* --------------------------------------------------------
       Top cap
       -------------------------------------------------------- */

    int topCenter =
        builder->vertexCount;

    MeshBuilder_AddVertex(
        builder,
        (Vector3){ px, py , pz },
        (Vector3){ 0.0f, 1.0f, 0.0f },
        color
    );

    int topRingStart =
        builder->vertexCount;

    for (int i = 0; i < sides; i++)
    {
        float angle = angleStep * i;

        MeshBuilder_AddVertex(
            builder,
            (Vector3){
                px + cosf(angle) * radius,
                py + halfHeight,
                pz + sinf(angle) * radius
            },
            (Vector3){ 0.0f, 1.0f, 0.0f },
            color
        );
    }

    for (int i = 0; i < sides; i++)
    {
        int next = (i + 1) % sides;

        MeshBuilder_AddTriangle(
            builder,
            (unsigned short)topCenter,
            (unsigned short)(topRingStart + next),
            (unsigned short)(topRingStart + i)
        );
    }

    /* --------------------------------------------------------
       Bottom cap
       -------------------------------------------------------- */

    int bottomCenter =
        builder->vertexCount;

    MeshBuilder_AddVertex(
        builder,
        (Vector3){ px, py - halfHeight, pz },
        (Vector3){ 0.0f, -1.0f, 0.0f },
        color
    );

    int bottomRingStart =
        builder->vertexCount;

    for (int i = 0; i < sides; i++)
    {
        float angle = angleStep * i;

        MeshBuilder_AddVertex(
            builder,
            (Vector3){
                px + cosf(angle) * radius,
                py - halfHeight,
                pz + sinf(angle) * radius
            },
            (Vector3){ 0.0f, -1.0f, 0.0f },
            color
        );
    }

    for (int i = 0; i < sides; i++)
    {
        int next = (i + 1) % sides;

        MeshBuilder_AddTriangle(
            builder,
            (unsigned short)bottomCenter,
            (unsigned short)(bottomRingStart + i),
            (unsigned short)(bottomRingStart + next)
        );
    }
}


/* ============================================================
   CONE GEOMETRY
   ============================================================ */

static void MeshBuilder_AddCone(
    MeshBuilder *builder,
    float px,
    float py,
    float pz,
    float sx,
    float sy,
    float sz,
    Color color
)
{
    float radius =
        ((sx + sz) * 0.5f) * CEMENT_UNIT_RADIUS_SCALE;

    float halfHeight = sy * 0.5f;

    const int sides = CEMENT_CYL_SLICES;

    if (!MeshBuilder_EnsureCapacity(
        builder, sides * 3 + 1, sides * 3 + sides * 3))
        return;

    float angleStep = (2.0f * PI) / (float)sides;

    int bottomRingStart =
        builder->vertexCount;

    /*
     * Cone base vertices.
     */
    for (int i = 0; i < sides; i++)
    {
        float angle = angleStep * i;

        MeshBuilder_AddVertex(
            builder,

            (Vector3){
                px + cosf(angle) * radius,
                py - halfHeight,
                pz + sinf(angle) * radius
            },

            /*
             * Approximate outward cone normal.
             */
            (Vector3){
                cosf(angle),
                radius / sy,
                sinf(angle)
            },

            color
        );
    }

    /*
     * Cone apex.
     */
    int apex =
        builder->vertexCount;

    MeshBuilder_AddVertex(
        builder,

        (Vector3){
            px,
            py + halfHeight,
            pz
        },

        (Vector3){ 0.0f, 1.0f, 0.0f },

        color
    );

    /*
     * Cone side triangles.
     */
    for (int i = 0; i < sides; i++)
    {
        int next = (i + 1) % sides;

        MeshBuilder_AddTriangle(
            builder,
            (unsigned short)(bottomRingStart + i),
            (unsigned short)(bottomRingStart + next),
            (unsigned short)apex
        );
    }

    /*
     * Bottom cap.
     */
    int bottomCenter =
        builder->vertexCount;

    MeshBuilder_AddVertex(
        builder,

        (Vector3){
            px,
            py - halfHeight,
            pz
        },

        (Vector3){ 0.0f, -1.0f, 0.0f },

        color
    );

    for (int i = 0; i < sides; i++)
    {
        int next = (i + 1) % sides;

        MeshBuilder_AddTriangle(
            builder,
            (unsigned short)bottomCenter,
            (unsigned short)(bottomRingStart + next),
            (unsigned short)(bottomRingStart + i)
        );
    }
}


/* ============================================================
   PIPE GEOMETRY
   ============================================================ */

static void MeshBuilder_AddPipe(
    MeshBuilder *builder,
    float px,
    float py,
    float pz,
    float radius,
    float length,
    float rotZ,
    Color color
)
{
    /*
     * A pipe is just a cylinder rotated around Z.
     *
     * Rather than creating a temporary model, we transform
     * the cylinder vertices directly into the final position.
     */

    float halfLength = length * 0.5f;

    float c = cosf(rotZ);
    float s = sinf(rotZ);

    const int sides = CEMENT_CYL_SLICES;

    if (!MeshBuilder_EnsureCapacity(
        builder, sides * 4 + 2, sides * 6 + sides * 3))
        return;

    float angleStep =
        (2.0f * PI) / (float)sides;

    int sideStart =
        builder->vertexCount;

    for (int i = 0; i < sides; i++)
    {
        float a0 = angleStep * i;
        float a1 = angleStep * (i + 1);

        float c0 = cosf(a0);
        float s0 = sinf(a0);

        float c1 = cosf(a1);
        float s1 = sinf(a1);

        /*
         * Local cylinder coordinates:
         *
         * X = radius
         * Y = length
         * Z = radius
         *
         * Then rotate around Z.
         */
        Vector3 local[4] =
        {
            { c0 * radius, -halfLength, s0 * radius },
            { c1 * radius, -halfLength, s1 * radius },
            { c1 * radius,  halfLength, s1 * radius },
            { c0 * radius,  halfLength, s0 * radius }
        };

        for (int j = 0; j < 4; j++)
        {
            Vector3 p = local[j];

            Vector3 position =
            {
                px + p.x * c - p.y * s,
                py + p.x * s + p.y * c,
                p.z + pz
            };

            Vector3 normal =
            {
                cosf(
                    (j == 0 || j == 3) ? a0 : a1
                ),
                0.0f,
                sinf(
                    (j == 0 || j == 3) ? a0 : a1
                )
            };

            /*
             * Rotate the normal too.
             */
            Vector3 rotatedNormal =
            {
                normal.x * c - normal.y * s,
                normal.x * s + normal.y * c,
                normal.z
            };

            MeshBuilder_AddVertex(
                builder,
                position,
                rotatedNormal,
                color
            );
        }

        unsigned short base =
            (unsigned short)(
                sideStart + i * 4
            );

        MeshBuilder_AddTriangle(
            builder,
            base + 0,
            base + 1,
            base + 2
        );

        MeshBuilder_AddTriangle(
            builder,
            base + 0,
            base + 2,
            base + 3
        );
    }

    /*
     * End caps.
     *
     * For the current factory these are small and mostly
     * hidden, but keeping them makes the primitive complete.
     */
    int bottomCenter =
        builder->vertexCount;

    MeshBuilder_AddVertex(
        builder,
        (Vector3){
            px + halfLength * s,
            py - halfLength * c,
            pz
        },
        (Vector3){ 0.0f, -1.0f, 0.0f },
        color
    );

    int bottomRing =
        builder->vertexCount;

    for (int i = 0; i < sides; i++)
    {
        float a = angleStep * i;

        float x = cosf(a) * radius;
        float z = sinf(a) * radius;

        MeshBuilder_AddVertex(
            builder,
            (Vector3){
                px + halfLength * s + x * c,
                py - halfLength * c + x * s,
                pz + z
            },
            (Vector3){ 0.0f, -1.0f, 0.0f },
            color
        );
    }

    for (int i = 0; i < sides; i++)
    {
        int next = (i + 1) % sides;

        MeshBuilder_AddTriangle(
            builder,
            (unsigned short)bottomCenter,
            (unsigned short)(bottomRing + next),
            (unsigned short)(bottomRing + i)
        );
    }
}


/* ============================================================
   GEOMETRY BUILDERS
   ============================================================ */

/* ============================================================
   GEOMETRY LIFECYCLE / DRAW HELPERS
   ============================================================ */

typedef void (*CementGeometryBuilderFn)(MeshBuilder *builder);

static void BuildMainProductionGeometry(MeshBuilder *builder);
static void BuildStorageGeometry(MeshBuilder *builder);
static void BuildBuildingGeometry(MeshBuilder *builder);
static void BuildEquipmentGeometry(MeshBuilder *builder);
static void BuildBoundaryGeometry(MeshBuilder *builder);

static Mesh BuildCementMesh(CementGeometryBuilderFn buildGeometry)
{
    MeshBuilder builder;
    Mesh mesh = {0};

    if (buildGeometry == NULL)
        return mesh;

    MeshBuilder_Init(&builder);
    buildGeometry(&builder);
    mesh = MeshBuilder_Build(&builder);
    MeshBuilder_Free(&builder);

    return mesh;
}

static void DrawCementMesh(Mesh mesh, Material material)
{
    if (mesh.vertexCount > 0 && mesh.triangleCount > 0)
        DrawMesh(mesh, material, MatrixIdentity());
}

static void UnloadCementMesh(Mesh *mesh)
{
    if (mesh == NULL || mesh->vertexCount <= 0)
        return;

    UnloadMesh(*mesh);
    *mesh = (Mesh){0};
}

CementIndustry CreateCementIndustry(Vector3 position, float rotationY)
{
    CementIndustry industry = {0};

    industry.position = position;
    industry.rotationY = rotationY;

    industry.mainMesh      = BuildCementMesh(BuildMainProductionGeometry);
    industry.storageMesh   = BuildCementMesh(BuildStorageGeometry);
    industry.buildingsMesh = BuildCementMesh(BuildBuildingGeometry);
    industry.equipmentMesh = BuildCementMesh(BuildEquipmentGeometry);
    industry.boundaryMesh  = BuildCementMesh(BuildBoundaryGeometry);

    industry.loaded =
        industry.mainMesh.vertexCount > 0 &&
        industry.storageMesh.vertexCount > 0 &&
        industry.buildingsMesh.vertexCount > 0 &&
        industry.equipmentMesh.vertexCount > 0 &&
        industry.boundaryMesh.vertexCount > 0;

    if (!industry.loaded)
    {
        UnloadCementMesh(&industry.mainMesh);
        UnloadCementMesh(&industry.storageMesh);
        UnloadCementMesh(&industry.buildingsMesh);
        UnloadCementMesh(&industry.equipmentMesh);
        UnloadCementMesh(&industry.boundaryMesh);
    }

    return industry;
}

void DrawCementIndustry(const CementIndustry *industry)
{
    if (industry == NULL || !industry->loaded)
        return;

    static Material defaultMaterial;
    static bool materialInitialized = false;

    if (!materialInitialized)
    {
        defaultMaterial = LoadMaterialDefault();
        materialInitialized = true;
    }

    rlPushMatrix();
    rlTranslatef(industry->position.x, industry->position.y, industry->position.z);
    rlRotatef(industry->rotationY * RAD2DEG, 0.0f, 1.0f, 0.0f);

    DrawCementMesh(industry->mainMesh,      defaultMaterial);
    DrawCementMesh(industry->storageMesh,   defaultMaterial);
    DrawCementMesh(industry->buildingsMesh, defaultMaterial);
    DrawCementMesh(industry->equipmentMesh, defaultMaterial);
    DrawCementMesh(industry->boundaryMesh,  defaultMaterial);

    rlPopMatrix();
}

void UnloadCementIndustry(CementIndustry *industry)
{
    if (industry == NULL)
        return;

    UnloadCementMesh(&industry->mainMesh);
    UnloadCementMesh(&industry->storageMesh);
    UnloadCementMesh(&industry->buildingsMesh);
    UnloadCementMesh(&industry->equipmentMesh);
    UnloadCementMesh(&industry->boundaryMesh);

    industry->loaded = false;
}


/* ============================================================
   MAIN PRODUCTION GEOMETRY
   ============================================================ */

static void BuildMainProductionGeometry(MeshBuilder *builder)
{
    /* --------------------------------------------------------
       Main production complex
       -------------------------------------------------------- */

    MeshBuilder_AddBox(
        builder,
        0.0f, 10.0f, 20.0f,
        60.0f, 20.0f, 38.0f,
        CEM_FLOOR,
        0.0f
    );

    MeshBuilder_AddBox(
        builder,
        0.0f, 21.0f, 20.0f,
        63.0f, 2.0f, 41.0f,
        CEM_CARPETBLUE,
        0.0f
    );


    /* --------------------------------------------------------
       Secondary production hall
       -------------------------------------------------------- */

    MeshBuilder_AddBox(
        builder,
        35.0f, 8.0f, 45.0f,
        30.0f, 16.0f, 24.0f,
        CEM_CONCRETE,
        0.0f
    );


    /* --------------------------------------------------------
       Processing tower
       -------------------------------------------------------- */

    MeshBuilder_AddBox(
        builder,
        -25.0f, 25.0f, 30.0f,
        16.0f, 50.0f, 16.0f,
        CEM_CONCRETE,
        0.0f
    );

    MeshBuilder_AddBox(
        builder,
        -25.0f, 51.0f, 30.0f,
        19.0f, 3.0f, 19.0f,
        CEM_METAL,
        0.0f
    );


    /* --------------------------------------------------------
       Raw material crusher
       -------------------------------------------------------- */

    MeshBuilder_AddBox(
        builder,
        -45.0f, 6.0f, 25.0f,
        20.0f, 12.0f, 20.0f,
        CEM_STONE,
        0.0f
    );

    MeshBuilder_AddCylinder(
        builder,
        -45.0f, 15.0f, 25.0f,
        6.0f, 18.0f, 6.0f,
        CEM_METAL
    );
}


/* ============================================================
   STORAGE GEOMETRY
   ============================================================ */

static void AddCementSilo(MeshBuilder *builder, float x, float z)
{
    MeshBuilder_AddCylinder(builder, x, 28.0f - CEMENT_SILO_Y_OFFSET, z+43, 11.0f, 28.0f, 11.0f, CEM_METAL);
    MeshBuilder_AddCone(builder, x, 44.3f - CEMENT_SILO_Y_OFFSET, z+43, 12.0f, 5.0f, 12.0f, CEM_METAL);
}

static void AddCementTank(MeshBuilder *builder, float x, float z)
{
    MeshBuilder_AddCylinder(builder, x, 8.0f, z, 6.0f, 8.0f, 6.0f, CEM_METAL);
    MeshBuilder_AddCone(builder, x, 13.0f, z, 6.5f, 3.0f, 6.5f, CEM_METAL);
}

static void AddCementPallet(MeshBuilder *builder, float x, float z)
{
    MeshBuilder_AddBox(builder, x, 0.8f, z, 6.0f, 1.5f, 5.0f, CEM_WOOD, 0.0f);
    MeshBuilder_AddBox(builder, x, 2.5f, z, 5.5f, 2.0f, 4.5f, CEM_CONCRETE, 0.0f);
}

static void BuildStorageGeometry(MeshBuilder *builder)
{
    static const float siloX[] = { 38.0f, 63.0f };
    static const float siloZ[] = { -10.0f, 18.0f, 46.0f };
    static const float tankZ[] = { -20.0f, -5.0f, 10.0f };
    static const float palletX[] = { 25.0f, 40.0f, 55.0f, 70.0f };
    static const float palletZ[] = { 100.0f, 115.0f };

    for (int x = 0; x < 2; x++)
        for (int z = 0; z < 3; z++)
            AddCementSilo(builder, siloX[x]-130, siloZ[z] );

    
    for (int i = 0; i < 3; i++)
        AddCementTank(builder, 105.0f, tankZ[i]);

    /* Raw material storage yard. */
    MeshBuilder_AddBox(builder, -35.0f, 0.2f, -38.0f, 100.0f, 0.4f, 60.0f, CEM_HALL, 0.0f);
    MeshBuilder_AddBox(builder, -65.0f, 5.0f, -48.0f, 22.0f, 10.0f, 12.0f, CEM_CONCRETE, 0.0f);
    MeshBuilder_AddBox(builder, -35.0f, 4.0f, -48.0f, 20.0f, 8.0f, 12.0f, CEM_CONCRETE, 0.0f);
   MeshBuilder_AddBox(builder, -5.0f, 6.0f, -48.0f, 24.0f, 12.0f, 12.0f, CEM_CONCRETE, 0.0f);

    /* Dispatch yard / loading platform. */
    MeshBuilder_AddBox(builder, 55.0f, 0.2f, 105.0f, 70.0f, 0.4f, 38.0f, CEM_HALL, 0.0f);
    MeshBuilder_AddBox(builder, 55.0f, 2.0f, 90.0f, 55.0f, 4.0f, 5.0f, CEM_METAL, 0.0f);

    for (int z = 0; z < 2; z++)
        for (int x = 0; x < 4; x++)
            AddCementPallet(builder, palletX[x], palletZ[z]);
}


/* ============================================================
   BUILDING GEOMETRY
   ============================================================ */

static void BuildBuildingGeometry(MeshBuilder *builder)
{
    /* Bagging / packaging building */
    MeshBuilder_AddBox(
        builder,
        8.0f, 9.0f, 58.0f,
        38.0f, 18.0f, 25.0f,
        CEM_CONCRETE, 0.0f
    );

    MeshBuilder_AddBox(
        builder,
        8.0f, 19.0f, 58.0f,
        41.0f, 2.0f, 28.0f,
        CEM_CONCRETE, 0.0f
    );

    /* Bagging towers */
    MeshBuilder_AddBox(
        builder,
        -5.0f, 43.0f, 58.0f,
        8.0f, 100.0f, 8.0f,
        CEM_STONE, 0.0f
    );

    MeshBuilder_AddBox(
        builder,
        20.0f, 43.0f, 58.0f,
        8.0f, 100.0f, 8.0f,
        CEM_STONE, 0.0f
    );

    /* Cement loading bay */
    MeshBuilder_AddBox(
        builder,
        2.0f, 80.0f, 78.0f,
        50.0f, 180.0f, 30.0f,
        CEM_DARK_CYAN_BLUE, 0.0f
    );

    /* Cement warehouse */
    MeshBuilder_AddBox(
        builder,
        60.0f, 9.0f, 72.0f,
        40.0f, 18.0f, 32.0f,
        CEM_CEILING, 0.0f
    );

    MeshBuilder_AddBox(
        builder,
        60.0f, 19.0f, 72.0f,
        43.0f, 2.0f, 35.0f,
        CEM_CUSHION, 0.0f
    );

    /* Administration building */
    MeshBuilder_AddBox(
        builder,
        82.0f, 5.0f, -45.0f,
        28.0f, 10.0f, 20.0f,
        CEM_APRON, 0.0f
    );

    MeshBuilder_AddBox(
        builder,
        82.0f, 11.0f, -45.0f,
        31.0f, 2.0f, 23.0f,
        CEM_CARPETBLUE, 0.0f
    );

    /* Lab / control room */
    MeshBuilder_AddBox(
        builder,
        82.0f, 5.0f, -15.0f,
        22.0f, 10.0f, 18.0f,
        CEM_CONCRETE, 0.0f
    );
}


/* ============================================================
   INDUSTRIAL EQUIPMENT GEOMETRY
   ============================================================ */

static void AddCementConveyor(MeshBuilder *builder, float x, float y, float z, float length)
{
    MeshBuilder_AddBox(builder, x, y + 4.0f, z, length, 2.0f, 4.0f, CEM_METAL, 0.0f);
    MeshBuilder_AddBox(builder, x, y,        z, length, 8.0f, 1.4f, CEM_METAL, 0.0f);
}

static void BuildEquipmentGeometry(MeshBuilder *builder)
{

    /* Horizontal process pipes.
       AddPipe() uses rotZ to rotate its local Y axis. */
   //pipe1
    MeshBuilder_AddPipe(
        builder,
        17.0f, 120.0f, 35.0f, //pos
        2.0f, 130.0f, PI / 2.0f,
        CEM_CUSHION
    );

//pipe2
    MeshBuilder_AddPipe(
        builder,
        17.0f, 75.0f, 35.0f, //pos
         2.0f,  130.0f, PI / 2.0f,
        CEM_CUSHION
    );

//pipe3
    MeshBuilder_AddPipe(
        builder,
        17.0f, 45.0f, 35.0f,
        2.0f, 130.0f, PI / 2.0f,
        CEM_CUSHION
    );

//pipe4
    MeshBuilder_AddPipe(
        builder,
        80.0f, 60.0f, 35.0f, //pos
        1.5f, 120.0f,
        2*PI / 2.0f,
        CEM_CUSHION
    );

//pipe5
    MeshBuilder_AddPipe(
        builder,
        -48.0f, 60.0f, 35.0f, //pos
        1.5f, 120.0f,
        2*PI / 2.0f,
        CEM_CUSHION
    );
/* Crusher */
    MeshBuilder_AddBox(
        builder,
        -45.0f, 6.0f, 25.0f,
        20.0f, 12.0f, 20.0f,
        CEM_STONE, 0.0f
    );

    MeshBuilder_AddCylinder(
        builder,
        -45.0f, 15.0f, 25.0f,
        6.0f, 18.0f, 6.0f,
        CEM_METAL
    );
}


/* ============================================================
   BOUNDARY GEOMETRY
   ============================================================ */

static void BuildBoundaryGeometry(MeshBuilder *builder)
{
    /* Front */
    MeshBuilder_AddBox(
        builder,
        0.0f, 4.0f, -70.0f,
        225.0f, 8.0f, 1.0f,
        CEM_METAL, 0.0f
    );

    /* Back */
    MeshBuilder_AddBox(
        builder,
        0.0f, 4.0f, 130.0f,
        225.0f, 8.0f, 1.0f,
        CEM_METAL, 0.0f
    );

    /* Left */
    MeshBuilder_AddBox(
        builder,
        -110.0f, 4.0f, 33.0f,
        1.0f, 8.0f, 190.0f,
        CEM_METAL, 0.0f
    );

    /* Right */
    MeshBuilder_AddBox(
        builder,
        115.0f, 4.0f, 33.0f,
        1.0f, 8.0f, 190.0f,
        CEM_METAL, 0.0f
    );

    /* Entry gate */
    MeshBuilder_AddBox(
        builder,
        0.0f, 5.0f, -70.0f,
        20.0f, 10.0f, 2.0f,
        CEM_METAL, 0.0f
    );

    /* Gate towers */
    MeshBuilder_AddBox(
        builder,
        -12.0f, 8.0f, -70.0f,
        3.0f, 16.0f, 3.0f,
        CEM_CONCRETE, 0.0f
    );

    MeshBuilder_AddBox(
        builder,
        12.0f, 8.0f, -70.0f,
        3.0f, 16.0f, 3.0f,
        CEM_CONCRETE, 0.0f
    );
}
