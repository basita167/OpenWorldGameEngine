#ifndef ROAD_H
#define ROAD_H

#include "raylib.h"

void InitRoad(void);
void DrawRoad(void);
void UnloadRoad(void);
void DrawRoadSegment(float x,float z,float rotation);
void DrawIntersection(float x,float z);
#endif
