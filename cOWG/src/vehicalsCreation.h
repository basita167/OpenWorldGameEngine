#ifndef VEHICALS_CREATION_H
#define VEHICALS_CREATION_H
#include "raylib.h"
#include "staticMesh.h"

typedef struct Car {
    Vector3 position;
    float   rotationY;   // degrees, yaw around Y axis
    float   scale;
    Color   bodyColor;
    StaticMeshBatch batch;
} Car;

Car  CreateCar(Vector3 position, float rotationY, float scale, Color bodyColor);
void DrawCar(const Car *car);
void UnloadCar(Car *car);

typedef struct Bus {
    Vector3 position;
    float   rotationY;   // degrees, yaw around Y axis
    float   scale;
    Color   bodyColor;
    StaticMeshBatch batch;
} Bus;

Bus  CreateBus(Vector3 position, float rotationY, float scale, Color bodyColor);
void DrawBus(const Bus *bus);
void UnloadBus(Bus *bus);

typedef struct Pickup {
    Vector3 position;
    float   rotationY;   // degrees, yaw around Y axis
    float   scale;
    Color   bodyColor;
    StaticMeshBatch batch;
} Pickup;

Pickup CreatePickup(Vector3 position, float rotationY, float scale, Color bodyColor);
void   DrawPickup(const Pickup *pickup);
void   UnloadPickup(Pickup *pickup);

#endif // VEHICALS_CREATION_H
