#include "pedestrian.h"
#include <stdlib.h>
#include <math.h>

#define PEDESTRIAN_ARRIVE_DIST 0.6f   // how close counts as "reached the target"
#define PEDESTRIAN_MIN_WAIT    0.6f   // seconds
#define PEDESTRIAN_MAX_WAIT    3.0f   // seconds

static Pedestrian pedestrians[MAX_PEDESTRIANS];
static int        pedestrianCount = 0;

static float RandRange(float lo, float hi)
{
    return lo + ((float)rand() / (float)RAND_MAX) * (hi - lo);
}

static Vector3 PickWanderTarget(Vector3 home, float radius)
{
    float angle = RandRange(0.0f, 2.0f * PI);
    float dist  = RandRange(0.0f, radius);
    return (Vector3){ home.x + cosf(angle) * dist, home.y, home.z + sinf(angle) * dist };
}

void InitPedestrians(void)
{
    pedestrianCount = 0;
}

void SpawnPedestrian(Vector3 position, float wanderRadius, bool jogger)
{
    if (pedestrianCount >= MAX_PEDESTRIANS) return;

    Pedestrian *p = &pedestrians[pedestrianCount];

    p->batman       = CreateLegoBatman(position);
    p->batman.position = position; // make sure the ground-snapped y we were given sticks

    p->home         = position;
    p->wanderRadius = wanderRadius;
    p->target       = PickWanderTarget(position, wanderRadius);
    p->waitTimer    = RandRange(0.0f, PEDESTRIAN_MAX_WAIT); // stagger initial pauses
    p->jogger       = jogger;

    pedestrianCount++;
}

void ScatterPedestriansClustered(float mapHalfSize, int clusterCount,
                                  int minPerCluster, int maxPerCluster,
                                  float clusterRadius, float wanderRadius,
                                  float joggerChance,
                                  float (*terrainHeightFunc)(float, float))
{
    if (maxPerCluster < minPerCluster) maxPerCluster = minPerCluster;

    for (int c = 0; c < clusterCount; c++)
    {
        float centerX = RandRange(-mapHalfSize, mapHalfSize);
        float centerZ = RandRange(-mapHalfSize, mapHalfSize);

        int spread = maxPerCluster - minPerCluster;
        int countInCluster = minPerCluster + (spread > 0 ? (rand() % (spread + 1)) : 0);

        for (int i = 0; i < countInCluster; i++)
        {
            float angle = RandRange(0.0f, 2.0f * PI);
            float dist  = RandRange(0.0f, clusterRadius);

            float x = centerX + cosf(angle) * dist;
            float z = centerZ + sinf(angle) * dist;
            float y = terrainHeightFunc ? terrainHeightFunc(x, z) : 0.0f;

            bool jogger = (RandRange(0.0f, 1.0f) < joggerChance);

            SpawnPedestrian((Vector3){ x, y, z }, wanderRadius, jogger);
        }
    }
}

void UpdatePedestrians(float dt, float (*terrainHeightFunc)(float, float))
{
    for (int i = 0; i < pedestrianCount; i++)
    {
        Pedestrian *p = &pedestrians[i];

        Vector3 toTarget = {
            p->target.x - p->batman.position.x,
            0.0f,
            p->target.z - p->batman.position.z
        };
        float dist = sqrtf(toTarget.x * toTarget.x + toTarget.z * toTarget.z);

        Vector3 moveDir = { 0.0f, 0.0f, 0.0f };

        if (dist > PEDESTRIAN_ARRIVE_DIST)
        {
            // Unit direction toward the target -- same shape as the WASD
            // vectors the player path feeds into UpdateLegoBatman.
            moveDir.x = toTarget.x / dist;
            moveDir.z = toTarget.z / dist;
        }
        else if (p->waitTimer > 0.0f)
        {
            p->waitTimer -= dt;
        }
        else
        {
            p->target    = PickWanderTarget(p->home, p->wanderRadius);
            p->waitTimer = RandRange(PEDESTRIAN_MIN_WAIT, PEDESTRIAN_MAX_WAIT);
        }

        UpdateLegoBatman(&p->batman, moveDir, false, p->jogger, terrainHeightFunc, dt);
    }
}

void DrawPedestrians(void)
{
    for (int i = 0; i < pedestrianCount; i++)
    {
        DrawLegoBatman(&pedestrians[i].batman);
    }
}
