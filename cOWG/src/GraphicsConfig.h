#ifndef GRAPHICS_CONFIG_H
#define GRAPHICS_CONFIG_H

#include "raylib.h"

// ---------------------------------------------------------------------
// Graphics config -- C/raylib port of the renderer/texture/camera setup
// block from the JS (three.js) build:
//
//   const renderer = new THREE.WebGLRenderer({ antialias:false, powerPreference:"high-performance" });
//   [...].forEach(t => { t.magFilter = NearestFilter; t.minFilter = NearestFilter;
//                         t.generateMipmaps = false; t.anisotropy = 1; });
//   const PS1_RENDER_SCALE = 0.5;
//   function applyPS1Resolution(){ renderer.setSize(w*scale, h*scale, false); }
//   renderer.domElement.style.imageRendering = "pixelated";
//   new THREE.PerspectiveCamera(75, aspect, 0.1, 1000);
//
// raylib has no single "renderer" object, so the equivalent pieces are
// split into: (1) window config flags, (2) a low-res off-screen
// RenderTexture2D that the whole 3D scene draws into and which then gets
// upscaled with point/nearest filtering (the actual "PS1 pixelation"
// effect), (3) a texture-filter helper for nearest/no-mipmap textures,
// and (4) shared camera FOV/clip-plane constants.
//
// Usage (mirrors the other modules -- Init/Update/Draw/Unload):
//
//   ConfigureGraphicsWindow();      // BEFORE InitWindow()
//   InitWindow(screenWidth, screenHeight, "...");
//   InitGraphicsConfig(screenWidth, screenHeight); // AFTER InitWindow()
//   ...
//   while (!WindowShouldClose()) {
//       UpdateGraphicsConfig();     // recreates the low-res target on window resize
//       ...
//       BeginDrawing();
//           BeginPS1Frame();                 // draw the 3D scene into the low-res target
//               ClearBackground(GetWeatherSkyColor());
//               BeginMode3D(camera);
//                   ...
//               EndMode3D();
//           EndPS1Frame();
//           DrawPS1FrameToScreen();          // upscale it, pixelated, to the real screen
//           // ---- UI overlay drawn here, at full resolution (like the JS HTML HUD) ----
//           DrawRectangle(...); DrawText(...); DrawFPS(...);
//       EndDrawing();
//   }
//   UnloadGraphicsConfig();
// ---------------------------------------------------------------------

// PS1-level pixelation -- the 3D scene renders at this fraction of the
// window resolution before being upscaled. Matches PS1_RENDER_SCALE.
#define GFX_DEFAULT_RENDER_SCALE 0.5f

// Camera FOV/clip planes -- matches `new THREE.PerspectiveCamera(75, aspect, 0.1, 1000)`.
// (Applied globally via rlSetClipPlanes; individual Camera3D structs in
// raylib only carry fovy, so use GFX_CAMERA_FOVY when building a Camera3D.
// rlSetClipPlanes only exists in raylib 5.0+ -- define GFX_HAS_CLIP_PLANES
// before including this header to actually apply it; otherwise
// InitGraphicsConfig() leaves the default near/far planes untouched.)
#define GFX_CAMERA_FOVY  75.0f
#define GFX_NEAR_PLANE   0.1f
#define GFX_FAR_PLANE    1000.0f

// Matches SetTargetFPS(50) used elsewhere in this project -- centralized
// here so graphics-related tuning lives in one place.
#define GFX_TARGET_FPS 50

// --- Lifecycle -----------------------------------------------------------

// Call BEFORE InitWindow(). Sets window flags (resizable, to mirror the
// JS "resize" listener; no MSAA flag, matching antialias:false).
void ConfigureGraphicsWindow(void);

// Call AFTER InitWindow(). Creates the low-res PS1 render target and
// applies the near/far clip planes.
void InitGraphicsConfig(int screenWidth, int screenHeight);

// Call once per frame, before drawing. Recreates the low-res render
// target if the window has been resized (equivalent to the JS
// `addEventListener("resize", ...)` handler).
void UpdateGraphicsConfig(void);

void UnloadGraphicsConfig(void);

// --- PS1 low-res render pipeline -----------------------------------------

// Begin drawing the 3D scene (and anything else you want pixelated) into
// the low-res off-screen target instead of directly to the screen.
void BeginPS1Frame(void);
void EndPS1Frame(void);

// Upscales the low-res target to the full window with point/nearest
// filtering (the actual pixelation look -- matches
// `imageRendering: "pixelated"` on the JS canvas). Call this AFTER
// EndPS1Frame() and BEFORE drawing any full-resolution UI on top.
void DrawPS1FrameToScreen(void);

// Change the render scale at runtime (e.g. a settings menu / quality
// toggle). Clamped to (0, 1]. Recreates the render target immediately.
void SetGraphicsRenderScale(float scale);
float GetGraphicsRenderScale(void);

// --- Texture / mesh quality helpers --------------------------------------

// Nearest-neighbor filtering, no mipmaps, no anisotropic filtering --
// matches the JS `magFilter/minFilter = NearestFilter; generateMipmaps =
// false; anisotropy = 1` block applied to every retro-look texture.
// Call once, right after LoadTexture().
void ApplyPS1TextureFilter(Texture2D texture);

// Scales a mesh's UVs in place so a texture tiles `repeatX` x `repeatY`
// times across it -- matches JS's `texture.repeat.set(x, y)` (three.js
// scales the UVs at the texture level; raylib has no such texture-level
// repeat count, so this bakes the same effect into the mesh itself, the
// same way this project's ground mesh already tiles its grass texture).
// Call BEFORE UploadMesh()/LoadModelFromMesh().
void ScaleMeshTexCoords(Mesh *mesh, float repeatX, float repeatY);

#endif // GRAPHICS_CONFIG_H
