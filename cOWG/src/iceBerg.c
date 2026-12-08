#include "iceBerg.h"
#include "raymath.h"
#include <math.h>
#include <stdlib.h>

#define ICEBERG_TEXTURE_PATH   "../assets/snowy.png"
#define ICEBERG_TEXTURE_REPEAT 12.0f

//-----------------------------------------------------------------------------
// Height field (equivalent to the JS mountainHeight(lx, lz, size))
//-----------------------------------------------------------------------------
static float IceBergHeightAtLocal(float lx, float lz, float size)
{
    float half = size * 0.5f;
    float nx = lx / half;
    float nz = lz / half;

    float distance = sqrtf(nx * nx + nz * nz);

    //-----------------------------------------------------------
    // GREEN VALLEY
    // Lower center, higher toward mountain walls.
    //-----------------------------------------------------------
    float valleyX = lx / 330.0f;
    float valleyZ = lz / 360.0f;

    float valleyMask = expf(-(valleyX * valleyX + valleyZ * valleyZ));

    float mountainRadius = 0.68f;
    float ringDistance = fabsf(distance - mountainRadius);
    float ring = expf(-(ringDistance * ringDistance) / 0.055f);

    float angle = atan2f(nz, nx);

    float peaks = 0.0f;
    const int peakCount = 10;
    for (int i = 0; i < peakCount; i++)
    {
        float peakAngle = ((float)i / (float)peakCount) * 2.0f * PI;

        float angleDifference = fabsf(angle - peakAngle);
        if (angleDifference > PI) angleDifference = 2.0f * PI - angleDifference;

        float angular = expf(-(angleDifference * angleDifference) / 0.10f);
        peaks += angular;
    }
    peaks /= 2.2f;

    //-----------------------------------------------------------
    // MOUNTAIN HEIGHT
    //-----------------------------------------------------------
    float height = ring * (95.0f + peaks * 95.0f);

    //-----------------------------------------------------------
    // SECONDARY RIDGES
    // Gives the mountains less of a perfect ring shape.
    //-----------------------------------------------------------
    float ridgeNoise = sinf(lx * 0.018f) * cosf(lz * 0.015f);
    height += ring * ridgeNoise * 18.0f;

    height *= 1.0f - valleyMask * 0.92f;

    //-----------------------------------------------------------
    // SMALL VALLEY UNDULATIONS
    //-----------------------------------------------------------
    if (valleyMask > 0.05f)
    {
        height += sinf(lx * 0.025f) * cosf(lz * 0.021f) * 2.5f * valleyMask;
    }

    //-----------------------------------------------------------
    // OUTER EDGE FADE
    // Mountains smoothly return to the normal world around the edge.
    //-----------------------------------------------------------
    float edgeFade = Clamp((1.0f - distance) / 0.12f, 0.0f, 1.0f);
    height *= edgeFade;

    return (height > 0.0f) ? height : 0.0f;
}

//-----------------------------------------------------------------------------
// Vertex colors (green valley / dark mountain slopes / snowy peaks)
//-----------------------------------------------------------------------------
static Color IceBergLerpColor(Color a, Color b, float t)
{
    if (t < 0.0f) t = 0.0f;
    if (t > 1.0f) t = 1.0f;

    Color result;
    result.r = (unsigned char)(a.r + ((float)b.r - (float)a.r) * t);
    result.g = (unsigned char)(a.g + ((float)b.g - (float)a.g) * t);
    result.b = (unsigned char)(a.b + ((float)b.b - (float)a.b) * t);
    result.a = 255;
    return result;
}

static Color IceBergColorForVertex(float y, float lx, float lz)
{
    static const Color green      = { 0x4c, 0x8a, 0x3b, 255 };
    static const Color darkGreen  = { 0x35, 0x5c, 0x32, 255 };
    static const Color rock       = { 0x5d, 0x62, 0x5c, 255 };
    static const Color snow       = { 0xf1, 0xf4, 0xf2, 255 };
    static const Color snowShadow = { 0xcb, 0xd3, 0xd2, 255 };

    if (y < 8.0f)
    {
        // GREEN VALLEY
        float variation = sinf(lx * 0.03f) * cosf(lz * 0.025f);
        return darkGreen;
    }
    else if (y < 55.0f)
    {
        // LOWER MOUNTAIN
        return rock;
    }
    else if (y < 90.0f)
    {
        // UPPER MOUNTAIN
        return IceBergLerpColor(rock, snow, (y - 55.0f) / 35.0f);
    }
    else
    {
        // SNOW CAP
        float t = (GetRandomValue(0, 1000) / 1000.0f) * 0.25f;
        return IceBergLerpColor(snow, snowShadow, t);
    }
}

//-----------------------------------------------------------------------------
// Smooth per-vertex normals (equivalent to geometry.computeVertexNormals()).
// GenMeshPlane's normals are all "up"; once we displace vertices by height
// they need to be recomputed from the actual triangle faces or lighting
// will look completely flat/wrong.
//-----------------------------------------------------------------------------
static void IceBergRecomputeNormals(Mesh *mesh)
{
    for (int i = 0; i < mesh->vertexCount * 3; i++) mesh->normals[i] = 0.0f;

    bool indexed = (mesh->indices != NULL);
    int triCount = indexed ? mesh->triangleCount : (mesh->vertexCount / 3);

    for (int t = 0; t < triCount; t++)
    {
        int i0, i1, i2;
        if (indexed)
        {
            i0 = mesh->indices[t * 3 + 0];
            i1 = mesh->indices[t * 3 + 1];
            i2 = mesh->indices[t * 3 + 2];
        }
        else
        {
            i0 = t * 3 + 0;
            i1 = t * 3 + 1;
            i2 = t * 3 + 2;
        }

        Vector3 v0 = { mesh->vertices[i0 * 3 + 0], mesh->vertices[i0 * 3 + 1], mesh->vertices[i0 * 3 + 2] };
        Vector3 v1 = { mesh->vertices[i1 * 3 + 0], mesh->vertices[i1 * 3 + 1], mesh->vertices[i1 * 3 + 2] };
        Vector3 v2 = { mesh->vertices[i2 * 3 + 0], mesh->vertices[i2 * 3 + 1], mesh->vertices[i2 * 3 + 2] };

        Vector3 faceNormal = Vector3Normalize(
            Vector3CrossProduct(Vector3Subtract(v1, v0), Vector3Subtract(v2, v0)));

        mesh->normals[i0 * 3 + 0] += faceNormal.x;
        mesh->normals[i0 * 3 + 1] += faceNormal.y;
        mesh->normals[i0 * 3 + 2] += faceNormal.z;

        mesh->normals[i1 * 3 + 0] += faceNormal.x;
        mesh->normals[i1 * 3 + 1] += faceNormal.y;
        mesh->normals[i1 * 3 + 2] += faceNormal.z;

        mesh->normals[i2 * 3 + 0] += faceNormal.x;
        mesh->normals[i2 * 3 + 1] += faceNormal.y;
        mesh->normals[i2 * 3 + 2] += faceNormal.z;
    }

    for (int i = 0; i < mesh->vertexCount; i++)
    {
        Vector3 n = { mesh->normals[i * 3 + 0], mesh->normals[i * 3 + 1], mesh->normals[i * 3 + 2] };
        n = Vector3Normalize(n);
        mesh->normals[i * 3 + 0] = n.x;
        mesh->normals[i * 3 + 1] = n.y;
        mesh->normals[i * 3 + 2] = n.z;
    }
}

//-----------------------------------------------------------------------------
// Create
//-----------------------------------------------------------------------------
IceBergRegion CreateIceBergRegion(float centerX, float centerZ, float size, int segments)
{
    if (size <= 0.0f) size = ICEBERG_DEFAULT_SIZE;
    if (segments <= 0) segments = ICEBERG_DEFAULT_SEGMENTS;

    IceBergRegion region = { 0 };
    region.center   = (Vector3){ centerX, 0.0f, centerZ };
    region.size     = size;
    region.segments = segments;

    //-----------------------------
// Terrain geometry
//-----------------------------
Mesh mesh = { 0 };

int vertsPerSide = segments + 1;

mesh.vertexCount   = vertsPerSide * vertsPerSide;
mesh.triangleCount = segments * segments * 2;

mesh.vertices  = (float *)MemAlloc(mesh.vertexCount * 3 * sizeof(float));
mesh.texcoords = (float *)MemAlloc(mesh.vertexCount * 2 * sizeof(float));
mesh.normals   = (float *)MemAlloc(mesh.vertexCount * 3 * sizeof(float));
mesh.colors    = (unsigned char *)MemAlloc(mesh.vertexCount * 4);
mesh.indices   = (unsigned short *)MemAlloc(mesh.triangleCount * 3 * sizeof(unsigned short));

int v = 0;
int t = 0;

for (int z = 0; z <= segments; z++)
{
    for (int x = 0; x <= segments; x++)
    {
        float u = (float)x / (float)segments;
        float w = (float)z / (float)segments;

        float lx = (u - 0.5f) * size;
        float lz = (w - 0.5f) * size;

        float y = IceBergHeightAtLocal(lx, lz, size);

        mesh.vertices[v*3 + 0] = lx;
        mesh.vertices[v*3 + 1] = y;
        mesh.vertices[v*3 + 2] = lz;

        mesh.texcoords[v*2 + 0] = u * ICEBERG_TEXTURE_REPEAT;
        mesh.texcoords[v*2 + 1] = w * ICEBERG_TEXTURE_REPEAT;

        Color c = IceBergColorForVertex(y, lx, lz);

        mesh.colors[v*4 + 0] = c.r;
        mesh.colors[v*4 + 1] = c.g;
        mesh.colors[v*4 + 2] = c.b;
        mesh.colors[v*4 + 3] = 255;

        v++;
    }
}

for (int z = 0; z < segments; z++)
{
    for (int x = 0; x < segments; x++)
    {
        int a = z * vertsPerSide + x;
        int b = a + 1;
        int c = a + vertsPerSide;
        int d = c + 1;

        mesh.indices[t++] = a;
        mesh.indices[t++] = c;
        mesh.indices[t++] = b;

        mesh.indices[t++] = b;
        mesh.indices[t++] = c;
        mesh.indices[t++] = d;
    }
}

IceBergRecomputeNormals(&mesh);

UploadMesh(&mesh, false);

region.mesh = mesh;
    //-----------------------------
    // Terrain material
    //-----------------------------
    Texture2D snowTexture = LoadTexture(ICEBERG_TEXTURE_PATH);
    SetTextureWrap(snowTexture, TEXTURE_WRAP_REPEAT);

    Material material = LoadMaterialDefault();
    material.maps[MATERIAL_MAP_DIFFUSE].texture = snowTexture;
    region.material = material;

    return region;
}

//-----------------------------------------------------------------------------
// Draw
//-----------------------------------------------------------------------------
void DrawIceBergRegion(const IceBergRegion *region)
{
    // Lifts the mesh clear of the flat ground plane to prevent z-fighting
    // (see ICEBERG_SURFACE_OFFSET). IceBergGetHeightAt() adds the same
    // offset, so collision always matches what's actually drawn.
    Matrix transform = MatrixTranslate(region->center.x, ICEBERG_SURFACE_OFFSET, region->center.z);
    DrawMesh(region->mesh, region->material, transform);
}

//-----------------------------------------------------------------------------
// Height lookup (equivalent to group.userData.getHeightAt)
//-----------------------------------------------------------------------------
float IceBergGetHeightAt(const IceBergRegion *region, float worldX, float worldZ)
{
    float lx = worldX - region->center.x;
    float lz = worldZ - region->center.z;
    float half = region->size * 0.5f;

    if (lx < -half || lx > half || lz < -half || lz > half) return 0.0f;

    // + ICEBERG_SURFACE_OFFSET to match the mesh's actual drawn elevation
    // (see DrawIceBergRegion). Without this, the player/props would sit
    // ICEBERG_SURFACE_OFFSET units below the mountain surface they can see.
    return IceBergHeightAtLocal(lx, lz, region->size) + ICEBERG_SURFACE_OFFSET;
}

//-----------------------------------------------------------------------------
// Unload
//-----------------------------------------------------------------------------
void UnloadIceBergRegion(IceBergRegion *region)
{
    UnloadMesh(region->mesh);
    UnloadMaterial(region->material); // also frees the snow texture it owns
}
