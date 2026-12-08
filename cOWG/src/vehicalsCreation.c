#include "vehicalsCreation.h"
#include "raymath.h"
static const Color VEH_GLASS_COLOR       = { 130, 170, 190, 160 }; // translucent blue-tinted glass
static const Color VEH_BLACK_COLOR       = {  25,  25,  25, 255 };
static const Color VEH_CHROME_COLOR      = { 200, 200, 205, 255 };
static const Color VEH_HEADLIGHT_COLOR   = { 255, 255, 204, 255 }; // 0xffffcc
static const Color VEH_TAILLIGHT_COLOR   = { 255,  34,  34, 255 }; // 0xff2222
static const Color VEH_DEST_BOARD_COLOR  = { 255, 187,   0, 255 }; // 0xffbb00

static void AddWheelToBatch(StaticMeshBatch *batch, Vector3 center,
                             float tireRadius, float tireWidth,
                             float rimRadius, float rimWidth,
                             Color tireColor, Color rimColor)
{
    Vector3 tireStart = { center.x - tireWidth * 0.5f, center.y, center.z };
    Vector3 tireEnd    = { center.x + tireWidth * 0.5f, center.y, center.z };
    StaticMeshAddBranch(batch, tireStart, tireEnd, tireRadius, tireRadius, 20, tireColor);

    Vector3 rimStart = { center.x - rimWidth * 0.5f, center.y, center.z };
    Vector3 rimEnd    = { center.x + rimWidth * 0.5f, center.y, center.z };
    StaticMeshAddBranch(batch, rimStart, rimEnd, rimRadius, rimRadius, 16, rimColor);
}

static void AddPickupMirrorToBatch(StaticMeshBatch *batch, Vector3 pivot, float side)
{
    // Support arm: local offset (0,0,0) -> unaffected by rotation.
    // Size (0.04, 0.10, 0.20) -> X/Z swapped -> (0.20, 0.10, 0.04).
    StaticMeshAddCube(batch, pivot, (Vector3){ 0.20f, 0.10f, 0.04f }, VEH_BLACK_COLOR);

    // Mirror housing: local offset (0.03*side, 0, 0.18).
    // Size (0.06, 0.45, 0.28) -> (0.28, 0.45, 0.06).
    Vector3 housingPos = {
        pivot.x + 0.18f * side,
        pivot.y,
        pivot.z - 0.03f
    };
    StaticMeshAddCube(batch, housingPos, (Vector3){ 0.28f, 0.45f, 0.06f }, VEH_BLACK_COLOR);

    // Mirror glass: local offset (0.04*side, 0, 0.18).
    // Size (0.01, 0.38, 0.22) -> (0.22, 0.38, 0.01).
    Vector3 glassPos = {
        pivot.x + 0.18f * side,
        pivot.y,
        pivot.z - 0.04f
    };
    StaticMeshAddCube(batch, glassPos, (Vector3){ 0.22f, 0.38f, 0.01f }, VEH_GLASS_COLOR);
}

// Builds the world transform (scale -> yaw -> translate) a vehicle's
// pre-baked local-space mesh needs at draw time.
static Matrix VehicleWorldTransform(Vector3 position, float rotationYDeg, float scale)
{
    Matrix s = MatrixScale(scale, scale, scale);
    Matrix r = MatrixRotateY(rotationYDeg * DEG2RAD);
    Matrix t = MatrixTranslate(position.x, position.y, position.z);
    return MatrixMultiply(MatrixMultiply(s, r), t);
}

/*========================================================================
 * Car
 *======================================================================*/

Car CreateCar(Vector3 position, float rotationY, float scale, Color bodyColor)
{
    Car car = { 0 };
    car.position  = position;
    car.rotationY = rotationY;
    car.scale     = scale;
    car.bodyColor = bodyColor;

    StaticMeshBatch *b = &car.batch;
    InitStaticMeshBatch(b, 4096);

    // Body / hood / trunk / roof
    StaticMeshAddCube(b, (Vector3){ 0.0f, 0.75f, 0.0f },   (Vector3){ 2.20f, 0.80f, 4.60f }, bodyColor);
    StaticMeshAddCube(b, (Vector3){ 0.0f, 1.00f, 1.55f },  (Vector3){ 2.10f, 0.35f, 1.25f }, bodyColor);
    StaticMeshAddCube(b, (Vector3){ 0.0f, 1.00f, -1.55f }, (Vector3){ 2.05f, 0.45f, 1.00f }, bodyColor);
    StaticMeshAddCube(b, (Vector3){ 0.0f, 1.55f, -0.10f }, (Vector3){ 1.60f, 0.73f, 2.00f }, bodyColor);

    // Glass. NOTE: the JS windshields are raked back/forward a few
    // degrees (rotation.x); StaticMeshAddCube is axis-aligned only, so
    // both panes are kept flat here as a deliberate simplification.
    StaticMeshAddCube(b, (Vector3){ 0.0f, 1.42f, 0.95f },   (Vector3){ 1.20f, 0.78f, 0.06f }, VEH_GLASS_COLOR);
    StaticMeshAddCube(b, (Vector3){ 0.0f, 1.42f, -1.10f },  (Vector3){ 1.20f, 0.78f, 0.06f }, VEH_GLASS_COLOR);
    StaticMeshAddCube(b, (Vector3){ 0.83f, 1.42f, -0.10f }, (Vector3){ 0.05f, 0.55f, 1.45f }, VEH_GLASS_COLOR);
    StaticMeshAddCube(b, (Vector3){ -0.83f, 1.42f, -0.10f }, (Vector3){ 0.05f, 0.55f, 1.45f }, VEH_GLASS_COLOR);

    // Bumpers
    StaticMeshAddCube(b, (Vector3){ 0.0f, 0.42f, 2.28f },  (Vector3){ 2.25f, 0.28f, 0.18f }, VEH_BLACK_COLOR);
    StaticMeshAddCube(b, (Vector3){ 0.0f, 0.42f, -2.28f }, (Vector3){ 2.25f, 0.28f, 0.18f }, VEH_BLACK_COLOR);

    // Grill
    StaticMeshAddCube(b, (Vector3){ 0.0f, 0.78f, 2.31f }, (Vector3){ 1.10f, 0.32f, 0.05f }, VEH_CHROME_COLOR);

    // Headlights / taillights
    StaticMeshAddCube(b, (Vector3){ -0.72f, 0.9f, 2.33f }, (Vector3){ 0.28f, 0.16f, 0.06f }, VEH_HEADLIGHT_COLOR);
    StaticMeshAddCube(b, (Vector3){  0.72f, 0.9f, 2.33f }, (Vector3){ 0.28f, 0.16f, 0.06f }, VEH_HEADLIGHT_COLOR);
    StaticMeshAddCube(b, (Vector3){ -0.72f, 0.9f, -2.33f }, (Vector3){ 0.28f, 0.16f, 0.06f }, VEH_TAILLIGHT_COLOR);
    StaticMeshAddCube(b, (Vector3){  0.72f, 0.9f, -2.33f }, (Vector3){ 0.28f, 0.16f, 0.06f }, VEH_TAILLIGHT_COLOR);

    // Wheels: tireGeom(0.42, 0.42, 0.34), rimGeom(0.23, 0.23, 0.36)
    AddWheelToBatch(b, (Vector3){ -1.02f, 0.42f,  1.45f }, 0.42f, 0.34f, 0.23f, 0.36f, VEH_BLACK_COLOR, VEH_CHROME_COLOR);
    AddWheelToBatch(b, (Vector3){  1.02f, 0.42f,  1.45f }, 0.42f, 0.34f, 0.23f, 0.36f, VEH_BLACK_COLOR, VEH_CHROME_COLOR);
    AddWheelToBatch(b, (Vector3){ -1.02f, 0.42f, -1.45f }, 0.42f, 0.34f, 0.23f, 0.36f, VEH_BLACK_COLOR, VEH_CHROME_COLOR);
    AddWheelToBatch(b, (Vector3){  1.02f, 0.42f, -1.45f }, 0.42f, 0.34f, 0.23f, 0.36f, VEH_BLACK_COLOR, VEH_CHROME_COLOR);

    UploadStaticMeshBatch(b);

    return car;
}

void DrawCar(const Car *car)
{
    if (!car->batch.initialized) return;

    Matrix transform = VehicleWorldTransform(car->position, car->rotationY, car->scale);
    DrawMesh(car->batch.mesh, car->batch.material, transform);
}

void UnloadCar(Car *car)
{
    if (!car) return;
    UnloadStaticMeshBatch(&car->batch);
}

/*========================================================================
 * Bus
 *======================================================================*/

Bus CreateBus(Vector3 position, float rotationY, float scale, Color bodyColor)
{
    Bus bus = { 0 };
    bus.position  = position;
    bus.rotationY = rotationY;
    bus.scale     = scale;
    bus.bodyColor = bodyColor;

    StaticMeshBatch *b = &bus.batch;
    InitStaticMeshBatch(b, 8192);

    // Main body / roof
    StaticMeshAddCube(b, (Vector3){ 0.0f, 1.55f, 0.0f }, (Vector3){ 2.90f, 2.50f, 9.60f }, bodyColor);
    StaticMeshAddCube(b, (Vector3){ 0.0f, 2.90f, 0.0f }, (Vector3){ 2.70f, 0.25f, 9.20f }, bodyColor);

    // Front / rear windshields
    StaticMeshAddCube(b, (Vector3){ 0.0f, 2.1f,  4.83f }, (Vector3){ 2.20f, 1.50f, 0.08f }, VEH_GLASS_COLOR);
    StaticMeshAddCube(b, (Vector3){ 0.0f, 2.1f, -4.83f }, (Vector3){ 2.20f, 1.50f, 0.08f }, VEH_GLASS_COLOR);

    // Side windows (skip the middle bay, i == 0, where the doors are)
    for (int i = -3; i <= 3; i++)
    {
        if (i == 0) continue;

        float z = (float)i * 1.15f;
        StaticMeshAddCube(b, (Vector3){  1.48f, 2.05f, z }, (Vector3){ 0.06f, 1.35f, 0.95f }, VEH_GLASS_COLOR);
        StaticMeshAddCube(b, (Vector3){ -1.48f, 2.05f, z }, (Vector3){ 0.06f, 1.35f, 0.95f }, VEH_GLASS_COLOR);
    }

    // Passenger double door
    StaticMeshAddCube(b, (Vector3){ 1.5f, 1.5f, -0.18f }, (Vector3){ 0.20f, 2.0f, 0.33f }, VEH_GLASS_COLOR);
    StaticMeshAddCube(b, (Vector3){ 1.5f, 1.5f,  0.18f }, (Vector3){ 0.20f, 2.0f, 0.33f }, VEH_GLASS_COLOR);

    // Divider between the two door leaves
    StaticMeshAddCube(b, (Vector3){ 1.515f, 1.5f, 0.0f }, (Vector3){ 0.03f, 2.0f, 0.03f }, VEH_CHROME_COLOR);

    // Horizontal door frames (top + bottom)
    StaticMeshAddCube(b, (Vector3){ 1.515f, 2.5f, 0.0f }, (Vector3){ 0.03f, 0.05f, 0.69f }, VEH_CHROME_COLOR);
    StaticMeshAddCube(b, (Vector3){ 1.515f, 0.5f, 0.0f }, (Vector3){ 0.03f, 0.05f, 0.69f }, VEH_CHROME_COLOR);

    // Vertical door frames
    StaticMeshAddCube(b, (Vector3){ 1.515f, 1.5f, -0.345f }, (Vector3){ 0.03f, 2.08f, 0.02f }, VEH_CHROME_COLOR);
    StaticMeshAddCube(b, (Vector3){ 1.515f, 1.5f, -0.015f }, (Vector3){ 0.03f, 2.08f, 0.02f }, VEH_CHROME_COLOR);
    StaticMeshAddCube(b, (Vector3){ 1.515f, 1.5f,  0.015f }, (Vector3){ 0.03f, 2.08f, 0.02f }, VEH_CHROME_COLOR);
    StaticMeshAddCube(b, (Vector3){ 1.515f, 1.5f,  0.345f }, (Vector3){ 0.03f, 2.08f, 0.02f }, VEH_CHROME_COLOR);

    // Destination display board
    StaticMeshAddCube(b, (Vector3){ 0.0f, 2.75f, 4.86f }, (Vector3){ 1.50f, 0.35f, 0.06f }, VEH_DEST_BOARD_COLOR);

    // Front / rear bumpers
    StaticMeshAddCube(b, (Vector3){ 0.0f, 0.45f,  4.88f }, (Vector3){ 2.95f, 0.28f, 0.18f }, VEH_BLACK_COLOR);
    StaticMeshAddCube(b, (Vector3){ 0.0f, 0.45f, -4.88f }, (Vector3){ 2.95f, 0.28f, 0.18f }, VEH_BLACK_COLOR);

    // Grill
    StaticMeshAddCube(b, (Vector3){ 0.0f, 1.1f, 4.91f }, (Vector3){ 1.40f, 0.40f, 0.05f }, VEH_CHROME_COLOR);

    // Headlights / tail lights
    StaticMeshAddCube(b, (Vector3){ -0.9f, 0.95f, 4.92f }, (Vector3){ 0.35f, 0.20f, 0.05f }, VEH_HEADLIGHT_COLOR);
    StaticMeshAddCube(b, (Vector3){  0.9f, 0.95f, 4.92f }, (Vector3){ 0.35f, 0.20f, 0.05f }, VEH_HEADLIGHT_COLOR);
    StaticMeshAddCube(b, (Vector3){ -0.9f, 0.95f, -4.92f }, (Vector3){ 0.35f, 0.20f, 0.05f }, VEH_TAILLIGHT_COLOR);
    StaticMeshAddCube(b, (Vector3){  0.9f, 0.95f, -4.92f }, (Vector3){ 0.35f, 0.20f, 0.05f }, VEH_TAILLIGHT_COLOR);

    // Mirrors (flat panels on the bus, no rotation in the original JS)
    StaticMeshAddCube(b, (Vector3){ -1.65f, 2.25f, 4.2f }, (Vector3){ 0.08f, 0.25f, 0.25f }, VEH_CHROME_COLOR);
    StaticMeshAddCube(b, (Vector3){  1.65f, 2.25f, 4.2f }, (Vector3){ 0.08f, 0.25f, 0.25f }, VEH_CHROME_COLOR);

    // Wheels: tireGeom(0.48, 0.48, 0.35), rimGeom(0.24, 0.24, 0.36)
    // Front axle
    AddWheelToBatch(b, (Vector3){ -1.35f, 0.48f,  3.2f }, 0.48f, 0.35f, 0.24f, 0.36f, VEH_BLACK_COLOR, VEH_CHROME_COLOR);
    AddWheelToBatch(b, (Vector3){  1.35f, 0.48f,  3.2f }, 0.48f, 0.35f, 0.24f, 0.36f, VEH_BLACK_COLOR, VEH_CHROME_COLOR);
    // Rear axle
    AddWheelToBatch(b, (Vector3){ -1.35f, 0.48f, -2.0f }, 0.48f, 0.35f, 0.24f, 0.36f, VEH_BLACK_COLOR, VEH_CHROME_COLOR);
    AddWheelToBatch(b, (Vector3){  1.35f, 0.48f, -2.0f }, 0.48f, 0.35f, 0.24f, 0.36f, VEH_BLACK_COLOR, VEH_CHROME_COLOR);

    UploadStaticMeshBatch(b);

    return bus;
}

void DrawBus(const Bus *bus)
{
    if (!bus->batch.initialized) return;

    Matrix transform = VehicleWorldTransform(bus->position, bus->rotationY, bus->scale);
    DrawMesh(bus->batch.mesh, bus->batch.material, transform);
}

void UnloadBus(Bus *bus)
{
    if (!bus) return;
    UnloadStaticMeshBatch(&bus->batch);
}

/*========================================================================
 * Pickup
 *======================================================================*/

Pickup CreatePickup(Vector3 position, float rotationY, float scale, Color bodyColor)
{
    Pickup pickup = { 0 };
    pickup.position  = position;
    pickup.rotationY = rotationY;
    pickup.scale     = scale;
    pickup.bodyColor = bodyColor;

    StaticMeshBatch *b = &pickup.batch;
    InitStaticMeshBatch(b, 6144);

    // Cabin / hood / bed
    StaticMeshAddCube(b, (Vector3){ 0.0f, 1.35f,  1.00f }, (Vector3){ 2.00f, 1.35f, 2.35f }, bodyColor);
    StaticMeshAddCube(b, (Vector3){ 0.0f, 1.08f,  2.85f }, (Vector3){ 2.00f, 0.80f, 1.30f }, bodyColor);
    StaticMeshAddCube(b, (Vector3){ 0.0f, 0.79f, -1.25f }, (Vector3){ 2.00f, 0.45f, 3.40f }, bodyColor);

    // Rear bed walls + tailgate
    StaticMeshAddCube(b, (Vector3){ -0.96f, 1.25f, -1.55f }, (Vector3){ 0.08f, 0.6f, 2.7f }, bodyColor);
    StaticMeshAddCube(b, (Vector3){  0.96f, 1.25f, -1.55f }, (Vector3){ 0.08f, 0.6f, 2.7f }, bodyColor);
    StaticMeshAddCube(b, (Vector3){  0.0f,  1.25f, -2.90f }, (Vector3){ 1.92f, 0.6f, 0.08f }, bodyColor);

    // Roof
    StaticMeshAddCube(b, (Vector3){ 0.0f, 2.05f, 0.95f }, (Vector3){ 1.90f, 0.18f, 2.10f }, bodyColor);

    // Windshield / rear glass (kept flat, see note in DrawCar)
    StaticMeshAddCube(b, (Vector3){ 0.0f, 1.50f,  2.20f }, (Vector3){ 1.82f, 0.92f, 0.04f }, VEH_GLASS_COLOR);
    StaticMeshAddCube(b, (Vector3){ 0.0f, 1.50f, -0.20f }, (Vector3){ 1.82f, 0.88f, 0.04f }, VEH_GLASS_COLOR);

    // Front + rear side windows, one pair per side
    for (int sign = -1; sign <= 1; sign += 2)
    {
        float sx = 0.98f * (float)sign;
        StaticMeshAddCube(b, (Vector3){ sx, 1.68f, 1.15f }, (Vector3){ 0.05f, 0.68f, 0.95f }, VEH_GLASS_COLOR);
        StaticMeshAddCube(b, (Vector3){ sx, 1.66f, 0.20f }, (Vector3){ 0.05f, 0.60f, 0.60f }, VEH_GLASS_COLOR);
    }

    // Bumpers
    StaticMeshAddCube(b, (Vector3){ 0.0f, 0.55f,  3.50f }, (Vector3){ 2.10f, 0.22f, 0.18f }, VEH_CHROME_COLOR);
    StaticMeshAddCube(b, (Vector3){ 0.0f, 0.55f, -3.05f }, (Vector3){ 2.10f, 0.22f, 0.18f }, VEH_CHROME_COLOR);

    // Grill
    StaticMeshAddCube(b, (Vector3){ 0.0f, 1.0f, 3.45f }, (Vector3){ 1.30f, 0.55f, 0.06f }, VEH_CHROME_COLOR);

    // Headlights / tail lights
    StaticMeshAddCube(b, (Vector3){ -0.82f, 1.05f, 3.48f }, (Vector3){ 0.30f, 0.22f, 0.05f }, VEH_HEADLIGHT_COLOR);
    StaticMeshAddCube(b, (Vector3){  0.82f, 1.05f, 3.48f }, (Vector3){ 0.30f, 0.22f, 0.05f }, VEH_HEADLIGHT_COLOR);
    StaticMeshAddCube(b, (Vector3){ -0.82f, 1.0f, -2.98f }, (Vector3){ 0.22f, 0.28f, 0.05f }, VEH_TAILLIGHT_COLOR);
    StaticMeshAddCube(b, (Vector3){  0.82f, 1.0f, -2.98f }, (Vector3){ 0.22f, 0.28f, 0.05f }, VEH_TAILLIGHT_COLOR);

    // Door mirrors (rotated sub-assembly of arm + housing + glass)
    AddPickupMirrorToBatch(b, (Vector3){ -1.02f, 1.70f, 1.65f }, -1.0f);
    AddPickupMirrorToBatch(b, (Vector3){  1.02f, 1.70f, 1.65f },  1.0f);

    // Wheels: tireGeom(0.48, 0.48, 0.36), rimGeom(0.24, 0.24, 0.37)
    AddWheelToBatch(b, (Vector3){ -1.05f, 0.48f,  2.2f }, 0.48f, 0.36f, 0.24f, 0.37f, VEH_BLACK_COLOR, VEH_CHROME_COLOR);
    AddWheelToBatch(b, (Vector3){  1.05f, 0.48f,  2.2f }, 0.48f, 0.36f, 0.24f, 0.37f, VEH_BLACK_COLOR, VEH_CHROME_COLOR);
    AddWheelToBatch(b, (Vector3){ -1.05f, 0.48f, -2.0f }, 0.48f, 0.36f, 0.24f, 0.37f, VEH_BLACK_COLOR, VEH_CHROME_COLOR);
    AddWheelToBatch(b, (Vector3){  1.05f, 0.48f, -2.0f }, 0.48f, 0.36f, 0.24f, 0.37f, VEH_BLACK_COLOR, VEH_CHROME_COLOR);

    UploadStaticMeshBatch(b);

    return pickup;
}

void DrawPickup(const Pickup *pickup)
{
    if (!pickup->batch.initialized) return;

    Matrix transform = VehicleWorldTransform(pickup->position, pickup->rotationY, pickup->scale);
    DrawMesh(pickup->batch.mesh, pickup->batch.material, transform);
}

void UnloadPickup(Pickup *pickup)
{
    if (!pickup) return;
    UnloadStaticMeshBatch(&pickup->batch);
}
