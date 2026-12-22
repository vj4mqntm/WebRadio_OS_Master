// ==================== PART 1 OF 2 (START OF FILE) ====================
#pragma once
#include "Audio.h"
#include <algorithm>
#include <ctype.h>
#include <string>
#include <vector>

#ifdef TFT_MODE_DSI
TFT_DSI& getTFT();
#endif

extern SemaphoreHandle_t mutex_display;
extern stationManagement staMgnt;
extern Audio audio;
extern bool s_f_isWebConnected;
extern bool s_f_pauseResume;
extern bool s_f_otaRunning;
extern volatile bool s_f_searchActive;
static inline void pumpAudioDuringSearch() {
    if (!s_f_isWebConnected || s_f_pauseResume || s_f_otaRunning) return;
    for (uint8_t k = 0; k < 6 && audio.inBufferFilled() < 458752 && audio.inBufferFree() > 8192; k++) {
        uint32_t before = audio.inBufferFilled();
        audio.loop();
        if (audio.inBufferFilled() <= before) break;
    }
}
extern bool s_otaPopActive;
extern bool s_f_syncPopupActive;
extern bool s_deadPopActive;
extern bool s_f_screensaverActive;
extern bool s_f_sleeping;

struct imgSize {
    uint16_t w = 0;
    uint16_t h = 0;
};

inline imgSize getImageSize(ps_ptr<char> picturePath) {
    if (picturePath.strlen() == 0) return imgSize{0, 0};
    imgSize img = {0, 0};
    auto    scaledPicPath = scaleImage(picturePath);
    if (!SD_MMC.exists(scaledPicPath.c_get())) {
        MWR_LOG_ERROR("cannot open file '{}'", scaledPicPath);
        return img;
    }
    File file = SD_MMC.open(scaledPicPath.c_get(), "r", false);
    if (!file || file.size() < 24) {
        if (file) file.close();
        return img;
    }
    uint8_t buf[8] = {0};
    file.readBytes(reinterpret_cast<char*>(buf), 3);

    if (buf[0] == 0xFF && buf[1] == 0xD8 && buf[2] == 0xFF) { // JPEG
        file.seek(2); // Start cleanly after SOI (FF D8)
        while (file.available()) {
            int b = file.read();
            if (b == -1) break;
            if (b != 0xFF) continue;
            while (b == 0xFF) { // Skip 0xFF fill bytes
                b = file.read();
                if (b == -1) break;
            }
            if (b == -1 || b == 0xD9 || b == 0xDA) break; // EOI or Start of Scan
            if (b == 0x00 || b == 0x01 || (b >= 0xD0 && b <= 0xD8)) continue;

            int lenHi = file.read();
            int lenLo = file.read();
            if (lenHi == -1 || lenLo == -1) break;
            uint16_t segLen = static_cast<uint16_t>((lenHi << 8) | lenLo);
            if (segLen < 2) break;

            if (b == 0xC0 || b == 0xC1) { // Baseline / Extended Sequential SOF
                uint8_t sof[5] = {0};
                if (file.readBytes(reinterpret_cast<char*>(sof), 5) == 5) {
                    img.h = static_cast<uint16_t>((sof[1] << 8) | sof[2]);
                    img.w = static_cast<uint16_t>((sof[3] << 8) | sof[4]);
                }
                break;
            }
            if (b == 0xC2) { // Progressive JPEG not supported by MCU decoder
                MWR_LOG_WARN("Progressive JPEG not supported: '{}'", scaledPicPath);
                break;
            }
            if (!file.seek(file.position() + (segLen - 2))) break;
        }
        file.close();
        return img;
    }
    if (buf[0] == 'B' && buf[1] == 'M') { // BMP
        for (int i = 0; i < 15; i++) file.read();
        img.w  = file.read();
        img.w += (file.read() << 8);
        img.w += (file.read() << 16);
        img.w += (file.read() << 24);
        img.h  = file.read();
        img.h += (file.read() << 8);
        img.h += (file.read() << 16);
        img.h += (file.read() << 24);
        file.close();
        return img;
    }
    if (buf[0] == 'G' && buf[1] == 'I' && buf[2] == 'F') { // GIF
        for (int i = 0; i < 3; i++) file.read();
        img.w  = file.read();
        img.w += (file.read() << 8);
        img.h  = file.read();
        img.h += (file.read() << 8);
        file.close();
        return img;
    }
    if (buf[0] == 0x89 && buf[1] == 'P' && buf[2] == 'N') { // PNG
        for (int i = 0; i < 13; i++) file.read();
        img.w  = (file.read() << 24);
        img.w += (file.read() << 16);
        img.w += (file.read() << 8);
        img.w += file.read();
        img.h  = (file.read() << 24);
        img.h += (file.read() << 16);
        img.h += (file.read() << 8);
        img.h += file.read();
        file.close();
        return img;
    }
    file.close();
    MWR_LOG_ERROR("Unknown Picture Format {}", picturePath);
    return img;
}

inline void get_registered_names() {
    printfln(s_tag.terminal, "Native Radio UI active (legacy GUI widget registry removed)");
}

// =============================================================================
// WORLDWIDE STATION SEARCH ENGINE (Used by ModernUI Search & WebSrv)
// =============================================================================
struct WorldSearchHit {
    std::string groupName;
    std::string filePath;
    std::string stationName;
    std::string cc;
    uint16_t    staNr = 0;
};

static bool worldQueryMatches(const char* haystack1, const char* haystack2, const char* haystack3, const char* query) {
    if (!query || !query[0]) return false;
    auto containsCI = [](const char* text, const char* tok, size_t tokLen) -> bool {
        if (!text || !tokLen) return false;
        size_t tLen = strlen(text);
        if (tokLen > tLen) return false;
        for (size_t i = 0; i <= tLen - tokLen; i++) {
            size_t j = 0;
            while (j < tokLen && tolower((unsigned char)text[i + j]) == tolower((unsigned char)tok[j])) j++;
            if (j == tokLen) return true;
        }
        return false;
    };

    const char* p = query;
    bool        hadToken = false;
    while (*p) {
        while (*p == ' ' || *p == '\t') p++;
        if (!*p) break;
        const char* start = p;
        while (*p && *p != ' ' && *p != '\t') p++;
        size_t len = (size_t)(p - start);
        hadToken = true;
        if (!containsCI(haystack1, start, len) &&
            !containsCI(haystack2, start, len) &&
            !containsCI(haystack3, start, len)) {
            return false;
        }
    }
    return hadToken;
}

inline size_t searchWorldwideStations(const char* query, std::vector<WorldSearchHit>& out, size_t maxHits = 80) {
    out.clear();
    if (!query) return 0;
    while (*query == ' ' || *query == '\t') query++;
    if (!query[0]) return 0;

    if (staMgnt.getGroupCount() == 0) staMgnt.scanStationGroups();
    uint16_t totalGroups = staMgnt.getGroupCount();

    if (staMgnt.hasSearchIndex()) {
        return staMgnt.searchInRam(query, maxHits, [&](const char* grpName, const char* filePath, uint16_t staNr, const char* staName, const char* cc) {
            WorldSearchHit hit;
            hit.groupName   = grpName;
            hit.filePath    = filePath;
            hit.staNr       = staNr;
            hit.stationName = staName;
            hit.cc          = cc;
            out.push_back(std::move(hit));
        });
    }
    char* buf = static_cast<char*>(ps_malloc(8192));
    if (!buf) buf = static_cast<char*>(malloc(8192));
    if (!buf) return 0;

    s_f_searchActive = true;
    vTaskDelay(pdMS_TO_TICKS(15));
    out.reserve(std::min<size_t>(maxHits, 80));
    uint32_t lastPumpMs = millis();

    for (uint16_t g = 0; g < totalGroups && out.size() < maxHits; g++) {
        if ((millis() - lastPumpMs) >= 15UL) { lastPumpMs = millis(); pumpAudioDuringSearch(); vTaskDelay(1); }

        ps_ptr<char> fPath = staMgnt.getGroupFilePath(g);
        ps_ptr<char> gName = staMgnt.getGroupName(g);
        if (!fPath.valid() || fPath.strlen() == 0) continue;

        File f = SD_MMC.open(fPath.c_get(), "r");
        if (!f) continue;

        int      depth = 0;
        bool     inStr = false;
        bool     esc = false;
        int      fieldIdx = -1;
        uint16_t staNr = 0;
        char     cc[12] = {0};
        char     name[96] = {0};
        size_t   ccLen = 0, nameLen = 0;

        uint8_t chunkCnt = 0;
        while (f.available() && out.size() < maxHits) {
            if ((++chunkCnt & 1) == 0) { if ((millis() - lastPumpMs) >= 15UL) { lastPumpMs = millis(); pumpAudioDuringSearch(); vTaskDelay(1); } }
            size_t n = f.read((uint8_t*)buf, 8192);
            if (n == 0) break;
            for (size_t i = 0; i < n && out.size() < maxHits; i++) {
                char c = buf[i];
                if (inStr) {
                    if (esc) {
                        if (depth == 2) {
                            if (fieldIdx == 1 && ccLen + 1 < sizeof(cc)) cc[ccLen++] = c;
                            else if (fieldIdx == 2 && nameLen + 1 < sizeof(name)) name[nameLen++] = c;
                        }
                        esc = false;
                    } else if (c == '\\') {
                        esc = true;
                    } else if (c == '"') {
                        inStr = false;
                    } else if (depth == 2) {
                        if (fieldIdx == 1 && ccLen + 1 < sizeof(cc)) cc[ccLen++] = c;
                        else if (fieldIdx == 2 && nameLen + 1 < sizeof(name)) name[nameLen++] = c;
                    }
                } else {
                    if (c == '"') {
                        inStr = true;
                        esc = false;
                        if (depth == 2) {
                            fieldIdx++;
                            if (fieldIdx == 1) ccLen = 0;
                            if (fieldIdx == 2) nameLen = 0;
                        }
                    } else if (c == '[') {
                        depth++;
                        if (depth == 2) {
                            staNr++;
                            fieldIdx = -1;
                            cc[0] = '\0';
                            name[0] = '\0';
                            ccLen = 0;
                            nameLen = 0;
                        }
                    } else if (c == ']') {
                        if (depth == 2) {
                            cc[ccLen] = '\0';
                            name[nameLen] = '\0';
                            const char* rawGrp   = gName.valid() ? gName.c_get() : "";
                            bool        isAirGrp = (strcasecmp(rawGrp, "AIR") == 0);
                            if (nameLen > 0 && worldQueryMatches(name, isAirGrp ? "AKASHVANI AIR" : rawGrp, cc, query)) {
                                WorldSearchHit hit;
                                hit.groupName = isAirGrp ? "AKASHVANI" : rawGrp;
                                hit.filePath = fPath.c_get();
                                hit.stationName.assign(name, nameLen);
                                hit.cc.assign(cc, ccLen);
                                hit.staNr = staNr;
                                out.push_back(std::move(hit));
                            }
                        }
                        if (depth > 0) depth--;
                    }
                }
            }
        }
        f.close();
    }
    s_f_searchActive = false;
    free(buf);
    return out.size();
}
// ==================== END OF PART 1 OF 2 ====================

// ==================== PART 2 OF 2 (END OF FILE) ====================
// =============================================================================
// LEAN OLED MOVING WEATHER CLOCK SCREENSAVER & METEO DATA STORE (Zero Heap GUI)
// =============================================================================
class WeatherClock {
  private:
    static constexpr uint16_t ICON_W   = 192;
    static constexpr uint16_t ICON_H   = 192;
    static constexpr int16_t  SS_W     = 700;
    static constexpr int16_t  SS_CLK_H = 192;
    static constexpr int16_t  SS_H     = 446;

    static constexpr float beaufortMax[13] = {
        1.0f, 5.0f, 11.0f, 19.0f, 28.0f, 38.0f, 49.0f, 61.0f, 74.0f, 88.0f, 102.0f, 117.0f, 999.0f
    };

    int16_t      m_x = 0, m_y = 0, m_w = 800, m_h = 480;
    int32_t      m_bg_color = TFT_BG_IS_BLACK;
    bool         m_enabled = false;
    bool         m_saverMode = false;
    bool         m_isNight = false;
    bool         m_has_current_temp = false;
    bool         m_isPlaying = false;

    uint8_t      m_weatherCode_hourly[24] = {0};
    float        m_temperature_hourly[24] = {0.0f};
    uint8_t      m_rainProb_hourly[24] = {0};
    float        m_current_temp = 0.0f;
    float        m_wind_speed_max = 0.0f;
    float        m_pressure = 0.0f;
    float        m_rainSum = 0.0f;
    uint8_t      m_rainProbMax = 0;
    float        m_tempMin24 = 0.0f;
    float        m_tempMax24 = 0.0f;
    uint16_t     m_sunrise = 0;
    uint16_t     m_sunset = 0;

    RTIME::rtime  m_time{};
    uint8_t       m_weekday = 0;
    ps_ptr<char>  m_name;
    ps_ptr<char>  m_city_name = "Hyderabad";
    ps_ptr<char>  m_weather_code_path;
    ps_ptr<char>  m_nowStation = "";
    ps_ptr<char>  m_nowTitle = "";
    ps_ptr<char>  m_syncStatus = "";
    ps_ptr<char>* m_temp_unit = nullptr;
    ps_ptr<char>* m_press_unit = nullptr;
    ps_ptr<char>* m_wind_speed_unit = nullptr;

    int16_t  m_ss_x = 50, m_ss_y = 16;
    int16_t  m_ss_dx = 12, m_ss_dy = 6;
    uint8_t  m_ss_move_sec = 0;
    int8_t   m_ss_last_hour = -1;
    int8_t   m_ss_last_day = -1;
    int8_t   m_ss_last_clk_hr = -1;
    int8_t   m_ss_last_clk_min = -1;
    uint16_t m_ss_scrollIdx = 0;
    int8_t   m_ss_scrollDir = 1;
    uint8_t   m_ss_scrollPause = 2;
    uint8_t   m_saverOpacity = 55;
    uint16_t* m_iconBuf = nullptr;
    int16_t   m_iconCacheCode = -1;
    uint8_t   m_iconCacheOpacity = 0;
    uint16_t  m_iconCacheW = 0;
    uint16_t  m_iconCacheH = 0;

    const char* getCleanCity() {
        const char* raw = m_city_name.valid() ? m_city_name.c_get() : "Hyderabad";
        const char* slash = strrchr(raw, '/');
        return (slash && slash[1] != '\0') ? (slash + 1) : raw;
    }

    uint8_t windSpeedToBeaufort(float speedKmh) const {
        for (uint8_t bft = 0; bft < 13; ++bft) {
            if (speedKmh <= beaufortMax[bft]) return bft;
        }
        return 12;
    }

    const char* get_weather_code_descriptions(uint8_t weatherCode) const {
        switch (weatherCode) {
            case 0:  return "Clear sky";
            case 1:  return "Mainly clear";
            case 2:  return "Partly cloudy";
            case 3:  return "Overcast";
            case 45: return "Fog";
            case 48: return "Depositing rime fog";
            case 51: return "Light drizzle";
            case 53: return "Moderate drizzle";
            case 55: return "Dense drizzle";
            case 56: return "Light freezing drizzle";
            case 57: return "Dense freezing drizzle";
            case 61: return "Slight rain";
            case 63: return "Moderate rain";
            case 65: return "Heavy rain";
            case 66: return "Light freezing rain";
            case 67: return "Heavy freezing rain";
            case 71: return "Slight snowfall";
            case 73: return "Moderate snowfall";
            case 75: return "Heavy snowfall";
            case 77: return "Snow grains";
            case 80: return "Slight rain showers";
            case 81: return "Moderate rain showers";
            case 82: return "Violent rain showers";
            case 85: return "Slight snow showers";
            case 86: return "Heavy snow showers";
            case 95: return "Thunderstorm";
            case 96: return "Thunderstorm with slight hail";
            case 97: return "Heavy thunderstorm";
            case 99: return "Thunderstorm with heavy hail";
            default: return "NA";
        }
    }

    const char* getSaverWeatherDescr(uint8_t code) const {
        if (!m_has_current_temp) return "Syncing weather...";
        switch (code) {
            case 0: return m_isNight ? "Clear sky" : "Sunny";
            case 1: return m_isNight ? "Mainly clear" : "Mostly sunny";
            case 2: return "Partly cloudy";
            case 3: return "Cloudy";
            default: return get_weather_code_descriptions(code);
        }
    }

    void drawBoldText(const ps_ptr<char>& txt, int16_t x, int16_t y, int16_t w, int16_t h,
                      int32_t color, HAlign ha, VAlign va, bool noWrap, uint8_t boldLevel, bool clearBg) {
        if (!txt.valid()) return;
        if (clearBg) getTFT().fillRect(x, y, w + 2, h + 2, TFT_BLACK);
        getTFT().setTextColor(color);
        getTFT().writeText(txt, x, y, w, h, ha, va, noWrap, true);
        if (boldLevel >= 1) getTFT().writeText(txt, x + 1, y, w, h, ha, va, noWrap, true);
        if (boldLevel >= 2) {
            getTFT().writeText(txt, x, y + 1, w, h, ha, va, noWrap, true);
            getTFT().writeText(txt, x + 1, y + 1, w, h, ha, va, noWrap, true);
        }
    }

    void drawVectorDigit(uint8_t d, int16_t x, int16_t y, int16_t w, int16_t h, int16_t t, int16_t r, int32_t color) {
        static constexpr uint8_t kSegMap[10] = {0x3F, 0x06, 0x5B, 0x4F, 0x66, 0x6D, 0x7D, 0x07, 0x7F, 0x6F};
        if (d > 9) return;
        uint8_t mask = kSegMap[d];
        int16_t midY = y + (h - t) / 2;
        int16_t topH = (h + t) / 2;
        int16_t botH = h - (midY - y);

        if (mask & 0x01) getTFT().fillRoundRect(x, y, w, t, r, color);
        if (mask & 0x02) getTFT().fillRoundRect(x + w - t, y, t, topH, r, color);
        if (mask & 0x04) getTFT().fillRoundRect(x + w - t, midY, t, botH, r, color);
        if (mask & 0x08) getTFT().fillRoundRect(x, y + h - t, w, t, r, color);
        if (mask & 0x10) getTFT().fillRoundRect(x, midY, t, botH, r, color);
        if (mask & 0x20) getTFT().fillRoundRect(x, y, t, topH, r, color);
        if (mask & 0x40) getTFT().fillRoundRect(x, midY, w, t, r, color);
    }

    int32_t dimColor(int32_t color) const {
        if (!m_saverMode || m_saverOpacity >= 100) return color;
        uint16_t c  = static_cast<uint16_t>(color);
        uint32_t r8 = (((c >> 11) & 0x1F) * 255U + 15U) / 31U;
        uint32_t g8 = (((c >> 5)  & 0x3F) * 255U + 31U) / 63U;
        uint32_t b8 = (( c        & 0x1F) * 255U + 15U) / 31U;
        r8 = (r8 * m_saverOpacity + 50U) / 100U;
        g8 = (g8 * m_saverOpacity + 50U) / 100U;
        b8 = (b8 * m_saverOpacity + 50U) / 100U;
        uint16_t r5 = static_cast<uint16_t>((r8 * 31U + 127U) / 255U);
        uint16_t g6 = static_cast<uint16_t>((g8 * 63U + 127U) / 255U);
        uint16_t b5 = static_cast<uint16_t>((b8 * 31U + 127U) / 255U);
        return static_cast<int32_t>((r5 << 11) | (g6 << 5) | b5);
    }

    static size_t fitSaverCharsInWidth(const char* s, uint16_t maxPx) {
        uint32_t acc = 0;
        size_t   cnt = 0;
        while (s[cnt]) {
            uint16_t gw = getTFT().getTotalGlyphWidth((uint8_t)s[cnt]);
            if (gw == 0) gw = 14;
            if (acc + gw > maxPx) break;
            acc += gw;
            cnt++;
        }
        return cnt;
    }

    bool isFbByteSwapped(int16_t px, int16_t py) {
        static int8_t s_swapped = -1;
        if (s_swapped >= 0) return (s_swapped == 1);
        uint16_t sample = 0;
        getTFT().fillRect(px, py, 1, 1, TFT_RED);
        if (getTFT().copyFramebuffer(FB_VISIBLE, &sample, (uint16_t)px, (uint16_t)py, 1, 1)) {
            s_swapped = (sample == 0x00F8) ? 1 : 0;
        } else {
            s_swapped = 0;
        }
        getTFT().fillRect(px, py, 1, 1, TFT_BLACK);
        return (s_swapped == 1);
    }

    static uint16_t dimRgb565Pixel(uint16_t c, uint8_t opacity, bool swapped) {
        if (c == 0) return 0;
        if (swapped) c = static_cast<uint16_t>((c >> 8) | (c << 8));
        uint32_t r8 = (((c >> 11) & 0x1F) * 255U + 15U) / 31U;
        uint32_t g8 = (((c >> 5)  & 0x3F) * 255U + 31U) / 63U;
        uint32_t b8 = (( c        & 0x1F) * 255U + 15U) / 31U;

        // Soft black-floor suppression clears faint PNG glow halos on pure OLED black
        uint32_t floorCut = (opacity < 100) ? ((100U - opacity) / 4U) : 0U;
        r8 = (r8 > floorCut) ? (((r8 - floorCut) * opacity + 50U) / 100U) : 0U;
        g8 = (g8 > floorCut) ? (((g8 - floorCut) * opacity + 50U) / 100U) : 0U;
        b8 = (b8 > floorCut) ? (((b8 - floorCut) * opacity + 50U) / 100U) : 0U;

        uint16_t r5 = static_cast<uint16_t>((r8 * 31U + 127U) / 255U);
        uint16_t g6 = static_cast<uint16_t>((g8 * 63U + 127U) / 255U);
        uint16_t b5 = static_cast<uint16_t>((b8 * 31U + 127U) / 255U);
        if (r5 == 0 && b5 == 0 && g6 <= 1) g6 = 0; // Prevent residual 1-LSB green tint

        uint16_t out = static_cast<uint16_t>((r5 << 11) | (g6 << 5) | b5);
        if (swapped) out = static_cast<uint16_t>((out >> 8) | (out << 8));
        return out;
    }

    void showWeatherIcon(uint8_t weatherCode, int16_t x, int16_t y) {
        uint8_t curOpacity = m_saverMode ? m_saverOpacity : 100;
        if (m_iconBuf && m_iconCacheCode == (int16_t)weatherCode &&
            m_iconCacheOpacity == curOpacity && m_iconCacheW > 0 && m_iconCacheH > 0) {
            int16_t ix = x + (int16_t)(ICON_W - m_iconCacheW) / 2;
            int16_t iy = y + (int16_t)(ICON_H - m_iconCacheH) / 2;
            getTFT().copyFramebuffer(m_iconBuf, FB_VISIBLE, (uint16_t)ix, (uint16_t)iy, m_iconCacheW, m_iconCacheH, true);
            return;
        }

        m_weather_code_path.assignf("/meteo/{}.png", weatherCode);
        if (!SD_MMC.exists(scaleImage(m_weather_code_path).c_get())) {
            m_weather_code_path.assign("/meteo/100.png");
        }
        imgSize sz = getImageSize(m_weather_code_path);
        if (sz.w > 0 && sz.h > 0 && sz.w <= ICON_W && sz.h <= ICON_H) {
            int16_t ix      = x + (int16_t)(ICON_W - sz.w) / 2;
            int16_t iy      = y + (int16_t)(ICON_H - sz.h) / 2;
            bool    swapped = (curOpacity < 100) ? isFbByteSwapped(ix, iy) : false;

            if (drawImage(m_weather_code_path, ix, iy, sz.w, sz.h)) {
                if (!m_iconBuf) {
                    m_iconBuf = static_cast<uint16_t*>(ps_malloc(ICON_W * ICON_H * sizeof(uint16_t)));
                    if (!m_iconBuf) m_iconBuf = static_cast<uint16_t*>(malloc(ICON_W * ICON_H * sizeof(uint16_t)));
                }
                if (m_iconBuf && getTFT().copyFramebuffer(FB_VISIBLE, m_iconBuf, (uint16_t)ix, (uint16_t)iy, sz.w, sz.h)) {
                    if (curOpacity < 100) {
                        size_t n = static_cast<size_t>(sz.w) * static_cast<size_t>(sz.h);
                        for (size_t i = 0; i < n; i++) {
                            m_iconBuf[i] = dimRgb565Pixel(m_iconBuf[i], curOpacity, swapped);
                        }
                        getTFT().copyFramebuffer(m_iconBuf, FB_VISIBLE, (uint16_t)ix, (uint16_t)iy, sz.w, sz.h, true);
                    }
                    m_iconCacheCode    = static_cast<int16_t>(weatherCode);
                    m_iconCacheOpacity = curOpacity;
                    m_iconCacheW       = sz.w;
                    m_iconCacheH       = sz.h;
                }
            }
        }
    }

    void drawSaverClock(bool forceDigits) {
        constexpr int16_t dW       = 116;
        constexpr int16_t dH       = 180;
        constexpr int16_t t        = 24;
        constexpr int16_t r        = 9;
        constexpr int16_t pairGap  = 22;
        constexpr int16_t colonGap = 16;
        constexpr int16_t colonW   = 48;
        constexpr int16_t totalW   = 4 * dW + 2 * pairGap + 2 * colonGap + colonW;

        int16_t startX = m_ss_x + (SS_W - totalW) / 2;
        int16_t topY   = m_ss_y + (SS_CLK_H - dH) / 2;
        int16_t colonX = startX + 2 * dW + pairGap + colonGap;
        int32_t clkCol = dimColor(TFT_CYAN);

        if (forceDigits || m_ss_last_clk_hr != (int8_t)m_time.hour || m_ss_last_clk_min != (int8_t)m_time.minute) {
            getTFT().fillRect(m_ss_x, m_ss_y, SS_W, SS_CLK_H, TFT_BLACK);
            drawVectorDigit(m_time.hour / 10,   startX,                                    topY, dW, dH, t, r, clkCol);
            drawVectorDigit(m_time.hour % 10,   startX + dW + pairGap,                     topY, dW, dH, t, r, clkCol);
            drawVectorDigit(m_time.minute / 10, colonX + colonW + colonGap,                topY, dW, dH, t, r, clkCol);
            drawVectorDigit(m_time.minute % 10, colonX + colonW + colonGap + dW + pairGap, topY, dW, dH, t, r, clkCol);
            m_ss_last_clk_hr  = m_time.hour;
            m_ss_last_clk_min = m_time.minute;
        }

        getTFT().fillRect(colonX, topY, colonW, dH, TFT_BLACK);
        if ((m_time.second & 1) == 0) {
            int16_t dotX = colonX + (colonW - t) / 2;
            getTFT().fillRoundRect(dotX, topY + 46,  t, t, 7, clkCol);
            getTFT().fillRoundRect(dotX, topY + 110, t, t, 7, clkCol);
        }
    }

    void drawSaverWeatherPanel() {
        static constexpr const char* kWeekdays[7] = {
            "Sunday", "Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday"
        };
        static constexpr const char* kMonths[12] = {
            "January", "February", "March", "April", "May", "June",
            "July", "August", "September", "October", "November", "December"
        };

        uint8_t hr = (m_time.hour < 24) ? m_time.hour : 0;
        if (m_has_current_temp) m_current_temp = m_temperature_hourly[hr];

        int16_t yBot = m_ss_y + SS_CLK_H + 10;
        int16_t rx   = m_ss_x + ICON_W + 12;
        int16_t rw   = SS_W - ICON_W - 12;

        getTFT().fillRect(m_ss_x, yBot, ICON_W, ICON_H, TFT_BLACK);
        showWeatherIcon(m_has_current_temp ? m_weatherCode_hourly[hr] : 100, m_ss_x, yBot);
        getTFT().fillRect(rx, yBot, rw + 2, 196, TFT_BLACK);

        ps_ptr<char> tempBuf;
        const char*  unitStr = "°C";
        float        tempVal = m_current_temp;
        if (m_temp_unit && m_temp_unit->valid() && *m_temp_unit == "F") {
            tempVal = m_current_temp * 1.8f + 32.0f;
            unitStr = "°F";
        }
        if (m_has_current_temp) tempBuf.assignf("{:3.1}{}", tempVal, unitStr);
        else                    tempBuf.assignf("--.-{}", unitStr);
        drawBoldText(tempBuf, rx, yBot, 232, 76, dimColor(TFT_GOLD), HAlign::Left, VAlign::Middle, true, 2, false);

        ps_ptr<char> condBuf;
        condBuf.assign(getSaverWeatherDescr(m_weatherCode_hourly[hr]));
        drawBoldText(condBuf, rx + 238, yBot + 2, rw - 238, 38, dimColor(TFT_GREEN), HAlign::Left, VAlign::Middle, true, 1, false);

        ps_ptr<char> windBuf;
        if (m_has_current_temp && m_wind_speed_unit && m_wind_speed_unit->valid()) {
            if (*m_wind_speed_unit == "m/s")      windBuf.assignf("Wind: {:2.1} m/s", m_wind_speed_max / 3.6f);
            else if (*m_wind_speed_unit == "bft") windBuf.assignf("Wind: {} bft", windSpeedToBeaufort(m_wind_speed_max));
            else                                  windBuf.assignf("Wind: {:.0} km/h", m_wind_speed_max);
        } else {
            windBuf.assign("Wind: --");
        }
        drawBoldText(windBuf, rx + 238, yBot + 42, rw - 238, 34, dimColor(TFT_DEEPSKYBLUE), HAlign::Left, VAlign::Middle, true, 0, false);

        ps_ptr<char> cityBuf;
        cityBuf.assign(getCleanCity());
        drawBoldText(cityBuf, rx, yBot + 80, rw, 42, dimColor(TFT_CYAN), HAlign::Left, VAlign::Middle, true, 1, false);

        const char* wdName = (m_weekday < 7) ? kWeekdays[m_weekday] : "";
        const char* moName = (m_time.month >= 1 && m_time.month <= 12) ? kMonths[m_time.month - 1] : "";
        if (m_time.year >= 2000 && moName[0] != '\0') {
            ps_ptr<char> dateBuf;
            dateBuf.assignf("{}, {} {} {}", wdName, m_time.day, moName, m_time.year);
            drawBoldText(dateBuf, rx, yBot + 122, rw, 36, dimColor(TFT_WHITE), HAlign::Left, VAlign::Middle, true, 0, false);
        }

        ps_ptr<char> sunBuf;
        sunBuf.assignf("Sunrise: {:02}:{:02}   Sunset: {:02}:{:02}",
                       m_sunrise / 60, m_sunrise % 60, m_sunset / 60, m_sunset % 60);
        getTFT().setFontSize(27);
        getTFT().setTextColor(dimColor(TFT_CORNSILK));
        getTFT().writeText(sunBuf, rx, yBot + 158, rw, 36, HAlign::Left, VAlign::Middle, true, false);

        m_ss_last_hour = hr;
        m_ss_last_day  = m_time.day;
    }

    void drawSaverNowPlaying(bool advanceScroll) {
        if (!m_enabled || !m_saverMode) return;
        int16_t yPlay = m_ss_y + SS_CLK_H + 210;

        ps_ptr<char> line;
        int32_t      color = TFT_DARKGREY;

        if (m_syncStatus.valid() && m_syncStatus.strlen() > 0) {
            line  = m_syncStatus;
            color = TFT_GOLD;
        } else if (m_isPlaying && m_nowStation.valid() && m_nowStation.strlen() > 0) {
            if (m_nowTitle.valid() && m_nowTitle.strlen() > 0 && !m_nowTitle.equals(m_nowStation)) {
                line.assignf("Now Playing: {} - {}", m_nowStation, m_nowTitle);
            } else {
                line.assignf("Now Playing: {}", m_nowStation);
            }
            color = TFT_GREENYELLOW;
        } else {
            line.assign("Standby - Table Clock");
            color = TFT_DARKGREY;
        }

        getTFT().setFontSize(27);
        getTFT().setTextColor(dimColor(color));

        const char* fullStr = line.c_get();
        size_t      strLen  = line.strlen();
        uint16_t    availW  = SS_W - 20;
        size_t      fitAll  = fitSaverCharsInWidth(fullStr, availW);

        if (fitAll >= strLen) {
            m_ss_scrollIdx = 0;
            bool offscreen = getTFT().setRenderTarget(2);
            getTFT().fillRect(m_ss_x, yPlay, SS_W, 44, TFT_BLACK);
            getTFT().fillRect(m_ss_x + 24, yPlay + 1, SS_W - 48, 1, dimColor(TFT_DARKGREY));
            getTFT().writeText(line, m_ss_x + 10, yPlay + 5, availW, 38, HAlign::Center, VAlign::Middle, true, false);
            if (offscreen) {
                getTFT().setRenderTarget(0);
                getTFT().copyFramebuffer(2, FB_VISIBLE, (uint16_t)m_ss_x, (uint16_t)yPlay, (uint16_t)SS_W, 44, true);
            }
            return;
        }

        static constexpr const char kSep[]  = "     |     ";
        constexpr size_t            kSepLen = sizeof(kSep) - 1;
        size_t                      loopLen = strLen + kSepLen;
        if (m_ss_scrollIdx >= loopLen) m_ss_scrollIdx = 0;

        if (advanceScroll) {
            if (m_ss_scrollPause > 0) {
                m_ss_scrollPause--;
                return;
            }
            m_ss_scrollIdx = (uint16_t)((m_ss_scrollIdx + 2) % loopLen);
            while (m_ss_scrollIdx < strLen && (((uint8_t)fullStr[m_ss_scrollIdx] & 0xC0) == 0x80)) {
                m_ss_scrollIdx = (uint16_t)((m_ss_scrollIdx + 1) % loopLen);
            }
            if (m_ss_scrollIdx < 2) {
                m_ss_scrollIdx   = 0;
                m_ss_scrollPause = 2;
            }
        }

        char     visBuf[128];
        size_t   outLen = 0;
        uint32_t accPx  = 0;
        size_t   pos    = m_ss_scrollIdx;
        while (outLen + 1 < sizeof(visBuf)) {
            char    ch = (pos < strLen) ? fullStr[pos] : kSep[pos - strLen];
            uint8_t b  = (uint8_t)ch;
            if ((b & 0xC0) != 0x80) {
                if (outLen + 4 >= sizeof(visBuf)) break;
                uint16_t gw = getTFT().getTotalGlyphWidth(b);
                if (gw == 0) gw = 14;
                if (accPx + gw > availW) break;
                accPx += gw;
            }
            visBuf[outLen++] = ch;
            pos++;
            if (pos >= loopLen) pos = 0;
        }
        if (outLen == 0) {
            visBuf[0] = fullStr[0];
            outLen    = 1;
        }
        visBuf[outLen] = '\0';

        bool offscreen = getTFT().setRenderTarget(2);
        getTFT().fillRect(m_ss_x, yPlay, SS_W, 44, TFT_BLACK);
        getTFT().fillRect(m_ss_x + 24, yPlay + 1, SS_W - 48, 1, dimColor(TFT_DARKGREY));
        getTFT().writeText(visBuf, m_ss_x + 10, yPlay + 5, availW, 38, HAlign::Left, VAlign::Middle, true, false);
        if (offscreen) {
            getTFT().setRenderTarget(0);
            getTFT().copyFramebuffer(2, FB_VISIBLE, (uint16_t)m_ss_x, (uint16_t)yPlay, (uint16_t)SS_W, 44, true);
        }
    }

    void drawMovingSaver(bool fullClear) {
        if (!m_enabled) return;
        xSemaphoreTake(mutex_display, portMAX_DELAY);
        if (fullClear) getTFT().fillRect(0, 0, 800, 480, TFT_BLACK);
        drawSaverClock(fullClear);
        drawSaverWeatherPanel();
        drawSaverNowPlaying(false);
        xSemaphoreGive(mutex_display);
    }

  public:
    explicit WeatherClock(ps_ptr<char> name) : m_name(name) {}
    ~WeatherClock() {
        if (m_iconBuf) {
            free(m_iconBuf);
            m_iconBuf = nullptr;
        }
    }

    void begin(uint16_t x, uint16_t y, uint16_t w, uint16_t h) {
        m_x = x; m_y = y; m_w = w; m_h = h;
        m_enabled = false;
    }

    void set_bg_color(int32_t color) { m_bg_color = color; }
    bool is_enabled() const { return m_enabled; }

    void setScreensaverMode(bool active) {
        m_saverMode       = active;
        m_ss_move_sec     = 0;
        m_ss_last_clk_hr  = -1;
        m_ss_last_clk_min = -1;
    }

    void show() {
        m_enabled = true;
        if (m_saverMode && (s_f_screensaverActive || s_f_sleeping)) drawMovingSaver(true);
    }

    void hide() {
        if (m_enabled) {
            xSemaphoreTake(mutex_display, portMAX_DELAY);
            getTFT().fillRect(0, 0, 800, 480, TFT_BLACK);
            xSemaphoreGive(mutex_display);
        }
        m_enabled = false;
    }

    void update_meteo_data(const std::vector<METEO::METEO_HOURLY>& hourly, const std::vector<METEO::METEO_DAILY>& daily) {
        if (hourly.size() < 24 || daily.empty()) return;

        m_tempMin24 = hourly[0].temperature;
        m_tempMax24 = hourly[0].temperature;
        for (int i = 0; i < 24; i++) {
            m_weatherCode_hourly[i] = hourly[i].weatherCode;
            m_temperature_hourly[i] = hourly[i].temperature;
            m_rainProb_hourly[i]    = hourly[i].precipitationProbability;
            if (hourly[i].temperature < m_tempMin24) m_tempMin24 = hourly[i].temperature;
            if (hourly[i].temperature > m_tempMax24) m_tempMax24 = hourly[i].temperature;
        }
        uint8_t idx        = (m_time.hour < 24) ? m_time.hour : 0;
        m_current_temp     = m_temperature_hourly[idx];
        m_wind_speed_max   = daily[0].windSpeedMax;
        m_pressure         = static_cast<float>(daily[0].meanSurfacePressure);
        m_rainSum          = daily[0].precipitationSum;
        m_rainProbMax      = daily[0].precipitationProbabilityMax;
        m_has_current_temp = true;

        m_sunrise = daily[0].sunrise.hour * 60 + daily[0].sunrise.minute;
        m_sunset  = daily[0].sunset.hour * 60 + daily[0].sunset.minute;
        uint16_t nowMin = m_time.hour * 60 + m_time.minute;
        m_isNight = !(nowMin >= m_sunrise && nowMin < m_sunset);

        update_display();
    }

    void update_display() {
        if ((!s_f_screensaverActive && !s_f_sleeping) || s_otaPopActive || s_f_syncPopupActive || s_deadPopActive) return;
        if (m_enabled && m_saverMode) drawMovingSaver(false);
    }

    void update_time(RTIME::rtime time) {
        m_time = time;
        uint16_t t = m_time.hour * 60 + m_time.minute;
        if (m_sunrise || m_sunset) m_isNight = !(t >= m_sunrise && t < m_sunset);
        if (!m_enabled || !m_saverMode) return;
        if ((!s_f_screensaverActive && !s_f_sleeping) || s_otaPopActive || s_f_syncPopupActive || s_deadPopActive) return;

        m_ss_move_sec++;
        if (m_ss_move_sec >= 15) {
            m_ss_move_sec = 0;
            m_ss_x += m_ss_dx;
            m_ss_y += m_ss_dy;
            if (m_ss_x < 10)          { m_ss_x = 10;          m_ss_dx = -m_ss_dx; }
            if (m_ss_x + SS_W > 790)  { m_ss_x = 790 - SS_W;  m_ss_dx = -m_ss_dx; }
            if (m_ss_y < 6)           { m_ss_y = 6;           m_ss_dy = -m_ss_dy; }
            if (m_ss_y + SS_H > 474)  { m_ss_y = 474 - SS_H;  m_ss_dy = -m_ss_dy; }
            drawMovingSaver(true);
        } else {
            xSemaphoreTake(mutex_display, portMAX_DELAY);
            drawSaverClock(false);
            if (m_ss_last_hour != (int8_t)m_time.hour || m_ss_last_day != (int8_t)m_time.day) {
                drawSaverWeatherPanel();
            }
            drawSaverNowPlaying(true);
            xSemaphoreGive(mutex_display);
        }
    }

    void locale(ps_ptr<char>* temp_unit, ps_ptr<char>* press_unit, ps_ptr<char>* wind_speed_unit) {
        m_temp_unit       = temp_unit;
        m_press_unit      = press_unit;
        m_wind_speed_unit = wind_speed_unit;
    }

    void        setCityName(ps_ptr<char> city) { if (city.valid() && city.strlen() > 0) m_city_name = city; }
    void        setWeekday(uint8_t wd)         { m_weekday = wd; }
    bool        hasCurrentTemp() const         { return m_has_current_temp; }
    float       getCurrentTemp() const         { uint8_t h = (m_time.hour < 24) ? m_time.hour : 0; return m_has_current_temp ? m_temperature_hourly[h] : m_current_temp; }
    const char* getCityNameStr()               { return getCleanCity(); }
    bool        isNight() const                { return m_isNight; }
    uint8_t     getCurrentWeatherCode() const  { uint8_t h = (m_time.hour < 24) ? m_time.hour : 0; return m_weatherCode_hourly[h]; }
    const char* getCurrentCondition()          { uint8_t h = (m_time.hour < 24) ? m_time.hour : 0; return getSaverWeatherDescr(m_weatherCode_hourly[h]); }
    float       getHourlyTemp(uint8_t hr) const        { return (hr < 24) ? m_temperature_hourly[hr] : m_current_temp; }
    uint8_t     getHourlyWeatherCode(uint8_t hr) const { return (hr < 24) ? m_weatherCode_hourly[hr] : 0; }
    uint8_t     getHourlyRainProb(uint8_t hr) const    { return (hr < 24) ? m_rainProb_hourly[hr] : 0; }
    float       getTempMin24() const           { return m_tempMin24; }
    float       getTempMax24() const           { return m_tempMax24; }
    float       getWindSpeedMax() const        { return m_wind_speed_max; }
    float       getPressure() const            { return m_pressure; }
    float       getRainSum() const             { return m_rainSum; }
    uint8_t     getRainProbMax() const         { return m_rainProbMax; }
    uint16_t    getSunriseMin() const          { return m_sunrise; }
    uint16_t    getSunsetMin() const           { return m_sunset; }
    uint8_t     getBeaufort(float kmh) const   { return windSpeedToBeaufort(kmh); }

    void setNowPlaying(ps_ptr<char> station, ps_ptr<char> title, bool playing) {
        m_nowStation     = station.valid() ? station : ps_ptr<char>("");
        m_nowTitle       = title.valid() ? title : ps_ptr<char>("");
        m_isPlaying      = playing;
        m_ss_scrollIdx   = 0;
        m_ss_scrollDir   = 1;
        m_ss_scrollPause = 2;
        if (m_enabled && m_saverMode && (s_f_screensaverActive || s_f_sleeping) && !s_otaPopActive && !s_f_syncPopupActive && !s_deadPopActive) {
            xSemaphoreTake(mutex_display, portMAX_DELAY);
            drawSaverNowPlaying(false);
            xSemaphoreGive(mutex_display);
        }
    }

    void setSyncStatus(ps_ptr<char> status) {
        m_syncStatus = status.valid() ? status : ps_ptr<char>("");
        if (m_enabled && m_saverMode && (s_f_screensaverActive || s_f_sleeping) && !s_otaPopActive && !s_f_syncPopupActive && !s_deadPopActive) {
            xSemaphoreTake(mutex_display, portMAX_DELAY);
            drawSaverNowPlaying(false);
            xSemaphoreGive(mutex_display);
        }
    }

    void setSaverOpacity(uint8_t pct) {
        m_saverOpacity     = std::clamp<uint8_t>(pct, 20, 100);
        m_iconCacheOpacity = 0;
        m_ss_last_clk_hr   = -1;
        m_ss_last_clk_min  = -1;
        if (m_enabled && m_saverMode && (s_f_screensaverActive || s_f_sleeping) && !s_otaPopActive && !s_f_syncPopupActive && !s_deadPopActive) drawMovingSaver(true);
    }
};
// ==================== END OF PART 2 OF 2 ====================