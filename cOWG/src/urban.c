#include "urban.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include "staticMesh.h"

#define URBAN_COLOR_WHITE        (Color){255,255,255,255}
#define URBAN_COLOR_BLACK        (Color){17,17,17,255}
#define URBAN_COLOR_GREY         (Color){128,128,128,255}
#define URBAN_COLOR_LIGHT_GREY   (Color){190,190,190,255}
#define URBAN_COLOR_DARK_GREY    (Color){70,70,70,255}
#define URBAN_COLOR_BLUE         (Color){45,110,180,255}
#define URBAN_COLOR_LIGHT_BLUE   (Color){120,190,235,255}
#define URBAN_COLOR_DARK_BLUE    (Color){25,60,110,255}
#define URBAN_COLOR_RED          (Color){180,45,45,255}
#define URBAN_COLOR_DARK_RED     (Color){107,45,36,255}
#define URBAN_COLOR_GREEN        (Color){65,140,75,255}
#define URBAN_COLOR_DARK_GREEN   (Color){35,90,45,255}
#define URBAN_COLOR_YELLOW       (Color){230,200,55,255}
#define URBAN_COLOR_ORANGE       (Color){220,120,40,255}
#define URBAN_COLOR_BROWN        (Color){109,76,65,255}
#define URBAN_COLOR_DARK_BROWN   (Color){70,45,35,255}
#define URBAN_COLOR_CREAM        (Color){231,220,197,255}
#define URBAN_COLOR_BEIGE        (Color){210,195,165,255}
#define URBAN_COLOR_CONCRETE     (Color){153,153,153,255}
#define URBAN_COLOR_ASPHALT      (Color){55,55,55,255}
#define URBAN_COLOR_GLASS        (Color){159,215,255,255}
#define URBAN_COLOR_DARK_GLASS   (Color){75,111,138,255}
#define URBAN_COLOR_WOOD         (Color){109,76,65,255}
#define URBAN_COLOR_METAL        (Color){180,180,180,255}
#define URBAN_COLOR_CHROME       (Color){188,188,188,255}
#define URBAN_COLOR_LIGHT        (Color){255,242,168,255}
#define URBAN_COLOR_CUSHION      (Color){255,68,68,255}
#define URBAN_COLOR_STONE        (Color){160,160,160,255}
#define URBAN_COLOR_FLOOR        (Color){216,216,216,255}


/* ============================================================
 * MATERIALS
 * ============================================================ */
void InitUrbanMaterials(void)
{

}


/* ============================================================
 * REUSABLE MESH BATCHES
 * ============================================================ */

/*
 * HOUSE
 */

static StaticMeshBatch houseWallBatch;
static StaticMeshBatch houseConcreteBatch;
static StaticMeshBatch houseRoofBatch;
static StaticMeshBatch houseWoodBatch;
static StaticMeshBatch houseGlassBatch;
static StaticMeshBatch houseChromeBatch;


/*
 * BEDROOM INTERIOR
 */

static StaticMeshBatch bedroomWoodBatch;
static StaticMeshBatch bedroomMattressBatch;
static StaticMeshBatch bedroomBlackBatch;
static StaticMeshBatch bedroomStoneBatch;
static StaticMeshBatch bedroomFloorBatch;
static StaticMeshBatch bedroomMirrorBatch;
static StaticMeshBatch bedroomLampBatch;


/*
 * COTTAGE
 */

static StaticMeshBatch cottageWallBatch;
static StaticMeshBatch cottageRoofBatch;
static StaticMeshBatch cottageWoodBatch;
static StaticMeshBatch cottageGlassBatch;
static StaticMeshBatch cottageStoneBatch;
static StaticMeshBatch cottageFloorBatch;
static StaticMeshBatch cottagePathBatch;


/*
 * SHOP
 */

static StaticMeshBatch shopWallBatch;
static StaticMeshBatch shopRoofBatch;
static StaticMeshBatch shopFloorBatch;
static StaticMeshBatch shopWoodBatch;
static StaticMeshBatch shopGlassBatch;
static StaticMeshBatch shopCushionBatch;
static StaticMeshBatch shopBlackBatch;
static StaticMeshBatch shopParkingBatch;


/*
 * PETROL STATION
 */

static StaticMeshBatch petrolConcreteBatch;
static StaticMeshBatch petrolWallBatch;
static StaticMeshBatch petrolRoofBatch;
static StaticMeshBatch petrolFloorBatch;
static StaticMeshBatch petrolMetalBatch;
static StaticMeshBatch petrolChromeBatch;
static StaticMeshBatch petrolGlassBatch;
static StaticMeshBatch petrolWoodBatch;
static StaticMeshBatch petrolBlackBatch;
static StaticMeshBatch petrolMarkingBatch;
static StaticMeshBatch petrolLightBatch;
static StaticMeshBatch petrolCounterBatch;


/* ============================================================
 * MATERIAL HELPERS
 * ============================================================ */

static Material CreateUrbanMaterial(
    Color color,
    float roughness,
    float metalness
)
{
    Material material = LoadMaterialDefault();

    material.maps[MATERIAL_MAP_DIFFUSE].color = color;

#if defined(MATERIAL_MAP_ROUGHNESS)
    material.maps[MATERIAL_MAP_ROUGHNESS].color =
    (Color){
        (unsigned char)(roughness * 255.0f),
        (unsigned char)(roughness * 255.0f),
        (unsigned char)(roughness * 255.0f),
        255
    };
#endif

#if defined(MATERIAL_MAP_METALNESS)
    material.maps[MATERIAL_MAP_METALNESS].color =
    (Color){
        (unsigned char)(metalness * 255.0f),
        (unsigned char)(metalness * 255.0f),
        (unsigned char)(metalness * 255.0f),
        255
    };
#endif

    return material;
}


/* ============================================================
 * BATCH HELPERS
 * ============================================================ */

static void InitBatch(
    StaticMeshBatch *batch,
    int capacity
)
{
    InitStaticMeshBatch(batch, capacity);
}


/* ============================================================
 * DRAW BATCH WITH TRANSFORM
 * ============================================================ */

static void DrawBatchAt(
    const StaticMeshBatch *batch,
    Vector3 position,
    float rotationY
)
{
    if (!batch || !batch->initialized)
        return;

    Matrix transform =
        MatrixMultiply(
            MatrixTranslate(
                position.x,
                position.y,
                position.z
            ),
            MatrixRotate(
                (Vector3){0.0f, 1.0f, 0.0f},
                rotationY
            )
        );

    DrawMesh(
        batch->mesh,
        batch->material,
        transform
    );
}
static void BuildHouseGeometry(void)
{
    InitBatch(&houseWallBatch, 2048);
    InitBatch(&houseConcreteBatch, 512);
    InitBatch(&houseRoofBatch, 512);
    InitBatch(&houseWoodBatch, 512);
    InitBatch(&houseGlassBatch, 512);
    InitBatch(&houseChromeBatch, 128);
    StaticMeshAddCube(
        &houseConcreteBatch,
        (Vector3){0.0f,0.2f,0.0f},
        (Vector3){10.5f,0.4f,10.5f},
        URBAN_COLOR_CONCRETE
    );
    const float hWallT = 0.3f;
    const float hHalfX = 5.0f;
    const float hHalfZ = 5.0f;
    const float hWallBotY = 0.2f;
    const float hWallTopY = 8.2f;
    const float wallHeight =
        hWallTopY - hWallBotY;
    const float wallCenterY =
        (hWallTopY + hWallBotY) * 0.5f;
    const float hFrontZ =
        hHalfZ - hWallT * 0.5f;

    const float hBackZ =
        -hHalfZ + hWallT * 0.5f;

    const float hLeftX =
        -hHalfX + hWallT * 0.5f;

    const float hRightX =
        hHalfX - hWallT * 0.5f;


    /*
     * --------------------------------------------------------
     * Back wall
     * --------------------------------------------------------
     */

    StaticMeshAddCube(
        &houseWallBatch,
        (Vector3){0.0f,wallCenterY,hBackZ},
        (Vector3){10.0f,8.0f,0.3f},
        URBAN_COLOR_CREAM
    );


    /*
     * --------------------------------------------------------
     * Front walls
     * --------------------------------------------------------
     */

    StaticMeshAddCube(
        &houseWallBatch,
        (Vector3){-4.45f,wallCenterY,hFrontZ},
        (Vector3){1.1f,8.0f,0.3f},
        URBAN_COLOR_CREAM
    );

    StaticMeshAddCube(
        &houseWallBatch,
        (Vector3){-2.1f,wallCenterY,hFrontZ},
        (Vector3){1.2f,8.0f,0.3f},
        URBAN_COLOR_CREAM
    );

    StaticMeshAddCube(
        &houseWallBatch,
        (Vector3){2.1f,wallCenterY,hFrontZ},
        (Vector3){1.2f,8.0f,0.3f},
        URBAN_COLOR_CREAM
    );

    StaticMeshAddCube(
        &houseWallBatch,
        (Vector3){4.45f,wallCenterY,hFrontZ},
        (Vector3){1.1f,8.0f,0.3f},
        URBAN_COLOR_CREAM
    );


    /*
     * --------------------------------------------------------
     * Front windows lower/upper wall sections
     * --------------------------------------------------------
     */

    const float frontWindowX[2] =
    {
        -3.0f,
         3.0f
    };

    for (int i = 0; i < 2; i++)
    {
        float wx = frontWindowX[i];

        StaticMeshAddCube(
            &houseWallBatch,
            (Vector3){
                wx,
                (4.1f + hWallBotY) * 0.5f,
                hFrontZ
            },
            (Vector3){1.8f,3.9f,0.3f},
            URBAN_COLOR_CREAM
        );

        StaticMeshAddCube(
            &houseWallBatch,
            (Vector3){
                wx,
                (hWallTopY + 5.9f) * 0.5f,
                hFrontZ
            },
            (Vector3){1.8f,2.3f,0.3f},
            URBAN_COLOR_CREAM
        );
    }


    /*
     * --------------------------------------------------------
     * Door top
     * --------------------------------------------------------
     */

    StaticMeshAddCube(
        &houseWallBatch,
        (Vector3){
            2.0f,
            (hWallTopY + 3.5f) * 0.5f,
            hFrontZ
        },
        (Vector3){1.8f,4.7f,0.3f},
        URBAN_COLOR_CREAM
    );


    /*
     * --------------------------------------------------------
     * Side walls
     * --------------------------------------------------------
     */

    const float sideX[2] =
    {
        hLeftX,
        hRightX
    };

    for (int side = 0; side < 2; side++)
    {
        float wallX = sideX[side];

        StaticMeshAddCube(
            &houseWallBatch,
            (Vector3){
                wallX,
                wallCenterY,
                -3.95f
            },
            (Vector3){0.3f,8.0f,2.1f},
            URBAN_COLOR_CREAM
        );

        StaticMeshAddCube(
            &houseWallBatch,
            (Vector3){
                wallX,
                wallCenterY,
                0.0f
            },
            (Vector3){0.3f,8.0f,2.2f},
            URBAN_COLOR_CREAM
        );

        StaticMeshAddCube(
            &houseWallBatch,
            (Vector3){
                wallX,
                wallCenterY,
                3.95f
            },
            (Vector3){0.3f,8.0f,2.1f},
            URBAN_COLOR_CREAM
        );


        const float wz[2] =
        {
            -2.0f,
             2.0f
        };

        for (int j = 0; j < 2; j++)
        {
            StaticMeshAddCube(
                &houseWallBatch,
                (Vector3){
                    wallX,
                    (4.1f + hWallBotY) * 0.5f,
                    wz[j]
                },
                (Vector3){0.3f,3.9f,1.8f},
                URBAN_COLOR_CREAM
            );

            StaticMeshAddCube(
                &houseWallBatch,
                (Vector3){
                    wallX,
                    (hWallTopY + 5.9f) * 0.5f,
                    wz[j]
                },
                (Vector3){0.3f,2.3f,1.8f},
                URBAN_COLOR_CREAM
            );
        }
    }


    /*
     * --------------------------------------------------------
     * Roof
     * --------------------------------------------------------
     */

    StaticMeshAddCylinder(
        &houseRoofBatch,
        (Vector3){0.0f,10.2f,0.0f},
        0.0f,
        7.5f,
        4.0f,
        4,
        URBAN_COLOR_DARK_RED
    );


    /*
     * --------------------------------------------------------
     * Door
     * --------------------------------------------------------
     */

    StaticMeshAddCube(
        &houseWoodBatch,
        (Vector3){0.0f,1.75f,5.11f},
        (Vector3){1.8f,3.5f,0.18f},
        URBAN_COLOR_WOOD
    );


    /*
     * --------------------------------------------------------
     * Door handle
     * --------------------------------------------------------
     */

    StaticMeshAddSphere(
        &houseChromeBatch,
        (Vector3){0.6f,1.7f,5.22f},
        0.08f,
        URBAN_COLOR_CHROME
    );


    /*
     * --------------------------------------------------------
     * Windows
     * --------------------------------------------------------
     */

    StaticMeshAddCube(
        &houseGlassBatch,
        (Vector3){-3.0f,5.0f,5.08f},
        (Vector3){1.8f,1.8f,0.12f},
        URBAN_COLOR_GLASS
    );

    StaticMeshAddCube(
        &houseGlassBatch,
        (Vector3){3.0f,5.0f,5.08f},
        (Vector3){1.8f,1.8f,0.12f},
        URBAN_COLOR_GLASS
    );


    /*
     * Side windows
     */

    StaticMeshAddCube(
        &houseGlassBatch,
        (Vector3){-5.08f,5.0f,-2.0f},
        (Vector3){0.12f,1.8f,1.8f},
        URBAN_COLOR_GLASS
    );

    StaticMeshAddCube(
        &houseGlassBatch,
        (Vector3){-5.08f,5.0f,2.0f},
        (Vector3){0.12f,1.8f,1.8f},
        URBAN_COLOR_GLASS
    );

    StaticMeshAddCube(
        &houseGlassBatch,
        (Vector3){5.08f,5.0f,-2.0f},
        (Vector3){0.12f,1.8f,1.8f},
        URBAN_COLOR_GLASS
    );

    StaticMeshAddCube(
        &houseGlassBatch,
        (Vector3){5.08f,5.0f,2.0f},
        (Vector3){0.12f,1.8f,1.8f},
        URBAN_COLOR_GLASS
    );


    /*
     * --------------------------------------------------------
     * Chimney
     * --------------------------------------------------------
     */

    StaticMeshAddCube(
        &houseConcreteBatch,
        (Vector3){2.8f,11.3f,-1.5f},
        (Vector3){0.8f,2.5f,0.8f},
        URBAN_COLOR_CONCRETE
    );


    /*
     * --------------------------------------------------------
     * Porch
     * --------------------------------------------------------
     */

    StaticMeshAddCube(
        &houseConcreteBatch,
        (Vector3){0.0f,0.13f,5.8f},
        (Vector3){3.2f,0.2f,1.5f},
        URBAN_COLOR_CONCRETE
    );
}

/* ============================================================
 * BEDROOM INTERIOR
 * ============================================================ */

static void BuildBedroomInterior(void)
{
    InitBatch(&bedroomWoodBatch, 512);
    InitBatch(&bedroomMattressBatch, 512);
    InitBatch(&bedroomBlackBatch, 128);
    InitBatch(&bedroomStoneBatch, 128);
    InitBatch(&bedroomFloorBatch, 128);
    InitBatch(&bedroomMirrorBatch, 64);
    InitBatch(&bedroomLampBatch, 128);

    /*
     * --------------------------------------------------------
     * Bed frame
     * --------------------------------------------------------
     */

    StaticMeshAddCube(
        &bedroomWoodBatch,
        (Vector3){-2.0f,0.25f,2.0f},
        (Vector3){3.2f,0.45f,2.2f},
        URBAN_COLOR_WOOD
    );


    /*
     * Mattress
     */

    StaticMeshAddCube(
        &bedroomMattressBatch,
        (Vector3){-2.0f,0.7f,2.0f},
        (Vector3){3.0f,0.45f,2.0f},
        URBAN_COLOR_WHITE
    );


    /*
     * Pillows
     */

    StaticMeshAddCube(
        &bedroomMattressBatch,
        (Vector3){-2.8f,1.0f,1.4f},
        (Vector3){0.8f,0.18f,0.55f},
        URBAN_COLOR_WHITE
    );

    StaticMeshAddCube(
        &bedroomMattressBatch,
        (Vector3){-1.2f,1.0f,1.4f},
        (Vector3){0.8f,0.18f,0.55f},
        URBAN_COLOR_WHITE
    );


    /*
     * Headboard
     */

    StaticMeshAddCube(
        &bedroomWoodBatch,
        (Vector3){-2.0f,1.0f,0.95f},
        (Vector3){3.2f,1.2f,0.15f},
        URBAN_COLOR_WOOD
    );


    /*
     * Side table
     */

    StaticMeshAddCube(
        &bedroomWoodBatch,
        (Vector3){0.1f,0.35f,2.0f},
        (Vector3){0.7f,0.7f,0.7f},
        URBAN_COLOR_WOOD
    );


    /*
     * --------------------------------------------------------
     * TV
     * --------------------------------------------------------
     */

    StaticMeshAddCube(
        &bedroomBlackBatch,
        (Vector3){1.2f,4.0f,-3.6f},
        (Vector3){2.0f,1.2f,0.08f},
        URBAN_COLOR_BLACK
    );

    StaticMeshAddCube(
        &bedroomStoneBatch,
        (Vector3){3.8f,1.2f,-2.0f},
        (Vector3){0.15f,1.3f,0.15f},
        URBAN_COLOR_STONE
    );


    /*
     * --------------------------------------------------------
     * Bathroom floor
     * --------------------------------------------------------
     */

    StaticMeshAddCube(
        &bedroomFloorBatch,
        (Vector3){2.8f,0.05f,2.8f},
        (Vector3){2.5f,0.1f,2.5f},
        URBAN_COLOR_FLOOR
    );


    /*
     * Toilet
     */

    StaticMeshAddCylinder(
        &bedroomStoneBatch,
        (Vector3){2.2f,0.25f,2.8f},
        0.3f,
        0.35f,
        0.45f,
        16,
        URBAN_COLOR_STONE
    );

    StaticMeshAddCube(
        &bedroomFloorBatch,
        (Vector3){2.2f,0.72f,2.6f},
        (Vector3){0.45f,0.55f,0.18f},
        URBAN_COLOR_FLOOR
    );


    /*
     * Sink stand
     */

    StaticMeshAddCylinder(
        &bedroomStoneBatch,
        (Vector3){3.45f,0.35f,2.4f},
        0.08f,
        0.08f,
        0.7f,
        10,
        URBAN_COLOR_STONE
    );


    /*
     * Sink
     */

    StaticMeshAddCylinder(
        &bedroomStoneBatch,
        (Vector3){3.45f,0.75f,2.4f},
        0.25f,
        0.20f,
        0.12f,
        18,
        URBAN_COLOR_STONE
    );


    /*
     * Mirror
     */

    StaticMeshAddCube(
        &bedroomMirrorBatch,
        (Vector3){3.45f,1.6f,1.62f},
        (Vector3){0.7f,0.8f,0.03f},
        URBAN_COLOR_DARK_GLASS
    );


    /*
     * Ceiling bulb
     */

    StaticMeshAddSphere(
        &bedroomLampBatch,
        (Vector3){0.0f,3.4f,0.0f},
        0.15f,
        URBAN_COLOR_LIGHT
    );
}


/* ============================================================
 * COTTAGE
 * ============================================================ */

static void BuildCottageGeometry(void)
{
    InitBatch(&cottageWallBatch, 2048);
    InitBatch(&cottageRoofBatch, 256);
    InitBatch(&cottageWoodBatch, 1024);
    InitBatch(&cottageGlassBatch, 256);
    InitBatch(&cottageStoneBatch, 128);
    InitBatch(&cottageFloorBatch, 256);
    InitBatch(&cottagePathBatch, 64);

    const float cWallT = 0.3f;

    const float cHalfX = 4.25f;
    const float cHalfZ = 4.25f;

    const float cWallBotY = 0.8f;
    const float cWallTopY = 6.0f;

    const float wallHeight =
        cWallTopY - cWallBotY;

    const float wallCenterY =
        (cWallTopY + cWallBotY) * 0.5f;

    const float cFrontZ =
        cHalfZ - cWallT * 0.5f;

    const float cBackZ =
        -cHalfZ + cWallT * 0.5f;

    const float cLeftX =
        -cHalfX + cWallT * 0.5f;

    const float cRightX =
        cHalfX - cWallT * 0.5f;


    /*
     * Back
     */

    StaticMeshAddCube(
        &cottageWallBatch,
        (Vector3){0.0f,wallCenterY,cBackZ},
        (Vector3){8.5f,wallHeight,cWallT},
        URBAN_COLOR_CREAM
    );


    /*
     * Front wall margins
     */

    StaticMeshAddCube(
        &cottageWallBatch,
        (Vector3){-3.725f,wallCenterY,cFrontZ},
        (Vector3){1.05f,wallHeight,cWallT},
        URBAN_COLOR_CREAM
    );

    StaticMeshAddCube(
        &cottageWallBatch,
        (Vector3){-1.15f,wallCenterY,cFrontZ},
        (Vector3){0.9f,wallHeight,cWallT},
        URBAN_COLOR_CREAM
    );

    StaticMeshAddCube(
        &cottageWallBatch,
        (Vector3){1.175f,wallCenterY,cFrontZ},
        (Vector3){0.85f,wallHeight,cWallT},
        URBAN_COLOR_CREAM
    );

    StaticMeshAddCube(
        &cottageWallBatch,
        (Vector3){3.725f,wallCenterY,cFrontZ},
        (Vector3){1.05f,wallHeight,cWallT},
        URBAN_COLOR_CREAM
    );


    /*
     * Front windows bottom/top strips
     */

    const float wx[2] =
    {
        -2.4f,
         2.4f
    };

    for (int i = 0; i < 2; i++)
    {
        StaticMeshAddCube(
            &cottageWallBatch,
            (Vector3){
                wx[i],
                (2.9f + cWallBotY) * 0.5f,
                cFrontZ
            },
            (Vector3){1.6f,2.9f-cWallBotY,cWallT},
            URBAN_COLOR_CREAM
        );

        StaticMeshAddCube(
            &cottageWallBatch,
            (Vector3){
                wx[i],
                (cWallTopY + 4.5f) * 0.5f,
                cFrontZ
            },
            (Vector3){1.6f,cWallTopY-4.5f,cWallT},
            URBAN_COLOR_CREAM
        );
    }


    /*
     * Door top
     */

    StaticMeshAddCube(
        &cottageWallBatch,
        (Vector3){
            0.0f,
            (cWallTopY + 3.8f) * 0.5f,
            cFrontZ
        },
        (Vector3){1.5f,cWallTopY-3.8f,cWallT},
        URBAN_COLOR_CREAM
    );


    /*
     * Side walls
     */

    const float sideX[2] =
    {
        cLeftX,
        cRightX
    };

    for (int i = 0; i < 2; i++)
    {
        StaticMeshAddCube(
            &cottageWallBatch,
            (Vector3){
                sideX[i],
                wallCenterY,
                -3.075f
            },
            (Vector3){cWallT,wallHeight,3.4f},
            URBAN_COLOR_CREAM
        );

        StaticMeshAddCube(
            &cottageWallBatch,
            (Vector3){
                sideX[i],
                wallCenterY,
                3.075f
            },
            (Vector3){cWallT,wallHeight,3.4f},
            URBAN_COLOR_CREAM
        );

        StaticMeshAddCube(
            &cottageWallBatch,
            (Vector3){
                sideX[i],
                (2.9f+cWallBotY)*0.5f,
                0.0f
            },
            (Vector3){cWallT,2.9f-cWallBotY,1.6f},
            URBAN_COLOR_CREAM
        );

        StaticMeshAddCube(
            &cottageWallBatch,
            (Vector3){
                sideX[i],
                (cWallTopY+4.5f)*0.5f,
                0.0f
            },
            (Vector3){cWallT,cWallTopY-4.5f,1.6f},
            URBAN_COLOR_CREAM
        );
    }


    /*
     * Roof
     */

    StaticMeshAddCylinder(
        &cottageRoofBatch,
        (Vector3){0.0f,7.8f,0.0f},
        0.0f,
        7.0f,
        3.4f,
        4,
        URBAN_COLOR_DARK_RED
    );


    /*
     * Chimney
     */

    StaticMeshAddCube(
        &cottageStoneBatch,
        (Vector3){2.3f,9.0f,-1.8f},
        (Vector3){0.8f,2.4f,0.8f},
        URBAN_COLOR_STONE
    );


    /*
     * Gallery
     */

    StaticMeshAddCube(
        &cottageWoodBatch,
        (Vector3){0.0f,1.0f,5.7f},
        (Vector3){6.0f,0.25f,3.0f},
        URBAN_COLOR_WOOD
    );


    /*
     * Gallery roof
     */

    StaticMeshAddCube(
        &cottageRoofBatch,
        (Vector3){0.0f,5.7f,5.5f},
        (Vector3){6.5f,0.2f,3.3f},
        URBAN_COLOR_DARK_RED
    );


    /*
     * Pillars
     */

    for (int i = -1; i <= 1; i += 2)
    {
        StaticMeshAddCube(
            &cottageWoodBatch,
            (Vector3){
                i * 2.4f,
                3.3f,
                6.6f
            },
            (Vector3){0.25f,4.5f,0.25f},
            URBAN_COLOR_WOOD
        );
    }


    /*
     * Railings
     */

    StaticMeshAddCube(
        &cottageWoodBatch,
        (Vector3){-1.8f,2.0f,6.8f},
        (Vector3){1.4f,0.15f,0.15f},
        URBAN_COLOR_WOOD
    );

    StaticMeshAddCube(
        &cottageWoodBatch,
        (Vector3){1.8f,2.0f,6.8f},
        (Vector3){1.4f,0.15f,0.15f},
        URBAN_COLOR_WOOD
    );


    /*
     * Vertical railings
     */

    StaticMeshAddCube(
        &cottageWoodBatch,
        (Vector3){-1.2f,1.48f,6.8f},
        (Vector3){0.15f,1.2f,0.15f},
        URBAN_COLOR_WOOD
    );

    StaticMeshAddCube(
        &cottageWoodBatch,
        (Vector3){1.2f,1.48f,6.8f},
        (Vector3){0.15f,1.2f,0.15f},
        URBAN_COLOR_WOOD
    );


    /*
     * Side rails
     */

    StaticMeshAddCube(
        &cottageWoodBatch,
        (Vector3){-2.9f,1.6f,5.4f},
        (Vector3){0.15f,1.2f,2.5f},
        URBAN_COLOR_WOOD
    );

    StaticMeshAddCube(
        &cottageWoodBatch,
        (Vector3){2.9f,1.6f,5.4f},
        (Vector3){0.15f,1.2f,2.5f},
        URBAN_COLOR_WOOD
    );


    /*
     * Door
     */

    StaticMeshAddCube(
        &cottageWoodBatch,
        (Vector3){-0.8f,2.4f,5.0f},
        (Vector3){0.15f,2.8f,1.5f},
        URBAN_COLOR_DARK_BROWN
    );


    /*
     * Windows
     */

    StaticMeshAddCube(
        &cottageGlassBatch,
        (Vector3){-2.4f,3.7f,4.35f},
        (Vector3){1.6f,1.6f,0.1f},
        URBAN_COLOR_GLASS
    );

    StaticMeshAddCube(
        &cottageGlassBatch,
        (Vector3){2.4f,3.7f,4.35f},
        (Vector3){1.6f,1.6f,0.1f},
        URBAN_COLOR_GLASS
    );

    StaticMeshAddCube(
        &cottageGlassBatch,
        (Vector3){-4.3f,3.7f,0.0f},
        (Vector3){0.1f,1.6f,1.6f},
        URBAN_COLOR_GLASS
    );

    StaticMeshAddCube(
        &cottageGlassBatch,
        (Vector3){4.3f,3.7f,0.0f},
        (Vector3){0.1f,1.6f,1.6f},
        URBAN_COLOR_GLASS
    );


    /*
     * Garden path
     */

    StaticMeshAddCube(
        &cottagePathBatch,
        (Vector3){0.0f,0.03f,10.0f},
        (Vector3){2.0f,0.05f,6.0f},
        URBAN_COLOR_STONE
    );


    /*
     * Cottage floor
     */

    StaticMeshAddCube(
        &cottageFloorBatch,
        (Vector3){0.0f,0.4f,0.0f},
        (Vector3){
            cHalfX * 2.0f,
            cWallBotY,
            cHalfZ * 2.0f
        },
        URBAN_COLOR_FLOOR
    );
}

/* ============================================================
 * ELEGANT SHOP
 * ============================================================ */

static void BuildElegantShopGeometry(void)
{
    InitBatch(&shopWallBatch, 2048);
    InitBatch(&shopRoofBatch, 512);
    InitBatch(&shopFloorBatch, 256);
    InitBatch(&shopWoodBatch, 512);
    InitBatch(&shopGlassBatch, 256);
    InitBatch(&shopCushionBatch, 128);
    InitBatch(&shopBlackBatch, 128);
    InitBatch(&shopParkingBatch, 64);


    const float wallT = 0.3f;


    /*
     * Back wall
     */

    StaticMeshAddCube(
        &shopWallBatch,
        (Vector3){0.0f,4.0f,-5.0f+wallT*0.5f},
        (Vector3){14.0f,8.0f,0.3f},
        URBAN_COLOR_CREAM
    );


    /*
     * Side walls
     */

    const float sideX[2] =
    {
        -(7.0f-wallT*0.5f),
         (7.0f-wallT*0.5f)
    };

    for (int i = 0; i < 2; i++)
    {
        StaticMeshAddCube(
            &shopWallBatch,
            (Vector3){sideX[i],1.0f,0.0f},
            (Vector3){0.3f,2.0f,10.0f},
            URBAN_COLOR_CREAM
        );

        StaticMeshAddCube(
            &shopWallBatch,
            (Vector3){sideX[i],6.5f,0.0f},
            (Vector3){0.3f,3.0f,10.0f},
            URBAN_COLOR_CREAM
        );

        StaticMeshAddCube(
            &shopWallBatch,
            (Vector3){sideX[i],3.5f,3.25f},
            (Vector3){0.3f,3.0f,3.5f},
            URBAN_COLOR_CREAM
        );

        StaticMeshAddCube(
            &shopWallBatch,
            (Vector3){sideX[i],3.5f,-3.25f},
            (Vector3){0.3f,3.0f,3.5f},
            URBAN_COLOR_CREAM
        );

        StaticMeshAddCube(
            &shopGlassBatch,
            (Vector3){sideX[i],3.5f,0.0f},
            (Vector3){0.1f,3.0f,3.0f},
            URBAN_COLOR_GLASS
        );
    }


    /*
     * Front margins
     */

    StaticMeshAddCube(
        &shopWallBatch,
        (Vector3){-6.0f,4.0f,5.0f-wallT*0.5f},
        (Vector3){2.0f,8.0f,0.3f},
        URBAN_COLOR_CREAM
    );

    StaticMeshAddCube(
        &shopWallBatch,
        (Vector3){6.0f,4.0f,5.0f-wallT*0.5f},
        (Vector3){2.0f,8.0f,0.3f},
        URBAN_COLOR_CREAM
    );

    StaticMeshAddCube(
        &shopWallBatch,
        (Vector3){0.0f,7.0f,5.0f-wallT*0.5f},
        (Vector3){10.0f,2.0f,0.3f},
        URBAN_COLOR_CREAM
    );


    /*
     * Floor
     */

    StaticMeshAddCube(
        &shopFloorBatch,
        (Vector3){0.0f,wallT*0.5f,0.0f},
        (Vector3){14.0f,0.3f,10.0f},
        URBAN_COLOR_FLOOR
    );


    /*
     * Roof
     */

    StaticMeshAddCube(
        &shopRoofBatch,
        (Vector3){0.0f,8.3f,0.0f},
        (Vector3){15.0f,0.5f,11.0f},
        URBAN_COLOR_DARK_RED
    );


    /*
     * Front glass
     */

    StaticMeshAddCube(
        &shopGlassBatch,
        (Vector3){0.0f,3.5f,5.1f},
        (Vector3){10.0f,5.0f,0.2f},
        URBAN_COLOR_GLASS
    );


    /*
     * Door
     */

    StaticMeshAddCube(
        &shopWoodBatch,
        (Vector3){0.0f,2.0f,5.15f},
        (Vector3){1.8f,3.5f,0.18f},
        URBAN_COLOR_DARK_BROWN
    );


    /*
     * Header
     */

    StaticMeshAddCube(
        &shopWoodBatch,
        (Vector3){0.0f,4.15f,4.9f},
        (Vector3){2.3f,0.15f,0.3f},
        URBAN_COLOR_WOOD
    );


    /*
     * Awning
     */

    StaticMeshAddCube(
        &shopWoodBatch,
        (Vector3){0.0f,5.5f,6.0f},
        (Vector3){12.0f,0.2f,2.0f},
        URBAN_COLOR_DARK_BLUE
    );


    /*
     * Reception desk
     */

    StaticMeshAddCube(
        &shopWoodBatch,
        (Vector3){0.0f,wallT+0.6f,-2.0f},
        (Vector3){4.0f,1.2f,1.2f},
        URBAN_COLOR_WOOD
    );


    /*
     * Sofa
     */

    StaticMeshAddCube(
        &shopCushionBatch,
        (Vector3){-4.0f,wallT+0.25f,2.0f},
        (Vector3){3.0f,0.5f,1.2f},
        URBAN_COLOR_CUSHION
    );

    StaticMeshAddCube(
        &shopCushionBatch,
        (Vector3){-4.0f,wallT+0.9f,1.45f},
        (Vector3){3.0f,1.0f,0.3f},
        URBAN_COLOR_CUSHION
    );


    /*
     * Sofa arms
     */

    StaticMeshAddCube(
        &shopBlackBatch,
        (Vector3){-5.35f,wallT+0.3f,2.0f},
        (Vector3){0.3f,0.6f,1.2f},
        URBAN_COLOR_BLACK
    );

    StaticMeshAddCube(
        &shopBlackBatch,
        (Vector3){-2.65f,wallT+0.3f,2.0f},
        (Vector3){0.3f,0.6f,1.2f},
        URBAN_COLOR_BLACK
    );


    /*
     * Parking
     */

    StaticMeshAddCube(
        &shopParkingBatch,
        (Vector3){0.0f,0.01f,16.0f},
        (Vector3){48.0f,0.02f, 32.0f},
        URBAN_COLOR_ASPHALT
    );
}

 /* ============================================================
 * PETROL PUMP
 * ============================================================ */

static void BuildPetrolPumpGeometry(void)
{
    InitBatch(&petrolConcreteBatch, 512);
    InitBatch(&petrolWallBatch, 2048);
    InitBatch(&petrolRoofBatch, 512);
    InitBatch(&petrolFloorBatch, 512);
    InitBatch(&petrolMetalBatch, 1024);
    InitBatch(&petrolChromeBatch, 256);
    InitBatch(&petrolGlassBatch, 256);
    InitBatch(&petrolWoodBatch, 512);
    InitBatch(&petrolBlackBatch, 256);
    InitBatch(&petrolMarkingBatch, 512);
    InitBatch(&petrolLightBatch, 128);
    InitBatch(&petrolCounterBatch, 256);


    /*
     * ========================================================
     * FORECOURT
     * ========================================================
     */

    StaticMeshAddCube(
        &petrolConcreteBatch,
        (Vector3){0.0f,0.02f,0.0f},
        (Vector3){54.0f,0.04f,56.0f},
        URBAN_COLOR_CONCRETE
    );


    /*
     * Parking markings
     */

    for (int i = -8; i <= 8; i += 4)
    {
        StaticMeshAddCube(
            &petrolMarkingBatch,
            (Vector3){-10.0f,0.03f,(float)i},
            (Vector3){0.15f,0.02f,2.4f},
            URBAN_COLOR_WHITE
        );
    }


    /*
     * ========================================================
     * CONVENIENCE STORE
     * ========================================================
     */

    /*
     * Floor
     */

    StaticMeshAddCube(
        &petrolFloorBatch,
        (Vector3){0.0f,0.15f,-5.0f},
        (Vector3){14.0f,0.3f,10.0f},
        URBAN_COLOR_FLOOR
    );


    /*
     * Roof
     */

    StaticMeshAddCube(
        &petrolRoofBatch,
        (Vector3){0.0f,8.25f,-5.0f},
        (Vector3){15.0f,0.5f,11.0f},
        URBAN_COLOR_DARK_RED
    );


    /*
     * Back
     */

    StaticMeshAddCube(
        &petrolWallBatch,
        (Vector3){0.0f,4.0f,-10.0f},
        (Vector3){14.0f,8.0f,0.3f},
        URBAN_COLOR_CREAM
    );


    /*
     * Left / right bottom
     */

    StaticMeshAddCube(
        &petrolWallBatch,
        (Vector3){-7.0f,1.0f,-5.0f},
        (Vector3){0.3f,2.0f,10.0f},
        URBAN_COLOR_CREAM
    );

    StaticMeshAddCube(
        &petrolWallBatch,
        (Vector3){7.0f,1.0f,-5.0f},
        (Vector3){0.3f,2.0f,10.0f},
        URBAN_COLOR_CREAM
    );


    /*
     * Left / right top
     */

    StaticMeshAddCube(
        &petrolWallBatch,
        (Vector3){-7.0f,6.5f,-5.0f},
        (Vector3){0.3f,3.0f,10.0f},
        URBAN_COLOR_CREAM
    );

    StaticMeshAddCube(
        &petrolWallBatch,
        (Vector3){7.0f,6.5f,-5.0f},
        (Vector3){0.3f,3.0f,10.0f},
        URBAN_COLOR_CREAM
    );


    /*
     * Front margins
     */

    StaticMeshAddCube(
        &petrolWallBatch,
        (Vector3){-6.0f,4.0f,0.0f},
        (Vector3){2.0f,8.0f,0.3f},
        URBAN_COLOR_CREAM
    );

    StaticMeshAddCube(
        &petrolWallBatch,
        (Vector3){6.0f,4.0f,0.0f},
        (Vector3){2.0f,8.0f,0.3f},
        URBAN_COLOR_CREAM
    );

    StaticMeshAddCube(
        &petrolWallBatch,
        (Vector3){0.0f,7.0f,0.0f},
        (Vector3){10.0f,2.0f,0.3f},
        URBAN_COLOR_CREAM
    );


    /*
     * Front glass
     */

    StaticMeshAddCube(
        &petrolGlassBatch,
        (Vector3){0.0f,3.5f,0.08f},
        (Vector3){10.0f,5.0f,0.08f},
        URBAN_COLOR_DARK_GLASS
    );


    /*
     * Door
     */

    StaticMeshAddCube(
        &petrolGlassBatch,
        (Vector3){0.0f,1.8f,0.1f},
        (Vector3){1.8f,3.5f,0.18f},
        URBAN_COLOR_BLUE
    );


    /*
     * Store interior counter
     */

    StaticMeshAddCube(
        &petrolCounterBatch,
        (Vector3){0.0f,0.6f,-2.5f},
        (Vector3){4.0f,1.2f,1.2f},
        URBAN_COLOR_DARK_BLUE
    );


    /*
     * Rear shelves
     */

    for (int i = -4; i <= 4; i += 2)
    {
        StaticMeshAddCube(
            &petrolWoodBatch,
            (Vector3){(float)i,0.6f,-8.5f},
            (Vector3){1.8f,1.2f,0.54f},
            URBAN_COLOR_WOOD
        );
    }


    /*
     * Side shelves
     */

    for (int i = -2; i <= 2; i += 2)
    {
        StaticMeshAddCube(
            &petrolWoodBatch,
            (Vector3){-5.5f,0.6f,(float)i-5},
            (Vector3){1.08f,1.2f,1.4f},
            URBAN_COLOR_WOOD
        );

        StaticMeshAddCube(
            &petrolWoodBatch,
            (Vector3){5.5f,0.6f,(float)i-5},
            (Vector3){1.08f,1.2f,1.4f},
            URBAN_COLOR_WOOD
        );
    }


    /*
     * Sign board
     */

    StaticMeshAddCube(
        &petrolWoodBatch,
        (Vector3){0.0f,6.3f,0.15f},
        (Vector3){3.0f,0.9f,1.0f},
        URBAN_COLOR_RED
    );


    /*
     * ========================================================
     * CANOPY
     * ========================================================
     */

    StaticMeshAddCube(
        &petrolRoofBatch,
        (Vector3){0.0f,6.4f,7.0f},
        (Vector3){21.75f,0.4f,12.75f},
        URBAN_COLOR_METAL
    );
 /*
     * Canopy pillars
     */
    const Vector3 pillarPositions[4] =
    {
        {-8.0f,2.9f,3.0f},
        { 8.0f,2.9f,3.0f},
        {-8.0f,2.9f,11.0f},
        { 8.0f,2.9f,11.0f}
    };

    for (int i = 0; i < 4; i++)
    {
        StaticMeshAddCube(
            &petrolMetalBatch,
            pillarPositions[i],
            (Vector3){0.4f,6.7f,0.4f},
            URBAN_COLOR_METAL
        );
    }


    /*
     * ========================================================
     * CANOPY LIGHTS
     * ========================================================
     */

    for (int ix = -6; ix <= 6; ix += 6)
    {
        for (int iz = -3; iz <= 3; iz += 3)
        {
            StaticMeshAddCube(
                &petrolLightBatch,
                (Vector3){
                    (float)ix,
                    5.55f,
                    7.0f + (float)iz
                },
                (Vector3){2.64f,0.05f,0.77f},
                URBAN_COLOR_LIGHT
            );
        }
    }


    /*
     * ========================================================
     * FUEL PUMPS
     * ========================================================
     */

    const Vector2 pumpPositions[4] =
    {
        {-4.0f,-2.0f},
        { 4.0f,-2.0f},
        {-4.0f, 3.0f},
        { 4.0f, 3.0f}
    };

    for (int i = 0; i < 4; i++)
    {
        float px = pumpPositions[i].x;
        float pz = pumpPositions[i].y;

        /*
         * Pump body
         */

        StaticMeshAddCube(
            &petrolFloorBatch,
            (Vector3){px,0.75f,7.0f+pz},
            (Vector3){0.9f,2.55f,0.3f},
            URBAN_COLOR_BLUE
        );

        /*
         * Display
         */

        StaticMeshAddCube(
            &petrolChromeBatch,
            (Vector3){px,1.6f,7.1f+pz},
            (Vector3){0.48f,0.32f,0.08f},
            URBAN_COLOR_BLACK
        );


        /*
         * Hose
         */

        StaticMeshAddCube(
            &petrolBlackBatch,
            (Vector3){
                px + 0.22f,
                0.7f,
                6.85f + pz
            },
            (Vector3){0.65f,0.06f,0.06f},
            URBAN_COLOR_BLACK
        );
    }


    /*
     * ========================================================
     * FUEL STORAGE TANKS
     * ========================================================
     */

    for (int i = 0; i < 2; i++)
    {
        float x = -4.0f + i * 8.0f;

        StaticMeshAddCylinder(
            &petrolChromeBatch,
            (Vector3){x,0.8f,-15.0f},
            0.7f,
            0.7f,
            4.0f,
            16,
            URBAN_COLOR_METAL
        );

        StaticMeshAddCube(
            &petrolMetalBatch,
            (Vector3){x-1.3f,0.25f,-15.0f},
            (Vector3){0.2f,0.5f,0.2f},
            URBAN_COLOR_METAL
        );

        StaticMeshAddCube(
            &petrolMetalBatch,
            (Vector3){x+1.3f,0.25f,-15.0f},
            (Vector3){0.2f,0.5f,0.2f},
            URBAN_COLOR_METAL
        );
    }


    /*
     * ========================================================
     * BOLLARDS
     * ========================================================
     */

    for (int i = -5; i <= 5; i += 2)
    {
        StaticMeshAddCylinder(
            &petrolMarkingBatch,
            (Vector3){(float)i,0.4f,5.0f},
            0.08f,
            0.08f,
            0.8f,
            8,
            URBAN_COLOR_YELLOW
        );
    }


    /*
     * ========================================================
     * TRASH BIN
     * ========================================================
     */

    StaticMeshAddCube(
        &petrolBlackBatch,
        (Vector3){6.0f,0.5f,4.0f},
        (Vector3){0.8f,1.0f,0.8f},
        URBAN_COLOR_BLACK
    );


    /*
     * ========================================================
     * WOODEN CRATES
     * ========================================================
     */

    for (int i = 0; i < 6; i++)
    {
        float x =
            8.0f + (float)(i % 2) * 1.2f;

        float z =
            -13.0f + (float)(i / 2) * 1.3f;

        StaticMeshAddCube(
            &petrolWoodBatch,
            (Vector3){x,0.5f,z},
            (Vector3){1.0f,1.0f,1.0f},
            URBAN_COLOR_WOOD
        );
    }


    /*
     * ========================================================
     * SAFETY BARRIERS
     * ========================================================
     */

    for (int i = -4; i <= 4; i += 2)
    {
        StaticMeshAddCylinder(
            &petrolMarkingBatch,
            (Vector3){(float)i,0.45f,-5.6f},
            0.08f,
            0.08f,
            0.9f,
            8,
            URBAN_COLOR_YELLOW
        );
    }


    /*
     * ========================================================
     * FUEL PIPE
     * ========================================================
     */

    StaticMeshAddCylinder(
        &petrolMetalBatch,
        (Vector3){0.0f,0.8f,-14.5f},
        0.08f,
        0.08f,
        9.0f,
        10,
        URBAN_COLOR_METAL
    );


    /*
     * ========================================================
     * REAR UTILITY SHED
     * ========================================================
     */

    StaticMeshAddCube(
        &petrolConcreteBatch,
        (Vector3){12.0f,1.25f,-13.0f},
        (Vector3){3.0f,2.5f,2.5f},
        URBAN_COLOR_CONCRETE
    );

    StaticMeshAddCube(
        &petrolRoofBatch,
        (Vector3){12.0f,2.65f,-13.0f},
        (Vector3){3.3f,0.25f,2.8f},
        URBAN_COLOR_DARK_GREY
    );


    /*
     * ========================================================
     * PARKING LINES
     * ========================================================
     */

    for (int i = -8; i <= 8; i += 4)
    {
        StaticMeshAddCube(
            &petrolMarkingBatch,
            (Vector3){-13.0f,0.03f,(float)i},
            (Vector3){3.0f,0.02f,0.12f},
            URBAN_COLOR_WHITE
        );
    }
}



/* ============================================================

 * UPLOAD ALL BATCHES
 * ============================================================ */

static void UploadBatch(
    StaticMeshBatch *batch,
    Material material
)
{
    batch->material = material;
    UploadStaticMeshBatch(batch);
}

/* ============================================================

 * INIT URBAN
 * ============================================================ */

void InitUrban(void)
{
    InitUrbanMaterials();

    BuildHouseGeometry();
    BuildBedroomInterior();
    BuildCottageGeometry();
    BuildElegantShopGeometry();
    BuildPetrolPumpGeometry();


    /*
     * Assign materials and upload.
     *
     * NOTE:
     * Material structures are copied into each batch.
     * This means unloading a batch will unload its material.
     *
     * To avoid double-freeing shared Raylib material resources,
     * every batch receives its own LoadMaterialDefault-derived
     * material instance.
     */


    /*
     * HOUSE
     */

    UploadBatch(
        &houseWallBatch,
        CreateUrbanMaterial(
            URBAN_COLOR_CREAM,
            0.9f,
            0.0f
        )
    );

    UploadBatch(
        &houseConcreteBatch,
        CreateUrbanMaterial(
            URBAN_COLOR_CONCRETE,
            0.9f,
            0.0f
        )
    );

    UploadBatch(
        &houseRoofBatch,
        CreateUrbanMaterial(
            URBAN_COLOR_DARK_RED,
            0.8f,
            0.0f
        )
    );

    UploadBatch(
        &houseWoodBatch,
        CreateUrbanMaterial(
            URBAN_COLOR_WOOD,
            0.85f,
            0.05f
        )
    );

    UploadBatch(
        &houseGlassBatch,
        CreateUrbanMaterial(
            URBAN_COLOR_GLASS,
            0.2f,
            0.2f
        )
    );

    UploadBatch(
        &houseChromeBatch,
        CreateUrbanMaterial(
            URBAN_COLOR_CHROME,
            0.15f,
            1.0f
        )
    );


    /*
     * BEDROOM
     */

    UploadBatch(
        &bedroomWoodBatch,
        CreateUrbanMaterial(
            URBAN_COLOR_WOOD,
            0.85f,
            0.05f
        )
    );

    UploadBatch(
        &bedroomMattressBatch,
        CreateUrbanMaterial(
            URBAN_COLOR_LIGHT_GREY,
            0.9f,
            0.0f
        )
    );

    UploadBatch(
        &bedroomBlackBatch,
        CreateUrbanMaterial(
            URBAN_COLOR_BLACK,
            0.8f,
            0.0f
        )
    );

    UploadBatch(
        &bedroomStoneBatch,
        CreateUrbanMaterial(
            URBAN_COLOR_STONE,
            0.8f,
            0.0f
        )
    );

    UploadBatch(
        &bedroomFloorBatch,
        CreateUrbanMaterial(
            URBAN_COLOR_FLOOR,
            0.3f,
            0.0f
        )
    );

    UploadBatch(
        &bedroomMirrorBatch,
        CreateUrbanMaterial(
            URBAN_COLOR_DARK_GLASS,
            0.0f,
            1.0f
        )
    );

    UploadBatch(
        &bedroomLampBatch,
        CreateUrbanMaterial(
            URBAN_COLOR_LIGHT,
            0.2f,
            0.0f
        )
    );


    /*
     * COTTAGE
     */

    UploadBatch(
        &cottageWallBatch,
        CreateUrbanMaterial(
            URBAN_COLOR_CREAM,
            0.9f,
            0.0f
        )
    );

    UploadBatch(
        &cottageRoofBatch,
        CreateUrbanMaterial(
            URBAN_COLOR_DARK_RED,
            0.8f,
            0.0f
        )
    );

    UploadBatch(
        &cottageWoodBatch,
        CreateUrbanMaterial(
            URBAN_COLOR_WOOD,
            0.85f,
            0.05f
        )
    );

    UploadBatch(
        &cottageGlassBatch,
        CreateUrbanMaterial(
            URBAN_COLOR_GLASS,
            0.2f,
            0.2f
        )
    );

    UploadBatch(
        &cottageStoneBatch,
        CreateUrbanMaterial(
            URBAN_COLOR_STONE,
            0.8f,
            0.0f
        )
    );

    UploadBatch(
        &cottageFloorBatch,
        CreateUrbanMaterial(
            URBAN_COLOR_FLOOR,
            0.3f,
            0.0f
        )
    );

    UploadBatch(
        &cottagePathBatch,
        CreateUrbanMaterial(
            URBAN_COLOR_STONE,
            0.8f,
            0.0f
        )
    );
    
    
        /*
     * SHOP
     */

    UploadBatch(
        &shopWallBatch,
        CreateUrbanMaterial(
            URBAN_COLOR_CREAM,
            0.9f,
            0.0f
        )
    );

    UploadBatch(
        &shopRoofBatch,
        CreateUrbanMaterial(
            URBAN_COLOR_DARK_RED,
            0.8f,
            0.0f
        )
    );

    UploadBatch(
        &shopFloorBatch,
        CreateUrbanMaterial(
            URBAN_COLOR_STONE,
            0.8f,
            0.0f
        )
    );

    UploadBatch(
        &shopWoodBatch,
        CreateUrbanMaterial(
            URBAN_COLOR_WOOD,
            0.85f,
            0.05f
        )
    );

    UploadBatch(
        &shopGlassBatch,
        CreateUrbanMaterial(
            URBAN_COLOR_GLASS,
            0.2f,
            0.2f
        )
    );

    UploadBatch(
        &shopCushionBatch,
        CreateUrbanMaterial(
            URBAN_COLOR_CUSHION,
            0.8f,
            0.0f
        )
    );

    UploadBatch(
        &shopBlackBatch,
        CreateUrbanMaterial(
            URBAN_COLOR_BLACK,
            0.8f,
            0.0f
        )
    );

    UploadBatch(
        &shopParkingBatch,
        CreateUrbanMaterial(
            URBAN_COLOR_ASPHALT,
            0.9f,
            0.0f
        )
    );


    /*
     * ========================================================
     * PETROL PUMP
     * ========================================================
     */

    UploadBatch(
        &petrolConcreteBatch,
        CreateUrbanMaterial(
            URBAN_COLOR_CONCRETE,
            0.9f,
            0.0f
        )
    );

    UploadBatch(
        &petrolWallBatch,
        CreateUrbanMaterial(
            URBAN_COLOR_CREAM,
            0.9f,
            0.0f
        )
    );

    UploadBatch(
        &petrolRoofBatch,
        CreateUrbanMaterial(
            URBAN_COLOR_DARK_RED,
            0.8f,
            0.0f
        )
    );

    UploadBatch(
        &petrolFloorBatch,
        CreateUrbanMaterial(
            URBAN_COLOR_FLOOR,
            0.3f,
            0.0f
        )
    );

    UploadBatch(
        &petrolMetalBatch,
        CreateUrbanMaterial(
            URBAN_COLOR_METAL,
            0.8f,
            0.4f
        )
    );

    UploadBatch(
        &petrolChromeBatch,
        CreateUrbanMaterial(
            URBAN_COLOR_CHROME,
            0.15f,
            1.0f
        )
    );

    UploadBatch(
        &petrolGlassBatch,
        CreateUrbanMaterial(
            URBAN_COLOR_DARK_GLASS,
            0.05f,
            0.4f
        )
    );

    UploadBatch(
        &petrolWoodBatch,
        CreateUrbanMaterial(
            URBAN_COLOR_WOOD,
            0.85f,
            0.05f
        )
    );

    UploadBatch(
        &petrolBlackBatch,
        CreateUrbanMaterial(
            URBAN_COLOR_BLACK,
            0.8f,
            0.0f
        )
    );

    UploadBatch(
        &petrolMarkingBatch,
        CreateUrbanMaterial(
            URBAN_COLOR_WHITE,
            0.8f,
            0.0f
        )
    );

    UploadBatch(
        &petrolLightBatch,
        CreateUrbanMaterial(
            URBAN_COLOR_LIGHT,
            0.2f,
            0.0f
        )
    );

    UploadBatch(
        &petrolCounterBatch,
        CreateUrbanMaterial(
            URBAN_COLOR_DARK_BLUE,
            0.6f,
            0.1f
        )
    );

}

void DrawUrbanHouse(Vector3 position)
{
    DrawBatchAt(
        &houseConcreteBatch,
        position,
        0.0f
    );

    DrawBatchAt(
        &houseWallBatch,
        position,
        0.0f
    );

    DrawBatchAt(
        &houseRoofBatch,
        position,
        0.0f
    );

    DrawBatchAt(
        &houseWoodBatch,
        position,
        0.0f
    );

    DrawBatchAt(
        &houseChromeBatch,
        position,
        0.0f
    );

    DrawBatchAt(
        &houseGlassBatch,
        position,
        0.0f
    );

    DrawBedroomInterior(
        position,
        0.0f
    );
}
void DrawBedroomInterior(
    Vector3 parentPosition,
    float rotationY
)
{
    DrawBatchAt(
        &bedroomWoodBatch,
        parentPosition,
        rotationY
    );

    DrawBatchAt(
        &bedroomMattressBatch,
        parentPosition,
        rotationY
    );

    DrawBatchAt(
        &bedroomBlackBatch,
        parentPosition,
        rotationY
    );

    DrawBatchAt(
        &bedroomStoneBatch,
        parentPosition,
        rotationY
    );

    DrawBatchAt(
        &bedroomFloorBatch,
        parentPosition,
        rotationY
    );

    DrawBatchAt(
        &bedroomMirrorBatch,
        parentPosition,
        rotationY
    );

    DrawBatchAt(
        &bedroomLampBatch,
        parentPosition,
        rotationY
    );
}


/* ============================================================

 * COTTAGE DRAW
 * ============================================================ */

void DrawCottage(Vector3 position)
{
    /*
     * Original JS:
     *
     * house.position.set(x,-0.7,z)
     *
     * Therefore the caller's position represents the X/Z
     * world location while the building itself is lowered 0.7.
     */

    position.y -= 0.7f;

    DrawBatchAt(
        &cottageFloorBatch,
        position,
        0.0f
    );

    DrawBatchAt(
        &cottageWallBatch,
        position,
        0.0f
    );

    DrawBatchAt(
        &cottageRoofBatch,
        position,
        0.0f
    );

    DrawBatchAt(
        &cottageStoneBatch,
        position,
        0.0f
    );

    DrawBatchAt(
        &cottageWoodBatch,
        position,
        0.0f
    );

    DrawBatchAt(
        &cottageGlassBatch,
        position,
        0.0f
    );

    DrawBatchAt(
        &cottagePathBatch,
        position,
        0.0f
    );

    /*
     * Reuse the same interior builder as the original JS.
     */

    DrawBedroomInterior(
        position,
        0.0f
    );
}


/* ============================================================

 * ELEGANT SHOP DRAW
 * ============================================================ */

void DrawElegantShop(
    Vector3 position,
    float rotationY
)
{
    DrawBatchAt(
        &shopFloorBatch,
        position,
        rotationY
    );

    DrawBatchAt(
        &shopWallBatch,
        position,
        rotationY
    );

    DrawBatchAt(
        &shopRoofBatch,
        position,
        rotationY
    );

    DrawBatchAt(
        &shopGlassBatch,
        position,
        rotationY
    );

    DrawBatchAt(
        &shopWoodBatch,
        position,
        rotationY
    );

    DrawBatchAt(
        &shopCushionBatch,
        position,
        rotationY
    );

    DrawBatchAt(
        &shopBlackBatch,
        position,
        rotationY
    );

    DrawBatchAt(
        &shopParkingBatch,
        position,
        rotationY
    );
}


/* ============================================================

 * PETROL PUMP DRAW
 * ============================================================ */

void DrawPetrolPump(
    Vector3 position,
    float rotationY
)
{
    float finalRotation =
        rotationY + PI;

    DrawBatchAt(
        &petrolConcreteBatch,
        position,
        finalRotation
    );

    DrawBatchAt(
        &petrolWallBatch,
        position,
        finalRotation
    );

    DrawBatchAt(
        &petrolRoofBatch,
        position,
        finalRotation
    );

    DrawBatchAt(
        &petrolFloorBatch,
        position,
        finalRotation
    );

    DrawBatchAt(
        &petrolMetalBatch,
        position,
        finalRotation
    );

    DrawBatchAt(
        &petrolChromeBatch,
        position,
        finalRotation
    );

    DrawBatchAt(
        &petrolGlassBatch,
        position,
        finalRotation
    );

    DrawBatchAt(
        &petrolWoodBatch,
        position,
        finalRotation
    );

    DrawBatchAt(
        &petrolBlackBatch,
        position,
        finalRotation
    );

    DrawBatchAt(
        &petrolMarkingBatch,
        position,
        finalRotation
    );

    DrawBatchAt(
        &petrolLightBatch,
        position,
        finalRotation
    );

    DrawBatchAt(
        &petrolCounterBatch,
        position,
        finalRotation
    );
}
static void UnloadUrbanBatch(
    StaticMeshBatch *batch
)
{
    UnloadStaticMeshBatch(batch);
}
void UnloadUrban(void)
{
    UnloadUrbanBatch(&houseWallBatch);
    UnloadUrbanBatch(&houseConcreteBatch);
    UnloadUrbanBatch(&houseRoofBatch);
    UnloadUrbanBatch(&houseWoodBatch);
    UnloadUrbanBatch(&houseGlassBatch);
    UnloadUrbanBatch(&houseChromeBatch);
	
	UnloadUrbanBatch(&bedroomWoodBatch);
    UnloadUrbanBatch(&bedroomMattressBatch);
    UnloadUrbanBatch(&bedroomBlackBatch);
    UnloadUrbanBatch(&bedroomStoneBatch);
    UnloadUrbanBatch(&bedroomFloorBatch);
    UnloadUrbanBatch(&bedroomMirrorBatch);
    UnloadUrbanBatch(&bedroomLampBatch);


    /*
     * COTTAGE
     */

    UnloadUrbanBatch(&cottageWallBatch);
    UnloadUrbanBatch(&cottageRoofBatch);
    UnloadUrbanBatch(&cottageWoodBatch);
    UnloadUrbanBatch(&cottageGlassBatch);
    UnloadUrbanBatch(&cottageStoneBatch);
    UnloadUrbanBatch(&cottageFloorBatch);
    UnloadUrbanBatch(&cottagePathBatch);

	UnloadUrbanBatch(&shopWallBatch);
    UnloadUrbanBatch(&shopRoofBatch);
    UnloadUrbanBatch(&shopFloorBatch);
    UnloadUrbanBatch(&shopWoodBatch);
    UnloadUrbanBatch(&shopGlassBatch);
    UnloadUrbanBatch(&shopCushionBatch);
    UnloadUrbanBatch(&shopBlackBatch);
    UnloadUrbanBatch(&shopParkingBatch);

	UnloadUrbanBatch(&petrolConcreteBatch);
    UnloadUrbanBatch(&petrolWallBatch);
    UnloadUrbanBatch(&petrolRoofBatch);
    UnloadUrbanBatch(&petrolFloorBatch);
    UnloadUrbanBatch(&petrolMetalBatch);
    UnloadUrbanBatch(&petrolChromeBatch);
    UnloadUrbanBatch(&petrolGlassBatch);
    UnloadUrbanBatch(&petrolWoodBatch);
    UnloadUrbanBatch(&petrolBlackBatch);
    UnloadUrbanBatch(&petrolMarkingBatch);
    UnloadUrbanBatch(&petrolLightBatch);
    UnloadUrbanBatch(&petrolCounterBatch);
}
