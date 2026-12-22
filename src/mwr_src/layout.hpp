#pragma once
#include "Audio.h"
#include "graphical.hpp"

struct DisplayConfig {
    const uint8_t* fonts;
    uint16_t       dispWidth;
    uint16_t       dispHeight;
    uint8_t        brightnessMin;
    uint8_t        brightnessMax;
    const char*    tftSize; // "l" for 800x480
};

namespace layout_800x480 {
constexpr uint16_t h_res = 800;
constexpr uint16_t v_res = 480;

inline constexpr uint8_t fonts[13] = {15, 16, 18, 21, 25, 27, 34, 38, 43, 56, 66, 81, 96};

inline constexpr DisplayConfig config = {
    fonts,
    h_res,
    v_res,
    20,
    255,
    "l"
};
} // namespace layout_800x480

inline const DisplayConfig displayConfig = layout_800x480::config;

// Active OLED Moving Clock Screensaver & Open-Meteo Data Store
WeatherClock cls_weather("cls_weather");

void placingGraphicObjects() {
    cls_weather.begin(0, 0, displayConfig.dispWidth, displayConfig.dispHeight);
    cls_weather.set_bg_color(TFT_BG_IS_BLACK);
}