#ifndef BUS_STATION_H
#define BUS_STATION_H

#include "raylib.h"
#include "staticMesh.h"
#include "vehicalsCreation.h"

#define BUS_STATION_MAX_BAYS 6

typedef struct BusStation
{
    Vector3 position;
    float   rotationY;      // degrees, yaw around Y axis
    float   scale;
	Vector3 busLocalOffset[BUS_STATION_MAX_BAYS];
	StaticMeshBatch batch;  // platform, canopy roof, pillars, benches, sign

    int     busCount;
    Bus     buses[BUS_STATION_MAX_BAYS];
} BusStation;

BusStation CreateBusStation(Vector3 position, float rotationY, float scale,
                             int busCount, Color busColor);
void DrawBusStation(const BusStation *station);
void UnloadBusStation(BusStation *station);

#endif // BUS_STATION_H
