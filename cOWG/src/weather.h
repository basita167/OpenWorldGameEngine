#ifndef WEATHER_H
#define WEATHER_H

#include "raylib.h"

typedef enum {
    WEATHER_CLEAR = 0,
    WEATHER_FOGGY,
    WEATHER_RAINY,
    WEATHER_STORMY,
    WEATHER_TYPE_COUNT
} WeatherType;

// Lifecycle
void InitWeather(void);
void UnloadWeather(void);

// Call once per frame with the frame delta time. Advances the automatic
// day/weather scenario cycle, lerps all the "current" values toward their
// targets, and steps the rain and lightning simulations.
void UpdateWeather(float dt);

// Drawing (call inside BeginMode3D/EndMode3D, after everything else so
// rain overlays the scene correctly)
void DrawWeatherRain(Camera3D camera);
void DrawWeatherStars(Camera3D camera);

// 2D overlay -- call AFTER EndMode3D() (screen-space white flash for
// stormy-weather lightning strikes)
void DrawWeatherLightningFlash(int screenWidth, int screenHeight);

// Manually force a scenario instead of waiting for the automatic cycle
// (e.g. for debug keybinds). Values still lerp in smoothly via UpdateWeather.
void SetWeatherScenario(WeatherType weather, bool isDay);

// Advance to the next entry in the built-in scenario sequence immediately
// (same step the automatic 60s timer performs).
void AdvanceWeatherScenario(void);

// --- Query helpers -----------------------------------------------------

WeatherType GetCurrentWeatherType(void);
const char *GetWeatherLabel(void);   // "Clear" / "Foggy" / "Rainy" / "Stormy"
const char *GetWeatherDayLabel(void);// "Day" / "Night"
bool  IsWeatherDayTime(void);

Color GetWeatherSkyColor(void);      // current lerped sky/background color
Color GetWeatherFogColor(void);      // current lerped fog color
float GetWeatherFogNear(void);
float GetWeatherFogFar(void);

float GetWeatherDirLightIntensity(void);  // 0..~1.5 (includes lightning boost)
float GetWeatherAmbientLightIntensity(void);
Color GetWeatherDirLightColor(void);
Color GetWeatherAmbientLightColor(void);

// 0 = lamps off, 1 = lamps on (smoothed). Night or foggy weather turns this on.
float GetWeatherStreetLampLevel(void);

// 0..1, how heavy the rain currently is (already lerped)
float GetWeatherRainIntensity(void);
bool  IsWeatherLightningActive(void);

// 0..1, opacity clouds/cloud-sprites should render at (1 = full clear-day
// clouds, 0 = hidden at night or during rain/storms). Exposed for whenever
// this project adds cloud sprites, matching the JS cloudOpacityTarget system.
float GetWeatherCloudOpacity(void);

// 0..1, current star-field opacity (fades in at night, out during day)
float GetWeatherStarOpacity(void);

#endif // WEATHER_H
