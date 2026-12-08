#include "GraphicsConfig.h"
#include "rlgl.h"

// ---------------------------------------------------------------------
// State
// ---------------------------------------------------------------------
static RenderTexture2D ps1Target;
static float renderScale = GFX_DEFAULT_RENDER_SCALE;
static int lastScreenWidth = 0;
static int lastScreenHeight = 0;
static bool initialized = false;

// ---------------------------------------------------------------------
// Internal helpers
// ---------------------------------------------------------------------
static int ScaledDim(int dim)
{
    int scaled = (int)(dim * renderScale);
    return (scaled < 1) ? 1 : scaled;
}

static void RecreatePS1Target(int screenWidth, int screenHeight)
{
    if (initialized) UnloadRenderTexture(ps1Target);

    int w = ScaledDim(screenWidth);
    int h = ScaledDim(screenHeight);

    ps1Target = LoadRenderTexture(w, h);
    // Point/nearest filtering on the target's color texture is what
    // actually produces the pixelated look when it's upscaled --
    // matches `imageRendering: "pixelated"` on the JS canvas.
    SetTextureFilter(ps1Target.texture, TEXTURE_FILTER_POINT);

    lastScreenWidth = screenWidth;
    lastScreenHeight = screenHeight;
    initialized = true;
}

// ---------------------------------------------------------------------
// Public API
// ---------------------------------------------------------------------
void ConfigureGraphicsWindow(void)
{
    // Resizable window mirrors the JS build's `addEventListener("resize", ...)`
    // handler, which re-fit the canvas and re-applied PS1 pixelation.
    // No FLAG_MSAA_4X_HINT here -- the JS renderer explicitly used
    // `antialias:false` for the retro look, so we don't smooth edges either.
    SetConfigFlags(FLAG_WINDOW_RESIZABLE);
}

void InitGraphicsConfig(int screenWidth, int screenHeight)
{
    renderScale = GFX_DEFAULT_RENDER_SCALE;
    RecreatePS1Target(screenWidth, screenHeight);

// Matches `new THREE.PerspectiveCamera(75, aspect, 0.1, 1000)`'s near/far.
// rlSetClipPlanes() only exists in raylib 5.0+. If your raylib has it and
// you want the near/far planes actually applied, add
//     -DGFX_HAS_CLIP_PLANES
// to your compiler flags (or #define it above the #include "GraphicsConfig.h"
// in gameMain.c). Left off by default so this compiles/links on older
// raylib installs without an "undefined reference to rlSetClipPlanes" error.
#ifdef GFX_HAS_CLIP_PLANES
    rlSetClipPlanes(GFX_NEAR_PLANE, GFX_FAR_PLANE);
#endif
}

void UpdateGraphicsConfig(void)
{
    int w = GetScreenWidth();
    int h = GetScreenHeight();
    if (w != lastScreenWidth || h != lastScreenHeight)
    {
        RecreatePS1Target(w, h);
    }
}

void UnloadGraphicsConfig(void)
{
    if (initialized)
    {
        UnloadRenderTexture(ps1Target);
        initialized = false;
    }
}

void BeginPS1Frame(void)
{
    BeginTextureMode(ps1Target);
}

void EndPS1Frame(void)
{
    EndTextureMode();
}

void DrawPS1FrameToScreen(void)
{
    // Render textures are stored flipped vertically (OpenGL convention),
    // so the source rect uses a negative height to flip it back upright
    // while stretching the low-res image up to the full window.
    Rectangle src = { 0, 0, (float)ps1Target.texture.width, -(float)ps1Target.texture.height };
    Rectangle dst = { 0, 0, (float)GetScreenWidth(), (float)GetScreenHeight() };
    DrawTexturePro(ps1Target.texture, src, dst, (Vector2){ 0, 0 }, 0.0f, WHITE);
}

void SetGraphicsRenderScale(float scale)
{
    if (scale <= 0.0f) scale = 0.01f;
    if (scale > 1.0f) scale = 1.0f;
    renderScale = scale;
    RecreatePS1Target(GetScreenWidth(), GetScreenHeight());
}

float GetGraphicsRenderScale(void)
{
    return renderScale;
}

void ApplyPS1TextureFilter(Texture2D texture)
{
    // Nearest/point filtering with no mipmap generation and no anisotropic
    // filtering -- matches the JS block applied to every retro texture:
    //   magFilter = NearestFilter; minFilter = NearestFilter;
    //   generateMipmaps = false;   anisotropy = 1;
    SetTextureFilter(texture, TEXTURE_FILTER_POINT);
}

void ScaleMeshTexCoords(Mesh *mesh, float repeatX, float repeatY)
{
    if (mesh == NULL || mesh->texcoords == NULL) return;
    for (int i = 0; i < mesh->vertexCount; i++)
    {
        mesh->texcoords[i * 2 + 0] *= repeatX;
        mesh->texcoords[i * 2 + 1] *= repeatY;
    }
}
