#include "busStation.h"
#include "raymath.h"
#define BAY_SPACING_Z      13.0f   // bus length (~9.6) + walking gap between buses

#define PLATFORM_X_OFFSET   4.0f   // from the bus centerline (local X=0) to the platform centerline
#define PLATFORM_WIDTH       3.0f
#define PLATFORM_HEIGHT      0.15f
#define PLATFORM_MARGIN_Z    3.0f  // extra platform length past the first/last bay

#define CANOPY_X_OFFSET      3.0f  // shifted slightly toward the buses so it overhangs the boarding area
#define CANOPY_WIDTH          6.0f
#define CANOPY_THICKNESS     0.2f
#define CANOPY_HEIGHT         4.2f
#define CANOPY_MARGIN_Z       1.0f

#define PILLAR_RADIUS        0.15f
#define PILLAR_X_OFFSET  (PLATFORM_X_OFFSET + PLATFORM_WIDTH * 0.5f - 0.25f)

#define BENCH_SIZE  ((Vector3){ 0.5f, 0.4f, 1.4f })
#define BENCH_Y     0.4f

#define SIGN_BOARD_SIZE ((Vector3){ 3.0f, 1.0f, 0.15f })
#define SIGN_HEIGHT       3.0f
#define SIGN_POLE_RADIUS  0.08f
#define SIGN_Z_MARGIN     2.0f   // how far the sign stands past the first bay

/*==============================
 * Local "material" colors
 *============================*/
static const Color STATION_CONCRETE_COLOR = { 175, 175, 170, 255 };
static const Color STATION_CANOPY_COLOR   = {  70,  90, 110, 255 };
static const Color STATION_PILLAR_COLOR   = { 120, 120, 125, 255 };
static const Color STATION_BENCH_COLOR    = {  90,  60,  40, 255 };
static const Color STATION_SIGN_COLOR     = { 255, 187,   0, 255 };
static const Color STATION_POLE_COLOR     = {  60,  60,  65, 255 };

// Rotates a local (x, z) offset about Y by angleDeg, using the same
// convention raylib's MatrixRotateY uses (so this lines up with the
// scale -> rotateY -> translate transform built below).
static Vector2 RotateXZ(float x, float z, float angleDeg)
{
    float rad = angleDeg * DEG2RAD;
    float c = cosf(rad);
    float s = sinf(rad);
    return (Vector2){ x * c + z * s, -x * s + z * c };
}

static Matrix StationWorldTransform(Vector3 position, float rotationYDeg, float scale)
{
    Matrix s = MatrixScale(scale, scale, scale);
    Matrix r = MatrixRotateY(rotationYDeg * DEG2RAD);
    Matrix t = MatrixTranslate(position.x, position.y, position.z);
    return MatrixMultiply(MatrixMultiply(s, r), t);
}

BusStation CreateBusStation(Vector3 position, float rotationY, float scale,
                             int busCount, Color busColor)
{
    BusStation station = { 0 };
    station.position  = position;
    station.rotationY = rotationY;
    station.scale     = scale;

	busCount=4;
    if (busCount < 1) busCount = 1;
    if (busCount > BUS_STATION_MAX_BAYS) busCount = BUS_STATION_MAX_BAYS;
    station.busCount = busCount;

    // Bay Z offsets, centered on the station's local origin.
    float rowLength = (float)(busCount - 1) * BAY_SPACING_Z;
    float firstZ = -rowLength * 0.5f;

    for (int i = 0; i < busCount; i++)
    {
        station.busLocalOffset[i] = (Vector3){ 0.0f, 0.0f, firstZ + (float)i * BAY_SPACING_Z };
		station.buses[i] = CreateBus((Vector3){ 0.0f, 0.0f, 0.0f }, 0.0f, 1.0f, busColor);
    }

    // Total span covered by the platform/canopy (from just before the
    // first bay to just past the last one).
    float spanLength = rowLength + PLATFORM_MARGIN_Z * 2.0f;
    float canopySpanLength = rowLength + CANOPY_MARGIN_Z * 2.0f;

    StaticMeshBatch *b = &station.batch;
    InitStaticMeshBatch(b, 8192);

    // Platform slab, running the length of the bus row.
    StaticMeshAddCube(
        b,
        (Vector3){ PLATFORM_X_OFFSET, PLATFORM_HEIGHT * 0.5f, 0.0f },
        (Vector3){ PLATFORM_WIDTH, PLATFORM_HEIGHT, spanLength },
        STATION_CONCRETE_COLOR
    );

    // Canopy roof, shifted a little toward the buses so it also
    // shelters the boarding side of the platform.
    StaticMeshAddCube(
        b,
        (Vector3){ CANOPY_X_OFFSET, CANOPY_HEIGHT, 0.0f },
        (Vector3){ CANOPY_WIDTH, CANOPY_THICKNESS, canopySpanLength },
        STATION_CANOPY_COLOR
    );

    // Roof support pillars, one at each bay boundary (busCount + 1 of
    // them), running from the platform up to the underside of the canopy.
    // StaticMeshAddCylinder is already Y-up, exactly what a standing
    // pillar needs -- no rotation trick required.
    for (int i = 0; i <= busCount; i++)
    {
        float pillarZ = firstZ - BAY_SPACING_Z * 0.5f + (float)i * BAY_SPACING_Z;

        StaticMeshAddCylinder(
            b,
            (Vector3){ PILLAR_X_OFFSET, CANOPY_HEIGHT * 0.5f, pillarZ },
            PILLAR_RADIUS, PILLAR_RADIUS, CANOPY_HEIGHT,
            12,
            STATION_PILLAR_COLOR
        );
    }

    // One bench per bay, centered under the canopy in front of each bus.
    for (int i = 0; i < busCount; i++)
    {
        StaticMeshAddCube(
            b,
            (Vector3){ PLATFORM_X_OFFSET, BENCH_Y, station.busLocalOffset[i].z },
            BENCH_SIZE,
            STATION_BENCH_COLOR
        );
    }

    // Station sign, standing on two poles just past the first bay.
    float signZ = firstZ - SIGN_Z_MARGIN;

    StaticMeshAddCylinder(
        b,
        (Vector3){ PLATFORM_X_OFFSET - 1.0f, SIGN_HEIGHT * 0.5f, signZ },
        SIGN_POLE_RADIUS, SIGN_POLE_RADIUS, SIGN_HEIGHT,
        10,
        STATION_POLE_COLOR
    );
    StaticMeshAddCylinder(
        b,
        (Vector3){ PLATFORM_X_OFFSET + 1.0f, SIGN_HEIGHT * 0.5f, signZ },
        SIGN_POLE_RADIUS, SIGN_POLE_RADIUS, SIGN_HEIGHT,
        10,
        STATION_POLE_COLOR
    );
    StaticMeshAddCube(
        b,
        (Vector3){ PLATFORM_X_OFFSET, SIGN_HEIGHT, signZ },
        SIGN_BOARD_SIZE,
        STATION_SIGN_COLOR
    );

    UploadStaticMeshBatch(b);

    return station;
}

void DrawBusStation(const BusStation *station)
{
    if (!station) return;

    if (station->batch.initialized)
    {
        Matrix transform = StationWorldTransform(station->position, station->rotationY, station->scale);
        DrawMesh(station->batch.mesh, station->batch.material, transform);
    }

    for (int i = 0; i < station->busCount; i++)
    {
        // Re-derive this bay's world position/rotation from the
        // station's current transform, on a throwaway copy so we don't
        // need a non-const station pointer just to draw.
        Bus bus = station->buses[i];

        Vector2 rotated = RotateXZ(
            station->busLocalOffset[i].x,
            station->busLocalOffset[i].z,
            station->rotationY
        );

        bus.position = (Vector3){
            station->position.x + rotated.x * station->scale,
            station->position.y + station->busLocalOffset[i].y * station->scale,
            station->position.z + rotated.y * station->scale
        };
        bus.rotationY = station->rotationY;
        bus.scale     = station->scale;

        DrawBus(&bus);
    }
}

void UnloadBusStation(BusStation *station)
{
    if (!station) return;

    UnloadStaticMeshBatch(&station->batch);

    for (int i = 0; i < station->busCount; i++)
        UnloadBus(&station->buses[i]);
}
