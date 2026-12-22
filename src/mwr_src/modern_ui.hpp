// ==================== PART 1 OF 6 (START OF FILE) ====================
#pragma once

#include <Arduino.h>
#include <esp_chip_info.h>
#include <SD_MMC.h>
#include <WiFi.h>
#include <algorithm>
#include <ctype.h>
#include <math.h>
#include <string>
#include <vector>

// Forward declarations for functions defined later in main.cpp
void    nextFavStation();
void    prevFavStation();
void    logAlarmItems();
boolean isAudio(ps_ptr<char> path);
void    enterDisplayOff();
bool    startSyncWithAudioPause(const char* reason);
void    pauseAudioForActiveSync();
const char* getC6FwVersionStr();
const char* getHostFwVersionStr();
void    queueFastStationTune(const char* filePath, uint16_t staNr, const char* previewName);

extern bool s_deadPopActive;
extern bool s_otaPopActive;
extern decltype(s_tone) s_userTone;

class ModernUI {
  private:
// ---- Pure OLED Black Palette (RGB565 — Matched to Vivid Natural Screensaver Colors) ----
    static constexpr uint16_t C_BG       = 0x0000; // Pure OLED black background across entire GUI
    static constexpr uint16_t C_CARD     = 0x10A4; // Rich graphite-slate 3D card surface
    static constexpr uint16_t C_CARD_HI  = 0x2166; // Elevated brushed-slate for active controls
    static constexpr uint16_t C_WELL     = 0x0841; // Deep recessed obsidian instrument well
    static constexpr uint16_t C_BORDER   = 0x3A09; // Crisp brushed-steel bevel border
    static constexpr uint16_t C_TEXT     = 0xF7BE; // Crisp pure white (zero bloom)
    static constexpr uint16_t C_DATE     = 0xE71C; // Clean neutral ivory for Top Bar Date
    static constexpr uint16_t C_MUTED    = 0x6B6D; // Neutral inactive grey (also Non-HD badge)
    static constexpr uint16_t C_BLUE     = 0x2C7F; // Vivid natural cobalt blue
    static constexpr uint16_t C_BLUE_DK  = 0x0927; // Deep midnight cobalt fill
    static constexpr uint16_t C_CYAN     = 0x073F; // Vivid screensaver-matched cyan
    static constexpr uint16_t C_CYAN_DK  = 0x0146; // Deep ocean-teal fill
    static constexpr uint16_t C_VOL_FILL = 0x059B; // Clean cyan-teal volume slider fill
    static constexpr uint16_t C_TECH_TXT = 0x3F76; // Crisp mint-aqua for active broadcast & HD badge
    static constexpr uint16_t C_GREEN    = 0x2F0D; // Vivid natural emerald
    static constexpr uint16_t C_LGREEN   = 0x57EC; // Crisp light green (default speaker icon)
    static constexpr uint16_t C_GREEN_DK = 0x0142; // Deep forest-green fill
    static constexpr uint16_t C_GOLD     = 0xFEA0; // True screensaver gold (#FFD700)
    static constexpr uint16_t C_AMBER    = 0xFCE5; // Vivid warm amber
    static constexpr uint16_t C_AMBER_DK = 0x28E0; // Deep espresso-amber fill
    static constexpr uint16_t C_RED      = 0xF1C7; // Pure studio crimson
    static constexpr uint16_t C_RED_HI   = 0xFACB; // Bright alert red
    static constexpr uint16_t C_RED_DK   = 0x3061; // Deep burgundy fill
    static constexpr uint16_t C_PURPLE   = 0x9BDF; // Clean lavender-violet
    static constexpr uint16_t C_TRACK_BG = 0x18E3; // Clean neutral dark slider track

    // ---- Lite 3D Rendering Primitives (Zero Audio Overhead) ----
    static inline uint16_t rgb565Blend(uint16_t a, uint16_t b, uint8_t alpha) {
        uint32_t inv = 255U - alpha;
        uint32_t r   = (((a >> 11) & 0x1FU) * inv + ((b >> 11) & 0x1FU) * alpha) / 255U;
        uint32_t g   = (((a >> 5)  & 0x3FU) * inv + ((b >> 5)  & 0x3FU) * alpha) / 255U;
        uint32_t bl  = ((a & 0x1FU) * inv + (b & 0x1FU) * alpha) / 255U;
        return (uint16_t)((r << 11) | (g << 5) | bl);
    }

    void drawVGradRoundRect(int16_t x, int16_t y, int16_t w, int16_t h, int16_t r, uint16_t topCol, uint16_t botCol) {
        if (w <= 4 || h <= 4) return;
        getTFT().fillRoundRect(x, y, w, h, r, botCol);
        int16_t innerH = h - 2;
        for (int16_t dy = 0; dy < innerH; dy += 2) {
            int16_t inset = 1;
            if (dy < r) {
                int16_t d = r - dy;
                inset = r - (int16_t)sqrtf((float)(r * r - d * d)) + 1;
            } else if (dy + 1 >= innerH - r) {
                int16_t d = std::min<int16_t>((dy + 1) - (innerH - r) + 1, r);
                inset = r - (int16_t)sqrtf((float)(r * r - d * d)) + 1;
            }
            if (inset < 1) inset = 1;
            int16_t lw = w - inset * 2;
            int16_t bh = (dy + 2 <= innerH) ? 2 : 1;
            if (lw > 0) {
                uint8_t a = (uint8_t)((dy * 255) / std::max<int16_t>(innerH - 1, 1));
                getTFT().fillRect(x + inset, y + 1 + dy, lw, bh, rgb565Blend(topCol, botCol, a));
            }
        }
    }

    void drawCard3D(int16_t x, int16_t y, int16_t w, int16_t h, int16_t r, uint16_t fillCol, uint16_t bdrCol) {
        // Soft 2-layer drop shadow on midnight canvas
        getTFT().fillRoundRect(x + 3, y + 4, w, h, r, 0x0000);
        getTFT().fillRoundRect(x + 1, y + 2, w, h, r, 0x0000);
        getTFT().fillRoundRect(x, y, w, h, r, fillCol);
        // Smooth top glass sheen fading cleanly into fillCol (keeps partial redraws seamless)
        int16_t sheenH = (h >= 48 && h <= 56) ? 3 : std::min<int16_t>(22, h / 3);
        uint16_t hiCol = rgb565Blend(fillCol, 0xFFFF, 38);
        for (int16_t dy = 0; dy < sheenH; dy += 2) {
            int16_t inset = (dy < r) ? (r - (int16_t)sqrtf((float)(r * r - (r - dy) * (r - dy))) + 1) : 1;
            int16_t lw = w - inset * 2;
            int16_t bh = (dy + 2 <= sheenH) ? 2 : 1;
            if (lw > 0) {
                uint8_t a = (uint8_t)((dy * 255) / std::max<int16_t>(sheenH, 1));
                getTFT().fillRect(x + inset, y + 1 + dy, lw, bh, rgb565Blend(hiCol, fillCol, a));
            }
        }
        getTFT().drawRoundRect(x + 1, y + 1, w - 2, h - 2, std::max<int16_t>(r - 1, 1), rgb565Blend(bdrCol, fillCol, 155));
        getTFT().drawRoundRect(x, y, w, h, r, bdrCol);
    }

    void drawBtn3D(int16_t x, int16_t y, int16_t w, int16_t h, int16_t r, uint16_t fillCol, uint16_t bdrCol) {
        getTFT().fillRoundRect(x + 2, y + 3, w, h, r, 0x0000);
        uint16_t topCol = rgb565Blend(fillCol, 0xFFFF, 62);
        uint16_t botCol = rgb565Blend(fillCol, 0x0000, 95);
        drawVGradRoundRect(x, y, w, h, r, topCol, botCol);
        // Glossy inner bevel rim
        getTFT().drawRoundRect(x + 1, y + 1, w - 2, h - 2, std::max<int16_t>(r - 1, 1), rgb565Blend(bdrCol, 0xFFFF, 75));
        getTFT().drawRoundRect(x, y, w, h, r, bdrCol);
    }

    void drawWell3D(int16_t x, int16_t y, int16_t w, int16_t h, int16_t r, uint16_t fillCol, uint16_t bdrCol) {
        getTFT().fillRoundRect(x, y, w, h, r, fillCol);
        getTFT().drawRoundRect(x + 1, y + 1, w - 2, h - 2, std::max<int16_t>(r - 1, 1), 0x0000);
        getTFT().drawRoundRect(x, y, w, h, r, bdrCol);
    }

    static inline int16_t roundRectInset(
        int16_t dy, int16_t h, int16_t r) {
        if (r <= 0) return 0;
        int16_t rr = std::min<int16_t>(r, h / 2);
        float d = 0.0f;
        if (dy < rr) d = (float)rr - ((float)dy + 0.5f);
        else if (dy >= h - rr)
            d = ((float)dy + 0.5f) - (float)(h - rr);
        else return 0;
        float disc = (float)rr * (float)rr - d * d;
        if (disc <= 0.0f) return rr;
        int16_t ins = rr - (int16_t)roundf(sqrtf(disc));
        return (ins < 0) ? 0 : ins;
    }

    void drawRoundRectFillScanline(
        int16_t x, int16_t y, int16_t w, int16_t h,
        int16_t r, uint16_t col) {
        if (w <= 0 || h <= 0) return;
        int16_t mh = std::min<int16_t>(w, h) / 2;
        int16_t cr = std::min<int16_t>(
            std::max<int16_t>(r, 0), mh);
        for (int16_t dy = 0; dy < cr; dy++) {
            int16_t ins = roundRectInset(dy, h, cr);
            int16_t lw  = w - ins * 2;
            if (lw > 0) {
                getTFT().fillRect(x + ins, y + dy, lw, 1, col);
                getTFT().fillRect(
                    x + ins, y + h - 1 - dy, lw, 1, col);
            }
        }
        int16_t midH = h - cr * 2;
        if (midH > 0) getTFT().fillRect(x, y + cr, w, midH, col);
    }

    void drawModalFrame3D(int16_t mx, int16_t my,
                          int16_t mw, int16_t mh,
                          int16_t r, uint16_t bdrCol) {
        int16_t half = std::min<int16_t>(mw, mh) / 2;
        int16_t cr = std::min<int16_t>(
            std::max<int16_t>(r, 4), half);
        int16_t ir = std::max<int16_t>(cr - 2, 1);
        drawRoundRectFillScanline(
            mx + 2, my + 3, mw, mh, cr, 0x0000);
        for (int16_t dy = 0; dy < cr; dy++) {
            int16_t oIns = roundRectInset(dy, mh, cr);
            int16_t ow   = mw - oIns * 2;
            int16_t topY = my + dy;
            int16_t botY = my + mh - 1 - dy;
            if (dy < 2) {
                if (ow > 0) {
                    getTFT().fillRect(mx + oIns, topY, ow, 1, bdrCol);
                    getTFT().fillRect(mx + oIns, botY, ow, 1, bdrCol);
                }
            } else {
                int16_t iOff = 2 + roundRectInset(dy - 2, mh - 4, ir);
                int16_t bwL  = std::max<int16_t>(iOff - oIns, 2);
                int16_t iw   = mw - iOff * 2;
                int16_t rx   = mx + mw - oIns - bwL;
                getTFT().fillRect(mx + oIns, topY, bwL, 1, bdrCol);
                getTFT().fillRect(mx + oIns, botY, bwL, 1, bdrCol);
                if (iw > 0) {
                    getTFT().fillRect(mx + iOff, topY, iw, 1, C_CARD);
                    getTFT().fillRect(mx + iOff, botY, iw, 1, C_CARD);
                }
                getTFT().fillRect(rx, topY, bwL, 1, bdrCol);
                getTFT().fillRect(rx, botY, bwL, 1, bdrCol);
            }
        }
        int16_t midH = mh - cr * 2;
        if (midH > 0) {
            getTFT().fillRect(mx, my + cr, 2, midH, bdrCol);
            getTFT().fillRect(mx + 2, my + cr, mw - 4, midH, C_CARD);
            getTFT().fillRect(mx + mw - 2, my + cr, 2, midH, bdrCol);
        }
    }

    void drawModalBtn3D(int16_t x, int16_t y,
                        int16_t w, int16_t h, int16_t r,
                        uint16_t fillCol, uint16_t bdrCol) {
        if (w <= 6 || h <= 6) return;
        int16_t half = std::min<int16_t>(w, h) / 2;
        int16_t cr = std::min<int16_t>(
            std::max<int16_t>(r, 4), half);
        int16_t ir = std::max<int16_t>(cr - 2, 1);
        uint16_t topCol = rgb565Blend(fillCol, 0xFFFF, 62);
        uint16_t botCol = rgb565Blend(fillCol, 0x0000, 95);
        drawRoundRectFillScanline(
            x + 2, y + 3, w, h, cr, 0x0000);
        int16_t span = std::max<int16_t>(h - 5, 1);
        for (int16_t dy = 0; dy < h; dy++) {
            int16_t oIns = roundRectInset(dy, h, cr);
            int16_t ow   = w - oIns * 2;
            if (dy < 2 || dy >= h - 2) {
                if (ow > 0) {
                    getTFT().fillRect(x + oIns, y + dy, ow, 1, bdrCol);
                }
            } else {
                int16_t iOff = 2 + roundRectInset(dy - 2, h - 4, ir);
                int16_t bwL  = std::max<int16_t>(iOff - oIns, 2);
                int16_t iw   = w - iOff * 2;
                uint8_t a    = (uint8_t)(((dy - 2) * 255) / span);
                uint16_t gc  = rgb565Blend(topCol, botCol, a);
                getTFT().fillRect(x + oIns, y + dy, bwL, 1, bdrCol);
                if (iw > 0) {
                    getTFT().fillRect(x + iOff, y + dy, iw, 1, gc);
                }
                getTFT().fillRect(
                    x + w - oIns - bwL, y + dy, bwL, 1, bdrCol);
            }
        }
    }

    void drawKnob3D(int16_t x, int16_t y, uint16_t rimCol) {
        getTFT().fillCircle(x, y, 13, rimCol);
        getTFT().fillCircle(x, y, 11, 0xCE79);
        getTFT().fillCircle(x, y, 8,  0x9CF3);
        getTFT().fillCircle(x - 3, y - 3, 3, 0xFFFF);
    }

    // ---- Aligned Bottom Row Inside Home Card: Logo (Left) + Action Block (Mid) + 15-Band SP/VU (Right) ----
    static constexpr int16_t LOGO_X      = 24;
    static constexpr int16_t LOGO_Y      = 174;
    static constexpr int16_t LOGO_SIZE   = 144; // 24..168, height 174..318

    static constexpr int16_t ACT_X       = 180; // New Fav + REC Action Block (180..294)
    static constexpr int16_t ACT_Y       = 174;
    static constexpr int16_t ACT_W       = 114;
    static constexpr int16_t ACT_H       = 144;

    static constexpr int16_t REC_X       = 190, REC_Y = 184, REC_W = 94, REC_H = 56;
    static constexpr int16_t FAV_X       = 190, FAV_Y = 252, FAV_W = 94, FAV_H = 56;

    static constexpr int16_t WELL_X      = 306; // Narrowed Meter Window (306..776, 14px L/R margins)
    static constexpr int16_t WELL_Y      = 174;
    static constexpr int16_t WELL_W      = 470;
    static constexpr int16_t WELL_H      = 144;

    static constexpr uint8_t NUM_SP_BARS = 15;  // 15 native FFT bars
    static constexpr uint8_t NUM_SEGS    = 26;  // 26 * 4px = 104px tall (186..290)
    static constexpr int16_t METER_TOP_Y = 186;
    static constexpr int16_t SP_START_X  = 320; // 15 * 18 + 14 * 4 = 326px (320..646)
    static constexpr int16_t SP_BAR_W    = 18;
    static constexpr int16_t SP_PITCH    = 22;
    static constexpr int16_t VU_START_X  = 670; // 24px gap (646..670), 2 * 40 + 12 = 92px (670..762)
    static constexpr int16_t VU_BAR_W    = 40;
    static constexpr int16_t VU_PITCH    = 52;

    // ---- 65% Extreme-Left Volume Slider (x = 12..532, slim 8px bar) & Right Transport ----
    static constexpr int16_t VOL_X    = 12,  VOL_Y    = 332, VOL_W = 558, VOL_H = 66;
    static constexpr int16_t TRK_X    = 70,  TRK_Y    = 359, TRK_W = 388, TRK_H = 12;
    static constexpr int16_t PREV_X   = 588, PLAY_CX  = 683, NEXT_X = 728, TRANS_CY = 365;

    // ---- Settings Sub-Page Slider Geometry ----
    static constexpr int16_t EQ_TRK_X = 160, EQ_TRK_W = 490, EQ_TRK_H = 14;
    static constexpr int16_t EQ_ROW_Y[4] = {152, 220, 288, 356};
    static constexpr int16_t BR_TRK_X = 180, BR_TRK_Y = 148, BR_TRK_W = 480, BR_TRK_H = 14;
    static constexpr int16_t OP_TRK_X = 392, OP_TRK_Y = 288, OP_TRK_W = 368, OP_TRK_H = 14;

    static constexpr const char* kFavPath = "/favourites.json";

    static constexpr const char* kKbdRows[4] = {
        "1234567890",
        "QWERTYUIOP",
        "ASDFGHJKL",
        "ZXCVBNM"
    };

    enum Page : uint8_t {
        PAGE_NONE          = 0,
        PAGE_HOME          = 1,
        PAGE_STATIONS      = 2,
        PAGE_MEDIAS        = 3,
        PAGE_SEARCH        = 4,
        PAGE_SETTINGS      = 5,
        PAGE_EQ            = 6,
        PAGE_DISPLAY       = 7,
        PAGE_ALARM_SLEEP   = 8,
        PAGE_WEATHER_SAVER = 9,
        PAGE_SYSTEM        = 10,
        PAGE_WEATHER_FULL  = 11,
        PAGE_WIFI_SETUP    = 12,
        PAGE_BLUETOOTH     = 13,
        PAGE_DLNA          = 14,
        PAGE_RINGING       = 15
    };

    enum Modal : uint8_t {
        MODAL_NONE          = 0,
        MODAL_WIFI_INFO     = 1,
        MODAL_FACTORY_RESET = 2,
        MODAL_WIFI_SAVED    = 3,
        MODAL_NO_WIFI       = 5,
        MODAL_DEV_INFO      = 4,
        MODAL_SYNC_NOTICE   = 6
    };

    enum StationTab : uint8_t {
        STAB_PRIMARY   = 0,
        STAB_INDIA     = 1,
        STAB_COUNTRIES = 2,
        STAB_FAV       = 3
    };

    enum SearchView : uint8_t {
        SVIEW_KBD     = 0,
        SVIEW_RESULTS = 1
    };

    enum DragTarget : uint8_t {
        DRAG_NONE    = 0,
        DRAG_VOL     = 1,
        DRAG_EQ_LP   = 2,
        DRAG_EQ_BP   = 3,
        DRAG_EQ_HP   = 4,
        DRAG_EQ_BAL  = 5,
        DRAG_BRIGHT  = 6,
        DRAG_OPACITY = 7
    };

    struct MediaEntry {
        std::string name;
        std::string fullPath;
        bool        isDir;
    };

    struct FavStation {
        std::string filePath;
        std::string groupName;
        std::string stationName;
        std::string url;
        uint16_t    staNr = 0;
    };

    Page       m_page                = PAGE_NONE;
    Page       m_savedPage           = PAGE_HOME;
    Modal      m_modal               = MODAL_NONE;
    StationTab m_stationTab          = STAB_PRIMARY;
    SearchView m_searchView          = SVIEW_KBD;
    DragTarget m_dragTarget          = DRAG_NONE;
    bool       m_mediaMode           = false;
    bool       m_userPaused          = false;
    bool       m_pressed             = false;
    int16_t    m_pressX              = -1;
    int16_t    m_pressY              = -1;
    uint32_t   m_restartConfirmUntil = 0;
    uint32_t   m_weatherSyncUntilMs  = 0;
    uint32_t    m_modalAutoCloseAtMs  = 0;
    std::string m_syncNoticeTitle;
    std::string m_syncNoticeLine1;
    std::string m_syncNoticeLine2;
    uint16_t    m_syncNoticeAccent    = C_CYAN;
    uint32_t    m_pendingSyncCompleteCnt = 0;

    // Cached header & status state for flicker-free partial updates
    int8_t       m_lastMin         = -1;
    int8_t       m_lastDay         = -1;
    int8_t       m_lastLiveState   = -1;
    int8_t       m_lastBtState     = -1;
    int8_t       m_lastWifiState   = -1;
    std::string  m_lastWifiSsid;
    uint32_t     m_wifiLostSinceMs = 0;
    bool         m_noWifiDismissed = false;
    int16_t      m_modalBgX        = 0;
    int16_t      m_modalBgY        = 0;
    int16_t      m_modalBgW        = 0;
    int16_t      m_modalBgH        = 0;
    bool         m_modalBgSaved    = false;
    bool         m_wasSyncAnim     = false;
    int8_t       m_lastSyncIconSt  = -1;
    uint8_t      m_syncAnimPhase   = 0;
    uint8_t      m_lastDrawnOpacity = 255;
    int16_t      m_lastOpacityKnobX = -1;
    int16_t      m_lastTemp10      = -9999;
    uint8_t      m_lastBufPct      = 255;
    uint32_t     m_lastMediaSec    = 0xFFFFFFFF;
    uint32_t     m_lastRecSec      = 0xFFFFFFFF;
    uint32_t     m_totalStaCache   = 0;
    uint16_t     m_lastDrawnSta    = 0;
    ps_ptr<char> m_lastDrawnFile;
    uint16_t     m_lastLogoSta     = 0xFFFF;
    uint8_t      m_lastLogoCodec   = 255;
    bool         m_lastLogoMedia   = false;
    ps_ptr<char> m_lastLogoPath;
    ps_ptr<char> m_lastLogoFile;
    ps_ptr<char> m_lastHeading;
    int8_t       m_lastFavDrawn   = -1;
    int8_t       m_lastTransState = -1;
    uint8_t      m_lastDockSig[6] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};

    // Flicker-free System Sync card cache
    bool         m_lastSyncRunning = false;
    int64_t      m_lastSyncEpoch   = -1;
    uint32_t     m_lastSyncServer  = 0xFFFFFFFF;
    uint32_t     m_lastSyncSynced  = 0xFFFFFFFF;
    ps_ptr<char> m_lastSyncStatus;

    // Scrolling stream title state
    ps_ptr<char> m_titleText;
    size_t       m_scrollIdx   = 0;
    int8_t       m_scrollDir   = 1;
    uint8_t      m_scrollPause = 6;
    uint8_t      m_scrollDiv   = 0;
    bool         m_needsScroll = false;

    // Meter state caches (0=off, 1=bar, 2=peak)
    uint8_t m_vuState[2][NUM_SEGS]           = {{0}};
    uint8_t m_spState[NUM_SP_BARS][NUM_SEGS] = {{0}};
    uint32_t m_lastVuRxMs = 0;
    uint32_t m_lastSpRxMs = 0;

    // Stations & Countries state (decoupled from active playback)
    bool                  m_countryDrillDown = false;
    int16_t               m_browseGroupIdx   = -1;
    uint16_t              m_staPageStart     = 0;
    uint16_t              m_countryPageStart = 0;
    uint16_t              m_favPageStart     = 0;
    std::vector<uint16_t> m_visibleStaNrs;
    uint8_t               m_staSlotKind[8]   = {0};
    bool                  m_staEmptyShown    = false;
    int8_t                m_lastPgPrev       = -1;
    int8_t                m_lastPgNext       = -1;
    uint8_t               m_listSlotKind[4]  = {0};
    uint8_t               m_wifiRowSig[4]    = {0};
    bool                  m_listMsgShown     = false;

    // Cross-country User Saved Favourites (/favourites.json)
    bool                    m_favsLoaded = false;
    std::vector<FavStation> m_favs;

    // Worldwide Search state
    std::string                 m_searchQuery;
    std::vector<WorldSearchHit> m_searchHits;
    uint16_t                    m_searchPageStart = 0;

    // Isolated Media (SD + DLNA/LAN) Search state
    struct MediaSearchHit {
        std::string title;
        std::string pathOrUrl;
        std::string dirPath;
        std::string tag;
        uint8_t     source     = 0;  // 0=SD, 1=DLNA Track, 2=DLNA Server
        int8_t      dlnaSrvIdx = -1;
    };
    struct DlnaCachedTrack {
        std::string title;
        std::string url;
        std::string serverName;
    };
    std::string                  m_mediaSearchQuery;
    std::vector<MediaSearchHit>  m_mediaSearchHits;
    uint16_t                     m_mediaSearchPageStart = 0;
    std::vector<DlnaCachedTrack> m_dlnaCache;

    // Native SD Media Player state (strictly rooted at /Media, max 1 subfolder)
    std::string             m_mediaDir       = "/Media";
    std::string             m_curMediaName;
    std::string             m_curMediaPath;
    int32_t                 m_curMediaIdx    = -1;
    uint16_t                m_mediaPageStart = 0;
    std::vector<MediaEntry> m_mediaEntries;

    // Native Radio UI Weather return page
    bool                  m_bootDrawn      = false;
    volatile bool         m_bootSpinActive = false;
    volatile TaskHandle_t m_bootSpinTask   = nullptr;
    uint8_t               m_bootSpinStep   = 0;
    Page m_returnPage = PAGE_HOME;

    // Native Radio UI Wi-Fi Scanner & Keyboard state
    struct WifiNet {
        std::string ssid;
        int32_t     rssi;
        bool        open;
        bool        saved;
    };
    std::vector<WifiNet> m_wifiNets;
    uint16_t             m_wifiPageStart = 0;
    bool                 m_wifiPwdMode   = false;
    uint8_t              m_wifiKbdMode   = 0; // 0=lower, 1=UPPER, 2=123/sym
    std::string          m_wifiSelSsid;
    std::string          m_wifiPwd;

    // Native Radio UI DLNA LAN Browser state
    struct DlnaCrumb {
        std::string objId;
        std::string title;
    };
    int8_t                 m_dlnaSrvIdx    = -1;
    uint16_t               m_dlnaPageStart = 0;
    bool                   m_dlnaLoading     = false;
    bool                   m_dlnaPlaying     = false;
    uint32_t               m_dlnaScanUntilMs = 0;
    std::vector<DlnaCrumb> m_dlnaStack;

    static bool inRect(int16_t px, int16_t py, int16_t x, int16_t y, int16_t w, int16_t h) {
        return (px >= x && px <= x + w && py >= y && py <= y + h);
    }

    static bool inCircle(int16_t px, int16_t py, int16_t cx, int16_t cy, int16_t r) {
        int32_t dx = px - cx;
        int32_t dy = py - cy;
        return (dx * dx + dy * dy) <= ((int32_t)r * (int32_t)r);
    }

    static bool isAudioFileCI(const std::string& name) {
        size_t dot = name.find_last_of('.');
        if (dot == std::string::npos) return false;
        std::string ext = name.substr(dot);
        for (char& c : ext) c = (char)tolower((unsigned char)c);
        return (ext == ".mp3" || ext == ".aac" || ext == ".m4a" || ext == ".wav" ||
                ext == ".flac" || ext == ".opus" || ext == ".ogg");
    }

    static void stripAnsi(const ps_ptr<char>& in, ps_ptr<char>& out) {
        out.assign("");
        if (!in.valid()) return;
        const char* p = in.c_get();
        while (*p) {
            if (*p == '\x1b' && p[1] == '[') {
                p += 2;
                while (*p && *p != 'm') p++;
                if (*p == 'm') p++;
                continue;
            }
            char b[2] = {*p++, '\0'};
            out.append(b);
        }
        out.trim();
    }

    static ps_ptr<char> toUpperCopy(const ps_ptr<char>& in) {
        ps_ptr<char> out = in;
        if (out.valid()) {
            for (char* p = out.get(); *p; ++p) *p = (char)toupper((unsigned char)*p);
        }
        return out;
    }

    static ps_ptr<char> displayGroupUpper(const ps_ptr<char>& in) {
        ps_ptr<char> out = toUpperCopy(in);
        if (out.valid() && out.equals("AIR")) {
            out.assign("AKASHVANI");
        }
        return out;
    }

    static uint16_t measureTextWidth(const char* s) {
        uint32_t acc = 0;
        for (size_t i = 0; s && s[i]; i++) {
            uint8_t b = (uint8_t)s[i];
            if ((b & 0xC0) == 0x80) continue; // Skip UTF-8 continuation bytes (e.g. °)
            uint16_t gw = getTFT().getTotalGlyphWidth(b);
            acc += (gw > 0) ? gw : 10;
        }
        return (acc > 65535) ? 65535 : (uint16_t)acc;
    }

    static size_t fitWidthChars(const char* s, uint16_t maxPx) {
        uint32_t acc = 0;
        size_t   cnt = 0;
        while (s && s[cnt]) {
            uint8_t b = (uint8_t)s[cnt];
            if ((b & 0xC0) == 0x80) { cnt++; continue; }
            uint16_t gw = getTFT().getTotalGlyphWidth(b);
            if (gw == 0) gw = 10;
            if (acc + gw > maxPx) break;
            acc += gw;
            cnt++;
        }
        return cnt;
    }

    static ps_ptr<char> sanitizeDisplayText(const char* in, const char* fallback = nullptr) {
        ps_ptr<char> out;
        if (!in || !in[0]) { out.assign(fallback ? fallback : ""); return out; }
        std::string buf;
        buf.reserve(strlen(in) + 4);
        bool hasReadable = false;
        bool lastWasSpace = true;
        const unsigned char* p = reinterpret_cast<const unsigned char*>(in);
        while (*p) {
            unsigned char c = *p;
            if (c < 0x80) {
                if (c >= 0x20 && c <= 0x7E) {
                    if (c == ' ') {
                        if (!lastWasSpace) { buf.push_back(' '); lastWasSpace = true; }
                    } else {
                        buf.push_back((char)c);
                        lastWasSpace = false;
                        if ((c >= '0' && c <= '9') || (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z')) hasReadable = true;
                    }
                }
                p++;
            } else if ((c & 0xE0) == 0xC0 && p[1]) {
                uint32_t cp = ((uint32_t)(c & 0x1F) << 6) | (uint32_t)(p[1] & 0x3F);
                if (cp >= 0x00A0 && cp <= 0x04FF) {
                    if (cp == 0x00B7) {
                        if (!lastWasSpace) { buf.push_back(' '); lastWasSpace = true; }
                    } else {
                        buf.push_back((char)p[0]);
                        buf.push_back((char)p[1]);
                        lastWasSpace = false;
                        if (cp >= 0x00C0) hasReadable = true;
                    }
                } else if (!lastWasSpace) {
                    buf.push_back(' '); lastWasSpace = true;
                }
                p += 2;
            } else if ((c & 0xF0) == 0xE0 && p[1] && p[2]) {
                uint32_t cp = ((uint32_t)(c & 0x0F) << 12) | ((uint32_t)(p[1] & 0x3F) << 6) | (uint32_t)(p[2] & 0x3F);
                if (cp == 0x2013 || cp == 0x2014) {
                    buf.push_back('-'); lastWasSpace = false;
                } else if (cp >= 0xFF10 && cp <= 0xFF19) {
                    buf.push_back((char)('0' + (cp - 0xFF10))); lastWasSpace = false; hasReadable = true;
                } else if (cp >= 0xFF21 && cp <= 0xFF3A) {
                    buf.push_back((char)('A' + (cp - 0xFF21))); lastWasSpace = false; hasReadable = true;
                } else if (cp >= 0xFF41 && cp <= 0xFF5A) {
                    buf.push_back((char)('a' + (cp - 0xFF41))); lastWasSpace = false; hasReadable = true;
                } else if (!lastWasSpace) {
                    buf.push_back(' '); lastWasSpace = true;
                }
                p += 3;
            } else if ((c & 0xF8) == 0xF0 && p[1] && p[2] && p[3]) {
                if (!lastWasSpace) { buf.push_back(' '); lastWasSpace = true; }
                p += 4;
            } else {
                p++;
            }
        }
        while (!buf.empty() && buf.back() == ' ') buf.pop_back();
        if (!hasReadable) { out.assign(fallback ? fallback : ""); return out; }
        size_t pos;
        while ((pos = buf.find("()")) != std::string::npos) buf.erase(pos, 2);
        while ((pos = buf.find("( )")) != std::string::npos) buf.erase(pos, 3);
        while ((pos = buf.find("[]")) != std::string::npos) buf.erase(pos, 2);
        while ((pos = buf.find("[ ]")) != std::string::npos) buf.erase(pos, 3);
        while (!buf.empty() && (buf.back() == ' ' || buf.back() == '-' || buf.back() == '|' || buf.back() == ':')) buf.pop_back();
        size_t lead = 0;
        while (lead < buf.size() && (buf[lead] == ' ' || buf[lead] == '-' || buf[lead] == '|' || buf[lead] == ':')) lead++;
        if (lead > 0) buf.erase(0, lead);
        out.assign(buf.empty() ? (fallback ? fallback : "") : buf.c_str());
        return out;
    }

    static ps_ptr<char> clipText(const char* s, uint16_t maxPx) {
        ps_ptr<char> out;
        if (!s || !s[0]) { out.assign(""); return out; }
        size_t fullLen = strlen(s);
        size_t fit     = fitWidthChars(s, maxPx);
        if (fit >= fullLen) {
            out.assign(s);
        } else if (fit > 2) {
            out.assign(s, fit - 2);
            out.append("..");
        } else {
            out.assign(s, fit > 0 ? fit : 1);
        }
        return out;
    }

    static uint16_t spLedColor(uint8_t row, bool lit) {
        if (!lit) return 0x1083; // Deep slate-matrix unlit cell
        static constexpr uint16_t kSpGrad[NUM_SEGS] = {
            0x037F, 0x045F, 0x053F, 0x063F, 0x071F, 0x07DF,         // Electric blue -> luminous cyan
            0x17DF, 0x273F, 0x3E7F, 0x55BF, 0x6CFF, 0x843F,         // Aqua-cyan -> sky indigo
            0x9B7F, 0xB2BF, 0xC9FF, 0xDA5E, 0xE21C, 0xEA19,         // Violet -> vibrant magenta
            0xF254, 0xFA8F, 0xFB4A, 0xFC06, 0xFCC2,                 // Coral -> warm orange
            0xFD80, 0xFE40, 0xFF24                                  // Amber -> radiant gold peak
        };
        return kSpGrad[(row < NUM_SEGS) ? row : (NUM_SEGS - 1)];
    }

    static uint16_t ledColor(uint8_t row, bool lit) {
        if (!lit) return 0x1083; // Deep slate-matrix unlit cell
        static constexpr uint16_t kVuGrad[NUM_SEGS] = {
            0x073A, 0x075B, 0x077D, 0x079E, 0x0FBF, 0x1F5F, 0x2EBF, // Luminous cyan -> azure (-30 to -14 dB)
            0x3E1F, 0x4D5F, 0x649F, 0x7BDF, 0x933F, 0xAA9E, 0xCA9B, // Sky blue -> electric violet (-12 to -6 dB)
            0xE2F6, 0xF3D0, 0xFCAA, 0xFD65, 0xFDE2, 0xFD40,         // Rose -> amber -> gold (0 dB)
            0xFC60, 0xFB60, 0xFA41, 0xF942, 0xF0C3, 0xE083          // Vivid orange -> peak crimson (+3 dB)
        };
        return kVuGrad[(row < NUM_SEGS) ? row : (NUM_SEGS - 1)];
    }

    uint8_t calcBufPercent() {
        uint32_t sz = audio.getInBufferSize();
        if (sz == 0) return 0;
        uint32_t filled = audio.inBufferFilled();
        uint32_t pct    = (filled * 100UL) / sz;
        return (pct > 100) ? 100 : (uint8_t)pct;
    }

    void refreshTotalStationsCache() {
        uint32_t sum  = 0;
        uint16_t gCnt = staMgnt.getGroupCount();
        for (uint16_t i = 0; i < gCnt; i++) sum += staMgnt.getGroupStationCount(i);
        m_totalStaCache = sum;
    }

    // =========================================================================
    // PERSISTENT SAVED FAVOURITES MANAGER (/favourites.json — Atomic SD Save)
    // =========================================================================
    void loadFavourites() {
        m_favsLoaded = true;
        m_favs.clear();
        if (!SD_MMC.exists(kFavPath)) return;
        File f = SD_MMC.open(kFavPath, "r");
        if (!f) return;

        size_t sz = f.size();
        if (sz < 4 || sz > 65536) { f.close(); return; }
        std::string raw(sz, '\0');
        f.readBytes(&raw[0], sz);
        f.close();

        int         depth = 0;
        bool        inStr = false, esc = false;
        int         field = -1;
        FavStation  cur;
        std::string strBuf, numBuf;
        bool        inNum = false;

        for (size_t i = 0; i < raw.size(); i++) {
            char c = raw[i];
            if (inStr) {
                if (esc) { strBuf.push_back(c); esc = false; }
                else if (c == '\\') { esc = true; }
                else if (c == '"') {
                    inStr = false;
                    if (depth == 2) {
                        if      (field == 0) cur.filePath    = strBuf;
                        else if (field == 1) cur.groupName   = strBuf;
                        else if (field == 3) cur.stationName = strBuf;
                        else if (field == 4) cur.url         = strBuf;
                    }
                } else {
                    strBuf.push_back(c);
                }
            } else {
                if (c == '"') {
                    if (inNum && depth == 2 && field == 2) {
                        cur.staNr = (uint16_t)strtoul(numBuf.c_str(), nullptr, 10);
                        inNum = false;
                    }
                    inStr = true;
                    esc   = false;
                    strBuf.clear();
                    if (depth == 2) field++;
                } else if (c == '[') {
                    depth++;
                    if (depth == 2) {
                        cur   = FavStation{};
                        field = -1;
                        inNum = false;
                        numBuf.clear();
                    }
                } else if (c == ']') {
                    if (depth == 2) {
                        if (inNum && field == 2) {
                            cur.staNr = (uint16_t)strtoul(numBuf.c_str(), nullptr, 10);
                            inNum = false;
                        }
                        if (!cur.stationName.empty() && !cur.url.empty()) {
                            m_favs.push_back(cur);
                        }
                    }
                    if (depth > 0) depth--;
                } else if (depth == 2 && isdigit((unsigned char)c)) {
                    if (!inNum) {
                        field++;
                        inNum = true;
                        numBuf.clear();
                    }
                    numBuf.push_back(c);
                } else if (inNum && (c == ',' || c == ' ' || c == '\t' || c == '\r' || c == '\n')) {
                    if (depth == 2 && field == 2) {
                        cur.staNr = (uint16_t)strtoul(numBuf.c_str(), nullptr, 10);
                    }
                    inNum = false;
                }
            }
        }
    }

    void saveFavourites() {
        auto writeEsc = [](File& f, const std::string& s) {
            for (char c : s) {
                if (c == '"' || c == '\\') f.write('\\');
                if ((unsigned char)c >= 0x20) f.write((uint8_t)c);
            }
        };
        const char* tmpPath = "/favourites.json.tmp";
        File f = SD_MMC.open(tmpPath, "w", true);
        if (!f) return;
        f.print("[\n");
        for (size_t i = 0; i < m_favs.size(); i++) {
            if (i > 0) f.print(",\n");
            f.print("  [\""); writeEsc(f, m_favs[i].filePath);
            f.print("\", \""); writeEsc(f, m_favs[i].groupName);
            f.printf("\", %u, \"", (unsigned)m_favs[i].staNr);
            writeEsc(f, m_favs[i].stationName);
            f.print("\", \""); writeEsc(f, m_favs[i].url);
            f.print("\"]");
        }
        f.print("\n]\n");
        f.flush();
        f.close();
        if (SD_MMC.exists(kFavPath)) SD_MMC.remove(kFavPath);
        SD_MMC.rename(tmpPath, kFavPath);
    }

    int32_t findFavIndex(const char* filePath, const char* staName, const char* url) {
        if (!m_favsLoaded) loadFavourites();
        for (size_t i = 0; i < m_favs.size(); i++) {
            if (url && url[0] && m_favs[i].url == url) return (int32_t)i;
            if (filePath && filePath[0] && staName && staName[0] &&
                m_favs[i].filePath == filePath && strcasecmp(m_favs[i].stationName.c_str(), staName) == 0) {
                return (int32_t)i;
            }
        }
        return -1;
    }

    bool isCurrentStationFav() {
        if (m_mediaMode) return false;
        ps_ptr<char> nm = getStationName();
        const char*  fp = s_stationFile.valid() ? s_stationFile.c_get() : "";
        const char*  u  = s_stationURL.valid()  ? s_stationURL.c_get()  : "";
        return findFavIndex(fp, nm.valid() ? nm.c_get() : "", u) >= 0;
    }

    void toggleCurrentStationFav() {
        if (m_mediaMode) return;
        if (!m_favsLoaded) loadFavourites();
        ps_ptr<char> nm = getStationName();
        const char*  fp = s_stationFile.valid() ? s_stationFile.c_get() : "";
        const char*  u  = s_stationURL.valid()  ? s_stationURL.c_get()  : "";
        if (!nm.valid() || nm.strlen() == 0 || !u[0]) return;

        int32_t idx = findFavIndex(fp, nm.c_get(), u);
        if (idx >= 0) {
            m_favs.erase(m_favs.begin() + idx);
        } else {
            FavStation fs;
            fs.filePath    = fp;
            int16_t actG   = staMgnt.getActiveGroupIndex();
            ps_ptr<char> g = (actG >= 0) ? displayGroupUpper(staMgnt.getGroupName((uint16_t)actG)) : ps_ptr<char>("RADIO");
            fs.groupName   = g.valid() ? g.c_get() : "RADIO";
            fs.stationName = nm.c_get();
            fs.url         = u;
            fs.staNr       = s_cur_station;
            m_favs.push_back(std::move(fs));
        }
        saveFavourites();
    }

    void playFavourite(size_t idx) {
        if (idx >= m_favs.size()) return;
        const FavStation fav = m_favs[idx];
        ps_ptr<char> fp(fav.filePath.c_str());
        if (!fav.filePath.empty() && staMgnt.loadStationFile(fp)) {
            s_stationFile    = staMgnt.getActiveFilePath();
            uint16_t total   = staMgnt.getSumStations();
            uint16_t matchNr = 0;
            if (fav.staNr >= 1 && fav.staNr <= total &&
                staMgnt.getStationUrl(fav.staNr).equals(fav.url.c_str())) {
                matchNr = fav.staNr;
            } else {
                for (uint16_t n = 1; n <= total; n++) {
                    if (staMgnt.getStationUrl(n).equals(fav.url.c_str()) ||
                        staMgnt.getStationName(n).equals(fav.stationName.c_str())) {
                        matchNr = n;
                        break;
                    }
                }
            }
            if (matchNr >= 1) {
                if (m_favs[idx].staNr != matchNr) {
                    m_favs[idx].staNr = matchNr;
                    saveFavourites();
                }
                queueFastStationTune("", matchNr,
                    fav.stationName.c_str());
                return;
            }
        }
        // Fallback: play saved direct URL even if list changed after sync
        m_mediaMode  = false;
        m_userPaused = false;
        ps_ptr<char> u(fav.url.c_str());
        ps_ptr<char> empty("");
        setStation(u, empty);
        s_stationName_air = fav.stationName.c_str();
        showHome();
    }
// ==================== END OF PART 1 OF 6 ====================
// ==================== PART 2 OF 6 ====================
    // =========================================================================
    // CRISP RADIO UI VECTOR ICON DRAWERS
    // =========================================================================
    void drawIconHome(int16_t cx, int16_t cy, uint16_t col, uint16_t bg) {
        getTFT().fillTriangle(cx, cy - 27, cx - 31, cy - 1, cx + 31, cy - 1, col);
        getTFT().fillRect(cx - 23, cy - 1, 46, 28, col);
        getTFT().fillRect(cx - 8, cy + 9, 16, 18, bg);
    }

    void drawIconList(int16_t cx, int16_t cy, uint16_t col) {
        for (int i = -1; i <= 1; i++) {
            int16_t y = cy + i * 20;
            getTFT().fillCircle(cx - 27, y, 7, col);
            getTFT().fillRoundRect(cx - 14, y - 6, 48, 12, 4, col);
        }
    }

    void drawIconSearch(int16_t cx, int16_t cy, uint16_t col, uint16_t bg) {
        getTFT().fillCircle(cx - 7, cy - 6, 21, col);
        getTFT().fillCircle(cx - 7, cy - 6, 14, bg);
        for (int8_t d = -3; d <= 3; d++) {
            getTFT().drawLine(cx + 8 + d, cy + 9, cx + 24 + d, cy + 25, col);
            getTFT().drawLine(cx + 8, cy + 9 + d, cx + 24, cy + 25 + d, col);
        }
    }

    void drawIconRadio(int16_t cx, int16_t cy, uint16_t col, uint16_t bg) {
        for (int8_t d = -2; d <= 2; d++) {
            getTFT().drawLine(cx - 18 + d, cy - 10, cx + 24 + d, cy - 27, col);
        }
        getTFT().fillRoundRect(cx - 32, cy - 11, 64, 38, 8, col);
        getTFT().fillCircle(cx - 13, cy + 8, 11, bg);
        getTFT().fillRoundRect(cx + 5, cy - 2, 20, 6, 2, bg);
        getTFT().fillRoundRect(cx + 5, cy + 10, 20, 6, 2, bg);
    }

    void drawIconNote(int16_t cx, int16_t cy, uint16_t col) {
        getTFT().fillCircle(cx - 18, cy + 16, 11, col);
        getTFT().fillCircle(cx + 17, cy + 12, 11, col);
        getTFT().fillRect(cx - 15, cy - 23, 8, 39, col);
        getTFT().fillRect(cx + 20, cy - 27, 8, 39, col);
        getTFT().fillRoundRect(cx - 15, cy - 27, 43, 10, 3, col);
    }

    void drawIconSpeaker(int16_t cx, int16_t cy, uint16_t col, bool muted) {
        getTFT().fillRect(cx - 32, cy - 11, 14, 22, col);
        getTFT().fillTriangle(cx - 18, cy - 11, cx + 3, cy - 27, cx + 3, cy + 27, col);
        getTFT().fillTriangle(cx - 18, cy + 11, cx - 18, cy - 11, cx + 3, cy + 27, col);
        if (muted) {
            for (int8_t d = -2; d <= 2; d++) {
                getTFT().drawLine(cx + 12 + d, cy - 14, cx + 30 + d, cy + 14, C_RED_HI);
                getTFT().drawLine(cx + 30 + d, cy - 14, cx + 12 + d, cy + 14, C_RED_HI);
                getTFT().drawLine(cx + 12, cy - 14 + d, cx + 30, cy + 14 + d, C_RED_HI);
                getTFT().drawLine(cx + 30, cy - 14 + d, cx + 12, cy + 14 + d, C_RED_HI);
            }
        } else {
            for (int8_t d = 0; d < 4; d++) {
                getTFT().drawLine(cx + 10 + d, cy - 10, cx + 16 + d, cy - 4, col);
                getTFT().drawLine(cx + 16 + d, cy - 4,  cx + 16 + d, cy + 4, col);
                getTFT().drawLine(cx + 16 + d, cy + 4,  cx + 10 + d, cy + 10, col);
                getTFT().drawLine(cx + 19 + d, cy - 20, cx + 28 + d, cy - 10, col);
                getTFT().drawLine(cx + 28 + d, cy - 10, cx + 28 + d, cy + 10, col);
                getTFT().drawLine(cx + 28 + d, cy + 10, cx + 19 + d, cy + 20, col);
            }
        }
    }

    void drawIconGear(int16_t cx, int16_t cy, uint16_t col, uint16_t bg, uint16_t toolCol) {
        // 1. Machined 8-tooth scalloped gear ring (outer r=28, valleys r=22, bore r=17; stays inside y=411..479)
        getTFT().fillCircle(cx, cy, 28, col);
        static constexpr int8_t kNx[8] = {  0,  20,  28,  20,   0, -20, -28, -20 };
        static constexpr int8_t kNy[8] = {-28, -20,   0,  20,  28,  20,   0, -20 };
        for (uint8_t i = 0; i < 8; i++) {
            getTFT().fillCircle(cx + kNx[i], cy + kNy[i], 6, bg);
        }
        getTFT().fillCircle(cx, cy, 17, bg);   

        // 2. Crossed open-jaw wrench (top-left -> bottom-right)
        for (int8_t d = -1; d <= 1; d++) {
            getTFT().drawLine(cx - 6 + d, cy - 6, cx + 6 + d, cy + 6, toolCol);
            getTFT().drawLine(cx - 6, cy - 6 + d, cx + 6, cy + 6 + d, toolCol);
        }
        getTFT().fillCircle(cx - 9, cy - 9, 5, toolCol);
        getTFT().fillCircle(cx - 11, cy - 11, 2, bg);
        getTFT().fillCircle(cx + 9, cy + 9, 5, toolCol);
        getTFT().fillCircle(cx + 11, cy + 11, 2, bg);

        // 3. Clean knockout at center + screwdriver (bottom-left handle -> top-right tip)
        for (int8_t d = -2; d <= 2; d++) {
            getTFT().drawLine(cx - 5 + d, cy + 5, cx + 5 + d, cy - 5, bg);
        }
        for (int8_t t = 0; t <= 6; t++) {
            getTFT().fillCircle(cx - 10 + t, cy + 10 - t, 3, toolCol);
        }
        getTFT().drawLine(cx - 3, cy + 3, cx + 8, cy - 8, toolCol);
        getTFT().drawLine(cx - 2, cy + 3, cx + 8, cy - 7, toolCol);
        getTFT().drawLine(cx - 3, cy + 2, cx + 7, cy - 8, toolCol);
        getTFT().fillCircle(cx + 10, cy - 10, 2, toolCol);
    }

    void drawIconBluetooth(int16_t cx, int16_t cy, uint16_t col, int16_t h) {
        int16_t w = h / 2;
        getTFT().drawLine(cx, cy - h, cx, cy + h, col);
        getTFT().drawLine(cx + 1, cy - h, cx + 1, cy + h, col);
        getTFT().drawLine(cx, cy - h, cx + w, cy - h / 2, col);
        getTFT().drawLine(cx + 1, cy - h, cx + w + 1, cy - h / 2, col);
        getTFT().drawLine(cx + w, cy - h / 2, cx - w, cy + h / 2, col);
        getTFT().drawLine(cx + w + 1, cy - h / 2, cx - w + 1, cy + h / 2, col);
        getTFT().drawLine(cx, cy + h, cx + w, cy + h / 2, col);
        getTFT().drawLine(cx + 1, cy + h, cx + w + 1, cy + h / 2, col);
        getTFT().drawLine(cx + w, cy + h / 2, cx - w, cy - h / 2, col);
        getTFT().drawLine(cx + w + 1, cy + h / 2, cx - w + 1, cy - h / 2, col);
    }

    void drawIconWifi(int16_t cx, int16_t cy, uint16_t col, uint16_t dimCol = 0x2987, uint8_t litArcs = 3, bool large = false) {
        static constexpr int16_t kDx[13] = {-181, -156, -128, -98, -66, -33, 0, 33, 66, 98, 128, 156, 181};
        static constexpr int16_t kDy[13] = {-181, -203, -222, -237, -247, -254, -256, -254, -247, -237, -222, -203, -181};

        int16_t dotY = large ? (int16_t)(cy + 14) : (int16_t)(cy + 7);
        int16_t dotR = large ? 4 : 2;
        int16_t penR = large ? 2 : 1;
        const int16_t radii[3] = {
            (int16_t)(large ? 10 : 6),
            (int16_t)(large ? 18 : 11),
            (int16_t)(large ? 26 : 16)
        };

        getTFT().fillCircle(cx, dotY, dotR, (litArcs > 0) ? col : dimCol);
        for (uint8_t a = 0; a < 3; a++) {
            uint16_t c = (a < litArcs) ? col : dimCol;
            int16_t  r = radii[a];
            for (uint8_t k = 0; k < 13; k++) {
                int16_t px = (int16_t)(cx + ((r * kDx[k]) >> 8));
                int16_t py = (int16_t)(dotY + ((r * kDy[k]) >> 8));
                getTFT().fillCircle(px, py, penR, c);
            }
        }
    }

    void drawIconEq(int16_t cx, int16_t cy, uint16_t col, uint16_t trackCol = 0xB596) {
        const int16_t offs[3] = {-13, 0, 13};
        const int16_t knY[3]  = {(int16_t)(cy - 6), (int16_t)(cy + 7), (int16_t)(cy - 8)};
        for (int i = 0; i < 3; i++) {
            getTFT().fillRect(cx + offs[i] - 2, cy - 16, 4, 32, trackCol);
            getTFT().fillCircle(cx + offs[i], knY[i], 6, col);
        }
    }

    void drawIconSun(int16_t cx, int16_t cy, uint16_t col) {
        getTFT().fillCircle(cx, cy, 8, col);
        getTFT().fillRect(cx - 1, cy - 18, 3, 6, col);
        getTFT().fillRect(cx - 1, cy + 12, 3, 6, col);
        getTFT().fillRect(cx - 18, cy - 1, 6, 3, col);
        getTFT().fillRect(cx + 12, cy - 1, 6, 3, col);
        for (int8_t d = 0; d < 2; d++) {
            getTFT().drawLine(cx - 13 + d, cy - 13, cx - 8 + d, cy - 8, col);
            getTFT().drawLine(cx + 8 + d,  cy + 8,  cx + 13 + d, cy + 13, col);
            getTFT().drawLine(cx + 13 + d, cy - 13, cx + 8 + d,  cy - 8, col);
            getTFT().drawLine(cx - 8 + d,  cy + 8,  cx - 13 + d, cy + 13, col);
        }
    }

    void drawIconFolder(int16_t cx, int16_t cy, uint16_t col, bool big = false) {
        if (big) {
            getTFT().fillRoundRect(cx - 18, cy - 13, 16, 8, 3, col);
            getTFT().fillRoundRect(cx - 18, cy - 7,  36, 22, 4, col);
        } else {
            getTFT().fillRoundRect(cx - 34, cy - 27, 30, 15, 5, col);
            getTFT().fillRoundRect(cx - 34, cy - 16, 68, 43, 7, col);
        }
    }
    void drawIconClock(int16_t cx, int16_t cy, uint16_t col, uint16_t bg) {
        getTFT().fillCircle(cx, cy, 17, col);
        getTFT().fillCircle(cx, cy, 13, bg);
        getTFT().fillRect(cx - 1, cy - 9, 3, 10, col);
        getTFT().fillRect(cx, cy - 1, 8, 3, col);
        getTFT().fillCircle(cx, cy, 3, col);
    }

    void drawIconWeather(int16_t cx, int16_t cy, uint16_t col) {
        getTFT().fillCircle(cx + 7, cy - 7, 9, C_GOLD);
        getTFT().fillCircle(cx - 6, cy + 4, 8, col);
        getTFT().fillCircle(cx + 3, cy + 2, 10, col);
        getTFT().fillCircle(cx + 12, cy + 5, 7, col);
        getTFT().fillRect(cx - 6, cy + 4, 19, 8, col);
    }

    void drawIconSync(int16_t cx, int16_t cy, uint16_t col, uint16_t bg) {
        getTFT().fillCircle(cx, cy, 16, col);
        getTFT().fillCircle(cx, cy, 11, bg);
        getTFT().fillRect(cx - 17, cy - 3, 34, 6, bg);
        getTFT().fillTriangle(cx + 9, cy - 14, cx + 18, cy - 5, cx + 7, cy - 4, col);
        getTFT().fillTriangle(cx - 9, cy + 14, cx - 18, cy + 5, cx - 7, cy + 4, col);
    }

    // Standalone rotating two-arrow circular sync icon (for Top Status Bar after Wi-Fi)
    void drawIconSyncArrows(int16_t cx, int16_t cy, int16_t r, uint16_t col, uint8_t phase) {
        constexpr float kDeg2Rad = 0.0174532925f;
        int16_t baseDeg = (int16_t)((phase % 6) * 30);

        for (uint8_t arc = 0; arc < 2; arc++) {
            int16_t a0 = baseDeg + arc * 180 + 18;
            int16_t a1 = baseDeg + arc * 180 + 146;
            int16_t px = 0, py = 0;
            for (int16_t deg = a0; deg <= a1; deg += 12) {
                float   rad = (float)deg * kDeg2Rad;
                int16_t nx  = cx + (int16_t)roundf((float)r * cosf(rad));
                int16_t ny  = cy + (int16_t)roundf((float)r * sinf(rad));
                if (deg > a0) {
                    getTFT().drawLine(px, py, nx, ny, col);
                    getTFT().drawLine(px + 1, py, nx + 1, ny, col);
                    getTFT().drawLine(px, py + 1, nx, ny + 1, col);
                }
                px = nx;
                py = ny;
            }
            float   tipRad  = (float)(a1 + 8) * kDeg2Rad;
            float   backRad = (float)(a1 - 30) * kDeg2Rad;
            int16_t tx  = cx + (int16_t)roundf((float)r * cosf(tipRad));
            int16_t ty  = cy + (int16_t)roundf((float)r * sinf(tipRad));
            int16_t b1x = cx + (int16_t)roundf((float)(r + 4) * cosf(backRad));
            int16_t b1y = cy + (int16_t)roundf((float)(r + 4) * sinf(backRad));
            int16_t b2x = cx + (int16_t)roundf((float)(r - 4) * cosf(backRad));
            int16_t b2y = cy + (int16_t)roundf((float)(r - 4) * sinf(backRad));
            getTFT().fillTriangle(tx, ty, b1x, b1y, b2x, b2y, col);
        }
    }

    // Large transparent Cloud + contrasting rotating circular arrows (for Radio Browser Sync card)
    void drawIconCloudSync(int16_t cx, int16_t cy, uint16_t cloudCol, uint16_t arrowCol, uint16_t bg, uint8_t phase) {
        // Outer cloud silhouette (~84x54 px)
        getTFT().fillCircle(cx - 24, cy + 7,  16, cloudCol);
        getTFT().fillCircle(cx - 8,  cy - 8,  19, cloudCol);
        getTFT().fillCircle(cx + 13, cy - 4,  16, cloudCol);
        getTFT().fillCircle(cx + 26, cy + 9,  14, cloudCol);
        getTFT().fillRoundRect(cx - 28, cy + 3, 58, 20, 8, cloudCol);

        // Carve hollow interior so background stays transparent
        getTFT().fillCircle(cx - 24, cy + 7,  12, bg);
        getTFT().fillCircle(cx - 8,  cy - 8,  15, bg);
        getTFT().fillCircle(cx + 13, cy - 4,  12, bg);
        getTFT().fillCircle(cx + 26, cy + 9,  10, bg);
        getTFT().fillRoundRect(cx - 24, cy + 5, 50, 14, 6, bg);

        // Bold contrasting rotating round arrows inside the cloud
        drawIconSyncArrows(cx, cy + 4, 10, arrowCol, phase);
    }
    void drawIconStar(int16_t cx, int16_t cy, int16_t r, uint16_t col, uint16_t bg, bool filled) {
        static constexpr int16_t kOx[5] = {0,  243,  150, -150, -243};
        static constexpr int16_t kOy[5] = {-256, -79, 207, 207, -79};
        static constexpr int16_t kIx[5] = {60,  97,   0,  -97, -60};
        static constexpr int16_t kIy[5] = {-83, 32, 102,  32, -83};
        int16_t ox[5], oy[5], ix[5], iy[5];
        for (int i = 0; i < 5; i++) {
            ox[i] = cx + (int16_t)((r * kOx[i]) >> 8);
            oy[i] = cy + (int16_t)((r * kOy[i]) >> 8);
            ix[i] = cx + (int16_t)((r * kIx[i]) >> 8);
            iy[i] = cy + (int16_t)((r * kIy[i]) >> 8);
        }
        if (filled) {
            for (int i = 0; i < 5; i++) {
                int prev = (i + 4) % 5;
                getTFT().fillTriangle(cx, cy, ox[i], oy[i], ix[i], iy[i], col);
                getTFT().fillTriangle(cx, cy, ox[i], oy[i], ix[prev], iy[prev], col);
            }
        } else {
            for (int i = 0; i < 5; i++) {
                int next = (i + 1) % 5;
                getTFT().drawLine(ox[i], oy[i], ix[i], iy[i], col);
                getTFT().drawLine(ix[i], iy[i], ox[next], oy[next], col);
                getTFT().drawLine(ox[i] + 1, oy[i], ix[i] + 1, iy[i], col);
                getTFT().drawLine(ix[i] + 1, iy[i], ox[next] + 1, oy[next], col);
            }
            (void)bg;
        }
    }

    // Borderless Native Vector "Web Radio" Emblem (Scaled cleanly to 144x144 on C_CARD)
    void drawUnknownStationEmblemLocked(int16_t lx, int16_t ly, int16_t ls) {
        int16_t cx  = lx + ls / 2;
        int16_t gcy = ly + 50;

        // Broadcast waves left & right of globe
        static constexpr int16_t kWx[9] = {209, 232, 247, 254, 256, 254, 247, 232, 209};
        static constexpr int16_t kWy[9] = {-147, -108, -66, -22, 0, 22, 66, 108, 147};
        const int16_t  wRad[2] = {42, 54};
        const uint16_t wCol[2] = {C_BLUE, C_CYAN};
        for (int w = 0; w < 2; w++) {
            for (int k = 0; k < 9; k++) {
                int16_t dx = (int16_t)((wRad[w] * kWx[k]) >> 8);
                int16_t dy = (int16_t)((wRad[w] * kWy[k]) >> 8);
                getTFT().fillCircle(cx - dx, gcy + dy, 2, wCol[w]);
                getTFT().fillCircle(cx + dx, gcy + dy, 2, wCol[w]);
            }
        }

        // Globe core
        getTFT().fillCircle(cx, gcy, 30, C_CYAN);
        getTFT().fillCircle(cx, gcy, 27, C_BLUE_DK);
        getTFT().fillRect(cx - 27, gcy - 1, 54, 2, C_BLUE);
        getTFT().fillRect(cx - 22, gcy - 13, 44, 2, C_BLUE);
        getTFT().fillRect(cx - 22, gcy + 12, 44, 2, C_BLUE);
        getTFT().fillRect(cx - 1, gcy - 27, 2, 54, C_BLUE);
        for (int16_t dy = -24; dy <= 24; dy += 2) {
            int32_t rem = 27 * 27 - dy * dy;
            if (rem > 0) {
                int16_t ox = (int16_t)((sqrtf((float)rem) * 0.52f) + 0.5f);
                getTFT().fillCircle(cx - ox, gcy + dy, 1, C_CYAN);
                getTFT().fillCircle(cx + ox, gcy + dy, 1, C_CYAN);
            }
        }

        // Clean 2-Line Emblem Caption
        getTFT().setFontSize(18);
        getTFT().setTextColor(C_GOLD);
        getTFT().writeText("WEB RADIO", lx, ly + 92, ls, 24, HAlign::Center, VAlign::Middle, true, false);
        getTFT().setFontSize(16);
        getTFT().setTextColor(C_CYAN);
        getTFT().writeText("ONLINE", lx, ly + 116, ls, 22, HAlign::Center, VAlign::Middle, true, false);
    }

    // =========================================================================
    // PERSISTENT TOP STATUS BAR (Calibrated Time / Date / Temp / City / Badges)
    // =========================================================================
    void drawTopBarLocked(bool force) {
        static constexpr const char* kWd[7]   = {"Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat"};
        static constexpr const char* kMon[12] = {"Jan", "Feb", "Mar", "Apr", "May", "Jun", "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"};

        if (force) {
            drawCard3D(12, 6, 776, 42, 12, C_CARD, C_BORDER);
        }

        // 1. Time (Ice-Teal C_CYAN) & Date (Warm Ivory C_DATE)
        if (force || (int8_t)s_time.minute != m_lastMin || (int8_t)s_time.day != m_lastDay) {
            m_lastMin = (int8_t)s_time.minute;
            m_lastDay = (int8_t)s_time.day;
            getTFT().fillRect(18, 9, 276, 36, C_CARD);

            ps_ptr<char> clk;
            clk.assignf("{:02}:{:02}", s_time.hour, s_time.minute);
            getTFT().setFontSize(27);
            getTFT().setTextColor(C_CYAN);
            getTFT().writeText(clk, 20, 9, 78, 36, HAlign::Left, VAlign::Middle, true, false);

            uint8_t wd = rtc.getweekday();
            ps_ptr<char> dt;
            if (s_time.year >= 2000 && s_time.month >= 1 && s_time.month <= 12) {
                dt.assignf("{}, {:02} {} {:04}", kWd[wd < 7 ? wd : 0], s_time.day, kMon[s_time.month - 1], s_time.year);
            } else {
                dt.assign("Syncing...");
            }
            getTFT().setFontSize(21);
            getTFT().setTextColor(C_DATE);
            getTFT().writeText(clipText(dt.c_get(), 190), 102, 9, 192, 36, HAlign::Left, VAlign::Middle, true, false);
        }

        // 2. Center Weather: Gold Temp + Full City Name (Tappable)
        int16_t temp10 = cls_weather.hasCurrentTemp() ? (int16_t)(cls_weather.getCurrentTemp() * 10.0f) : -9999;
        if (force || temp10 != m_lastTemp10) {
            m_lastTemp10 = temp10;
            getTFT().fillRect(296, 9, 198, 36, C_CARD);
            getTFT().fillCircle(306, 27, 6, C_GOLD);

            ps_ptr<char> tOnly;
            if (cls_weather.hasCurrentTemp()) {
                float t   = cls_weather.getCurrentTemp();
                bool  isF = (s_temperature_unit == "F");
                if (isF) t = t * 1.8f + 32.0f;
                tOnly.assignf("{:.1}°{}", t, isF ? "F" : "C");
            } else {
                tOnly.assign("--°C");
            }

            getTFT().setFontSize(21);
            uint16_t tw = measureTextWidth(tOnly.c_get());
            if (tw > 84) tw = 84;
            getTFT().setTextColor(C_GOLD);
            getTFT().writeText(tOnly, 318, 9, tw + 4, 36, HAlign::Left, VAlign::Middle, true, false);

            int16_t  cx = 318 + (int16_t)tw + 8;
            uint16_t cw = (cx < 492) ? (uint16_t)(492 - cx) : 0;
            if (cw > 20) {
                getTFT().setTextColor(C_TEXT);
                getTFT().writeText(clipText(cls_weather.getCityNameStr(), cw), cx, 9, cw, 36, HAlign::Left, VAlign::Middle, true, false);
            }
        }

        // 3. LIVE / MEDIA / PAUSED Pill
        int8_t liveState = 0;
        if (m_mediaMode) {
            liveState = audio.isRunning() ? 3 : 2;
        } else {
            liveState = m_userPaused ? 2 : ((s_f_isWebConnected && audio.isRunning()) ? 1 : 0);
        }
        if (force || liveState != m_lastLiveState) {
            m_lastLiveState = liveState;
            getTFT().fillRect(496, 10, 74, 34, C_CARD);
            uint16_t fillCol = (liveState == 1) ? C_GREEN_DK : ((liveState == 3) ? C_BLUE_DK : ((liveState == 2) ? C_AMBER_DK : C_WELL));
            uint16_t bdrCol  = (liveState == 1) ? C_GREEN    : ((liveState == 3) ? C_CYAN    : ((liveState == 2) ? C_AMBER    : C_BORDER));
            uint16_t txtCol  = (liveState == 1) ? C_GREEN    : ((liveState == 3) ? C_CYAN    : ((liveState == 2) ? C_GOLD     : C_MUTED));
            const char* lbl  = (liveState == 1) ? "LIVE"     : ((liveState == 3) ? "MEDIA"   : ((liveState == 2) ? "PAUSED"   : "RADIO"));

            getTFT().fillRoundRect(497, 13, 72, 28, 12, fillCol);
            getTFT().drawRoundRect(497, 13, 72, 28, 12, bdrCol);
            getTFT().setFontSize(16);
            getTFT().setTextColor(txtCol);
            getTFT().writeText(lbl, 497, 13, 72, 28, HAlign::Center, VAlign::Middle, true, false);
        }

        // 4. Bluetooth Status Badge
        int8_t btState = !s_bt_emitter.found ? 0 : (!s_bt_emitter.enabled ? 1 : (s_bt_emitter.connect ? 3 : 2));
        if (force || btState != m_lastBtState) {
            m_lastBtState = btState;
            uint16_t bFill = (btState == 3) ? C_CYAN_DK : ((btState == 2) ? C_BLUE_DK : C_WELL);
            uint16_t bCol  = (btState == 3) ? C_CYAN    : ((btState == 2) ? C_BLUE    : C_MUTED);
            uint16_t bBdr  = (btState >= 2) ? bCol      : C_BORDER;

            getTFT().fillRoundRect(575, 12, 56, 30, 10, bFill);
            getTFT().drawRoundRect(575, 12, 56, 30, 10, bBdr);
            drawIconBluetooth(590, 27, bCol, 8);
            getTFT().setFontSize(16);
            getTFT().setTextColor(bCol);
            getTFT().writeText("BT", 601, 12, 26, 30, HAlign::Center, VAlign::Middle, true, false);
        }

        // 5. Borderless Color-Coded Wi-Fi Status (Connected SSID or "WiFi", Sync icon removed)
        bool        wifiOk  = WiFi.isConnected();
        std::string curSsid = wifiOk ? std::string(WiFi.SSID().c_str()) : "";
        int32_t     rssi    = wifiOk ? WiFi.RSSI() : -100;
        uint8_t     arcs    = !wifiOk ? 0 : ((rssi > -60) ? 3 : ((rssi > -72) ? 2 : 1));
        bool        strong  = (wifiOk && rssi > -68);
        int8_t      wState  = !wifiOk ? 0 : (int8_t)(arcs + (strong ? 10 : 0));
        if (force || wState != m_lastWifiState || curSsid != m_lastWifiSsid) {
            m_lastWifiState = wState;
            m_lastWifiSsid  = curSsid;
            uint16_t wCol   = !wifiOk ? C_RED_HI : (strong ? C_GREEN : C_GOLD);

            getTFT().fillRect(635, 10, 150, 34, C_CARD);
            drawIconWifi(649, 27, wCol, C_BORDER, arcs, false);
            if (!wifiOk) {
                getTFT().drawLine(639, 17, 659, 35, C_RED_HI);
                getTFT().drawLine(640, 17, 660, 35, C_RED_HI);
                getTFT().drawLine(659, 17, 639, 35, C_RED_HI);
                getTFT().drawLine(660, 17, 640, 35, C_RED_HI);
            }
            const char* lbl = (wifiOk && !curSsid.empty()) ? curSsid.c_str() : "WiFi";
            getTFT().setFontSize(18);
            if (measureTextWidth(lbl) > 116) getTFT().setFontSize(16);
            getTFT().setTextColor(wCol);
            getTFT().writeText(clipText(lbl, 116), 666, 12, 118, 30, HAlign::Left, VAlign::Middle, true, false);
        }
    }
    // =========================================================================
    // PERSISTENT RADIO UI VECTOR-ICON BOTTOM NAVIGATION DOCK
    // =========================================================================
    void drawDockBadgeFrame(
        int16_t cx, int16_t cy, uint16_t discCol,
        uint16_t bdrCol = 0x4A6A, uint16_t glowCol = 0) {
        uint16_t topCol = rgb565Blend(discCol, 0xFFFF, 58);
        uint16_t botCol = rgb565Blend(discCol, 0x0000, 90);
        drawVGradRoundRect(
            cx - 48, cy - 31, 96, 60, 14, topCol, botCol);
        getTFT().drawRoundRect(cx - 47, cy - 30, 94, 58, 13,
            rgb565Blend(bdrCol, 0xFFFF, 65));
        getTFT().drawRoundRect(
            cx - 48, cy - 31, 96, 60, 14, bdrCol);
        if (glowCol != 0) {
            getTFT().fillRoundRect(
                cx - 28, cy + 24, 56, 3, 1, glowCol);
        }
    }

    void drawDockGlyphHome(int16_t cx, int16_t cy, uint16_t gCol, uint16_t discCol) {
        getTFT().fillRect(cx + 8, cy - 16, 5, 11, gCol);
        getTFT().fillTriangle(cx, cy - 19, cx - 21, cy - 2, cx + 21, cy - 2, gCol);
        getTFT().fillRoundRect(cx - 15, cy - 3, 30, 20, 3, gCol);
        getTFT().fillRoundRect(cx - 5, cy + 5, 10, 12, 2, discCol);
    }

    void drawDockGlyphFolder(int16_t cx, int16_t cy, uint16_t gCol) {
        getTFT().fillRoundRect(cx - 18, cy - 14, 17, 8, 3, gCol);
        getTFT().fillRoundRect(cx - 18, cy - 8, 36, 23, 4, gCol);
    }

    void drawDockGlyphList(int16_t cx, int16_t cy, uint16_t gCol) {
        for (int k = 0; k < 4; k++) {
            int16_t y = cy - 12 + k * 8;
            getTFT().fillCircle(cx - 16, y, 3, gCol);
            getTFT().fillRoundRect(cx - 9, y - 2, 27, 5, 2, gCol);
        }
    }

    void drawDockGlyphSearch(int16_t cx, int16_t cy, uint16_t gCol, uint16_t discCol) {
        getTFT().fillCircle(cx - 4, cy - 4, 13, gCol);
        getTFT().fillCircle(cx - 4, cy - 4, 8, discCol);
        for (int8_t d = -2; d <= 2; d++) {
            getTFT().drawLine(cx + 5 + d, cy + 5, cx + 16 + d, cy + 16, gCol);
            getTFT().drawLine(cx + 5, cy + 5 + d, cx + 16, cy + 16 + d, gCol);
        }
        getTFT().fillCircle(cx + 16, cy + 16, 3, gCol);
    }

    void drawDockGlyphRadio(int16_t cx, int16_t cy, uint16_t gCol, uint16_t discCol) {
        for (int8_t d = -1; d <= 1; d++) {
            getTFT().drawLine(cx - 8 + d, cy - 8, cx + 13 + d, cy - 18, gCol);
        }
        getTFT().fillCircle(cx + 13, cy - 18, 2, gCol);
        getTFT().fillRoundRect(cx - 20, cy - 8, 40, 26, 5, gCol);
        getTFT().fillCircle(cx - 8, cy + 5, 8, discCol);
        getTFT().fillCircle(cx - 8, cy + 5, 5, gCol);
        getTFT().fillRoundRect(cx + 3, cy - 4, 13, 6, 2, discCol);
        getTFT().fillCircle(cx + 6, cy + 10, 3, discCol);
        getTFT().fillCircle(cx + 14, cy + 10, 3, discCol);
    }

    void drawDockGlyphMusic(int16_t cx, int16_t cy, uint16_t gCol) {
        getTFT().fillCircle(cx - 10, cy + 11, 6, gCol);
        getTFT().fillCircle(cx + 10, cy + 8, 6, gCol);
        getTFT().fillRect(cx - 7, cy - 14, 4, 25, gCol);
        getTFT().fillRect(cx + 13, cy - 17, 4, 25, gCol);
        for (int8_t dy = 0; dy <= 5; dy++) {
            getTFT().drawLine(cx - 7, cy - 14 + dy, cx + 16, cy - 17 + dy, gCol);
        }
    }

    void drawDockGlyphSpeaker(int16_t cx, int16_t cy, uint16_t gCol, bool muted) {
        getTFT().fillRect(cx - 19, cy - 6, 8, 12, gCol);
        getTFT().fillTriangle(cx - 11, cy - 6, cx + 2, cy - 15, cx + 2, cy + 15, gCol);
        getTFT().fillTriangle(cx - 11, cy + 6, cx - 11, cy - 6, cx + 2, cy + 15, gCol);
        if (muted) {
            for (int8_t d = -2; d <= 2; d++) {
                getTFT().drawLine(cx + 7 + d, cy - 7, cx + 18 + d, cy + 7, gCol);
                getTFT().drawLine(cx + 18 + d, cy - 7, cx + 7 + d, cy + 7, gCol);
            }
        } else {
            getTFT().fillRoundRect(cx + 7, cy - 6, 4, 12, 2, gCol);
            getTFT().fillRoundRect(cx + 14, cy - 11, 4, 22, 2, gCol);
        }
    }

    void drawDockGlyphGear(int16_t cx, int16_t cy, uint16_t gCol, uint16_t discCol) {
        static constexpr int8_t kTx[8] = {  0,  11, 16, 11,  0, -11, -16, -11 };
        static constexpr int8_t kTy[8] = {-16, -11,  0, 11, 16,  11,   0, -11 };
        for (uint8_t k = 0; k < 8; k++) {
            getTFT().fillCircle(cx + kTx[k], cy + kTy[k], 4, gCol);
        }
        getTFT().fillCircle(cx, cy, 13, gCol);
        getTFT().fillCircle(cx, cy, 6, discCol);
    }

    void drawBottomDockLocked(bool clearBg = true) {
        bool isSettingsFamily = (
            m_page == PAGE_SETTINGS || m_page == PAGE_EQ ||
            m_page == PAGE_DISPLAY ||
            m_page == PAGE_ALARM_SLEEP ||
            m_page == PAGE_WEATHER_SAVER ||
            m_page == PAGE_SYSTEM ||
            m_page == PAGE_WIFI_SETUP ||
            m_page == PAGE_BLUETOOTH ||
            (m_page == PAGE_WEATHER_FULL &&
             m_returnPage != PAGE_HOME));

        if (clearBg) {
            getTFT().fillRect(0, 404, 800, 76, C_BG);
            getTFT().drawLine(12, 405, 788, 405, C_BORDER);
            memset(m_lastDockSig, 0xFF, sizeof(m_lastDockSig));
        }

        static constexpr uint16_t C_DOCK_IDLE  = 0x18E4;
        static constexpr uint16_t C_DOCK_BDR   = 0x4229;
        static constexpr uint16_t C_GLYPH_IDLE = 0xD6BA;

        for (uint8_t i = 0; i < 6; i++) {
            int16_t bx  = 12 + i * 130;
            int16_t icx = bx + 63;
            int16_t icy = 446;

            bool act =
                (i == 0 && (m_page == PAGE_HOME ||
                    (m_page == PAGE_WEATHER_FULL &&
                     m_returnPage == PAGE_HOME))) ||
                (i == 1 && (m_page == PAGE_STATIONS ||
                    m_page == PAGE_MEDIAS ||
                    m_page == PAGE_DLNA)) ||
                (i == 2 && m_page == PAGE_SEARCH) ||
                (i == 5 && isSettingsFamily);

            uint8_t sig = act ? 1 : 0;
            if (i == 1 || i == 3) sig |= (m_mediaMode ? 2 : 0);
            if (i == 4)           sig |= (s_f_mute ? 4 : 0);
            if (!clearBg && m_lastDockSig[i] == sig) continue;
            m_lastDockSig[i] = sig;

            uint16_t discCol = C_DOCK_IDLE;
            uint16_t bdrCol  = C_DOCK_BDR;
            uint16_t gCol    = C_GLYPH_IDLE;
            uint16_t barCol  = 0;

            if (act) {
                discCol = C_BLUE_DK;
                bdrCol  = C_CYAN;
                gCol    = (i == 0 || i == 5) ? C_CYAN : C_TEXT;
                barCol  = C_CYAN;
            }
            if (i == 3) {
                discCol = C_BLUE_DK;
                bdrCol  = C_CYAN;
                gCol    = C_CYAN;
                barCol  = C_CYAN;
            } else if (i == 4) {
                if (s_f_mute) {
                    discCol = C_RED_DK; bdrCol = C_RED_HI;
                    gCol = C_RED_HI;    barCol = C_RED_HI;
                } else {
                    discCol = C_DOCK_IDLE; bdrCol = C_DOCK_BDR;
                    gCol = C_LGREEN;
                }
            }

            drawDockBadgeFrame(icx, icy, discCol, bdrCol, barCol);
            if (i == 0) drawDockGlyphHome(icx, icy, gCol, discCol);
            else if (i == 1) {
                if (m_mediaMode) drawDockGlyphFolder(icx, icy, gCol);
                else             drawDockGlyphList(icx, icy, gCol);
            }
            else if (i == 2)
                drawDockGlyphSearch(icx, icy, gCol, discCol);
            else if (i == 3) {
                if (m_mediaMode) drawDockGlyphMusic(icx, icy, gCol);
                else drawDockGlyphRadio(icx, icy, gCol, discCol);
            }
            else if (i == 4)
                drawDockGlyphSpeaker(icx, icy, gCol, s_f_mute);
            else if (i == 5)
                drawDockGlyphGear(icx, icy, gCol, discCol);
        }
    }

    // =========================================================================
    // PAGE 1 - RADIO UI HOME / NOW PLAYING
    // =========================================================================
    void drawFavButtonLocked() {
        if (m_mediaMode) return;
        bool fav = isCurrentStationFav();
        m_lastFavDrawn = fav ? 1 : 0;
        uint16_t favBg  = fav ? C_AMBER_DK : C_CARD_HI;
        uint16_t favBdr = fav ? C_GOLD     : 0x5ACB;
        drawBtn3D(FAV_X, FAV_Y, FAV_W, FAV_H, 12, favBg, favBdr);
        drawIconStar(FAV_X + FAV_W / 2, FAV_Y + 20, 13, fav ? C_GOLD : 0xB596, favBg, fav);
        getTFT().setFontSize(16);
        getTFT().setTextColor(fav ? C_GOLD : C_TEXT);
        getTFT().writeText("FAV", FAV_X + 4, FAV_Y + 35, FAV_W - 8, 18, HAlign::Center, VAlign::Middle, true, false);
    }

    void drawRecButtonLocked(bool timerOnly = false) {
        if (m_mediaMode) return;
        bool     active  = s_f_recording;
        uint16_t fillCol = active ? C_RED    : C_CARD_HI;
        uint16_t bdrCol  = active ? C_RED_HI : C_RED;

        if (active) {
            uint32_t nowMs = millis();
            uint32_t sec   = (recorder.running && nowMs >= recorder.startMs) ? ((nowMs - recorder.startMs) / 1000UL) : 0;
            m_lastRecSec   = sec;

            ps_ptr<char> rt;
            rt.assignf("{:02}:{:02}", (unsigned)(sec / 60), (unsigned)(sec % 60));

            if (timerOnly) {
                // Offscreen FB2 scanline gradient + text blit (only fillRect/writeText, preserves red border & stop square)
                bool     off    = getTFT().setRenderTarget(2);
                uint16_t topCol = rgb565Blend(fillCol, 0xFFFF, 62);
                uint16_t botCol = rgb565Blend(fillCol, 0x0000, 95);
                int16_t  innerH = REC_H - 2;
                for (int16_t dy = 13; dy < REC_H - 15; dy++) {
                    uint8_t a = (uint8_t)((dy * 255) / std::max<int16_t>(innerH - 1, 1));
                    getTFT().fillRect(REC_X + 24, REC_Y + 1 + dy, REC_W - 28, 1, rgb565Blend(topCol, botCol, a));
                }
                getTFT().setFontSize(18);
                getTFT().setTextColor(C_TEXT);
                getTFT().writeText(rt, REC_X + 24, REC_Y, REC_W - 28, REC_H, HAlign::Center, VAlign::Middle, true, false);
                if (off) {
                    getTFT().setRenderTarget(0);
                    getTFT().copyFramebuffer(2, FB_VISIBLE, (uint16_t)(REC_X + 24), (uint16_t)(REC_Y + 14),
                                             (uint16_t)(REC_W - 28), (uint16_t)(REC_H - 28), true);
                }
                return;
            }

            // Full active button drawn directly on FB_VISIBLE so drawRoundRect border & stop square render cleanly
            drawBtn3D(REC_X, REC_Y, REC_W, REC_H, 12, fillCol, bdrCol);
            getTFT().fillRoundRect(REC_X + 10, REC_Y + 22, 12, 12, 2, C_TEXT);
            getTFT().setFontSize(18);
            getTFT().setTextColor(C_TEXT);
            getTFT().writeText(rt, REC_X + 24, REC_Y, REC_W - 28, REC_H, HAlign::Center, VAlign::Middle, true, false);
        } else {
            m_lastRecSec = 0xFFFFFFFF;
            // Full idle button drawn directly on FB_VISIBLE so red border & glossy red dot render cleanly
            drawBtn3D(REC_X, REC_Y, REC_W, REC_H, 12, fillCol, bdrCol);
            int16_t rcx = REC_X + REC_W / 2;
            int16_t rcy = REC_Y + 20;
            getTFT().fillCircle(rcx, rcy, 11, C_RED_DK);
            getTFT().drawCircle(rcx, rcy, 11, C_RED);
            getTFT().fillCircle(rcx, rcy, 7,  C_RED_HI);
            getTFT().fillCircle(rcx - 2, rcy - 2, 2, 0xFDB6);
            getTFT().setFontSize(16);
            getTFT().setTextColor(C_TEXT);
            getTFT().writeText("REC", REC_X + 4, REC_Y + 35, REC_W - 8, 18, HAlign::Center, VAlign::Middle, true, false);
        }
    }

    void drawActionBlockLocked(bool fullFrame) {
        if (fullFrame) {
            drawWell3D(ACT_X, ACT_Y, ACT_W, ACT_H, 12, C_WELL, C_BORDER);
        }
        if (m_mediaMode) {
            if (fullFrame) {
                getTFT().setFontSize(21);
                getTFT().setTextColor(C_CYAN);
                getTFT().writeText(m_dlnaPlaying ? "DLNA" : "SD", ACT_X, ACT_Y + 42, ACT_W, 30, HAlign::Center, VAlign::Middle, true, false);
                getTFT().setFontSize(16);
                getTFT().setTextColor(C_MUTED);
                getTFT().writeText(m_dlnaPlaying ? "LAN" : "MEDIA", ACT_X, ACT_Y + 76, ACT_W, 24, HAlign::Center, VAlign::Middle, true, false);
            }
        } else {
            drawFavButtonLocked();
            drawRecButtonLocked();
        }
    }

    // Spaced Broadcast Tech Bar with HD Audio Status (>= 256 kbps / FLAC = Active, else Grey)
    void drawTechPillLocked(bool fullFrame = true) {
        int16_t tx = 24, ty = 144, tw = 752, th = 26;
        if (fullFrame) {
            getTFT().fillRoundRect(tx, ty, tw, th, 8, C_WELL);
            getTFT().drawRoundRect(tx, ty, tw, th, 8, C_BORDER);
        }

        struct TechItem {
            ps_ptr<char> text;
            uint16_t     color;
        };
        std::vector<TechItem> items;

        bool     hasCodec = (s_cur_Codec > 0 && s_cur_Codec < 9);
        bool     isLossless = hasCodec && (codecname[s_cur_Codec].equals("FLAC") || codecname[s_cur_Codec].equals("WAV"));
        uint32_t effBr    = (s_icyBitRate >= 1000) ? s_icyBitRate : s_decoderBitRate;
        bool     isHd     = (effBr >= 250000) || isLossless;

        if (hasCodec) {
            items.push_back({codecname[s_cur_Codec], C_TECH_TXT});
        }
        if (m_mediaMode) {
            if (s_sampleRate >= 8000) {
                ps_ptr<char> sr;
                sr.assignf("{:.1} kHz", (float)s_sampleRate / 1000.0f);
                items.push_back({sr, C_TECH_TXT});
            }
            if (hasCodec || s_sampleRate >= 8000) {
                items.push_back({ps_ptr<char>("HD"), isHd ? C_TECH_TXT : C_MUTED});
            }
            if (s_audioFileDuration > 0) {
                ps_ptr<char> tm;
                tm.assignf("{:02}:{:02} / {:02}:{:02}",
                           (unsigned)(s_audioCurrentTime / 60), (unsigned)(s_audioCurrentTime % 60),
                           (unsigned)(s_audioFileDuration / 60), (unsigned)(s_audioFileDuration % 60));
                items.push_back({tm, C_TECH_TXT});
            } else if (items.empty()) {
                items.push_back({ps_ptr<char>("SD MEDIA (/Media) - TAP FOLDER TO PLAY"), C_TECH_TXT});
            }
        } else {
            if (s_icyBitRate >= 1000) {
                ps_ptr<char> br;
                br.assignf("{} kbps", (unsigned)(s_icyBitRate / 1000));
                items.push_back({br, C_TECH_TXT});
            }
            if (s_sampleRate >= 8000) {
                ps_ptr<char> sr;
                sr.assignf("{:.1} kHz", (float)s_sampleRate / 1000.0f);
                items.push_back({sr, C_TECH_TXT});
            }
            if (s_audioChannels == 1 || s_audioChannels == 2) {
                items.push_back({ps_ptr<char>(s_audioChannels == 2 ? "STEREO" : "MONO"), C_TECH_TXT});
            }
            items.push_back({ps_ptr<char>("HD"), isHd ? C_TECH_TXT : C_MUTED});
            uint8_t bufPct = calcBufPercent();
            m_lastBufPct   = bufPct;
            ps_ptr<char> bf;
            bf.assignf("BUF {}%", bufPct);
            items.push_back({bf, C_TECH_TXT});
        }

        getTFT().setFontSize(21);
        constexpr int16_t kSepGap = 24; // 11px left + 2px vertical amber bar + 11px right
        std::vector<uint16_t> widths;
        widths.reserve(items.size());
        uint32_t totalW = 0;
        for (size_t i = 0; i < items.size(); i++) {
            uint16_t w = measureTextWidth(items[i].text.c_get());
            widths.push_back(w);
            totalW += w;
            if (i + 1 < items.size()) totalW += kSepGap;
        }

        bool off = getTFT().setRenderTarget(2);
        getTFT().fillRect(tx + 6, ty + 2, tw - 12, th - 4, C_WELL);
        int16_t curX = tx + ((totalW < (uint32_t)(tw - 16)) ? (int16_t)((tw - totalW) / 2) : 8);
        for (size_t i = 0; i < items.size(); i++) {
            if (curX >= tx + tw - 12) break;
            uint16_t drawW = std::min<uint16_t>(widths[i] + 4, (uint16_t)(tx + tw - 8 - curX));
            getTFT().setTextColor(items[i].color);
            getTFT().writeText(items[i].text, curX, ty, drawW, th, HAlign::Left, VAlign::Middle, true, false);
            curX += (int16_t)widths[i];
            if (i + 1 < items.size() && curX + kSepGap < tx + tw - 8) {
                getTFT().fillRect(curX + 11, ty + 5, 2, th - 10, C_AMBER);
                curX += kSepGap;
            }
        }
        if (off) {
            getTFT().setRenderTarget(0);
            getTFT().copyFramebuffer(2, FB_VISIBLE,
                (uint16_t)(tx + 6), (uint16_t)(ty + 2),
                (uint16_t)(tw - 12), (uint16_t)(th - 4), true);
        }
    }

    void drawHomeCardLocked(bool fullCard = true) {
        if (fullCard) {
            drawCard3D(12, 54, 776, 270, 14, C_CARD, C_BORDER);
        }

        // Borderless Station Logo (144x144, zero-blink offscreen FB2 swap + skip redraw on identical logo)
        bool reuseLogoPath = (!m_mediaMode && !m_lastLogoMedia && m_lastLogoSta == s_cur_station &&
                              m_lastLogoPath.valid() && m_lastLogoFile.valid() && m_lastLogoFile.equals(s_stationFile));
        ps_ptr<char> logoPath;
        if (m_mediaMode) {
            logoPath.assign("");
        } else if (reuseLogoPath) {
            logoPath = m_lastLogoPath;
        } else {
            logoPath = getLogoPath();
            if (s_stationFile.valid() &&
                (s_stationFile.ends_with("/AIR.json") || s_stationFile.ends_with("/air.json") || s_stationFile.equals("AIR.json"))) {
                const char* kAirPaths[3] = { "/logo/AIR.png", "/common/AIR.png", "/AIR.png" };
                for (uint8_t ai = 0; ai < 3; ai++) {
                    ps_ptr<char> ap(kAirPaths[ai]);
                    if (SD_MMC.exists(scaleImage(ap).c_get()) || SD_MMC.exists(kAirPaths[ai])) {
                        logoPath = ap;
                        break;
                    }
                }
            }
        }
        bool sameRadioLogo = (!fullCard && !m_mediaMode && !m_lastLogoMedia &&
                              m_lastLogoPath.valid() && m_lastLogoPath.equals(logoPath));
        bool needLogo = fullCard || (m_lastLogoMedia != m_mediaMode) ||
                        (!m_mediaMode && !sameRadioLogo) ||
                        (m_mediaMode && m_lastLogoCodec != s_cur_Codec);
        m_lastLogoSta  = s_cur_station;
        m_lastLogoFile = s_stationFile;
        if (fullCard) {
            getTFT().drawRoundRect(LOGO_X - 2, LOGO_Y - 2, LOGO_SIZE + 4, LOGO_SIZE + 4, 8, C_BORDER);
        }
        if (needLogo) {
            m_lastLogoMedia = m_mediaMode;
            m_lastLogoCodec = s_cur_Codec;
            m_lastLogoPath  = logoPath;

            auto tryDrawLogo = [&](const ps_ptr<char>& p) -> bool {
                if (!p.valid() || p.strlen() == 0 || p.equals("/common/unknown.png")) return false;
                imgSize sz = getImageSize(p);
                if (sz.w == 0 || sz.h == 0) {
                    printfln(s_tag.sd_card, ANSI_ESC_YELLOW "Logo skip '{}': unreadable/progressive header (0x0)", scaleImage(p));
                    return false;
                }
                // Fast path: exact 144x144 decoded offscreen in FB2, then pushed in one atomic VSYNC blit
                if (sz.w == (uint16_t)LOGO_SIZE && sz.h == (uint16_t)LOGO_SIZE) {
                    if (getTFT().setRenderTarget(2)) {
                        getTFT().fillRect(LOGO_X, LOGO_Y, LOGO_SIZE, LOGO_SIZE, C_CARD);
                        bool decOk = drawImage(p, LOGO_X, LOGO_Y, LOGO_SIZE, LOGO_SIZE);
                        getTFT().setRenderTarget(0);
                        if (decOk) {
                            return getTFT().copyFramebuffer(2, FB_VISIBLE, (uint16_t)LOGO_X, (uint16_t)LOGO_Y,
                                                            (uint16_t)LOGO_SIZE, (uint16_t)LOGO_SIZE, true);
                        }
                        return false;
                    }
                    return drawImage(p, LOGO_X, LOGO_Y, LOGO_SIZE, LOGO_SIZE);
                }
                // Offscreen FB2 decode -> center-crop to square -> bilinear scale to exact 144x144 -> atomic blit
                if (sz.w <= 800 && sz.h <= 480 && getTFT().setRenderTarget(2)) {
                    static int8_t s_logoFbSwap = -1;
                    if (s_logoFbSwap < 0) {
                        uint16_t probe = 0;
                        getTFT().fillRect(0, 0, 1, 1, 0xF800);
                        if (getTFT().copyFramebuffer(2, &probe, 0, 0, 1, 1)) s_logoFbSwap = (probe == 0x00F8) ? 1 : 0;
                        else s_logoFbSwap = 0;
                    }
                    getTFT().fillRect(0, 0, sz.w, sz.h, C_CARD);
                    bool decOk = drawImage(p, 0, 0, sz.w, sz.h);
                    getTFT().setRenderTarget(0);
                    if (!decOk) return false;

                    size_t    srcCnt = (size_t)sz.w * (size_t)sz.h;
                    uint16_t* srcBuf = static_cast<uint16_t*>(ps_malloc(srcCnt * sizeof(uint16_t)));
                    uint16_t* dstBuf = static_cast<uint16_t*>(ps_malloc((size_t)LOGO_SIZE * LOGO_SIZE * sizeof(uint16_t)));
                    bool      ok     = false;
                    if (srcBuf && dstBuf && getTFT().copyFramebuffer(2, srcBuf, 0, 0, sz.w, sz.h)) {
                        uint16_t side    = (sz.w < sz.h) ? sz.w : sz.h;
                        uint16_t ox      = (uint16_t)((sz.w - side) / 2);
                        uint16_t oy      = (uint16_t)((sz.h - side) / 2);
                        bool     swapped = (s_logoFbSwap == 1);
                        auto     unswap  = [&](uint16_t c) -> uint16_t { return swapped ? (uint16_t)((c >> 8) | (c << 8)) : c; };
                        for (uint16_t dy = 0; dy < (uint16_t)LOGO_SIZE; dy++) {
                            uint32_t sy256 = (side > 1) ? (((uint32_t)dy * (uint32_t)(side - 1) * 256U) / (uint32_t)(LOGO_SIZE - 1)) : 0U;
                            uint16_t y0    = oy + (uint16_t)(sy256 >> 8);
                            uint16_t y1    = (y0 + 1 < oy + side) ? (y0 + 1) : y0;
                            uint32_t fy    = sy256 & 0xFFU;
                            uint32_t ify   = 256U - fy;
                            const uint16_t* row0 = srcBuf + (size_t)y0 * sz.w;
                            const uint16_t* row1 = srcBuf + (size_t)y1 * sz.w;
                            uint16_t*       outR = dstBuf + (size_t)dy * LOGO_SIZE;
                            for (uint16_t dx = 0; dx < (uint16_t)LOGO_SIZE; dx++) {
                                uint32_t sx256 = (side > 1) ? (((uint32_t)dx * (uint32_t)(side - 1) * 256U) / (uint32_t)(LOGO_SIZE - 1)) : 0U;
                                uint16_t x0    = ox + (uint16_t)(sx256 >> 8);
                                uint16_t x1    = (x0 + 1 < ox + side) ? (x0 + 1) : x0;
                                uint32_t fx    = sx256 & 0xFFU;
                                uint32_t ifx   = 256U - fx;
                                uint16_t c00 = unswap(row0[x0]), c10 = unswap(row0[x1]);
                                uint16_t c01 = unswap(row1[x0]), c11 = unswap(row1[x1]);
                                uint32_t w00 = ifx * ify, w10 = fx * ify, w01 = ifx * fy, w11 = fx * fy;
                                uint32_t r   = (((c00 >> 11) & 0x1FU) * w00 + ((c10 >> 11) & 0x1FU) * w10 + ((c01 >> 11) & 0x1FU) * w01 + ((c11 >> 11) & 0x1FU) * w11 + 32768U) >> 16;
                                uint32_t g   = (((c00 >> 5)  & 0x3FU) * w00 + ((c10 >> 5)  & 0x3FU) * w10 + ((c01 >> 5)  & 0x3FU) * w01 + ((c11 >> 5)  & 0x3FU) * w11 + 32768U) >> 16;
                                uint32_t b   = (( c00        & 0x1FU) * w00 + ( c10        & 0x1FU) * w10 + ( c01        & 0x1FU) * w01 + ( c11        & 0x1FU) * w11 + 32768U) >> 16;
                                uint16_t px  = (uint16_t)((r << 11) | (g << 5) | b);
                                outR[dx]     = swapped ? (uint16_t)((px >> 8) | (px << 8)) : px;
                            }
                        }
                        ok = getTFT().copyFramebuffer(dstBuf, FB_VISIBLE, (uint16_t)LOGO_X, (uint16_t)LOGO_Y, (uint16_t)LOGO_SIZE, (uint16_t)LOGO_SIZE, true);
                    }
                    if (srcBuf) free(srcBuf);
                    if (dstBuf) free(dstBuf);
                    return ok;
                }
                printfln(s_tag.sd_card, ANSI_ESC_YELLOW "Logo exceeds FB2 limit '{}' ({}x{})", scaleImage(p), sz.w, sz.h);
                return false;
            };

            bool drewImg = false;
            if (!m_mediaMode) {
                drewImg = tryDrawLogo(logoPath);
                if (!drewImg) {
                    const char* kFbPaths[2] = { "/common/unknown_station.jpg", "/common/unknown_station.png" };
                    for (uint8_t fi = 0; fi < 2 && !drewImg; fi++) {
                        if (!logoPath.equals(kFbPaths[fi])) {
                            ps_ptr<char> fbPath(kFbPaths[fi]);
                            if (SD_MMC.exists(scaleImage(fbPath).c_get())) {
                                drewImg = tryDrawLogo(fbPath);
                            }
                        }
                    }
                }
            }
            if (!drewImg) {
                bool off = getTFT().setRenderTarget(2);
                getTFT().fillRect(LOGO_X, LOGO_Y, LOGO_SIZE, LOGO_SIZE, C_CARD);
                if (m_mediaMode) {
                    int16_t cx = LOGO_X + LOGO_SIZE / 2;
                    int16_t cy = LOGO_Y + LOGO_SIZE / 2;
                    getTFT().fillCircle(cx, cy, 56, C_BLUE);
                    getTFT().fillCircle(cx, cy, 52, C_BLUE_DK);
                    const char* cod = (s_cur_Codec > 0 && s_cur_Codec < 9) ? codecname[s_cur_Codec].c_get() : (m_dlnaPlaying ? "DLNA" : "SD");
                    getTFT().setFontSize(34);
                    getTFT().setTextColor(C_TEXT);
                    getTFT().writeText(cod, LOGO_X, LOGO_Y, LOGO_SIZE, LOGO_SIZE, HAlign::Center, VAlign::Middle, true, false);
                } else {
                    drawUnknownStationEmblemLocked(LOGO_X, LOGO_Y, LOGO_SIZE);
                }
                if (off) {
                    getTFT().setRenderTarget(0);
                    getTFT().copyFramebuffer(2, FB_VISIBLE, (uint16_t)LOGO_X, (uint16_t)LOGO_Y,
                                             (uint16_t)LOGO_SIZE, (uint16_t)LOGO_SIZE, true);
                }
            }
        }
        // Station / Media Name — Full-Width Centered 43px Gold (FAV & REC moved to middle Action Block)
        ps_ptr<char> heading;
        if (m_mediaMode) {
            if (!m_curMediaName.empty()) heading.assign(m_curMediaName.c_str());
            else                         heading.assign("SD Media Player");
        } else {
            heading = getStationName();
            if (!heading.valid() || heading.strlen() == 0) {
                heading.assign("WebRadio OS");
            } else {
                ps_ptr<char> fb;
                int16_t actG = staMgnt.getActiveGroupIndex();
                if (actG >= 0) {
                    ps_ptr<char> ag = displayGroupUpper(staMgnt.getGroupName((uint16_t)actG));
                    fb.assignf("{} Station #{}", ag.c_get(), (unsigned)s_cur_station);
                } else {
                    fb.assignf("Station #{}", (unsigned)s_cur_station);
                }
                heading = sanitizeDisplayText(heading.c_get(), fb.c_get());
            }
        }
        bool headingChanged = fullCard || !m_lastHeading.valid() || !m_lastHeading.equals(heading);
        if (headingChanged) {
            m_lastHeading = heading;
            bool offscreen = getTFT().setRenderTarget(2);
            getTFT().fillRect(24, 57, 752, 46, C_CARD);
            getTFT().setFontSize(43);
            getTFT().setTextColor(C_GOLD);
            getTFT().writeText(clipText(heading.c_get(), 752), 24, 57, 752, 46, HAlign::Center, VAlign::Middle, true, false);
            if (offscreen) {
                getTFT().setRenderTarget(0);
                getTFT().copyFramebuffer(2, FB_VISIBLE, 24, 57, 752, 46, true);
            }
        }
        int8_t favState = m_mediaMode ? 2 : (isCurrentStationFav() ? 1 : 0);
        if (fullCard || favState != m_lastFavDrawn) {
            m_lastFavDrawn = favState;
            drawActionBlockLocked(fullCard);
        }

        // Playing Info Subtitle — Enlarged 34px Natural Ice-Teal (Full Width)
        ps_ptr<char> rawTitle;
        if (m_mediaMode) {
            if (m_dlnaPlaying) {
                rawTitle.assign("LAN / Web Audio Stream");
            } else if (!m_curMediaPath.empty()) {
                size_t sl = m_curMediaPath.find_last_of('/');
                std::string dirLbl = (sl != std::string::npos && sl > 0) ? m_curMediaPath.substr(0, sl) : m_mediaDir;
                rawTitle.assignf("Folder: {}", dirLbl.c_str());
            } else {
                rawTitle.assign("Tap Medias below to browse /Media");
            }
        } else {
            if (s_streamTitle.valid() && s_streamTitle.strlen() > 0) {
                stripAnsi(s_streamTitle, rawTitle);
                rawTitle = sanitizeDisplayText(rawTitle.c_get(), "Live (Non-Latin Track Info)");
            } else if (s_icyDescription.valid() && s_icyDescription.strlen() > 0) {
                stripAnsi(s_icyDescription, rawTitle);
                rawTitle = sanitizeDisplayText(rawTitle.c_get(), "Live Broadcasting...");
            } else {
                rawTitle.assign("Live Broadcasting...");
            }
        }
        bool titleChanged = fullCard || !m_titleText.valid() || !m_titleText.equals(rawTitle);
        if (titleChanged) {
            m_titleText   = rawTitle;
            m_scrollIdx   = 0;
            m_scrollDir   = 1;
            m_scrollPause = 6;
            drawTitleMarqueeLocked(false);
        }
        drawTechPillLocked(fullCard);
    }

    void drawTitleMarqueeLocked(bool advance) {
        int16_t tx = 24, ty = 103, tw = 752, th = 39;
        if (!m_titleText.valid() || m_titleText.strlen() == 0) {
            getTFT().fillRect(tx, ty, tw, th, C_CARD);
            m_needsScroll = false;
            return;
        }

        getTFT().setFontSize(34);
        getTFT().setTextColor(C_CYAN);

        const char* full   = m_titleText.c_get();
        size_t      len    = m_titleText.strlen();
        size_t      fitAll = fitWidthChars(full, (uint16_t)tw);

        if (fitAll >= len) {
            m_needsScroll = false;
            bool offscreen = getTFT().setRenderTarget(2);
            getTFT().fillRect(tx, ty, tw, th, C_CARD);
            getTFT().writeText(m_titleText, tx, ty, tw, th, HAlign::Center, VAlign::Middle, true, false);
            if (offscreen) {
                getTFT().setRenderTarget(0);
                getTFT().copyFramebuffer(2, FB_VISIBLE, (uint16_t)tx, (uint16_t)ty, (uint16_t)tw, (uint16_t)th, true);
            }
            return;
        }

        m_needsScroll = true;
        static constexpr const char kSep[]  = "     |     ";
        constexpr size_t            kSepLen = sizeof(kSep) - 1;
        size_t                      loopLen = len + kSepLen;
        if (m_scrollIdx >= loopLen) m_scrollIdx = 0;

        if (advance) {
            if (m_scrollPause > 0) {
                m_scrollPause--;
                return;
            }
            m_scrollIdx = (m_scrollIdx + 1) % loopLen;
            while (m_scrollIdx < len && (((uint8_t)full[m_scrollIdx] & 0xC0) == 0x80)) {
                m_scrollIdx = (m_scrollIdx + 1) % loopLen;
            }
            if (m_scrollIdx == 0) m_scrollPause = 6;
        }

        char     visBuf[128];
        size_t   outLen = 0;
        uint32_t accPx  = 0;
        size_t   pos    = m_scrollIdx;
        while (outLen + 1 < sizeof(visBuf)) {
            char    ch = (pos < len) ? full[pos] : kSep[pos - len];
            uint8_t b  = (uint8_t)ch;
            if ((b & 0xC0) != 0x80) {
                if (outLen + 4 >= sizeof(visBuf)) break;
                uint16_t gw = getTFT().getTotalGlyphWidth(b);
                if (gw == 0) gw = 10;
                if (accPx + gw > (uint32_t)tw) break;
                accPx += gw;
            }
            visBuf[outLen++] = ch;
            pos++;
            if (pos >= loopLen) pos = 0;
        }
        if (outLen == 0) {
            visBuf[0] = full[0];
            outLen    = 1;
        }
        visBuf[outLen] = '\0';

        // Composite offscreen in m_framebuffer[2], then push in one atomic blit
        bool offscreen = getTFT().setRenderTarget(2);
        getTFT().fillRect(tx, ty, tw, th, C_CARD);
        getTFT().writeText(visBuf, tx, ty, tw, th, HAlign::Left, VAlign::Middle, true, false);
        if (offscreen) {
            getTFT().setRenderTarget(0);
            getTFT().copyFramebuffer(2, FB_VISIBLE, (uint16_t)tx, (uint16_t)ty, (uint16_t)tw, (uint16_t)th, true);
        }
    }

    // ---- Symmetric 7-Band SP + 2-Band VU Well (Exact Vertical Match to Logo) ----
    void drawSpSegLocked(uint8_t col, uint8_t row, bool lit) {
        int16_t  x = SP_START_X + col * SP_PITCH;
        int16_t  y = METER_TOP_Y + (NUM_SEGS - 1 - row) * 4;
        uint16_t c = spLedColor(row, lit);
        getTFT().fillRect(x, y, SP_BAR_W, 3, c);
        if (lit) getTFT().fillRect(x + 1, y, SP_BAR_W - 2, 1, rgb565Blend(c, 0xFFFF, 60));
    }

    void drawVuSegLocked(uint8_t ch, uint8_t row, bool lit) {
        int16_t  x = VU_START_X + ch * VU_PITCH;
        int16_t  y = METER_TOP_Y + (NUM_SEGS - 1 - row) * 4;
        uint16_t c = ledColor(row, lit);
        getTFT().fillRect(x, y, VU_BAR_W, 3, c);
        if (lit) getTFT().fillRect(x + 1, y, VU_BAR_W - 2, 1, rgb565Blend(c, 0xFFFF, 55));
    }

    void drawMetersFrameLocked() {
        drawWell3D(WELL_X, WELL_Y, WELL_W, WELL_H, 12, C_WELL, C_BORDER);
        getTFT().drawLine(658, WELL_Y + 12, 658, WELL_Y + WELL_H - 12, C_BORDER);

        for (uint8_t c = 0; c < NUM_SP_BARS; c++) {
            for (uint8_t r = 0; r < NUM_SEGS; r++) {
                m_spState[c][r] = 0;
                drawSpSegLocked(c, r, false);
            }
        }
        for (uint8_t ch = 0; ch < 2; ch++) {
            for (uint8_t r = 0; r < NUM_SEGS; r++) {
                m_vuState[ch][r] = 0;
                drawVuSegLocked(ch, r, false);
            }
        }
        // Subtle digital dB reference ticks between L and R VU bars
        for (uint8_t r = 0; r < NUM_SEGS; r += 5) {
            int16_t ty = METER_TOP_Y + (NUM_SEGS - 1 - r) * 4 + 1;
            getTFT().fillRect(714, ty, 4, 1, (r >= 20) ? C_RED : C_MUTED);
        }

        getTFT().setFontSize(16);
        getTFT().setTextColor(C_MUTED);
        getTFT().writeText("32Hz",     SP_START_X,                            295, 56,  19, HAlign::Left,   VAlign::Middle, true, false);
        getTFT().writeText("16kHz",    SP_START_X + 266,                      295, 60,  19, HAlign::Right,  VAlign::Middle, true, false);
        getTFT().writeText("L",        VU_START_X,                            295, 18,  19, HAlign::Left,   VAlign::Middle, true, false);
        getTFT().writeText("R",        VU_START_X + VU_PITCH + VU_BAR_W - 18, 295, 18,  19, HAlign::Right,  VAlign::Middle, true, false);
        getTFT().setTextColor(C_CYAN);
        getTFT().writeText("SPECTRUM", SP_START_X + 60,                       295, 206, 19, HAlign::Center, VAlign::Middle, true, false);
        getTFT().writeText("VU",       VU_START_X + 18,                       295, (VU_PITCH + VU_BAR_W) - 36, 19, HAlign::Center, VAlign::Middle, true, false);

        if (!s_f_spectrum_enabled) {
            getTFT().setFontSize(18);
            getTFT().setTextColor(C_MUTED);
            getTFT().writeText("SP OFF", SP_START_X, 226, 326, 24, HAlign::Center, VAlign::Middle, true, false);
        }
        if (!s_f_vu_meter_enabled) {
            getTFT().setFontSize(18);
            getTFT().setTextColor(C_MUTED);
            getTFT().writeText("VU OFF", VU_START_X, 226, 92, 24, HAlign::Center, VAlign::Middle, true, false);
        }
    }

    uint8_t m_lastDrawnVol  = 255;
    bool    m_lastDrawnMute = false;
    int16_t m_lastKnobX     = -1;

    // ---- Zero-Flicker Volume Slider (never erases track bar to background) ----
    void drawVolumeSliderLocked(bool fullCard = true) {
        uint8_t steps = std::max<uint8_t>(s_volume.volumeSteps, 1);
        uint8_t vol   = std::min<uint8_t>(s_volume.cur_volume, steps);
        bool    muted = s_f_mute;

        if (!fullCard && muted == m_lastDrawnMute && vol == m_lastDrawnVol) {
            return;
        }

        int16_t fillW = (int16_t)((TRK_W * (uint32_t)vol) / steps);
        int16_t knobX = TRK_X + fillW;
        int16_t knobY = TRK_Y + TRK_H / 2;

        static constexpr uint16_t C_VOL_3D = 0xFC60; // Warm Hi-Fi amber-orange slider fill
        if (fullCard || muted != m_lastDrawnMute) {
            drawCard3D(VOL_X, VOL_Y, VOL_W, VOL_H, 14, C_CARD, muted ? C_RED : C_BORDER);

            drawBtn3D(18, 345, 36, 40, 10, C_CARD_HI, C_BORDER);
            getTFT().fillRoundRect(26, 363, 20, 4, 2, C_TEXT);

            drawBtn3D(474, 345, 36, 40, 10, C_CARD_HI, C_BORDER);
            getTFT().fillRoundRect(482, 363, 20, 4, 2, C_GOLD);
            getTFT().fillRoundRect(490, 355, 4, 20, 2, C_GOLD);

            drawWell3D(TRK_X, TRK_Y, TRK_W, TRK_H, 6, C_TRACK_BG, C_BORDER);
            if (fillW > 4) {
                getTFT().fillRoundRect(TRK_X, TRK_Y, fillW, TRK_H, 6, muted ? C_RED : C_VOL_3D);
                if (!muted && fillW > 10) getTFT().fillRect(TRK_X + 4, TRK_Y + 2, fillW - 8, 3, C_GOLD);
            }

            if (muted) {
                getTFT().setFontSize(16);
                getTFT().setTextColor(C_RED_HI);
                getTFT().writeText("MUTE", 512, 342, 54, 46, HAlign::Center, VAlign::Middle, true, false);
            } else {
                getTFT().setFontSize(16);
                getTFT().setTextColor(C_GOLD);
                getTFT().writeText("VOL", 512, 336, 54, 22, HAlign::Center, VAlign::Middle, true, false);
            }
        } else {
            // Erase only the old 29x29 knob box, then overwrite track halves directly (no bar flash)
            if (m_lastKnobX >= 0) {
                getTFT().fillRect(m_lastKnobX - 14, knobY - 14, 29, 29, C_CARD);
            }
            if (fillW > 0) {
                getTFT().fillRect(TRK_X, TRK_Y, fillW, TRK_H, C_VOL_3D);
                if (fillW > 8) getTFT().fillRect(TRK_X + 3, TRK_Y + 2, fillW - 6, 3, C_GOLD);
            }
            if (fillW < TRK_W) {
                getTFT().fillRect(TRK_X + fillW, TRK_Y, TRK_W - fillW, TRK_H, C_TRACK_BG);
            }
        }

        getTFT().fillCircle(knobX, knobY, 13, muted ? C_RED : 0x5ACB);
        getTFT().fillCircle(knobX, knobY, 11, muted ? C_RED_HI : 0xCE79);
        getTFT().fillCircle(knobX, knobY, 8,  muted ? C_RED : 0x9CF3);
        getTFT().fillCircle(knobX - 3, knobY - 3, 3, 0xFFFF);

        if (!muted && (fullCard || muted != m_lastDrawnMute || vol != m_lastDrawnVol)) {
            getTFT().fillRect(512, 358, 54, 34, C_CARD);
            ps_ptr<char> vNum;
            vNum.assignf("{}", vol);
            getTFT().setFontSize(25);
            getTFT().setTextColor(C_GOLD);
            getTFT().writeText(vNum, 512, 358, 54, 32, HAlign::Center, VAlign::Middle, true, false);
        }

        m_lastDrawnVol  = vol;
        m_lastDrawnMute = muted;
        m_lastKnobX     = knobX;
    }

    // ---- Matched Studio Transport Cluster (Prev / Ringed Play-Pause / Next) ----
    void drawTransportLocked(bool force = true) {
        bool   isPlaying  = m_mediaMode ? audio.isRunning() : (!m_userPaused && audio.isRunning());
        int8_t transState = isPlaying ? 1 : 0;
        if (!force && transState == m_lastTransState) return;
        m_lastTransState = transState;
        drawCard3D(578, 332, 210, 66, 14, C_CARD, C_BORDER);

        drawBtn3D(PREV_X, 343, 50, 44, 12, C_CARD_HI, C_BORDER);
        int16_t pcx = PREV_X + 25;
        getTFT().fillRect(pcx - 10, TRANS_CY - 9, 4, 18, C_TEXT);
        getTFT().fillTriangle(pcx - 5, TRANS_CY, pcx + 9, TRANS_CY - 9, pcx + 9, TRANS_CY + 9, C_TEXT);

        uint16_t ringCol = isPlaying ? 0xFC60    : C_GOLD;
        uint16_t fillCol = isPlaying ? C_AMBER_DK : C_CARD_HI;
        uint16_t icoCol  = isPlaying ? C_GOLD    : C_TEXT;
        getTFT().fillCircle(PLAY_CX + 1, TRANS_CY + 2, 26, 0x0000);
        getTFT().fillCircle(PLAY_CX, TRANS_CY, 26, ringCol);
        getTFT().fillCircle(PLAY_CX, TRANS_CY, 24, rgb565Blend(ringCol, fillCol, 130));
        getTFT().fillCircle(PLAY_CX, TRANS_CY, 22, fillCol);
        if (!isPlaying) {
            getTFT().fillTriangle(PLAY_CX - 6, TRANS_CY - 11, PLAY_CX - 6, TRANS_CY + 11, PLAY_CX + 12, TRANS_CY, icoCol);
        } else {
            getTFT().fillRoundRect(PLAY_CX - 9, TRANS_CY - 10, 6, 20, 2, icoCol);
            getTFT().fillRoundRect(PLAY_CX + 3, TRANS_CY - 10, 6, 20, 2, icoCol);
        }

        drawBtn3D(NEXT_X, 343, 50, 44, 12, C_CARD_HI, C_BORDER);
        int16_t ncx = NEXT_X + 25;
        getTFT().fillTriangle(ncx - 9, TRANS_CY - 9, ncx - 9, TRANS_CY + 9, ncx + 5, TRANS_CY, C_TEXT);
        getTFT().fillRect(ncx + 6, TRANS_CY - 9, 4, 18, C_TEXT);
    }
// ==================== END OF PART 2 OF 6 ====================
// ==================== PART 3 OF 6 ====================
    // =========================================================================
    // PAGE 2 — STATIONS, COUNTRIES & REAL SAVED FAVOURITES (/favourites.json)
    // =========================================================================
    int16_t findGroupIndexByMatch(const char* keyword, bool exact) {
        uint16_t gCnt = staMgnt.getGroupCount();
        size_t   kLen = strlen(keyword);
        for (uint16_t i = 0; i < gCnt; i++) {
            ps_ptr<char> gName = staMgnt.getGroupName(i);
            if (!gName.valid()) continue;
            const char* nm    = gName.c_get();
            bool        match = exact ? (strcasecmp(nm, keyword) == 0) : (strncasecmp(nm, keyword, kLen) == 0);
            if (match) return (int16_t)i;
        }
        return -1;
    }

    void snapStaPageToActive() {
        bool isActiveGrp = staMgnt.getBrowseFilePath().equals(staMgnt.getActiveFilePath());
        if (!isActiveGrp || m_visibleStaNrs.empty()) {
            m_staPageStart = 0;
            return;
        }
        for (size_t i = 0; i < m_visibleStaNrs.size(); i++) {
            if (m_visibleStaNrs[i] == s_cur_station) {
                m_staPageStart = (uint16_t)((i / 8) * 8);
                return;
            }
        }
        m_staPageStart = 0;
    }

    bool loadBrowseGroupByIdx(int16_t grpIdx, bool snapToCurrent = false) {
        if (grpIdx < 0 || grpIdx >= (int16_t)staMgnt.getGroupCount()) return false;
        if (staMgnt.loadBrowseGroup((uint16_t)grpIdx)) {
            m_browseGroupIdx = grpIdx;
            m_staPageStart   = 0;
            rebuildVisibleStations(snapToCurrent);
            return true;
        }
        return false;
    }

    void rebuildVisibleStations(bool snapToCurrent = false) {
        m_visibleStaNrs.clear();
        if (m_browseGroupIdx < 0 || staMgnt.getBrowseCount() == 0) {
            int16_t actG = staMgnt.getActiveGroupIndex();
            if (actG >= 0) {
                staMgnt.loadBrowseGroup((uint16_t)actG);
                m_browseGroupIdx = actG;
            }
        }
        uint16_t total = staMgnt.getBrowseCount();
        m_visibleStaNrs.reserve(total);
        for (uint16_t i = 1; i <= total; i++) {
            m_visibleStaNrs.push_back(i);
        }
        if (snapToCurrent || m_staPageStart >= m_visibleStaNrs.size()) {
            snapStaPageToActive();
        }
    }

    const char* getPrimaryTabLabel() {
        return "AKASHVANI";
    }

    void drawIconBroadcastTower(int16_t cx, int16_t cy, uint16_t waveCol, uint16_t towerCol, bool compact = false) {
        int16_t tipY = cy - (compact ? 1 : 2);
        int16_t botY = cy + (compact ? 11 : 16);
        const int16_t radii[3] = {
            (int16_t)(compact ? 4 : 6),
            (int16_t)(compact ? 7 : 10),
            (int16_t)(compact ? 10 : 14)
        };
        constexpr float kDeg2Rad = 0.0174532925f;
        for (uint8_t rIdx = 0; rIdx < 3; rIdx++) {
            int16_t r  = radii[rIdx];
            int16_t px = 0, py = 0;
            for (int16_t deg = 145; deg <= 395; deg += 10) {
                float   rad = (float)deg * kDeg2Rad;
                int16_t nx  = cx   + (int16_t)roundf((float)r * cosf(rad));
                int16_t ny  = tipY + (int16_t)roundf((float)r * sinf(rad));
                if (deg > 145) {
                    getTFT().drawLine(px, py, nx, ny, waveCol);
                }
                px = nx;
                py = ny;
            }
        }
        getTFT().fillCircle(cx, tipY, 2, towerCol);
        int16_t halfW = compact ? 5 : 7;
        getTFT().drawLine(cx - 1, tipY + 1, cx - halfW,     botY, towerCol);
        getTFT().drawLine(cx,     tipY + 1, cx - halfW + 1, botY, towerCol);
        getTFT().drawLine(cx + 1, tipY + 1, cx + halfW,     botY, towerCol);
        getTFT().drawLine(cx,     tipY + 1, cx + halfW - 1, botY, towerCol);
        if (compact) {
            int16_t midY = tipY + 6;
            getTFT().drawLine(cx - 2, midY, cx + 4, botY, towerCol);
            getTFT().drawLine(cx + 2, midY, cx - 4, botY, towerCol);
        } else {
            int16_t y1 = tipY + 6;
            int16_t y2 = tipY + 11;
            getTFT().drawLine(cx - 3, y1, cx + 4, y2,   towerCol);
            getTFT().drawLine(cx + 3, y1, cx - 4, y2,   towerCol);
            getTFT().drawLine(cx - 4, y2, cx + 6, botY, towerCol);
            getTFT().drawLine(cx + 4, y2, cx - 6, botY, towerCol);
        }
    }

    void drawPagingBarLocked(uint32_t start, uint32_t perPage, uint32_t total,
                             const char* midTitle, bool forceBtns = true) {
        int16_t py = 350, ph = 46;
        static constexpr uint16_t C_DIS_FILL = 0x0841;
        static constexpr uint16_t C_DIS_BDR  = 0x2104;
        static constexpr uint16_t C_DIS_TXT  = 0x4A69;
        bool hasPrev = (start > 0);
        bool hasNext = (start + perPage < total);
        if (forceBtns || (int8_t)hasPrev != m_lastPgPrev) {
            m_lastPgPrev = hasPrev ? 1 : 0;
            if (hasPrev) drawBtn3D(14, py, 160, ph, 12, C_AMBER_DK, C_AMBER);
            else         drawWell3D(14, py, 160, ph, 12, C_DIS_FILL, C_DIS_BDR);
            getTFT().setFontSize(21);
            getTFT().setTextColor(hasPrev ? C_GOLD : C_DIS_TXT);
            getTFT().writeText("< PREV", 14, py, 160, ph, HAlign::Center, VAlign::Middle, true, false);
        }
        ps_ptr<char> pg;
        if (total == 0) {
            pg.assignf("{} (0)", midTitle);
        } else {
            uint32_t endIdx = std::min<uint32_t>(start + perPage, total);
            pg.assignf("{}  {}-{}/{}", midTitle, (unsigned)(start + 1), (unsigned)endIdx, (unsigned)total);
        }
        if (forceBtns) {
            drawWell3D(188, py + 2, 424, ph - 4, 12, C_WELL, C_BORDER);
        }
        bool offscreen = getTFT().setRenderTarget(2);
        getTFT().fillRect(200, py + 6, 400, ph - 12, C_WELL);
        getTFT().setFontSize(21);
        getTFT().setTextColor(C_GOLD);
        getTFT().writeText(clipText(pg.c_get(), 392), 202, py + 6, 396, ph - 12, HAlign::Center, VAlign::Middle, true, false);
        if (offscreen) {
            getTFT().setRenderTarget(0);
            getTFT().copyFramebuffer(2, FB_VISIBLE, 200, (uint16_t)(py + 6), 400, (uint16_t)(ph - 12), true);
        }
        if (forceBtns || (int8_t)hasNext != m_lastPgNext) {
            m_lastPgNext = hasNext ? 1 : 0;
            if (hasNext) drawBtn3D(626, py, 160, ph, 12, C_BLUE_DK, C_CYAN);
            else         drawWell3D(626, py, 160, ph, 12, C_DIS_FILL, C_DIS_BDR);
            getTFT().setFontSize(21);
            getTFT().setTextColor(hasNext ? C_TEXT : C_DIS_TXT);
            getTFT().writeText("NEXT >", 626, py, 160, ph, HAlign::Center, VAlign::Middle, true, false);
        }
    }

    void drawStationsPageLocked(bool fullPage = true, bool redrawTabs = true) {
        if (!m_favsLoaded) loadFavourites();
        if (fullPage) {
            getTFT().fillRect(0, 50, 800, 354, C_BG);
            memset(m_staSlotKind, 0, sizeof(m_staSlotKind));
            m_staEmptyShown = false;
            m_lastPgPrev    = -1;
            m_lastPgNext    = -1;
            redrawTabs      = true;
        }
        if (redrawTabs) {
            ps_ptr<char> favTabLbl;
            if (m_favs.empty()) favTabLbl.assign("FAVOURITES");
            else                favTabLbl.assignf("FAVOURITES ({})", (unsigned)m_favs.size());
            const char* tabs[4] = {
                getPrimaryTabLabel(), "INDIA",
                m_countryDrillDown ? "< COUNTRIES" : "COUNTRIES", favTabLbl.c_get()
            };
            for (uint8_t t = 0; t < 4; t++) {
                int16_t  tx    = 14 + t * 195;
                bool     sel   = (m_stationTab == t);
                uint16_t fillC = sel ? ((t == STAB_FAV) ? C_AMBER_DK : C_BLUE_DK) : C_CARD;
                uint16_t bdrC  = sel ? ((t == STAB_FAV) ? C_GOLD     : C_CYAN)    : C_BORDER;
                uint16_t txtC  = sel ? ((t == STAB_FAV) ? C_GOLD     : C_TEXT)    : C_MUTED;
                if (sel) drawBtn3D(tx, 56, 186, 38, 12, fillC, bdrC);
                else     drawCard3D(tx, 56, 186, 38, 12, fillC, bdrC);
                getTFT().setFontSize(21);
                if (measureTextWidth(tabs[t]) > 178) getTFT().setFontSize(18);
                getTFT().setTextColor(txtC);
                getTFT().writeText(clipText(tabs[t], 178), tx + 4, 56, 178, 38, HAlign::Center, VAlign::Middle, true, false);
            }
        }
        auto clearEmptyBanner = [&]() {
            if (!m_staEmptyShown) return;
            getTFT().fillRect(88, 162, 624, 114, C_BG);
            memset(m_staSlotKind, 0, sizeof(m_staSlotKind));
            m_staEmptyShown = false;
        };
        if (m_stationTab == STAB_FAV) {
            size_t totalFav = m_favs.size();
            if (m_favPageStart >= totalFav && totalFav > 0) {
                m_favPageStart = (uint16_t)(((totalFav - 1) / 8) * 8);
            } else if (totalFav == 0) {
                m_favPageStart = 0;
            }
            if (totalFav == 0) {
                if (!fullPage && !m_staEmptyShown) {
                    getTFT().fillRect(14, 104, 772, 236, C_BG);
                    memset(m_staSlotKind, 0, sizeof(m_staSlotKind));
                }
                if (fullPage || !m_staEmptyShown) {
                    drawCard3D(90, 164, 620, 110, 16, C_CARD, C_BORDER);
                    getTFT().setFontSize(25);
                    getTFT().setTextColor(C_GOLD);
                    getTFT().writeText("No Saved Favourites Yet", 110, 180, 580, 36, HAlign::Center, VAlign::Middle, true, false);
                    getTFT().setFontSize(18);
                    getTFT().setTextColor(C_MUTED);
                    getTFT().writeText("Tap the Star button on Home to save any station", 110, 224, 580, 32, HAlign::Center, VAlign::Middle, true, false);
                    m_staEmptyShown = true;
                }
            } else {
                clearEmptyBanner();
                const char* curUrl = s_stationURL.valid() ? s_stationURL.c_get() : "";
                for (uint8_t i = 0; i < 8; i++) {
                    size_t  idx = m_favPageStart + i;
                    int16_t cx  = 14 + (i % 2) * 390;
                    int16_t cy  = 104 + (i / 2) * 60;
                    if (idx >= totalFav) {
                        if (m_staSlotKind[i] != 0) {
                            getTFT().fillRect(cx, cy, 382, 52, C_BG);
                            m_staSlotKind[i] = 0;
                        }
                        continue;
                    }
                    bool     isCur = (!m_mediaMode && curUrl[0] && m_favs[idx].url == curUrl);
                    uint8_t  want  = isCur ? 4 : 3;
                    uint16_t bgCol = isCur ? C_CARD_HI : C_CARD;
                    if (m_staSlotKind[i] != want) {
                        drawCard3D(cx, cy, 382, 52, 12, bgCol, isCur ? C_GOLD : C_BORDER);
                        drawBtn3D(cx + 334, cy + 8, 38, 36, 9, C_RED_DK, C_RED);
                        getTFT().setFontSize(18);
                        getTFT().setTextColor(C_RED_HI);
                        getTFT().writeText("X", cx + 334, cy + 8, 38, 36, HAlign::Center, VAlign::Middle, true, false);
                        if (isCur) drawIconBroadcastTower(cx + 314, cy + 26, C_LGREEN, C_GREEN, true);
                        m_staSlotKind[i] = want;
                    }
                    uint16_t maxFavW = isCur ? 282 : 310;
                    uint16_t boxW    = isCur ? 290 : 320;
                    ps_ptr<char> gLbl;
                    gLbl.assign(m_favs[idx].groupName.c_str());
                    gLbl = displayGroupUpper(gLbl);
                    bool off = getTFT().setRenderTarget(2);
                    getTFT().fillRect(cx + 10, cy + 4, boxW, 44, bgCol);
                    getTFT().setFontSize(21);
                    ps_ptr<char> favFb;
                    favFb.assignf("[{}] Station", gLbl.c_get());
                    ps_ptr<char> favDisp = sanitizeDisplayText(m_favs[idx].stationName.c_str(), favFb.c_get());
                    getTFT().setTextColor(isCur ? C_CYAN : C_TEXT);
                    getTFT().writeText(clipText(favDisp.c_get(), maxFavW), cx + 12, cy + 4, maxFavW + 4, 26, HAlign::Left, VAlign::Middle, true, false);
                    getTFT().setFontSize(16);
                    getTFT().setTextColor(C_GOLD);
                    getTFT().writeText(clipText(gLbl.c_get(), maxFavW), cx + 12, cy + 30, maxFavW + 4, 18, HAlign::Left, VAlign::Middle, true, false);
                    if (off) {
                        getTFT().setRenderTarget(0);
                        getTFT().copyFramebuffer(2, FB_VISIBLE, (uint16_t)(cx + 10), (uint16_t)(cy + 4), boxW, 44, true);
                    }
                }
            }
            drawPagingBarLocked(m_favPageStart, 8, (uint32_t)totalFav, "SAVED FAVOURITES", fullPage);
        } else if (m_stationTab == STAB_COUNTRIES && !m_countryDrillDown) {
            clearEmptyBanner();
            uint16_t totalG = staMgnt.getGroupCount();
            int16_t  actG   = staMgnt.getActiveGroupIndex();
            for (uint8_t i = 0; i < 8; i++) {
                uint16_t gIdx = m_countryPageStart + i;
                int16_t  cx   = 14 + (i % 2) * 390;
                int16_t  cy   = 104 + (i / 2) * 60;
                if (gIdx >= totalG) {
                    if (m_staSlotKind[i] != 0) {
                        getTFT().fillRect(cx, cy, 382, 52, C_BG);
                        m_staSlotKind[i] = 0;
                    }
                    continue;
                }
                bool     isAct = ((int16_t)gIdx == actG);
                uint8_t  want  = isAct ? 6 : 1;
                uint16_t bgCol = isAct ? C_CARD_HI : C_CARD;
                if (m_staSlotKind[i] != want) {
                    drawCard3D(cx, cy, 382, 52, 12, bgCol, isAct ? C_CYAN : C_BORDER);
                    m_staSlotKind[i] = want;
                }
                ps_ptr<char> gUp = displayGroupUpper(staMgnt.getGroupName(gIdx));
                ps_ptr<char> cnt;
                cnt.assignf("({})", staMgnt.getGroupStationCount(gIdx));
                bool off = getTFT().setRenderTarget(2);
                getTFT().fillRect(cx + 12, cy + 4, 360, 44, bgCol);
                getTFT().setFontSize(25);
                getTFT().setTextColor(isAct ? C_CYAN : C_TEXT);
                getTFT().writeText(clipText(gUp.c_get(), 274), cx + 14, cy + 4, 280, 44, HAlign::Left, VAlign::Middle, true, false);
                getTFT().setFontSize(18);
                getTFT().setTextColor(C_GOLD);
                getTFT().writeText(cnt, cx + 298, cy + 4, 74, 44, HAlign::Right, VAlign::Middle, true, false);
                if (off) {
                    getTFT().setRenderTarget(0);
                    getTFT().copyFramebuffer(2, FB_VISIBLE, (uint16_t)(cx + 12), (uint16_t)(cy + 4), 360, 44, true);
                }
            }
            drawPagingBarLocked(m_countryPageStart, 8, totalG, "COUNTRIES", fullPage);
        } else {
            clearEmptyBanner();
            rebuildVisibleStations(false);
            size_t totalVis    = m_visibleStaNrs.size();
            bool   isActiveGrp = staMgnt.getBrowseFilePath().equals(staMgnt.getActiveFilePath());
            for (uint8_t i = 0; i < 8; i++) {
                size_t  idx = m_staPageStart + i;
                int16_t cx  = 14 + (i % 2) * 390;
                int16_t cy  = 104 + (i / 2) * 60;
                if (idx >= totalVis) {
                    if (m_staSlotKind[i] != 0) {
                        getTFT().fillRect(cx, cy, 382, 52, C_BG);
                        m_staSlotKind[i] = 0;
                    }
                    continue;
                }
                uint16_t staNr = m_visibleStaNrs[idx];
                bool     isCur = (!m_mediaMode && isActiveGrp && staNr == s_cur_station);
                uint8_t  want  = isCur ? 2 : 1;
                uint16_t bgCol = isCur ? C_CARD_HI : C_CARD;
                if (m_staSlotKind[i] != want) {
                    drawCard3D(cx, cy, 382, 52, 12, bgCol, isCur ? C_CYAN : C_BORDER);
                    if (isCur) drawIconBroadcastTower(cx + 356, cy + 26, C_LGREEN, C_GREEN, false);
                    m_staSlotKind[i] = want;
                }
                ps_ptr<char> rawName, rowFb, dispName, row;
                rawName.assignf("{}", staMgnt.getBrowseStationName(staNr));
                ps_ptr<char> bGrp = displayGroupUpper(staMgnt.getBrowseGroupName());
                rowFb.assignf("[{}] Station", bGrp.c_get());
                dispName = sanitizeDisplayText(rawName.c_get(), rowFb.c_get());
                row.assignf("{}. {}", staNr, dispName.c_get());
                uint16_t boxW = isCur ? 320 : 360;
                uint16_t txtW = isCur ? 314 : 354;
                bool off = getTFT().setRenderTarget(2);
                getTFT().fillRect(cx + 12, cy + 4, boxW, 44, bgCol);
                getTFT().setFontSize(25);
                getTFT().setTextColor(isCur ? C_CYAN : C_TEXT);
                getTFT().writeText(clipText(row.c_get(), txtW), cx + 14, cy + 4, txtW + 4, 44, HAlign::Left, VAlign::Middle, true, false);
                if (off) {
                    getTFT().setRenderTarget(0);
                    getTFT().copyFramebuffer(2, FB_VISIBLE, (uint16_t)(cx + 12), (uint16_t)(cy + 4), boxW, 44, true);
                }
            }
            ps_ptr<char> grpUp = displayGroupUpper(staMgnt.getBrowseGroupName());
            drawPagingBarLocked(m_staPageStart, 8, (uint32_t)totalVis, grpUp.c_get(), fullPage);
        }
    }

    // =========================================================================
    // PAGE 3 - NATIVE SD CARD MEDIA BROWSER (Locked to /Media + 1 Subfolder)
    // =========================================================================
    void scanMediaDir(std::string path) {
        m_mediaEntries.clear();
        if (!SD_MMC.exists("/Media")) SD_MMC.mkdir("/Media");

        std::string clean = path;
        while (clean.size() > 1 && clean.back() == '/') clean.pop_back();
        if (clean != "/Media" && clean.rfind("/Media/", 0) != 0) clean = "/Media";
        bool inSubfolder = (clean != "/Media");
        if (inSubfolder) {
            size_t extraSl = clean.find('/', 7);
            if (extraSl != std::string::npos) clean = clean.substr(0, extraSl);
        }
        if (!SD_MMC.exists(clean.c_str())) {
            clean       = "/Media";
            inSubfolder = false;
        }
        m_mediaDir = clean;

        if (inSubfolder) {
            m_mediaEntries.push_back({".. (Back to /Media)", "/Media", true});
        }

        File dir = SD_MMC.open(m_mediaDir.c_str());
        if (dir && dir.isDirectory()) {
            std::vector<MediaEntry> dirs, files;
            File f = dir.openNextFile();
            while (f) {
                std::string nm = f.name();
                size_t      sl = nm.find_last_of('/');
                if (sl != std::string::npos) nm = nm.substr(sl + 1);
                if (!nm.empty() && nm[0] != '.') {
                    std::string fp = m_mediaDir + "/" + nm;
                    if (f.isDirectory()) {
                        if (!inSubfolder) dirs.push_back({"[DIR] " + nm, fp, true});
                    } else if (isAudioFileCI(nm)) {
                        files.push_back({nm, fp, false});
                    }
                }
                f.close();
                f = dir.openNextFile();
            }
            dir.close();
            auto cmp = [](const MediaEntry& a, const MediaEntry& b) {
                return strcasecmp(a.name.c_str(), b.name.c_str()) < 0;
            };
            std::sort(dirs.begin(), dirs.end(), cmp);
            std::sort(files.begin(), files.end(), cmp);
            for (auto& d : dirs)  m_mediaEntries.push_back(d);
            for (auto& a : files) m_mediaEntries.push_back(a);
        }
        m_mediaPageStart = 0;
    }

    void playMediaEntry(size_t idx) {
        if (idx >= m_mediaEntries.size() || m_mediaEntries[idx].isDir) return;
        m_mediaMode     = true;
        m_dlnaPlaying   = false;
        m_curMediaIdx   = (int32_t)idx;
        m_curMediaName  = m_mediaEntries[idx].name;
        m_curMediaPath  = m_mediaEntries[idx].fullPath;
        m_userPaused    = false;
        s_f_pauseResume = false;

        ps_ptr<char> fp;
        fp.assign(m_curMediaPath.c_str());
        stopSong();
        connecttoFS("SD_MMC", fp);
        showHome();
    }

    void playDlnaItem(size_t idx) {
        const auto& items = dlna.getBrowseResult();
        if (idx >= items.size()) return;
        const auto& it = items[idx];
        if (!it.isAudio || !it.itemURL.valid() || !it.itemURL.starts_with("http")) return;

        m_mediaMode     = true;
        m_dlnaPlaying   = true;
        m_curMediaIdx   = (int32_t)idx;
        m_curMediaName  = it.title.valid() ? it.title.c_get() : "DLNA Track";
        m_curMediaPath  = it.itemURL.c_get();
        m_userPaused    = false;
        s_f_pauseResume = false;

        ps_ptr<char> url;
        url.assign(m_curMediaPath.c_str());
        stopSong();
        connecttohost(url);
        showHome();
    }

    void stepMediaTrack(int8_t delta) {
        if (m_dlnaPlaying) {
            const auto& items = dlna.getBrowseResult();
            int32_t     n     = (int32_t)items.size();
            if (n <= 0) return;
            int32_t start = (m_curMediaIdx >= 0 && m_curMediaIdx < n) ? m_curMediaIdx : 0;
            for (int32_t step = 1; step <= n; step++) {
                int32_t cand = (start + delta * step) % n;
                if (cand < 0) cand += n;
                if (items[cand].isAudio && items[cand].itemURL.valid() && items[cand].itemURL.starts_with("http")) {
                    playDlnaItem((size_t)cand);
                    return;
                }
            }
            return;
        }
        if (m_mediaEntries.empty()) scanMediaDir(m_mediaDir);
        if (m_mediaEntries.empty()) return;
        int32_t n     = (int32_t)m_mediaEntries.size();
        int32_t start = (m_curMediaIdx >= 0 && m_curMediaIdx < n) ? m_curMediaIdx : 0;
        for (int32_t step = 1; step <= n; step++) {
            int32_t cand = (start + delta * step) % n;
            if (cand < 0) cand += n;
            if (!m_mediaEntries[cand].isDir) {
                playMediaEntry((size_t)cand);
                return;
            }
        }
    }

    void drawMediasPageLocked(bool fullPage = true, bool updateHeader = false) {
        if (fullPage) {
            getTFT().fillRect(0, 50, 800, 354, C_BG);
            memset(m_listSlotKind, 0, sizeof(m_listSlotKind));
            m_listMsgShown = false;
            m_lastPgPrev   = -1;
            m_lastPgNext   = -1;
            drawBtn3D(486, 56, 144, 38, 12, C_BLUE_DK, C_CYAN);
            getTFT().setFontSize(18);
            getTFT().setTextColor(C_TEXT);
            getTFT().writeText("SD CARD", 486, 56, 144, 38, HAlign::Center, VAlign::Middle, true, false);
            drawBtn3D(640, 56, 146, 38, 12, C_CARD_HI, C_BORDER);
            getTFT().setTextColor(C_GOLD);
            getTFT().writeText("DLNA LAN", 640, 56, 146, 38, HAlign::Center, VAlign::Middle, true, false);
            updateHeader = true;
        }
        if (updateHeader) {
            bool off = getTFT().setRenderTarget(2);
            getTFT().fillRect(16, 56, 456, 38, C_BG);
            getTFT().setFontSize(25);
            getTFT().setTextColor(C_CYAN);
            getTFT().writeText(clipText(m_mediaDir.c_str(), 446), 16, 56, 456, 38, HAlign::Left, VAlign::Middle, true, false);
            if (off) {
                getTFT().setRenderTarget(0);
                getTFT().copyFramebuffer(2, FB_VISIBLE, 16, 56, 456, 38, true);
            }
        }
        size_t total = m_mediaEntries.size();
        if (total == 0) {
            if (!fullPage) {
                getTFT().fillRect(14, 104, 772, 236, C_BG);
                memset(m_listSlotKind, 0, sizeof(m_listSlotKind));
            }
            getTFT().setFontSize(25);
            getTFT().setTextColor(C_GOLD);
            getTFT().writeText("Place audio files in /Media/ on SD Card", 30, 190, 740, 48, HAlign::Center, VAlign::Middle, true, false);
            m_listMsgShown = true;
        } else {
            if (m_listMsgShown) {
                getTFT().fillRect(14, 104, 772, 236, C_BG);
                memset(m_listSlotKind, 0, sizeof(m_listSlotKind));
                m_listMsgShown = false;
            }
            for (uint8_t r = 0; r < 4; r++) {
                size_t  idx = m_mediaPageStart + r;
                int16_t ry  = 104 + r * 60;
                if (idx >= total) {
                    if (m_listSlotKind[r] != 0) {
                        getTFT().fillRect(14, ry, 772, 52, C_BG);
                        m_listSlotKind[r] = 0;
                    }
                    continue;
                }
                bool     isCur = (!m_mediaEntries[idx].isDir && m_mediaEntries[idx].fullPath == m_curMediaPath);
                uint8_t  want  = isCur ? 2 : 1;
                uint16_t bgCol = isCur ? C_CARD_HI : C_CARD;
                if (m_listSlotKind[r] != want) {
                    drawCard3D(14, ry, 772, 52, 12, bgCol, isCur ? C_CYAN : C_BORDER);
                    m_listSlotKind[r] = want;
                }
                bool off = getTFT().setRenderTarget(2);
                getTFT().fillRect(26, ry + 4, 748, 44, bgCol);
                getTFT().setFontSize(25);
                getTFT().setTextColor(m_mediaEntries[idx].isDir ? C_GOLD : (isCur ? C_CYAN : C_TEXT));
                getTFT().writeText(clipText(m_mediaEntries[idx].name.c_str(), 740), 28, ry + 4, 744, 44, HAlign::Left, VAlign::Middle, true, false);
                if (off) {
                    getTFT().setRenderTarget(0);
                    getTFT().copyFramebuffer(2, FB_VISIBLE, 26, (uint16_t)(ry + 4), 748, 44, true);
                }
            }
        }
        drawPagingBarLocked(m_mediaPageStart, 4, (uint32_t)total, "SD MEDIA", fullPage);
    }

    // =========================================================================
    // PAGE 4 - WORLDWIDE SEARCH (Big-Key QWERTY + Results)
    // =========================================================================
    std::string& activeSearchQuery() {
        return m_mediaMode ? m_mediaSearchQuery : m_searchQuery;
    }

    static bool queryMatchesCI(const char* h1, const char* h2, const char* query) {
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
        const char* p      = query;
        bool        hadTok = false;
        while (*p) {
            while (*p == ' ' || *p == '\t') p++;
            if (!*p) break;
            const char* st = p;
            while (*p && *p != ' ' && *p != '\t') p++;
            size_t len = (size_t)(p - st);
            hadTok     = true;
            if (!containsCI(h1, st, len) && !containsCI(h2, st, len)) return false;
        }
        return hadTok;
    }

    void cacheCurrentDlnaResults() {
        const auto& items = dlna.getBrowseResult();
        if (items.empty()) return;
        std::string srvName = "DLNA";
        const auto& srvs    = dlna.getServer();
        if (m_dlnaSrvIdx >= 0 && (size_t)m_dlnaSrvIdx < srvs.size() && srvs[m_dlnaSrvIdx].friendlyName.valid()) {
            srvName = srvs[m_dlnaSrvIdx].friendlyName.c_get();
        }
        for (const auto& it : items) {
            if (!it.isAudio || !it.itemURL.valid() || !it.itemURL.starts_with("http")) continue;
            std::string url    = it.itemURL.c_get();
            bool        exists = false;
            for (const auto& entry : m_dlnaCache) {
                if (entry.url == url) { exists = true; break; }
            }
            if (!exists) {
                if (m_dlnaCache.size() >= 500) m_dlnaCache.erase(m_dlnaCache.begin());
                std::string ttl = it.title.valid() ? it.title.c_get() : "DLNA Track";
                m_dlnaCache.push_back({std::move(ttl), std::move(url), srvName});
            }
        }
    }

    void scanSdMediaForSearch(const std::string& dirPath, const char* query, uint8_t depth, size_t maxHits) {
        if (depth > 3 || m_mediaSearchHits.size() >= maxHits) return;
        File dir = SD_MMC.open(dirPath.c_str());
        if (!dir || !dir.isDirectory()) {
            if (dir) dir.close();
            return;
        }
        std::vector<std::string> subDirs;
        File     f    = dir.openNextFile();
        uint16_t seen = 0;
        while (f && m_mediaSearchHits.size() < maxHits) {
            if ((++seen & 7) == 0) { pumpAudioDuringSearch(); vTaskDelay(1); }
            std::string nm = f.name();
            size_t      sl = nm.find_last_of('/');
            if (sl != std::string::npos) nm = nm.substr(sl + 1);
            bool isDir = f.isDirectory();
            f.close();

            if (!nm.empty() && nm[0] != '.') {
                std::string fp = dirPath + "/" + nm;
                if (isDir) {
                    subDirs.push_back(fp);
                } else if (isAudioFileCI(nm)) {
                    std::string tag = (dirPath.size() > 7) ? ("SD/" + dirPath.substr(7)) : "SD";
                    if (queryMatchesCI(nm.c_str(), tag.c_str(), query)) {
                        MediaSearchHit hit;
                        hit.title     = nm;
                        hit.pathOrUrl = fp;
                        hit.dirPath   = dirPath;
                        hit.tag       = tag;
                        hit.source    = 0;
                        m_mediaSearchHits.push_back(std::move(hit));
                    }
                }
            }
            f = dir.openNextFile();
        }
        dir.close();
        for (const auto& sub : subDirs) {
            if (m_mediaSearchHits.size() >= maxHits) break;
            scanSdMediaForSearch(sub, query, depth + 1, maxHits);
        }
    }

    void searchMediaIsolated(const char* query, size_t maxHits = 80) {
        m_mediaSearchHits.clear();
        if (!query || !query[0]) return;

        // 1. SD Card (/Media + subfolders)
        if (SD_MMC.exists("/Media")) {
            scanSdMediaForSearch("/Media", query, 0, maxHits);
        }

        // 2. Indexed DLNA / LAN audio tracks
        cacheCurrentDlnaResults();
        for (const auto& tr : m_dlnaCache) {
            if (m_mediaSearchHits.size() >= maxHits) break;
            std::string meta = "DLNA LAN " + tr.serverName;
            if (queryMatchesCI(tr.title.c_str(), meta.c_str(), query)) {
                MediaSearchHit hit;
                hit.title     = tr.title;
                hit.pathOrUrl = tr.url;
                hit.tag       = "DLNA";
                hit.source    = 1;
                m_mediaSearchHits.push_back(std::move(hit));
            }
        }

        // 3. Discovered DLNA / LAN media servers
        const auto& srvs = dlna.getServer();
        for (size_t s = 0; s < srvs.size() && m_mediaSearchHits.size() < maxHits; s++) {
            const char* fn   = srvs[s].friendlyName.valid() ? srvs[s].friendlyName.c_get() : "Media Server";
            std::string meta = std::string("DLNA LAN ") + (srvs[s].ip.valid() ? srvs[s].ip.c_get() : "");
            if (queryMatchesCI(fn, meta.c_str(), query)) {
                MediaSearchHit hit;
                hit.title      = fn;
                hit.tag        = "DLNA SRV";
                hit.source     = 2;
                hit.dlnaSrvIdx = (int8_t)s;
                m_mediaSearchHits.push_back(std::move(hit));
            }
        }
    }

    void playMediaSearchHit(size_t idx) {
        if (idx >= m_mediaSearchHits.size()) return;
        const MediaSearchHit hit = m_mediaSearchHits[idx];

        if (hit.source == 0) { // SD Card audio file
            scanMediaDir(hit.dirPath);
            for (size_t i = 0; i < m_mediaEntries.size(); i++) {
                if (!m_mediaEntries[i].isDir && m_mediaEntries[i].fullPath == hit.pathOrUrl) {
                    playMediaEntry(i);
                    return;
                }
            }
            m_mediaMode     = true;
            m_dlnaPlaying   = false;
            m_curMediaIdx   = -1;
            m_curMediaName  = hit.title;
            m_curMediaPath  = hit.pathOrUrl;
            m_userPaused    = false;
            s_f_pauseResume = false;
            ps_ptr<char> fp(hit.pathOrUrl.c_str());
            stopSong();
            connecttoFS("SD_MMC", fp);
            showHome();
        } else if (hit.source == 1) { // DLNA / LAN audio track
            m_mediaMode     = true;
            m_dlnaPlaying   = true;
            m_curMediaIdx   = -1;
            m_curMediaName  = hit.title;
            m_curMediaPath  = hit.pathOrUrl;
            m_userPaused    = false;
            s_f_pauseResume = false;
            const auto& items = dlna.getBrowseResult();
            for (size_t i = 0; i < items.size(); i++) {
                if (items[i].isAudio && items[i].itemURL.valid() && items[i].itemURL.equals(hit.pathOrUrl.c_str())) {
                    m_curMediaIdx = (int32_t)i;
                    break;
                }
            }
            ps_ptr<char> url(hit.pathOrUrl.c_str());
            stopSong();
            connecttohost(url);
            showHome();
        } else if (hit.source == 2) { // DLNA / LAN server
            const auto& srvs = dlna.getServer();
            if (hit.dlnaSrvIdx >= 0 && (size_t)hit.dlnaSrvIdx < srvs.size()) {
                m_dlnaStack.clear();
                const char* fn = srvs[hit.dlnaSrvIdx].friendlyName.valid() ? srvs[hit.dlnaSrvIdx].friendlyName.c_get() : "Media Server";
                m_dlnaStack.push_back({"0", fn});
                requestDlnaBrowse(hit.dlnaSrvIdx, "0");
                showPage(PAGE_DLNA);
            } else {
                showDlna();
            }
        }
    }

    void drawSearchInputBoxLocked(bool fullBox = false) {
        if (fullBox) {
            drawWell3D(14, 56, 540, 44, 12, C_WELL, m_mediaMode ? C_GOLD : C_CYAN);
            drawBtn3D(564, 56, 106, 44, 12, C_RED_DK, C_RED);
            getTFT().setFontSize(18);
            getTFT().setTextColor(C_TEXT);
            getTFT().writeText("CLEAR", 564, 56, 106, 44, HAlign::Center, VAlign::Middle, true, false);
            drawBtn3D(680, 56, 106, 44, 12, C_GREEN_DK, C_GREEN);
            getTFT().setTextColor(C_GREEN);
            getTFT().writeText("GO >", 680, 56, 106, 44, HAlign::Center, VAlign::Middle, true, false);
        }
        const std::string& q = activeSearchQuery();
        ps_ptr<char> disp;
        uint16_t txtCol;
        if (!q.empty()) {
            disp.assignf("{}_", q.c_str());
            txtCol = C_GOLD;
        } else {
            disp.assign(m_mediaMode ? "Search SD Media & DLNA / LAN..." : "Type station, language or country...");
            txtCol = C_MUTED;
        }
        bool off = getTFT().setRenderTarget(2);
        getTFT().fillRect(26, 59, 516, 38, C_WELL);
        getTFT().setFontSize(25);
        getTFT().setTextColor(txtCol);
        getTFT().writeText(clipText(disp.c_get(), 512), 26, 59, 516, 38, HAlign::Left, VAlign::Middle, true, false);
        if (off) {
            getTFT().setRenderTarget(0);
            getTFT().copyFramebuffer(2, FB_VISIBLE, 26, 59, 516, 38, true);
        }
    }

    void drawSearchPageLocked(bool fullPage = true) {
        if (m_searchView == SVIEW_KBD) {
            getTFT().fillRect(0, 50, 800, 354, C_BG);
            memset(m_listSlotKind, 0, sizeof(m_listSlotKind));
            m_listMsgShown = false;
            m_lastPgPrev   = -1;
            m_lastPgNext   = -1;
            drawSearchInputBoxLocked(true);
            for (int r = 0; r < 4; r++) {
                const char* rowStr = kKbdRows[r];
                int         len    = (int)strlen(rowStr);
                int16_t     keyW = 70, keyH = 54, gap = 6;
                int16_t     rowW   = len * keyW + (len - 1) * gap;
                int16_t     startX = (800 - rowW) / 2;
                int16_t     ky     = 110 + r * 60;
                for (int c = 0; c < len; c++) {
                    int16_t kx = startX + c * (keyW + gap);
                    drawBtn3D(kx, ky, keyW, keyH, 10, C_CARD_HI, C_BORDER);
                    char ch[2] = {rowStr[c], '\0'};
                    getTFT().setFontSize(25);
                    getTFT().setTextColor(C_TEXT);
                    getTFT().writeText(ch, kx, ky, keyW, keyH, HAlign::Center, VAlign::Middle, true, false);
                }
            }
            drawBtn3D(160, 352, 340, 46, 10, C_CARD_HI, C_BORDER);
            getTFT().setFontSize(21);
            getTFT().setTextColor(C_TEXT);
            getTFT().writeText("SPACE", 160, 352, 340, 46, HAlign::Center, VAlign::Middle, true, false);
            drawBtn3D(512, 352, 160, 46, 10, C_AMBER_DK, C_AMBER);
            getTFT().setTextColor(C_GOLD);
            getTFT().writeText("<- DEL", 512, 352, 160, 46, HAlign::Center, VAlign::Middle, true, false);
            return;
        }
        if (fullPage) {
            getTFT().fillRect(0, 50, 800, 354, C_BG);
            memset(m_listSlotKind, 0, sizeof(m_listSlotKind));
            m_listMsgShown = false;
            m_lastPgPrev   = -1;
            m_lastPgNext   = -1;
            drawBtn3D(14, 56, 144, 38, 10, C_CARD_HI, C_AMBER);
            getTFT().setFontSize(18);
            getTFT().setTextColor(C_GOLD);
            getTFT().writeText("< KEYBOARD", 14, 56, 144, 38, HAlign::Center, VAlign::Middle, true, false);
            ps_ptr<char> hdr;
            if (m_mediaMode) hdr.assignf("MEDIA: \"{}\" ({})", m_mediaSearchQuery.c_str(), (unsigned)m_mediaSearchHits.size());
            else if (m_searchHits.size() >= 500) hdr.assignf("SEARCH: \"{}\" (500+)", m_searchQuery.c_str());
            else hdr.assignf("SEARCH: \"{}\" ({})", m_searchQuery.c_str(), (unsigned)m_searchHits.size());
            getTFT().setFontSize(25);
            getTFT().setTextColor(C_CYAN);
            getTFT().writeText(clipText(hdr.c_get(), 600), 170, 56, 610, 38, HAlign::Left, VAlign::Middle, true, false);
        }
        if (m_mediaMode) {
            size_t total = m_mediaSearchHits.size();
            if (total == 0) {
                if (!fullPage) {
                    getTFT().fillRect(14, 104, 772, 236, C_BG);
                    memset(m_listSlotKind, 0, sizeof(m_listSlotKind));
                }
                getTFT().setFontSize(25);
                getTFT().setTextColor(C_GOLD);
                getTFT().writeText("No SD / DLNA media matched. Tap < KEYBOARD.", 30, 178, 740, 40, HAlign::Center, VAlign::Middle, true, false);
                if (m_dlnaCache.empty()) {
                    getTFT().setFontSize(18);
                    getTFT().setTextColor(C_MUTED);
                    getTFT().writeText("Tip: Open DLNA LAN once to index server folders for search.", 30, 224, 740, 32, HAlign::Center, VAlign::Middle, true, false);
                }
                m_listMsgShown = true;
            } else {
                if (m_listMsgShown) {
                    getTFT().fillRect(14, 104, 772, 236, C_BG);
                    memset(m_listSlotKind, 0, sizeof(m_listSlotKind));
                    m_listMsgShown = false;
                }
                for (uint8_t r = 0; r < 4; r++) {
                    size_t  idx = m_mediaSearchPageStart + r;
                    int16_t ry  = 104 + r * 60;
                    if (idx >= total) {
                        if (m_listSlotKind[r] != 0) {
                            getTFT().fillRect(14, ry, 772, 52, C_BG);
                            m_listSlotKind[r] = 0;
                        }
                        continue;
                    }
                    const auto& hit   = m_mediaSearchHits[idx];
                    bool        isCur = (hit.source != 2 && !m_curMediaPath.empty() && hit.pathOrUrl == m_curMediaPath);
                    uint8_t     want  = isCur ? 2 : 1;
                    uint16_t    bgCol = isCur ? C_CARD_HI : C_CARD;
                    if (m_listSlotKind[r] != want) {
                        drawCard3D(14, ry, 772, 52, 12, bgCol, isCur ? C_CYAN : C_BORDER);
                        m_listSlotKind[r] = want;
                    }
                    ps_ptr<char> leftTxt;
                    leftTxt.assignf("{}. {}", (unsigned)(idx + 1), hit.title.c_str());
                    ps_ptr<char> tagUp;
                    tagUp.assign(hit.tag.c_str());
                    tagUp = toUpperCopy(tagUp);
                    ps_ptr<char> tag;
                    tag.assignf("[{}]", tagUp);
                    uint16_t tagCol = (hit.source == 0) ? C_CYAN : ((hit.source == 1) ? C_GOLD : C_GREEN);
                    bool off = getTFT().setRenderTarget(2);
                    getTFT().fillRect(26, ry + 4, 748, 44, bgCol);
                    getTFT().setFontSize(25);
                    getTFT().setTextColor(isCur ? C_CYAN : C_TEXT);
                    getTFT().writeText(clipText(leftTxt.c_get(), 536), 28, ry + 4, 544, 44, HAlign::Left, VAlign::Middle, true, false);
                    getTFT().setFontSize(18);
                    getTFT().setTextColor(tagCol);
                    getTFT().writeText(clipText(tag.c_get(), 192), 580, ry + 4, 194, 44, HAlign::Right, VAlign::Middle, true, false);
                    if (off) {
                        getTFT().setRenderTarget(0);
                        getTFT().copyFramebuffer(2, FB_VISIBLE, 26, (uint16_t)(ry + 4), 748, 44, true);
                    }
                }
            }
            drawPagingBarLocked(m_mediaSearchPageStart, 4, (uint32_t)total, "MEDIA RESULTS", fullPage);
        } else {
            size_t total = m_searchHits.size();
            if (total == 0) {
                if (!fullPage) {
                    getTFT().fillRect(14, 104, 772, 236, C_BG);
                    memset(m_listSlotKind, 0, sizeof(m_listSlotKind));
                }
                getTFT().setFontSize(25);
                getTFT().setTextColor(C_GOLD);
                getTFT().writeText("No stations matched. Tap < KEYBOARD to retry.", 30, 190, 740, 48, HAlign::Center, VAlign::Middle, true, false);
                m_listMsgShown = true;
            } else {
                if (m_listMsgShown) {
                    getTFT().fillRect(14, 104, 772, 236, C_BG);
                    memset(m_listSlotKind, 0, sizeof(m_listSlotKind));
                    m_listMsgShown = false;
                }
                for (uint8_t r = 0; r < 4; r++) {
                    size_t  idx = m_searchPageStart + r;
                    int16_t ry  = 104 + r * 60;
                    if (idx >= total) {
                        if (m_listSlotKind[r] != 0) {
                            getTFT().fillRect(14, ry, 772, 52, C_BG);
                            m_listSlotKind[r] = 0;
                        }
                        continue;
                    }
                    bool     isCur = (!m_mediaMode && s_stationFile.equals(m_searchHits[idx].filePath.c_str()) && m_searchHits[idx].staNr == s_cur_station);
                    uint8_t  want  = isCur ? 2 : 1;
                    uint16_t bgCol = isCur ? C_CARD_HI : C_CARD;
                    if (m_listSlotKind[r] != want) {
                        drawCard3D(14, ry, 772, 52, 12, bgCol, isCur ? C_CYAN : C_BORDER);
                        m_listSlotKind[r] = want;
                    }
                    ps_ptr<char> grpUp;
                    grpUp.assign(m_searchHits[idx].groupName.c_str());
                    grpUp = displayGroupUpper(grpUp);
                    ps_ptr<char> hitFb, hitDisp, leftTxt;
                    hitFb.assignf("[{}] Station #{}", grpUp.c_get(), (unsigned)m_searchHits[idx].staNr);
                    hitDisp = sanitizeDisplayText(m_searchHits[idx].stationName.c_str(), hitFb.c_get());
                    leftTxt.assignf("{}. {}", (unsigned)(idx + 1), hitDisp.c_get());
                    getTFT().setFontSize(25);
                    ps_ptr<char> clipped = clipText(leftTxt.c_get(), isCur ? 496 : 536);
                    uint16_t     tw      = isCur ? measureTextWidth(clipped.c_get()) : 0;
                    ps_ptr<char> tag;
                    tag.assignf("[{}]", grpUp);
                    bool off = getTFT().setRenderTarget(2);
                    getTFT().fillRect(26, ry + 4, 748, 44, bgCol);
                    getTFT().setFontSize(25);
                    getTFT().setTextColor(isCur ? C_CYAN : C_TEXT);
                    getTFT().writeText(clipped, 28, ry + 4, isCur ? 502 : 544, 44, HAlign::Left, VAlign::Middle, true, false);
                    getTFT().setFontSize(18);
                    getTFT().setTextColor(C_GOLD);
                    getTFT().writeText(clipText(tag.c_get(), 192), 580, ry + 4, 194, 44, HAlign::Right, VAlign::Middle, true, false);
                    if (off) {
                        getTFT().setRenderTarget(0);
                        getTFT().copyFramebuffer(2, FB_VISIBLE, 26, (uint16_t)(ry + 4), 748, 44, true);
                    }
                    if (isCur) {
                        int16_t icx = std::min<int16_t>((int16_t)(28 + tw + 24), (int16_t)554);
                        drawIconBroadcastTower(icx, ry + 26, C_LGREEN, C_GREEN, false);
                    }
                }
            }
            drawPagingBarLocked(m_searchPageStart, 4, (uint32_t)total, "RESULTS", fullPage);
        }
    }
// ==================== END OF PART 3 OF 6 ====================
// ==================== PART 4 OF 6 ====================
    // =========================================================================
    // PAGE 5 — CALIBRATED RADIO UI VECTOR-ICON SETTINGS HUB (2x4 Tiles)
    // =========================================================================
    void drawSubHeaderLocked(const char* backLbl, const char* title, const char* rightLbl, uint16_t rightFill, uint16_t rightBdr, uint16_t rightTxt) {
        getTFT().fillRect(0, 50, 800, 354, C_BG);
        drawBtn3D(12, 56, 134, 40, 12, C_CARD_HI, C_BORDER);
        getTFT().setFontSize(18);
        getTFT().setTextColor(C_TEXT);
        getTFT().writeText(backLbl, 12, 56, 134, 40, HAlign::Center, VAlign::Middle, true, false);

        getTFT().setFontSize(25);
        getTFT().setTextColor(C_GOLD);
        getTFT().writeText(clipText(title, 470), 158, 56, 476, 40, HAlign::Left, VAlign::Middle, true, false);

        if (rightLbl && rightLbl[0]) {
            drawBtn3D(646, 56, 142, 40, 12, rightFill, rightBdr);
            getTFT().setFontSize(18);
            getTFT().setTextColor(rightTxt);
            getTFT().writeText(rightLbl, 646, 56, 142, 40, HAlign::Center, VAlign::Middle, true, false);
        }
    }

    void drawSettingsHubLocked() {
        drawSubHeaderLocked("< HOME", "Settings", "STANDBY", C_AMBER_DK, C_AMBER, C_GOLD);

        struct TileDef { const char* title; const char* sub; uint16_t badgeFill; uint16_t subCol; };
        ps_ptr<char> wifiSub = WiFi.isConnected() ? s_myIP : ps_ptr<char>("Offline");
        ps_ptr<char> btSub   = s_bt_emitter.found ? (s_bt_emitter.connect ? ps_ptr<char>("Connected") : ps_ptr<char>("Ready"))
                                                  : ps_ptr<char>("Upgrade Ready");
        ps_ptr<char> slpSub;
        if (s_sleeptime > 0) slpSub.assignf("OFF in {}m", s_sleeptime);
        else                 slpSub.assign("Alarm & Timer");

        TileDef tiles[8] = {
            {"Wi-Fi",         wifiSub.c_get(),   0x14A7, C_GREEN},  // Deep natural emerald
            {"Audio & EQ",    "Bass / Mid / Tr", 0x5214, C_PURPLE}, // Studio plum-violet
            {"Display",       "Bright & Meters", 0xB422, C_GOLD},   // Warm ochre-gold
            {"Bluetooth",     btSub.c_get(),     0x1357, C_CYAN},   // Calibrated acoustic blue
            {"Media / DLNA",  "/Media & LAN",    0xA322, C_AMBER},  // Warm copper
            {"Alarm & Sleep", slpSub.c_get(),    0x1451, C_CYAN},   // Studio teal
            {"Weather",       "Clock & Saver",   0x1C36, C_CYAN},   // Deep sky-steel
            {"System & Sync", "Info & Sync",     0x2B15, C_CYAN}    // Slate indigo
        };

        for (uint8_t i = 0; i < 8; i++) {
            int16_t tx = 12 + (i % 4) * 197;
            int16_t ty = 106 + (i / 4) * 150;
            int16_t cx = tx + 92;
            drawCard3D(tx, ty, 185, 140, 18, C_CARD, C_BORDER);

            int16_t icx = cx, icy = ty + 42;
            getTFT().fillCircle(icx + 2, icy + 3, 34, 0x0000);
            getTFT().fillCircle(icx, icy, 34, 0x39E7);
            getTFT().drawCircle(icx, icy, 34, 0x73AE);
            getTFT().fillCircle(icx, icy, 30, tiles[i].badgeFill);
            getTFT().drawCircle(icx, icy, 30, 0x2104);

            if      (i == 0) drawIconWifi(icx, icy, C_TEXT, 0x0A84, 3, true);
            else if (i == 1) drawIconEq(icx, icy, C_TEXT, 0x9CD3);
            else if (i == 2) drawIconSun(icx, icy, C_TEXT);
            else if (i == 3) drawIconBluetooth(icx, icy, C_TEXT, 16);
            else if (i == 4) drawIconFolder(icx, icy, C_TEXT, true);
            else if (i == 5) drawIconClock(icx, icy, C_TEXT, tiles[i].badgeFill);
            else if (i == 6) drawIconWeather(icx, icy, C_TEXT);
            else if (i == 7) drawIconSync(icx, icy, C_TEXT, tiles[i].badgeFill);

            getTFT().setFontSize(25);
            getTFT().setTextColor(C_TEXT);
            getTFT().writeText(clipText(tiles[i].title, 172), tx + 6, ty + 80, 173, 28, HAlign::Center, VAlign::Middle, true, false);

            getTFT().setFontSize(18);
            getTFT().setTextColor(tiles[i].subCol);
            getTFT().writeText(clipText(tiles[i].sub, 172), tx + 6, ty + 110, 173, 24, HAlign::Center, VAlign::Middle, true, false);
        }
    }

    // =========================================================================
    // PAGE 6 — NATIVE AUDIO & 3-BAND EQ
    // =========================================================================
    int16_t m_lastEqVal[4]     = {999, 999, 999, 999};
    int16_t m_lastEqKnobX[4]   = {-1, -1, -1, -1};
    int8_t  m_lastEqBtnState   = -1;

    bool isEqFlat() const {
        return (s_tone.LP == 0 && s_tone.BP == 0 && s_tone.HP == 0 && s_tone.BAL == 0);
    }

    bool isEqUser() const {
        return !isEqFlat() &&
               (s_tone.LP == s_userTone.LP && s_tone.BP == s_userTone.BP &&
                s_tone.HP == s_userTone.HP && s_tone.BAL == s_userTone.BAL);
    }

    void drawEqHeaderButtonsLocked(bool force = true) {
        bool   flatAct = isEqFlat();
        bool   userAct = isEqUser();
        int8_t state   = flatAct ? 2 : (userAct ? 1 : 0);
        if (!force && state == m_lastEqBtnState) return;
        m_lastEqBtnState = state;

        drawBtn3D(504, 56, 134, 40, 12, userAct ? C_BLUE_DK : C_CARD_HI, userAct ? C_CYAN : C_BORDER);
        getTFT().setFontSize(18);
        getTFT().setTextColor(userAct ? C_CYAN : C_TEXT);
        getTFT().writeText("USER", 504, 56, 134, 40, HAlign::Center, VAlign::Middle, true, false);

        drawBtn3D(646, 56, 142, 40, 12, flatAct ? C_AMBER_DK : C_CARD_HI, flatAct ? C_GOLD : C_BORDER);
        getTFT().setFontSize(18);
        getTFT().setTextColor(flatAct ? C_GOLD : C_TEXT);
        getTFT().writeText("FLAT", 646, 56, 142, 40, HAlign::Center, VAlign::Middle, true, false);
    }

    void drawEqRowLocked(uint8_t idx, bool fullRow = true) {
        static constexpr const char* kLbl[4] = {"BASS", "MID", "TREBLE", "BALANCE"};
        int16_t minV = (idx == 3) ? -16 : -12;
        int16_t maxV = (idx == 3) ?  16 :  12;
        int16_t val  = (idx == 0) ? s_tone.LP : ((idx == 1) ? s_tone.BP : ((idx == 2) ? s_tone.HP : s_tone.BAL));
        int16_t cy   = EQ_ROW_Y[idx];

        if (!fullRow && val == m_lastEqVal[idx]) return;

        int16_t midX  = EQ_TRK_X + EQ_TRK_W / 2;
        int16_t knobX = EQ_TRK_X + (int16_t)(((int32_t)(val - minV) * EQ_TRK_W) / (maxV - minV));

        if (fullRow) {
            m_lastEqKnobX[idx] = -1;
            getTFT().fillRect(22, cy - 22, 756, 44, C_CARD);
            getTFT().setFontSize(21);
            getTFT().setTextColor(C_TEXT);
            getTFT().writeText(kLbl[idx], 28, cy - 16, 120, 32, HAlign::Left, VAlign::Middle, true, false);
        } else if (m_lastEqKnobX[idx] >= 0) {
            getTFT().fillRect(m_lastEqKnobX[idx] - 14, cy - 14, 29, 29, C_CARD);
        }

        // Clear and redraw right-hand value box before painting track/knob
        getTFT().fillRect(665, cy - 16, 110, 32, C_CARD);
        ps_ptr<char> vStr;
        if (idx == 3) {
            if (val == 0)     vStr.assign("Center");
            else if (val > 0) vStr.assignf("R +{}", val);
            else              vStr.assignf("L {}", val);
        } else if (val > 0)   vStr.assignf("+{} dB", val);
        else                  vStr.assignf("{} dB", val);
        getTFT().setFontSize(21);
        getTFT().setTextColor(C_GOLD);
        getTFT().writeText(vStr, EQ_TRK_X + EQ_TRK_W + 10, cy - 16, 114, 32, HAlign::Right, VAlign::Middle, true, false);

        int16_t ty = cy - EQ_TRK_H / 2;
        int16_t inL = EQ_TRK_X + 7;
        int16_t inR = EQ_TRK_X + EQ_TRK_W - 7;
        int16_t kc = std::clamp<int16_t>(knobX, inL, inR);
        getTFT().fillRoundRect(EQ_TRK_X, ty, 14, EQ_TRK_H, 7,
            (knobX < inL) ? C_AMBER : C_TRACK_BG);
        getTFT().fillRoundRect(EQ_TRK_X + EQ_TRK_W - 14, ty, 14, EQ_TRK_H, 7,
            (knobX > inR) ? C_VOL_FILL : C_TRACK_BG);
        if (kc < midX) {
            if (kc > inL) getTFT().fillRect(inL, ty, kc - inL, EQ_TRK_H, C_TRACK_BG);
            getTFT().fillRect(kc, ty, midX - kc, EQ_TRK_H, C_AMBER);
            getTFT().fillRect(midX, ty, inR - midX, EQ_TRK_H, C_TRACK_BG);
        } else if (kc > midX) {
            getTFT().fillRect(inL, ty, midX - inL, EQ_TRK_H, C_TRACK_BG);
            getTFT().fillRect(midX, ty, kc - midX, EQ_TRK_H, C_VOL_FILL);
            if (inR > kc) getTFT().fillRect(kc, ty, inR - kc, EQ_TRK_H, C_TRACK_BG);
        } else {
            getTFT().fillRect(inL, ty, inR - inL, EQ_TRK_H, C_TRACK_BG);
        }
        getTFT().drawRoundRect(EQ_TRK_X, ty, EQ_TRK_W, EQ_TRK_H, 7, C_BORDER);
        getTFT().drawLine(midX, cy - 14, midX, cy + 14, C_MUTED);
        drawKnob3D(knobX, cy, (val < 0) ? C_AMBER : ((val > 0) ? C_CYAN : 0x5ACB));

        m_lastEqVal[idx]   = val;
        m_lastEqKnobX[idx] = knobX;
    }

    void drawEqPageLocked() {
        m_lastEqBtnState = -1;
        drawSubHeaderLocked("< SETTINGS", "Audio & 3-Band EQ", "", 0, 0, 0);
        drawEqHeaderButtonsLocked(true);
        drawCard3D(12, 106, 776, 292, 14, C_CARD, C_BORDER);
        for (uint8_t i = 0; i < 4; i++) drawEqRowLocked(i, true);
    }
    // =========================================================================
    // PAGE 7 — NATIVE DISPLAY, METERS & VOICE
    // =========================================================================
    uint8_t m_lastDrawnBright    = 255;
    uint8_t m_lastDrawnBrightPct = 255;
    int16_t m_lastBrightKnobX    = -1;

    void drawBrightBarLocked(bool fullCard = true) {
        uint8_t br    = std::clamp<uint8_t>(s_brightness, 20, 255);
        uint8_t pct   = (uint8_t)(((uint32_t)br * 100UL) / 255UL);
        int16_t fillW = (int16_t)(((int32_t)(br - 20) * BR_TRK_W) / (255 - 20));
        int16_t knobX = BR_TRK_X + fillW;

        if (!fullCard && br == m_lastDrawnBright) {
            return;
        }

        if (fullCard) {
            m_lastBrightKnobX    = -1;
            m_lastDrawnBrightPct = 255;
            getTFT().fillRect(162, 122, 612, 52, C_CARD);
            getTFT().fillRoundRect(BR_TRK_X, BR_TRK_Y - BR_TRK_H / 2, BR_TRK_W, BR_TRK_H, 7, C_TRACK_BG);
            if (fillW > 3) {
                getTFT().fillRoundRect(BR_TRK_X, BR_TRK_Y - BR_TRK_H / 2, fillW, BR_TRK_H, 7, C_AMBER);
            }
        } else {
            if (m_lastBrightKnobX >= 0) {
                getTFT().fillRect(m_lastBrightKnobX - 14, BR_TRK_Y - 14, 29, 29, C_CARD);
            }
            int16_t remW     = BR_TRK_W - fillW;
            int16_t midSplit = std::clamp<int16_t>(knobX, BR_TRK_X + 7, BR_TRK_X + BR_TRK_W - 7);
            getTFT().fillRoundRect(BR_TRK_X, BR_TRK_Y - BR_TRK_H / 2, 14, BR_TRK_H, 7, (fillW >= 7) ? C_AMBER : C_TRACK_BG);
            getTFT().fillRoundRect(BR_TRK_X + BR_TRK_W - 14, BR_TRK_Y - BR_TRK_H / 2, 14, BR_TRK_H, 7, (remW >= 7) ? C_TRACK_BG : C_AMBER);
            if (midSplit > BR_TRK_X + 7) {
                getTFT().fillRect(BR_TRK_X + 7, BR_TRK_Y - BR_TRK_H / 2, midSplit - (BR_TRK_X + 7), BR_TRK_H, C_AMBER);
            }
            if (midSplit < BR_TRK_X + BR_TRK_W - 7) {
                getTFT().fillRect(midSplit, BR_TRK_Y - BR_TRK_H / 2, (BR_TRK_X + BR_TRK_W - 7) - midSplit, BR_TRK_H, C_TRACK_BG);
            }
        }

        if (fillW > 12) getTFT().fillRect(BR_TRK_X + 6, BR_TRK_Y - BR_TRK_H / 2 + 2, fillW - 10, 2, C_GOLD);
        getTFT().drawRoundRect(BR_TRK_X, BR_TRK_Y - BR_TRK_H / 2, BR_TRK_W, BR_TRK_H, 7, C_BORDER);
        drawKnob3D(knobX, BR_TRK_Y, C_GOLD);

        if (fullCard || pct != m_lastDrawnBrightPct) {
            getTFT().fillRect(BR_TRK_X + BR_TRK_W + 14, BR_TRK_Y - 16, 88, 32, C_CARD);
            ps_ptr<char> bTxt;
            bTxt.assignf("{}%", pct);
            getTFT().setFontSize(21);
            getTFT().setTextColor(C_GOLD);
            getTFT().writeText(bTxt, BR_TRK_X + BR_TRK_W + 14, BR_TRK_Y - 14, 86, 28, HAlign::Right, VAlign::Middle, true, false);
            m_lastDrawnBrightPct = pct;
        }

        m_lastDrawnBright = br;
        m_lastBrightKnobX = knobX;
    }

    void drawToggleCardLocked(int16_t x, int16_t y, int16_t w, int16_t h, const char* title, const char* sub, bool on) {
        drawCard3D(x, y, w, h, 14, on ? C_CARD_HI : C_CARD, on ? C_CYAN : C_BORDER);
        getTFT().setFontSize(21);
        getTFT().setTextColor(C_TEXT);
        getTFT().writeText(clipText(title, w - 114), x + 18, y + 14, w - 110, 30, HAlign::Left, VAlign::Middle, true, false);
        getTFT().setFontSize(16);
        getTFT().setTextColor(C_MUTED);
        getTFT().writeText(clipText(sub, w - 114), x + 18, y + 48, w - 110, 24, HAlign::Left, VAlign::Middle, true, false);

        if (on) drawBtn3D(x + w - 88, y + (h - 40) / 2, 72, 40, 20, C_GREEN_DK, C_GREEN);
        else    drawWell3D(x + w - 88, y + (h - 40) / 2, 72, 40, 20, C_WELL, C_BORDER);
        getTFT().setFontSize(18);
        getTFT().setTextColor(on ? C_GREEN : C_MUTED);
        getTFT().writeText(on ? "ON" : "OFF", x + w - 88, y + (h - 40) / 2, 72, 40, HAlign::Center, VAlign::Middle, true, false);
    }

    void drawDisplayPageLocked() {
        drawSubHeaderLocked("< SETTINGS", "Display, Meters & Voice", "", 0, 0, 0);
        drawCard3D(12, 106, 776, 82, 14, C_CARD, C_BORDER);
        getTFT().setFontSize(21);
        getTFT().setTextColor(C_TEXT);
        getTFT().writeText("Brightness", 28, 134, 130, 30, HAlign::Left, VAlign::Middle, true, false);
        drawBrightBarLocked();

        drawToggleCardLocked(12,  200, 382, 92, "VU Meter (2-Band)",  "L/R bars on Home right",     s_f_vu_meter_enabled);
        drawToggleCardLocked(406, 200, 382, 92, "Spectrum (15-Band)", "FFT bars on Home center",    s_f_spectrum_enabled);
        drawToggleCardLocked(12,  304, 382, 92, "Hourly Time Speak",  "Voice chime every hour",     s_f_timeAnnouncement);
        drawToggleCardLocked(406, 304, 382, 92, "SD Audio Recorder",  "Saves to /Media/Recordings", s_f_recording);
    }

    // =========================================================================
    // PAGE 8 — NATIVE ALARM CLOCK & SLEEP / OFF TIMER
    // =========================================================================
    void drawAlarmToggleLocked() {
        bool almOn = (s_alarmdays != 0);
        getTFT().fillRect(334, 116, 86, 39, C_CARD);
        if (almOn) drawBtn3D(334, 116, 84, 36, 18, C_GREEN_DK, C_GREEN);
        else       drawWell3D(334, 116, 84, 36, 18, C_WELL, C_BORDER);
        getTFT().setFontSize(18);
        getTFT().setTextColor(almOn ? C_GREEN : C_MUTED);
        getTFT().writeText(almOn ? "ON" : "OFF", 334, 116, 84, 36, HAlign::Center, VAlign::Middle, true, false);
    }

    void drawAlarmTimeLocked() {
        bool    almOn  = (s_alarmdays != 0);
        int16_t refMin = s_alarmtime[1];
        for (uint8_t d = 0; d < 7; d++) {
            if (s_alarmdays & (1 << d)) { refMin = s_alarmtime[d]; break; }
        }
        uint8_t ah = (uint8_t)((refMin / 60) % 24);
        uint8_t am = (uint8_t)(refMin % 60);

        drawWell3D(40, 210, 350, 54, 12, C_WELL, almOn ? C_CYAN : C_BORDER);
        ps_ptr<char> tStr;
        tStr.assignf("{:02} : {:02}", ah, am);
        getTFT().setFontSize(43);
        getTFT().setTextColor(almOn ? C_CYAN : C_MUTED);
        getTFT().writeText(tStr, 40, 210, 350, 54, HAlign::Center, VAlign::Middle, true, false);
    }

    void drawAlarmDayLocked(uint8_t d) {
        if (d >= 7) return;
        static constexpr const char* kDay[7] = {"Su", "Mo", "Tu", "We", "Th", "Fr", "Sa"};
        int16_t dx = 26 + d * 57;
        bool    en = (s_alarmdays & (1 << d)) != 0;
        getTFT().fillRect(dx, 330, 52, 51, C_CARD);
        if (en) drawBtn3D(dx, 330, 50, 48, 10, C_BLUE_DK, C_CYAN);
        else    drawWell3D(dx, 330, 50, 48, 10, C_WELL, C_BORDER);
        getTFT().setFontSize(18);
        getTFT().setTextColor(en ? C_TEXT : C_MUTED);
        getTFT().writeText(kDay[d], dx, 330, 50, 48, HAlign::Center, VAlign::Middle, true, false);
    }

    void drawSleepStatusLocked() {
        getTFT().fillRect(468, 152, 300, 26, C_CARD);
        ps_ptr<char> slpTxt;
        if (s_sleeptime > 0) slpTxt.assignf("Active: {} min left", s_sleeptime);
        else                 slpTxt.assign("Timer is Off");
        getTFT().setFontSize(18);
        getTFT().setTextColor(s_sleeptime > 0 ? C_RED_HI : C_MUTED);
        getTFT().writeText(slpTxt, 468, 152, 300, 26, HAlign::Left, VAlign::Middle, true, false);
    }

    void drawSleepButtonLocked(uint8_t i) {
        if (i >= 6) return;
        static constexpr uint16_t    kMins[6] = {0, 15, 30, 45, 60, 90};
        static constexpr const char* kLbls[6] = {"OFF", "15 min", "30 min", "45 min", "60 min", "90 min"};
        int16_t px  = 468 + (i % 2) * 156;
        int16_t py  = 188 + (i / 2) * 66;
        bool    sel = (s_sleeptime == kMins[i]);
        drawBtn3D(px, py, 144, 54, 12, sel ? C_AMBER_DK : C_CARD_HI, sel ? C_GOLD : C_BORDER);
        getTFT().setFontSize(21);
        getTFT().setTextColor(sel ? C_GOLD : C_TEXT);
        getTFT().writeText(kLbls[i], px, py, 144, 54, HAlign::Center, VAlign::Middle, true, false);
    }

    void drawAlarmSleepPageLocked(bool fullPage = true) {
        if (fullPage) {
            drawSubHeaderLocked("< SETTINGS", "Alarm & Sleep Timer", "", 0, 0, 0);

            drawCard3D(12, 106, 424, 292, 14, C_CARD, C_BORDER);
            getTFT().setFontSize(21);
            getTFT().setTextColor(C_CYAN);
            getTFT().writeText("Alarm Clock", 30, 118, 220, 32, HAlign::Left, VAlign::Middle, true, false);

            drawBtn3D(74, 166, 92, 38, 10, C_CARD_HI, C_BORDER);
            getTFT().setFontSize(21);
            getTFT().setTextColor(C_TEXT);
            getTFT().writeText("H +", 74, 166, 92, 38, HAlign::Center, VAlign::Middle, true, false);

            drawBtn3D(262, 166, 92, 38, 10, C_CARD_HI, C_BORDER);
            getTFT().writeText("M +", 262, 166, 92, 38, HAlign::Center, VAlign::Middle, true, false);

            drawBtn3D(74, 270, 92, 38, 10, C_CARD_HI, C_BORDER);
            getTFT().setFontSize(21);
            getTFT().setTextColor(C_TEXT);
            getTFT().writeText("H -", 74, 270, 92, 38, HAlign::Center, VAlign::Middle, true, false);

            drawBtn3D(262, 270, 92, 38, 10, C_CARD_HI, C_BORDER);
            getTFT().writeText("M -", 262, 270, 92, 38, HAlign::Center, VAlign::Middle, true, false);

            drawCard3D(448, 106, 340, 292, 14, C_CARD, C_BORDER);
            getTFT().setFontSize(21);
            getTFT().setTextColor(C_GOLD);
            getTFT().writeText("Sleep / OFF Timer", 468, 118, 300, 32, HAlign::Left, VAlign::Middle, true, false);
        }

        drawAlarmToggleLocked();
        drawAlarmTimeLocked();
        for (uint8_t d = 0; d < 7; d++) drawAlarmDayLocked(d);

        drawSleepStatusLocked();
        for (uint8_t i = 0; i < 6; i++) drawSleepButtonLocked(i);
    }

    // =========================================================================
    // PAGE 9 - NATIVE WEATHER & SCREENSAVER SETTINGS (FLICKER-FREE)
    // =========================================================================
    void drawOpacitySliderLocked(bool fullCard = false) {
        uint8_t op    = std::clamp<uint8_t>(s_saver_opacity, 20, 100);
        int16_t fillW = (int16_t)(((int32_t)(op - 20) * OP_TRK_W) / (100 - 20));
        int16_t knobX = OP_TRK_X + fillW;

        if (!fullCard && op == m_lastDrawnOpacity && knobX == m_lastOpacityKnobX) {
            return;
        }

        if (fullCard) {
            m_lastOpacityKnobX = -1;
            m_lastDrawnOpacity = 255;
            getTFT().fillRect(374, 248, 404, 66, C_CARD);
            getTFT().setFontSize(18);
            getTFT().setTextColor(C_TEXT);
            getTFT().writeText("Saver Opacity", 382, 250, 220, 24, HAlign::Left, VAlign::Middle, true, false);
            getTFT().fillRoundRect(OP_TRK_X, OP_TRK_Y - OP_TRK_H / 2, OP_TRK_W, OP_TRK_H, 7, C_TRACK_BG);
            if (fillW > 3) {
                getTFT().fillRoundRect(OP_TRK_X, OP_TRK_Y - OP_TRK_H / 2, fillW, OP_TRK_H, 7, C_AMBER);
            }
        } else {
            if (m_lastOpacityKnobX >= 0) {
                getTFT().fillRect(m_lastOpacityKnobX - 14, OP_TRK_Y - 14, 29, 29, C_CARD);
            }
            int16_t remW     = OP_TRK_W - fillW;
            int16_t midSplit = std::clamp<int16_t>(knobX, OP_TRK_X + 7, OP_TRK_X + OP_TRK_W - 7);
            getTFT().fillRoundRect(OP_TRK_X, OP_TRK_Y - OP_TRK_H / 2, 14, OP_TRK_H, 7, (fillW >= 7) ? C_AMBER : C_TRACK_BG);
            getTFT().fillRoundRect(OP_TRK_X + OP_TRK_W - 14, OP_TRK_Y - OP_TRK_H / 2, 14, OP_TRK_H, 7, (remW >= 7) ? C_TRACK_BG : C_AMBER);
            if (midSplit > OP_TRK_X + 7) {
                getTFT().fillRect(OP_TRK_X + 7, OP_TRK_Y - OP_TRK_H / 2, midSplit - (OP_TRK_X + 7), OP_TRK_H, C_AMBER);
            }
            if (midSplit < OP_TRK_X + OP_TRK_W - 7) {
                getTFT().fillRect(midSplit, OP_TRK_Y - OP_TRK_H / 2, (OP_TRK_X + OP_TRK_W - 7) - midSplit, OP_TRK_H, C_TRACK_BG);
            }
        }

        if (fillW > 12) getTFT().fillRect(OP_TRK_X + 6, OP_TRK_Y - OP_TRK_H / 2 + 2, fillW - 10, 2, C_GOLD);
        getTFT().drawRoundRect(OP_TRK_X, OP_TRK_Y - OP_TRK_H / 2, OP_TRK_W, OP_TRK_H, 7, C_BORDER);
        drawKnob3D(knobX, OP_TRK_Y, C_GOLD);

        if (fullCard || op != m_lastDrawnOpacity) {
            getTFT().fillRect(680, 248, 88, 26, C_CARD);
            ps_ptr<char> opTxt;
            opTxt.assignf("{}%", op);
            getTFT().setFontSize(18);
            getTFT().setTextColor(C_GOLD);
            getTFT().writeText(opTxt, 680, 250, 86, 24, HAlign::Right, VAlign::Middle, true, false);
        }

        m_lastDrawnOpacity = op;
        m_lastOpacityKnobX = knobX;
    }

    void drawWeatherUnitAndTempLocked() {
        ps_ptr<char> tStr;
        bool isF = (s_temperature_unit == "F");
        if (cls_weather.hasCurrentTemp()) {
            float t = cls_weather.getCurrentTemp();
            if (isF) t = t * 1.8f + 32.0f;
            tStr.assignf("{:.1}°{}", t, isF ? "F" : "C");
        } else {
            tStr.assign("--°C");
        }
        drawWeatherTextBoxLocked(tStr.c_get(), 30, 154,
            300, 52, 43, C_GOLD, HAlign::Left);
        getTFT().setFontSize(21);
        ps_ptr<char> cc = clipText(
            cls_weather.getCityNameStr(), 290);
        drawWeatherTextBoxLocked(cc.c_get(), 30, 210,
            300, 30, 21, C_TEXT, HAlign::Left);
        if (!isF) {
            drawBtn3D(30, 250, 140, 42, 10, C_BLUE_DK, C_CYAN);
        } else {
            drawWell3D(30, 250, 140, 42, 10, C_WELL, C_BORDER);
            getTFT().fillRect(170, 250, 2, 45, C_CARD);
            getTFT().fillRect(30, 292, 142, 3, C_CARD);
        }
        getTFT().setFontSize(18);
        getTFT().setTextColor(!isF ? C_TEXT : C_MUTED);
        getTFT().writeText("Celsius °C", 30, 250, 140, 42,
            HAlign::Center, VAlign::Middle, true, false);
        if (isF) {
            drawBtn3D(184, 250, 140, 42, 10, C_BLUE_DK, C_CYAN);
        } else {
            drawWell3D(184, 250, 140, 42, 10, C_WELL, C_BORDER);
            getTFT().fillRect(324, 250, 2, 45, C_CARD);
            getTFT().fillRect(184, 292, 142, 3, C_CARD);
        }
        getTFT().setTextColor(isF ? C_TEXT : C_MUTED);
        getTFT().writeText("Fahr °F", 184, 250, 140, 42,
            HAlign::Center, VAlign::Middle, true, false);
    }

    void drawSaverTimeoutButtonLocked(uint8_t i) {
        if (i >= 6) return;
        static constexpr uint8_t     kSS[6]    = {0, 1, 3, 5, 10, 30};
        static constexpr const char* kSSLbl[6] = {"Off", "1m", "3m", "5m", "10m", "30m"};
        int16_t bx  = 382 + i * 65;
        bool    sel = (s_screensaver_min == kSS[i]);
        getTFT().fillRect(bx, 182, 61, 47, C_CARD);
        if (sel) drawBtn3D(bx, 182, 59, 44, 10, C_BLUE_DK, C_CYAN);
        else     drawWell3D(bx, 182, 59, 44, 10, C_WELL, C_BORDER);
        getTFT().setFontSize(18);
        getTFT().setTextColor(sel ? C_TEXT : C_MUTED);
        getTFT().writeText(kSSLbl[i], bx, 182, 59, 44, HAlign::Center, VAlign::Middle, true, false);
    }

    void drawWeatherSaverPageLocked(bool fullPage = true) {
        if (fullPage) {
            drawSubHeaderLocked("< SETTINGS", "Weather & Screensaver", "", 0, 0, 0);

            drawCard3D(12, 106, 336, 292, 14, C_CARD, C_BORDER);
            getTFT().setFontSize(21);
            getTFT().setTextColor(C_CYAN);
            getTFT().writeText("Open-Meteo Weather", 30, 118, 300, 30, HAlign::Left, VAlign::Middle, true, false);

            drawBtn3D(30, 316, 294, 62, 12, C_BLUE_DK, C_CYAN);
            getTFT().setFontSize(21);
            getTFT().setTextColor(C_TEXT);
            getTFT().writeText("Open Weather Clock", 30, 316, 294, 62, HAlign::Center, VAlign::Middle, true, false);

            drawCard3D(360, 106, 428, 292, 14, C_CARD, C_BORDER);
            getTFT().setFontSize(21);
            getTFT().setTextColor(C_CYAN);
            getTFT().writeText("Moving Clock Screensaver", 382, 118, 384, 30, HAlign::Left, VAlign::Middle, true, false);

            getTFT().setFontSize(18);
            getTFT().setTextColor(C_MUTED);
            getTFT().writeText("Idle Timeout:", 382, 152, 200, 24, HAlign::Left, VAlign::Middle, true, false);

            drawBtn3D(382, 322, 206, 56, 12, C_GREEN_DK, C_GREEN);
            getTFT().setFontSize(18);
            getTFT().setTextColor(C_GREEN);
            getTFT().writeText("Screensaver Now", 382, 322, 206, 56, HAlign::Center, VAlign::Middle, true, false);

            drawBtn3D(598, 322, 168, 56, 12, C_RED_DK, C_RED);
            getTFT().setFontSize(18);
            getTFT().setTextColor(C_RED_HI);
            getTFT().writeText("Display Off", 598, 322, 168, 56, HAlign::Center, VAlign::Middle, true, false);
        }

        drawWeatherUnitAndTempLocked();
        for (uint8_t i = 0; i < 6; i++) drawSaverTimeoutButtonLocked(i);
        drawOpacitySliderLocked(fullPage);
    }

    // =========================================================================
    // PAGE 10 - SYSTEM INFO, FLICKER-FREE SYNC + LAST SYNC TIMESTAMP & POWER
    // =========================================================================
    void drawCloudSyncBoxLocked(bool running, uint8_t phase) {
        getTFT().fillRect(686, 139, 92, 54, C_CARD);
        drawIconCloudSync(732, 166, running ? C_GREEN : C_CYAN,
                          C_GOLD, C_CARD, running ? phase : 0);
    }

    void drawCloudSyncArrowsStepLocked(uint8_t prevP,
                                       uint8_t nextP) {
        drawIconSyncArrows(732, 170, 10, C_CARD, prevP);
        drawIconSyncArrows(732, 170, 10, C_GOLD, nextP);
    }

    void drawSystemSyncCardLocked(bool fullCard) {
        static constexpr uint16_t C_LBL = 0x9CF3;
        bool         running = rbSync.isRunning();
        int64_t      ep      = rbSync.getLastSyncEpoch();
        uint32_t     srv     = rbSync.getServerStations();
        uint32_t     syn     = rbSync.getSyncedStations();
        ps_ptr<char> status  = rbSync.getStatus();
        if (!fullCard) {
            bool chg = (running != m_lastSyncRunning) ||
                       (ep != m_lastSyncEpoch) ||
                       (srv != m_lastSyncServer) ||
                       (syn != m_lastSyncSynced) ||
                       (!m_lastSyncStatus.valid() ||
                        !m_lastSyncStatus.equals(status));
            if (!chg) return;
        }
        bool flp = fullCard || (running != m_lastSyncRunning) ||
                   (ep != m_lastSyncEpoch) ||
                   (srv != m_lastSyncServer) ||
                   (syn != m_lastSyncSynced);
        m_lastSyncRunning = running;
        m_lastSyncEpoch   = ep;
        m_lastSyncServer  = srv;
        m_lastSyncSynced  = syn;
        m_lastSyncStatus  = status;
        if (flp) {
            drawCard3D(412, 106, 376, 158, 14, C_CARD,
                       running ? C_AMBER : C_BORDER);
            getTFT().setFontSize(18);
            getTFT().setTextColor(C_CYAN);
            getTFT().writeText("RADIO STATIONS SYNC", 420, 111,
                360, 22, HAlign::Center, VAlign::Middle,
                true, false);
            getTFT().fillRect(426, 136, 348, 1, C_BORDER);
            drawCloudSyncBoxLocked(running, m_syncAnimPhase);
            m_wasSyncAnim = running;

            ps_ptr<char> sVal, dVal, lVal;
            if (srv > 0 && syn > 0)
                sVal.assignf("{}  |  {}", (unsigned)srv, (unsigned)syn);
            else if (srv > 0)
                sVal.assignf("{}  |  --", (unsigned)srv);
            else
                sVal.assign("--  |  --");

            uint16_t cap = rbSync.getMaxPerCountry();
            if (cap == 0)
                dVal.assignf("{} ({}) | None",
                    (unsigned)m_totalStaCache, staMgnt.getGroupCount());
            else
                dVal.assignf("{} ({}) | {}/c",
                    (unsigned)m_totalStaCache, staMgnt.getGroupCount(), (unsigned)cap);

            lVal.assignf("{}", rbSync.getLastSyncText());

            const char*    kSyncLbls[4] = {"Server:", "Device:", "Last Sync:", "Status:"};
            const char*    kSyncVals[3] = {sVal.c_get(), dVal.c_get(), lVal.c_get()};
            const uint16_t kSyncCols[3] = {C_TEXT, C_TECH_TXT, C_GOLD};

            getTFT().setFontSize(16);
            for (uint8_t i = 0; i < 4; i++) {
                int16_t ry = 141 + (int16_t)i * 18;
                getTFT().setTextColor(C_LBL);
                getTFT().writeText(kSyncLbls[i], 426, ry, 86, 18,
                    HAlign::Left, VAlign::Middle, true, false);
                if (i < 3) {
                    getTFT().setTextColor(kSyncCols[i]);
                    getTFT().writeText(clipText(kSyncVals[i], 168),
                        514, ry, 170, 18, HAlign::Left,
                        VAlign::Middle, true, false);
                }
            }

            drawBtn3D(426, 218, 348, 38, 10,
                      running ? C_AMBER_DK : C_BLUE_DK,
                      running ? C_AMBER : C_CYAN);
            getTFT().setFontSize(18);
            getTFT().setTextColor(C_TEXT);
            getTFT().writeText(
                running ? "SYNCING..." : "SYNC STATIONS NOW",
                426, 218, 348, 38, HAlign::Center,
                VAlign::Middle, true, false);
        }
        bool stOff = getTFT().setRenderTarget(2);
        getTFT().fillRect(512, 195, 264, 18, C_CARD);
        getTFT().setFontSize(16);
        getTFT().setTextColor(running ? C_TECH_TXT : C_GREEN);
        getTFT().writeText(clipText(status.c_get(), 260),
            514, 195, 262, 18, HAlign::Left,
            VAlign::Middle, true, false);
        if (stOff) {
            getTFT().setRenderTarget(0);
            getTFT().copyFramebuffer(2, FB_VISIBLE,
                512, 195, 264, 18, true);
        }
    }

    void drawSystemPowerCardLocked() {
        drawCard3D(412, 274, 376, 124, 14, C_CARD, C_BORDER);
        getTFT().setFontSize(18);
        getTFT().setTextColor(C_GOLD);
        getTFT().writeText("POWER & RESET", 420, 279, 360, 22,
            HAlign::Center, VAlign::Middle, true, false);
        getTFT().fillRect(426, 304, 348, 1, C_BORDER);
        bool armed = (m_restartConfirmUntil > millis());
        drawBtn3D(426, 324, 166, 64, 12,
                  armed ? C_RED : C_AMBER_DK,
                  armed ? C_RED_HI : C_AMBER);
        getTFT().setFontSize(18);
        getTFT().setTextColor(C_TEXT);
        getTFT().writeText(armed ? "CONFIRM?" : "RESTART",
            426, 324, 166, 64, HAlign::Center,
            VAlign::Middle, true, false);
        drawBtn3D(608, 324, 166, 64, 12, C_RED_DK, C_RED);
        getTFT().setTextColor(C_RED_HI);
        getTFT().writeText("FACTORY RESET", 608, 324, 166, 64,
            HAlign::Center, VAlign::Middle, true, false);
    }
    void saveModalBgLocked(int16_t x, int16_t y, int16_t w, int16_t h) {
        if (x < 0) x = 0;
        if (y < 0) y = 0;
        if (x + w > 800) w = 800 - x;
        if (y + h > 480) h = 480 - y;
        m_modalBgX = x; m_modalBgY = y; m_modalBgW = w; m_modalBgH = h;
        getTFT().copyFramebuffer(FB_VISIBLE, FB_BACKGROUND, (uint16_t)x, (uint16_t)y, (uint16_t)w, (uint16_t)h);
        m_modalBgSaved = true;
    }

    void drawDevInfoModalLocked() {
        constexpr int16_t mx = 96, my = 124, mw = 608, mh = 240;
        constexpr uint16_t bx = 94, by = 122, bw = 614, bh = 247;
        saveModalBgLocked(bx, by, bw, bh);
        getTFT().copyFramebuffer(FB_VISIBLE, 2, bx, by, bw, bh);
        bool off = getTFT().setRenderTarget(2);
        drawModalFrame3D(mx, my, mw, mh, 14, C_CYAN);
        drawModalBtn3D(
            mx + 14, my + 12, mw - 28, 40, 10, C_BLUE_DK, C_CYAN);
        getTFT().setFontSize(25);
        getTFT().setTextColor(C_TEXT);
        getTFT().writeText("Developer Information",
            mx + 14, my + 12, mw - 28, 40,
            HAlign::Center, VAlign::Middle, true, false);
        getTFT().setFontSize(21);
        getTFT().setTextColor(C_TEXT);
        getTFT().writeText(
            "WebRadio OS Developed & Designed by Vijay Hibbare",
            mx + 14, my + 62, mw - 28, 30,
            HAlign::Center, VAlign::Middle, true, false);
        getTFT().setFontSize(18);
        getTFT().setTextColor(C_GREEN);
        getTFT().writeText(
            "For more Information, sales & service support contact email :",
            mx + 14, my + 98, mw - 28, 26,
            HAlign::Center, VAlign::Middle, true, false);
        getTFT().setFontSize(21);
        getTFT().setTextColor(C_GOLD);
        getTFT().writeText("vijay_hibbare@yahoo.co.in",
            mx + 14, my + 128, mw - 28, 30,
            HAlign::Center, VAlign::Middle, true, false);
        drawModalBtn3D(
            310, my + 174, 180, 46, 10, C_BLUE_DK, C_CYAN);
        getTFT().setFontSize(21);
        getTFT().setTextColor(C_TEXT);
        getTFT().writeText("CLOSE", 310, my + 174, 180, 46,
            HAlign::Center, VAlign::Middle, true, false);
        if (off) {
            getTFT().setRenderTarget(0);
            getTFT().copyFramebuffer(
                2, FB_VISIBLE, bx, by, bw, bh, true);
        }
    }

    void drawSyncNoticeModalLocked() {
        constexpr int16_t mx = 110, my = 104, mw = 580, mh = 248;
        constexpr uint16_t bx = 108, by = 102, bw = 586, bh = 255;
        saveModalBgLocked(bx, by, bw, bh);
        getTFT().copyFramebuffer(FB_VISIBLE, 2, bx, by, bw, bh);
        bool off = getTFT().setRenderTarget(2);
        drawModalFrame3D(mx, my, mw, mh, 16, m_syncNoticeAccent);
        uint16_t hdrFill = (m_syncNoticeAccent == C_RED) ? C_RED_DK :
            ((m_syncNoticeAccent == C_AMBER) ? C_AMBER_DK : C_BLUE_DK);
        drawModalBtn3D(
            mx + 14, my + 12, mw - 28, 42, 12,
            hdrFill, m_syncNoticeAccent);
        getTFT().setFontSize(25);
        getTFT().setTextColor(C_TEXT);
        getTFT().writeText(m_syncNoticeTitle.c_str(),
            mx + 14, my + 12, mw - 28, 42,
            HAlign::Center, VAlign::Middle, true, false);
        getTFT().setFontSize(21);
        getTFT().setTextColor(C_GOLD);
        getTFT().writeText(m_syncNoticeLine1.c_str(),
            mx + 16, my + 74, mw - 32, 36,
            HAlign::Center, VAlign::Middle, true, false);
        if (!m_syncNoticeLine2.empty()) {
            getTFT().setFontSize(18);
            getTFT().setTextColor(C_TEXT);
            getTFT().writeText(m_syncNoticeLine2.c_str(),
                mx + 16, my + 118, mw - 32, 34,
                HAlign::Center, VAlign::Middle, true, false);
        }
        constexpr int16_t okW = 190, okH = 48;
        constexpr int16_t okX = mx + (mw - okW) / 2;
        constexpr int16_t okY = my + mh - okH - 18;
        drawModalBtn3D(okX, okY, okW, okH, 12, C_BLUE_DK, C_CYAN);
        getTFT().setFontSize(21);
        getTFT().setTextColor(C_TEXT);
        getTFT().writeText("OK", okX, okY, okW, okH,
            HAlign::Center, VAlign::Middle, true, false);
        if (off) {
            getTFT().setRenderTarget(0);
            getTFT().copyFramebuffer(
                2, FB_VISIBLE, bx, by, bw, bh, true);
        }
    }

    void showSyncNoticeModalLocked(const char* title, const char* line1, const char* line2, uint16_t accent, bool autoClose = true) {
        if (m_modal != MODAL_NONE && m_modalBgSaved &&
            m_modalBgW > 0 && m_modalBgH > 0) {
            getTFT().copyFramebuffer(FB_BACKGROUND, FB_VISIBLE,
                (uint16_t)m_modalBgX, (uint16_t)m_modalBgY,
                (uint16_t)m_modalBgW, (uint16_t)m_modalBgH, true);
            m_modalBgSaved = false;
        }
        m_syncNoticeTitle    = title ? title : "Notice";
        m_syncNoticeLine1    = line1 ? line1 : "";
        m_syncNoticeLine2    = line2 ? line2 : "";
        m_syncNoticeAccent   = accent;
        m_modal              = MODAL_SYNC_NOTICE;
        m_modalAutoCloseAtMs = autoClose ? (millis() + 10000UL) : 0;
        drawSyncNoticeModalLocked();
    }

  public:
    void showSyncCompleteModal(uint32_t totalSynced) {
        if (s_otaPopActive || s_deadPopActive || s_f_syncPopupActive) return;
        if (m_page == PAGE_NONE || s_f_screensaverActive || s_f_sleeping) {
            m_pendingSyncCompleteCnt = (totalSynced > 0) ? totalSynced : 1;
            return;
        }
        m_pendingSyncCompleteCnt = 0;
        char line2Buf[64];
        snprintf(line2Buf, sizeof(line2Buf), "Total Station synced : %lu", (unsigned long)totalSynced);
        xSemaphoreTake(mutex_display, portMAX_DELAY);
        showSyncNoticeModalLocked("Sync Complete",
                                  "Radio station sync is completed successfully",
                                  line2Buf,
                                  C_GREEN,
                                  false);
        xSemaphoreGive(mutex_display);
    }

    bool flushPendingSyncCompleteModal() {
        if (m_pendingSyncCompleteCnt == 0) return false;
        if (m_page == PAGE_NONE || s_f_screensaverActive || s_f_sleeping || s_otaPopActive || s_deadPopActive || s_f_syncPopupActive) return false;
        uint32_t cnt = m_pendingSyncCompleteCnt;
        m_pendingSyncCompleteCnt = 0;
        showSyncCompleteModal(cnt);
        return true;
    }
    void drawOtaBtnLocked(const char* lbl, uint16_t fillCol,
                          uint16_t bdrCol, uint16_t txtCol) {
        drawBtn3D(214, 346, 172, 42, 10, fillCol, bdrCol);
        getTFT().setFontSize(18);
        getTFT().setTextColor(txtCol);
        getTFT().writeText(lbl, 214, 346, 172, 42,
            HAlign::Center, VAlign::Middle, true, false);
    }

    void drawSystemPageLocked() {
        static constexpr uint16_t C_LBL = 0x9CF3;
        drawSubHeaderLocked("< SETTINGS",
            "System & Station Sync", "", 0, 0, 0);
        drawCard3D(12, 106, 388, 292, 14, C_CARD, C_BORDER);
        getTFT().setFontSize(18);
        getTFT().setTextColor(C_CYAN);
        getTFT().writeText("DEVICE & FIRMWARE INFO", 20, 111,
            372, 22, HAlign::Center, VAlign::Middle,
            true, false);
        getTFT().fillRect(26, 136, 360, 1, C_BORDER);

        esp_chip_info_t chipInfo{};
        esp_chip_info(&chipInfo);
        char revStr[16];
        snprintf(revStr, sizeof(revStr), "%u.%u",
                 (unsigned)(chipInfo.revision / 100),
                 (unsigned)(chipInfo.revision % 100));
        uint64_t sdTotalB = SD_MMC.cardSize();
        uint64_t sdUsedB  = SD_MMC.usedBytes();
        float sdTotalGb   = (float)sdTotalB /
                            (1024.0f * 1024.0f * 1024.0f);
        float sdFreeGb    = (float)((sdTotalB > sdUsedB)
                            ? (sdTotalB - sdUsedB) : 0ULL) /
                            (1024.0f * 1024.0f * 1024.0f);

        const char* labels[11] = {
            "Device", "Chip Rev.", "Firmware", "Version",
            "Host / C6 FW", "Build Date", "Heap / PSRAM",
            "IP Address", "MAC ID", "SD Card", "Web UI"
        };
        ps_ptr<char> v1, v2, v3, v4, v5, v6, v7, v8, v9, v10, v11;
        v1.assign("ESP32 P4");
        v2.assignf("{}", revStr);
        v3.assign("WebRadio OS");
        char fwVerStr[16] = "0.0";
        if (s_version.valid() && s_version.strlen() > 0) {
            const char* vp = s_version.c_get();
            while (*vp && (*vp < '0' || *vp > '9')) vp++;
            size_t vk = 0;
            while (*vp && ((*vp >= '0' && *vp <= '9') || *vp == '.') && vk < sizeof(fwVerStr) - 1) {
                fwVerStr[vk++] = *vp++;
            }
            while (vk > 0 && fwVerStr[vk - 1] == '.') vk--;
            if (vk > 0) fwVerStr[vk] = '\0';
        }
        v4.assign(fwVerStr);
        v5.assignf("{} / {}", getHostFwVersionStr(), getC6FwVersionStr());
        v6.assign("19 Dec 2026");
        v7.assignf("{}KB / {:.1}MB",
                   (unsigned)(ESP.getFreeHeap() / 1024),
                   (float)ESP.getFreePsram() / (1024.0f * 1024.0f));
        v8.assignf("{}", s_myIP);
        v9.assignf("{}", WiFi.macAddress().c_str());
        v10.assignf("{:.1}GB of {:.1}GB", sdFreeGb, sdTotalGb);
        v11.assignf("http://{}", s_myIP);

        const ps_ptr<char>* vals[11] = {
            &v1, &v2, &v3, &v4, &v5, &v6,
            &v7, &v8, &v9, &v10, &v11
        };
        const uint16_t valCols[11] = {
            C_TEXT, C_GOLD, C_TEXT, C_CYAN, C_CYAN, C_TEXT,
            C_TEXT, C_CYAN, C_GOLD, C_TEXT, C_GREEN
        };

        getTFT().setFontSize(16);
        for (uint8_t i = 0; i < 11; i++) {
            int16_t ry = 141 + (int16_t)i * 18;
            getTFT().setTextColor(C_LBL);
            getTFT().writeText(labels[i], 26, ry, 114, 18,
                HAlign::Left, VAlign::Middle, true, false);
            getTFT().setTextColor(valCols[i]);
            getTFT().writeText(clipText(vals[i]->c_get(), 240),
                144, ry, 242, 18, HAlign::Left,
                VAlign::Middle, true, false);
        }

        drawBtn3D(26, 346, 172, 42, 10, C_CARD_HI, C_CYAN);
        getTFT().setFontSize(18);
        getTFT().setTextColor(C_TEXT);
        getTFT().writeText("Information", 26, 346, 172, 42,
            HAlign::Center, VAlign::Middle, true, false);
        drawOtaBtnLocked("OTA Update", C_BLUE_DK, C_CYAN, C_TEXT);

        drawSystemSyncCardLocked(true);
        drawSystemPowerCardLocked();
    }
    void drawWeatherTextBoxLocked(const char* txt, int16_t x, int16_t y, int16_t w, int16_t h,
                                  uint8_t fontSz, uint16_t fg, HAlign ha) {
        bool offscreen = getTFT().setRenderTarget(2);
        getTFT().fillRect(x, y, w, h, C_CARD);
        getTFT().setFontSize(fontSz);
        getTFT().setTextColor(fg);
        getTFT().writeText(txt ? txt : "", x, y, w, h, ha, VAlign::Middle, true, false);
        if (offscreen) {
            getTFT().setRenderTarget(0);
            getTFT().copyFramebuffer(2, FB_VISIBLE, (uint16_t)x, (uint16_t)y, (uint16_t)w, (uint16_t)h, true);
        }
    }

    void drawWeatherRefreshBtnLocked(bool syncing) {
        drawBtn3D(646, 56, 142, 40, 12, syncing ? C_AMBER_DK : C_BLUE_DK, syncing ? C_AMBER : C_CYAN);
        getTFT().setFontSize(18);
        getTFT().setTextColor(syncing ? C_GOLD : C_TEXT);
        getTFT().writeText(syncing ? "SYNC..." : "REFRESH", 646, 56, 142, 40, HAlign::Center, VAlign::Middle, true, false);
    }

    void drawWeatherFullPageLocked(bool fullPage = true, bool updateChart = true) {
        bool        isF   = (s_temperature_unit == "F");
        const char* uStr  = isF ? "°F" : "°C";
        auto        convT = [&](float c) -> float { return isF ? (c * 1.8f + 32.0f) : c; };

        if (fullPage) {
            const char* backLbl = (m_returnPage == PAGE_WEATHER_SAVER || m_returnPage == PAGE_SETTINGS) ? "< BACK" : "< HOME";
            drawSubHeaderLocked(backLbl, "Weather Forecast", "REFRESH", C_BLUE_DK, C_CYAN, C_TEXT);
            drawBtn3D(512, 56, 126, 40, 12, C_RED_DK, C_RED);
            getTFT().setFontSize(18);
            getTFT().setTextColor(C_RED_HI);
            getTFT().writeText("Display Off", 512, 56, 126, 40, HAlign::Center, VAlign::Middle, true, false);

            drawCard3D(12, 106, 276, 292, 16, C_CARD, C_BORDER);

            drawCard3D(300, 106, 488, 190, 16, C_CARD, C_BORDER);
            getTFT().setFontSize(18);
            getTFT().setTextColor(C_CYAN);
            getTFT().writeText("24-Hour Forecast (Temp & Rain %)", 316, 112, 340, 26, HAlign::Left, VAlign::Middle, true, false);

            static constexpr const char* kHrLbl[5] = {"00h", "06h", "12h", "18h", "23h"};
            getTFT().setFontSize(16);
            getTFT().setTextColor(C_MUTED);
            for (uint8_t i = 0; i < 5; i++) {
                int16_t lx = 320 + (int16_t)((i * (448 - 40)) / 4);
                getTFT().writeText(kHrLbl[i], lx, 266, 44, 24, HAlign::Center, VAlign::Middle, true, false);
            }

            static constexpr const char* kMLbl[3] = {"Wind Gusts", "Pressure", "Rain Today"};
            for (uint8_t i = 0; i < 3; i++) {
                int16_t mx = 300 + i * 166;
                drawCard3D(mx, 306, 156, 92, 14, C_CARD, C_BORDER);
                getTFT().setFontSize(16);
                getTFT().setTextColor(C_MUTED);
                getTFT().writeText(kMLbl[i], mx + 8, 314, 140, 24, HAlign::Center, VAlign::Middle, true, false);
            }
        } else if (updateChart) {
            drawWeatherRefreshBtnLocked(false);
        }

        if (fullPage || updateChart) {
            getTFT().setFontSize(25);
            ps_ptr<char> cityClip = clipText(cls_weather.getCityNameStr(), 240);
            drawWeatherTextBoxLocked(cityClip.c_get(), 28, 118, 244, 34, 25, C_CYAN, HAlign::Left);
        }

        ps_ptr<char> curT;
        if (cls_weather.hasCurrentTemp()) curT.assignf("{:.1}{}", convT(cls_weather.getCurrentTemp()), uStr);
        else                              curT.assignf("--.-{}", uStr);
        drawWeatherTextBoxLocked(curT.c_get(), 28, 156, 244, 54, 43, C_GOLD, HAlign::Left);

        if (fullPage || updateChart) {
            getTFT().setFontSize(21);
            ps_ptr<char> condClip = clipText(cls_weather.getCurrentCondition(), 244);
            drawWeatherTextBoxLocked(condClip.c_get(), 28, 214, 244, 30, 21, C_GREEN, HAlign::Left);
        }

        ps_ptr<char> hiLo;
        if (cls_weather.hasCurrentTemp()) {
            hiLo.assignf("Hi {:.1}°   Lo {:.1}°", convT(cls_weather.getTempMax24()), convT(cls_weather.getTempMin24()));
        } else {
            hiLo.assign("Hi --°   Lo --°");
        }
        drawWeatherTextBoxLocked(hiLo.c_get(), 28, 250, 244, 28, 18, C_TEXT, HAlign::Left);

        if (fullPage || updateChart) {
            uint16_t     sr = cls_weather.getSunriseMin();
            uint16_t     ss = cls_weather.getSunsetMin();
            ps_ptr<char> sunTxt;
            sunTxt.assignf("Sun {:02}:{:02} - {:02}:{:02}", sr / 60, sr % 60, ss / 60, ss % 60);
            drawWeatherTextBoxLocked(sunTxt.c_get(), 28, 282, 244, 26, 18, C_MUTED, HAlign::Left);
        }

        getTFT().fillRect(26, 336, 120, 49, C_CARD);
        if (!isF) drawBtn3D(26, 336, 118, 46, 12, C_BLUE_DK, C_CYAN);
        else      drawWell3D(26, 336, 118, 46, 12, C_WELL, C_BORDER);
        getTFT().setFontSize(21);
        getTFT().setTextColor(!isF ? C_TEXT : C_MUTED);
        getTFT().writeText("°C", 26, 336, 118, 46, HAlign::Center, VAlign::Middle, true, false);

        getTFT().fillRect(154, 336, 120, 49, C_CARD);
        if (isF)  drawBtn3D(154, 336, 118, 46, 12, C_BLUE_DK, C_CYAN);
        else      drawWell3D(154, 336, 118, 46, 12, C_WELL, C_BORDER);
        getTFT().setTextColor(isF ? C_TEXT : C_MUTED);
        getTFT().writeText("°F", 154, 336, 118, 46, HAlign::Center, VAlign::Middle, true, false);

        if (!fullPage && !updateChart) return;

        ps_ptr<char> rpMax;
        rpMax.assignf("Rain {}%", cls_weather.getRainProbMax());
        drawWeatherTextBoxLocked(rpMax.c_get(), 660, 112, 112, 26, 18, C_BLUE, HAlign::Right);

        int16_t gx = 320, gy = 144, gw = 448, gh = 116;
        drawWell3D(gx - 6, gy - 2, gw + 12, gh + 6, 10, C_WELL, C_BORDER);
        if (cls_weather.hasCurrentTemp()) {
            float tMin = cls_weather.getTempMin24();
            float tMax = cls_weather.getTempMax24();
            if (tMax - tMin < 1.0f) { tMin -= 1.0f; tMax += 1.0f; }
            getTFT().drawLine(gx, gy + gh / 2, gx + gw, gy + gh / 2, C_BORDER);
            uint8_t curHr = (s_time.hour < 24) ? s_time.hour : 0;
            int16_t curX  = gx + (int16_t)((curHr * (gw - 16)) / 23) + 8;
            getTFT().drawLine(curX, gy, curX, gy + gh, C_CYAN_DK);
            int16_t prevX = 0, prevY = 0;
            for (uint8_t h = 0; h < 24; h++) {
                int16_t px = gx + (int16_t)((h * (gw - 16)) / 23) + 8;
                uint8_t rp = cls_weather.getHourlyRainProb(h);
                if (rp > 0) {
                    int16_t bh = (int16_t)((rp * (gh - 18)) / 100);
                    if (bh > 1) getTFT().fillRect(px - 5, gy + gh - bh, 10, bh, C_BLUE_DK);
                }
                float   tf   = cls_weather.getHourlyTemp(h);
                float   norm = (tf - tMin) / (tMax - tMin);
                int16_t py   = gy + gh - 8 - (int16_t)(norm * (gh - 20));
                if (h > 0) {
                    getTFT().drawLine(prevX, prevY, px, py, C_GOLD);
                    getTFT().drawLine(prevX, prevY + 1, px, py + 1, C_GOLD);
                }
                getTFT().fillCircle(px, py, (h == curHr) ? 4 : 2, (h == curHr) ? C_CYAN : C_AMBER);
                prevX = px; prevY = py;
            }
        } else {
            getTFT().setFontSize(21);
            getTFT().setTextColor(C_MUTED);
            getTFT().writeText("Waiting for Open-Meteo data...", gx, gy, gw, gh, HAlign::Center, VAlign::Middle, true, false);
        }

        struct MetricBox { ps_ptr<char> val; uint16_t col; };
        MetricBox m[3];
        m[0].col = C_CYAN;
        if (cls_weather.hasCurrentTemp()) {
            if (s_wind_speed_unit == "m/s")      m[0].val.assignf("{:.1} m/s", cls_weather.getWindSpeedMax() / 3.6f);
            else if (s_wind_speed_unit == "bft") m[0].val.assignf("{} bft", cls_weather.getBeaufort(cls_weather.getWindSpeedMax()));
            else                                 m[0].val.assignf("{:.0} km/h", cls_weather.getWindSpeedMax());
        } else { m[0].val.assign("--"); }
        m[1].col = C_GOLD;
        if (cls_weather.hasCurrentTemp()) {
            if (s_pressure_unit == "mmHg") m[1].val.assignf("{:.0} mmHg", cls_weather.getPressure() * 0.75f);
            else                           m[1].val.assignf("{:.0} hPa", cls_weather.getPressure());
        } else { m[1].val.assign("--"); }
        m[2].col = C_GREEN;
        if (cls_weather.hasCurrentTemp()) m[2].val.assignf("{:.1} mm", cls_weather.getRainSum());
        else                              m[2].val.assign("--");
        for (uint8_t i = 0; i < 3; i++) {
            int16_t mx = 300 + i * 166;
            getTFT().setFontSize(25);
            ps_ptr<char> vc = clipText(m[i].val.c_get(), 140);
            drawWeatherTextBoxLocked(vc.c_get(), mx + 8, 344, 140, 42, 25, m[i].col, HAlign::Center);
        }
    }

    // =========================================================================
    // PAGE 13 - NATIVE RADIO UI BLUETOOTH AUDIO HUB
    // =========================================================================
    void drawBluetoothPageLocked() {
        const char* backLbl = (m_returnPage == PAGE_HOME) ? "< HOME" : "< SETTINGS";
        drawSubHeaderLocked(backLbl, "Bluetooth Audio", "", 0, 0, 0);

        bool hwFound = s_bt_emitter.found;
        bool hwOn    = hwFound && s_bt_emitter.enabled;
        bool hwConn  = hwOn && s_bt_emitter.connect;
        bool isRx    = s_bt_emitter.mode.equals("RX");

        drawCard3D(12, 106, 368, 292, 16, C_CARD, hwConn ? C_CYAN : C_BORDER);

        uint16_t badgeCol = hwConn ? 0x1451 : (hwOn ? 0x1357 : C_WELL);
        if (hwOn) drawBtn3D(156, 126, 80, 80, 22, badgeCol, hwConn ? C_CYAN : C_BLUE);
        else      drawWell3D(156, 126, 80, 80, 22, badgeCol, C_BORDER);
        drawIconBluetooth(196, 166, hwOn ? C_TEXT : C_MUTED, 18);

        const char* statusTitle = !hwFound ? "Upgrade Ready" : (!hwOn ? "Bluetooth Off" : (hwConn ? "Connected" : "Ready / Pairing"));
        uint16_t    statusCol   = hwConn ? C_GREEN : (hwOn ? C_CYAN : C_GOLD);
        getTFT().setFontSize(27);
        getTFT().setTextColor(statusCol);
        getTFT().writeText(statusTitle, 24, 218, 344, 38, HAlign::Center, VAlign::Middle, true, false);

        ps_ptr<char> sub1, sub2;
        if (hwFound) {
            sub1.assignf("Mode: {}  |  Vol: {:02}", isRx ? "RX Receiver" : "TX Emitter", bt_emitter.getVolume());
            sub2.assignf("KCX_BT_Emitter {}", s_bt_emitter.version.valid() ? s_bt_emitter.version.c_get() : "Active");
        } else {
            sub1.assign("External BT Module Not Attached");
            sub2.assign("Plug KCX_BT_Emitter UART to activate");
        }
        getTFT().setFontSize(18);
        getTFT().setTextColor(C_TEXT);
        getTFT().writeText(clipText(sub1.c_get(), 344), 24, 266, 344, 30, HAlign::Center, VAlign::Middle, true, false);
        getTFT().setFontSize(16);
        getTFT().setTextColor(C_MUTED);
        getTFT().writeText(clipText(sub2.c_get(), 344), 24, 302, 344, 26, HAlign::Center, VAlign::Middle, true, false);

        ps_ptr<char> sinkLbl;
        sinkLbl.assignf("BT Name: {}", s_BTName.valid() ? s_BTName.c_get() : "BT-WebRadio");
        getTFT().setFontSize(18);
        getTFT().setTextColor(C_CYAN);
        getTFT().writeText(clipText(sinkLbl.c_get(), 344), 24, 344, 344, 30, HAlign::Center, VAlign::Middle, true, false);

        drawCard3D(392, 106, 396, 292, 16, C_CARD, C_BORDER);

        bool pwrState = hwFound ? s_bt_emitter.enabled : s_f_bt_power;
        drawToggleCardLocked(408, 120, 364, 78,
                             hwFound ? "BT Module Power" : "BT Audio Source",
                             hwFound ? "Toggle KCX_BT_Emitter" : "Software flag (upgrade ready)",
                             pwrState);

        if (hwFound) drawCard3D(408, 210, 364, 78, 14, C_CARD_HI, C_BLUE);
        else         drawWell3D(408, 210, 364, 78, 14, C_WELL, C_BORDER);
        getTFT().setFontSize(21);
        getTFT().setTextColor(hwFound ? C_TEXT : C_MUTED);
        getTFT().writeText("Operating Mode", 426, 220, 200, 30, HAlign::Left, VAlign::Middle, true, false);
        getTFT().setFontSize(16);
        getTFT().setTextColor(C_MUTED);
        getTFT().writeText("Tap to switch TX / RX", 426, 254, 200, 24, HAlign::Left, VAlign::Middle, true, false);

        if (hwFound) drawBtn3D(646, 224, 112, 48, 12, C_BLUE_DK, C_CYAN);
        else         drawWell3D(646, 224, 112, 48, 12, C_CARD, C_BORDER);
        getTFT().setFontSize(18);
        getTFT().setTextColor(hwFound ? C_CYAN : C_MUTED);
        getTFT().writeText(isRx ? "RX IN" : "TX OUT", 646, 224, 112, 48, HAlign::Center, VAlign::Middle, true, false);

        const char*   ctlLbl[3] = {"VOL -", "PLAY / PAUSE", "VOL +"};
        const int16_t ctlX[3]   = {408, 520, 668};
        const int16_t ctlW[3]   = {104, 140, 104};
        for (uint8_t i = 0; i < 3; i++) {
            if (hwOn) drawBtn3D(ctlX[i], 304, ctlW[i], 76, 14, C_CARD_HI, C_CYAN);
            else      drawWell3D(ctlX[i], 304, ctlW[i], 76, 14, C_WELL, C_BORDER);
            getTFT().setFontSize(18);
            getTFT().setTextColor(hwOn ? C_TEXT : C_MUTED);
            getTFT().writeText(ctlLbl[i], ctlX[i], 304, ctlW[i], 76, HAlign::Center, VAlign::Middle, true, false);
        }
    }

    // =========================================================================
    // PAGE 12 — NATIVE RADIO UI WI-FI SCANNER & 3-MODE PASSWORD KEYBOARD
    // =========================================================================
    static const char* getWifiKbdRow(uint8_t mode, int r) {
        static constexpr const char* kRows[3][4] = {
            {"1234567890", "qwertyuiop", "asdfghjkl", "zxcvbnm"},
            {"!@#$%^&*()", "QWERTYUIOP", "ASDFGHJKL", "ZXCVBNM"},
            {"-_=+[]{}\\|", ";:'\",.<>/?", "~`!@#$%^*", "()+-_./"}
        };
        return kRows[mode % 3][r & 3];
    }

    void scanWifiNetworks() {
        m_wifiNets.clear();
        m_wifiPageStart = 0;
        memset(m_listSlotKind, 0, sizeof(m_listSlotKind));
        memset(m_wifiRowSig, 0, sizeof(m_wifiRowSig));
        m_listMsgShown = true;
        m_lastPgPrev   = -1;
        m_lastPgNext   = -1;

        xSemaphoreTake(mutex_display, portMAX_DELAY);
        getTFT().fillRect(0, 102, 800, 300, C_BG);
        drawCard3D(180, 200, 440, 80, 16, C_CARD, C_CYAN);
        getTFT().setFontSize(25);
        getTFT().setTextColor(C_CYAN);
        getTFT().writeText("Scanning Wi-Fi networks...", 180, 200, 440, 80, HAlign::Center, VAlign::Middle, true, false);
        xSemaphoreGive(mutex_display);

        WiFi.scanDelete();
        int16_t n = WiFi.scanNetworks(true, false, false, 120);
        if (n == WIFI_SCAN_RUNNING) {
            uint32_t scanDeadline = millis() + 7000UL;
            while (millis() < scanDeadline) {
                pumpAudioDuringSearch();
                n = WiFi.scanComplete();
                if (n >= 0 || n == WIFI_SCAN_FAILED) break;
                vTaskDelay(pdMS_TO_TICKS(5));
            }
        }
        if (n < 0) n = 0;
        std::string curSsid = WiFi.isConnected() ? std::string(WiFi.SSID().c_str()) : "";

        for (int16_t i = 0; i < n; i++) {
            std::string ss = WiFi.SSID(i).c_str();
            if (ss.empty()) continue;
            int32_t rssi = WiFi.RSSI(i);
            bool    open = (WiFi.encryptionType(i) == WIFI_AUTH_OPEN);

            bool merged = false;
            for (auto& e : m_wifiNets) {
                if (e.ssid == ss) {
                    if (rssi > e.rssi) e.rssi = rssi;
                    merged = true;
                    break;
                }
            }
            if (!merged) {
                bool isSaved = isWiFiCredentialsSaved(ss.c_str());
                m_wifiNets.push_back({ss, rssi, open, isSaved});
            }
        }
        WiFi.scanDelete();

        for (uint8_t slot = 1; slot <= 5; slot++) {
            char savedSsid[68];
            if (!getSavedWiFiSSID(slot, savedSsid, sizeof(savedSsid))) continue;
            std::string ss(savedSsid);
            bool exists = false;
            for (const auto& e : m_wifiNets) {
                if (e.ssid == ss) { exists = true; break; }
            }
            if (!exists) {
                m_wifiNets.push_back({ss, -999, false, true});
            }
        }

        std::sort(m_wifiNets.begin(), m_wifiNets.end(), [&](const WifiNet& a, const WifiNet& b) {
            bool aCur     = (!curSsid.empty() && a.ssid == curSsid);
            bool bCur     = (!curSsid.empty() && b.ssid == curSsid);
            if (aCur != bCur) return aCur;
            bool aInRange = (a.rssi > -999);
            bool bInRange = (b.rssi > -999);
            if (aInRange != bInRange) return aInRange;
            return a.rssi > b.rssi;
        });
    }

    void drawWifiPwdInputLocked() {
        int16_t boxW = isWiFiCredentialsSaved(m_wifiSelSsid.c_str()) ? 358 : 456;
        drawWell3D(130, 54, boxW, 40, 12, C_WELL, C_CYAN);

        ps_ptr<char> disp;
        if (!m_wifiPwd.empty()) {
            disp.assignf("{}_", m_wifiPwd.c_str());
            getTFT().setTextColor(C_GOLD);
        } else {
            disp.assignf("Password for {}...", m_wifiSelSsid.c_str());
            getTFT().setTextColor(C_MUTED);
        }
        getTFT().setFontSize(21);
        getTFT().writeText(clipText(disp.c_get(), (uint16_t)(boxW - 20)), 142, 54, (uint16_t)(boxW - 20), 40, HAlign::Left, VAlign::Middle, true, false);
    }

    void drawWifiSetupPageLocked(bool fullPage = true) {
        if (!m_wifiPwdMode) {
            if (fullPage) {
                const char* backLbl = (m_returnPage == PAGE_HOME) ? "< HOME" : "< SETTINGS";
                drawSubHeaderLocked(backLbl, "Wi-Fi Networks", "RESCAN", C_BLUE_DK, C_CYAN, C_TEXT);
                memset(m_listSlotKind, 0, sizeof(m_listSlotKind));
                memset(m_wifiRowSig, 0, sizeof(m_wifiRowSig));
                m_listMsgShown = false;
                m_lastPgPrev   = -1;
                m_lastPgNext   = -1;
            }
            size_t      total   = m_wifiNets.size();
            std::string curSsid = WiFi.isConnected() ? std::string(WiFi.SSID().c_str()) : "";
            if (total == 0) {
                if (!fullPage) {
                    getTFT().fillRect(14, 104, 772, 236, C_BG);
                    memset(m_listSlotKind, 0, sizeof(m_listSlotKind));
                    memset(m_wifiRowSig, 0, sizeof(m_wifiRowSig));
                }
                getTFT().setFontSize(25);
                getTFT().setTextColor(C_GOLD);
                getTFT().writeText("No networks found. Tap RESCAN.", 40, 190, 720, 48, HAlign::Center, VAlign::Middle, true, false);
                m_listMsgShown = true;
            } else {
                if (m_listMsgShown) {
                    getTFT().fillRect(14, 104, 772, 236, C_BG);
                    memset(m_listSlotKind, 0, sizeof(m_listSlotKind));
                    memset(m_wifiRowSig, 0, sizeof(m_wifiRowSig));
                    m_listMsgShown = false;
                }
                for (uint8_t r = 0; r < 4; r++) {
                    size_t  idx = m_wifiPageStart + r;
                    int16_t ry  = 104 + r * 60;
                    if (idx >= total) {
                        if (m_listSlotKind[r] != 0) {
                            getTFT().fillRect(14, ry, 772, 52, C_BG);
                            m_listSlotKind[r] = 0;
                            m_wifiRowSig[r]   = 0;
                        }
                        continue;
                    }
                    const WifiNet& net   = m_wifiNets[idx];
                    bool           isCur = (!curSsid.empty() && net.ssid == curSsid);
                    uint8_t        want  = isCur ? 2 : 1;
                    uint16_t       bgCol = isCur ? C_CARD_HI : C_CARD;
                    bool           cardRedrawn = (m_listSlotKind[r] != want);
                    if (cardRedrawn) {
                        drawCard3D(14, ry, 772, 52, 12, bgCol, isCur ? C_GREEN : C_BORDER);
                        m_listSlotKind[r] = want;
                        m_wifiRowSig[r]   = 0;
                    }
                    bool    inRange = (net.rssi > -999);
                    uint8_t arcs    = !inRange ? 0 : ((net.rssi > -60) ? 3 : ((net.rssi > -72) ? 2 : 1));
                    bool    strong  = inRange && (net.rssi > -68);
                    uint8_t sig     = (uint8_t)(1 | (arcs << 1) | (strong ? 8 : 0) | (isCur ? 16 : 0) | (net.saved ? 32 : 0));
                    if (m_wifiRowSig[r] != sig) {
                        if (!cardRedrawn) getTFT().fillRect(26, ry + 10, 36, 32, bgCol);
                        uint16_t icCol = !inRange ? C_MUTED : (strong ? C_GREEN : C_GOLD);
                        drawIconWifi(42, ry + 27, icCol, C_BORDER, arcs, false);
                        m_wifiRowSig[r] = sig;
                    }
                    ps_ptr<char> tag;
                    uint16_t     tCol = C_MUTED;
                    if (isCur) { tag.assignf("CONNECTED {} dBm", (int)net.rssi); tCol = C_GREEN; }
                    else if (net.saved && !inRange) { tag.assign("SAVED (OFFLINE)"); tCol = C_MUTED; }
                    else if (net.saved) { tag.assignf("SAVED {} dBm", (int)net.rssi); tCol = C_CYAN; }
                    else { tag.assignf("{}  {} dBm", net.open ? "OPEN" : "WPA", (int)net.rssi); tCol = C_GOLD; }
                    bool off = getTFT().setRenderTarget(2);
                    getTFT().fillRect(68, ry + 4, 708, 44, bgCol);
                    getTFT().setFontSize(25);
                    getTFT().setTextColor(isCur ? C_GREEN : (inRange ? C_TEXT : C_MUTED));
                    uint16_t ssidMaxW = net.saved ? 376 : 440;
                    getTFT().writeText(clipText(net.ssid.c_str(), ssidMaxW), 70, ry + 4, ssidMaxW + 4, 44, HAlign::Left, VAlign::Middle, true, false);
                    getTFT().setFontSize(18);
                    getTFT().setTextColor(tCol);
                    if (net.saved) {
                        getTFT().writeText(clipText(tag.c_get(), 208), 454, ry + 4, 210, 44, HAlign::Right, VAlign::Middle, true, false);
                    } else {
                        getTFT().writeText(clipText(tag.c_get(), 250), 520, ry + 4, 252, 44, HAlign::Right, VAlign::Middle, true, false);
                    }
                    if (off) {
                        getTFT().setRenderTarget(0);
                        getTFT().copyFramebuffer(2, FB_VISIBLE, 68, (uint16_t)(ry + 4), 708, 44, true);
                    }
                    if (net.saved) {
                        drawBtn3D(676, ry + 7, 100, 38, 9, C_RED_DK, C_RED);
                        getTFT().setFontSize(17);
                        getTFT().setTextColor(C_RED_HI);
                        getTFT().writeText("FORGET", 676, ry + 7, 100, 38, HAlign::Center, VAlign::Middle, true, false);
                    }
                }
            }
            drawPagingBarLocked(m_wifiPageStart, 4, (uint32_t)total, "WI-FI", fullPage);
        } else {
            getTFT().fillRect(0, 50, 800, 354, C_BG);

            drawBtn3D(12, 54, 110, 40, 10, C_CARD_HI, C_BORDER);
            getTFT().setFontSize(18);
            getTFT().setTextColor(C_TEXT);
            getTFT().writeText("< LIST", 12, 54, 110, 40, HAlign::Center, VAlign::Middle, true, false);

            drawWifiPwdInputLocked();

            if (isWiFiCredentialsSaved(m_wifiSelSsid.c_str())) {
                drawBtn3D(496, 54, 90, 40, 10, C_RED_DK, C_RED);
                getTFT().setFontSize(17);
                getTFT().setTextColor(C_RED_HI);
                getTFT().writeText("FORGET", 496, 54, 90, 40, HAlign::Center, VAlign::Middle, true, false);
            }

            drawBtn3D(594, 54, 76, 40, 10, C_RED_DK, C_RED);
            getTFT().setFontSize(18);
            getTFT().setTextColor(C_TEXT);
            getTFT().writeText("CLR", 594, 54, 76, 40, HAlign::Center, VAlign::Middle, true, false);

            drawBtn3D(678, 54, 110, 40, 10, C_GREEN_DK, C_GREEN);
            getTFT().setTextColor(C_GREEN);
            getTFT().writeText("SAVE", 678, 54, 110, 40, HAlign::Center, VAlign::Middle, true, false);

            for (int r = 0; r < 4; r++) {
                const char* rowStr = getWifiKbdRow(m_wifiKbdMode, r);
                int         len    = (int)strlen(rowStr);
                int16_t     keyW = 70, keyH = 52, gap = 6;
                int16_t     rowW   = len * keyW + (len - 1) * gap;
                int16_t     startX = (800 - rowW) / 2;
                int16_t     ky     = 102 + r * 58;
                for (int c = 0; c < len; c++) {
                    int16_t kx = startX + c * (keyW + gap);
                    drawBtn3D(kx, ky, keyW, keyH, 10, C_CARD_HI, C_BORDER);
                    char ch[2] = {rowStr[c], '\0'};
                    getTFT().setFontSize(25);
                    getTFT().setTextColor(C_TEXT);
                    getTFT().writeText(ch, kx, ky, keyW, keyH, HAlign::Center, VAlign::Middle, true, false);
                }
            }

            const char* modeLbl = (m_wifiKbdMode == 0) ? "ABC" : ((m_wifiKbdMode == 1) ? "#+=" : "abc");
            drawBtn3D(23, 338, 150, 56, 10, C_BLUE_DK, C_CYAN);
            getTFT().setFontSize(21);
            getTFT().setTextColor(C_TEXT);
            getTFT().writeText(modeLbl, 23, 338, 150, 56, HAlign::Center, VAlign::Middle, true, false);

            drawBtn3D(185, 338, 390, 56, 10, C_CARD_HI, C_BORDER);
            getTFT().writeText("SPACE", 185, 338, 390, 56, HAlign::Center, VAlign::Middle, true, false);

            drawBtn3D(587, 338, 190, 56, 10, C_AMBER_DK, C_AMBER);
            getTFT().setTextColor(C_GOLD);
            getTFT().writeText("<- DEL", 587, 338, 190, 56, HAlign::Center, VAlign::Middle, true, false);
        }
    }

    // =========================================================================
    // PAGE 14 — NATIVE RADIO UI DLNA LAN MEDIA BROWSER
    // =========================================================================
    void requestDlnaBrowse(int8_t srvIdx, const std::string& objId) {
        m_dlnaSrvIdx            = srvIdx;
        m_dlnaPageStart         = 0;
        m_dlnaLoading           = true;
        s_currDLNAsrvNr         = srvIdx;
        s_totalNumberReturned   = 0;
        s_f_dlnaBrowseServer    = false;
        s_f_dlnaWaitForResponse = false;

        ps_ptr<char> oid;
        oid.assign(objId.c_str());
        dlna.browseServer(srvIdx, oid, 0, 48);
    }

    void drawDlnaPageLocked(bool fullPage = true) {
        if (m_dlnaSrvIdx < 0) {
            if (fullPage) {
                drawSubHeaderLocked("< MEDIAS", "DLNA Media Servers", "RESCAN", C_BLUE_DK, C_CYAN, C_TEXT);
                memset(m_listSlotKind, 0, sizeof(m_listSlotKind));
                m_listMsgShown = false;
                m_lastPgPrev   = -1;
                m_lastPgNext   = -1;
            }
            const auto& srvs  = dlna.getServer();
            size_t      total = srvs.size();
            if (total == 0) {
                if (!fullPage) {
                    getTFT().fillRect(14, 104, 772, 236, C_BG);
                    memset(m_listSlotKind, 0, sizeof(m_listSlotKind));
                }
                getTFT().setFontSize(25);
                getTFT().setTextColor(m_dlnaLoading ? C_CYAN : C_GOLD);
                getTFT().writeText(m_dlnaLoading ? "Scanning LAN for DLNA servers..." : "No DLNA servers found. Tap RESCAN.",
                                   40, 190, 720, 48, HAlign::Center, VAlign::Middle, true, false);
                m_listMsgShown = true;
            } else {
                if (m_listMsgShown) {
                    getTFT().fillRect(14, 104, 772, 236, C_BG);
                    memset(m_listSlotKind, 0, sizeof(m_listSlotKind));
                    m_listMsgShown = false;
                }
                for (uint8_t r = 0; r < 4; r++) {
                    size_t  idx = m_dlnaPageStart + r;
                    int16_t ry  = 104 + r * 60;
                    if (idx >= total) {
                        if (m_listSlotKind[r] != 0) {
                            getTFT().fillRect(14, ry, 772, 52, C_BG);
                            m_listSlotKind[r] = 0;
                        }
                        continue;
                    }
                    if (m_listSlotKind[r] != 1) {
                        drawCard3D(14, ry, 772, 52, 12, C_CARD, C_BORDER);
                        m_listSlotKind[r] = 1;
                    }
                    const char* fn = srvs[idx].friendlyName.valid() ? srvs[idx].friendlyName.c_get() : "Media Server";
                    ps_ptr<char> addr;
                    addr.assignf("{}:{}", srvs[idx].ip.valid() ? srvs[idx].ip.c_get() : "", srvs[idx].port);
                    bool off = getTFT().setRenderTarget(2);
                    getTFT().fillRect(26, ry + 4, 750, 44, C_CARD);
                    getTFT().setFontSize(25);
                    getTFT().setTextColor(C_TEXT);
                    getTFT().writeText(clipText(fn, 510), 28, ry + 4, 516, 44, HAlign::Left, VAlign::Middle, true, false);
                    getTFT().setFontSize(18);
                    getTFT().setTextColor(C_GOLD);
                    getTFT().writeText(clipText(addr.c_get(), 220), 552, ry + 4, 222, 44, HAlign::Right, VAlign::Middle, true, false);
                    if (off) {
                        getTFT().setRenderTarget(0);
                        getTFT().copyFramebuffer(2, FB_VISIBLE, 26, (uint16_t)(ry + 4), 750, 44, true);
                    }
                }
            }
            drawPagingBarLocked(m_dlnaPageStart, 4, (uint32_t)total, "DLNA LAN", fullPage);
        } else {
            if (fullPage) {
                const char* title = (!m_dlnaStack.empty()) ? m_dlnaStack.back().title.c_str() : "DLNA Folder";
                drawSubHeaderLocked("< BACK", title, "SERVERS", C_CARD, C_AMBER, C_GOLD);
                memset(m_listSlotKind, 0, sizeof(m_listSlotKind));
                m_listMsgShown = false;
                m_lastPgPrev   = -1;
                m_lastPgNext   = -1;
            }
            if (m_dlnaLoading) {
                if (!fullPage) {
                    getTFT().fillRect(14, 104, 772, 236, C_BG);
                    memset(m_listSlotKind, 0, sizeof(m_listSlotKind));
                }
                getTFT().setFontSize(25);
                getTFT().setTextColor(C_CYAN);
                getTFT().writeText("Loading DLNA folder...", 40, 190, 720, 48, HAlign::Center, VAlign::Middle, true, false);
                m_listMsgShown = true;
                drawPagingBarLocked(0, 4, 0, "DLNA", fullPage);
                return;
            }
            const auto& items = dlna.getBrowseResult();
            size_t      total = items.size();
            if (total == 0) {
                if (!fullPage) {
                    getTFT().fillRect(14, 104, 772, 236, C_BG);
                    memset(m_listSlotKind, 0, sizeof(m_listSlotKind));
                }
                getTFT().setFontSize(25);
                getTFT().setTextColor(C_GOLD);
                getTFT().writeText("This DLNA folder is empty.", 40, 190, 720, 48, HAlign::Center, VAlign::Middle, true, false);
                m_listMsgShown = true;
            } else {
                if (m_listMsgShown) {
                    getTFT().fillRect(14, 104, 772, 236, C_BG);
                    memset(m_listSlotKind, 0, sizeof(m_listSlotKind));
                    m_listMsgShown = false;
                }
                for (uint8_t r = 0; r < 4; r++) {
                    size_t  idx = m_dlnaPageStart + r;
                    int16_t ry  = 104 + r * 60;
                    if (idx >= total) {
                        if (m_listSlotKind[r] != 0) {
                            getTFT().fillRect(14, ry, 772, 52, C_BG);
                            m_listSlotKind[r] = 0;
                        }
                        continue;
                    }
                    const auto& it    = items[idx];
                    bool        isAud = it.isAudio && it.itemURL.valid() && it.itemURL.starts_with("http");
                    bool        isCur = isAud && (m_dlnaPlaying && it.itemURL.equals(m_curMediaPath.c_str()));
                    uint8_t     want  = isCur ? 2 : 1;
                    uint16_t    bgCol = isCur ? C_CARD_HI : C_CARD;
                    if (m_listSlotKind[r] != want) {
                        drawCard3D(14, ry, 772, 52, 12, bgCol, isCur ? C_CYAN : C_BORDER);
                        m_listSlotKind[r] = want;
                    }
                    ps_ptr<char> rowTxt;
                    const char*  tStr = it.title.valid() ? it.title.c_get() : "Untitled";
                    if (isAud) rowTxt.assign(tStr); else rowTxt.assignf("[DIR] {}", tStr);
                    ps_ptr<char> rightTxt;
                    if (isAud && it.duration.valid() && !it.duration.equals("?")) rightTxt = it.duration;
                    else if (!isAud && it.childCount >= 0) rightTxt.assignf("({})", it.childCount);
                    bool off = getTFT().setRenderTarget(2);
                    getTFT().fillRect(26, ry + 4, 750, 44, bgCol);
                    getTFT().setFontSize(25);
                    getTFT().setTextColor(isAud ? (isCur ? C_CYAN : C_TEXT) : C_GOLD);
                    getTFT().writeText(clipText(rowTxt.c_get(), 610), 28, ry + 4, 616, 44, HAlign::Left, VAlign::Middle, true, false);
                    if (rightTxt.valid() && rightTxt.strlen() > 0) {
                        getTFT().setFontSize(18);
                        getTFT().setTextColor(C_MUTED);
                        getTFT().writeText(clipText(rightTxt.c_get(), 124), 648, ry + 4, 126, 44, HAlign::Right, VAlign::Middle, true, false);
                    }
                    if (off) {
                        getTFT().setRenderTarget(0);
                        getTFT().copyFramebuffer(2, FB_VISIBLE, 26, (uint16_t)(ry + 4), 750, 44, true);
                    }
                }
            }
            drawPagingBarLocked(m_dlnaPageStart, 4, (uint32_t)total, "DLNA", fullPage);
        }
    }

    // =========================================================================
    // MODALS: WI-FI INFO, FACTORY RESET & WI-FI PASSWORD SAVED
    // =========================================================================
    void drawWifiInfoModalLocked() {
        constexpr int16_t mx = 100, my = 54, mw = 600, mh = 346;
        constexpr uint16_t bx = 98, by = 52, bw = 606, bh = 353;
        saveModalBgLocked(bx, by, bw, bh);
        getTFT().copyFramebuffer(FB_VISIBLE, 2, bx, by, bw, bh);
        bool off = getTFT().setRenderTarget(2);
        bool wOk = WiFi.isConnected();
        uint16_t mBdr = wOk ? C_GREEN : C_RED;
        drawModalFrame3D(mx, my, mw, mh, 16, mBdr);
        drawModalBtn3D(mx + 14, my + 12, mw - 28, 42, 12,
            wOk ? C_GREEN_DK : C_RED_DK, mBdr);
        getTFT().setFontSize(25);
        getTFT().setTextColor(C_TEXT);
        getTFT().writeText("Wi-Fi Connection Info",
            mx + 14, my + 12, mw - 28, 42,
            HAlign::Center, VAlign::Middle, true, false);
        ps_ptr<char> v1, v2, v3, v4, v5;
        v1.assign(wOk ? WiFi.SSID().c_str() : "Not Connected");
        if (wOk) v2.assignf("Connected ({} dBm)", WiFi.RSSI());
        else     v2.assign("Offline");
        v3 = wOk ? s_myIP : ps_ptr<char>("0.0.0.0");
        v4.assign(WiFi.macAddress().c_str());
        v5.assignf("{} | WebRadio.local",
            wOk ? WiFi.gatewayIP().toString().c_str() : "-");
        const char* keys[5] = {
            "SSID", "Status", "IP Address", "MAC Address", "Gateway"
        };
        const char* vals[5] = {
            v1.c_get(), v2.c_get(), v3.c_get(), v4.c_get(), v5.c_get()
        };
        uint16_t vCols[5] = {
            C_TEXT, (uint16_t)(wOk ? C_GREEN : C_RED_HI),
            C_CYAN, C_GOLD, C_TEXT
        };
        for (uint8_t i = 0; i < 5; i++) {
            int16_t ry = my + 66 + i * 40;
            getTFT().setFontSize(18);
            getTFT().setTextColor(C_MUTED);
            getTFT().writeText(keys[i], mx + 24, ry, 146, 28,
                HAlign::Left, VAlign::Middle, true, false);
            getTFT().setFontSize(21);
            getTFT().setTextColor(vCols[i]);
            getTFT().writeText(clipText(vals[i], 390),
                mx + 178, ry, 398, 28,
                HAlign::Left, VAlign::Middle, true, false);
            if (i < 4) {
                getTFT().fillRect(
                    mx + 22, ry + 34, mw - 44, 1, C_BORDER);
            }
        }
        drawModalBtn3D(
            mx + 26, my + 278, 260, 52, 12, C_BLUE_DK, C_CYAN);
        getTFT().setFontSize(21);
        getTFT().setTextColor(C_TEXT);
        getTFT().writeText("Open Wi-Fi Setup",
            mx + 26, my + 278, 260, 52,
            HAlign::Center, VAlign::Middle, true, false);
        drawModalBtn3D(
            mx + 314, my + 278, 260, 52, 12, C_CARD_HI, C_BORDER);
        getTFT().writeText("Close", mx + 314, my + 278, 260, 52,
            HAlign::Center, VAlign::Middle, true, false);
        if (off) {
            getTFT().setRenderTarget(0);
            getTFT().copyFramebuffer(
                2, FB_VISIBLE, bx, by, bw, bh, true);
        }
    }

    void drawNoWifiModalLocked() {
        constexpr int16_t mx = 110, my = 104, mw = 580, mh = 248;
        constexpr uint16_t bx = 108, by = 102, bw = 586, bh = 255;
        saveModalBgLocked(bx, by, bw, bh);
        getTFT().copyFramebuffer(FB_VISIBLE, 2, bx, by, bw, bh);
        bool off = getTFT().setRenderTarget(2);
        drawModalFrame3D(mx, my, mw, mh, 16, C_RED);
        drawModalBtn3D(
            mx + 14, my + 12, mw - 28, 42, 12, C_RED_DK, C_RED);
        getTFT().setFontSize(25);
        getTFT().setTextColor(C_TEXT);
        getTFT().writeText("No Wi-Fi Connection",
            mx + 14, my + 12, mw - 28, 42,
            HAlign::Center, VAlign::Middle, true, false);
        const char* msg = "Connect to WiFi to stream the RADIO";
        getTFT().setFontSize(25);
        if (measureTextWidth(msg) > 532) getTFT().setFontSize(21);
        getTFT().setTextColor(C_GOLD);
        getTFT().writeText(msg, mx + 20, my + 84, mw - 40, 44,
            HAlign::Center, VAlign::Middle, true, false);
        getTFT().setFontSize(18);
        getTFT().setTextColor(C_MUTED);
        getTFT().writeText(
            "Tap Open Wi-Fi Setup to join a network",
            mx + 20, my + 130, mw - 40, 28,
            HAlign::Center, VAlign::Middle, true, false);
        drawModalBtn3D(
            mx + 26, my + 178, 250, 52, 12, C_BLUE_DK, C_CYAN);
        getTFT().setFontSize(21);
        getTFT().setTextColor(C_TEXT);
        getTFT().writeText("Open Wi-Fi Setup",
            mx + 26, my + 178, 250, 52,
            HAlign::Center, VAlign::Middle, true, false);
        drawModalBtn3D(
            mx + 304, my + 178, 250, 52, 12, C_CARD_HI, C_BORDER);
        getTFT().writeText("Close", mx + 304, my + 178, 250, 52,
            HAlign::Center, VAlign::Middle, true, false);
        if (off) {
            getTFT().setRenderTarget(0);
            getTFT().copyFramebuffer(
                2, FB_VISIBLE, bx, by, bw, bh, true);
        }
    }

    void drawFactoryResetModalLocked() {
        constexpr int16_t mx = 150, my = 104, mw = 500, mh = 270;
        constexpr uint16_t bx = 148, by = 102, bw = 506, bh = 277;
        saveModalBgLocked(bx, by, bw, bh);
        getTFT().copyFramebuffer(FB_VISIBLE, 2, bx, by, bw, bh);
        bool off = getTFT().setRenderTarget(2);
        drawModalFrame3D(mx, my, mw, mh, 16, C_RED);
        getTFT().setFontSize(27);
        getTFT().setTextColor(C_TEXT);
        getTFT().writeText("Reset Settings?",
            mx + 24, my + 24, mw - 48, 38,
            HAlign::Center, VAlign::Middle, true, false);
        getTFT().setFontSize(21);
        getTFT().setTextColor(C_MUTED);
        getTFT().writeText(
            "All preferences will reset to defaults\n"
            "and WebRadio will restart.",
            mx + 24, my + 80, mw - 48, 76,
            HAlign::Center, VAlign::Middle, false, false);
        drawModalBtn3D(
            mx + 28, my + 188, 208, 56, 12, C_CARD_HI, C_BORDER);
        getTFT().setFontSize(21);
        getTFT().setTextColor(C_TEXT);
        getTFT().writeText("Cancel", mx + 28, my + 188, 208, 56,
            HAlign::Center, VAlign::Middle, true, false);
        drawModalBtn3D(
            mx + 264, my + 188, 208, 56, 12, C_RED, C_RED_HI);
        getTFT().setTextColor(C_TEXT);
        getTFT().writeText("Reset & Reboot",
            mx + 264, my + 188, 208, 56,
            HAlign::Center, VAlign::Middle, true, false);
        if (off) {
            getTFT().setRenderTarget(0);
            getTFT().copyFramebuffer(
                2, FB_VISIBLE, bx, by, bw, bh, true);
        }
    }

    void drawWifiSavedModalLocked() {
        constexpr int16_t mx = 130, my = 96, mw = 540, mh = 288;
        constexpr uint16_t bx = 128, by = 94, bw = 546, bh = 295;
        getTFT().copyFramebuffer(FB_VISIBLE, 2, bx, by, bw, bh);
        bool off = getTFT().setRenderTarget(2);
        drawModalFrame3D(mx, my, mw, mh, 16, C_GREEN);
        drawModalBtn3D(
            mx + 14, my + 14, mw - 28, 46, 12, C_GREEN_DK, C_GREEN);
        getTFT().setFontSize(25);
        getTFT().setTextColor(C_TEXT);
        getTFT().writeText("Wi-Fi Password Saved",
            mx + 14, my + 14, mw - 28, 46,
            HAlign::Center, VAlign::Middle, true, false);
        ps_ptr<char> ssidLine;
        ssidLine.assignf("SSID: {}", m_wifiSelSsid.c_str());
        getTFT().setFontSize(21);
        getTFT().setTextColor(C_CYAN);
        getTFT().writeText(clipText(ssidLine.c_get(), mw - 56),
            mx + 24, my + 70, mw - 48, 32,
            HAlign::Center, VAlign::Middle, true, false);
        getTFT().setFontSize(21);
        getTFT().setTextColor(C_TEXT);
        getTFT().writeText(
            "ESP needs to restart to update\n"
            "and connect to Wi-Fi. Press OK.",
            mx + 24, my + 108, mw - 48, 84,
            HAlign::Center, VAlign::Middle, false, false);
        drawModalBtn3D(
            mx + 28, my + 210, 220, 58, 12, C_CARD_HI, C_BORDER);
        getTFT().setFontSize(21);
        getTFT().setTextColor(C_TEXT);
        getTFT().writeText("Later", mx + 28, my + 210, 220, 58,
            HAlign::Center, VAlign::Middle, true, false);
        drawModalBtn3D(
            mx + 292, my + 210, 220, 58, 12, C_GREEN_DK, C_GREEN);
        getTFT().setTextColor(C_TEXT);
        getTFT().writeText("OK - Restart",
            mx + 292, my + 210, 220, 58,
            HAlign::Center, VAlign::Middle, true, false);
        if (off) {
            getTFT().setRenderTarget(0);
            getTFT().copyFramebuffer(
                2, FB_VISIBLE, bx, by, bw, bh, true);
        }
    }

    void drawAlarmRingingPageLocked() {
        getTFT().fillRect(0, 50, 800, 430, C_BG);
        drawModalFrame3D(40, 72, 720, 376, 20, C_RED);

        drawBtn3D(68, 94, 664, 52, 14, C_RED_DK, C_RED);
        getTFT().setFontSize(27);
        getTFT().setTextColor(C_GOLD);
        getTFT().writeText("ALARM RINGING", 68, 94, 664, 52, HAlign::Center, VAlign::Middle, true, false);

        ps_ptr<char> clk;
        clk.assignf("{:02}:{:02}", s_time.hour, s_time.minute);
        getTFT().setFontSize(43);
        getTFT().setTextColor(C_CYAN);
        getTFT().writeText(clk, 68, 168, 664, 72, HAlign::Center, VAlign::Middle, true, false);

        ps_ptr<char> sta = getStationName();
        ps_ptr<char> sub;
        if (sta.valid() && sta.strlen() > 0) sub.assignf("Tap to resume: {}", sta);
        else                                 sub.assign("Tap anywhere to silence alarm");
        getTFT().setFontSize(21);
        getTFT().setTextColor(C_MUTED);
        getTFT().writeText(clipText(sub.c_get(), 640), 80, 248, 640, 34, HAlign::Center, VAlign::Middle, true, false);

        drawBtn3D(160, 314, 480, 92, 18, C_RED, C_TEXT);
        getTFT().setFontSize(27);
        getTFT().setTextColor(C_TEXT);
        getTFT().writeText("TAP TO DISMISS ALARM", 160, 314, 480, 92, HAlign::Center, VAlign::Middle, true, false);
    }

    // ---- Internal Drag & Page Helpers ----
    uint8_t xToVolume(int16_t x) {
        int16_t clamped = std::clamp<int16_t>(x, TRK_X, TRK_X + TRK_W);
        uint8_t steps   = std::max<uint8_t>(s_volume.volumeSteps, 1);
        return (uint8_t)(((int32_t)(clamped - TRK_X) * steps + TRK_W / 2) / TRK_W);
    }

    void applyEqDrag(DragTarget t, int16_t x) {
        int16_t clamped = std::clamp<int16_t>(x, EQ_TRK_X, EQ_TRK_X + EQ_TRK_W);
        int16_t minV    = (t == DRAG_EQ_BAL) ? -16 : -12;
        int16_t maxV    = (t == DRAG_EQ_BAL) ?  16 :  12;
        int16_t val     = (int16_t)(minV + (((int32_t)(clamped - EQ_TRK_X) * (maxV - minV) + EQ_TRK_W / 2) / EQ_TRK_W));
        uint8_t idx     = (uint8_t)(t - DRAG_EQ_LP);
        int16_t prevVal = (idx == 0) ? s_tone.LP : ((idx == 1) ? s_tone.BP : ((idx == 2) ? s_tone.HP : s_tone.BAL));
        if (val == prevVal) return;

        if (t == DRAG_EQ_LP)  s_tone.LP  = val;
        if (t == DRAG_EQ_BP)  s_tone.BP  = val;
        if (t == DRAG_EQ_HP)  s_tone.HP  = val;
        if (t == DRAG_EQ_BAL) s_tone.BAL = val;

        if (!isEqFlat()) {
            s_userTone = s_tone;
        }

        setI2STone();
        webSrv.send("settone=", getI2STone());
        xSemaphoreTake(mutex_display, portMAX_DELAY);
        drawEqRowLocked(idx, false);
        drawEqHeaderButtonsLocked(false);
        xSemaphoreGive(mutex_display);
    }
    void applyBrightDrag(int16_t x) {
        int16_t clamped = std::clamp<int16_t>(x, BR_TRK_X, BR_TRK_X + BR_TRK_W);
        uint8_t nextBr  = (uint8_t)(20 + (((int32_t)(clamped - BR_TRK_X) * (255 - 20) + BR_TRK_W / 2) / BR_TRK_W));
        if (nextBr == s_brightness) return;
        s_brightness = nextBr;
        setTFTbrightness(s_brightness);
        xSemaphoreTake(mutex_display, portMAX_DELAY);
        drawBrightBarLocked(false);
        xSemaphoreGive(mutex_display);
    }

    void applyOpacityDrag(int16_t x) {
        int16_t cl = std::clamp<int16_t>(x, OP_TRK_X, OP_TRK_X + OP_TRK_W);
        uint8_t nextOp = (uint8_t)(20 + (((int32_t)(cl - OP_TRK_X) * 80 + OP_TRK_W / 2) / OP_TRK_W));
        if (nextOp == s_saver_opacity) return;
        s_saver_opacity = nextOp;
        cls_weather.setSaverOpacity(s_saver_opacity);
        webSrv.send("saverOpacity=", s_saver_opacity);
        xSemaphoreTake(mutex_display, portMAX_DELAY);
        drawOpacitySliderLocked(false);
        xSemaphoreGive(mutex_display);
    }
    void executeSearch() {
        std::string& q = activeSearchQuery();
        while (!q.empty() && q.front() == ' ') q.erase(q.begin());
        while (!q.empty() && q.back() == ' ')  q.pop_back();
        if (q.empty()) return;

        xSemaphoreTake(mutex_display, portMAX_DELAY);
        getTFT().fillRoundRect(14, 56, 540, 44, 12, C_CARD);
        getTFT().drawRoundRect(14, 56, 540, 44, 12, C_AMBER);
        getTFT().setFontSize(25);
        getTFT().setTextColor(C_CYAN);
        getTFT().writeText(m_mediaMode ? "Searching SD & DLNA media..." : "Searching worldwide...",
                           26, 56, 520, 44, HAlign::Left, VAlign::Middle, true, false);
        xSemaphoreGive(mutex_display);

        if (m_mediaMode) {
            searchMediaIsolated(q.c_str(), 80);
            m_mediaSearchPageStart = 0;
        } else {
            searchWorldwideStations(q.c_str(), m_searchHits, 500);
            m_searchPageStart = 0;
        }
        m_searchView = SVIEW_RESULTS;

        xSemaphoreTake(mutex_display, portMAX_DELAY);
        drawSearchPageLocked();
        xSemaphoreGive(mutex_display);
    }

    void closeModalClean() {
        s_lastActivityMs = millis();
        m_modal = MODAL_NONE;
        m_modalAutoCloseAtMs = 0;
        if (m_modalBgSaved && m_modalBgW > 0 && m_modalBgH > 0) {
            xSemaphoreTake(mutex_display, portMAX_DELAY);
            getTFT().copyFramebuffer(FB_BACKGROUND, FB_VISIBLE,
                                     (uint16_t)m_modalBgX, (uint16_t)m_modalBgY,
                                     (uint16_t)m_modalBgW, (uint16_t)m_modalBgH, true);
            m_modalBgSaved = false;
            drawTopBarLocked(false);
            if (m_page == PAGE_SYSTEM) drawSystemSyncCardLocked(false);
            xSemaphoreGive(mutex_display);
        } else {
            m_modalBgSaved = false;
            redrawCurrentPage();
        }
    }

    void redrawCurrentPage() {
        if      (m_page == PAGE_HOME)          showHome();
        else if (m_page == PAGE_STATIONS)      showStations();
        else if (m_page == PAGE_MEDIAS)        showMedias();
        else if (m_page == PAGE_SEARCH)        showSearch();
        else if (m_page == PAGE_SETTINGS)      showSettings();
        else if (m_page == PAGE_EQ)            showPage(PAGE_EQ);
        else if (m_page == PAGE_DISPLAY)       showPage(PAGE_DISPLAY);
        else if (m_page == PAGE_ALARM_SLEEP)   showPage(PAGE_ALARM_SLEEP);
        else if (m_page == PAGE_WEATHER_SAVER) showPage(PAGE_WEATHER_SAVER);
        else if (m_page == PAGE_SYSTEM)        showPage(PAGE_SYSTEM);
        else if (m_page == PAGE_WEATHER_FULL)  showPage(PAGE_WEATHER_FULL);
        else if (m_page == PAGE_WIFI_SETUP)    showPage(PAGE_WIFI_SETUP);
        else if (m_page == PAGE_BLUETOOTH)     showPage(PAGE_BLUETOOTH);
        else if (m_page == PAGE_DLNA)          showPage(PAGE_DLNA);
        else if (m_page == PAGE_RINGING)       showPage(PAGE_RINGING);
    }

    void showPage(Page p) {
        stopBootSplash();
        if (s_otaPopActive || s_deadPopActive || s_f_syncPopupActive) return;
        bool wasSaver = (s_f_screensaverActive || cls_weather.is_enabled());
        if (wasSaver) {
            s_f_screensaverActive = false;
            cls_weather.hide();
            cls_weather.setScreensaverMode(false);
            setTFTbrightness(s_brightness);
        }
        if (!m_favsLoaded) loadFavourites();
        Page prevPage = m_page;
        if (p == PAGE_HOME && s_state != RADIO) s_state = RADIO;
        else if (p != PAGE_NONE && p != PAGE_SETTINGS && s_state == SETTINGS) s_state = RADIO;
        m_page                = p;
        m_modal               = MODAL_NONE;
        m_modalBgSaved        = false;
        m_pressed             = false;
        m_dragTarget          = DRAG_NONE;
        m_restartConfirmUntil = 0;
        m_weatherSyncUntilMs  = 0;
        bool fullChrome = (wasSaver || prevPage == PAGE_NONE || prevPage == PAGE_RINGING || p == PAGE_RINGING);
        if (fullChrome) {
            m_lastMin = -1; m_lastDay = -1; m_lastLiveState = -1;
            m_lastBtState = -1; m_lastWifiState = -1;
            m_lastSyncIconSt = -1; m_lastTemp10 = -9999;
        }
        refreshTotalStationsCache();
        xSemaphoreTake(mutex_display, portMAX_DELAY);
        if (fullChrome) {
            getTFT().fillRect(0, 0, 800, 480, C_BG);
            m_lastWifiSsid.clear();
        drawTopBarLocked(true);
        } else {
            drawTopBarLocked(false);
        }
        if (p == PAGE_HOME) {
            if (!fullChrome) getTFT().fillRect(0, 50, 800, 354, C_BG);
            m_lastDrawnSta = s_cur_station; m_lastDrawnFile = s_stationFile;
            drawHomeCardLocked(true); drawMetersFrameLocked();
            drawVolumeSliderLocked(true); drawTransportLocked();
        } else if (p == PAGE_STATIONS)      drawStationsPageLocked();
        else if (p == PAGE_MEDIAS)          drawMediasPageLocked();
        else if (p == PAGE_SEARCH)          drawSearchPageLocked();
        else if (p == PAGE_SETTINGS)        drawSettingsHubLocked();
        else if (p == PAGE_EQ)              drawEqPageLocked();
        else if (p == PAGE_DISPLAY)         drawDisplayPageLocked();
        else if (p == PAGE_ALARM_SLEEP)     drawAlarmSleepPageLocked();
        else if (p == PAGE_WEATHER_SAVER)   drawWeatherSaverPageLocked();
        else if (p == PAGE_SYSTEM)          drawSystemPageLocked();
        else if (p == PAGE_WEATHER_FULL)    drawWeatherFullPageLocked();
        else if (p == PAGE_WIFI_SETUP)      drawWifiSetupPageLocked();
        else if (p == PAGE_BLUETOOTH)       drawBluetoothPageLocked();
        else if (p == PAGE_DLNA)            drawDlnaPageLocked();
        else if (p == PAGE_RINGING)         drawAlarmRingingPageLocked();
        if (p != PAGE_RINGING) drawBottomDockLocked(fullChrome);
        xSemaphoreGive(mutex_display);
    }
  public:
    bool isActive()      const { return m_page != PAGE_NONE; }
    bool isHomeVisible() const { return m_page == PAGE_HOME; }
    bool isModalOpen()   const { return m_modal != MODAL_NONE; }
    bool isMediaMode()   const { return m_mediaMode; }
    bool isPaused()      const { return m_userPaused; }
    void clearPaused()         { m_userPaused = false; }
    void invalidateLogo()      { m_lastLogoSta = 0xFFFF; m_lastLogoPath.reset(); m_lastLogoFile.reset(); }
    void clearModalState()     { m_modal = MODAL_NONE; m_modalBgSaved = false; }
    void clearMediaMode()      { m_mediaMode = false; m_dlnaPlaying = false; }
    void setMediaMode(bool en) { m_mediaMode = en; if (!en) m_dlnaPlaying = false; }
    void stepMedia(int8_t d)   { if (m_mediaMode) stepMediaTrack(d); }

    void showExternalMedia(const char* title, const char* path, bool isDlna) {
        m_mediaMode     = true;
        m_dlnaPlaying   = isDlna;
        m_curMediaIdx   = -1;
        m_curMediaName  = (title && title[0]) ? title : (isDlna ? "DLNA Stream" : "Audio Track");
        m_curMediaPath  = (path  && path[0])  ? path  : "";
        m_userPaused    = false;
        s_f_pauseResume = false;
        cls_weather.setNowPlaying(m_curMediaName.c_str(),
                                  isDlna ? "LAN / Web Audio Stream" : m_curMediaPath.c_str(),
                                  !s_f_sleeping && !s_f_mute);
        if (!s_f_sleeping && !s_f_screensaverActive && !s_f_syncPopupActive) {
            showHome();
        }
    }

    // ---- Calibrated OLED Boot Splash (Retro Radio + Spinning Orange Ring) ----
    void drawBootRetroRadioLocked(int16_t cx, int16_t cy) {
        // Angled brushed-silver telescoping antenna
        getTFT().drawLine(cx + 25, cy - 24, cx - 34, cy - 39, 0x9492);
        getTFT().drawLine(cx + 25, cy - 23, cx - 34, cy - 38, 0xCE79);
        getTFT().drawLine(cx + 25, cy - 22, cx - 34, cy - 37, 0x6B4D);
        getTFT().fillCircle(cx + 25, cy - 23, 4, 0x9492);
        getTFT().fillCircle(cx + 24, cy - 24, 2, 0xDEDB);

        // Left & right brushed-silver side lugs
        getTFT().fillRoundRect(cx - 46, cy - 11, 8, 16, 3, 0x9492);
        getTFT().fillRect(cx - 45, cy - 8, 6, 4, 0xDEDB);
        getTFT().fillRect(cx - 45, cy + 1, 6, 3, 0x4A49);
        getTFT().fillRoundRect(cx + 38, cy - 11, 8, 16, 3, 0x9492);
        getTFT().fillRect(cx + 39, cy - 8, 6, 4, 0xDEDB);
        getTFT().fillRect(cx + 39, cy + 1, 6, 3, 0x4A49);

        // Warm rust-orange retro cabinet (transparent OLED background)
        getTFT().fillRoundRect(cx - 40, cy - 22, 80, 58, 9, 0xB2C0);
        getTFT().drawRoundRect(cx - 40, cy - 22, 80, 58, 9, 0xDC00);

        // Cream-tan slatted speaker grille with recessed speaker cone shadow
        getTFT().fillRoundRect(cx - 35, cy - 17, 70, 33, 3, 0xF696);
        getTFT().fillCircle(cx - 12, cy - 1, 14, 0x9BC9);
        for (int16_t sy = cy - 15; sy <= cy + 14; sy += 3) {
            getTFT().fillRect(cx - 35, sy, 70, 1, 0xB46B);
        }

        // Dark charcoal lower control panel, tuning dial, red needle & dual knobs
        getTFT().fillRoundRect(cx - 35, cy + 18, 70, 15, 3, 0x2104);
        getTFT().fillRect(cx - 34, cy + 18, 68, 4, 0x39E7);
        getTFT().fillRoundRect(cx - 16, cy + 20, 32, 11, 2, 0x1082);
        for (int8_t d = 0; d < 4; d++) {
            int16_t mx = cx - 12 + d * 7;
            getTFT().fillRect(mx, cy + 22, 4, 2, 0x8410);
            getTFT().fillRect(mx, cy + 27, 4, 2, 0x8410);
        }
        getTFT().fillRect(cx + 3, cy + 19, 3, 13, 0xE800);
        getTFT().fillCircle(cx - 26, cy + 25, 6, 0x0000);
        getTFT().fillCircle(cx - 26, cy + 25, 4, 0xCC69);
        getTFT().fillCircle(cx + 26, cy + 25, 6, 0x0000);
        getTFT().fillCircle(cx + 26, cy + 25, 4, 0xCC69);
    }

    void drawBootRingStepLocked(bool fullRing = false) {
        static constexpr int16_t  cx       = 400;
        static constexpr int16_t  cy       = 134;
        static constexpr float    kRad     = 59.0f;
        static constexpr int16_t  kHalfThk = 3;       // ~7px continuous solid ring (slightly thicker)
        static constexpr int      kSteps   = 180;     // 2-deg steps -> smooth gap-free solid line
        static constexpr int      kArcLen  = 52;      // ~104-deg glowing orange-gold spinning arc
        static constexpr uint16_t kTrack   = 0x2104;  // Dark solid ring track
        static constexpr uint16_t kOrange  = 0xFC60;  // Vibrant orange body
        static constexpr uint16_t kHead    = 0xFEA0;  // Bright warm-gold leading edge
        static int                s_head   = 0;

        if (fullRing) {
            s_head = 0;
            for (int i = 0; i < kSteps; i++) {
                float   ang = (float)i * (6.2831853f / (float)kSteps) - 1.5707963f;
                int16_t px  = cx + (int16_t)roundf(cosf(ang) * kRad);
                int16_t py  = cy + (int16_t)roundf(sinf(ang) * kRad);
                getTFT().fillCircle(px, py, kHalfThk, kTrack);
            }
        } else {
            s_head = (s_head + 6) % kSteps; // Smooth clockwise rotation per tick
        }

        int maxDist = fullRing ? (kArcLen - 1) : (kArcLen + 8);
        for (int dist = maxDist; dist >= 0; dist--) {
            uint16_t col = kTrack;
            if (dist < kArcLen) {
                if (dist < 10) {
                    col = rgb565Blend(kHead, kOrange, (uint8_t)((dist * 255) / 10));
                } else {
                    uint8_t fade = (uint8_t)(((dist - 10) * 255) / (kArcLen - 10));
                    col = rgb565Blend(kOrange, kTrack, fade);
                }
            }
            int     idx = (s_head - dist + kSteps) % kSteps;
            float   ang = (float)idx * (6.2831853f / (float)kSteps) - 1.5707963f;
            int16_t px  = cx + (int16_t)roundf(cosf(ang) * kRad);
            int16_t py  = cy + (int16_t)roundf(sinf(ang) * kRad);
            getTFT().fillCircle(px, py, kHalfThk, col);
        }
    }

    static void bootSpinTaskFn(void* arg) {
        ModernUI* self = static_cast<ModernUI*>(arg);
        while (self && self->m_bootSpinActive) {
            if (xSemaphoreTake(mutex_display, pdMS_TO_TICKS(15)) == pdTRUE) {
                if (self->m_bootSpinActive) {
                    self->drawBootRingStepLocked(false);
                }
                xSemaphoreGive(mutex_display);
            }
            vTaskDelay(pdMS_TO_TICKS(55));
        }
        if (self) self->m_bootSpinTask = nullptr;
        vTaskDelete(nullptr);
    }

    void stopBootSplash() {
        if (!m_bootSpinActive && !m_bootSpinTask) return;
        m_bootSpinActive = false;
        for (uint8_t i = 0; i < 20 && m_bootSpinTask != nullptr; i++) {
            vTaskDelay(pdMS_TO_TICKS(10));
        }
    }

    void showBootSplash(const char* statusMsg, uint8_t pct, bool success = false) {
        static constexpr uint16_t C_BOOT_ORANGE = 0xFC60; // Vivid Orange
        static constexpr uint16_t C_BOOT_HI     = 0xFDE4; // Bright Amber highlight
        static constexpr uint16_t C_BOOT_SUB    = 0x7E9B; // Tiffany (alt: Persian Orange 0xFD8D)
        static constexpr uint16_t C_BOOT_OK     = 0x4F6B; // Spring Green for completed steps
        xSemaphoreTake(mutex_display, portMAX_DELAY);
        if (!m_bootDrawn) {
            m_bootDrawn = true;
            getTFT().fillRect(0, 0, 800, 480, 0x0000);
            getTFT().drawRoundRect(16, 16, 768, 448, 20, C_BORDER);

            // 3D metallic medallion floating on pure OLED black
            getTFT().fillCircle(400, 134, 74, 0x2945);
            getTFT().drawCircle(400, 134, 74, 0x73AE);
            getTFT().fillCircle(400, 134, 69, 0x0000);
            getTFT().drawCircle(400, 134, 69, 0x3186);

            drawBootRingStepLocked(true);
            drawBootRetroRadioLocked(400, 134);

            getTFT().setFontSize(48);
            getTFT().setTextColor(C_GOLD);
            getTFT().writeText("WebRadio OS", 40, 212, 720, 68, HAlign::Center, VAlign::Middle, true, false);
            getTFT().writeText("WebRadio OS", 41, 212, 720, 68, HAlign::Center, VAlign::Middle, true, false);

            getTFT().setFontSize(23);
            getTFT().setTextColor(C_BOOT_SUB);
            getTFT().writeText("ESP32-P4 Hi-Fi Internet Radio & Media Player", 24, 286, 752, 38, HAlign::Center, VAlign::Middle, true, false);
            getTFT().writeText("ESP32-P4 Hi-Fi Internet Radio & Media Player", 25, 286, 752, 38, HAlign::Center, VAlign::Middle, true, false);
        }

        int16_t bx = 140, by = 344, bw = 520, bh = 18;
        uint8_t cp = std::min<uint8_t>(pct, 100);
        int16_t fw = (int16_t)((bw * (uint32_t)cp) / 100UL);
        drawWell3D(bx, by, bw, bh, 9, C_TRACK_BG, C_BORDER);
        if (fw > 6) {
            drawVGradRoundRect(bx + 1, by + 1, fw - 2, bh - 2, 8, C_BOOT_HI, C_BOOT_ORANGE);
        }

        getTFT().fillRect(40, 380, 720, 40, 0x0000);
        getTFT().setFontSize(21);
        getTFT().setTextColor(success ? C_BOOT_OK : C_TEXT);
        getTFT().writeText(statusMsg ? statusMsg : "Starting...", 40, 380, 720, 40, HAlign::Center, VAlign::Middle, true, false);
        xSemaphoreGive(mutex_display);

        if (!m_bootSpinActive && m_bootSpinTask == nullptr) {
            m_bootSpinActive = true;
            TaskHandle_t th = nullptr;
            if (xTaskCreatePinnedToCore(bootSpinTaskFn, "boot_spin", 3072, this, 1, &th, 0) == pdPASS) {
                m_bootSpinTask = th;
            } else {
                m_bootSpinActive = false;
            }
        }
    }

    void showHome()         { showPage(PAGE_HOME); }
    void showSettings()     { showPage(PAGE_SETTINGS); }
    void showSearch()       { m_searchView = SVIEW_KBD; showPage(PAGE_SEARCH); }
    void showEq()           { showPage(PAGE_EQ); }
    void showDisplay()      { showPage(PAGE_DISPLAY); }
    void showAlarmSleep()   { showPage(PAGE_ALARM_SLEEP); }
    void showWeatherSaver() { showPage(PAGE_WEATHER_SAVER); }
    void showAlarmRinging() { showPage(PAGE_RINGING); }
    void redrawCurrent()    { redrawCurrentPage(); }
    void resumeFromSaver()  { showPage((m_savedPage != PAGE_NONE) ? m_savedPage : PAGE_HOME); flushPendingSyncCompleteModal(); }

    // Lands directly on the exact page containing the currently running station
    void showStations() {
        if (!m_favsLoaded) loadFavourites();
        int16_t actG = staMgnt.getActiveGroupIndex();
        if (actG >= 0) {
            m_countryPageStart = (uint16_t)((actG / 8) * 8);
            ps_ptr<char> gName = staMgnt.getGroupName((uint16_t)actG);
            const char*  nm    = gName.valid() ? gName.c_get() : "";
            if (strcasecmp(nm, "AKASHVANI") == 0 || strcasecmp(nm, "AIR") == 0) {
                m_stationTab       = STAB_PRIMARY;
                m_countryDrillDown = false;
            } else if (strcasecmp(nm, "INDIA") == 0) {
                m_stationTab       = STAB_INDIA;
                m_countryDrillDown = false;
            } else {
                m_stationTab       = STAB_COUNTRIES;
                m_countryDrillDown = true;
            }
            loadBrowseGroupByIdx(actG, true);
        }
        showPage(PAGE_STATIONS);
    }

    void showMedias() {
        scanMediaDir(m_mediaDir);
        showPage(PAGE_MEDIAS);
    }

    void showWeatherFull(Page ret = PAGE_HOME) {
        m_returnPage = (ret == PAGE_WEATHER_FULL || ret == PAGE_NONE) ? PAGE_HOME : ret;
        showPage(PAGE_WEATHER_FULL);
    }

    void showWifiSetup(Page ret = PAGE_SETTINGS) {
        m_returnPage  = (ret == PAGE_WIFI_SETUP || ret == PAGE_NONE) ? PAGE_SETTINGS : ret;
        m_wifiPwdMode = false;
        m_wifiKbdMode = 0;
        showPage(PAGE_WIFI_SETUP);
        scanWifiNetworks();
        xSemaphoreTake(mutex_display, portMAX_DELAY);
        drawWifiSetupPageLocked(false);
        xSemaphoreGive(mutex_display);
    }

    void showBluetooth(Page ret = PAGE_SETTINGS) {
        m_returnPage = (ret == PAGE_BLUETOOTH || ret == PAGE_NONE) ? PAGE_SETTINGS : ret;
        showPage(PAGE_BLUETOOTH);
    }

    void showDlna() {
        m_dlnaSrvIdx    = -1;
        m_dlnaPageStart = 0;
        m_dlnaStack.clear();
        if (dlna.getServer().empty()) {
            m_dlnaLoading     = true;
            m_dlnaScanUntilMs = millis() + 4500UL;
            dlna.seekServer();
        } else {
            m_dlnaLoading     = false;
            m_dlnaScanUntilMs = 0;
        }
        showPage(PAGE_DLNA);
    }

    void onMeteoUpdated() {
        if (m_page == PAGE_NONE || m_modal != MODAL_NONE) return;
        m_lastTemp10 = -9999;
        xSemaphoreTake(mutex_display, portMAX_DELAY);
        drawTopBarLocked(false);
        m_weatherSyncUntilMs = 0;
        if (m_page == PAGE_WEATHER_FULL)  drawWeatherFullPageLocked(false, true);
        if (m_page == PAGE_WEATHER_SAVER) drawWeatherUnitAndTempLocked();
        xSemaphoreGive(mutex_display);
    }

    void onBluetoothUpdated() {
        if (m_page == PAGE_NONE || m_modal != MODAL_NONE) return;
        m_lastBtState = -1;
        xSemaphoreTake(mutex_display, portMAX_DELAY);
        drawTopBarLocked(false);
        if (m_page == PAGE_BLUETOOTH) { getTFT().fillRect(24, 126, 344, 240, C_CARD); drawBluetoothPageLocked(); }
        if (m_page == PAGE_SETTINGS)  drawSettingsHubLocked();
        xSemaphoreGive(mutex_display);
    }

    void onDlnaServersUpdated() {
        if (m_page != PAGE_DLNA || m_dlnaSrvIdx >= 0 || m_modal != MODAL_NONE) return;
        m_dlnaLoading = false;
        xSemaphoreTake(mutex_display, portMAX_DELAY);
        drawDlnaPageLocked(false);
        xSemaphoreGive(mutex_display);
    }

    void onDlnaContentUpdated() {
        cacheCurrentDlnaResults();
        if (m_page != PAGE_DLNA || m_dlnaSrvIdx < 0 || m_modal != MODAL_NONE) return;
        m_dlnaLoading = false;
        xSemaphoreTake(mutex_display, portMAX_DELAY);
        drawDlnaPageLocked(false);
        xSemaphoreGive(mutex_display);
    }

    void hide() {
        if (m_page != PAGE_NONE && m_page != PAGE_RINGING) m_savedPage = m_page;
        m_page                = PAGE_NONE;
        m_modal               = MODAL_NONE;
        m_modalBgSaved        = false;
        m_pressed             = false;
        m_dragTarget          = DRAG_NONE;
        m_restartConfirmUntil = 0;
        m_weatherSyncUntilMs  = 0;
    }

    void togglePlayPause() {
        if (m_mediaMode) {
            if (m_dlnaPlaying) {
                if (s_f_isWebConnected) {
                    audio.pauseResume();
                    s_f_pauseResume = !audio.isRunning();
                } else if (!m_curMediaPath.empty()) {
                    ps_ptr<char> url;
                    url.assign(m_curMediaPath.c_str());
                    connecttohost(url);
                } else {
                    showDlna();
                    return;
                }
            } else if (s_f_isFSConnected) {
                audio.pauseResume();
                s_f_pauseResume = !audio.isRunning();
            } else if (!m_curMediaPath.empty()) {
                ps_ptr<char> fp;
                fp.assign(m_curMediaPath.c_str());
                connecttoFS("SD_MMC", fp);
            } else {
                showMedias();
                return;
            }
        } else {
            if (m_userPaused || !audio.isRunning()) {
                if (rbSync.isRunning()) {
                    if (m_page != PAGE_NONE && !s_otaPopActive && !s_deadPopActive && !s_f_syncPopupActive) {
                        xSemaphoreTake(mutex_display, portMAX_DELAY);
                        showSyncNoticeModalLocked("Station Synchronization",
                                                  "Synchronization is under process",
                                                  "Wait till sync finishes before playing radio",
                                                  C_CYAN);
                        xSemaphoreGive(mutex_display);
                    }
                    return;
                }
                m_userPaused = false;
                setStation(s_cur_station);
            } else {
                m_userPaused = true;
                stopSong();
            }
        }
        updateNowPlaying();
    }

    void onMediaEof() {
        if (!m_mediaMode) return;
        if (m_curMediaIdx >= 0) stepMediaTrack(+1);
        else                    updateNowPlaying();
    }

    void refreshSettings() {
        if ((m_modal == MODAL_DEV_INFO || m_modal == MODAL_SYNC_NOTICE) && m_modalAutoCloseAtMs != 0 && (int32_t)(millis() - m_modalAutoCloseAtMs) >= 0) {
            closeModalClean();
            return;
        }
        if (m_modal != MODAL_NONE) return;
        xSemaphoreTake(mutex_display, portMAX_DELAY);
        if (m_page == PAGE_EQ)      drawEqPageLocked();
        if (m_page == PAGE_DISPLAY) drawDisplayPageLocked();
        xSemaphoreGive(mutex_display);
    }

    void updateNowPlaying() {
        if (m_page == PAGE_NONE || m_modal != MODAL_NONE || s_otaPopActive || s_deadPopActive || s_f_syncPopupActive) return;
        m_lastDrawnSta  = s_cur_station;
        m_lastDrawnFile = s_stationFile;
        xSemaphoreTake(mutex_display, portMAX_DELAY);
        drawTopBarLocked(false);
        if (m_page == PAGE_HOME) {
            drawHomeCardLocked(false);
            drawTransportLocked(false);
        }
        xSemaphoreGive(mutex_display);
    }

    void updateStationPanel() {
        if (m_page == PAGE_NONE || m_modal != MODAL_NONE || s_otaPopActive || s_deadPopActive || s_f_syncPopupActive) return;
        m_lastDrawnFile = s_stationFile;
        refreshTotalStationsCache();
        xSemaphoreTake(mutex_display, portMAX_DELAY);
        if (m_page == PAGE_STATIONS) drawStationsPageLocked(false, true);
        if (m_page == PAGE_SYSTEM)   drawSystemSyncCardLocked(true);
        xSemaphoreGive(mutex_display);
    }

    void updateVolume() {
        if (m_page != PAGE_HOME || m_modal != MODAL_NONE || s_otaPopActive || s_f_syncPopupActive || s_deadPopActive) return;
        xSemaphoreTake(mutex_display, portMAX_DELAY);
        drawVolumeSliderLocked(false);
        xSemaphoreGive(mutex_display);
    }

    void updateMute() {
        if (m_page == PAGE_NONE || m_modal != MODAL_NONE || s_otaPopActive || s_f_syncPopupActive || s_deadPopActive) return;
        xSemaphoreTake(mutex_display, portMAX_DELAY);
        drawBottomDockLocked(false);
        if (m_page == PAGE_HOME) drawVolumeSliderLocked(true);
        xSemaphoreGive(mutex_display);
    }

    void tick100ms() {
        if (m_page == PAGE_NONE || m_modal != MODAL_NONE || s_otaPopActive || s_deadPopActive || s_f_syncPopupActive) return;

        // Animate only the inner round arrows every 200ms (cloud stays solid, zero flicker)
        static uint8_t s_syncAnimDiv = 0;
        if (rbSync.isRunning()) {
            if (!m_wasSyncAnim) {
                m_wasSyncAnim = true;
                s_syncAnimDiv = 0;
                if (m_page == PAGE_SYSTEM) {
                    xSemaphoreTake(mutex_display, portMAX_DELAY);
                    drawCloudSyncBoxLocked(true, m_syncAnimPhase);
                    xSemaphoreGive(mutex_display);
                }
            } else if (++s_syncAnimDiv >= 2) {
                s_syncAnimDiv     = 0;
                uint8_t prevPhase = m_syncAnimPhase;
                m_syncAnimPhase   = (uint8_t)((m_syncAnimPhase + 1) % 6);
                if (m_page == PAGE_SYSTEM) {
                    xSemaphoreTake(mutex_display, portMAX_DELAY);
                    drawCloudSyncArrowsStepLocked(prevPhase, m_syncAnimPhase);
                    xSemaphoreGive(mutex_display);
                }
            }
        } else if (m_wasSyncAnim) {
            m_wasSyncAnim   = false;
            s_syncAnimDiv   = 0;
            m_syncAnimPhase = 0;
            if (m_page == PAGE_SYSTEM) {
                xSemaphoreTake(mutex_display, portMAX_DELAY);
                drawCloudSyncBoxLocked(false, 0);
                xSemaphoreGive(mutex_display);
            }
        }
        if (m_page == PAGE_HOME) {
            uint32_t nowMs   = millis();
            bool     spStale = (s_f_spectrum_enabled && m_lastSpRxMs != 0 && (nowMs - m_lastSpRxMs) > 300UL);
            bool     vuStale = (s_f_vu_meter_enabled && m_lastVuRxMs != 0 && (nowMs - m_lastVuRxMs) > 300UL);
            if ((spStale || vuStale) && xSemaphoreTake(mutex_display, pdMS_TO_TICKS(5)) == pdTRUE) {
                if (spStale) {
                    bool anyLit = false;
                    for (uint8_t col = 0; col < NUM_SP_BARS; col++) {
                        int top = -1;
                        for (int r = NUM_SEGS - 1; r >= 0; r--) {
                            if (m_spState[col][r] > 0) { top = r; break; }
                        }
                        if (top >= 0) {
                            anyLit = true;
                            int newTop = top - 3;
                            for (int r = top; r > newTop && r >= 0; r--) {
                                m_spState[col][r] = 0;
                                drawSpSegLocked(col, (uint8_t)r, false);
                            }
                        }
                    }
                    if (!anyLit) m_lastSpRxMs = 0;
                }
                if (vuStale) {
                    bool anyLit = false;
                    for (uint8_t ch = 0; ch < 2; ch++) {
                        int top = -1;
                        for (int r = NUM_SEGS - 1; r >= 0; r--) {
                            if (m_vuState[ch][r] > 0) { top = r; break; }
                        }
                        if (top >= 0) {
                            anyLit = true;
                            int newTop = top - 3;
                            for (int r = top; r > newTop && r >= 0; r--) {
                                m_vuState[ch][r] = 0;
                                drawVuSegLocked(ch, (uint8_t)r, false);
                            }
                        }
                    }
                    if (!anyLit) m_lastVuRxMs = 0;
                }
                xSemaphoreGive(mutex_display);
            }
        }
        if (m_page != PAGE_HOME || !m_needsScroll) return;
        m_scrollDiv++;
        if (m_scrollDiv < 2) return;
        m_scrollDiv = 0;
        xSemaphoreTake(mutex_display, portMAX_DELAY);
        drawTitleMarqueeLocked(true);
        xSemaphoreGive(mutex_display);
    }
    void tick1s() {
        if (m_page == PAGE_NONE || s_otaPopActive || s_deadPopActive || s_f_syncPopupActive) return;
        bool wifiNow = WiFi.isConnected();
        if (wifiNow) {
            m_wifiLostSinceMs = 0;
            m_noWifiDismissed = false;
            if (m_modal == MODAL_NO_WIFI) {
                closeModalClean();
                return;
            }
        }
        if ((m_modal == MODAL_DEV_INFO || m_modal == MODAL_SYNC_NOTICE) && m_modalAutoCloseAtMs != 0 && (int32_t)(millis() - m_modalAutoCloseAtMs) >= 0) {
            closeModalClean();
            return;
        }
        if (m_modal != MODAL_NONE) return;
        bool    minChanged = ((int8_t)s_time.minute != m_lastMin);
        uint8_t bufPct     = calcBufPercent();
        xSemaphoreTake(mutex_display, portMAX_DELAY);
        drawTopBarLocked(false);
        if (!wifiNow && !m_mediaMode && !m_noWifiDismissed &&
            m_page != PAGE_WIFI_SETUP && m_page != PAGE_RINGING) {
            if (m_wifiLostSinceMs == 0) m_wifiLostSinceMs = millis();
            if (millis() - m_wifiLostSinceMs >= 5000UL) {
                m_modal = MODAL_NO_WIFI;
                drawNoWifiModalLocked();
                xSemaphoreGive(mutex_display);
                return;
            }
        }
        if (m_page == PAGE_HOME) {
            if (m_mediaMode) {
                if (s_audioCurrentTime != m_lastMediaSec) {
                    m_lastMediaSec = s_audioCurrentTime;
                    drawTechPillLocked(false);
                }
            } else {
                if (bufPct != m_lastBufPct) drawTechPillLocked(false);
                if (s_f_recording) {
                    uint32_t nowMs = millis(); uint32_t sec = (recorder.running && nowMs >= recorder.startMs) ? ((nowMs - recorder.startMs) / 1000UL) : 0;
                    if (sec != m_lastRecSec) drawRecButtonLocked(m_lastRecSec != 0xFFFFFFFF);
                } else if (m_lastRecSec != 0xFFFFFFFF) {
                    drawRecButtonLocked();
                }
            }
        } else if (m_page == PAGE_SYSTEM) {
            drawSystemSyncCardLocked(false);
            if (m_restartConfirmUntil > 0 && millis() >= m_restartConfirmUntil) {
                m_restartConfirmUntil = 0;
                drawSystemPowerCardLocked();
            }
        } else if (m_page == PAGE_WEATHER_FULL && m_weatherSyncUntilMs > 0 && millis() >= m_weatherSyncUntilMs) {
            m_weatherSyncUntilMs = 0;
            drawWeatherRefreshBtnLocked(false);
        } else if (m_page == PAGE_DLNA && m_dlnaLoading && m_dlnaSrvIdx < 0 &&
                   m_dlnaScanUntilMs > 0 && millis() >= m_dlnaScanUntilMs) {
            m_dlnaLoading     = false;
            m_dlnaScanUntilMs = 0;
            drawDlnaPageLocked(false);
        } else if (m_page == PAGE_RINGING && minChanged) {
            drawAlarmRingingPageLocked();
        }
        xSemaphoreGive(mutex_display);
    }
    void updateVU(uint8_t l, uint8_t r, uint8_t pkL, uint8_t pkR) {
        if (m_page != PAGE_HOME || m_modal != MODAL_NONE || s_otaPopActive || s_deadPopActive || s_f_syncPopupActive || !s_f_vu_meter_enabled) return;
        uint8_t vals[2] = {l, r};
        uint8_t pks[2]  = {pkL, pkR};
        m_lastVuRxMs = millis();
        if (xSemaphoreTake(mutex_display, pdMS_TO_TICKS(5)) != pdTRUE) return;
        if (m_page != PAGE_HOME || m_modal != MODAL_NONE || s_otaPopActive || s_deadPopActive || s_f_syncPopupActive || !s_f_vu_meter_enabled) {
            xSemaphoreGive(mutex_display);
            return;
        }
        for (uint8_t ch = 0; ch < 2; ch++) {
            uint8_t bars   = (uint8_t)(((uint16_t)vals[ch] * NUM_SEGS) / 255);
            uint8_t peak   = (uint8_t)(((uint16_t)pks[ch] * (NUM_SEGS - 1)) / 255);
            bool    hasSig = (vals[ch] > 0);
            for (uint8_t row = 0; row < NUM_SEGS; row++) {
                uint8_t ns = (row < bars) ? 1 : 0;
                if (hasSig && row == peak) ns = 2;
                if (ns != m_vuState[ch][row]) {
                    m_vuState[ch][row] = ns;
                    drawVuSegLocked(ch, row, ns > 0);
                }
            }
        }
        xSemaphoreGive(mutex_display);
    }

    void updateSpectrum(const std::vector<uint32_t>& v, const std::vector<uint32_t>& p) {
        if (m_page != PAGE_HOME || m_modal != MODAL_NONE || s_otaPopActive || s_deadPopActive || s_f_syncPopupActive || !s_f_spectrum_enabled) return;
        if (v.size() < NUM_SP_BARS || p.size() < NUM_SP_BARS) return;
        m_lastSpRxMs = millis();
        if (xSemaphoreTake(mutex_display, pdMS_TO_TICKS(5)) != pdTRUE) return;
        if (m_page != PAGE_HOME || m_modal != MODAL_NONE || s_otaPopActive || s_deadPopActive || s_f_syncPopupActive || !s_f_spectrum_enabled) {
            xSemaphoreGive(mutex_display);
            return;
        }
        for (uint8_t col = 0; col < NUM_SP_BARS; col++) {
            uint32_t mv = std::min<uint32_t>(v[col], 255);
            uint32_t mp = std::min<uint32_t>(p[col], 255);

            uint8_t bars   = (uint8_t)((mv * NUM_SEGS) / 255);
            uint8_t peak   = (uint8_t)((mp * (NUM_SEGS - 1)) / 255);
            bool    hasSig = (mv > 0);

            for (uint8_t row = 0; row < NUM_SEGS; row++) {
                uint8_t ns = (row < bars) ? 1 : 0;
                if (hasSig && row == peak) ns = 2;
                if (ns != m_spState[col][row]) {
                    m_spState[col][row] = ns;
                    drawSpSegLocked(col, row, ns > 0);
                }
            }
        }
        xSemaphoreGive(mutex_display);
    }
    // =========================================================================
    // TOUCH HANDLERS
    // =========================================================================
    bool onPress(uint16_t x, uint16_t y) {
        if (m_page == PAGE_NONE) return false;
        m_pressed    = true;
        m_pressX     = (int16_t)x;
        m_pressY     = (int16_t)y;
        m_dragTarget = DRAG_NONE;

        if (m_modal != MODAL_NONE) return true;

        if (m_page == PAGE_HOME) {
            if (inRect((int16_t)x, (int16_t)y, TRK_X - 10, VOL_Y, TRK_W + 20, VOL_H)) {
                m_dragTarget   = DRAG_VOL;
                uint8_t newVol = xToVolume((int16_t)x);
                if (s_f_mute && newVol > 0) muteChanged(false);
                setVolume(newVol);
                return true;
            }
        } else if (m_page == PAGE_EQ) {
            for (uint8_t i = 0; i < 4; i++) {
                if (inRect((int16_t)x, (int16_t)y, EQ_TRK_X - 14, EQ_ROW_Y[i] - 24, EQ_TRK_W + 28, 48)) {
                    m_dragTarget = (DragTarget)(DRAG_EQ_LP + i);
                    applyEqDrag(m_dragTarget, (int16_t)x);
                    return true;
                }
            }
        } else if (m_page == PAGE_DISPLAY) {
            if (inRect((int16_t)x, (int16_t)y, BR_TRK_X - 14, BR_TRK_Y - 26, BR_TRK_W + 28, 52)) {
                m_dragTarget = DRAG_BRIGHT;
                applyBrightDrag((int16_t)x);
                return true;
            }
        } else if (m_page == PAGE_WEATHER_SAVER) {
            if (inRect((int16_t)x, (int16_t)y, OP_TRK_X - 14, OP_TRK_Y - 24, OP_TRK_W + 28, 48)) {
                m_dragTarget = DRAG_OPACITY;
                applyOpacityDrag((int16_t)x);
                return true;
            }
        }
        return true;
    }

    bool onMove(uint16_t x, uint16_t y) {
        if (m_page == PAGE_NONE || m_modal != MODAL_NONE || m_dragTarget == DRAG_NONE) return false;

        if (m_dragTarget == DRAG_VOL) {
            uint8_t newVol = xToVolume((int16_t)x);
            if (s_f_mute && newVol > 0) muteChanged(false);
            setVolume(newVol);
            return true;
        }
        if (m_dragTarget >= DRAG_EQ_LP && m_dragTarget <= DRAG_EQ_BAL) {
            applyEqDrag(m_dragTarget, (int16_t)x);
            return true;
        }
        if (m_dragTarget == DRAG_BRIGHT) {
            applyBrightDrag((int16_t)x);
            return true;
        }
        if (m_dragTarget == DRAG_OPACITY) {
            applyOpacityDrag((int16_t)x);
            return true;
        }
        return false;
    }

    bool onRelease(uint16_t x, uint16_t y) {
        if (m_page == PAGE_NONE || !m_pressed) return false;
        m_pressed = false;

        int16_t rx = (x > 0 || y > 0) ? (int16_t)x : m_pressX;
        int16_t ry = (x > 0 || y > 0) ? (int16_t)y : m_pressY;
        m_pressX = -1;
        m_pressY = -1;

        if (m_dragTarget != DRAG_NONE) {
            m_dragTarget = DRAG_NONE;
            updateSettings();
            return true;
        }

        // ---- Native Alarm Ringing Dismiss (Tap Anywhere) ----
        if (m_page == PAGE_RINGING) {
            stopSong();
            s_f_eof_alarm = true;
            return true;
        }

        // ---- Active Modal Actions ----
        if (m_modal == MODAL_NO_WIFI) {
            if (inRect(rx, ry, 130, 276, 262, 64)) {
                m_modal        = MODAL_NONE;
                m_modalBgSaved = false;
                showWifiSetup(m_page);
                return true;
            }
            if (inRect(rx, ry, 408, 276, 262, 64) || !inRect(rx, ry, 110, 104, 580, 248)) {
                m_noWifiDismissed = true;
                closeModalClean();
            }
            return true;
        }
        if (m_modal == MODAL_WIFI_INFO) {
            if (inRect(rx, ry, 120, 326, 272, 64)) {
                m_modal        = MODAL_NONE;
                m_modalBgSaved = false;
                showWifiSetup(m_page);
                return true;
            }
            if (inRect(rx, ry, 408, 326, 272, 64) || !inRect(rx, ry, 100, 54, 600, 346)) {
                closeModalClean();
            }
            return true;
        }
        if (m_modal == MODAL_FACTORY_RESET) {
            if (inRect(rx, ry, 414, 292, 208, 56)) {
                if (SD_MMC.exists("/settings.json")) SD_MMC.remove("/settings.json");
                safeRestart(false);
            }
            if (inRect(rx, ry, 170, 284, 224, 72) || !inRect(rx, ry, 150, 104, 500, 270)) {
                closeModalClean();
            }
            return true;
        }
        if (m_modal == MODAL_DEV_INFO) {
            if (inRect(rx, ry, 300, 292, 200, 58) || !inRect(rx, ry, 96, 124, 608, 240)) {
                closeModalClean();
            }
            return true;
        }
        if (m_modal == MODAL_SYNC_NOTICE) {
            bool hitOk = inRect(rx, ry, 285, 270, 230, 80);
            bool out   = !inRect(rx, ry, 110, 104, 580, 248);
            if (hitOk || (m_modalAutoCloseAtMs != 0 && out)) {
                closeModalClean();
            }
            return true;
        }
        if (m_modal == MODAL_WIFI_SAVED) {
            if (inRect(rx, ry, 422, 306, 220, 58)) { // OK - Restart
                xSemaphoreTake(mutex_display, portMAX_DELAY);
                getTFT().fillRoundRect(160, 180, 480, 110, 16, C_CARD);
                getTFT().drawRoundRect(160, 180, 480, 110, 16, C_GREEN);
                getTFT().setFontSize(25);
                getTFT().setTextColor(C_GREEN);
                getTFT().writeText("Restarting WebRadio...", 170, 205, 460, 60, HAlign::Center, VAlign::Middle, true, false);
                xSemaphoreGive(mutex_display);
                vTaskDelay(pdMS_TO_TICKS(400));
                safeRestart(true);
                return true;
            }
            if (inRect(rx, ry, 158, 306, 220, 58)) { // Later
                m_modal        = MODAL_NONE;
                m_modalBgSaved = false;
                m_wifiPwdMode  = false;
                redrawCurrentPage();
                return true;
            }
            return true;
        }
        // ---- Top Status Bar Actions (Active on ALL Pages) ----
        if (inRect(rx, ry, 634, 6, 154, 44)) {
            if (m_page == PAGE_WIFI_SETUP) return true;
            m_modal = MODAL_WIFI_INFO;
            xSemaphoreTake(mutex_display, portMAX_DELAY);
            drawWifiInfoModalLocked();
            xSemaphoreGive(mutex_display);
            return true;
        }
        if (inRect(rx, ry, 574, 6, 58, 44)) {
            if (m_page != PAGE_BLUETOOTH) showBluetooth(m_page);
            return true;
        }
        if (inRect(rx, ry, 294, 6, 200, 44)) {
            if (m_page != PAGE_WEATHER_FULL) showWeatherFull(m_page);
            return true;
        }

        // ---- Persistent Bottom 6-Button Icon Dock ----
        if (ry >= 406) {
            for (uint8_t i = 0; i < 6; i++) {
                int16_t bx = 12 + i * 130;
                if (inRect(rx, ry, bx, 406, 126, 74)) {
                    if (i == 0) {
                        if (m_page != PAGE_HOME) showHome();
                    } else if (i == 1) {
                        if (m_mediaMode) { if (m_page != PAGE_MEDIAS) showMedias(); }
                        else             { if (m_page != PAGE_STATIONS) showStations(); }
                    } else if (i == 2) {
                        if (m_page != PAGE_SEARCH || m_searchView != SVIEW_KBD) showSearch();
                    } else if (i == 3) {
                        if (s_f_recording) s_f_recording = false;
                        m_mediaMode = !m_mediaMode;
                        if (m_mediaMode) {
                            stopSong();
                            if (m_dlnaPlaying || m_curMediaPath.rfind("http", 0) == 0) {
                                m_dlnaPlaying = false;
                                m_curMediaPath.clear();
                                m_curMediaName.clear();
                                m_curMediaIdx = -1;
                            }
                            s_cur_Codec         = 0;
                            s_sampleRate        = 0;
                            s_audioFileDuration = 0;
                            s_audioCurrentTime  = 0;
                            scanMediaDir(m_mediaDir);
                            showHome();
                        } else {
                            m_userPaused = false;
                            setStation(s_cur_station);
                            showHome();
                        }
                    } else if (i == 4) {
                        muteChanged(!s_f_mute);
                    } else if (i == 5) {
                        if (m_page != PAGE_SETTINGS) showSettings();
                    }
                    return true;
                }
            }
            return true;
        }

        // =====================================================================
        // PAGE 1 — HOME TOUCH ACTIONS
        // =====================================================================
        if (m_page == PAGE_HOME) {
            if (!m_mediaMode && inRect(rx, ry, FAV_X - 4, FAV_Y - 4, FAV_W + 6, FAV_H + 8)) {
                toggleCurrentStationFav();
                xSemaphoreTake(mutex_display, portMAX_DELAY);
                drawFavButtonLocked();
                xSemaphoreGive(mutex_display);
                return true;
            }
            if (!m_mediaMode && inRect(rx, ry, REC_X - 2, REC_Y - 4, REC_W + 6, REC_H + 8)) {
                if (!s_f_recording && rbSync.isRunning()) {
                    xSemaphoreTake(mutex_display, portMAX_DELAY);
                    showSyncNoticeModalLocked("Sync In Progress",
                                              "Synchronization is under process",
                                              "Try recording after sync task completes",
                                              C_AMBER);
                    xSemaphoreGive(mutex_display);
                    return true;
                }
                s_f_recording = !s_f_recording;
                xSemaphoreTake(mutex_display, portMAX_DELAY);
                drawRecButtonLocked();
                xSemaphoreGive(mutex_display);
                return true;
            }
            if (inRect(rx, ry, 14, 336, 44, 58)) {
                uint8_t step = std::max<uint8_t>(s_volume.volumeSteps / 20, 1);
                uint8_t nv   = (s_volume.cur_volume > step) ? (s_volume.cur_volume - step) : 0;
                if (s_f_mute && nv > 0) muteChanged(false);
                setVolume(nv);
                return true;
            }
            if (inRect(rx, ry, 470, 336, 44, 58)) {
                uint8_t step = std::max<uint8_t>(s_volume.volumeSteps / 20, 1);
                uint8_t nv   = std::min<uint8_t>(s_volume.cur_volume + step, s_volume.volumeSteps);
                if (s_f_mute) muteChanged(false);
                setVolume(nv);
                return true;
            }
            if (inRect(rx, ry, PREV_X - 4, 338, 56, 54)) {
                if (rbSync.isRunning()) {
                    xSemaphoreTake(mutex_display, portMAX_DELAY);
                    showSyncNoticeModalLocked(
                      "Station Synchronization",
                      "Synchronization is under process",
                      "Wait till sync finishes before playing",
                      C_CYAN);
                    xSemaphoreGive(mutex_display);
                    return true;
                }
                if (m_mediaMode) stepMediaTrack(-1);
                else { m_userPaused = false; prevFavStation(); }
                return true;
            }
            if (inCircle(rx, ry, PLAY_CX, TRANS_CY, 30)) {
                togglePlayPause();
                return true;
            }
            if (inRect(rx, ry, NEXT_X - 4, 338, 56, 54)) {
                if (rbSync.isRunning()) {
                    xSemaphoreTake(mutex_display, portMAX_DELAY);
                    showSyncNoticeModalLocked(
                      "Station Synchronization",
                      "Synchronization is under process",
                      "Wait till sync finishes before playing",
                      C_CYAN);
                    xSemaphoreGive(mutex_display);
                    return true;
                }
                if (m_mediaMode) stepMediaTrack(+1);
                else { m_userPaused = false; nextFavStation(); }
                return true;
            }
            return true;
        }

        // =====================================================================
        // PAGE 2 — STATIONS, COUNTRIES & SAVED FAVOURITES TOUCH ACTIONS
        // =====================================================================
        if (m_page == PAGE_STATIONS) {
            for (uint8_t t = 0; t < 4; t++) {
                if (inRect(rx, ry, 14 + t * 195, 54, 186, 42)) {
                    if (m_stationTab == (StationTab)t && !(t == STAB_COUNTRIES && m_countryDrillDown)) {
                        return true;
                    }
                    m_stationTab       = (StationTab)t;
                    m_countryDrillDown = false;
                    if (t == STAB_PRIMARY) {
                        int16_t gi = findGroupIndexByMatch("AKASHVANI", true);
                        if (gi < 0) gi = findGroupIndexByMatch("AIR", true);
                        if (gi >= 0) loadBrowseGroupByIdx(gi, true);
                    } else if (t == STAB_INDIA) {
                        int16_t gi = findGroupIndexByMatch("INDIA", true);
                        if (gi < 0) gi = findGroupIndexByMatch("INDIA", false);
                        if (gi >= 0) loadBrowseGroupByIdx(gi, true);
                    } else if (t == STAB_COUNTRIES) {
                        int16_t actG       = staMgnt.getActiveGroupIndex();
                        m_countryPageStart = (actG >= 0) ? (uint16_t)((actG / 8) * 8) : 0;
                    } else if (t == STAB_FAV) {
                        if (!m_favsLoaded) loadFavourites();
                        m_favPageStart = 0;
                        const char* curUrl = s_stationURL.valid() ? s_stationURL.c_get() : "";
                        for (size_t fi = 0; fi < m_favs.size(); fi++) {
                            if (curUrl[0] && m_favs[fi].url == curUrl) {
                                m_favPageStart = (uint16_t)((fi / 8) * 8);
                                break;
                            }
                        }
                    }
                    xSemaphoreTake(mutex_display, portMAX_DELAY);
                    drawStationsPageLocked(false, true);
                    xSemaphoreGive(mutex_display);
                    return true;
                }
            }
            for (uint8_t i = 0; i < 8; i++) {
                int16_t cx = 14 + (i % 2) * 390;
                int16_t cy = 104 + (i / 2) * 60;
                if (inRect(rx, ry, cx, cy, 382, 52)) {
                    if (m_stationTab == STAB_FAV) {
                        size_t idx = m_favPageStart + i;
                        if (idx < m_favs.size()) {
                            if (inRect(rx, ry, cx + 328, cy, 54, 52)) {
                                m_favs.erase(m_favs.begin() + idx);
                                saveFavourites();
                                xSemaphoreTake(mutex_display, portMAX_DELAY);
                                drawStationsPageLocked(false, true);
                                xSemaphoreGive(mutex_display);
                            } else {
                                playFavourite(idx);
                            }
                        }
                    } else if (m_stationTab == STAB_COUNTRIES && !m_countryDrillDown) {
                        uint16_t gIdx = m_countryPageStart + i;
                        if (gIdx < staMgnt.getGroupCount() && loadBrowseGroupByIdx((int16_t)gIdx, true)) {
                            m_countryDrillDown = true;
                            xSemaphoreTake(mutex_display, portMAX_DELAY);
                            drawStationsPageLocked(false, true);
                            xSemaphoreGive(mutex_display);
                        }
                    } else {
                        size_t idx = m_staPageStart + i;
                        if (idx < m_visibleStaNrs.size()) {
                            if (rbSync.isRunning()) {
                                xSemaphoreTake(mutex_display,
                                    portMAX_DELAY);
                                showSyncNoticeModalLocked(
                                  "Station Synchronization",
                                  "Synchronization is under process",
                                  "Wait till sync finishes",
                                  C_CYAN);
                                xSemaphoreGive(mutex_display);
                                return true;
                            }
                            if (staMgnt.commitBrowseGroup()) {
                                s_stationFile =
                                    staMgnt.getActiveFilePath();
                            }
                            queueFastStationTune("",
                                m_visibleStaNrs[idx], nullptr);
                        }
                    }
                    return true;
                }
            }
            if (inRect(rx, ry, 14, 348, 160, 50)) {
                bool changed = false;
                if (m_stationTab == STAB_FAV) {
                    if (m_favPageStart > 0) { m_favPageStart = (m_favPageStart >= 8) ? (m_favPageStart - 8) : 0; changed = true; }
                } else if (m_stationTab == STAB_COUNTRIES && !m_countryDrillDown) {
                    if (m_countryPageStart > 0) { m_countryPageStart = (m_countryPageStart >= 8) ? (m_countryPageStart - 8) : 0; changed = true; }
                } else {
                    if (m_staPageStart > 0) { m_staPageStart = (m_staPageStart >= 8) ? (m_staPageStart - 8) : 0; changed = true; }
                }
                if (changed) {
                    xSemaphoreTake(mutex_display, portMAX_DELAY);
                    drawStationsPageLocked(false, false);
                    xSemaphoreGive(mutex_display);
                }
                return true;
            }
            if (inRect(rx, ry, 626, 348, 160, 50)) {
                bool changed = false;
                if (m_stationTab == STAB_FAV) {
                    if (m_favPageStart + 8 < m_favs.size()) { m_favPageStart += 8; changed = true; }
                } else if (m_stationTab == STAB_COUNTRIES && !m_countryDrillDown) {
                    if (m_countryPageStart + 8 < staMgnt.getGroupCount()) { m_countryPageStart += 8; changed = true; }
                } else {
                    if (m_staPageStart + 8 < m_visibleStaNrs.size()) { m_staPageStart += 8; changed = true; }
                }
                if (changed) {
                    xSemaphoreTake(mutex_display, portMAX_DELAY);
                    drawStationsPageLocked(false, false);
                    xSemaphoreGive(mutex_display);
                }
                return true;
            }
            return true;
        }

        // =====================================================================
        // PAGE 3 - NATIVE SD CARD MEDIA BROWSER
        // =====================================================================
        if (m_page == PAGE_MEDIAS) {
            if (inRect(rx, ry, 640, 54, 146, 42)) { showDlna(); return true; }
            for (uint8_t r = 0; r < 4; r++) {
                int16_t ryRow = 104 + r * 60;
                if (inRect(rx, ry, 14, ryRow, 772, 52)) {
                    size_t idx = m_mediaPageStart + r;
                    if (idx < m_mediaEntries.size()) {
                        if (m_mediaEntries[idx].isDir) {
                            scanMediaDir(m_mediaEntries[idx].fullPath);
                            xSemaphoreTake(mutex_display, portMAX_DELAY);
                            drawMediasPageLocked(false, true);
                            xSemaphoreGive(mutex_display);
                        } else {
                            playMediaEntry(idx);
                        }
                    }
                    return true;
                }
            }
            if (inRect(rx, ry, 14, 348, 160, 50)) {
                if (m_mediaPageStart > 0) {
                    m_mediaPageStart = (m_mediaPageStart >= 4) ? (m_mediaPageStart - 4) : 0;
                    xSemaphoreTake(mutex_display, portMAX_DELAY);
                    drawMediasPageLocked(false, false);
                    xSemaphoreGive(mutex_display);
                }
                return true;
            }
            if (inRect(rx, ry, 626, 348, 160, 50)) {
                if (m_mediaPageStart + 4 < m_mediaEntries.size()) {
                    m_mediaPageStart += 4;
                    xSemaphoreTake(mutex_display, portMAX_DELAY);
                    drawMediasPageLocked(false, false);
                    xSemaphoreGive(mutex_display);
                }
                return true;
            }
            return true;
        }

        // =====================================================================
        // PAGE 4 - WORLDWIDE SEARCH
        // =====================================================================
        if (m_page == PAGE_SEARCH) {
            if (m_searchView == SVIEW_KBD) {
                if (inRect(rx, ry, 562, 54, 110, 48)) {
                    activeSearchQuery().clear();
                    xSemaphoreTake(mutex_display, portMAX_DELAY);
                    drawSearchInputBoxLocked();
                    xSemaphoreGive(mutex_display);
                    return true;
                }
                if (inRect(rx, ry, 678, 54, 110, 48)) { executeSearch(); return true; }
                if (inRect(rx, ry, 160, 350, 340, 50)) {
                    if (activeSearchQuery().size() < 28) activeSearchQuery().push_back(' ');
                    xSemaphoreTake(mutex_display, portMAX_DELAY);
                    drawSearchInputBoxLocked();
                    xSemaphoreGive(mutex_display);
                    return true;
                }
                if (inRect(rx, ry, 512, 350, 160, 50)) {
                    if (!activeSearchQuery().empty()) activeSearchQuery().pop_back();
                    xSemaphoreTake(mutex_display, portMAX_DELAY);
                    drawSearchInputBoxLocked();
                    xSemaphoreGive(mutex_display);
                    return true;
                }
                for (int r = 0; r < 4; r++) {
                    const char* rowStr = kKbdRows[r];
                    int         len    = (int)strlen(rowStr);
                    int16_t     keyW = 70, keyH = 54, gap = 6;
                    int16_t     rowW   = len * keyW + (len - 1) * gap;
                    int16_t     startX = (800 - rowW) / 2;
                    int16_t     ky     = 110 + r * 60;
                    if (ry >= ky && ry <= ky + keyH) {
                        for (int c = 0; c < len; c++) {
                            int16_t kx = startX + c * (keyW + gap);
                            if (rx >= kx && rx <= kx + keyW) {
                                if (activeSearchQuery().size() < 28) {
                                    activeSearchQuery().push_back(rowStr[c]);
                                    xSemaphoreTake(mutex_display, portMAX_DELAY);
                                    drawSearchInputBoxLocked();
                                    xSemaphoreGive(mutex_display);
                                }
                                return true;
                            }
                        }
                    }
                }
            } else {
                if (inRect(rx, ry, 12, 54, 148, 42)) {
                    m_searchView = SVIEW_KBD;
                    xSemaphoreTake(mutex_display, portMAX_DELAY);
                    drawSearchPageLocked();
                    xSemaphoreGive(mutex_display);
                    return true;
                }
                for (uint8_t r = 0; r < 4; r++) {
                    int16_t ryRow = 104 + r * 60;
                    if (inRect(rx, ry, 14, ryRow, 772, 52)) {
                        if (m_mediaMode) {
                            playMediaSearchHit(m_mediaSearchPageStart + r);
                        } else {
                            size_t idx = m_searchPageStart + r;
                            if (idx < m_searchHits.size()) {
                                if (rbSync.isRunning()) {
                                    xSemaphoreTake(mutex_display,
                                        portMAX_DELAY);
                                    showSyncNoticeModalLocked(
                                      "Station Synchronization",
                                      "Synchronization is under process",
                                      "Wait till sync finishes",
                                      C_CYAN);
                                    xSemaphoreGive(mutex_display);
                                    return true;
                                }
                                queueFastStationTune(
                                    m_searchHits[idx].filePath.c_str(),
                                    m_searchHits[idx].staNr,
                                    m_searchHits[idx].stationName.c_str());
                            }
                        }
                        return true;
                    }
                }
                if (inRect(rx, ry, 14, 348, 160, 50)) {
                bool changed = false;
                if (m_mediaMode) {
                    if (m_mediaSearchPageStart > 0) {
                        m_mediaSearchPageStart = (m_mediaSearchPageStart >= 4) ? (m_mediaSearchPageStart - 4) : 0;
                        changed = true;
                    }
                } else {
                    if (m_searchPageStart > 0) {
                        m_searchPageStart = (m_searchPageStart >= 4) ? (m_searchPageStart - 4) : 0;
                        changed = true;
                    }
                }
                if (changed) {
                    xSemaphoreTake(mutex_display, portMAX_DELAY);
                    drawSearchPageLocked(false);
                    xSemaphoreGive(mutex_display);
                }
                return true;
            }
            if (inRect(rx, ry, 626, 348, 160, 50)) {
                bool changed = false;
                if (m_mediaMode) {
                    if (m_mediaSearchPageStart + 4 < m_mediaSearchHits.size()) {
                        m_mediaSearchPageStart += 4;
                        changed = true;
                    }
                } else {
                    if (m_searchPageStart + 4 < m_searchHits.size()) {
                        m_searchPageStart += 4;
                        changed = true;
                    }
                }
                if (changed) {
                    xSemaphoreTake(mutex_display, portMAX_DELAY);
                    drawSearchPageLocked(false);
                    xSemaphoreGive(mutex_display);
                }
                return true;
            }
            }
            return true;
        }

        // =====================================================================
        // PAGE 5 - SETTINGS HUB
        // =====================================================================
        if (m_page == PAGE_SETTINGS) {
            if (inRect(rx, ry, 12, 54, 136, 44))  { showHome(); return true; }
            if (inRect(rx, ry, 646, 54, 144, 44)) { hide(); fall_asleep(); return true; }

            for (uint8_t i = 0; i < 8; i++) {
                int16_t tx = 12 + (i % 4) * 197;
                int16_t ty = 106 + (i / 4) * 150;
                if (inRect(rx, ry, tx, ty, 185, 140)) {
                    if      (i == 0) { showWifiSetup(PAGE_SETTINGS); }
                    else if (i == 1) { showPage(PAGE_EQ); }
                    else if (i == 2) { showPage(PAGE_DISPLAY); }
                    else if (i == 3) { showBluetooth(PAGE_SETTINGS); }
                    else if (i == 4) { showMedias(); }
                    else if (i == 5) { showPage(PAGE_ALARM_SLEEP); }
                    else if (i == 6) { showPage(PAGE_WEATHER_SAVER); }
                    else if (i == 7) { showPage(PAGE_SYSTEM); }
                    return true;
                }
            }
            return true;
        }

        // =====================================================================
        // PAGE 11 — WEATHER FORECAST
        // =====================================================================
        if (m_page == PAGE_WEATHER_FULL) {
            if (inRect(rx, ry, 12, 54, 136, 44)) {
                if      (m_returnPage == PAGE_WEATHER_SAVER) showPage(PAGE_WEATHER_SAVER);
                else if (m_returnPage == PAGE_SETTINGS)      showSettings();
                else                                         showHome();
                return true;
            }
            if (inRect(rx, ry, 512, 54, 126, 44)) {
                enterDisplayOff();
                return true;
            }
            if (inRect(rx, ry, 646, 54, 144, 44)) {
                bool ok = meteo.send_request();
                m_weatherSyncUntilMs = ok ? (millis() + 8000UL) : 0;
                xSemaphoreTake(mutex_display, portMAX_DELAY);
                drawWeatherRefreshBtnLocked(ok);
                xSemaphoreGive(mutex_display);
                return true;
            }
            if (inRect(rx, ry, 26, 336, 118, 46)) {
                if (s_temperature_unit != "C") {
                    s_temperature_unit = "C";
                    updateSettings();
                    m_lastTemp10 = -9999;
                    xSemaphoreTake(mutex_display, portMAX_DELAY);
                    drawTopBarLocked(false);
                    drawWeatherFullPageLocked(false, false);
                    xSemaphoreGive(mutex_display);
                }
                return true;
            }
            if (inRect(rx, ry, 154, 336, 118, 46)) {
                if (s_temperature_unit != "F") {
                    s_temperature_unit = "F";
                    updateSettings();
                    m_lastTemp10 = -9999;
                    xSemaphoreTake(mutex_display, portMAX_DELAY);
                    drawTopBarLocked(false);
                    drawWeatherFullPageLocked(false, false);
                    xSemaphoreGive(mutex_display);
                }
                return true;
            }
            return true;
        }

        // =====================================================================
        // PAGE 12 - WI-FI SCANNER & KEYBOARD
        // =====================================================================
        if (m_page == PAGE_WIFI_SETUP) {
            if (!m_wifiPwdMode) {
                if (inRect(rx, ry, 12, 54, 136, 44)) {
                    if (m_returnPage == PAGE_HOME) showHome(); else showSettings();
                    return true;
                }
                if (inRect(rx, ry, 646, 54, 144, 44)) {
                    scanWifiNetworks();
                    xSemaphoreTake(mutex_display, portMAX_DELAY);
                    drawWifiSetupPageLocked(false);
                    xSemaphoreGive(mutex_display);
                    return true;
                }
                for (uint8_t r = 0; r < 4; r++) {
                    int16_t ryRow = 104 + r * 60;
                    if (inRect(rx, ry, 14, ryRow, 772, 52)) {
                        size_t idx = m_wifiPageStart + r;
                        if (idx < m_wifiNets.size()) {
                            if (m_wifiNets[idx].saved && inRect(rx, ry, 678, ryRow + 4, 102, 44)) {
                                forgetWiFiCredentials(m_wifiNets[idx].ssid.c_str());
                                if (m_wifiNets[idx].rssi <= -999) {
                                    m_wifiNets.erase(m_wifiNets.begin() + idx);
                                    if (m_wifiPageStart > 0 && m_wifiPageStart >= m_wifiNets.size()) {
                                        m_wifiPageStart = (m_wifiPageStart >= 4) ? (m_wifiPageStart - 4) : 0;
                                    }
                                } else {
                                    m_wifiNets[idx].saved = false;
                                }
                                memset(m_listSlotKind, 0, sizeof(m_listSlotKind));
                                memset(m_wifiRowSig, 0, sizeof(m_wifiRowSig));
                                xSemaphoreTake(mutex_display, portMAX_DELAY);
                                drawWifiSetupPageLocked(false);
                                xSemaphoreGive(mutex_display);
                                return true;
                            }
                            m_wifiSelSsid = m_wifiNets[idx].ssid;
                            ps_ptr<char> curPw = get_WiFi_PW(m_wifiSelSsid.c_str());
                            m_wifiPwd     = curPw.valid() ? std::string(curPw.c_get()) : "";
                            m_wifiKbdMode = 0;
                            m_wifiPwdMode = true;
                            xSemaphoreTake(mutex_display, portMAX_DELAY);
                            drawWifiSetupPageLocked(true);
                            xSemaphoreGive(mutex_display);
                        }
                        return true;
                    }
                }
                if (inRect(rx, ry, 14, 348, 160, 50)) {
                    if (m_wifiPageStart > 0) {
                        m_wifiPageStart = (m_wifiPageStart >= 4) ? (m_wifiPageStart - 4) : 0;
                        xSemaphoreTake(mutex_display, portMAX_DELAY);
                        drawWifiSetupPageLocked(false);
                        xSemaphoreGive(mutex_display);
                    }
                    return true;
                }
                if (inRect(rx, ry, 626, 348, 160, 50)) {
                    if (m_wifiPageStart + 4 < m_wifiNets.size()) {
                        m_wifiPageStart += 4;
                        xSemaphoreTake(mutex_display, portMAX_DELAY);
                        drawWifiSetupPageLocked(false);
                        xSemaphoreGive(mutex_display);
                    }
                    return true;
                }
            } else {
                if (inRect(rx, ry, 12, 54, 110, 40)) {
                    m_wifiPwdMode = false;
                    xSemaphoreTake(mutex_display, portMAX_DELAY);
                    drawWifiSetupPageLocked();
                    xSemaphoreGive(mutex_display);
                    return true;
                }
                if (isWiFiCredentialsSaved(m_wifiSelSsid.c_str()) && inRect(rx, ry, 496, 54, 90, 40)) {
                    forgetWiFiCredentials(m_wifiSelSsid.c_str());
                    for (size_t k = 0; k < m_wifiNets.size(); k++) {
                        if (m_wifiNets[k].ssid == m_wifiSelSsid) {
                            if (m_wifiNets[k].rssi <= -999) {
                                m_wifiNets.erase(m_wifiNets.begin() + k);
                                if (m_wifiPageStart > 0 && m_wifiPageStart >= m_wifiNets.size()) {
                                    m_wifiPageStart = (m_wifiPageStart >= 4) ? (m_wifiPageStart - 4) : 0;
                                }
                            } else {
                                m_wifiNets[k].saved = false;
                            }
                            break;
                        }
                    }
                    m_wifiPwd.clear();
                    m_wifiPwdMode = false;
                    xSemaphoreTake(mutex_display, portMAX_DELAY);
                    drawWifiSetupPageLocked(true);
                    xSemaphoreGive(mutex_display);
                    return true;
                }
                if (inRect(rx, ry, 594, 54, 76, 40)) {
                    m_wifiPwd.clear();
                    xSemaphoreTake(mutex_display, portMAX_DELAY);
                    drawWifiPwdInputLocked();
                    xSemaphoreGive(mutex_display);
                    return true;
                }
                if (inRect(rx, ry, 678, 54, 110, 40)) {
                    ps_ptr<char> sSsid(m_wifiSelSsid.c_str());
                    ps_ptr<char> sPwd(m_wifiPwd.c_str());
                    setWiFiCredentials(sSsid, sPwd);
                    for (auto& net : m_wifiNets) {
                        if (net.ssid == m_wifiSelSsid) {
                            net.saved = isWiFiCredentialsSaved(m_wifiSelSsid.c_str());
                            break;
                        }
                    }
                    m_modal = MODAL_WIFI_SAVED;
                    xSemaphoreTake(mutex_display, portMAX_DELAY);
                    drawWifiSavedModalLocked();
                    xSemaphoreGive(mutex_display);
                    return true;
                }
                for (int r = 0; r < 4; r++) {
                    const char* rowStr = getWifiKbdRow(m_wifiKbdMode, r);
                    int         len    = (int)strlen(rowStr);
                    int16_t     keyW = 70, keyH = 52, gap = 6;
                    int16_t     rowW   = len * keyW + (len - 1) * gap;
                    int16_t     startX = (800 - rowW) / 2;
                    int16_t     ky     = 102 + r * 58;
                    if (ry >= ky && ry <= ky + keyH) {
                        for (int c = 0; c < len; c++) {
                            int16_t kx = startX + c * (keyW + gap);
                            if (rx >= kx && rx <= kx + keyW) {
                                if (m_wifiPwd.size() < 63) {
                                    m_wifiPwd.push_back(rowStr[c]);
                                    xSemaphoreTake(mutex_display, portMAX_DELAY);
                                    drawWifiPwdInputLocked();
                                    xSemaphoreGive(mutex_display);
                                }
                                return true;
                            }
                        }
                    }
                }
                if (inRect(rx, ry, 23, 338, 150, 56)) {
                    m_wifiKbdMode = (m_wifiKbdMode + 1) % 3;
                    xSemaphoreTake(mutex_display, portMAX_DELAY);
                    drawWifiSetupPageLocked();
                    xSemaphoreGive(mutex_display);
                    return true;
                }
                if (inRect(rx, ry, 185, 338, 390, 56)) {
                    if (m_wifiPwd.size() < 63) {
                        m_wifiPwd.push_back(' ');
                        xSemaphoreTake(mutex_display, portMAX_DELAY);
                        drawWifiPwdInputLocked();
                        xSemaphoreGive(mutex_display);
                    }
                    return true;
                }
                if (inRect(rx, ry, 587, 338, 190, 56)) {
                    if (!m_wifiPwd.empty()) {
                        m_wifiPwd.pop_back();
                        xSemaphoreTake(mutex_display, portMAX_DELAY);
                        drawWifiPwdInputLocked();
                        xSemaphoreGive(mutex_display);
                    }
                    return true;
                }
            }
            return true;
        }

        // =====================================================================
        // PAGE 13 — BLUETOOTH AUDIO HUB
        // =====================================================================
        if (m_page == PAGE_BLUETOOTH) {
            if (inRect(rx, ry, 12, 54, 136, 44)) {
                if (m_returnPage == PAGE_HOME) showHome();
                else                           showSettings();
                return true;
            }
            if (inRect(rx, ry, 408, 120, 364, 78)) {
                bool hwF = s_bt_emitter.found;
                if (hwF) {
                    s_bt_emitter.enabled = !s_bt_emitter.enabled;
                } else {
                    s_f_bt_power = !s_f_bt_power;
                    audio.settings.BT_SOURCE = s_f_bt_power;
                }
                updateSettings();
                xSemaphoreTake(mutex_display, portMAX_DELAY);
                bool pwr = hwF ? s_bt_emitter.enabled : s_f_bt_power;
                drawToggleCardLocked(408, 120, 364, 78,
                    hwF ? "BT Module Power" : "BT Audio Source",
                    hwF ? "Toggle KCX_BT_Emitter"
                        : "Software flag (upgrade ready)",
                    pwr);
                if (hwF) {
                    m_lastBtState = -1;
                    drawTopBarLocked(false);
                    getTFT().fillRect(24, 126, 344, 240, C_CARD);
                    bool hwOn = s_bt_emitter.enabled;
                    bool hwCo = hwOn && s_bt_emitter.connect;
                    bool isR  = s_bt_emitter.mode.equals("RX");
                    uint16_t bCol =
                        hwCo ? 0x1451 : (hwOn ? 0x1357 : C_WELL);
                    if (hwOn) drawBtn3D(156, 126, 80, 80, 22,
                                        bCol, hwCo ? C_CYAN : C_BLUE);
                    else      drawWell3D(156, 126, 80, 80, 22,
                                         bCol, C_BORDER);
                    drawIconBluetooth(
                        196, 166, hwOn ? C_TEXT : C_MUTED, 18);
                    getTFT().setFontSize(27);
                    getTFT().setTextColor(
                        hwCo ? C_GREEN : (hwOn ? C_CYAN : C_GOLD));
                    getTFT().writeText(
                        !hwOn ? "Bluetooth Off"
                              : (hwCo ? "Connected" : "Ready / Pairing"),
                        24, 218, 344, 38,
                        HAlign::Center, VAlign::Middle, true, false);
                    ps_ptr<char> s1, s2, sn;
                    s1.assignf("Mode: {}  |  Vol: {:02}",
                        isR ? "RX Receiver" : "TX Emitter",
                        bt_emitter.getVolume());
                    s2.assignf("KCX_BT_Emitter {}",
                        s_bt_emitter.version.valid()
                            ? s_bt_emitter.version.c_get()
                            : "Active");
                    sn.assignf("BT Name: {}",
                        s_BTName.valid() ? s_BTName.c_get()
                                         : "BT-WebRadio");
                    getTFT().setFontSize(18);
                    getTFT().setTextColor(C_TEXT);
                    getTFT().writeText(clipText(s1.c_get(), 344),
                        24, 266, 344, 30,
                        HAlign::Center, VAlign::Middle, true, false);
                    getTFT().setFontSize(16);
                    getTFT().setTextColor(C_MUTED);
                    getTFT().writeText(clipText(s2.c_get(), 344),
                        24, 302, 344, 26,
                        HAlign::Center, VAlign::Middle, true, false);
                    getTFT().setFontSize(18);
                    getTFT().setTextColor(C_CYAN);
                    getTFT().writeText(clipText(sn.c_get(), 344),
                        24, 344, 344, 30,
                        HAlign::Center, VAlign::Middle, true, false);
                    const char*   ctlLbl[3] =
                        {"VOL -", "PLAY / PAUSE", "VOL +"};
                    const int16_t ctlX[3] = {408, 520, 668};
                    const int16_t ctlW[3] = {104, 140, 104};
                    for (uint8_t i = 0; i < 3; i++) {
                        if (hwOn) drawBtn3D(ctlX[i], 304, ctlW[i],
                                            76, 14, C_CARD_HI, C_CYAN);
                        else      drawWell3D(ctlX[i], 304, ctlW[i],
                                             76, 14, C_WELL, C_BORDER);
                        getTFT().setFontSize(18);
                        getTFT().setTextColor(
                            hwOn ? C_TEXT : C_MUTED);
                        getTFT().writeText(ctlLbl[i], ctlX[i], 304,
                            ctlW[i], 76,
                            HAlign::Center, VAlign::Middle, true, false);
                    }
                }
                xSemaphoreGive(mutex_display);
                return true;
            }
            if (inRect(rx, ry, 408, 210, 364, 78)) {
                s_bt_emitter.mode = s_bt_emitter.mode.equals("RX") ? "TX" : "RX";
                updateSettings();
                xSemaphoreTake(mutex_display, portMAX_DELAY);
                bool hwF = s_bt_emitter.found;
                bool hwOn = hwF && s_bt_emitter.enabled;
                bool isR = s_bt_emitter.mode.equals("RX");
                getTFT().fillRoundRect(646, 224, 112, 48, 12, hwF ? C_BLUE_DK : C_CARD);
                getTFT().drawRoundRect(646, 224, 112, 48, 12, hwF ? C_CYAN : C_BORDER);
                getTFT().setFontSize(18);
                getTFT().setTextColor(hwF ? C_CYAN : C_MUTED);
                getTFT().writeText(isR ? "RX IN" : "TX OUT", 646, 224, 112, 48, HAlign::Center, VAlign::Middle, true, false);
                if (hwF) {
                    getTFT().fillRect(24, 266, 344, 30, C_CARD);
                    ps_ptr<char> s1;
                    s1.assignf("Mode: {}  |  Vol: {:02}", isR ? "RX Receiver" : "TX Emitter", bt_emitter.getVolume());
                    getTFT().setFontSize(18); getTFT().setTextColor(C_TEXT);
                    getTFT().writeText(clipText(s1.c_get(), 344), 24, 266, 344, 30, HAlign::Center, VAlign::Middle, true, false);
                }
                xSemaphoreGive(mutex_display);
                (void)hwOn;
                return true;
            }
            if (s_bt_emitter.found && s_bt_emitter.enabled) {
                if (inRect(rx, ry, 408, 304, 104, 76)) bt_emitter.downvolume();
                if (inRect(rx, ry, 520, 304, 140, 76)) bt_emitter.pauseResume();
                if (inRect(rx, ry, 668, 304, 104, 76)) bt_emitter.upvolume();
            }
            return true;
        }

        // =====================================================================
        // PAGE 14 — DLNA LAN MEDIA BROWSER
        // =====================================================================
        if (m_page == PAGE_DLNA) {
            if (m_dlnaSrvIdx < 0) {
                if (inRect(rx, ry, 12, 54, 136, 44)) { showMedias(); return true; }
                if (inRect(rx, ry, 646, 54, 144, 44)) {
                    m_dlnaLoading     = true;
                    m_dlnaScanUntilMs = millis() + 4500UL;
                    m_dlnaPageStart   = 0;
                    dlna.seekServer();
                    xSemaphoreTake(mutex_display, portMAX_DELAY);
                    drawDlnaPageLocked(false);
                    xSemaphoreGive(mutex_display);
                    return true;
                }
                const auto& srvs = dlna.getServer();
                for (uint8_t r = 0; r < 4; r++) {
                    int16_t ryRow = 104 + r * 60;
                    if (inRect(rx, ry, 14, ryRow, 772, 52)) {
                        size_t idx = m_dlnaPageStart + r;
                        if (idx < srvs.size()) {
                            m_dlnaStack.clear();
                            const char* fn = srvs[idx].friendlyName.valid() ? srvs[idx].friendlyName.c_get() : "Media Server";
                            m_dlnaStack.push_back({"0", fn});
                            requestDlnaBrowse((int8_t)idx, "0");
                            xSemaphoreTake(mutex_display, portMAX_DELAY);
                            drawDlnaPageLocked(true);
                            xSemaphoreGive(mutex_display);
                        }
                        return true;
                    }
                }
                if (inRect(rx, ry, 14, 348, 160, 50)) {
                    if (m_dlnaPageStart > 0) {
                        m_dlnaPageStart = (m_dlnaPageStart >= 4) ? (m_dlnaPageStart - 4) : 0;
                        xSemaphoreTake(mutex_display, portMAX_DELAY);
                        drawDlnaPageLocked(false);
                        xSemaphoreGive(mutex_display);
                    }
                    return true;
                }
                if (inRect(rx, ry, 626, 348, 160, 50)) {
                    if (m_dlnaPageStart + 4 < srvs.size()) {
                        m_dlnaPageStart += 4;
                        xSemaphoreTake(mutex_display, portMAX_DELAY);
                        drawDlnaPageLocked(false);
                        xSemaphoreGive(mutex_display);
                    }
                    return true;
                }
            } else {
                if (inRect(rx, ry, 12, 54, 136, 44)) {
                    if (m_dlnaStack.size() > 1) {
                        m_dlnaStack.pop_back();
                        requestDlnaBrowse(m_dlnaSrvIdx, m_dlnaStack.back().objId);
                    } else {
                        m_dlnaStack.clear();
                        m_dlnaSrvIdx    = -1;
                        m_dlnaLoading   = false;
                        m_dlnaPageStart = 0;
                    }
                    xSemaphoreTake(mutex_display, portMAX_DELAY);
                    drawDlnaPageLocked(true);
                    xSemaphoreGive(mutex_display);
                    return true;
                }
                if (inRect(rx, ry, 646, 54, 144, 44)) {
                    m_dlnaStack.clear();
                    m_dlnaSrvIdx    = -1;
                    m_dlnaLoading   = false;
                    m_dlnaPageStart = 0;
                    xSemaphoreTake(mutex_display, portMAX_DELAY);
                    drawDlnaPageLocked(true);
                    xSemaphoreGive(mutex_display);
                    return true;
                }
                if (!m_dlnaLoading) {
                    const auto& items = dlna.getBrowseResult();
                    for (uint8_t r = 0; r < 4; r++) {
                        int16_t ryRow = 104 + r * 60;
                        if (inRect(rx, ry, 14, ryRow, 772, 52)) {
                            size_t idx = m_dlnaPageStart + r;
                            if (idx < items.size()) {
                                const auto& it    = items[idx];
                                bool        isAud = it.isAudio && it.itemURL.valid() && it.itemURL.starts_with("http");
                                if (isAud) {
                                    playDlnaItem(idx);
                                } else if (it.objectId.valid() && it.objectId.strlen() > 0) {
                                    std::string oid = it.objectId.c_get();
                                    std::string ttl = it.title.valid() ? it.title.c_get() : "Folder";
                                    m_dlnaStack.push_back({oid, ttl});
                                    requestDlnaBrowse(m_dlnaSrvIdx, oid);
                                    xSemaphoreTake(mutex_display, portMAX_DELAY);
                                    drawDlnaPageLocked(true);
                                    xSemaphoreGive(mutex_display);
                                }
                            }
                            return true;
                        }
                    }
                    if (inRect(rx, ry, 14, 348, 160, 50)) {
                        if (m_dlnaPageStart > 0) {
                            m_dlnaPageStart = (m_dlnaPageStart >= 4) ? (m_dlnaPageStart - 4) : 0;
                            xSemaphoreTake(mutex_display, portMAX_DELAY);
                            drawDlnaPageLocked(false);
                            xSemaphoreGive(mutex_display);
                        }
                        return true;
                    }
                    if (inRect(rx, ry, 626, 348, 160, 50)) {
                        if (m_dlnaPageStart + 4 < items.size()) {
                            m_dlnaPageStart += 4;
                            xSemaphoreTake(mutex_display, portMAX_DELAY);
                            drawDlnaPageLocked(false);
                            xSemaphoreGive(mutex_display);
                        }
                        return true;
                    }
                }
            }
            return true;
        }

        // =====================================================================
        // SETTINGS SUB-PAGES: BACK + CONTROLS
        // =====================================================================
        if (inRect(rx, ry, 12, 54, 136, 44)) { showSettings(); return true; }

        if (m_page == PAGE_EQ) {
            if (inRect(rx, ry, 504, 54, 134, 44)) {
                if (!isEqFlat()) { s_userTone = s_tone; }
                else { s_tone = s_userTone; setI2STone(); webSrv.send("settone=", getI2STone()); }
                updateSettings();
                xSemaphoreTake(mutex_display, portMAX_DELAY);
                for (uint8_t i = 0; i < 4; i++) drawEqRowLocked(i, false);
                drawEqHeaderButtonsLocked(false);
                xSemaphoreGive(mutex_display);
            } else if (inRect(rx, ry, 646, 54, 144, 44) && !isEqFlat()) {
                s_tone.LP = 0; s_tone.BP = 0; s_tone.HP = 0; s_tone.BAL = 0;
                setI2STone(); webSrv.send("settone=", getI2STone()); updateSettings();
                xSemaphoreTake(mutex_display, portMAX_DELAY);
                for (uint8_t i = 0; i < 4; i++) drawEqRowLocked(i, false);
                drawEqHeaderButtonsLocked(false);
                xSemaphoreGive(mutex_display);
            }
            return true;
        }
        if (m_page == PAGE_DISPLAY) {
            if (inRect(rx, ry, 12, 200, 382, 92)) {
                s_f_vu_meter_enabled = !s_f_vu_meter_enabled;
                audio.settings.VU_LEVEL = s_f_vu_meter_enabled; updateSettings();
                xSemaphoreTake(mutex_display, portMAX_DELAY);
                drawToggleCardLocked(12, 200, 382, 92, "VU Meter (2-Band)", "L/R bars on Home right", s_f_vu_meter_enabled);
                xSemaphoreGive(mutex_display);
            } else if (inRect(rx, ry, 406, 200, 382, 92)) {
                s_f_spectrum_enabled = !s_f_spectrum_enabled;
                audio.settings.SPECTRUM = s_f_spectrum_enabled; updateSettings();
                xSemaphoreTake(mutex_display, portMAX_DELAY);
                drawToggleCardLocked(406, 200, 382, 92, "Spectrum (15-Band)", "FFT bars on Home center", s_f_spectrum_enabled);
                xSemaphoreGive(mutex_display);
            } else if (inRect(rx, ry, 12, 304, 382, 92)) {
                s_f_timeAnnouncement = !s_f_timeAnnouncement;
                webSrv.send("timeAnnouncement=", s_f_timeAnnouncement ? "1" : "0"); updateSettings();
                xSemaphoreTake(mutex_display, portMAX_DELAY);
                drawToggleCardLocked(12, 304, 382, 92, "Hourly Time Speak", "Voice chime every hour", s_f_timeAnnouncement);
                xSemaphoreGive(mutex_display);
            } else if (inRect(rx, ry, 406, 304, 382, 92)) {
                if (!s_f_recording && rbSync.isRunning()) {
                    xSemaphoreTake(mutex_display, portMAX_DELAY);
                    showSyncNoticeModalLocked("Sync In Progress",
                                              "Synchronization is under process",
                                              "Try recording after sync task completes",
                                              C_AMBER);
                    xSemaphoreGive(mutex_display);
                    return true;
                }
                s_f_recording = !s_f_recording;
                xSemaphoreTake(mutex_display, portMAX_DELAY);
                drawToggleCardLocked(406, 304, 382, 92, "SD Audio Recorder", "Saves to /Media/Recordings", s_f_recording);
                xSemaphoreGive(mutex_display);
            }
            return true;
        }
        if (m_page == PAGE_ALARM_SLEEP) {
            bool     toggleChanged = false;
            bool     timeChanged   = false;
            int8_t   dayChanged    = -1;
            bool     sleepChanged  = false;
            uint16_t prevSleep     = s_sleeptime;
            bool     prevOn        = (s_alarmdays != 0);

            if (inRect(rx, ry, 330, 114, 90, 42)) {
                s_alarmdays   = (s_alarmdays == 0) ? 0b00111110 : 0;
                toggleChanged = true;
            }
            auto shiftAlarm = [&](int16_t deltaMin) {
                int16_t base = s_alarmtime[1];
                for (uint8_t d = 0; d < 7; d++) if (s_alarmdays & (1 << d)) { base = s_alarmtime[d]; break; }
                int16_t next = (base + deltaMin + 1440) % 1440;
                for (uint8_t d = 0; d < 7; d++) s_alarmtime[d] = next;
                timeChanged = true;
            };
            if (inRect(rx, ry, 74,  166, 92, 40)) shiftAlarm(+60);
            if (inRect(rx, ry, 74,  270, 92, 40)) shiftAlarm(-60);
            if (inRect(rx, ry, 262, 166, 92, 40)) shiftAlarm(+5);
            if (inRect(rx, ry, 262, 270, 92, 40)) shiftAlarm(-5);

            for (uint8_t d = 0; d < 7; d++) {
                if (inRect(rx, ry, 26 + d * 57, 328, 50, 52)) {
                    s_alarmdays ^= (1 << d);
                    dayChanged   = (int8_t)d;
                    break;
                }
            }

            static constexpr uint16_t kMins[6] = {0, 15, 30, 45, 60, 90};
            for (uint8_t i = 0; i < 6; i++) {
                int16_t px = 468 + (i % 2) * 156;
                int16_t py = 188 + (i / 2) * 66;
                if (inRect(rx, ry, px, py, 144, 54)) {
                    if (s_sleeptime != kMins[i]) {
                        s_sleeptime  = kMins[i];
                        sleepChanged = true;
                    }
                    break;
                }
            }

            if (toggleChanged || timeChanged || dayChanged >= 0 || sleepChanged) {
                updateSettings();
                logAlarmItems();
                xSemaphoreTake(mutex_display, portMAX_DELAY);
                if (toggleChanged) {
                    drawAlarmToggleLocked();
                    drawAlarmTimeLocked();
                    for (uint8_t d = 0; d < 7; d++) drawAlarmDayLocked(d);
                } else {
                    if (dayChanged >= 0) {
                        drawAlarmDayLocked((uint8_t)dayChanged);
                        if (prevOn != (s_alarmdays != 0)) {
                            drawAlarmToggleLocked();
                            drawAlarmTimeLocked();
                        }
                    }
                    if (timeChanged) {
                        drawAlarmTimeLocked();
                    }
                }
                if (sleepChanged) {
                    drawSleepStatusLocked();
                    for (uint8_t i = 0; i < 6; i++) {
                        if (kMins[i] == prevSleep || kMins[i] == s_sleeptime) {
                            drawSleepButtonLocked(i);
                        }
                    }
                }
                xSemaphoreGive(mutex_display);
            }
            return true;
        }

        if (m_page == PAGE_WEATHER_SAVER) {
            if (inRect(rx, ry, 30, 250, 140, 42)) {
                if (s_temperature_unit != "C") {
                    s_temperature_unit = "C";
                    updateSettings();
                    xSemaphoreTake(mutex_display, portMAX_DELAY);
                    drawWeatherUnitAndTempLocked();
                    m_lastTemp10 = -9999;
                    drawTopBarLocked(false);
                    xSemaphoreGive(mutex_display);
                }
            } else if (inRect(rx, ry, 184, 250, 140, 42)) {
                if (s_temperature_unit != "F") {
                    s_temperature_unit = "F";
                    updateSettings();
                    xSemaphoreTake(mutex_display, portMAX_DELAY);
                    drawWeatherUnitAndTempLocked();
                    m_lastTemp10 = -9999;
                    drawTopBarLocked(false);
                    xSemaphoreGive(mutex_display);
                }
            } else if (inRect(rx, ry, 30, 316, 294, 62)) {
                showWeatherFull(PAGE_WEATHER_SAVER);
            } else if (inRect(rx, ry, 598, 322, 168, 56)) {
                enterDisplayOff();
                return true;
            } else if (inRect(rx, ry, 382, 322, 206, 56)) {
                hide();
                s_f_screensaverActive = true;
                applySaverBrightness();
                audio.settings.VU_LEVEL = false;
                audio.settings.SPECTRUM = false;
                cls_weather.setNowPlaying(getStationName(),
                                          (s_streamTitle.valid() && s_streamTitle.strlen() > 0) ? s_streamTitle : s_icyDescription,
                                          !s_f_sleeping && !s_f_mute);
                cls_weather.setScreensaverMode(true);
                cls_weather.show();
            } else {
                static constexpr uint8_t kSS[6] = {0, 1, 3, 5, 10, 30};
                for (uint8_t i = 0; i < 6; i++) {
                    if (inRect(rx, ry, 382 + i * 65, 182, 59, 44)) {
                        if (s_screensaver_min != kSS[i]) {
                            uint8_t prevSS    = s_screensaver_min;
                            s_screensaver_min = kSS[i];
                            s_lastActivityMs  = millis();
                            updateSettings();
                            webSrv.send("screensaver=", s_screensaver_min);
                            xSemaphoreTake(mutex_display, portMAX_DELAY);
                            for (uint8_t j = 0; j < 6; j++) {
                                if (kSS[j] == prevSS || kSS[j] == s_screensaver_min) {
                                    drawSaverTimeoutButtonLocked(j);
                                }
                            }
                            xSemaphoreGive(mutex_display);
                        }
                        break;
                    }
                }
            }
            return true;
        }

        if (m_page == PAGE_SYSTEM) {
            if (inRect(rx, ry, 210, 342, 180, 50)) {
                startGitHubOTA();
                return true;
            }
            if (inRect(rx, ry, 22, 342, 180, 50)) {
                m_modal = MODAL_DEV_INFO;
                m_modalAutoCloseAtMs = millis() + 10000UL;
                xSemaphoreTake(mutex_display, portMAX_DELAY);
                drawDevInfoModalLocked();
                xSemaphoreGive(mutex_display);
                return true;
            }
            if (inRect(rx, ry, 422, 214, 356, 46)) {
                if (s_f_recording || recorder.running) {
                    xSemaphoreTake(mutex_display, portMAX_DELAY);
                    showSyncNoticeModalLocked("Recorder Active",
                                              "Recorder is ON, Try after record task",
                                              "Stop recording before starting station sync",
                                              C_AMBER);
                    xSemaphoreGive(mutex_display);
                } else if (!WiFi.isConnected()) {
                    xSemaphoreTake(mutex_display, portMAX_DELAY);
                    showSyncNoticeModalLocked("Wi-Fi Offline",
                                              "Connect to Wi-Fi to sync stations",
                                              "Open Wi-Fi Setup in Settings",
                                              C_RED);
                    xSemaphoreGive(mutex_display);
                } else if (rbSync.isRunning()) {
                    if (s_f_isWebConnected || s_f_isFSConnected ||
                        audio.isRunning()) {
                        pauseAudioForActiveSync();
                    }
                    xSemaphoreTake(mutex_display, portMAX_DELAY);
                    drawTopBarLocked(false);
                    showSyncNoticeModalLocked("Station Synchronization",
                                              "Synchronization is under process",
                                              "Wait till task complete (runs in background)",
                                              C_CYAN);
                    xSemaphoreGive(mutex_display);
                } else if (startSyncWithAudioPause("Settings")) {
                    xSemaphoreTake(mutex_display, portMAX_DELAY);
                    drawTopBarLocked(false);
                    drawSystemSyncCardLocked(true);
                    showSyncNoticeModalLocked("Station Synchronization",
                                              "Synchronization is under process",
                                              "Wait till task complete (runs in background)",
                                              C_CYAN);
                    xSemaphoreGive(mutex_display);
                }
            } else if (inRect(rx, ry, 422, 320, 174, 70)) {
                if (m_restartConfirmUntil > millis()) {
                    safeRestart(true);
                } else {
                    m_restartConfirmUntil = millis() + 4000UL;
                    xSemaphoreTake(mutex_display, portMAX_DELAY);
                    drawSystemPowerCardLocked();
                    xSemaphoreGive(mutex_display);
                }
            } else if (inRect(rx, ry, 604, 320, 174, 70)) {
                m_modal = MODAL_FACTORY_RESET;
                xSemaphoreTake(mutex_display, portMAX_DELAY);
                drawFactoryResetModalLocked();
                xSemaphoreGive(mutex_display);
            }
            return true;
        }

        return true;
    }
};

ModernUI modernUI;
// ==================== END OF PART 6 OF 6 ====================
