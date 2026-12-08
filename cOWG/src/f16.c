#include "f16.h"
#include "raymath.h"
#include "rlgl.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>

#ifndef PI
#define PI 3.14159265358979323846f
#endif

// ---------------------------------------------------------------------
// MATERIALS -- sourced from mat.js
// ---------------------------------------------------------------------
static const Color DARK_COLOR     = (Color){ 41,  45,  48,  255 }; // darkMat: 0x292d30
static const Color f16CHROME_COLOR   = (Color){ 188, 188, 188, 255 }; // gearMat = chromeMat: 0xbcbcbc
static const Color f16BLACK_COLOR    = (Color){ 17,  17,  17,  255 }; // engineMat = blackMat: 0x111111
static const Color WING_COLOR     = (Color){ 41,  41,  41,  255 }; // wingMat = Mat.roadMat: 0x292929
static const Color MISSILE_COLOR  = (Color){ 216, 216, 216, 255 }; // missileMat = Mat.floorMat: 0xd8d8d8
static const Color BODY_COLOR     = (Color){ 75,  81,  85,  255 }; // fighterJetBodyMat: 0x4b5155
static const Color COCKPIT_COLOR  = (Color){ 23,  43,  54,  209 }; // cockpitMat: 0x172b36, opacity 0.82

F16 CreateF16(Vector3 position, float rotationY)
{
    F16 jet = { 0 };
    jet.position  = position;
    jet.rotationY = rotationY;
    return jet;
}

typedef struct { float x, y; } F16Vec2f;

// ---------------------------------------------------------------------
// Growable vertex buffer used only at bake time (not per frame).
// ---------------------------------------------------------------------
typedef struct {
    float *positions; // 3 floats/vertex
    float *normals;    // 3 floats/vertex
    unsigned char *colors; // 4 bytes/vertex
    int count;
    int capacity;
} F16MeshBuilder;

static void f16MbInit(F16MeshBuilder *mb) { memset(mb, 0, sizeof(*mb)); }

static void f16MbReserve(F16MeshBuilder *mb, int extraVerts)
{
    if (mb->count + extraVerts <= mb->capacity) return;
    int newCap = (mb->capacity == 0) ? 512 : mb->capacity * 2;
    while (newCap < mb->count + extraVerts) newCap *= 2;
    mb->positions = (float *)realloc(mb->positions, (size_t)newCap * 3 * sizeof(float));
    mb->normals   = (float *)realloc(mb->normals,   (size_t)newCap * 3 * sizeof(float));
    mb->colors    = (unsigned char *)realloc(mb->colors, (size_t)newCap * 4 * sizeof(unsigned char));
    mb->capacity  = newCap;
}

static void f16MbPushVertex(F16MeshBuilder *mb, Vector3 p, Vector3 n, Color c)
{
    f16MbReserve(mb, 1);
    int i = mb->count;
    mb->positions[i*3+0] = p.x; mb->positions[i*3+1] = p.y; mb->positions[i*3+2] = p.z;
    mb->normals[i*3+0]   = n.x; mb->normals[i*3+1]   = n.y; mb->normals[i*3+2]   = n.z;
    mb->colors[i*4+0] = c.r; mb->colors[i*4+1] = c.g; mb->colors[i*4+2] = c.b; mb->colors[i*4+3] = c.a;
    mb->count++;
}

// Pushes one triangle, deriving a flat face normal from the (already
// fully transformed) vertex positions -- no separate normal-matrix
// math needed, even for the cockpit's non-uniform scale.
static void f16MbPushTri(F16MeshBuilder *mb, Vector3 a, Vector3 b, Vector3 c, Color color)
{
    Vector3 n = Vector3Normalize(Vector3CrossProduct(Vector3Subtract(b, a), Vector3Subtract(c, a)));
    f16MbPushVertex(mb, a, n, color);
    f16MbPushVertex(mb, b, n, color);
    f16MbPushVertex(mb, c, n, color);
}

// Rotate-then-translate helper matching the rlTranslatef(...) followed
// by rlRotatef(...) call order used throughout the original JS/rlgl
// code (rotation is applied to the local point first, then the group
// is translated into place). rotZ is applied before rotX, matching the
// stacking order of the two rlRotatef() calls in drawLandingGear().
static Vector3 f16ApplyRT(Vector3 v, float rotXRad, float rotZRad, Vector3 translate)
{
    if (rotZRad != 0.0f) v = Vector3RotateByAxisAngle(v, (Vector3){ 0, 0, 1 }, rotZRad);
    if (rotXRad != 0.0f) v = Vector3RotateByAxisAngle(v, (Vector3){ 1, 0, 0 }, rotXRad);
    return Vector3Add(v, translate);
}

// ---------------------------------------------------------------------
// F16Axis-aligned cylinder/cone generator (covers every cylinder in this
// model -- fuselage/nose/nozzle/exhaust run along X, gear struts along
// Y, gear wheels along Z).
// ---------------------------------------------------------------------
typedef enum { F16_AXIS_X, F16_AXIS_Y, F16_AXIS_Z } F16Axis;

static Vector3 f16AxisPoint(F16Axis axis, float along, float b, float c)
{
    switch (axis)
    {
        case F16_AXIS_X: return (Vector3){ along, b, c };
        case F16_AXIS_Y: return (Vector3){ b, along, c };
        default:     return (Vector3){ b, c, along };
    }
}

static void f16AddCylinderAxis(F16MeshBuilder *mb, F16Axis axis, float a1, float a2, float ofsB, float ofsC,
                             float r1, float r2, int sides, Color color)
{
    for (int i = 0; i < sides; i++)
    {
        float t0 = (float)i / sides * 2.0f * PI;
        float t1 = (float)(i + 1) / sides * 2.0f * PI;
        float c0 = cosf(t0), s0 = sinf(t0);
        float c1 = cosf(t1), s1 = sinf(t1);

        Vector3 p0a = f16AxisPoint(axis, a1, ofsB + r1 * c0, ofsC + r1 * s0);
        Vector3 p0b = f16AxisPoint(axis, a1, ofsB + r1 * c1, ofsC + r1 * s1);
        Vector3 p1a = f16AxisPoint(axis, a2, ofsB + r2 * c0, ofsC + r2 * s0);
        Vector3 p1b = f16AxisPoint(axis, a2, ofsB + r2 * c1, ofsC + r2 * s1);

        // Wound so the face normal points outward (away from the axis) --
        // otherwise backface culling drops these and the cylinder reads
        // as see-through.
        f16MbPushTri(mb, p0a, p1b, p1a, color);
        f16MbPushTri(mb, p0a, p0b, p1b, color);
    }

    // End caps -- kept for correctness even where hidden by adjoining
    // parts; baked once, so a few extra triangles cost nothing at
    // runtime (unlike the old per-frame regeneration).
    if (r1 > 0.0f)
    {
        Vector3 center = f16AxisPoint(axis, a1, ofsB, ofsC);
        for (int i = 0; i < sides; i++)
        {
            float t0 = (float)i / sides * 2.0f * PI;
            float t1 = (float)(i + 1) / sides * 2.0f * PI;
            Vector3 a = f16AxisPoint(axis, a1, ofsB + r1 * cosf(t0), ofsC + r1 * sinf(t0));
            Vector3 b = f16AxisPoint(axis, a1, ofsB + r1 * cosf(t1), ofsC + r1 * sinf(t1));
            f16MbPushTri(mb, center, b, a, color);
        }
    }
    if (r2 > 0.0f)
    {
        Vector3 center = f16AxisPoint(axis, a2, ofsB, ofsC);
        for (int i = 0; i < sides; i++)
        {
            float t0 = (float)i / sides * 2.0f * PI;
            float t1 = (float)(i + 1) / sides * 2.0f * PI;
            Vector3 a = f16AxisPoint(axis, a2, ofsB + r2 * cosf(t0), ofsC + r2 * sinf(t0));
            Vector3 b = f16AxisPoint(axis, a2, ofsB + r2 * cosf(t1), ofsC + r2 * sinf(t1));
            f16MbPushTri(mb, center, a, b, color);
        }
    }
}

static void f16AddBoxAA(F16MeshBuilder *mb, Vector3 center, float w, float h, float d, Color color)
{
    float hw = w * 0.5f, hh = h * 0.5f, hd = d * 0.5f;
    Vector3 p[8] = {
        { center.x-hw, center.y-hh, center.z-hd }, { center.x+hw, center.y-hh, center.z-hd },
        { center.x+hw, center.y+hh, center.z-hd }, { center.x-hw, center.y+hh, center.z-hd },
        { center.x-hw, center.y-hh, center.z+hd }, { center.x+hw, center.y-hh, center.z+hd },
        { center.x+hw, center.y+hh, center.z+hd }, { center.x-hw, center.y+hh, center.z+hd },
    };
    int faces[6][4] = {
        {0,1,2,3}, {5,4,7,6}, {4,0,3,7}, {1,5,6,2}, {4,5,1,0}, {3,2,6,7},
    };
    for (int f = 0; f < 6; f++)
    {
        Vector3 a = p[faces[f][0]], b = p[faces[f][1]], c = p[faces[f][2]], d2 = p[faces[f][3]];
        f16MbPushTri(mb, a, b, c, color);
        f16MbPushTri(mb, a, c, d2, color);
    }
}

// UV sphere, matching DrawSphereEx(center, radius, rings, slices) plus
// a non-uniform post-scale (used for the flattened cockpit canopy).
static void f16AddSphere(F16MeshBuilder *mb, Vector3 center, float radius, Vector3 scale, int rings, int slices, Color color)
{
    for (int i = 0; i < rings; i++)
    {
        float lat0 = PI * (-0.5f + (float)i / rings);
        float lat1 = PI * (-0.5f + (float)(i + 1) / rings);
        float y0 = sinf(lat0), r0 = cosf(lat0);
        float y1 = sinf(lat1), r1c = cosf(lat1);

        for (int j = 0; j < slices; j++)
        {
            float lon0 = 2.0f * PI * (float)j / slices;
            float lon1 = 2.0f * PI * (float)(j + 1) / slices;
            float x00 = cosf(lon0) * r0, z00 = sinf(lon0) * r0;
            float x01 = cosf(lon1) * r0, z01 = sinf(lon1) * r0;
            float x10 = cosf(lon0) * r1c, z10 = sinf(lon0) * r1c;
            float x11 = cosf(lon1) * r1c, z11 = sinf(lon1) * r1c;

            Vector3 p00 = { center.x + x00*radius*scale.x, center.y + y0*radius*scale.y, center.z + z00*radius*scale.z };
            Vector3 p01 = { center.x + x01*radius*scale.x, center.y + y0*radius*scale.y, center.z + z01*radius*scale.z };
            Vector3 p10 = { center.x + x10*radius*scale.x, center.y + y1*radius*scale.y, center.z + z10*radius*scale.z };
            Vector3 p11 = { center.x + x11*radius*scale.x, center.y + y1*radius*scale.y, center.z + z11*radius*scale.z };

            f16MbPushTri(mb, p00, p10, p11, color);
            f16MbPushTri(mb, p00, p11, p01, color);
        }
    }
}

// Extruded 2D shape (wings / tailplanes / vertical fin). Kept
// deliberately double-sided (both windings), same as the original --
// but baked once now instead of doubling DrawTriangle3D calls every
// frame.
static void f16AddExtrudedShape(F16MeshBuilder *mb, const F16Vec2f *pts, int count, float depth, Color color,
                              float rotXRad, Vector3 translate)
{
    float h = depth * 0.5f;

    for (int i = 1; i < count - 1; i++)
    {
        Vector3 v0 = f16ApplyRT((Vector3){ pts[0].x,   pts[0].y,   h }, rotXRad, 0.0f, translate);
        Vector3 v1 = f16ApplyRT((Vector3){ pts[i].x,   pts[i].y,   h }, rotXRad, 0.0f, translate);
        Vector3 v2 = f16ApplyRT((Vector3){ pts[i+1].x, pts[i+1].y, h }, rotXRad, 0.0f, translate);
        f16MbPushTri(mb, v0, v1, v2, color);
        f16MbPushTri(mb, v0, v2, v1, color);

        Vector3 b0 = f16ApplyRT((Vector3){ pts[0].x,   pts[0].y,   -h }, rotXRad, 0.0f, translate);
        Vector3 b1 = f16ApplyRT((Vector3){ pts[i].x,   pts[i].y,   -h }, rotXRad, 0.0f, translate);
        Vector3 b2 = f16ApplyRT((Vector3){ pts[i+1].x, pts[i+1].y, -h }, rotXRad, 0.0f, translate);
        f16MbPushTri(mb, b0, b2, b1, color);
        f16MbPushTri(mb, b0, b1, b2, color);
    }

    for (int i = 0; i < count; i++)
    {
        int j = (i + 1) % count;
        Vector3 a0 = f16ApplyRT((Vector3){ pts[i].x, pts[i].y,  h }, rotXRad, 0.0f, translate);
        Vector3 a1 = f16ApplyRT((Vector3){ pts[j].x, pts[j].y,  h }, rotXRad, 0.0f, translate);
        Vector3 b0 = f16ApplyRT((Vector3){ pts[i].x, pts[i].y, -h }, rotXRad, 0.0f, translate);
        Vector3 b1 = f16ApplyRT((Vector3){ pts[j].x, pts[j].y, -h }, rotXRad, 0.0f, translate);
        f16MbPushTri(mb, a0, b0, a1, color);
        f16MbPushTri(mb, a1, b0, b1, color);
        f16MbPushTri(mb, a0, a1, b0, color);
        f16MbPushTri(mb, a1, b1, b0, color);
    }
}

static void f16AddWingMesh(F16MeshBuilder *mb, int side, Color color)
{
    const float s = 1.5f;
    F16Vec2f pts[4] = {
        {  2.2f * s, 0.0f      },
        { -0.9f * s, 4.8f * s },
        { -2.4f * s, 4.5f * s },
        { -1.0f * s, 0.7f * s },
    };
    f16AddExtrudedShape(mb, pts, 4, 0.18f * s, color, side * (PI * 0.5f), (Vector3){ 1.0f, 0.0f, 0.15f });
}

static void f16AddTailPlaneMesh(F16MeshBuilder *mb, int side, Color color)
{
    const float s = 1.25f;
    F16Vec2f pts[6] = {
        {  0.80f * s, 0.0f       },
        { -1.80f * s, 2.70f * s },
        { -3.10f * s, 2.55f * s },
        { -3.45f * s, 2.20f * s },
        { -1.25f * s, 0.35f * s },
        { -0.50f * s, 0.0f       },
    };
    f16AddExtrudedShape(mb, pts, 6, 0.16f * s, color, side * (PI * 0.5f), (Vector3){ -4.0f, 0.25f, side * 0.05f });
}

static void f16AddVerticalTailMesh(F16MeshBuilder *mb, Color color)
{
    F16Vec2f pts[4] = { { 0.8f, 0.0f }, { -2.8f, 0.0f }, { -2.8f, 4.2f }, { -1.0f, 4.5f } };
    f16AddExtrudedShape(mb, pts, 4, 0.28f, color, 0.0f, (Vector3){ -4.0f, 0.65f, 0.0f });
}

// createMissile(x,y,z) equivalent -- see original file for the
// geom.js size derivation. scaleMul applies uniformly, matching the
// original rlScalef() call.
static void f16AddMissile(F16MeshBuilder *mb, Vector3 pos, float scaleMul, Color bodyColor, Color finColor)
{
    const int sides = 6;

    #define MP(px,py,pz) ((Vector3){ pos.x + (px)*scaleMul, pos.y + (py)*scaleMul, pos.z + (pz)*scaleMul })

    // body: cylinder along X, r=0.16, x=[-1.2, 1.2]
    for (int i = 0; i < sides; i++)
    {
        float t0 = (float)i/sides*2.0f*PI, t1 = (float)(i+1)/sides*2.0f*PI;
        float y0 = 0.16f*cosf(t0), z0 = 0.16f*sinf(t0);
        float y1 = 0.16f*cosf(t1), z1 = 0.16f*sinf(t1);
        Vector3 a0 = MP(-1.2f,y0,z0), a1 = MP(-1.2f,y1,z1), b0 = MP(1.2f,y0,z0), b1 = MP(1.2f,y1,z1);
        // Same outward-winding fix as the fuselage cylinder.
        f16MbPushTri(mb, a0, b1, b0, bodyColor);
        f16MbPushTri(mb, a0, a1, b1, bodyColor);
    }
    Vector3 bodyBack = MP(-1.2f, 0, 0);
    for (int i = 0; i < sides; i++)
    {
        float t0 = (float)i/sides*2.0f*PI, t1 = (float)(i+1)/sides*2.0f*PI;
        Vector3 a = MP(-1.2f, 0.16f*cosf(t0), 0.16f*sinf(t0));
        Vector3 b = MP(-1.2f, 0.16f*cosf(t1), 0.16f*sinf(t1));
        f16MbPushTri(mb, bodyBack, b, a, bodyColor);
    }

    // nose: cone x=[1.20 (r=0.16), 1.70 (r=0)]
    Vector3 noseTip = MP(1.70f, 0, 0);
    for (int i = 0; i < sides; i++)
    {
        float t0 = (float)i/sides*2.0f*PI, t1 = (float)(i+1)/sides*2.0f*PI;
        Vector3 a = MP(1.20f, 0.16f*cosf(t0), 0.16f*sinf(t0));
        Vector3 b = MP(1.20f, 0.16f*cosf(t1), 0.16f*sinf(t1));
        f16MbPushTri(mb, a, b, noseTip, bodyColor);
    }

    // fin1 + fin2 (fin2 = fin1 shifted +0.25 in z)
    f16AddBoxAA(mb, MP(-0.65f, 0.0f, 0.0f),  0.5f*scaleMul, 0.05f*scaleMul, 0.35f*scaleMul, finColor);
    f16AddBoxAA(mb, MP(-0.65f, 0.0f, 0.25f), 0.5f*scaleMul, 0.05f*scaleMul, 0.35f*scaleMul, finColor);

    #undef MP
}

// createGear(x,z) equivalent -- see original file for the hierarchy
// commentary (strut/wheel end up local to the gear group's transform).
static void f16AddLandingGear(F16MeshBuilder *mb, float gearX, float gearZ, Vector3 groupPos,
                            float rotXRad, float rotZRad, Color gearColor)
{
    const int sides = 6, wheelSides = 8;

    #define GT(x,y,z) f16ApplyRT((Vector3){ x, y, z }, rotXRad, rotZRad, groupPos)

    // strut: vertical cylinder (Y axis), r=0.08, centered y=-1.4, half-height 0.75
    for (int i = 0; i < sides; i++)
    {
        float t0 = (float)i/sides*2.0f*PI, t1 = (float)(i+1)/sides*2.0f*PI;
        float x0 = gearX + 0.08f*cosf(t0), z0 = gearZ + 0.08f*sinf(t0);
        float x1 = gearX + 0.08f*cosf(t1), z1 = gearZ + 0.08f*sinf(t1);
        Vector3 a0 = GT(x0,-2.15f,z0), a1 = GT(x1,-2.15f,z1), b0 = GT(x0,-0.65f,z0), b1 = GT(x1,-0.65f,z1);
        f16MbPushTri(mb, a0, b0, b1, gearColor);
        f16MbPushTri(mb, a0, b1, a1, gearColor);
    }

    // wheel: cylinder axis Z, r=0.35, centered (gearX,-2,gearZ), half-width 0.09
    for (int i = 0; i < wheelSides; i++)
    {
        float t0 = (float)i/wheelSides*2.0f*PI, t1 = (float)(i+1)/wheelSides*2.0f*PI;
        float x0 = gearX + 0.35f*cosf(t0), y0 = -2.0f + 0.35f*sinf(t0);
        float x1 = gearX + 0.35f*cosf(t1), y1 = -2.0f + 0.35f*sinf(t1);
        Vector3 a0 = GT(x0,y0,gearZ-0.09f), a1 = GT(x1,y1,gearZ-0.09f);
        Vector3 b0 = GT(x0,y0,gearZ+0.09f), b1 = GT(x1,y1,gearZ+0.09f);
        f16MbPushTri(mb, a0, b0, b1, f16BLACK_COLOR);
        f16MbPushTri(mb, a0, b1, a1, f16BLACK_COLOR);
    }
    Vector3 capFront = GT(gearX, -2.0f, gearZ + 0.09f);
    Vector3 capBack  = GT(gearX, -2.0f, gearZ - 0.09f);
    for (int i = 0; i < wheelSides; i++)
    {
        float t0 = (float)i/wheelSides*2.0f*PI, t1 = (float)(i+1)/wheelSides*2.0f*PI;
        Vector3 f0 = GT(gearX+0.35f*cosf(t0), -2.0f+0.35f*sinf(t0), gearZ+0.09f);
        Vector3 f1 = GT(gearX+0.35f*cosf(t1), -2.0f+0.35f*sinf(t1), gearZ+0.09f);
        f16MbPushTri(mb, capFront, f0, f1, f16BLACK_COLOR);
        Vector3 b0 = GT(gearX+0.35f*cosf(t0), -2.0f+0.35f*sinf(t0), gearZ-0.09f);
        Vector3 b1 = GT(gearX+0.35f*cosf(t1), -2.0f+0.35f*sinf(t1), gearZ-0.09f);
        f16MbPushTri(mb, capBack, b1, b0, f16BLACK_COLOR);
    }

    #undef GT
}

// ---------------------------------------------------------------------
// Bakes the whole aircraft (everything DrawF16 used to draw per-frame)
// into one Mesh, uploads it, and wraps it in a Model. Called once and
// cached -- see DrawF16().
// Note: geometry here is in raw aircraft-local coordinates. The 0.9
// AIRCRAFT_SCALE and each jet's position/rotationY are NOT baked in --
// they're applied per-instance via DrawModelEx() instead, so this one
// Model can be reused for every F16 regardless of position/heading.
// ---------------------------------------------------------------------
static Model f16BuildModel(void)
{
    F16MeshBuilder mb;
    f16MbInit(&mb);

    // FUSELAGE
    f16AddCylinderAxis(&mb, F16_AXIS_X, -5.5f, 5.5f, 0, 0, 1.15f, 0.65f, 8, BODY_COLOR);
    // NOSE
    f16AddCylinderAxis(&mb, F16_AXIS_X, 5.2f, 9.4f, 0, 0, 0.65f, 0.0f, 8, BODY_COLOR);
    // AIR INTAKE
    f16AddBoxAA(&mb, (Vector3){ 1.5f, -0.6f, 0.0f }, 2.8f, 1.3f, 2.1f, DARK_COLOR);
    // COCKPIT
    f16AddSphere(&mb, (Vector3){ 3.4f, 0.7f, 0.0f }, 1.25f, (Vector3){ 1.2f, 0.45f, 0.48f }, 12, 8, COCKPIT_COLOR);
    // MAIN WINGS
    f16AddWingMesh(&mb, 1, WING_COLOR);
    f16AddWingMesh(&mb, -1, WING_COLOR);
    // HORIZONTAL STABILIZERS
    f16AddTailPlaneMesh(&mb, 1, WING_COLOR);
    f16AddTailPlaneMesh(&mb, -1, WING_COLOR);
    // VERTICAL TAIL / FIN
    f16AddVerticalTailMesh(&mb, WING_COLOR);
    // ENGINE NOZZLE
    f16AddCylinderAxis(&mb, F16_AXIS_X, -5.35f, -6.85f, 0, 0, 1.15f, 1.0f, 8, f16BLACK_COLOR);
    // ENGINE EXHAUST
    f16AddCylinderAxis(&mb, F16_AXIS_X, -6.7f, -7.1f, 0, 0, 0.85f, 0.65f, 8, DARK_COLOR);
    // WEAPONS
    f16AddMissile(&mb, (Vector3){ -0.7f, -0.24f,  3.2f }, 1.0f, MISSILE_COLOR, DARK_COLOR);
    f16AddMissile(&mb, (Vector3){ -0.7f, -0.24f, -3.2f }, 1.0f, MISSILE_COLOR, DARK_COLOR);
    f16AddMissile(&mb, (Vector3){ -1.0f, -1.15f,  0.0f }, 1.2f, MISSILE_COLOR, DARK_COLOR);
    // LANDING GEAR
    f16AddLandingGear(&mb, 1.0f,  0.8f, (Vector3){ 0, -0.5f, 0 }, 12.0f, 0.0f, f16CHROME_COLOR);
    f16AddLandingGear(&mb, 1.0f, -0.8f, (Vector3){ 0, -0.5f, 0 }, -12.0f, 0.0f, f16CHROME_COLOR);
    f16AddLandingGear(&mb, 5.0f,  0.0f, (Vector3){ 0, -2.5f, 0 }, 0.0f, -12.0f, f16CHROME_COLOR);

    Mesh mesh = { 0 };
    mesh.vertexCount = mb.count;
    mesh.triangleCount = mb.count / 3;
    mesh.vertices = mb.positions;
    mesh.normals  = mb.normals;
    mesh.colors   = mb.colors;
    UploadMesh(&mesh, false);

    return LoadModelFromMesh(mesh);
}

static Model f16SharedModelInstance;
static bool  f16ModelLoadedFlag = false;

void DrawF16(const F16 *jet)
{
    const float AIRCRAFT_SCALE = 2.1f; // f16.scale.set(0.9, 0.9, 0.9)

    if (!f16ModelLoadedFlag)
    {
        f16SharedModelInstance = f16BuildModel();
        f16ModelLoadedFlag = true;
    }

    DrawModelEx(f16SharedModelInstance, jet->position, (Vector3){ 0.0f, 1.0f, 0.0f }, jet->rotationY * RAD2DEG,
                (Vector3){ AIRCRAFT_SCALE, AIRCRAFT_SCALE, AIRCRAFT_SCALE }, WHITE);
}

void UnloadF16(void)
{
    if (f16ModelLoadedFlag)
    {
        UnloadModel(f16SharedModelInstance);
        f16ModelLoadedFlag = false;
    }
}
