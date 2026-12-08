#include "f15.h"
#include "raymath.h"
#include "rlgl.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>
#ifndef PI
#define PI 3.14159265358979323846f
#endif
static const Color f15DARK_COLOR       = (Color){ 41,  45,  48,  255 }; // darkMat: 0x292d30
static const Color f15CHROME_COLOR  = (Color){ 188, 188, 188, 255 }; // gearMat = chromeMat: 0xbcbcbc
static const Color f15BLACK_COLOR   = (Color){ 17,  17,  17,  255 }; // engineMat = blackMat: 0x111111
static const Color f15WING_COLOR       = (Color){ 58,  61,  64,  255 }; // wingMat, slightly lighter than F16's
static const Color f15MISSILE_COLOR    = (Color){ 216, 216, 216, 255 }; // missileMat
static const Color f15BODY_COLOR       = (Color){ 112, 118, 122, 255 }; // fighterJetBodyMat, lighter than F16
static const Color f15COCKPIT_COLOR    = (Color){ 23,  43,  54,  209 }; // cockpitMat, opacity 0.82

F15 CreateF15(Vector3 position, float rotationY)
{
    F15 jet = { 0 };
    jet.position  = position;
    jet.rotationY = rotationY;
    return jet;
}

typedef struct { float x, y; } F15Vec2f;

// ---------------------------------------------------------------------
// Growable vertex buffer used only at bake time (not per frame).
// ---------------------------------------------------------------------
typedef struct {
    float *positions; // 3 floats/vertex
    float *normals;    // 3 floats/vertex
    unsigned char *colors; // 4 bytes/vertex
    int count;
    int capacity;
} F15MeshBuilder;

static void f15MbInit(F15MeshBuilder *mb) { memset(mb, 0, sizeof(*mb)); }

static void f15MbReserve(F15MeshBuilder *mb, int extraVerts)
{
    if (mb->count + extraVerts <= mb->capacity) return;
    int newCap = (mb->capacity == 0) ? 512 : mb->capacity * 2;
    while (newCap < mb->count + extraVerts) newCap *= 2;
    mb->positions = (float *)realloc(mb->positions, (size_t)newCap * 3 * sizeof(float));
    mb->normals   = (float *)realloc(mb->normals,   (size_t)newCap * 3 * sizeof(float));
    mb->colors    = (unsigned char *)realloc(mb->colors, (size_t)newCap * 4 * sizeof(unsigned char));
    mb->capacity  = newCap;
}

static void f15MbPushVertex(F15MeshBuilder *mb, Vector3 p, Vector3 n, Color c)
{
    f15MbReserve(mb, 1);
    int i = mb->count;
    mb->positions[i*3+0] = p.x; mb->positions[i*3+1] = p.y; mb->positions[i*3+2] = p.z;
    mb->normals[i*3+0]   = n.x; mb->normals[i*3+1]   = n.y; mb->normals[i*3+2]   = n.z;
    mb->colors[i*4+0] = c.r; mb->colors[i*4+1] = c.g; mb->colors[i*4+2] = c.b; mb->colors[i*4+3] = c.a;
    mb->count++;
}

// Pushes one triangle, deriving a flat face normal from the (already
// fully transformed) vertex positions.
static void f15MbPushTri(F15MeshBuilder *mb, Vector3 a, Vector3 b, Vector3 c, Color color)
{
    Vector3 n = Vector3Normalize(Vector3CrossProduct(Vector3Subtract(b, a), Vector3Subtract(c, a)));
    f15MbPushVertex(mb, a, n, color);
    f15MbPushVertex(mb, b, n, color);
    f15MbPushVertex(mb, c, n, color);
}

// Rotate-then-translate helper, same convention as F16's f16ApplyRT:
// rotZ applied before rotX, then translated.
static Vector3 f15ApplyRT(Vector3 v, float rotXRad, float rotZRad, Vector3 translate)
{
    if (rotZRad != 0.0f) v = Vector3RotateByAxisAngle(v, (Vector3){ 0, 0, 1 }, rotZRad);
    if (rotXRad != 0.0f) v = Vector3RotateByAxisAngle(v, (Vector3){ 1, 0, 0 }, rotXRad);
    return Vector3Add(v, translate);
}

// ---------------------------------------------------------------------
// Axis-aligned cylinder/cone generator -- identical approach to F16's,
// including the (ofsB, ofsC) offset pair. That offset pair is what
// lets the SAME function place the F-15's two side-by-side engine
// nacelles/nozzles/exhausts just by passing ofsC = +/-nacelleZ instead
// of needing a whole separate "twin cylinder" code path.
// ---------------------------------------------------------------------
typedef enum { F15_AXIS_X, F15_AXIS_Y, F15_AXIS_Z } F15Axis;

static Vector3 f15AxisPoint(F15Axis axis, float along, float b, float c)
{
    switch (axis)
    {
        case F15_AXIS_X: return (Vector3){ along, b, c };
        case F15_AXIS_Y: return (Vector3){ b, along, c };
        default:      return (Vector3){ b, c, along };
    }
}

static void f15AddCylinderAxis(F15MeshBuilder *mb, F15Axis axis, float a1, float a2, float ofsB, float ofsC,
                             float r1, float r2, int sides, Color color)
{
    for (int i = 0; i < sides; i++)
    {
        float t0 = (float)i / sides * 2.0f * PI;
        float t1 = (float)(i + 1) / sides * 2.0f * PI;
        float c0 = cosf(t0), s0 = sinf(t0);
        float c1 = cosf(t1), s1 = sinf(t1);

        Vector3 p0a = f15AxisPoint(axis, a1, ofsB + r1 * c0, ofsC + r1 * s0);
        Vector3 p0b = f15AxisPoint(axis, a1, ofsB + r1 * c1, ofsC + r1 * s1);
        Vector3 p1a = f15AxisPoint(axis, a2, ofsB + r2 * c0, ofsC + r2 * s0);
        Vector3 p1b = f15AxisPoint(axis, a2, ofsB + r2 * c1, ofsC + r2 * s1);

        f15MbPushTri(mb, p0a, p1b, p1a, color);
        f15MbPushTri(mb, p0a, p0b, p1b, color);
    }

    if (r1 > 0.0f)
    {
        Vector3 center = f15AxisPoint(axis, a1, ofsB, ofsC);
        for (int i = 0; i < sides; i++)
        {
            float t0 = (float)i / sides * 2.0f * PI;
            float t1 = (float)(i + 1) / sides * 2.0f * PI;
            Vector3 a = f15AxisPoint(axis, a1, ofsB + r1 * cosf(t0), ofsC + r1 * sinf(t0));
            Vector3 b = f15AxisPoint(axis, a1, ofsB + r1 * cosf(t1), ofsC + r1 * sinf(t1));
            f15MbPushTri(mb, center, b, a, color);
        }
    }
    if (r2 > 0.0f)
    {
        Vector3 center = f15AxisPoint(axis, a2, ofsB, ofsC);
        for (int i = 0; i < sides; i++)
        {
            float t0 = (float)i / sides * 2.0f * PI;
            float t1 = (float)(i + 1) / sides * 2.0f * PI;
            Vector3 a = f15AxisPoint(axis, a2, ofsB + r2 * cosf(t0), ofsC + r2 * sinf(t0));
            Vector3 b = f15AxisPoint(axis, a2, ofsB + r2 * cosf(t1), ofsC + r2 * sinf(t1));
            f15MbPushTri(mb, center, a, b, color);
        }
    }
}

static void f15AddBoxAA(F15MeshBuilder *mb, Vector3 center, float w, float h, float d, Color color)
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
        f15MbPushTri(mb, a, b, c, color);
        f15MbPushTri(mb, a, c, d2, color);
    }
}

// UV sphere, matching DrawSphereEx() plus a non-uniform post-scale
// (used for the F-15's long single-seat bubble canopy).
static void f15AddSphere(F15MeshBuilder *mb, Vector3 center, float radius, Vector3 scale, int rings, int slices, Color color)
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
			f15MbPushTri(mb, p00, p10, p11, color);
            f15MbPushTri(mb, p00, p11, p01, color);
        }
    }
}

// Extruded 2D shape (wings / tailplanes / vertical fins). Double-sided,
// same as F16's, baked once.
static void f15AddExtrudedShape(F15MeshBuilder *mb, const F15Vec2f *pts, int count, float depth, Color color,
                              float rotXRad, Vector3 translate)
{
    float h = depth * 0.5f;

    for (int i = 1; i < count - 1; i++)
    {
        Vector3 v0 = f15ApplyRT((Vector3){ pts[0].x,   pts[0].y,   h }, rotXRad, 0.0f, translate);
        Vector3 v1 = f15ApplyRT((Vector3){ pts[i].x,   pts[i].y,   h }, rotXRad, 0.0f, translate);
        Vector3 v2 = f15ApplyRT((Vector3){ pts[i+1].x, pts[i+1].y, h }, rotXRad, 0.0f, translate);
        f15MbPushTri(mb, v0, v1, v2, color);
        f15MbPushTri(mb, v0, v2, v1, color);

        Vector3 b0 = f15ApplyRT((Vector3){ pts[0].x,   pts[0].y,   -h }, rotXRad, 0.0f, translate);
        Vector3 b1 = f15ApplyRT((Vector3){ pts[i].x,   pts[i].y,   -h }, rotXRad, 0.0f, translate);
        Vector3 b2 = f15ApplyRT((Vector3){ pts[i+1].x, pts[i+1].y, -h }, rotXRad, 0.0f, translate);
        f15MbPushTri(mb, b0, b2, b1, color);
        f15MbPushTri(mb, b0, b1, b2, color);
    }

    for (int i = 0; i < count; i++)
    {
        int j = (i + 1) % count;
        Vector3 a0 = f15ApplyRT((Vector3){ pts[i].x, pts[i].y,  h }, rotXRad, 0.0f, translate);
        Vector3 a1 = f15ApplyRT((Vector3){ pts[j].x, pts[j].y,  h }, rotXRad, 0.0f, translate);
        Vector3 b0 = f15ApplyRT((Vector3){ pts[i].x, pts[i].y, -h }, rotXRad, 0.0f, translate);
        Vector3 b1 = f15ApplyRT((Vector3){ pts[j].x, pts[j].y, -h }, rotXRad, 0.0f, translate);
        f15MbPushTri(mb, a0, b0, a1, color);
        f15MbPushTri(mb, a1, b0, b1, color);
        f15MbPushTri(mb, a0, a1, b0, color);
        f15MbPushTri(mb, a1, b1, b0, color);
    }
}

// Broad, straight-tapered main wing -- wider chord and more root blend
// than the F-16's delta-ish wing, echoing the F-15's big trapezoidal
// wing planform.
/*
static void f15AddWingMesh(F15MeshBuilder *mb, int side, Color color)
{

 const float s = 1.5f;
    F15Vec2f pts[4] = {
        {  2.2f * s, 0.0f      },
        { -0.9f * s, 4.8f * s },
        { -2.4f * s, 4.5f * s },
        { -1.0f * s, 0.7f * s },
    };
    f15AddExtrudedShape(mb, pts, 4, 0.18f * s, color, side * (PI * 0.5f), (Vector3){ 1.0f, 0.0f, 0.15f });


     const float s = 1.8f;
    F15Vec2f pts[4] = {
        {  1.6f * s, 0.0f      },
        { -1.1f * s, 3.9f * s },
        { -2.6f * s, 3.75f * s },
        { -0.7f * s, 0.6f * s },
    };
    f15AddExtrudedShape(mb, pts, 4, 0.16f * s, color, side * (PI * 0.5f), (Vector3){ 0.6f, -0.1f, 0.9f });

}*/

static void f15AddWingMesh(F15MeshBuilder *mb, int side, Color color)
{
    const float s = 1.5f;
    F15Vec2f pts[4] = {
        {  2.0f * s, 0.0f      },   // front/root
        { -0.8f * s, 4.7f * s },   // swept leading edge
        { -2.5f * s, 4.4f * s },   // outer trailing corner
        { -1.1f * s, 0.7f * s },   // rear/root
    };
    f15AddExtrudedShape(
        mb,
        pts,
        4,
        0.18f * s,
        color,
        side * (PI * 0.5f),
        (Vector3){ 1.0f, 0.0f, 0.15f }
    );
}

// All-moving horizontal stabilator, mounted outboard near each engine
// boom/tail rather than on the centerline.
static void f15AddTailPlaneMesh(F15MeshBuilder *mb, int side, Color color)
{
    const float s = 1.15f;
    F15Vec2f pts[5] = {
        {  0.90f * s, 0.0f      },
        { -1.60f * s, 2.10f * s },
        { -2.70f * s, 1.95f * s },
        { -1.55f * s, 0.30f * s },
        { -0.55f * s, 0.0f      },
    };
    f15AddExtrudedShape(mb, pts, 5, 0.16f * s, color, side * (PI * 0.5f), (Vector3){ -6.6f, 0.15f, side * 1.0f });
}

// One vertical fin. zOffset places it over its own engine nacelle --
// called twice (+/-nacelleZ) for the F-15's signature twin tails.
static void f15AddVerticalTailMesh(F15MeshBuilder *mb, float zOffset, Color color)
{
    F15Vec2f pts[4] = { { 0.9f, 0.0f }, { -2.3f, 0.0f }, { -2.3f, 3.3f }, { -1.1f, 3.6f } };
    f15AddExtrudedShape(mb, pts, 4, 0.24f, color, 0.0f, (Vector3){ -6.3f, 0.55f, zOffset });
}

// createMissile(x,y,z) equivalent -- unchanged from F16's, reused
// as-is for the F-15's wingtip and underwing stores.
static void f15AddMissile(F15MeshBuilder *mb, Vector3 pos, float scaleMul, Color bodyColor, Color finColor)
{
    const int sides = 6;

    #define MP(px,py,pz) ((Vector3){ pos.x + (px)*scaleMul, pos.y + (py)*scaleMul, pos.z + (pz)*scaleMul })

    for (int i = 0; i < sides; i++)
    {
        float t0 = (float)i/sides*2.0f*PI, t1 = (float)(i+1)/sides*2.0f*PI;
        float y0 = 0.16f*cosf(t0), z0 = 0.16f*sinf(t0);
        float y1 = 0.16f*cosf(t1), z1 = 0.16f*sinf(t1);
        Vector3 a0 = MP(-1.2f,y0,z0), a1 = MP(-1.2f,y1,z1), b0 = MP(1.2f,y0,z0), b1 = MP(1.2f,y1,z1);
        f15MbPushTri(mb, a0, b1, b0, bodyColor);
        f15MbPushTri(mb, a0, a1, b1, bodyColor);
    }
    Vector3 bodyBack = MP(-1.2f, 0, 0);
    for (int i = 0; i < sides; i++)
    {
        float t0 = (float)i/sides*2.0f*PI, t1 = (float)(i+1)/sides*2.0f*PI;
        Vector3 a = MP(-1.2f, 0.16f*cosf(t0), 0.16f*sinf(t0));
        Vector3 b = MP(-1.2f, 0.16f*cosf(t1), 0.16f*sinf(t1));
        f15MbPushTri(mb, bodyBack, b, a, bodyColor);
    }

    Vector3 noseTip = MP(1.70f, 0, 0);
    for (int i = 0; i < sides; i++)
    {
        float t0 = (float)i/sides*2.0f*PI, t1 = (float)(i+1)/sides*2.0f*PI;
        Vector3 a = MP(1.20f, 0.16f*cosf(t0), 0.16f*sinf(t0));
        Vector3 b = MP(1.20f, 0.16f*cosf(t1), 0.16f*sinf(t1));
        f15MbPushTri(mb, a, b, noseTip, bodyColor);
    }

    f15AddBoxAA(mb, MP(-0.65f, 0.0f, 0.0f),  0.5f*scaleMul, 0.05f*scaleMul, 0.35f*scaleMul, finColor);
    f15AddBoxAA(mb, MP(-0.65f, 0.0f, 0.25f), 0.5f*scaleMul, 0.05f*scaleMul, 0.35f*scaleMul, finColor);

    #undef MP
}

// createGear(x,z) equivalent -- unchanged from F16's tricycle-gear
// builder; called once for the nose gear and twice (mirrored in Z)
// for the two main gear.
static void f15AddLandingGear(F15MeshBuilder *mb, float gearX, float gearZ, Vector3 groupPos,
                            float rotXRad, float rotZRad, Color gearColor)
{
    const int sides = 6, wheelSides = 8;

    #define GT(x,y,z) f15ApplyRT((Vector3){ x, y, z }, rotXRad, rotZRad, groupPos)

    for (int i = 0; i < sides; i++)
    {
        float t0 = (float)i/sides*2.0f*PI, t1 = (float)(i+1)/sides*2.0f*PI;
        float x0 = gearX + 0.09f*cosf(t0), z0 = gearZ + 0.09f*sinf(t0);
        float x1 = gearX + 0.09f*cosf(t1), z1 = gearZ + 0.09f*sinf(t1);
        Vector3 a0 = GT(x0,-2.35f,z0), a1 = GT(x1,-2.35f,z1), b0 = GT(x0,-0.75f,z0), b1 = GT(x1,-0.75f,z1);
        f15MbPushTri(mb, a0, b0, b1, gearColor);
        f15MbPushTri(mb, a0, b1, a1, gearColor);
    }

    for (int i = 0; i < wheelSides; i++)
    {
        float t0 = (float)i/wheelSides*2.0f*PI, t1 = (float)(i+1)/wheelSides*2.0f*PI;
        float x0 = gearX + 0.38f*cosf(t0), y0 = -2.2f + 0.38f*sinf(t0);
        float x1 = gearX + 0.38f*cosf(t1), y1 = -2.2f + 0.38f*sinf(t1);
        Vector3 a0 = GT(x0,y0,gearZ-0.1f), a1 = GT(x1,y1,gearZ-0.1f);
        Vector3 b0 = GT(x0,y0,gearZ+0.1f), b1 = GT(x1,y1,gearZ+0.1f);
        f15MbPushTri(mb, a0, b0, b1, f15BLACK_COLOR);
        f15MbPushTri(mb, a0, b1, a1, f15BLACK_COLOR);
    }
    Vector3 capFront = GT(gearX, -2.2f, gearZ + 0.1f);
    Vector3 capBack  = GT(gearX, -2.2f, gearZ - 0.1f);
    for (int i = 0; i < wheelSides; i++)
    {
        float t0 = (float)i/wheelSides*2.0f*PI, t1 = (float)(i+1)/wheelSides*2.0f*PI;
        Vector3 f0 = GT(gearX+0.38f*cosf(t0), -2.2f+0.38f*sinf(t0), gearZ+0.1f);
        Vector3 f1 = GT(gearX+0.38f*cosf(t1), -2.2f+0.38f*sinf(t1), gearZ+0.1f);
        f15MbPushTri(mb, capFront, f0, f1, f15BLACK_COLOR);
        Vector3 b0 = GT(gearX+0.38f*cosf(t0), -2.2f+0.38f*sinf(t0), gearZ-0.1f);
        Vector3 b1 = GT(gearX+0.38f*cosf(t1), -2.2f+0.38f*sinf(t1), gearZ-0.1f);
        f15MbPushTri(mb, capBack, b1, b0, f15BLACK_COLOR);
    }

    #undef GT
}

// ---------------------------------------------------------------------
// Bakes the whole aircraft into one Mesh/Model, cached and reused for
// every instance (position/rotationY/AIRCRAFT_SCALE applied per-draw
// via DrawModelEx, same split as F16's).
//
// Layout notes vs F16:
//  - ENGINE_Z is the half-spacing between the two engine nacelles;
//    nozzles, exhausts, tails and outboard tailplanes all key off it
//    so the twin-boom look stays consistent if it's tuned.
//  - The single central fuselage cylinder still carries the nose and
//    cockpit, matching how the two engine ducts fair into one shared
//    forward fuselage/cockpit on the real aircraft.
// ---------------------------------------------------------------------
static Model f15BuildModel(void)
{
    F15MeshBuilder mb;
    f15MbInit(&mb);

    const float ENGINE_Z = 1.0f; // half-spacing between the twin engine nacelles

    // CENTRAL FUSELAGE (forward body + cockpit deck)
    f15AddCylinderAxis(&mb, F15_AXIS_X, -1.5f, 6.2f, 0, 0, 1.35f, 0.55f, 8, f15BODY_COLOR);
    // NOSE
    f15AddCylinderAxis(&mb, F15_AXIS_X, 6.0f, 9.6f, 0, 0, 0.55f, 0.0f, 8, f15BODY_COLOR);
    // AIR INTAKES (twin, rectangular, slung under the LEX like the real jet)
    f15AddBoxAA(&mb, (Vector3){ 2.1f, -0.5f,  1.3f }, 2.6f, 1.3f, 1.5f, f15DARK_COLOR);
    f15AddBoxAA(&mb, (Vector3){ 2.1f, -0.5f, -1.3f }, 2.6f, 1.3f, 1.5f, f15DARK_COLOR);
    // COCKPIT (single, long bubble canopy on the centerline)
    f15AddSphere(&mb, (Vector3){ 4.6f, 0.62f, 0.0f }, 1.15f, (Vector3){ 1.4f, 0.5f, 0.5f }, 12, 8, COCKPIT_COLOR);
   
    // MAIN WINGS
    f15AddWingMesh(&mb, 1, f15WING_COLOR);
    f15AddWingMesh(&mb, -1, f15WING_COLOR);
   
    // HORIZONTAL STABILIZERS (outboard, near the tail booms)
    f15AddTailPlaneMesh(&mb, 1, f15WING_COLOR);
    f15AddTailPlaneMesh(&mb, -1, f15WING_COLOR);
    // TWIN VERTICAL TAILS -- the F-15's signature feature vs F16's single fin
    f15AddVerticalTailMesh(&mb,  ENGINE_Z, f15WING_COLOR);
    f15AddVerticalTailMesh(&mb, -ENGINE_Z, f15WING_COLOR);
    // ENGINE NACELLES (twin)
    f15AddCylinderAxis(&mb, F15_AXIS_X, -1.5f, -6.2f, 0,  ENGINE_Z, 1.0f, 0.85f, 8, f15BODY_COLOR);
    f15AddCylinderAxis(&mb, F15_AXIS_X, -1.5f, -6.2f, 0, -ENGINE_Z, 1.0f, 0.85f, 8, f15BODY_COLOR);
    // ENGINE NOZZLES (twin)
    f15AddCylinderAxis(&mb, F15_AXIS_X, -6.05f, -7.55f, 0,  ENGINE_Z, 0.85f, 0.65f, 8, f15BLACK_COLOR);
    f15AddCylinderAxis(&mb, F15_AXIS_X, -6.05f, -7.55f, 0, -ENGINE_Z, 0.85f, 0.65f, 8, f15BLACK_COLOR);
    // ENGINE EXHAUST (twin)
    f15AddCylinderAxis(&mb, F15_AXIS_X, -7.4f, -7.85f, 0,  ENGINE_Z, 0.6f, 0.45f, 8, f15DARK_COLOR);
    f15AddCylinderAxis(&mb, F15_AXIS_X, -7.4f, -7.85f, 0, -ENGINE_Z, 0.6f, 0.45f, 8, f15DARK_COLOR);
    // WEAPONS -- wingtip-rail Sidewinders plus underwing Sparrows/AMRAAMs
   
   f15AddMissile(&mb, (Vector3){ -0.7f, -0.24f,  3.2f }, 1.0f, f15MISSILE_COLOR, f15DARK_COLOR);
    f15AddMissile(&mb, (Vector3){ -0.7f, -0.24f, -3.2f }, 1.0f, f15MISSILE_COLOR, f15DARK_COLOR);
    f15AddMissile(&mb, (Vector3){ 0.5f, -1.23f,  0.0f }, 1.2f, f15MISSILE_COLOR, f15DARK_COLOR);
    
   
   
    // LANDING GEAR (nose + twin main, tucked under the centerline)
    f15AddLandingGear(&mb, 1.0f,  0.8f, (Vector3){ 0, -0.5f, 0 }, 12.0f, 0.0f, f15CHROME_COLOR);
    f15AddLandingGear(&mb, 1.0f, -0.8f, (Vector3){ 0, -0.5f, 0 }, -12.0f, 0.0f, f15CHROME_COLOR);
    f15AddLandingGear(&mb, 5.0f,  0.0f, (Vector3){ 0, -2.5f, 0 }, 0.0f, -12.0f, f15CHROME_COLOR);


    

    Mesh mesh = { 0 };
    mesh.vertexCount = mb.count;
    mesh.triangleCount = mb.count / 3;
    mesh.vertices = mb.positions;
    mesh.normals  = mb.normals;
    mesh.colors   = mb.colors;
    UploadMesh(&mesh, false);

    return LoadModelFromMesh(mesh);
}

static Model f15SharedModelInstance;
static bool  f15ModelLoadedFlag = false;

void DrawF15(const F15 *jet)
{
    const float AIRCRAFT_SCALE = 2.3f; // F-15 reads slightly larger than the F-16's 2.1

    if (!f15ModelLoadedFlag)
    {
        f15SharedModelInstance = f15BuildModel();
        f15ModelLoadedFlag = true;
    }

    DrawModelEx(f15SharedModelInstance, jet->position, (Vector3){ 0.0f, 1.0f, 0.0f }, jet->rotationY * RAD2DEG,
                (Vector3){ AIRCRAFT_SCALE, AIRCRAFT_SCALE, AIRCRAFT_SCALE }, WHITE);
}

void UnloadF15(void)
{
    if (f15ModelLoadedFlag)
    {
        UnloadModel(f15SharedModelInstance);
        f15ModelLoadedFlag = false;
    }
}
