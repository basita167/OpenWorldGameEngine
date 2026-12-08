#ifndef FINANCIAL_CITY_H
#define FINANCIAL_CITY_H
#include "raylib.h"
#include "raymath.h"
#include "staticMesh.h"

typedef struct FinancialCity
{
    Vector3 position;
    float groundSize;
    StaticMeshBatch batch;
} FinancialCity;

FinancialCity CreateFinancialCity(Vector3 position);
void DrawFinancialCity(const FinancialCity *city);
void UnloadFinancialCity(FinancialCity *city);
#endif
