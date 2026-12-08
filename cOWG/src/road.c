#include "road.h"
#include "raymath.h"
#include "rlgl.h"
#define ROAD_LENGTH 50.0f
#define ROAD_WIDTH   14.0f
#define LANE_WIDTH    3.5f

static Model roadModel;
static Mesh roadMesh;
static Material roadMaterial;

void InitRoad(void)
{
    roadMesh = GenMeshCube(ROAD_WIDTH, 0.1f, ROAD_LENGTH);

    roadModel = LoadModelFromMesh(roadMesh);

    roadMaterial = LoadMaterialDefault();

    roadMaterial.maps[MATERIAL_MAP_DIFFUSE].color =
        (Color){45,45,45,255};

    roadModel.materials[0] = roadMaterial;
}

void UnloadRoad(void)
{
    UnloadModel(roadModel);
}

static void DrawRoadSurface(Vector3 position,float width,float length)
{
    DrawModel(
        roadModel,
        position,
        1.0f,
        WHITE
    );
}

static void DrawCenterLine(Vector3 position,float length)
{
    DrawCube(
        (Vector3){
            position.x,
            position.y+0.06f,
            position.z
        },
        0.25f,
        0.02f,
        length,
        YELLOW
    );
}

static void DrawEdgeLine(float x,float z,float offset,float length)
{
    DrawCube(
        (Vector3){
            x+offset,
            0.07f,
            z
        },
        0.15f,
        0.02f,
        length,
        RAYWHITE
    );
}

void DrawRoad(void)
{
    DrawRoadSurface(
        (Vector3){0.0f,-0.05f,0.0f},
        ROAD_WIDTH,
        ROAD_LENGTH
    );

    DrawCenterLine(
        (Vector3){0.0f,0.0f,0.0f},
        ROAD_LENGTH
    );

    DrawEdgeLine(
        0.0f,
        0.0f,
        ROAD_WIDTH*0.5f-0.2f,
        ROAD_LENGTH
    );

    DrawEdgeLine(
        0.0f,
        0.0f,
        -(ROAD_WIDTH*0.5f-0.2f),
        ROAD_LENGTH
    );
}


void DrawRoadSegment(float x,float z,float rotation)
{
    rlPushMatrix();

    rlTranslatef(x,0.0f,z);
    rlRotatef(rotation,0.0f,1.0f,0.0f);

    DrawRoadSurface(
        (Vector3){0.0f,0.09f,0.0f},
        ROAD_WIDTH,
        ROAD_LENGTH
    );

    DrawCenterLine(
        (Vector3){0.0f,0.09f,0.0f},
        ROAD_LENGTH
    );

    DrawEdgeLine(
        0.0f,
        0.09f,
        ROAD_WIDTH*0.5f-0.2f,
        ROAD_LENGTH
    );

    DrawEdgeLine(
        0.0f,
        0.09f,
        -(ROAD_WIDTH*0.5f-0.2f),
        ROAD_LENGTH
    );

    rlPopMatrix();
}

void DrawIntersection(float x,float z)
{
    DrawRoadSegment(x,z,0.0f);
    DrawRoadSegment(x,z,90.0f);
}
