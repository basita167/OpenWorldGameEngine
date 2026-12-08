
#ifndef URBAN_H
#define URBAN_H

#include "raylib.h"
#include "raymath.h"
#include "staticMesh.h"

/*

* ============================================================
* URBAN
* ============================================================
*
* Converted from the original Three.js urban.js.
*
* Initialization:
*
* ```
  InitUrban();
  ```
*
* Rendering:
*
* ```
  DrawHouse(position);
  ```
* ```
  DrawCottage(position);
  ```
* ```
  DrawElegantShop(position, rotationY);
  ```
* ```
  DrawPetrolPump(position, rotationY);
  ```
*
* Shutdown:
*
* ```
  UnloadUrban();
  ```
*
* All reusable geometry is constructed once during InitUrban()
* and reused during rendering.
  */

/* ------------------------------------------------------------

* Lifecycle
* ------------------------------------------------------------ */

void InitUrban(void);
void UnloadUrban(void);

/* ------------------------------------------------------------

* Buildings
* ------------------------------------------------------------ */

void DrawUrbanHouse(Vector3 position);

void DrawCottage(Vector3 position);

void DrawElegantShop(
Vector3 position,
float rotationY
);

void DrawPetrolPump(
Vector3 position,
float rotationY
);

/* ------------------------------------------------------------

* Interior
* ------------------------------------------------------------ */

void DrawBedroomInterior(
Vector3 parentPosition,
float rotationY
);

#endif
