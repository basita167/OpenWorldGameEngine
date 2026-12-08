#ifndef WAREHOUSE_H
#define WAREHOUSE_H

#include "raylib.h"

typedef struct Warehouse {
    Vector3 position;
} Warehouse;

Warehouse CreateWarehouse(Vector3 position);
void DrawWarehouse(const Warehouse *warehouse);
void UnloadWarehouse(Warehouse *warehouse);

#endif

