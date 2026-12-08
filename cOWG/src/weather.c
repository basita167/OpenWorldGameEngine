#include "weather.h"
#include "raymath.h"
#include <stdlib.h>
#include <math.h>

// Config table -- direct port of `weatherConfigs` from the JS build.
typedef struct {
    Color daySky, nightSky;
    float fogNear, fogFar;
    float dayDirIntensity, nightDirIntensity;
    float dayAmbIntensity, nightAmbIntensity;
    bool  rain;
    float rainIntensity;
    bool  lightning;
} WeatherConfig;

static const WeatherConfig WEATHER_CONFIGS[WEATHER_TYPE_COUNT] = {
    // WEATHER_CLEAR
    {
        { 0x87, 0xCE, 0xEB, 255 }, { 0x0a, 0x0e, 0x2a, 255 },
        250.0f, 700.0f,
        1.2f, 0.12f,
        0.4f, 0.12f,
        false, 0.0f, false
    },
    // WEATHER_FOGGY
    {
        { 0xcf, 0xd6, 0xdc, 255 }, { 0x14, 0x16, 0x1a, 255 },
        8.0f, 130.0f,
        0.6f, 0.06f,
        0.5f, 0.15f,
        false, 0.0f, false
    },
    // WEATHER_RAINY
    {
        { 0x6c, 0x7a, 0x89, 255 }, { 0x11, 0x13, 0x1c, 255 },
        60.0f, 380.0f,
        0.5f, 0.08f,
        0.35f, 0.12f,
        true, 1.0f, false
    },
    // WEATHER_STORMY
    {
        { 0x3d, 0x44, 0x50, 255 }, { 0x08, 0x09, 0x0d, 255 },
        30.0f, 220.0f,
        0.3f, 0.05f,
        0.25f, 0.08f,
        true, 2.0f, true
    },
};

static const char *WEATHER_LABELS[WEATHER_TYPE_COUNT] = {
    "Clear", "Foggy", "Rainy", "Stormy"
};

// Cycles through every weather in both day and night flavors, switching to
// the next one every WEATHER_SCENARIO_SECONDS seconds -- matches
// `scenarioSequence` in the JS build.
typedef struct {
    WeatherType weather;
    bool day;
} WeatherScenario;

static const WeatherScenario SCENARIO_SEQUENCE[] = {
    { WEATHER_CLEAR,  true  },
    { WEATHER_FOGGY,  true  },
    { WEATHER_RAINY,  true  },
    { WEATHER_STORMY, true  },
    { WEATHER_CLEAR,  false },
    { WEATHER_FOGGY,  false },
    { WEATHER_RAINY,  false },
    { WEATHER_STORMY, false },
};
#define SCENARIO_COUNT (int)(sizeof(SCENARIO_SEQUENCE) / sizeof(SCENARIO_SEQUENCE[0]))
#define WEATHER_SCENARIO_SECONDS 60.0f

// Directional / ambient "light" colors (day vs night) -- exposed via
// getters for whenever this project adds a lit-shader pipeline.
static const Color DIR_LIGHT_COLOR_DAY   = { 255, 255, 255, 255 };
static const Color DIR_LIGHT_COLOR_NIGHT = { 0x8f, 0xa8, 0xff, 255 };
static const Color AMB_LIGHT_COLOR_DAY   = { 255, 255, 255, 255 };
static const Color AMB_LIGHT_COLOR_NIGHT = { 0x33, 0x40, 0x6b, 255 };

// ---------------------------------------------------------------------
// Rain
// ---------------------------------------------------------------------
#define RAIN_COUNT       500
#define RAIN_SPREAD      400.0f   // half-width of the square rain volume, centered on the camera
#define RAIN_SPAWN_MAXY  300.0f
#define RAIN_SPAWN_MINY  250.0f

typedef struct {
    Vector3 top;    // position relative to the camera (NOT world space)
    float   length;
} RainDrop;

static RainDrop rainDrops[RAIN_COUNT];
static float rainIntensityCurrent = 0.0f;

// ---------------------------------------------------------------------
// Stars -- fixed shell of points, offset by camera position at draw time
// so the field always reads as "background" no matter where the player is.
// ---------------------------------------------------------------------
#define STAR_COUNT 500
static Vector3 starPositions[STAR_COUNT]; // relative to camera
static float starOpacityCurrent = 0.0f;

// ---------------------------------------------------------------------
// State
// ---------------------------------------------------------------------
static int  scenarioIndex   = 0;
static float scenarioTimer  = 0.0f;
static WeatherType currentWeather = WEATHER_CLEAR;
static bool  isDayTime      = true;

static Color skyColorCurrent, skyColorTarget;
static Color fogColorCurrent, fogColorTarget;
static float fogNearTarget = 250.0f, fogFarTarget = 700.0f;
static float dirIntensityTarget = 1.2f, ambIntensityTarget = 0.4f;
static float dirIntensityCurrent = 1.2f, ambIntensityCurrent = 0.4f;
static float rainIntensityTarget = 0.0f;
static bool  lightningEnabled = false;
static float streetLampsTarget = 0.0f, streetLampsCurrent = 0.0f;
static float cloudOpacityTarget = 1.0f, cloudOpacityCurrent = 1.0f;

static float lightningTimer = 4.0f;
static float lightningFlashPower = 0.0f;

// ---------------------------------------------------------------------
// Helpers
// ---------------------------------------------------------------------
static float RandFloat01(void)
{
    return (float)GetRandomValue(0, 10000) / 10000.0f;
}

static float WeatherRandRange(float lo, float hi)
{
    return lo + RandFloat01() * (hi - lo);
}

static Color LerpColorRGB(Color a, Color b, float t)
{
    Color out;
    out.r = (unsigned char)Lerp((float)a.r, (float)b.r, t);
    out.g = (unsigned char)Lerp((float)a.g, (float)b.g, t);
    out.b = (unsigned char)Lerp((float)a.b, (float)b.b, t);
    out.a = 255;
    return out;
}

static void RespawnRainDrop(RainDrop *drop)
{
    drop->top.x = WeatherRandRange(-RAIN_SPREAD, RAIN_SPREAD);
    drop->top.y = WeatherRandRange(RAIN_SPAWN_MINY, RAIN_SPAWN_MAXY);
    drop->top.z = WeatherRandRange(-RAIN_SPREAD, RAIN_SPREAD);
    drop->length = WeatherRandRange(1.0f, 1.9f);
}

static void ApplyScenario(WeatherScenario scenario)
{
    currentWeather = scenario.weather;
    isDayTime = scenario.day;
    const WeatherConfig *cfg = &WEATHER_CONFIGS[currentWeather];

    skyColorTarget = isDayTime ? cfg->daySky : cfg->nightSky;
    fogColorTarget = isDayTime ? cfg->daySky : cfg->nightSky;
    fogNearTarget  = cfg->fogNear;
    fogFarTarget   = cfg->fogFar;

    dirIntensityTarget = isDayTime ? cfg->dayDirIntensity : cfg->nightDirIntensity;
    ambIntensityTarget = isDayTime ? cfg->dayAmbIntensity : cfg->nightAmbIntensity;

    rainIntensityTarget = cfg->rain ? cfg->rainIntensity : 0.0f;
    lightningEnabled = cfg->lightning;

    // Lamps come on at night or in fog, same rule as the JS build.
    streetLampsTarget = (!isDayTime || currentWeather == WEATHER_FOGGY) ? 1.0f : 0.0f;

    // White puffy-cloud sprites only make sense in clear daylight.
    cloudOpacityTarget = (isDayTime && !cfg->rain) ? 1.0f : 0.0f;
}

// ---------------------------------------------------------------------
// Public API
// ---------------------------------------------------------------------
void InitWeather(void)
{
    scenarioIndex = 0;
    scenarioTimer = 0.0f;

    skyColorCurrent = WEATHER_CONFIGS[WEATHER_CLEAR].daySky;
    fogColorCurrent = WEATHER_CONFIGS[WEATHER_CLEAR].daySky;
    dirIntensityCurrent = WEATHER_CONFIGS[WEATHER_CLEAR].dayDirIntensity;
    ambIntensityCurrent = WEATHER_CONFIGS[WEATHER_CLEAR].dayAmbIntensity;
    streetLampsCurrent = 0.0f;
    cloudOpacityCurrent = 1.0f;
    rainIntensityCurrent = 0.0f;
    starOpacityCurrent = 0.0f;

    lightningTimer = WeatherRandRange(4.0f, 10.0f);
    lightningFlashPower = 0.0f;

    for (int i = 0; i < RAIN_COUNT; i++) RespawnRainDrop(&rainDrops[i]);

    for (int i = 0; i < STAR_COUNT; i++)
    {
        float radius = 500.0f + RandFloat01() * 80.0f;
        float theta  = RandFloat01() * 2.0f * PI;
        float height = 60.0f + RandFloat01() * 250.0f;
        starPositions[i] = (Vector3){ cosf(theta) * radius, height, sinf(theta) * radius };
    }

    ApplyScenario(SCENARIO_SEQUENCE[0]);
}

void UnloadWeather(void)
{
    // No GPU resources are allocated (no textures/meshes), nothing to free.
}

void SetWeatherScenario(WeatherType weather, bool isDay)
{
    if (weather < 0 || weather >= WEATHER_TYPE_COUNT) return;
    WeatherScenario s = { weather, isDay };
    ApplyScenario(s);

    // Keep the automatic cycle in sync so the next auto-advance continues
    // sensibly instead of jumping back to wherever it was.
    for (int i = 0; i < SCENARIO_COUNT; i++)
    {
        if (SCENARIO_SEQUENCE[i].weather == weather && SCENARIO_SEQUENCE[i].day == isDay)
        {
            scenarioIndex = i;
            break;
        }
    }
    scenarioTimer = 0.0f;
}

void AdvanceWeatherScenario(void)
{
    scenarioIndex = (scenarioIndex + 1) % SCENARIO_COUNT;
    ApplyScenario(SCENARIO_SEQUENCE[scenarioIndex]);
    scenarioTimer = 0.0f;
}

static void UpdateRain(float dt)
{
    rainIntensityCurrent = Lerp(rainIntensityCurrent, rainIntensityTarget, fminf(1.0f, dt * 1.5f));
    if (rainIntensityCurrent < 0.02f) return;

    float fallSpeed = 160.0f * (0.6f + rainIntensityCurrent * 0.6f);
    float windDrift = (currentWeather == WEATHER_STORMY) ? 40.0f : 0.0f;

    for (int i = 0; i < RAIN_COUNT; i++)
    {
        RainDrop *d = &rainDrops[i];
        float newY = d->top.y - fallSpeed * dt;
        if (newY - d->length < 0.0f)
        {
            RespawnRainDrop(d);
        }
        else
        {
            d->top.x += windDrift * dt;
            d->top.y = newY;
            d->top.z += windDrift * dt;
        }
    }
}

static void UpdateLightning(float dt)
{
    if (!lightningEnabled)
    {
        lightningFlashPower = 0.0f;
        return;
    }
    lightningTimer -= dt;
    if (lightningTimer <= 0.0f)
    {
        lightningFlashPower = 1.0f;
        lightningTimer = WeatherRandRange(3.0f, 11.0f);
    }
    if (lightningFlashPower > 0.0f)
    {
        lightningFlashPower -= dt * 4.0f;
        if (lightningFlashPower < 0.0f) lightningFlashPower = 0.0f;
    }
}

void UpdateWeather(float dt)
{
    scenarioTimer += dt;
    if (scenarioTimer >= WEATHER_SCENARIO_SECONDS)
    {
        scenarioTimer -= WEATHER_SCENARIO_SECONDS;
        AdvanceWeatherScenario();
    }

    float lerpAmt = fminf(1.0f, dt * 0.8f);

    skyColorCurrent = LerpColorRGB(skyColorCurrent, skyColorTarget, lerpAmt);
    fogColorCurrent = LerpColorRGB(fogColorCurrent, fogColorTarget, lerpAmt);

    dirIntensityCurrent = Lerp(dirIntensityCurrent, dirIntensityTarget, lerpAmt);
    ambIntensityCurrent = Lerp(ambIntensityCurrent, ambIntensityTarget, lerpAmt);

    streetLampsCurrent = Lerp(streetLampsCurrent, streetLampsTarget, lerpAmt);
    cloudOpacityCurrent = Lerp(cloudOpacityCurrent, cloudOpacityTarget, lerpAmt);
    starOpacityCurrent = Lerp(starOpacityCurrent, isDayTime ? 0.0f : 0.85f, lerpAmt);

    UpdateRain(dt);
    UpdateLightning(dt);
}

void DrawWeatherRain(Camera3D camera)
{
    if (rainIntensityCurrent < 0.02f) return;

    unsigned char alpha = (unsigned char)(fminf(0.55f, rainIntensityCurrent * 0.45f) * 255.0f);
    Color rainColor = { 0xae, 0xcb, 0xe8, alpha };
    Vector3 camGround = { camera.position.x, 0.0f, camera.position.z };

    for (int i = 0; i < RAIN_COUNT; i++)
    {
        RainDrop *d = &rainDrops[i];
        Vector3 top = Vector3Add(d->top, camGround);
        Vector3 bottom = { top.x, top.y - d->length, top.z };
        DrawLine3D(top, bottom, rainColor);
    }
}

void DrawWeatherStars(Camera3D camera)
{
    if (starOpacityCurrent < 0.02f) return;

    unsigned char alpha = (unsigned char)(starOpacityCurrent * 255.0f);
    Color starColor = { 255, 255, 255, alpha };
    Vector3 camGround = { camera.position.x, 0.0f, camera.position.z };

    for (int i = 0; i < STAR_COUNT; i++)
    {
        Vector3 p = Vector3Add(starPositions[i], camGround);
        DrawPoint3D(p, starColor);
    }
}

void DrawWeatherLightningFlash(int screenWidth, int screenHeight)
{
    if (lightningFlashPower <= 0.0f) return;
    Color flash = Fade(WHITE, lightningFlashPower * 0.7f);
    DrawRectangle(0, 0, screenWidth, screenHeight, flash);
}

// --- Query helpers -------------------------------------------------------

WeatherType GetCurrentWeatherType(void) { return currentWeather; }
const char *GetWeatherLabel(void) { return WEATHER_LABELS[currentWeather]; }
const char *GetWeatherDayLabel(void) { return isDayTime ? "Day" : "Night"; }
bool IsWeatherDayTime(void) { return isDayTime; }

Color GetWeatherSkyColor(void) { return skyColorCurrent; }
Color GetWeatherFogColor(void) { return fogColorCurrent; }
float GetWeatherFogNear(void) { return fogNearTarget; }
float GetWeatherFogFar(void) { return fogFarTarget; }

float GetWeatherDirLightIntensity(void) { return dirIntensityCurrent + lightningFlashPower * 1.5f; }
float GetWeatherAmbientLightIntensity(void) { return ambIntensityCurrent + lightningFlashPower * 1.2f; }
Color GetWeatherDirLightColor(void) { return isDayTime ? DIR_LIGHT_COLOR_DAY : DIR_LIGHT_COLOR_NIGHT; }
Color GetWeatherAmbientLightColor(void) { return isDayTime ? AMB_LIGHT_COLOR_DAY : AMB_LIGHT_COLOR_NIGHT; }

float GetWeatherStreetLampLevel(void) { return streetLampsCurrent; }
float GetWeatherRainIntensity(void) { return rainIntensityCurrent; }
bool IsWeatherLightningActive(void) { return lightningFlashPower > 0.0f; }
float GetWeatherCloudOpacity(void) { return cloudOpacityCurrent; }
float GetWeatherStarOpacity(void) { return starOpacityCurrent; }
