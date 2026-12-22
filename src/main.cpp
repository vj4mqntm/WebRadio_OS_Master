// ==================== PART 1 OF 8 (START OF FILE) ====================
#include "main.h"
#include "mwr_src/common.h"
#include "mwr_src/index.h"
#include "mwr_src/index.js.h"
#include "mwr_src/layout.hpp"
#include <NetworkClient.h>
#include <NetworkClientSecure.h>
#if defined(CONFIG_IDF_TARGET_ESP32P4)
#include <ESP_HostedOTA.h>
#if __has_include(<esp_hosted.h>)
#include <esp_hosted.h>
#endif
#endif
#include <cJSON.h>
#include "mwr_src/radiobrowser.hpp"
#include "mwr_src/modern_ui.hpp"

static volatile bool s_f_streamLoopAbort  = false;
static volatile bool s_f_mediaEof         = false;
static volatile bool s_f_displayOff       = false;
static uint32_t      s_dispOffFirstTapMs  = 0;
static bool          s_f_dispOffPressDown = false;
static uint8_t       s_reconnBurstCount   = 0;
static uint32_t      s_reconnBurstStartMs = 0;
static volatile bool s_f_decodeFailHeal       = false;
static volatile bool s_f_audioDecodedOk       = false;
static volatile bool s_f_audioStreamFail      = false;
static char          s_audioFailReason[96]    = {0};
static uint8_t       s_syncwordFailCount      = 0;
static volatile bool s_f_hlsResync            = false;
static uint8_t       s_midStream404Count      = 0;
static uint32_t      s_midStream404StartMs    = 0;
static uint32_t      s_lastHlsResyncMs        = 0;
static bool          s_f_forceHealCurrent     = false;
static bool          s_f_healTriedForThisTune = false;
static String        s_curStreamHost;
static uint32_t      s_webConnectMs           = 0;
decltype(s_tone) s_userTone{};
void connecttohost(ps_ptr<char> host);
extern bool s_deadPopActive;
extern bool s_otaPopActive;
static bool s_f_wakeOnTouch = false;
static bool s_f_syncResumeAudio = false;
static bool s_f_webTerminal = false;
bool startSyncWithAudioPause(const char* reason);
void pauseAudioForActiveSync();
const char* getHostFwVersionStr() {
    static char s_hVer[24] = "";
    if (s_hVer[0] != 0) return s_hVer;
#ifdef ESP_HOSTED_VERSION_MAJOR_1
    snprintf(s_hVer, sizeof(s_hVer), "%u.%u.%u",
             (unsigned)ESP_HOSTED_VERSION_MAJOR_1,
             (unsigned)ESP_HOSTED_VERSION_MINOR_1,
             (unsigned)ESP_HOSTED_VERSION_PATCH_1);
    return s_hVer;
#else
    return "N/A";
#endif
}
const char* getC6FwVersionStr() {
    static char s_c6Ver[24] = "";
    if (s_c6Ver[0] != 0) return s_c6Ver;
#if defined(CONFIG_IDF_TARGET_ESP32P4) && \
    (__has_include(<esp_hosted.h>) || \
     __has_include(<esp_hosted_api.h>))
    esp_hosted_coprocessor_fwver_t fv{};
    if (esp_hosted_get_coprocessor_fwversion(&fv) == ESP_OK) {
        snprintf(s_c6Ver, sizeof(s_c6Ver), "%u.%u.%u",
                 (unsigned)fv.major1,
                 (unsigned)fv.minor1,
                 (unsigned)fv.patch1);
        return s_c6Ver;
    }
#endif
    return "N/A";
}
void queueFastStationTune(const char* filePath,
                          uint16_t staNr,
                          const char* previewName);
static bool     s_f_pendingTune   = false;
static uint16_t s_pendingTuneSta  = 0;
static String   s_pendingTuneFile = "";
enum DeadPopKind : uint8_t {
    DEAD_POP_AUTO = 0,
    DEAD_POP_GENERIC,
    DEAD_POP_AIR_OFFAIR,
    DEAD_POP_NET_TIMEOUT
};
void armDeadStationPopup(const char* reason, uint16_t staNr = 0);
static void armDeadStationPopupEx(const char* reason, uint16_t staNr, DeadPopKind kind);
static bool isAirStationContext(uint16_t staNr = 0, const char* urlOpt = nullptr);
void checkDeadStationPopup();
static void checkOtaModalTimeout();
static void syncAudioMeterTaskState();

// clang-format off
/*****************************************************************************************************************************************************
    WebRadioOS -- Webradio receiver for ESP32 P4 4.3 Touch Display

    First release on 10/10/2015                                                                                                      */char Version[] ="\
    Version 6.7 - 19, December 2026                                                                                                               ";
/*****************************************************************************************************************************************************/
// clang-format on

// —————————————————————————————————————————————————————————————————————————————
// 📌📌📌  S E T U P  📌📌📌
// —————————————————————————————————————————————————————————————————————————————

void setup() {
    s_version = Version;
    s_version.trim();
    Serial.begin(MONITOR_SPEED);
    Serial.setTimeout(30);

    printf("\n\n");
    printfln(s_tag.none, "");
    printfln(s_tag.none, "             " ANSI_ESC_YELLOW " ***************************************************** ");
    printfln(s_tag.none, "             " ANSI_ESC_YELLOW " *     WebRadio OS {:29}    * " ANSI_ESC_RESET "      ", s_version);
    printfln(s_tag.none, "             " ANSI_ESC_YELLOW " ***************************************************** ");
    printfln(s_tag.none, "");

    mutex_rtc     = xSemaphoreCreateMutex();
    mutex_display = xSemaphoreCreateMutex();

    // Callbacks
    Audio::audio_info_callback = my_audio_info;
    dlna.dlna_client_callbak(on_dlna_client);
    bt_emitter.kcx_bt_emitter_callback(on_kcx_bt_emitter);
    webSrv.websrv_callbak(on_websrv);
    meteo.meteo_callback(on_meteo);
    esp_log_level_set("*", ESP_LOG_WARN);
    esp_log_set_vprintf(log_redirect_handler);
    if (!get_esp_items(&s_resetReason, &s_f_FFatFound)) return;

    s_f_brightnessIsChangeable = setupBacklight(TFT_BL);

    if (IR_PIN >= 0) {
        pinMode(IR_PIN, INPUT_PULLUP);
    }

    pref.begin("Pref", false);

    if (!detect_i2_c_devices(&i2cBusOne, I2C_SDA, I2C_SCL, &s_i2c_items)) {
        printfln(s_tag.setup, "No i2c device found");
    }

    if (s_i2c_items.bh1750_found) {
        BH1750.begin(&i2cBusOne, s_i2c_items.bh1750_addr);
        BH1750.setResolutionMode(BH1750.ONE_TIME_H_RESOLUTION_MODE);
        BH1750.setSensitivity(BH1750.SENSITIVITY_ADJ_MAX);
    }

    if (s_i2c_items.es8311_found) {
        bool res = es8311.begin(&i2cBusOne, s_i2c_items.es8311_addr);
        if (res) {
            es8311.setBitsPerSample(32);
            es8311.setVolume(80);
            audio.forceMono(true);
            // Datasheet-calibrated ES8311 fix: clean 32-bit I2S (0x09=0x10), -3.0dB headroom (0x32=0xB9),
            // full analog bias (0x10), Delta-Sigma dither ON (0x31), DRC OFF (0x34), soft ramp + DAC EQ bypass (0x37)
            auto esRd = [&](uint8_t reg) -> uint8_t {
                i2cBusOne.beginTransmission(s_i2c_items.es8311_addr);
                i2cBusOne.write(reg);
                if (i2cBusOne.endTransmission(false) != 0) return 0xFF;
                if (i2cBusOne.requestFrom((uint16_t)s_i2c_items.es8311_addr, (uint8_t)1, (uint8_t)true) != 1) return 0xFF;
                return i2cBusOne.available() ? i2cBusOne.read() : 0xFF;
            };
            auto esWr = [&](uint8_t reg, uint8_t val) {
                i2cBusOne.beginTransmission(s_i2c_items.es8311_addr);
                i2cBusOne.write(reg);
                i2cBusOne.write(val);
                i2cBusOne.endTransmission();
            };
            uint8_t b09 = esRd(0x09), b0F = esRd(0x0F), b10 = esRd(0x10);
            uint8_t b31 = esRd(0x31), b32 = esRd(0x32), b34 = esRd(0x34), b37 = esRd(0x37);
            printfln(s_tag.setup, "ES8311 before: 09=0x{:02X} 0F=0x{:02X} 10=0x{:02X} 31=0x{:02X} 32=0x{:02X} 34=0x{:02X} 37=0x{:02X}",
                     b09, b0F, b10, b31, b32, b34, b37);
            esWr(0x09, 0x10);                           // Clean 32-bit Philips I2S (fixes OR-corrupted 0x1C word length)
            esWr(0x0F, 0x00);                           // Full-performance DAC & DAC VREF (no low-power mode)
            esWr(0x10, (uint8_t)((b10 & 0xE3) | 0x1C)); // Higher DAC bias + level-3 analog bias for lowest THD+N
            esWr(0x31, (uint8_t)(b31 & ~0x74));         // Unmuted, normal phase, Delta-Sigma dither ON
            esWr(0x12, 0x00);                           // Ensure DAC powered up
            esWr(0x13, 0x10);                           // Ensure HP output driver enabled
            esWr(0x32, 0xC2);                           // +1.5 dB clean loudness headroom on both revs (no amp clip)
            esWr(0x34, 0x00);                           // DRC OFF for natural dynamics
            esWr(0x37, 0x48);                           // Soft ramp (0.25dB/32 LRCK) + DAC EQ bypass
            printfln(s_tag.setup, "ES8311 tuned : 09=0x{:02X} 0F=0x{:02X} 10=0x{:02X} 31=0x{:02X} 32=0x{:02X} 34=0x{:02X} 37=0x{:02X}",
                     esRd(0x09), esRd(0x0F), esRd(0x10), esRd(0x31), esRd(0x32), esRd(0x34), esRd(0x37));
        }
    }
    if (s_i2c_items.pcm5122_found) {
        pcm5122.begin(&i2cBusOne, s_i2c_items.pcm5122_addr);
        pcm5122.setVolume(100);
    }

    set_tft_items();
    set_tp_items();
    if (!init_SD_card()) return;

    defaultsettings();
    if (s_sleepMode > 2) s_sleepMode = 2;
    s_f_sleeping     = false;    // Always boot into RADIO with audio playing
    s_lastActivityMs = millis(); // Start screensaver inactivity timer
    // FFat unused (all assets/stations live on SD_MMC)

    getTFT().fillRect(0, 0, displayConfig.dispWidth, displayConfig.dispHeight, TFT_BLACK);
    getTFT().copyFramebuffer(FB_VISIBLE, FB_BACKGROUND, 0, 0, displayConfig.dispWidth, displayConfig.dispHeight);
    setTFTbrightness(s_brightness);
    modernUI.showBootSplash("Initializing SD Card...", 15, false);
    vTaskDelay(pdMS_TO_TICKS(60));
    modernUI.showBootSplash("SD Card Ready", 30, true);
    updateSettings();
    vTaskDelay(pdMS_TO_TICKS(80));

    modernUI.showBootSplash("Connecting Wi-Fi...", 40, false);
    bool wifiOk = connectToWiFi();
    modernUI.showBootSplash(wifiOk ? "Wi-Fi Connected" : "Wi-Fi Setup Required", 60, wifiOk);
    vTaskDelay(pdMS_TO_TICKS(80));
    modernUI.showBootSplash("Loading Audio & Services...", 70, false);

    placingGraphicObjects();

    audio.settings.VU_LEVEL            = s_f_vu_meter_enabled;
    audio.settings.FREQ_LS_HZ          = 220;   // Clear punchy bass inside onboard speaker range
    audio.settings.FREQ_PEAK_HZ        = 1000;  // Natural vocal body (avoids harsh 1.8 kHz peak)
    audio.settings.FREQ_HS_HZ          = 8500;  // Soft airy treble (avoids 6 kHz sibilance)
    audio.settings.QUALITY_SLOPE       = 0.707f; // Crisp musical Butterworth shelf slope
    audio.settings.SPECTRUM            = s_f_spectrum_enabled;
    audio.settings.BT_DEV_NANE         = s_BTName;
    audio.settings.BT_SOURCE           = s_f_bt_power;
    audio.settings.BUFFER_TRESHOLD_HLS = 49152; // Keeps ~192 KB prefetch reserve for 169kbps+ AAC HLS
    audio.setAudioTaskCore(AUDIOTASK_CORE);

    audio.setConnectionTimeout(CONN_TIMEOUT, (CONN_TIMEOUT_SSL < 6000) ? 6000 : CONN_TIMEOUT_SSL);
    if (s_volume.volumeSteps < 21) s_volume.volumeSteps = 21;
    audio.setVolumeSteps(s_volume.volumeSteps);
    audio.setVolumeCurve([](float t) {
        float inv = 1.0f - t;
        return -42.0f * inv * inv; // Clean 0.0 dB ceiling + smooth loudness taper
    });

    audio.setVolume(0);
    audio.setPinout(I2S_BCLK, I2S_LRC, I2S_DOUT, I2S_MCLK);
    audio.setI2SCommFMT_LSB(I2S_COMM_FMT);

    printfln(s_tag.setup, "time zone: " ANSI_ESC_YELLOW "{}, {}", s_TZName, s_TZString);
    printfln(s_tag.setup, "station lists found: " ANSI_ESC_CYAN "{}" ANSI_ESC_RESET ", active file: " ANSI_ESC_YELLOW "{}", staMgnt.getGroupCount(), s_stationFile);
    printfln(s_tag.setup, "number of saved stations: " ANSI_ESC_CYAN "{}", staMgnt.getSumStations());
    printfln(s_tag.setup, "number of saved favourites: " ANSI_ESC_CYAN "{}", staMgnt.getSumFavStations());
    printfln(s_tag.setup, "current station number: " ANSI_ESC_CYAN "{}", s_cur_station);
    printfln(s_tag.setup, "current volume: " ANSI_ESC_CYAN "{}", s_volume.cur_volume);
    printfln(s_tag.setup, "volume steps: " ANSI_ESC_CYAN "{}", s_volume.volumeSteps);
    printfln(s_tag.setup, "volume after alarm: " ANSI_ESC_CYAN "{}", s_volume.volumeAfterAlarm);
    printfln(s_tag.setup, "last connected host: " ANSI_ESC_YELLOW "{}", s_settings.lastconnectedhost);
    printfln(s_tag.setup, "connection timeout: " ANSI_ESC_CYAN "{}" ANSI_ESC_RESET " ms", CONN_TIMEOUT);
    printfln(s_tag.setup, "connection timeout SSL: " ANSI_ESC_CYAN "{}" ANSI_ESC_RESET " ms", CONN_TIMEOUT_SSL);

    ir.begin();
    meteo.begin();
    meteo.set_coordinates(s_latiitude, s_longitude);
    meteo.set_timeZone(s_TZName);
    cls_weather.locale(&s_temperature_unit, &s_pressure_unit, &s_wind_speed_unit);
    cls_weather.setCityName(s_location);
    cls_weather.setSaverOpacity(s_saver_opacity);

    if (AMP_ENABLED >= 0) {
        pinMode(AMP_ENABLED, OUTPUT);
        digitalWrite(AMP_ENABLED, (AMP_EN_INVERSION == 0) ? HIGH : LOW);
        printfln(s_tag.setup, "On Board Amplifier pin is: " ANSI_ESC_CYAN "{}", AMP_ENABLED);
    }

    if (s_f_mute) {
        printfln(s_tag.setup, "volume is muted: (from " ANSI_ESC_CYAN "{}" ANSI_ESC_RESET ")", s_volume.cur_volume);
    }
    setI2STone();

    ticker100ms.attach(0.1, timer100ms);

    muteChanged(s_f_mute);

    if (BT_EMITTER_RX >= 0) bt_emitter.begin();

    rec_buffer.alloc_array(REC_BUFFER_SIZE, "rec_buffer");
    writeBuffer.alloc_array(WRITE_CHUNK_SIZE, "writeBuffer");
    xTaskCreatePinnedToCore(wavWriterTask, "wavWriter", 8192, nullptr, 1, nullptr, 1);
    printfln(s_tag.setup, "Recorder task started, free heap: " ANSI_ESC_CYAN "{}", ESP.getFreeHeap());

    s_stationURL     = s_settings.lastconnectedhost;
    s_lastActivityMs = millis();
    rbSync.begin();
    setTFTbrightness(s_brightness);

    if (WiFi.isConnected()) {
        if (s_resetReason == ESP_RST_POWERON ||
            s_resetReason == ESP_RST_SW ||
            s_resetReason == ESP_RST_SDIO ||
            s_resetReason == ESP_RST_DEEPSLEEP) {
            s_state = NONE;
        }
        setupOTA();
    } else {
        s_state = NONE;
        changeState(WIFI_SETTINGS, 0);
        return;
    }

    modernUI.showBootSplash("Audio & Services Ready", 82, true);
    vTaskDelay(pdMS_TO_TICKS(80));
    modernUI.showBootSplash("Resuming Last Audio...", 92, false);

    s_start_counter = 1;
    modernUI.showBootSplash("WebRadio OS Ready", 100, true);
    vTaskDelay(pdMS_TO_TICKS(80));
    printfln(s_tag.setup, "screensaver timeout: " ANSI_ESC_CYAN "{}" ANSI_ESC_RESET " min (0=Off)", s_screensaver_min);
}
// ==================== END OF PART 1 OF 8 ====================
// ==================== PART 2 OF 8 ====================
// —————————————————————————————————————————————————————————————————————————————
// 📌📌📌  L O O P  📌📌📌
// —————————————————————————————————————————————————————————————————————————————

void loop() {
    static uint8_t s_audioDrainYieldDiv = 0;
    if (!s_f_isWebConnected || audio.inBufferFilled() >= 393216 || (++s_audioDrainYieldDiv & 3) == 0) {
        vTaskDelay(1);
    }
    if (WiFi.isConnected()) ArduinoOTA.handle();
    if (s_f_otaRunning) return;
    dlna.loop();
    audio.loop();
    if (s_f_isWebConnected && !s_f_pauseResume) {
        const bool     lowOrInit  = (s_sampleRate == 0 || audio.inBufferFilled() < 196608);
        const uint8_t  maxBurst   = lowOrInit ? 48 : 16;
        const uint32_t burstStart = millis();
        for (uint8_t k = 0; k < maxBurst && audio.inBufferFilled() < 458752 && audio.inBufferFree() > 8192; k++) {
            uint32_t before = audio.inBufferFilled();
            audio.loop();
            if (!lowOrInit && audio.inBufferFilled() <= before) break;
            if ((millis() - burstStart) >= 12UL) break;
        }
    }
    s_f_audioLowBuf = (s_f_isWebConnected && !s_f_pauseResume && audio.inBufferFilled() < 98304);
    webSrv.loop();
    ftpSrv.handleFTP();
    ir.loop();
    meteo.loop();
    getTP().loop();
    bt_emitter.loop();
    getTFT().loop();
    BH1750.loop();
    rbSync.loop();
    if (s_f_pendingTune) {
        s_f_pendingTune = false;
        uint16_t tSta = s_pendingTuneSta;
        String tFile  = s_pendingTuneFile;
        s_pendingTuneFile = "";
        bool fileOk = true;
        if (tFile.length() > 0 &&
            !s_stationFile.equals(tFile.c_str())) {
            ps_ptr<char> fp(tFile.c_str());
            fileOk = staMgnt.loadStationFile(fp);
            if (fileOk) s_stationFile = staMgnt.getActiveFilePath();
        }
        if (fileOk && tSta >= 1) {
            setStationByNumber(tSta);
            updateSettings();
        }
    }

    // clang-format off
    if (s_start_counter) s_start_counter++;
    if (s_start_counter == 10)                       { MDNS.begin("WebRadio"); }
    if (s_start_counter == 20)                       { MDNS.addService("esp32", "tcp", 80); }
    if (s_start_counter == 30 && WiFi.isConnected()) { ArduinoOTA.begin(); }
    if (s_start_counter == 40)                       { ftpSrv.begin(SD_MMC, FTP_USERNAME, FTP_PASSWORD); }
    if (s_start_counter == 50)                       { setRTC(s_TZString); }
    if (s_start_counter == 80)                       { dlna.seekServer(); }
    if (s_start_counter == 90)                       { webSrv.begin(80, 81, "WebRadioOS", s_version); }
    if (s_start_counter == 100)                      { s_f_update_meteo_data = true; }
    if (s_start_counter == 110 && s_f_sleeping)      { fall_asleep(); s_start_counter = 255; }
    if (s_start_counter == 130)                      { if (s_state != RADIO) { s_state = RADIO; s_subState_radio = 0; s_ir_btn_select = UNDEFINED; webSrv.send("changeState=", "RADIO"); modernUI.showHome(); } if (!s_f_isWebConnected && !modernUI.isMediaMode()) setStation(s_cur_station); }
    if (s_start_counter == 255)                      { s_start_counter = 0; }
    // clang-format on

    if (!s_f_webTerminal) {
        std::lock_guard<std::mutex> lock(mutex_print);
        while (s_logBuffer.size() > 64) s_logBuffer.pop_back();
    } else {
        std::vector<ps_ptr<char>> batch;
        batch.reserve(4);
        {
            std::lock_guard<std::mutex> lock(mutex_print);
            while (!s_logBuffer.empty() && batch.size() < 4) {
                batch.push_back(std::move(s_logBuffer.back()));
                s_logBuffer.pop_back();
            }
        }
        for (auto& entry : batch) {
            if (entry.strlen() > 0 && entry.strlen() < 2048) {
                webSrv.send("serTerminal=", entry);
            }
        }
    }

    if (s_f_dlnaBrowseServer) {
        s_f_dlnaBrowseServer = false;
        dlna.browseServer(s_currDLNAsrvNr, s_dlnaHistory[s_dlnaLevel].objId, s_totalNumberReturned);
    }
    s_f_clearLogo        = false;
    s_f_clearStationName = false;

    if (s_f_playlistEnabled) {
        if (!audio.isRunning() && !s_f_pauseResume) { processPlaylist(); }
    }

    // ----------------------------------------- 0.1 SEC -----------------------------------------
    if (s_f_100ms) {
        s_f_100ms = false;
        handleTimeCounter();
        checkDeadStationPopup();
        checkOtaModalTimeout();
        syncAudioMeterTaskState();
        if (!s_f_syncPopupActive && !s_otaPopActive && !s_deadPopActive && !s_f_sleeping && !s_f_screensaverActive && modernUI.isActive()) {
            modernUI.tick100ms();
        }
        if (s_f_displayOff) {
            s_lastActivityMs = millis();
        } else {
            checkSyncReminderPopup();
        }

        if (s_f_streamLoopAbort) {
            s_f_streamLoopAbort = false;
            audio.stopSong();
            s_f_isWebConnected = false;
            s_streamTitle      = "Stream incompatible / unstable";
            s_f_newStreamTitle = true;
            printfln(s_tag.action, ANSI_ESC_RED "Stopped incompatible/unstable stream after repeated disconnects");
            if (isAirStationContext()) {
                armDeadStationPopupEx("AIR stream interrupted / off-air (link kept)", 0, DEAD_POP_AIR_OFFAIR);
            } else {
                armDeadStationPopupEx("Stream incompatible or repeated disconnects", 0, DEAD_POP_GENERIC);
            }
        }
        if (s_f_decodeFailHeal) {
            s_f_decodeFailHeal = false;
            audio.stopSong();
            s_f_isWebConnected = false;
            if (!s_f_healTriedForThisTune && s_cur_station > 0 && s_curStreamHost.length() > 8 && WiFi.isConnected() && !modernUI.isMediaMode()) {
                printfln(s_tag.action, ANSI_ESC_YELLOW "Corrupt/undecodable audio (syncword errors) -> forcing on-the-fly heal...");
                s_f_forceHealCurrent = true;
                ps_ptr<char> retryHost;
                retryHost = s_curStreamHost.c_str();
                connecttohost(retryHost);
            } else {
                s_streamTitle      = "Stream audio corrupt / unsupported";
                s_f_newStreamTitle = true;
                printfln(s_tag.action, ANSI_ESC_RED "Stopped undecodable stream after repeated syncword errors");
                armDeadStationPopup("Stream audio corrupt or unsupported codec");
            }
        }
        if (s_f_audioStreamFail) {
            s_f_audioStreamFail = false;
            if (!modernUI.isMediaMode() && !modernUI.isPaused() && WiFi.isConnected() && !s_deadPopActive) {
                audio.stopSong();
                s_f_isWebConnected = false;
                armDeadStationPopup(s_audioFailReason[0] ? s_audioFailReason : "Stream connection / HTTP error");
            }
        }
        if (s_webConnectMs != 0) {
            if (!s_f_isWebConnected || modernUI.isMediaMode() || modernUI.isPaused() || s_deadPopActive || s_sampleRate > 0 || s_decoderBitRate > 0) {
                s_webConnectMs = 0;
            } else if (WiFi.isConnected() && (millis() - s_webConnectMs) > 15000UL) {
                s_webConnectMs     = 0;
                audio.stopSong();
                s_f_isWebConnected = false;
                s_streamTitle      = "Stream stalled (no audio data)";
                s_f_newStreamTitle = true;
                printfln(s_tag.action, ANSI_ESC_RED "Stalled stream (no audio after 15s) -> stopped");
                if (isAirStationContext()) {
                    armDeadStationPopupEx("No live audio data (AIR station likely off-air)", 0, DEAD_POP_AIR_OFFAIR);
                } else {
                    armDeadStationPopupEx("Stream stalled - server sent no audio data", 0, DEAD_POP_NET_TIMEOUT);
                }
            }
        }
        if (s_f_hlsResync) {
            s_f_hlsResync = false;
            uint32_t nowMs = millis();
            if (s_f_isWebConnected && !modernUI.isMediaMode() && !modernUI.isPaused() &&
                !s_f_pauseResume && !s_deadPopActive && WiFi.isConnected() &&
                (nowMs - s_lastHlsResyncMs) >= 8000UL) {
                s_lastHlsResyncMs = nowMs;
                printfln(s_tag.audio_info, ANSI_ESC_YELLOW "HLS live-edge 404 drift -> resyncing playlist...");
                audio.stopSong();
                s_f_reconnect = true;
            }
        }
        {
            static uint32_t s_rebufStallMs  = 0;
            static uint32_t s_lastAutoRecMs = 0;
            if (s_f_isWebConnected && !modernUI.isMediaMode() && !modernUI.isPaused() &&
                !s_f_pauseResume && !s_deadPopActive && WiFi.isConnected() &&
                s_sampleRate > 0 && audio.inBufferFilled() < 24576) {
                uint32_t nowMs = millis();
                if (s_rebufStallMs == 0) {
                    s_rebufStallMs = nowMs;
                } else if ((nowMs - s_rebufStallMs) >= 5000UL && (nowMs - s_lastAutoRecMs) >= 10000UL) {
                    s_rebufStallMs  = 0;
                    s_lastAutoRecMs = nowMs;
                    printfln(s_tag.audio_info, ANSI_ESC_YELLOW "Rebuffer stalled >5s (<24KB) -> auto-reconnecting stream...");
                    audio.stopSong();
                    s_f_reconnect = true;
                }
            } else {
                s_rebufStallMs = 0;
            }
        }
        if (s_f_mediaEof) {
            s_f_mediaEof = false;
            if (!s_f_playlistEnabled && modernUI.isMediaMode() && !s_f_pauseResume) {
                modernUI.onMediaEof();
            }
        }
        if (s_f_reloadLogo) {
            s_f_reloadLogo = false;
            modernUI.invalidateLogo();
            if (s_state == RADIO && !s_f_sleeping && !s_f_screensaverActive && !s_f_syncPopupActive && !s_deadPopActive && modernUI.isActive()) {
                modernUI.updateNowPlaying();
            }
            webSrv.send("stationLogo=", getLogoPath());
        }

        if (!s_f_rtc) { s_f_rtc = rtc.hasValidTime(); }
        static bool ntpLogged = false;
        if (s_f_rtc && !ntpLogged) {
            ntpLogged = true;
            s_time    = rtc.get_rtime();
            printfln(s_tag.rtime_info, ANSI_ESC_GREEN "NTP time synced: {:04}-{:02}-{:02} {:02}:{:02}:{:02}",
                     s_time.year, s_time.month, s_time.day, s_time.hour, s_time.minute, s_time.second);
        }

        // Volume / Mute sync
        if (!s_f_mute) {
            if (audio.getVolume() != s_volume.cur_volume) { audio.setVolume(s_volume.cur_volume, 1); }
        } else {
            if (audio.getVolume() != 0) { audio.setVolume(0); }
        }

        if (s_f_esp_restart && s_timestamp < millis()) {
            s_f_esp_restart = false;
            safeRestart();
        }
    }

    // ----------------------------------------- 1 SEC -----------------------------------------
    if (s_f_1sec) {
        s_f_1sec = false;

        s_time = rtc.get_rtime();
        s_totalRuntime++;
        uint16_t minuteOfTheDay = rtc.getMinuteOfTheDay();
        uint8_t  weekDay        = rtc.getweekday();
        if (!s_otaPopActive && !s_f_syncPopupActive && !s_deadPopActive) {
            cls_weather.setWeekday(weekDay);
            cls_weather.update_time(s_time);
        }

        static uint8_t semaphore = 0;
        if (!semaphore) { s_f_alarm = isAlarm(weekDay, s_alarmdays, minuteOfTheDay, s_alarmtime) && s_f_rtc; }
        if (s_f_alarm) { semaphore++; }
        if (semaphore) { semaphore++; }
        if (semaphore >= 65) { semaphore = 0; }

        // Alarm Management
        if (s_f_alarm) {
            s_f_alarm = false;
            if (s_f_sleeping || s_f_screensaverActive)
                wake_up(RINGING, 0);
            else
                changeState(RINGING, 0);
        }

        if (s_f_eof_alarm) {
            s_f_eof_alarm       = false;
            s_volume.cur_volume = s_volume.volumeAfterAlarm;
            changeState(RADIO, 0);
        }

        if (rbSync.isRunning() &&
            (s_f_isWebConnected || s_f_isFSConnected ||
             audio.isRunning())) {
            pauseAudioForActiveSync();
            printfln(s_tag.action,
              ANSI_ESC_CYAN "Paused audio during active sync");
        }
        bool justUpdatedStations = false;
        if (s_f_stationsChanged && !rbSync.isRunning()) {
            s_f_stationsChanged = false;
            justUpdatedStations = true;
            staMgnt.updateStationsList();
            s_stationFile = staMgnt.getActiveFilePath();
            if (s_cur_station < 1 ||
                s_cur_station > staMgnt.getSumStations()) {
                s_cur_station = 1;
            }
            if (modernUI.isActive() && !s_deadPopActive &&
                !s_f_syncPopupActive) {
                modernUI.updateStationPanel();
            }
            webSrv.send("syncInfo=", rbSync.getSyncInfoJson());
        }
        if (s_f_syncResumeAudio && !rbSync.isRunning() &&
            !s_f_stationsChanged) {
            s_f_syncResumeAudio = false;
            if (!modernUI.isPaused() && !s_f_sleeping &&
                !s_f_otaRunning && WiFi.isConnected() &&
                !modernUI.isMediaMode() && !s_f_isWebConnected) {
                printfln(s_tag.action,
                  ANSI_ESC_GREEN "Sync done -> resuming {}",
                  s_cur_station);
                setStation(s_cur_station);
            }
        }
        if (justUpdatedStations) {
            uint32_t cnt = rbSync.getSyncedStations();
            if (cnt == 0) cnt = rbSync.getDeviceTotalStations();
            modernUI.showSyncCompleteModal(cnt);
        }

        // Update Display & Hourly Time Speech trigger (runs even during idle screensaver)
        if (!s_f_sleeping && s_time.minute == 59 && s_time.second == 53) {
            s_f_timeSpeech = true;
        }
        if ((!s_f_sleeping && !s_f_screensaverActive && !s_otaPopActive && !s_deadPopActive && !s_f_syncPopupActive) || s_state == RINGING) {
            if (modernUI.isActive()) modernUI.tick1s();
            if (s_f_newBitRate) s_f_newBitRate = false;
            if (s_f_newStationName) {
                s_f_newStationName = false;
                showStationName();
            }
        }

        // Update Meteo
        if (s_f_update_meteo_data && !s_deadPopActive && (!s_repeat.next_attempt || (int32_t)(millis() - s_repeat.next_attempt) >= 0)) {
            if (!s_repeat.repeats_yet) {
                printfln(s_tag.meteo_info, ANSI_ESC_GREEN "Requesting Open-Meteo for {} ({}, {}) TZ={}",
                         s_location, s_latiitude, s_longitude, s_TZName);
            }
            bool res = meteo.send_request();
            if (!res) {
                printfln(s_tag.meteo_info, ANSI_ESC_YELLOW "Open-Meteo request failed, try again in 60s");
                if (!s_repeat.repeats_yet) {
                    s_repeat.repeats_yet  = true;
                    s_repeat.next_attempt = millis() + 60000;
                } else {
                    s_f_update_meteo_data = false;
                    s_repeat.reset();
                    printfln(s_tag.meteo_info, ANSI_ESC_RED "Open-Meteo request failed");
                }
            } else {
                s_f_update_meteo_data = false;
                s_repeat.reset();
            }
        }

        if (s_f_update_meteo_display && !s_otaPopActive && !s_deadPopActive && !s_f_syncPopupActive) {
            s_time = rtc.get_rtime();
            cls_weather.update_display();
            printfln(s_tag.meteo_info, ANSI_ESC_GREEN "Weather clock updated at {:02}:{:02} (sleepMode={})",
                     s_time.hour, s_time.minute, s_sleepMode);
            s_f_update_meteo_display = false;
        }

        if ((s_time.minute % 15 == 0) && s_time.second == 0)  s_f_update_meteo_data    = true;
        if ((s_time.minute % 15 == 0) && s_time.second == 15) s_f_update_meteo_display = true;

        // Moving OLED Clock Screensaver
        if (!s_f_sleeping && !s_f_screensaverActive && !s_f_displayOff && !s_f_otaRunning && !s_otaPopActive && !s_f_syncPopupActive && !s_deadPopActive && !modernUI.isModalOpen() && s_screensaver_min > 0 &&
            s_state != RINGING && s_state != WIFI_SETTINGS &&
            (millis() - s_lastActivityMs) >= (uint32_t)s_screensaver_min * 60000UL) {
            s_f_screensaverActive = true;
            modernUI.hide();
            applySaverBrightness();
            audio.settings.VU_LEVEL = false;
            audio.settings.SPECTRUM = false;
            cls_weather.setNowPlaying(getStationName(),
                                      (s_streamTitle.valid() && s_streamTitle.strlen() > 0) ? s_streamTitle : s_icyDescription,
                                      !s_f_sleeping && !s_f_mute);
            cls_weather.setScreensaverMode(true);
            cls_weather.show();
            printfln(s_tag.action, ANSI_ESC_GREEN "Moving screensaver active ({} min idle)", s_screensaver_min);
        }

        // Hourly Time Speech Announcement
        static bool f_resume = false;
        if (s_f_timeSpeech) {
            s_f_timeSpeech = false;
            uint8_t hour   = s_time.hour + 1;
            if (hour == 24) hour = 0;
            if (s_f_timeAnnouncement && !s_f_mute && !s_f_sleeping && !rbSync.isRunning() && s_state == RADIO && !modernUI.isMediaMode()) {
                f_resume = true;
                s_f_eof  = false;
                ps_ptr<char> p;
                p.assignf("/voice_time/{}/{:02}.mp3", s_timeSpeechLang, hour);
                if (!SD_MMC.exists(p.c_get())) {
                    p.assignf("/voice_time/{}/{}_00.mp3", s_timeSpeechLang, hour);
                }
                connecttoFS("SD_MMC", p);
            } else {
                printfln(s_tag.action, "Time announcement at " ANSI_ESC_CYAN "{}" ANSI_ESC_RESET " o'clock is silent", hour);
            }
        }
        if (f_resume && s_f_eof) {
            f_resume = false;
            s_f_eof  = false;
            setStation(s_cur_station);
            return;
        }

        // Audio Duration
        if (audio.isRunning()) {
            s_audioFileDuration = audio.getAudioFileDuration();
            if (s_audioFileDuration > 0) {
                s_audioCurrentTime = audio.getAudioCurrentTime();
                ps_ptr<char> act;
                act.set_name("act");
                act.assignf(ANSI_ESC_GREEN "AudioCurrentTime {}:{:02}s, ", s_audioCurrentTime / 60, s_audioCurrentTime % 60);
                act.appendf("AudioFileDuration {}:{:02}s", s_audioFileDuration / 60, s_audioFileDuration % 60);
                printfcr(s_tag.action, "{}", act);
            }
        }

        // Stream Title, Lyrics, ICY Description, Metadata & Codec
        if (s_f_newStreamTitle) {
            s_f_newStreamTitle = false;
            if (s_state == RADIO) {
                if (s_streamTitle.valid() && s_streamTitle.strlen() > 0) {
                    showStreamTitle(s_streamTitle);
                } else if (s_icyDescription.valid() && s_icyDescription.strlen() > 0) {
                    showStreamTitle(s_icyDescription);
                    s_f_newIcyDescription = false;
                    webSrv.send("icy_description=", s_icyDescription);
                } else {
                    showStreamTitle("");
                }
            }
            webSrv.send("streamtitle=", s_streamTitle);
        }
        if (s_f_newLyrics) {
            s_f_newLyrics = false;
            if (s_state == RADIO) showStreamTitle(s_lyrics);
        }
        if (s_f_newIcyDescription) {
            if (s_state == RADIO) s_f_newMetadata = true;
            webSrv.send("icy_description=", s_icyDescription);
            s_f_newIcyDescription = false;
        }
        if (s_f_newMetadata) {
            s_f_newMetadata = false;
            if (!s_f_sleeping && !s_f_screensaverActive && !s_f_syncPopupActive && !s_deadPopActive && modernUI.isActive()) {
                modernUI.updateNowPlaying();
            }
        }
        if (s_cur_Codec == 0) {
            uint8_t c = audio.getCodec();
            if (c != 0 && c < 9) {
                s_cur_Codec = c;
                printfln(s_tag.audio_codec, ANSI_ESC_YELLOW "{}", codecname[c]);
                if (s_state == RADIO || modernUI.isActive()) s_f_newMetadata = true;
            }
        }

        if (s_f_connectToLastStation) {
            s_f_connectToLastStation = false;
            setStation(s_cur_station);
        }

        // SD WAV Recorder
        if (s_f_recording) {
            if (audio.isRunning() && !recorder.running && !recorder.startRequested) {
                uint32_t sr             = audio.getSampleRate();
                recorder.sampleRate     = (sr >= 8000 && sr <= 96000) ? sr : 44100;
                recorder.startRequested = true;
                printfln(s_tag.action, "Start recording ({} Hz)", recorder.sampleRate);
            }
        } else {
            recorder.startRequested = false;
            if (recorder.running && !recorder.stopRequested) {
                printfln(s_tag.action, "Stop recording");
                recorder.stopRequested = true;
            }
        }

        if (s_f_reconnect && WiFi.isConnected() && !rbSync.isRunning()) {
            s_f_reconnect = false;
            if (!modernUI.isMediaMode() && s_cur_station > 0) setStation(s_cur_station);
            else if (s_stationURL.valid() && s_stationURL.strlen() > 8) connecttohost(s_stationURL);
            else connecttohost(s_settings.lastconnectedhost.get());
        }
        if (s_f_dlnaMakePlaylistOTF && s_f_dlna_browseReady) {
            s_f_dlnaMakePlaylistOTF = false;
            s_f_dlna_browseReady    = false;
        }
        if (s_f_dlna_browseReady) { s_f_dlna_browseReady = false; }

        // Wi-Fi Disconnect Guard
        if (s_f_wifi_credentials_fits && !WiFi.isConnected()) {
            if (!s_f_WiFi_lost) {
                printfln(s_tag.wifi_info, ANSI_ESC_YELLOW "Reconnecting to WiFi...");
                if (s_state == RADIO && !modernUI.isMediaMode()) audio.stopSong();
                s_f_WiFi_lost = true;
            }
        } else {
            if (s_f_WiFi_lost) {
                s_f_WiFi_lost = false;
                if (s_state == RADIO && !modernUI.isMediaMode() && !modernUI.isPaused()) {
                    if (s_cur_station > 0) setStation(s_cur_station);
                    else if (s_settings.lastconnectedhost.valid() && s_settings.lastconnectedhost.strlen() > 8) connecttohost(s_settings.lastconnectedhost);
                }
            }
        }

        // BT Emitter (Hardware Upgrade Ready)
        if (s_bt_emitter.found) {
            if (s_bt_emitter.enabled) {
                if (!s_f_sleeping) {
                    if (!bt_emitter.get_power_state()) bt_emitter.power_on(s_bt_emitter.mode);
                } else {
                    if (bt_emitter.get_power_state()) bt_emitter.power_off();
                }
            } else {
                if (bt_emitter.get_power_state()) { bt_emitter.power_off(); }
            }
            if (!bt_emitter.getMode().equals("NA") && bt_emitter.get_power_state() &&
                !bt_emitter.getMode().equals(s_bt_emitter.mode)) {
                bt_emitter.setMode(s_bt_emitter.mode);
            }
        }
    } // END s_f_1sec

    if (s_f_10sec) {
        s_f_10sec = false;
        updateSettings();
    }

    if (s_f_1min) {
        s_f_1min = false;
        if (s_sleeptime) {
            s_sleeptime--;
            if (!s_sleeptime) fall_asleep();
        }
        if (s_f_rtc && (s_f_sleeping || s_time.hour < 6)) {
            rbSync.requestAutoSync(s_time.hour < 6 ? "Night 00:00-06:00" : "Table Clock idle");
        }
    }

    if (s_f_1h) {
        s_f_1h = false;
    }

    // Serial Terminal Commands
    if (Serial.available()) {
        ps_ptr<char> r = Serial.readString().c_str();
        r.replace("\r", "");
        r.replace("\n", "");
        if (r.starts_with("ss=")) {
            uint8_t v = r.substr(3).to_uint8();
            if (v == 0 || v == 1 || v == 3 || v == 5 || v == 10 || v == 15 || v == 30) {
                s_screensaver_min = v;
                s_lastActivityMs  = millis();
                updateSettings();
                webSrv.send("screensaver=", s_screensaver_min);
                printfln(s_tag.action, ANSI_ESC_GREEN "Screensaver timeout set to {} min", s_screensaver_min);
            }
            return;
        }
        if (r == "c6ver") {
#if defined(CONFIG_IDF_TARGET_ESP32P4)
            esp_hosted_coprocessor_fwver_t fv{};
            esp_err_t e = esp_hosted_get_coprocessor_fwversion(&fv);
            if (e == ESP_OK) {
                printfln(s_tag.sys_info,
                  ANSI_ESC_CYAN "ESP32-C6 Co-Processor FW: {}.{}.{}",
                  fv.major1, fv.minor1, fv.patch1);
            } else {
                printfln(s_tag.sys_info,
                  ANSI_ESC_RED "C6 FW query failed (err={})", (int)e);
            }
#ifdef ESP_HOSTED_VERSION_MAJOR_1
            printfln(s_tag.sys_info,
              "ESP-Hosted Host Ver: {}.{}.{}",
              ESP_HOSTED_VERSION_MAJOR_1,
              ESP_HOSTED_VERSION_MINOR_1,
              ESP_HOSTED_VERSION_PATCH_1);
#endif
            bool upd = hostedHasUpdate();
            printfln(s_tag.sys_info,
              "C6 Update Available: {}", upd ? "YES" : "NO (Up to date)");
            if (upd) {
                printfln(s_tag.sys_info,
                  "C6 Update URL: {}", hostedGetUpdateURL());
            }
#else
            printfln(s_tag.sys_info, "ESP32-P4 only");
#endif
            return;
        }
        if (r == "c6ota") {
#if defined(CONFIG_IDF_TARGET_ESP32P4)
            if (!WiFi.isConnected()) {
                printfln(s_tag.action,
                  ANSI_ESC_RED "C6 OTA blocked: WiFi offline");
                return;
            }
            if (s_f_recording || recorder.running ||
                rbSync.isRunning()) {
                printfln(s_tag.action,
                  ANSI_ESC_YELLOW "C6 OTA blocked: rec/sync busy");
                return;
            }
            const char* u = hostedGetUpdateURL();
            if (!u || !u[0] ||
                (strstr(u, "c6") == nullptr &&
                 strstr(u, "C6") == nullptr)) {
                printfln(s_tag.action,
                  ANSI_ESC_RED "C6 OTA blocked: non-C6 URL");
                return;
            }
#if (__has_include(<esp_hosted.h>) || \
     __has_include(<esp_hosted_api.h>)) && \
    defined(ESP_HOSTED_VERSION_MAJOR_1)
            esp_hosted_coprocessor_fwver_t fv{};
            if (esp_hosted_get_coprocessor_fwversion(&fv) !=
                ESP_OK) {
                printfln(s_tag.action,
                  ANSI_ESC_RED "C6 OTA blocked: C6 read failed");
                return;
            }
            uint32_t c6V = (uint32_t)fv.major1 * 1000000UL +
                           (uint32_t)fv.minor1 * 1000UL +
                           (uint32_t)fv.patch1;
            uint32_t hV  = (uint32_t)ESP_HOSTED_VERSION_MAJOR_1 *
                           1000000UL +
                           (uint32_t)ESP_HOSTED_VERSION_MINOR_1 *
                           1000UL +
                           (uint32_t)ESP_HOSTED_VERSION_PATCH_1;
            char hStr[24];
            snprintf(hStr, sizeof(hStr), "%u.%u.%u",
              (unsigned)ESP_HOSTED_VERSION_MAJOR_1,
              (unsigned)ESP_HOSTED_VERSION_MINOR_1,
              (unsigned)ESP_HOSTED_VERSION_PATCH_1);
            if (c6V == hV) {
                printfln(s_tag.action,
                  ANSI_ESC_GREEN "C6 FW {} already matches Host",
                  hStr);
                return;
            }
            if (c6V > hV) {
                printfln(s_tag.action,
                  ANSI_ESC_YELLOW "C6 OTA blocked: C6 {}.{}.{} newer than Host {}",
                  fv.major1, fv.minor1, fv.patch1, hStr);
                return;
            }
            if (strstr(u, hStr) == nullptr) {
                printfln(s_tag.action,
                  ANSI_ESC_RED "C6 OTA blocked: URL mismatch (need {})", hStr);
                return;
            }
#endif
            if (!hostedHasUpdate()) {
                printfln(s_tag.action,
                  ANSI_ESC_GREEN "ESP32-C6 FW is up to date.");
                return;
            }
            s_f_otaRunning = true;
            ticker100ms.detach();
            audio.stopSong();
            s_f_isWebConnected = false;
            if (AMP_ENABLED >= 0) {
                digitalWrite(AMP_ENABLED,
                  (AMP_EN_INVERSION == 0) ? LOW : HIGH);
            }
            printfln(s_tag.action,
              ANSI_ESC_YELLOW "Starting C6 OTA ({}) - DO NOT UNPLUG",
              u);
            updateEspHostedSlave();
            printfln(s_tag.action,
              ANSI_ESC_GREEN "C6 OTA done - restarting in 3s...");
            vTaskDelay(pdMS_TO_TICKS(3000));
            ESP.restart();
#else
            printfln(s_tag.action, "c6ota is ESP32-P4 only");
#endif
            return;
        }
        if (r == "sync") {
            if (!startSyncWithAudioPause("Serial")) {
                printfln(s_tag.action, ANSI_ESC_YELLOW "RadioBrowser sync already running or offline");
            }
            return;
        }
        if (r == "popup") {
            showSyncReminderPopup();
            return;
        }
        if (r.starts_with("op=")) {
            uint8_t v = std::clamp<uint8_t>(r.substr(3).to_uint8(), 20, 100);
            s_saver_opacity = v;
            cls_weather.setSaverOpacity(s_saver_opacity);
            if (s_f_screensaverActive || (s_f_sleeping && s_sleepMode == 2)) applySaverBrightness();
            updateSettings();
            webSrv.send("saverOpacity=", s_saver_opacity);
            printfln(s_tag.action, ANSI_ESC_GREEN "Screensaver opacity set to {}%", s_saver_opacity);
            return;
        }
        user_input(r);
    }
}
// ==================== END OF PART 2 OF 8 ====================
// ==================== PART 3 OF 8 ====================
/*  ╔═══════════════════════════════════════════════════════════════════════════════════════════╗
    ║                               D E F A U L T S E T T I N G S                               ║
    ╚═══════════════════════════════════════════════════════════════════════════════════════════╝   */

boolean defaultsettings() {
    if (!SD_MMC.exists("/ir_buttons.json")) {
        File file = SD_MMC.open("/ir_buttons.json", "w", true);
        if (file) {
            file.write((uint8_t*)ir_buttons_json, sizeof(ir_buttons_json));
            file.close();
        }
    }
    irb.loadButtonsFromJSON("/ir_buttons.json");
    for (uint i = 0; i < s_settings.numOfIrButtons; i++) {
        MWR_LOG_DEBUG("0x{:04X},  {}", s_settings.irbuttons[i].val, s_settings.irbuttons[i].label);
        ir.set_irButtons(i, s_settings.irbuttons[i].val);
    }
    ir.set_irAddress(s_settings.irbuttons[42].val);

    if (!SD_MMC.exists("/settings.json")) {
        updateSettings();
    }

    File         file2      = SD_MMC.open("/settings.json", "r", false);
    size_t       file2_size = file2 ? file2.size() : 0;
    ps_ptr<char> jO;
    if (file2 && file2_size > 0) {
        jO.calloc(file2_size + 1);
        file2.readBytes(jO.get(), file2_size);
        s_settingsHash = simpleHash(jO);
        file2.close();
    } else {
        if (file2) file2.close();
        jO.assign("{}");
    }

    auto parseJson = [&](const char* s) {
        ps_ptr<char> res  = "0";
        int16_t      pos1 = jO.index_of(s, 0);
        if (pos1 < 0) {
            MWR_LOG_ERROR("index {} not found", s);
            return res;
        }
        int16_t pos2 = jO.index_of(":", pos1) + 1;
        int16_t pos3 = (jO[pos2] == '\"') ? (jO.index_of("\"", pos2 + 1) + 1) : jO.index_of(",", pos2);
        if (pos3 < 0) pos3 = jO.index_of("\n}", pos2);
        if (pos3 < 0) pos3 = jO.index_of("}", pos2);
        if (jO[pos2] == '\"') {
            pos2++;
            pos3--;
        }
        if (pos3 >= pos2) {
            res              = jO.substr(pos2, pos3 - pos2);
            res[pos3 - pos2] = '\0';
        }
        return res;
    };

    auto computeMinuteOfTheDay = [&](ps_ptr<char> s) {
        if (s.strlen() != 5) {
            MWR_LOG_ERROR("invalid time string {}", s);
            return 0;
        }
        uint8_t h = s.substr(0, 2).to_uint8();
        uint8_t m = s.substr(3, 2).to_uint8();
        return h * 60 + m;
    };

    s_settings.lastconnectedhost.reset();
    s_settings.lastconnectedfile.reset();

    s_volume.volumeSteps = parseJson("\"volumeSteps\":").to_uint8();
    if (s_volume.volumeSteps < 21) s_volume.volumeSteps = 21;
    s_volume.cur_volume       = std::min<uint8_t>(parseJson("\"volume\":").to_uint8(), s_volume.volumeSteps);
    s_volume.ringVolume       = std::min<uint8_t>(parseJson("\"ringVolume\":").to_uint8(), s_volume.volumeSteps);
    s_volume.volumeAfterAlarm = std::min<uint8_t>(parseJson("\"volumeAfterAlarm\":").to_uint8(), s_volume.volumeSteps);

    s_bt_emitter.volume  = parseJson("\"KCX_BTvolume\":").to_uint8();
    s_bt_emitter.enabled = parseJson("\"KCX_BTpower\":").equals("true");
    s_bt_emitter.mode    = parseJson("\"KCX_BTmode\":").equals("TX") ? "TX" : "RX";
    s_BTName             = parseJson("\"BT_Sink_Name\":");
    s_f_bt_power         = parseJson("\"BT_Power\":").equals("true");

    s_alarmtime[0] = computeMinuteOfTheDay(parseJson("\"alarmtime_sun\":"));
    s_alarmtime[1] = computeMinuteOfTheDay(parseJson("\"alarmtime_mon\":"));
    s_alarmtime[2] = computeMinuteOfTheDay(parseJson("\"alarmtime_tue\":"));
    s_alarmtime[3] = computeMinuteOfTheDay(parseJson("\"alarmtime_wed\":"));
    s_alarmtime[4] = computeMinuteOfTheDay(parseJson("\"alarmtime_thu\":"));
    s_alarmtime[5] = computeMinuteOfTheDay(parseJson("\"alarmtime_fri\":"));
    s_alarmtime[6] = computeMinuteOfTheDay(parseJson("\"alarmtime_sat\":"));
    s_alarmdays    = parseJson("\"alarm_weekdays\":").to_uint8();

    s_f_timeAnnouncement = parseJson("\"timeAnnouncing\":").equals("true");
    s_timeSpeechLang     = parseJson("\"timeSpeechLang\":");
    if (!s_timeSpeechLang.valid() || s_timeSpeechLang.strlen() < 2) s_timeSpeechLang = "en";

    s_f_mute             = parseJson("\"mute\":").equals("true");
    s_f_vu_meter_enabled = parseJson("\"vu_meter_enabled\":").equals("true");
    s_f_spectrum_enabled = parseJson("\"spectrum_enabled\":").equals("true");

    s_brightness = parseJson("\"brightness\":").to_uint8();
    if (s_brightness < 20) s_brightness = 20;

    s_sleeptime = parseJson("\"sleeptime\":").to_uint16();
    if (jO.index_of("\"station_file\":", 0) >= 0) {
        ps_ptr<char> sf = parseJson("\"station_file\":");
        if (sf.starts_with("/")) s_stationFile = sf;
    }
    s_cur_station                = parseJson("\"station\":").to_uint16();
    s_tone.LP                    = parseJson("\"toneLP\":").to_int16();
    s_tone.BP                    = parseJson("\"toneBP\":").to_int16();
    s_tone.HP                    = parseJson("\"toneHP\":").to_int16();
    s_tone.BAL                   = parseJson("\"balance\":").to_int16();
    if (jO.index_of("\"userToneLP\":", 0) >= 0) {
        s_userTone.LP  = parseJson("\"userToneLP\":").to_int16();
        s_userTone.BP  = parseJson("\"userToneBP\":").to_int16();
        s_userTone.HP  = parseJson("\"userToneHP\":").to_int16();
        s_userTone.BAL = parseJson("\"userToneBAL\":").to_int16();
    } else if (s_tone.LP != 0 || s_tone.BP != 0 || s_tone.HP != 0 || s_tone.BAL != 0) {
        s_userTone = s_tone;
    } else {
        s_userTone.LP  = 2;
        s_userTone.BP  = 0;
        s_userTone.HP  = 0;
        s_userTone.BAL = 0;
    }
    s_TZName                     = parseJson("\"Timezone_Name\":");
    s_settings.lastconnectedhost = parseJson("\"lastconnectedhost\":");
    s_settings.lastconnectedfile = parseJson("\"lastconnectedfile\":");
    s_sleepMode                  = parseJson("\"sleepMode\":").to_uint8();
    s_lastState                  = parseJson("\"state\":").to_int8();
    s_location                   = parseJson("\"location\":");
    s_latiitude                  = parseJson("\"latiitude\":");
    s_longitude                  = parseJson("\"longitude\":");
    s_temperature_unit           = parseJson("\"temp_unit\":");
    s_pressure_unit              = parseJson("\"press_unit\":");
    s_wind_speed_unit            = parseJson("\"wind_speed_unit\":");
    s_f_sleeping                 = parseJson("\"isSleeping\":").equals("true");

    if (jO.index_of("\"screensaver_min\":", 0) >= 0) {
        uint8_t ss = parseJson("\"screensaver_min\":").to_uint8();
        if (ss == 0 || ss == 1 || ss == 3 || ss == 5 || ss == 10 || ss == 15 || ss == 30) s_screensaver_min = ss;
    }
    if (jO.index_of("\"saver_opacity\":", 0) >= 0) {
        uint8_t op = parseJson("\"saver_opacity\":").to_uint8();
        if (op >= 20 && op <= 100) s_saver_opacity = op;
    }

    if (!SD_MMC.exists("/Media")) { SD_MMC.mkdir("/Media"); }
    if (!s_settings.lastconnectedfile.starts_with("/")) { s_settings.lastconnectedfile.assign("/Media/"); }
    s_SD_content.setLastConnectedFile(s_settings.lastconnectedfile);
    s_cur_AudioFolder   = s_SD_content.getLastConnectedFolder();
    s_cur_AudioFileName = s_SD_content.getLastConnectedFileName();
    s_cur_AudioFileNr   = s_SD_content.getPosByFileName(s_cur_AudioFileName);
    if (s_cur_AudioFileNr == -1) s_cur_AudioFileNr = 0;
    s_TZString = getTZString(s_TZName);

    staMgnt.scanStationGroups();
    if (staMgnt.getGroupCount() == 0 && !SD_MMC.exists("/stations.json")) {
        File file1 = SD_MMC.open("/stations.json", "w", true);
        if (file1) {
            file1.write((uint8_t*)stations_json, sizeof(stations_json) - 1);
            file1.close();
        }
        staMgnt.scanStationGroups();
    }

    if (s_stationFile.equals("/stations.json") && SD_MMC.exists("/Stations/AIR.json")) {
        s_stationFile = "/Stations/AIR.json";
    }
    if (!staMgnt.loadStationFile(s_stationFile)) {
        if (staMgnt.getGroupCount() > 0) {
            s_stationFile = staMgnt.getGroupFilePath(0);
            staMgnt.loadStationFile(s_stationFile, true);
        }
    }

    s_stationFile = staMgnt.getActiveFilePath();
    if (s_cur_station < 1 || s_cur_station > staMgnt.getSumStations()) s_cur_station = 1;
    return true;
}

void updateSettings() {
    if (s_f_recording || recorder.running || rbSync.isRunning()) return;
    if (!s_settings.lastconnectedhost.valid()) s_settings.lastconnectedhost.assign("");
    if (!s_settings.lastconnectedfile.valid()) s_settings.lastconnectedfile.assign("/Media/");
    if (!s_timeSpeechLang.valid() || s_timeSpeechLang.strlen() < 2) s_timeSpeechLang.assign("en");

    ps_ptr<char> btMode = (s_bt_emitter.found && !bt_emitter.getMode().equals("NA")) ? bt_emitter.getMode() : s_bt_emitter.mode;
    if (!btMode.valid() || (!btMode.equals("TX") && !btMode.equals("RX"))) btMode.assign("TX");

    ps_ptr<char> jO;
    jO.assign("{\n");
    jO.appendf("  \"volume\":{}", s_volume.cur_volume);
    jO.appendf(",\n  \"volumeSteps\":{}", s_volume.volumeSteps);
    jO.appendf(",\n  \"ringVolume\":{}", s_volume.ringVolume);
    jO.appendf(",\n  \"volumeAfterAlarm\":{}", s_volume.volumeAfterAlarm);
    jO.appendf(",\n  \"KCX_BTvolume\":{}", s_bt_emitter.volume);
    jO.appendf(",\n  \"KCX_BTpower\":\"{}\"", s_bt_emitter.enabled);
    jO.appendf(",\n  \"KCX_BTmode\":\"{}\"", btMode);
    jO.appendf(",\n  \"BT_Sink_Name\":\"{}\"", s_BTName);
    jO.appendf(",\n  \"BT_Power\":\"{}\"", s_f_bt_power);
    jO.appendf(",\n  \"alarmtime_sun\":\"{:02}:{:02}\"", s_alarmtime[0] / 60, s_alarmtime[0] % 60);
    jO.appendf(",\n  \"alarmtime_mon\":\"{:02}:{:02}\"", s_alarmtime[1] / 60, s_alarmtime[1] % 60);
    jO.appendf(",\n  \"alarmtime_tue\":\"{:02}:{:02}\"", s_alarmtime[2] / 60, s_alarmtime[2] % 60);
    jO.appendf(",\n  \"alarmtime_wed\":\"{:02}:{:02}\"", s_alarmtime[3] / 60, s_alarmtime[3] % 60);
    jO.appendf(",\n  \"alarmtime_thu\":\"{:02}:{:02}\"", s_alarmtime[4] / 60, s_alarmtime[4] % 60);
    jO.appendf(",\n  \"alarmtime_fri\":\"{:02}:{:02}\"", s_alarmtime[5] / 60, s_alarmtime[5] % 60);
    jO.appendf(",\n  \"alarmtime_sat\":\"{:02}:{:02}\"", s_alarmtime[6] / 60, s_alarmtime[6] % 60);
    jO.appendf(",\n  \"alarm_weekdays\":{}", s_alarmdays);
    jO.appendf(",\n  \"timeAnnouncing\":\"{}\"", s_f_timeAnnouncement);
    jO.appendf(",\n  \"timeSpeechLang\":\"{}\"", s_timeSpeechLang);
    jO.appendf(",\n  \"mute\":\"{}\"", s_f_mute);
    jO.appendf(",\n  \"vu_meter_enabled\":\"{}\"", s_f_vu_meter_enabled);
    jO.appendf(",\n  \"spectrum_enabled\":\"{}\"", s_f_spectrum_enabled);
    jO.appendf(",\n  \"brightness\":{}", s_brightness);
    jO.appendf(",\n  \"sleeptime\":{}", s_sleeptime);
    jO.appendf(",\n  \"lastconnectedhost\":\"{}\"", s_settings.lastconnectedhost);
    jO.appendf(",\n  \"lastconnectedfile\":\"{}\"", s_settings.lastconnectedfile);
    jO.appendf(",\n  \"station_file\":\"{}\"", s_stationFile);
    jO.appendf(",\n  \"station\":{}", s_cur_station);
    jO.appendf(",\n  \"Timezone_Name\":\"{}\"", s_TZName);
    jO.appendf(",\n  \"toneLP\":{}", s_tone.LP);
    jO.appendf(",\n  \"toneBP\":{}", s_tone.BP);
    jO.appendf(",\n  \"toneHP\":{}", s_tone.HP);
    jO.appendf(",\n  \"balance\":{}", s_tone.BAL);
    jO.appendf(",\n  \"userToneLP\":{}", s_userTone.LP);
    jO.appendf(",\n  \"userToneBP\":{}", s_userTone.BP);
    jO.appendf(",\n  \"userToneHP\":{}", s_userTone.HP);
    jO.appendf(",\n  \"userToneBAL\":{}", s_userTone.BAL);
    jO.appendf(",\n  \"state\":{}", s_state);
    jO.appendf(",\n  \"sleepMode\":{}", s_sleepMode);
    jO.appendf(",\n  \"location\":\"{}\"", s_location);
    jO.appendf(",\n  \"latiitude\":\"{}\"", s_latiitude);
    jO.appendf(",\n  \"longitude\":\"{}\"", s_longitude);
    jO.appendf(",\n  \"temp_unit\":\"{}\"", s_temperature_unit);
    jO.appendf(",\n  \"press_unit\":\"{}\"", s_pressure_unit);
    jO.appendf(",\n  \"wind_speed_unit\":\"{}\"", s_wind_speed_unit);
    jO.appendf(",\n  \"screensaver_min\":{}", s_screensaver_min);
    jO.appendf(",\n  \"saver_opacity\":{}", s_saver_opacity);
    jO.appendf(",\n  \"isSleeping\":\"{}\"", s_f_sleeping);
    jO.append("\n}");

    uint32_t newHash = simpleHash(jO);
    if (s_settingsHash != newHash || !SD_MMC.exists("/settings.json")) {
        File file = SD_MMC.open("/settings.json.tmp", "w", true);
        if (!file) {
            MWR_LOG_ERROR("cannot open \"/settings.json.tmp\" for write");
            return;
        }
        size_t written = file.print(jO.get());
        file.flush();
        file.close();
        if (written > 16) {
            if (SD_MMC.exists("/settings.json")) SD_MMC.remove("/settings.json");
            SD_MMC.rename("/settings.json.tmp", "/settings.json");
            s_settingsHash = newHash;
            MWR_LOG_DEBUG("Saved /settings.json ({} bytes)", written);
        } else {
            SD_MMC.remove("/settings.json.tmp");
        }
    }
}

/*****************************************************************************************************************************************************
 *                                                               T I M E R                                                                           *
 *****************************************************************************************************************************************************/

void timer100ms() {
    static uint32_t tick = 0;
    s_f_100ms = true;
    tick++;
    if (tick % 10 == 0)  s_f_1sec  = true;
    if (tick % 100 == 0) s_f_10sec = true;
    if (tick % 600 == 0) s_f_1min  = true;
    if (tick == 36000) {
        s_f_1h = true;
        tick   = 0;
    }
}
// ==================== END OF PART 3 OF 8 ====================
// ==================== PART 4 OF 8 ====================
/*****************************************************************************************************************************************************
 *                                                               D I S P L A Y                                                                       *
 *****************************************************************************************************************************************************/

inline void clearAll(int32_t bgColor) {
    xSemaphoreTake(mutex_display, portMAX_DELAY);
    if (bgColor == TFT_BG_IS_WALLPAPER) {
        getTFT().copyFramebuffer(FB_BACKGROUND, FB_VISIBLE, 0, 0, displayConfig.dispWidth, displayConfig.dispHeight);
    } else {
        getTFT().fillRect(0, 0, displayConfig.dispWidth, displayConfig.dispHeight, TFT_BLACK);
    }
    xSemaphoreGive(mutex_display);
}

// ---- Nightly Auto-Sync Reminder Popup (OK button or 10s silent auto-close, no countdown) ----
static constexpr int16_t kSyncPopX  = 140;
static constexpr int16_t kSyncPopY  = 82;
static constexpr int16_t kSyncPopW  = 520;
static constexpr int16_t kSyncPopH  = 242;
static constexpr int16_t kSyncOkW   = 176;
static constexpr int16_t kSyncOkH   = 42;
static constexpr int16_t kSyncOkX   = kSyncPopX + (kSyncPopW - kSyncOkW) / 2;
static constexpr int16_t kSyncOkY   = kSyncPopY + kSyncPopH - kSyncOkH - 14;

static uint32_t s_syncPopupUntilMs  = 0;
static int16_t  s_syncPopupLastSlot = -1;

void showSyncReminderPopup() {
if (s_f_syncPopupActive || s_f_otaRunning || s_otaPopActive || s_deadPopActive || modernUI.isModalOpen()) return;
if (s_f_sleeping && s_sleepMode == 0) return;

s_f_syncPopupActive = true;
s_syncPopupUntilMs  = millis() + 10000UL;

xSemaphoreTake(mutex_display, portMAX_DELAY);
if (s_f_screensaverActive || s_f_sleeping) {
    getTFT().fillRect(0, 0, displayConfig.dispWidth,
        displayConfig.dispHeight, TFT_BLACK);
}
getTFT().fillRoundRect(kSyncPopX, kSyncPopY, kSyncPopW, kSyncPopH, 14, 0x08C5);
getTFT().drawRoundRect(kSyncPopX, kSyncPopY, kSyncPopW, kSyncPopH, 14, TFT_CYAN);
getTFT().drawRoundRect(kSyncPopX + 1, kSyncPopY + 1, kSyncPopW - 2, kSyncPopH - 2, 13, TFT_CYAN);

getTFT().fillRoundRect(kSyncPopX + 10, kSyncPopY + 10, kSyncPopW - 20, 38, 8, 0x0947);
getTFT().setFontSize(21);
getTFT().setTextColor(0xEDAA);
getTFT().writeText("Worldwide Station Auto-Sync", kSyncPopX + 14, kSyncPopY + 10, kSyncPopW - 28, 38, HAlign::Center, VAlign::Middle, true, false);

getTFT().setFontSize(18);
getTFT().setTextColor(0xE73C);
getTFT().writeText("Auto-sync of all countries' radio stations", kSyncPopX + 14, kSyncPopY + 60, kSyncPopW - 28, 28, HAlign::Center, VAlign::Middle, true, false);
getTFT().writeText("is scheduled tonight (00:00 - 06:00).", kSyncPopX + 14, kSyncPopY + 92, kSyncPopW - 28, 28, HAlign::Center, VAlign::Middle, true, false);

getTFT().setTextColor(0x07FF);
getTFT().writeText("Please keep WebRadio powered ON.", kSyncPopX + 14, kSyncPopY + 126, kSyncPopW - 28, 28, HAlign::Center, VAlign::Middle, true, false);

getTFT().fillRoundRect(kSyncOkX, kSyncOkY, kSyncOkW, kSyncOkH, 10, 0x0146);
getTFT().drawRoundRect(kSyncOkX, kSyncOkY, kSyncOkW, kSyncOkH, 10, TFT_CYAN);
getTFT().setFontSize(18);
getTFT().setTextColor(0xF7BE);
getTFT().writeText("OK", kSyncOkX + 6, kSyncOkY, kSyncOkW - 12, kSyncOkH, HAlign::Center, VAlign::Middle, true, false);
xSemaphoreGive(mutex_display);

printfln(s_tag.action, ANSI_ESC_CYAN "Displayed 10s nightly auto-sync reminder popup");
}

void hideSyncReminderPopup() {
if (!s_f_syncPopupActive) return;
s_f_syncPopupActive = false;
s_f_wakeOnTouch     = false;
s_wakeGuardUntil    = millis() + 400;

if (s_f_screensaverActive || (s_f_sleeping && s_sleepMode >= 1)) {
    cls_weather.show();
} else if (modernUI.isActive()) {
    modernUI.redrawCurrent();
} else {
    modernUI.showHome();
}
}

static void handleSyncPopupTouch(int16_t tx, int16_t ty) {
if (!s_f_syncPopupActive) return;
bool hitOk   = (tx >= kSyncOkX - 24 && tx <= kSyncOkX + kSyncOkW + 24 &&
                ty >= kSyncOkY - 14 && ty <= kSyncOkY + kSyncOkH + 14);
bool outside = (tx < kSyncPopX || tx > kSyncPopX + kSyncPopW ||
                ty < kSyncPopY || ty > kSyncPopY + kSyncPopH);
if (hitOk || outside) {
    hideSyncReminderPopup();
}
}

void checkSyncReminderPopup() {
if (s_f_syncPopupActive) {
    if ((int32_t)(millis() - s_syncPopupUntilMs) >= 0) {
        hideSyncReminderPopup();
    }
    return;
}

if (!s_f_rtc || s_f_otaRunning || s_otaPopActive || s_deadPopActive || rbSync.isRunning() || modernUI.isModalOpen()) return;
if (s_state == RINGING || s_state == WIFI_SETTINGS) return;

bool inWindow = ((s_time.hour == 22 || s_time.hour == 23) && (s_time.minute % 10 == 0)) ||
                (s_time.hour == 0 && s_time.minute == 0);
if (!inWindow) {
    if (s_time.hour >= 1 && s_time.hour < 22) s_syncPopupLastSlot = -1;
    return;
}

int16_t slot = s_time.hour * 60 + s_time.minute;
if (slot != s_syncPopupLastSlot && s_time.second <= 5) {
    s_syncPopupLastSlot = slot;
    showSyncReminderPopup();
}
}
// ---- Cause-Aware Station Status Popup (AIR Off-Air / Network Timeout / Dead Link + RETRY & STATIONS) ----
static constexpr int16_t kDeadPopX     = 50;
static constexpr int16_t kDeadPopY     = 66;
static constexpr int16_t kDeadPopW     = 700;
static constexpr int16_t kDeadPopH     = 322;
static constexpr int16_t kDeadBtnW     = 220;
static constexpr int16_t kDeadBtnH     = 54;
static constexpr int16_t kDeadBtnY     = 314;
static constexpr int16_t kDeadRetryX   = 140;
static constexpr int16_t kDeadOkX      = 440;
static constexpr int16_t kDeadOkY      = kDeadBtnY;
static constexpr int16_t kDeadOkW      = kDeadBtnW;
static constexpr int16_t kDeadOkH      = kDeadBtnH;

bool                s_deadPopActive    = false;
static uint32_t     s_deadPopUntilMs   = 0;
static uint32_t     s_deadPopArmedMs   = 0;
static int16_t      s_deadPopLastSec   = -1;
static uint16_t     s_deadPopStaNr     = 0;
static DeadPopKind  s_deadPopKind      = DEAD_POP_GENERIC;
static ps_ptr<char> s_deadPopTitle;
static ps_ptr<char> s_deadPopReason;

static bool isAirStationContext(uint16_t staNr, const char* urlOpt) {
    if (s_stationFile.valid() &&
        (s_stationFile.ends_with("/AIR.json") || s_stationFile.ends_with("/air.json") ||
         s_stationFile.ends_with("/AKASHVANI.json") || s_stationFile.equals("AIR.json"))) {
        return true;
    }
    const char* u = (urlOpt && urlOpt[0]) ? urlOpt : s_curStreamHost.c_str();
    if (u && (strstr(u, "wavespb.com") != nullptr ||
              strstr(u, "d3r9rhourdc02u.cloudfront.net") != nullptr ||
              strstr(u, "air.pc.cdn.bitgravity.com") != nullptr)) {
        return true;
    }
    uint16_t nr = (staNr > 0) ? staNr : (uint16_t)s_cur_station;
    if (nr > 0) {
        ps_ptr<char> nm = staMgnt.getStationName(nr);
        if (nm.valid() && nm.strlen()) {
            String low(nm.c_get());
            low.toLowerCase();
            if (low.indexOf("akashvani") >= 0 || low.indexOf("all india radio") >= 0 ||
                low.startsWith("air ") || low.indexOf(" air ") >= 0 ||
                low.indexOf("fm gold") >= 0 || low.indexOf("fm rainbow") >= 0 ||
                low.indexOf("vividh bharati") >= 0) {
                return true;
            }
        }
    }
    return false;
}

static DeadPopKind classifyDeadPopKind(const char* reason, uint16_t targetSta, DeadPopKind requested) {
    if (requested != DEAD_POP_AUTO) return requested;
    String low(reason ? reason : "");
    low.toLowerCase();
    if (low.indexOf("timeout") >= 0 || low.indexOf("timed out") >= 0 ||
        low.indexOf("tls") >= 0 || low.indexOf("ssl") >= 0 ||
        low.indexOf("handshake") >= 0 || low.indexOf("unreachable") >= 0 ||
        low.indexOf("errno") >= 0 || low.indexOf("connection failed") >= 0) {
        return DEAD_POP_NET_TIMEOUT;
    }
    if (isAirStationContext(targetSta)) {
        return DEAD_POP_AIR_OFFAIR;
    }
    return DEAD_POP_GENERIC;
}

static void drawDeadPopCountdown(uint8_t secLeft) {
    ps_ptr<char> sub;
    sub.assignf("Switching to next station in {}s  (RETRY / STATIONS)", secLeft);
    xSemaphoreTake(mutex_display, portMAX_DELAY);
    bool off = getTFT().setRenderTarget(2);
    getTFT().fillRect(kDeadPopX + 20, kDeadPopY + 192, kDeadPopW - 40, 34, 0x1082);
    getTFT().setFontSize(21);
    getTFT().setTextColor(0xFFE0);
    getTFT().writeText(sub.c_get(), kDeadPopX + 20, kDeadPopY + 192, kDeadPopW - 40, 34, HAlign::Center, VAlign::Middle, true, false);
    if (off) {
        getTFT().setRenderTarget(0);
        getTFT().copyFramebuffer(2, FB_VISIBLE, (uint16_t)(kDeadPopX + 20), (uint16_t)(kDeadPopY + 192), (uint16_t)(kDeadPopW - 40), 34, true);
    }
    xSemaphoreGive(mutex_display);
}

void cancelDeadStationPopup() {
    s_deadPopActive     = false;
    s_deadPopArmedMs    = 0;
    s_deadPopLastSec    = -1;
    s_f_streamLoopAbort = false;
    s_f_decodeFailHeal  = false;
    s_f_audioStreamFail = false;
    s_deadPopReason.assign("");
}

static void armDeadStationPopupEx(const char* reason, uint16_t staNr, DeadPopKind kind) {
    if (s_f_otaRunning || modernUI.isMediaMode() || !WiFi.isConnected()) return;
    if (s_f_sleeping && s_sleepMode == 0) return;
    if (s_otaPopActive || s_deadPopActive || s_f_syncPopupActive) return;
    uint16_t targetSta = (staNr > 0) ? staNr : (uint16_t)s_cur_station;
    if (targetSta == 0) return;

    s_deadPopStaNr = targetSta;
    s_deadPopKind  = classifyDeadPopKind(reason, targetSta, kind);
    ps_ptr<char> sName = staMgnt.getStationName(targetSta);
    if (sName.valid() && sName.strlen()) {
        s_deadPopTitle.assignf("Station #{}: {}", (unsigned)targetSta, sName);
    } else {
        s_deadPopTitle.assignf("Station #{}", (unsigned)targetSta);
    }
    s_deadPopReason.assign((reason && reason[0]) ? reason : "Stream unreachable / no audio");
    s_deadPopArmedMs = millis() + 450UL;
}

void armDeadStationPopup(const char* reason, uint16_t staNr) {
    armDeadStationPopupEx(reason, staNr, DEAD_POP_AUTO);
}

void showDeadStationPopupNow() {
    if (!s_deadPopReason.valid() || !s_deadPopReason.strlen() || !WiFi.isConnected()) return;
    if (s_f_syncPopupActive) hideSyncReminderPopup();
    s_f_screensaverActive = false;
    cls_weather.hide();
    cls_weather.setScreensaverMode(false);
    s_f_displayOff = false;
    setTFTbrightness(s_brightness);
    if (s_f_recording || recorder.running) {
        s_f_recording          = false;
        recorder.stopRequested = true;
    }
    audio.stopSong();
    s_f_isWebConnected = false;
    modernUI.clearModalState();
    if (!modernUI.isActive() && !s_f_sleeping) {
        s_state = RADIO;
        modernUI.showHome();
    }

    s_deadPopActive  = true;
    s_deadPopUntilMs = millis() + 10000UL;
    s_deadPopLastSec = 10;
    s_lastActivityMs = millis();

    const char* hdrText   = "STATION UNAVAILABLE / DEAD";
    const char* line1Txt  = "This station is currently not streaming live or the link is dead.";
    const char* line2Txt  = "Tap RETRY to try again, STATIONS for list, or wait 10s.";
    uint16_t    borderCol = 0xF800;
    uint16_t    hdrBgCol  = 0x3061;
    uint16_t    hdrTxtCol = 0xF800;

    if (s_deadPopKind == DEAD_POP_AIR_OFFAIR) {
        borderCol = 0xFD20;
        hdrBgCol  = 0x3120;
        hdrTxtCol = 0xFFE0;
        if (s_f_rtc && (s_time.hour >= 23 || s_time.hour < 6)) {
            hdrText  = "AKASHVANI OFF-AIR (SCHEDULED)";
            line1Txt = "Many regional AIR stations broadcast ~6:00 AM - 11:00 PM IST.";
            line2Txt = "Station kept safely in AIR list - tap RETRY or STATIONS.";
        } else if (s_f_rtc && (s_time.hour >= 14 && s_time.hour < 17)) {
            hdrText  = "AKASHVANI OFF-AIR (BREAK)";
            line1Txt = "Local AIR centres often pause during afternoon transmission break.";
            line2Txt = "Station kept safely in AIR list - tap RETRY or STATIONS.";
        } else {
            hdrText  = "AKASHVANI TEMPORARILY OFF-AIR";
            line1Txt = "Prasar Bharati stream is not transmitting right now.";
            line2Txt = "Scheduled break or maintenance - station kept in AIR list.";
        }
    } else if (s_deadPopKind == DEAD_POP_NET_TIMEOUT) {
        borderCol = 0x07FF;
        hdrBgCol  = 0x0947;
        hdrTxtCol = 0x07FF;
        hdrText   = "CONNECTION TIMED OUT";
        line1Txt  = "Could not reach broadcast server (network / ISP hiccup).";
        line2Txt  = "Station kept in list - tap RETRY to try again shortly.";
    }

    xSemaphoreTake(mutex_display, portMAX_DELAY);
    getTFT().fillRoundRect(kDeadPopX, kDeadPopY, kDeadPopW, kDeadPopH, 16, 0x1863);
    getTFT().drawRoundRect(kDeadPopX, kDeadPopY, kDeadPopW, kDeadPopH, 16, borderCol);
    getTFT().drawRoundRect(kDeadPopX + 1, kDeadPopY + 1, kDeadPopW - 2, kDeadPopH - 2, 15, borderCol);

    getTFT().fillRoundRect(kDeadPopX + 12, kDeadPopY + 10, kDeadPopW - 24, 38, 10, hdrBgCol);
    getTFT().setFontSize(24);
    getTFT().setTextColor(hdrTxtCol);
    getTFT().writeText(hdrText, kDeadPopX + 16, kDeadPopY + 10, kDeadPopW - 32, 38, HAlign::Center, VAlign::Middle, true, false);

    getTFT().setFontSize(21);
    getTFT().setTextColor(0xF7BE);
    getTFT().writeText(s_deadPopTitle.c_get(), kDeadPopX + 16, kDeadPopY + 54, kDeadPopW - 32, 30, HAlign::Center, VAlign::Middle, true, false);

    getTFT().setFontSize(18);
    getTFT().setTextColor(0xFD20);
    getTFT().writeText(line1Txt, kDeadPopX + 14, kDeadPopY + 90, kDeadPopW - 28, 28, HAlign::Center, VAlign::Middle, true, false);
    getTFT().writeText(line2Txt, kDeadPopX + 14, kDeadPopY + 120, kDeadPopW - 28, 28, HAlign::Center, VAlign::Middle, true, false);

    getTFT().setFontSize(18);
    getTFT().setTextColor(0x07FF);
    getTFT().writeText(s_deadPopReason.c_get(), kDeadPopX + 16, kDeadPopY + 154, kDeadPopW - 32, 28, HAlign::Center, VAlign::Middle, true, false);

    getTFT().fillRoundRect(kDeadPopX + 18, kDeadPopY + 190, kDeadPopW - 36, 38, 8, 0x1082);

    getTFT().fillRoundRect(kDeadRetryX, kDeadBtnY, kDeadBtnW, kDeadBtnH, 12, 0x0146);
    getTFT().drawRoundRect(kDeadRetryX, kDeadBtnY, kDeadBtnW, kDeadBtnH, 12, 0x07FF);
    getTFT().setFontSize(21);
    getTFT().setTextColor(0xF7BE);
    getTFT().writeText("RETRY", kDeadRetryX, kDeadBtnY, kDeadBtnW, kDeadBtnH, HAlign::Center, VAlign::Middle, true, false);

    getTFT().fillRoundRect(kDeadOkX, kDeadOkY, kDeadOkW, kDeadOkH, 12, 0x0320);
    getTFT().drawRoundRect(kDeadOkX, kDeadOkY, kDeadOkW, kDeadOkH, 12, 0x07E0);
    getTFT().setFontSize(21);
    getTFT().setTextColor(0xF7BE);
    getTFT().writeText("STATIONS", kDeadOkX, kDeadOkY, kDeadOkW, kDeadOkH, HAlign::Center, VAlign::Middle, true, false);
    xSemaphoreGive(mutex_display);

    drawDeadPopCountdown(10);
    printfln(s_tag.action, ANSI_ESC_YELLOW "Station popup [{}]: {} -> {}", hdrText, s_deadPopTitle, s_deadPopReason);
}

void dismissDeadStationPopup(bool openStationList) {
    if (!s_deadPopActive) return;
    cancelDeadStationPopup();
    s_lastActivityMs = millis();
    audio.stopSong();
    s_f_isWebConnected = false;
    s_state = RADIO;

    if (openStationList) {
        modernUI.showStations();
    } else if (!s_f_sleeping) {
        modernUI.showHome();
    }
}

void retryDeadStationPopup() {
    uint16_t targetSta = (s_deadPopStaNr > 0) ? s_deadPopStaNr : (uint16_t)s_cur_station;
    cancelDeadStationPopup();
    s_lastActivityMs = millis();
    audio.stopSong();
    s_f_isWebConnected = false;
    s_state = RADIO;

    if (!WiFi.isConnected()) {
        if (!s_f_sleeping) modernUI.showHome();
        return;
    }
    if (targetSta > 0) {
        s_cur_station = targetSta;
        s_homepage.reset();
        s_streamTitle.assign("Retrying...");
        s_icyDescription.reset();
        if (!s_f_sleeping) modernUI.showHome();
        printfln(s_tag.action, ANSI_ESC_CYAN "Retrying station #{} from popup", targetSta);
        setStation(targetSta);
    } else if (!s_f_sleeping) {
        modernUI.showHome();
    }
}

void switchToNextDeadStation() {
    uint16_t baseSta = (s_deadPopStaNr > 0) ? s_deadPopStaNr : (uint16_t)s_cur_station;
    cancelDeadStationPopup();
    s_lastActivityMs = millis();
    audio.stopSong();
    s_f_isWebConnected = false;

    if (!WiFi.isConnected()) {
        if (!s_f_sleeping) modernUI.showHome();
        return;
    }

    uint16_t total = staMgnt.getSumStations();
    if (total > 0) {
        uint16_t nextSta = (baseSta >= total) ? 1 : (uint16_t)(baseSta + 1);
        s_cur_station    = nextSta;
        s_state          = RADIO;
        s_homepage.reset();
        s_streamTitle.assign("Connecting...");
        s_icyDescription.reset();
        if (!s_f_sleeping) {
            modernUI.showHome();
        }
        printfln(s_tag.action, "Auto-switched after 10s to next station " ANSI_ESC_CYAN "{}", nextSta);
        setStation(nextSta);
        updateSettings();
    } else if (!s_f_sleeping) {
        modernUI.showHome();
    }
}

void checkDeadStationPopup() {
    if (!s_deadPopActive) {
        if (s_deadPopArmedMs != 0 && (int32_t)(millis() - s_deadPopArmedMs) >= 0) {
            s_deadPopArmedMs = 0;
            showDeadStationPopupNow();
        }
        return;
    }

    if (!WiFi.isConnected()) {
        dismissDeadStationPopup(false);
        return;
    }

    int32_t remMs = (int32_t)(s_deadPopUntilMs - millis());
    if (remMs <= 0) {
        switchToNextDeadStation();
        return;
    }

    int8_t secLeft = (int8_t)((remMs + 999) / 1000);
    if (secLeft != s_deadPopLastSec && secLeft >= 1 && secLeft <= 10) {
        s_deadPopLastSec = secLeft;
        drawDeadPopCountdown((uint8_t)secLeft);
    }
}

bool handleDeadStationTouch(int16_t tx, int16_t ty) {
    if (!s_deadPopActive) return false;
    if (tx >= (kDeadRetryX - 18) && tx <= (kDeadRetryX + kDeadBtnW + 18) &&
        ty >= (kDeadBtnY - 14) && ty <= (kDeadBtnY + kDeadBtnH + 14)) {
        retryDeadStationPopup();
        return true;
    }
    if (tx >= (kDeadOkX - 18) && tx <= (kDeadOkX + kDeadOkW + 18) &&
        ty >= (kDeadOkY - 14) && ty <= (kDeadOkY + kDeadOkH + 14)) {
        dismissDeadStationPopup(true);
        return true;
    }
    return false;
}
void showStationName() {
    if (s_f_sleeping || s_f_screensaverActive || s_f_syncPopupActive || s_deadPopActive) return;
    if (s_state == RADIO && modernUI.isActive()) modernUI.updateNowPlaying();
}

static void stripAnsiCodes(const ps_ptr<char>& in, ps_ptr<char>& out) {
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
        char ch[2] = {*p++, '\0'};
        out.append(ch);
    }
    out.trim();
}

static ps_ptr<char> normalizeStreamTitle(const ps_ptr<char>& in) {
    ps_ptr<char> out;
    stripAnsiCodes(in, out);
    int32_t t1 = out.index_of("~", 0);
    if (t1 >= 0) {
        int32_t t2 = out.index_of("~", t1 + 1);
        int32_t t3 = (t2 >= 0) ? out.index_of("~", t2 + 1) : -1;
        if (t3 >= 0) {
            ps_ptr<char> title  = out.substr(0, t1);
            ps_ptr<char> artist = out.substr(t1 + 1, t2 - t1 - 1);
            title.trim();
            artist.trim();
            if (artist.strlen() > 0 && title.strlen() > 0) out.assignf("{} - {}", artist, title);
            else if (title.strlen() > 0)  out = title;
            else if (artist.strlen() > 0) out = artist;
        }
    }
    return out;
}

void showStreamTitle(ps_ptr<char> streamtitle) {
    ps_ptr<char> cleanTitle;
    stripAnsiCodes(streamtitle, cleanTitle);
    cls_weather.setNowPlaying(getStationName(), cleanTitle, !s_f_sleeping && !s_f_mute);
    if (!s_f_sleeping && !s_f_screensaverActive && modernUI.isActive()) {
        modernUI.updateNowPlaying();
    }
}

void showLogoAndStationName() {
    cls_weather.setNowPlaying(getStationName(),
                              (s_streamTitle.valid() && s_streamTitle.strlen() > 0) ? s_streamTitle : s_icyDescription,
                              !s_f_sleeping && !s_f_mute);
    if (s_state == RADIO && !s_f_sleeping && !s_f_screensaverActive && modernUI.isActive()) {
        modernUI.updateNowPlaying();
    }
    webSrv_send_station_items();
}

ps_ptr<char> getStationName() {
    ps_ptr<char> SN_utf8 = s_cur_station ? staMgnt.getStationName(s_cur_station) : s_stationName_air;
    SN_utf8.trim();
    return SN_utf8;
}

ps_ptr<char> getLogoPath() {
    bool isAirList = s_stationFile.valid() &&
        (s_stationFile.ends_with("/AIR.json") || s_stationFile.ends_with("/air.json") || s_stationFile.equals("AIR.json"));
    if (isAirList) {
        if (SD_MMC.exists(scaleImage("/logo/AIR.png").c_get())) return "/logo/AIR.png";
        if (SD_MMC.exists(scaleImage("/logo/AIR.jpg").c_get())) return "/logo/AIR.jpg";
    }
    ps_ptr<char> staName = getStationName();
    ps_ptr<char> path    = "/logo/" + staName + ".png";
    if (SD_MMC.exists(scaleImage(path).c_get())) return path;

    path = "/logo/" + staName + ".jpg";
    if (SD_MMC.exists(scaleImage(path).c_get())) return path;

    int32_t sl = s_stationFile.last_index_of('/');
    if (sl >= 0 && s_stationFile.ends_with(".json")) {
        ps_ptr<char> grp = s_stationFile.substr(sl + 1, s_stationFile.strlen() - sl - 6);
        path = "/logo/" + grp + ".jpg";
        if (SD_MMC.exists(scaleImage(path).c_get())) return path;
        path = "/logo/" + grp + ".png";
        if (SD_MMC.exists(scaleImage(path).c_get())) return path;
    }

    if (SD_MMC.exists(scaleImage("/common/unknown_station.jpg").c_get())) return "/common/unknown_station.jpg";
    if (SD_MMC.exists(scaleImage("/common/unknown_station.png").c_get())) return "/common/unknown_station.png";
    return "/common/unknown.png";
}

ps_ptr<char> getFlagPath(uint16_t station) {
    ps_ptr<char> flagPath;
    if (station == 0) {
        flagPath = "/flags/unknown.jpg";
        return flagPath;
    }
    flagPath.assign("/flags/");
    flagPath.appendf("{}", staMgnt.getStationCountry(station));
    flagPath.toLowerCase();
    flagPath.append(".jpg");
    return flagPath;
}

void webSrv_send_station_items() {
    ps_ptr<char> staNr;
    staNr.assignf("{}", s_cur_station);
    webSrv.send("stationFile=", s_stationFile);
    webSrv.send("stationLogo=", getLogoPath());
    webSrv.send("stationNr=", staNr);
    webSrv.send("stationURL=", s_settings.lastconnectedhost.get());
}

boolean drawImage(ps_ptr<char> path, uint16_t posX, uint16_t posY, uint16_t maxWidth, uint16_t maxHeigth) {
    auto scImg = scaleImage(path);
    if (!SD_MMC.exists(scImg.c_get())) {
        if (scImg.index_of("/.", 0) > 0) return false;
        printfln(s_tag.sd_card, ANSI_ESC_RED "file \"{}\" not found", scImg);
        return false;
    }
    if (scImg.ends_with("bmp")) { return getTFT().drawBmpFile(SD_MMC, scImg, posX, posY, maxWidth, maxHeigth, 1.0); }
    if (scImg.ends_with("jpg")) { return getTFT().drawJpgFile(SD_MMC, scImg, posX, posY, maxWidth, maxHeigth); }
    if (scImg.ends_with("gif")) { return getTFT().drawGifFile(SD_MMC, scImg, posX, posY, 0); }
    if (scImg.ends_with("png")) { return getTFT().drawPngFile(SD_MMC, scImg, posX, posY); }

    printfln(s_tag.action, ANSI_ESC_RED "the file \"{}\" contains neither a bmp, a gif, a png nor a jpg graphic", scImg);
    return false;
}

/*****************************************************************************************************************************************************
 *                                                   H A N D L E  A U D I O F I L E                                                                  *
 *****************************************************************************************************************************************************/

boolean isAudio(ps_ptr<char> path) {
    return (path.ends_with(".mp3") || path.ends_with(".aac") || path.ends_with(".m4a") ||
            path.ends_with(".wav") || path.ends_with(".flac") || path.ends_with(".opus") ||
            path.ends_with(".ogg"));
}

/*****************************************************************************************************************************************************
 *                                                                     P L A Y L I S T                                                               *
 *****************************************************************************************************************************************************/

void processPlaylist() {
    if (playlist.get_size() == 0) {
        MWR_LOG_ERROR("playlist is empty");
        s_f_playlistEnabled = false;
        return;
    }

    while (true) {
        int idx = playlist.next_index();

        if (idx == -1) {
            printfln(s_tag.playlist, ANSI_ESC_YELLOW "end of playlist");
            webSrv.send("SD_playFile=", "end of playlist");
            s_f_playlistEnabled = false;
            modernUI.setMediaMode(true);
            if (!s_f_sleeping && !s_f_screensaverActive) modernUI.showMedias();
            return;
        }

        printfln(s_tag.playlist, ANSI_ESC_YELLOW "next playlist file");
        s_f_playlistEnabled = true;
        ps_ptr<char> path   = playlist.get_file();
        bool         isWeb  = path.starts_with_icase("http://") || path.starts_with_icase("https://");

        if (isWeb) {
            modernUI.setMediaMode(true);
            connecttohost(path);
        } else if (path.starts_with("/") && SD_MMC.exists(path.c_get())) {
            connecttoFS("SD_MMC", path);
        } else {
            printfln(s_tag.playlist, ANSI_ESC_YELLOW "invalid playlist entry: {}", path);
            continue;
        }

        if (!s_f_isFSConnected && !s_f_isWebConnected) {
            printfln(s_tag.playlist, ANSI_ESC_YELLOW "can't connect to {}", path);
            continue;
        }

        printfln(s_tag.playlist, ANSI_ESC_YELLOW "{}", path);
        webSrv.send("SD_playFile=", path);
        ps_ptr<char> dispName = path;
        int32_t      sl       = path.last_index_of('/');
        if (sl >= 0 && !isWeb) dispName = path.substr(sl + 1);
        modernUI.showExternalMedia(dispName.c_get(), path.c_get(), isWeb);
        MWR_LOG_DEBUG("path {}, items {}", playlist.get_file(), playlist.get_items());
        return;
    }
}
// ==================== END OF PART 4 OF 8 ====================
#include <HTTPUpdate.h>

#ifndef DEFAULT_GITHUB_OTA_URL
#if defined(CONFIG_ESP32P4_REV_MIN_FULL) && (CONFIG_ESP32P4_REV_MIN_FULL >= 300)
#define DEFAULT_GITHUB_OTA_URL "https://github.com/vj4mqntm/WebRadio_OS_Master/releases/latest/download/firmware_p4_rev3.bin"
#else
#define DEFAULT_GITHUB_OTA_URL "https://github.com/vj4mqntm/WebRadio_OS_Master/releases/latest/download/firmware_p4_rev1.bin"
#endif
#endif

static int s_lastGithubOtaPct = -1;
bool       s_otaPopActive     = false;

enum OtaUiPhase : uint8_t {
    OTA_UI_NONE = 0,
    OTA_UI_CHECKING,
    OTA_UI_UP_TO_DATE,
    OTA_UI_AVAILABLE,
    OTA_UI_DOWNLOADING,
    OTA_UI_READY_RESTART,
    OTA_UI_ERROR
};

static constexpr int16_t kOtaWinX       = 150;
static constexpr int16_t kOtaWinY       = 82;
static constexpr int16_t kOtaWinW       = 500;
static constexpr int16_t kOtaWinH       = 242;
static constexpr int16_t kOtaBtnH       = 42;
static constexpr int16_t kOtaBtnY       = kOtaWinY + kOtaWinH - kOtaBtnH - 14;
static constexpr int16_t kOtaSingleBtnW = 176;
static constexpr int16_t kOtaSingleBtnX = kOtaWinX + (kOtaWinW - kOtaSingleBtnW) / 2;
static constexpr int16_t kOtaDualBtnW   = 184;
static constexpr int16_t kOtaBtnLeftX   = kOtaWinX + 42;
static constexpr int16_t kOtaBtnRightX  = kOtaWinX + kOtaWinW - 42 - kOtaDualBtnW;

static volatile OtaUiPhase s_otaUiPhase        = OTA_UI_NONE;
static volatile int        s_otaProgressPct    = 0;
static uint32_t            s_otaAutoCloseAtMs  = 0;
static bool                s_otaTickerDetached = false;
static bool                s_otaBgSaved        = false;
static String              s_otaPendingUrl     = "";
static String              s_otaLatestTag      = "";
static String              s_otaCurrentVer     = "";
static String              s_otaDetailLine     = "";

static void githubOtaTask(void* pvParameters);

static void drawOtaButton(int16_t x, int16_t y, int16_t w, int16_t h, const char* label,
                          uint16_t fillCol, uint16_t borderCol, uint16_t textCol) {
    getTFT().fillRoundRect(x, y, w, h, 10, fillCol);
    getTFT().drawRoundRect(x, y, w, h, 10, borderCol);
    getTFT().setFontSize(18);
    getTFT().setTextColor(textCol);
    getTFT().writeText(label, x + 6, y, w - 12, h, HAlign::Center, VAlign::Middle, true, false);
}

static void renderOtaModal(bool progressOnly = false) {
    OtaUiPhase phase = s_otaUiPhase;
    if (phase == OTA_UI_NONE) return;

    uint16_t accent = 0x07FF;
    if (phase == OTA_UI_UP_TO_DATE || phase == OTA_UI_READY_RESTART) accent = 0x07E0;
    else if (phase == OTA_UI_AVAILABLE) accent = 0xFD20;
    else if (phase == OTA_UI_ERROR) accent = 0xF800;

    xSemaphoreTake(mutex_display, portMAX_DELAY);

    if (progressOnly && phase == OTA_UI_DOWNLOADING) {
        int rawPct = s_otaProgressPct;
        int pct    = std::clamp<int>(rawPct, 0, 100);
        String pctText = "Downloading & Flashing: " + String(pct) + "%";

        getTFT().fillRect(kOtaWinX + 16, kOtaWinY + 66, kOtaWinW - 32, 34, 0x0841);
        getTFT().setFontSize(21);
        getTFT().setTextColor(0x07FF);
        getTFT().writeText(pctText.c_str(), kOtaWinX + 16, kOtaWinY + 66, kOtaWinW - 32, 34, HAlign::Center, VAlign::Middle, true, false);

        constexpr int16_t barX = kOtaWinX + 40, barY = kOtaWinY + 114, barW = kOtaWinW - 80, barH = 26;
        getTFT().fillRoundRect(barX + 2, barY + 2, barW - 4, barH - 4, 4, 0x1082);
        int16_t fillW = ((barW - 4) * pct) / 100;
        if (fillW > 2) {
            getTFT().fillRoundRect(barX + 2, barY + 2, fillW, barH - 4, 4, 0x07E0);
        }
        getTFT().drawRoundRect(barX, barY, barW, barH, 6, 0x07FF);
        xSemaphoreGive(mutex_display);
        return;
    }

    if (!s_otaBgSaved && !modernUI.isModalOpen()) {
        getTFT().copyFramebuffer(FB_VISIBLE, FB_BACKGROUND,
            (uint16_t)(kOtaWinX - 2), (uint16_t)(kOtaWinY - 2),
            (uint16_t)(kOtaWinW + 4), (uint16_t)(kOtaWinH + 4));
        s_otaBgSaved = true;
    }
    getTFT().fillRoundRect(kOtaWinX, kOtaWinY, kOtaWinW, kOtaWinH, 14, 0x0841);
    getTFT().drawRoundRect(kOtaWinX, kOtaWinY, kOtaWinW, kOtaWinH, 14, accent);
    getTFT().drawRoundRect(kOtaWinX + 1, kOtaWinY + 1, kOtaWinW - 2, kOtaWinH - 2, 13, accent);

    getTFT().fillRoundRect(kOtaWinX + 10, kOtaWinY + 10, kOtaWinW - 20, 38, 8, 0x10A2);
    getTFT().setFontSize(21);
    getTFT().setTextColor(0xFD20);
    getTFT().writeText("WebRadio OS Update Status", kOtaWinX + 14, kOtaWinY + 10, kOtaWinW - 28, 38, HAlign::Center, VAlign::Middle, true, false);

    if (phase == OTA_UI_CHECKING) {
        getTFT().setFontSize(18);
        getTFT().setTextColor(0xF7BE);
        getTFT().writeText("Checking GitHub latest release...", kOtaWinX + 16, kOtaWinY + 102, kOtaWinW - 32, 36, HAlign::Center, VAlign::Middle, true, false);
        drawOtaButton(kOtaSingleBtnX, kOtaBtnY, kOtaSingleBtnW, kOtaBtnH, "Cancel", 0x2104, 0x7BEF, 0xF7BE);
    } else if (phase == OTA_UI_UP_TO_DATE) {
        String verLine = "Your device is Current version : " + (s_otaCurrentVer.length() ? s_otaCurrentVer : String("6.6"));
        getTFT().setFontSize(18);
        getTFT().setTextColor(0x07E0);
        getTFT().writeText("Your WebRadio OS is already up to date", kOtaWinX + 14, kOtaWinY + 62, kOtaWinW - 28, 32, HAlign::Center, VAlign::Middle, true, false);

        getTFT().setFontSize(18);
        getTFT().setTextColor(0x07FF);
        getTFT().writeText("No Updates Available", kOtaWinX + 14, kOtaWinY + 100, kOtaWinW - 28, 30, HAlign::Center, VAlign::Middle, true, false);

        getTFT().setFontSize(18);
        getTFT().setTextColor(0xF7BE);
        getTFT().writeText(verLine.c_str(), kOtaWinX + 14, kOtaWinY + 138, kOtaWinW - 28, 32, HAlign::Center, VAlign::Middle, true, false);

        drawOtaButton(kOtaSingleBtnX, kOtaBtnY, kOtaSingleBtnW, kOtaBtnH, "OK", 0x0320, 0x07E0, 0xF7BE);
    } else if (phase == OTA_UI_AVAILABLE) {
        String relLine = "Latest: " + s_otaLatestTag + "  |  Current: " + s_otaCurrentVer;
        getTFT().setFontSize(18);
        getTFT().setTextColor(0x07E0);
        getTFT().writeText("New Firmware Update Available", kOtaWinX + 14, kOtaWinY + 62, kOtaWinW - 28, 30, HAlign::Center, VAlign::Middle, true, false);

        getTFT().setFontSize(18);
        getTFT().setTextColor(0x07FF);
        getTFT().writeText(relLine.c_str(), kOtaWinX + 14, kOtaWinY + 100, kOtaWinW - 28, 30, HAlign::Center, VAlign::Middle, true, false);

        getTFT().setFontSize(16);
        getTFT().setTextColor(0xBDF7);
        getTFT().writeText(s_otaDetailLine.c_str(), kOtaWinX + 16, kOtaWinY + 138, kOtaWinW - 32, 32, HAlign::Center, VAlign::Middle, true, false);

        drawOtaButton(kOtaBtnLeftX, kOtaBtnY, kOtaDualBtnW, kOtaBtnH, "Update Now", 0x0320, 0x07E0, 0xF7BE);
        drawOtaButton(kOtaBtnRightX, kOtaBtnY, kOtaDualBtnW, kOtaBtnH, "Cancel", 0x3061, 0xF800, 0xF7BE);
    } else if (phase == OTA_UI_DOWNLOADING) {
        int rawPct = s_otaProgressPct;
        int pct    = std::clamp<int>(rawPct, 0, 100);
        String pctText = "Downloading & Flashing: " + String(pct) + "%";
        getTFT().setFontSize(21);
        getTFT().setTextColor(0x07FF);
        getTFT().writeText(pctText.c_str(), kOtaWinX + 16, kOtaWinY + 66, kOtaWinW - 32, 34, HAlign::Center, VAlign::Middle, true, false);

        constexpr int16_t barX = kOtaWinX + 40, barY = kOtaWinY + 114, barW = kOtaWinW - 80, barH = 26;
        getTFT().fillRoundRect(barX + 2, barY + 2, barW - 4, barH - 4, 4, 0x1082);
        getTFT().drawRoundRect(barX, barY, barW, barH, 6, 0x07FF);
        int16_t fillW = ((barW - 4) * pct) / 100;
        if (fillW > 2) {
            getTFT().fillRoundRect(barX + 2, barY + 2, fillW, barH - 4, 4, 0x07E0);
        }

        getTFT().setFontSize(18);
        getTFT().setTextColor(0xFD20);
        getTFT().writeText("Do not power off device during update", kOtaWinX + 16, kOtaWinY + 160, kOtaWinW - 32, 32, HAlign::Center, VAlign::Middle, true, false);
    } else if (phase == OTA_UI_READY_RESTART) {
        getTFT().setFontSize(21);
        getTFT().setTextColor(0x07E0);
        getTFT().writeText("Update Downloaded (100%)", kOtaWinX + 14, kOtaWinY + 68, kOtaWinW - 28, 34, HAlign::Center, VAlign::Middle, true, false);

        getTFT().setFontSize(18);
        getTFT().setTextColor(0xF7BE);
        getTFT().writeText("Tap Restart to apply the new firmware", kOtaWinX + 14, kOtaWinY + 118, kOtaWinW - 28, 36, HAlign::Center, VAlign::Middle, true, false);

        drawOtaButton(kOtaSingleBtnX, kOtaBtnY, kOtaSingleBtnW, kOtaBtnH, "Restart", 0x0320, 0x07E0, 0xF7BE);
    } else if (phase == OTA_UI_ERROR) {
        getTFT().setFontSize(20);
        getTFT().setTextColor(0xF800);
        getTFT().writeText("OTA Update Failed", kOtaWinX + 14, kOtaWinY + 56, kOtaWinW - 28, 28, HAlign::Center, VAlign::Middle, true, false);

        int nlPos = s_otaDetailLine.indexOf('\n');
        getTFT().setFontSize(16);
        getTFT().setTextColor(0xF7BE);
        if (nlPos >= 0) {
            String l1 = s_otaDetailLine.substring(0, nlPos);
            String l2 = s_otaDetailLine.substring(nlPos + 1);
            getTFT().writeText(l1.c_str(), kOtaWinX + 16, kOtaWinY + 92,  kOtaWinW - 32, 26, HAlign::Center, VAlign::Middle, true, false);
            getTFT().writeText(l2.c_str(), kOtaWinX + 16, kOtaWinY + 120, kOtaWinW - 32, 26, HAlign::Center, VAlign::Middle, true, false);
        } else {
            getTFT().writeText(s_otaDetailLine.c_str(), kOtaWinX + 16, kOtaWinY + 96, kOtaWinW - 32, 50, HAlign::Center, VAlign::Middle, false, false);
        }

        drawOtaButton(kOtaSingleBtnX, kOtaBtnY, kOtaSingleBtnW, kOtaBtnH, "OK", 0x3061, 0xF800, 0xF7BE);
    }

    xSemaphoreGive(mutex_display);
}

static void closeOtaModalCleanly() {
    s_otaUiPhase       = OTA_UI_NONE;
    s_otaAutoCloseAtMs = 0;
    s_f_wakeOnTouch    = false;
    s_otaPopActive     = false;
    s_f_otaRunning     = false;
    s_wakeGuardUntil   = millis() + 400;
    if (s_otaTickerDetached) {
        s_otaTickerDetached = false;
        ticker100ms.attach(0.1, timer100ms);
    }
    if (s_f_screensaverActive ||
        (s_f_sleeping && s_sleepMode >= 1)) {
        s_otaBgSaved = false;
        cls_weather.show();
    } else if (modernUI.isActive() && s_otaBgSaved) {
        xSemaphoreTake(mutex_display, portMAX_DELAY);
        getTFT().copyFramebuffer(FB_BACKGROUND, FB_VISIBLE,
            (uint16_t)(kOtaWinX - 2), (uint16_t)(kOtaWinY - 2),
            (uint16_t)(kOtaWinW + 4), (uint16_t)(kOtaWinH + 4),
            true);
        xSemaphoreGive(mutex_display);
        s_otaBgSaved = false;
    } else if (modernUI.isActive()) {
        s_otaBgSaved = false;
        modernUI.redrawCurrent();
    } else {
        s_otaBgSaved = false;
        modernUI.showHome();
    }
}

static void restartAfterOtaCleanly() {
    s_otaUiPhase   = OTA_UI_NONE;
    s_otaPopActive = false;
    s_f_otaRunning = false;
    // Cut backlight FIRST so MIPI DSI never flashes blue during reset
    if (TFT_BL >= 0) {
        uint8_t offDuty = BRIGHTNESS_INVERSION ? 255 : 0;
        ledc_set_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0, offDuty);
        ledc_update_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0);
    }
    if (AMP_ENABLED >= 0) {
        digitalWrite(AMP_ENABLED, (AMP_EN_INVERSION == 0) ? LOW : HIGH);
    }
    vTaskDelay(pdMS_TO_TICKS(50));
    xSemaphoreTake(mutex_display, portMAX_DELAY);
    getTFT().fillRect(0, 0, displayConfig.dispWidth, displayConfig.dispHeight, TFT_BLACK);
    xSemaphoreGive(mutex_display);
    vTaskDelay(pdMS_TO_TICKS(150));
    ESP.restart();
}

static bool isOtaModalActive() {
    return s_otaPopActive || (s_otaUiPhase != OTA_UI_NONE);
}

void pauseAudioForActiveSync() {
    if (!s_f_sleeping && !modernUI.isMediaMode() &&
        !modernUI.isPaused()) {
        s_f_syncResumeAudio = true;
    }
    s_f_reconnect            = false;
    s_f_connectToLastStation = false;
    s_f_streamLoopAbort      = false;
    s_f_decodeFailHeal       = false;
    s_f_audioStreamFail      = false;
    s_webConnectMs           = 0;
    cancelDeadStationPopup();
    stopSong();
    audio.settings.SPECTRUM  = false;
    audio.settings.VU_LEVEL  = false;
}

bool startSyncWithAudioPause(const char* reason) {
    if (s_f_recording || recorder.running ||
        s_f_otaRunning || !WiFi.isConnected()) return false;
    if (rbSync.isRunning()) {
        if (s_f_isWebConnected || s_f_isFSConnected ||
            audio.isRunning()) pauseAudioForActiveSync();
        return false;
    }
    bool resume = !s_f_sleeping && !modernUI.isMediaMode() &&
                  !modernUI.isPaused();
    pauseAudioForActiveSync();
    if (!rbSync.requestManualSync(reason)) {
        s_f_syncResumeAudio = false;
        if (resume) setStation(s_cur_station);
        return false;
    }
    printfln(s_tag.action,
      ANSI_ESC_CYAN "Audio paused for sync (auto-resume={})",
      s_f_syncResumeAudio ? "ON" : "OFF");
    return true;
}

static void syncAudioMeterTaskState() {
    const bool uiVisible = modernUI.isHomeVisible() &&
                           !modernUI.isModalOpen() &&
                           !s_f_displayOff &&
                           !s_f_sleeping &&
                           !s_f_screensaverActive &&
                           !s_f_otaRunning &&
                           !s_otaPopActive &&
                           !s_f_syncPopupActive &&
                           !s_deadPopActive &&
                           !rbSync.isRunning();
    const bool wantSpectrum = uiVisible && s_f_spectrum_enabled;
    const bool wantVu       = uiVisible && s_f_vu_meter_enabled;
    if (audio.settings.SPECTRUM != wantSpectrum) {
        audio.settings.SPECTRUM = wantSpectrum;
    }
    if (audio.settings.VU_LEVEL != wantVu) {
        audio.settings.VU_LEVEL = wantVu;
    }
}

static void checkOtaModalTimeout() {
    if (!isOtaModalActive()) return;
    OtaUiPhase phase = s_otaUiPhase;
    if ((phase == OTA_UI_UP_TO_DATE || phase == OTA_UI_ERROR) && s_otaAutoCloseAtMs != 0 && (int32_t)(millis() - s_otaAutoCloseAtMs) >= 0) {
        s_otaAutoCloseAtMs = 0;
        closeOtaModalCleanly();
    }
}

static void handleOtaModalTouch(int16_t tx, int16_t ty) {
    OtaUiPhase phase = s_otaUiPhase;
    if (phase == OTA_UI_NONE || phase == OTA_UI_DOWNLOADING) return;

    if (phase == OTA_UI_AVAILABLE) {
        bool hitLeft  = (tx >= kOtaBtnLeftX - 12 && tx <= kOtaBtnLeftX + kOtaDualBtnW + 12 &&
                         ty >= kOtaBtnY - 12 && ty <= kOtaBtnY + kOtaBtnH + 12);
        bool hitRight = (tx >= kOtaBtnRightX - 12 && tx <= kOtaBtnRightX + kOtaDualBtnW + 12 &&
                         ty >= kOtaBtnY - 12 && ty <= kOtaBtnY + kOtaBtnH + 12);
        bool outside  = (tx < kOtaWinX || tx > kOtaWinX + kOtaWinW || ty < kOtaWinY || ty > kOtaWinY + kOtaWinH);
        if (hitLeft && s_otaPendingUrl.length() > 0) {
            char* urlCopy = strdup(s_otaPendingUrl.c_str());
            if (urlCopy) {
                s_otaUiPhase       = OTA_UI_DOWNLOADING;
                s_otaAutoCloseAtMs = 0;
                s_otaProgressPct = 0;
                renderOtaModal(false);
                if (xTaskCreatePinnedToCore(githubOtaTask, "gh_ota_dl", 12288, urlCopy, 2, nullptr, 1) != pdPASS) {
                    free(urlCopy);
                    s_otaDetailLine = "Failed to start OTA download task";
                    s_otaUiPhase       = OTA_UI_ERROR;
        s_otaAutoCloseAtMs = millis() + 10000UL;
                    renderOtaModal(false);
                }
            }
        } else if (hitRight || outside) {
            closeOtaModalCleanly();
        }
        return;
    }

    if (phase == OTA_UI_READY_RESTART) {
        bool hitBtn = (tx >= kOtaSingleBtnX - 20 && tx <= kOtaSingleBtnX + kOtaSingleBtnW + 20 &&
                       ty >= kOtaBtnY - 14 && ty <= kOtaBtnY + kOtaBtnH + 14);
        if (hitBtn) {
            restartAfterOtaCleanly();
        }
        return;
    }

    // OTA_UI_CHECKING, OTA_UI_UP_TO_DATE, OTA_UI_ERROR: tap OK/Cancel or outside to close
    closeOtaModalCleanly();
}

static String extractVersionToken(const String& raw) {
    String out      = "";
    bool   sawDigit = false;
    for (size_t i = 0; i < raw.length(); i++) {
        char c = raw[i];
        if (c >= '0' && c <= '9') {
            out += c;
            sawDigit = true;
        } else if (c == '.' && sawDigit) {
            out += c;
        } else if (sawDigit) {
            break;
        }
    }
    while (out.endsWith(".")) out.remove(out.length() - 1);
    return out;
}

static void applyTrustedTlsConfig(NetworkClientSecure& client) {
    client.useBuiltinCACertBundle();
}

static bool fetchLatestGithubReleaseInfo(String& outTag, String& outNotes) {
    outTag   = "";
    outNotes = "";
    NetworkClientSecure apiClient;
    applyTrustedTlsConfig(apiClient);
    apiClient.setTimeout(1000);
    apiClient.setHandshakeTimeout(15);

    const char* apiHost = "api.github.com";
    const char* apiPath = "/repos/vj4mqntm/WebRadio_OS_Master/releases/latest";
    if (!apiClient.connect(apiHost, 443)) {
        apiClient.stop();
        return false;
    }

    apiClient.printf("GET %s HTTP/1.1\r\nHost: %s\r\nUser-Agent: WebRadioOS-OTA\r\nAccept: application/vnd.github+json\r\nConnection: close\r\n\r\n",
                     apiPath, apiHost);

    String   payload     = "";
    bool     headersDone = false;
    uint32_t deadline    = millis() + 10000UL;
    while (millis() < deadline && payload.length() < 6144) {
        if (apiClient.available() > 0) {
            String line; line.reserve(256); while (line.length() < 4096) { if (apiClient.available() > 0) { int c = apiClient.read(); if (c < 0 || c == '\n') break; line += (char)c; } else if (!apiClient.connected()) { break; } else { vTaskDelay(pdMS_TO_TICKS(2)); if (!apiClient.available()) break; } }
            if (!headersDone) {
                String trimmed = line;
                trimmed.trim();
                if (trimmed.length() == 0) headersDone = true;
            } else {
                payload += line;
                if (payload.indexOf("\"assets\"") >= 0) break;
            }
        } else if (!apiClient.connected()) {
            break;
        } else {
            vTaskDelay(pdMS_TO_TICKS(5));
        }
    }
    apiClient.stop();
    vTaskDelay(pdMS_TO_TICKS(250));

    int keyPos = payload.indexOf("\"tag_name\"");
    if (keyPos < 0) return false;
    int colonPos = payload.indexOf(':', keyPos + 10);
    if (colonPos < 0) return false;
    int qStart = payload.indexOf('"', colonPos + 1);
    if (qStart < 0) return false;
    int qEnd = payload.indexOf('"', qStart + 1);
    if (qEnd <= qStart) return false;

    outTag = payload.substring(qStart + 1, qEnd);
    outTag.trim();

    int namePos = payload.indexOf("\"name\"", qEnd);
    if (namePos >= 0) {
        int nColon = payload.indexOf(':', namePos + 6);
        int nStart = (nColon >= 0) ? payload.indexOf('"', nColon + 1) : -1;
        int nEnd   = (nStart >= 0) ? payload.indexOf('"', nStart + 1) : -1;
        if (nStart >= 0 && nEnd > nStart) {
            outNotes = payload.substring(nStart + 1, nEnd);
            outNotes.trim();
        }
    }
    return outTag.length() > 0;
}

static bool isUrlMatchingBoardRevision(const String& targetUrl, String& outMismatchReason) {
    String low = targetUrl;
    low.toLowerCase();
#if defined(CONFIG_ESP32P4_REV_MIN_FULL) && (CONFIG_ESP32P4_REV_MIN_FULL >= 300)
    if (low.indexOf("firmware_p4_rev1") >= 0 || low.indexOf("_es") >= 0) {
        outMismatchReason = "Wrong Board: Rev 3.x device\ncannot flash Rev 1.3 binary.";
        return false;
    }
#else
    if (low.indexOf("firmware_p4_rev3") >= 0) {
        outMismatchReason = "Wrong Board: Rev 1.3 device\ncannot flash Rev 3.x binary.";
        return false;
    }
#endif
    return true;
}

static String resolveOtaRedirectUrl(const String& startUrl) {
    String current = startUrl;
    for (int hop = 0; hop < 4; hop++) {
        if (!current.startsWith("https://")) break;
        int    hostStart = 8;
        int    slashIdx  = current.indexOf('/', hostStart);
        String host      = (slashIdx > 0) ? current.substring(hostStart, slashIdx) : current.substring(hostStart);
        String path      = (slashIdx > 0) ? current.substring(slashIdx) : String("/");

        NetworkClientSecure probe;
        applyTrustedTlsConfig(probe);
        probe.setTimeout(1000);
        probe.setHandshakeTimeout(15);
        if (!probe.connect(host.c_str(), 443)) {
            probe.stop();
            break;
        }

        probe.printf("GET %s HTTP/1.1\r\nHost: %s\r\nUser-Agent: ESP32-HTTP-Update\r\nConnection: close\r\n\r\n",
                     path.c_str(), host.c_str());

        int      statusCode = 0;
        String   location   = "";
        uint32_t deadline   = millis() + 8000UL;
        bool     firstLine  = true;
        while (millis() < deadline) {
            if (probe.available() > 0) {
                String line = probe.readStringUntil('\n');
                line.trim();
                if (firstLine) {
                    firstLine = false;
                    int sp    = line.indexOf(' ');
                    if (sp > 0) statusCode = line.substring(sp + 1).toInt();
                } else if (line.length() == 0) {
                    break;
                } else {
                    String low = line;
                    low.toLowerCase();
                    if (low.startsWith("location:")) {
                        location = line.substring(9);
                        location.trim();
                    }
                }
            } else if (!probe.connected()) {
                break;
            } else {
                vTaskDelay(pdMS_TO_TICKS(5));
            }
        }
        probe.stop();
        vTaskDelay(pdMS_TO_TICKS(250));

        if ((statusCode == 301 || statusCode == 302 || statusCode == 303 || statusCode == 307 || statusCode == 308) && location.length() > 0) {
            if (location.startsWith("/")) {
                current = "https://" + host + location;
            } else {
                current = location;
            }
            continue;
        }
        break;
    }
    return current;
}

static void githubOtaCheckTask(void* pvParameters) {
    char*  rawUrl = static_cast<char*>(pvParameters);
    String url    = rawUrl ? String(rawUrl) : String("");
    if (rawUrl) free(rawUrl);

    s_otaPopActive  = true;
    s_otaPendingUrl = url;
    s_otaCurrentVer = extractVersionToken(String(s_version.c_get()));
    s_otaLatestTag  = "";
    s_otaDetailLine = "";
    s_otaUiPhase    = OTA_UI_CHECKING;
    renderOtaModal(false);

    String mismatchReason = "";
    if (!isUrlMatchingBoardRevision(url, mismatchReason)) {
        s_otaDetailLine = mismatchReason;
        s_otaUiPhase       = OTA_UI_ERROR;
        s_otaAutoCloseAtMs = millis() + 10000UL;
        s_f_otaRunning  = false;
        renderOtaModal(false);
        vTaskDelete(nullptr);
    }

    String latestTag = "";
    String relName   = "";
    if (fetchLatestGithubReleaseInfo(latestTag, relName)) {
        if (!s_otaPopActive) { vTaskDelete(nullptr); } // User cancelled while checking
        s_otaLatestTag   = latestTag;
        String remoteVer = extractVersionToken(latestTag);
        printfln(s_tag.setup, ANSI_ESC_CYAN "OTA version check -> Device: {}, GitHub Latest: {}",
                 s_otaCurrentVer.c_str(), latestTag.c_str());

        auto verToNum = [](const String& v) -> uint32_t {
            int d1 = v.indexOf('.');
            int d2 = (d1 >= 0) ? v.indexOf('.', d1 + 1) : -1;
            uint32_t maj = (d1 >= 0) ? (uint32_t)v.substring(0, d1).toInt() : (uint32_t)v.toInt();
            uint32_t min = (d1 >= 0) ? (uint32_t)((d2 >= 0) ? v.substring(d1 + 1, d2).toInt() : v.substring(d1 + 1).toInt()) : 0U;
            uint32_t pat = (d2 >= 0) ? (uint32_t)v.substring(d2 + 1).toInt() : 0U;
            return maj * 1000000U + min * 1000U + pat;
        };
        if (s_otaCurrentVer.length() > 0 && remoteVer.length() > 0 && verToNum(remoteVer) <= verToNum(s_otaCurrentVer)) {
            s_otaUiPhase       = OTA_UI_UP_TO_DATE;
            s_otaAutoCloseAtMs = millis() + 10000UL;
            s_f_otaRunning = false;
            renderOtaModal(false);
            vTaskDelete(nullptr);
        }

        // Point directly to the newly discovered tag for the matching silicon revision
        if (url.indexOf("github.com/vj4mqntm/WebRadio_OS_Master/releases/") >= 0) {
#if defined(CONFIG_ESP32P4_REV_MIN_FULL) && (CONFIG_ESP32P4_REV_MIN_FULL >= 300)
            s_otaPendingUrl = "https://github.com/vj4mqntm/WebRadio_OS_Master/releases/download/" + latestTag + "/firmware_p4_rev3.bin";
#else
            s_otaPendingUrl = "https://github.com/vj4mqntm/WebRadio_OS_Master/releases/download/" + latestTag + "/firmware_p4_rev1.bin";
#endif
        }
        s_otaDetailLine = relName.length() ? relName : String("GitHub Release binary ready");
        s_otaUiPhase    = OTA_UI_AVAILABLE;
        s_f_otaRunning  = false;
        renderOtaModal(false);
        vTaskDelete(nullptr);
    }

    if (s_otaPopActive) {
        s_otaDetailLine = "Could not reach GitHub releases API";
        s_otaUiPhase       = OTA_UI_ERROR;
        s_otaAutoCloseAtMs = millis() + 10000UL;
        s_f_otaRunning  = false;
        renderOtaModal(false);
    }
    vTaskDelete(nullptr);
}

static void githubOtaTask(void* pvParameters) {
    char*  rawUrl = static_cast<char*>(pvParameters);
    String url    = rawUrl ? String(rawUrl) : String("");
    if (rawUrl) free(rawUrl);

    String mismatchReason = "";
    if (!isUrlMatchingBoardRevision(url, mismatchReason)) {
        s_otaDetailLine = mismatchReason;
        s_otaUiPhase       = OTA_UI_ERROR;
        s_otaAutoCloseAtMs = millis() + 10000UL;
        s_f_otaRunning  = false;
        renderOtaModal(false);
        vTaskDelete(nullptr);
    }

    if (s_f_recording || recorder.running) {
        s_f_recording          = false;
        recorder.stopRequested = true;
        for (uint8_t w = 0; w < 50 && recorder.running; w++) vTaskDelay(pdMS_TO_TICKS(50));
    }
    stopSong();
    if (AMP_ENABLED >= 0) digitalWrite(AMP_ENABLED, (AMP_EN_INVERSION == 0) ? LOW : HIGH);
    vTaskDelay(pdMS_TO_TICKS(1500));

    ticker100ms.detach();
    s_otaTickerDetached = true;
    s_f_otaRunning      = true;
    s_otaPopActive      = true;
    s_otaUiPhase        = OTA_UI_DOWNLOADING;
    s_otaProgressPct    = 0;
    s_lastGithubOtaPct  = -1;
    renderOtaModal(false);

    httpUpdate.setFollowRedirects(HTTPC_DISABLE_FOLLOW_REDIRECTS);
    httpUpdate.rebootOnUpdate(false);
    httpUpdate.onProgress([](int cur, int total) {
        if (total <= 0) return;
        int pct          = (cur * 100) / total;
        s_otaProgressPct = pct;
        if (pct >= s_lastGithubOtaPct + 5 || pct == 100) {
            s_lastGithubOtaPct = pct;
            printfln(s_tag.setup, ANSI_ESC_CYAN "GitHub OTA progress: {}% ({} / {} bytes)", pct, cur, total);
            renderOtaModal(true);
        }
    });

    t_httpUpdate_return ret = HTTP_UPDATE_FAILED;
    for (int attempt = 1; attempt <= 3; attempt++) {
        String targetUrl = resolveOtaRedirectUrl(url);
        if (!isUrlMatchingBoardRevision(targetUrl, mismatchReason)) {
            s_otaDetailLine = mismatchReason;
            s_otaUiPhase       = OTA_UI_ERROR;
        s_otaAutoCloseAtMs = millis() + 10000UL;
            ret             = HTTP_UPDATE_FAILED;
            break;
        }
        printfln(s_tag.setup, ANSI_ESC_CYAN "GitHub OTA attempt {}/3 fetching: {}", attempt, targetUrl.c_str());

        NetworkClientSecure client;
        applyTrustedTlsConfig(client);
        client.setTimeout(3000);
        client.setHandshakeTimeout(25);
        ret = httpUpdate.update(client, targetUrl);
        client.stop();
        if (ret == HTTP_UPDATE_OK) break;
        printfln(s_tag.setup, ANSI_ESC_YELLOW "GitHub OTA attempt {}/3 failed [{}]: {}",
                 attempt, httpUpdate.getLastError(), httpUpdate.getLastErrorString().c_str());
        if (attempt < 3) vTaskDelay(pdMS_TO_TICKS(2500));
    }

    if (ret == HTTP_UPDATE_OK) {
        s_otaProgressPct = 100;
        s_otaUiPhase       = OTA_UI_READY_RESTART;
        s_otaAutoCloseAtMs = 0;
        s_f_otaRunning   = false;
        renderOtaModal(false);
    } else {
        if (s_otaDetailLine.length() == 0) s_otaDetailLine = httpUpdate.getLastErrorString();
        s_otaUiPhase       = OTA_UI_ERROR;
        s_otaAutoCloseAtMs = millis() + 10000UL;
        s_f_otaRunning = false;
        if (s_otaTickerDetached) {
            s_otaTickerDetached = false;
            ticker100ms.attach(0.1, timer100ms);
        }
        renderOtaModal(false);
    }
    vTaskDelete(nullptr);
}

bool startGitHubOTA(const char* customUrl) {
    if (s_f_otaRunning || s_otaUiPhase == OTA_UI_DOWNLOADING || s_otaUiPhase == OTA_UI_CHECKING) {
        printfln(s_tag.setup, ANSI_ESC_YELLOW "OTA already in progress");
        return false;
    }
    if (WiFi.status() != WL_CONNECTED) {
        s_otaPopActive  = true;
        s_otaDetailLine = "Wi-Fi is not connected";
        s_otaUiPhase       = OTA_UI_ERROR;
        s_otaAutoCloseAtMs = millis() + 10000UL;
        renderOtaModal(false);
        return false;
    }
    String url = (customUrl && customUrl[0] != '\0') ? String(customUrl) : (pref.isKey("otaUrl") ? pref.getString("otaUrl", DEFAULT_GITHUB_OTA_URL) : String(DEFAULT_GITHUB_OTA_URL));
    url.trim();
    if (url.length() < 12 || url.indexOf("<YOUR_GITHUB_USER>") >= 0) {
        s_otaPopActive  = true;
        s_otaDetailLine = "GitHub OTA URL not configured";
        s_otaUiPhase       = OTA_UI_ERROR;
        s_otaAutoCloseAtMs = millis() + 10000UL;
        renderOtaModal(false);
        return false;
    }
    String mismatchReason = "";
    if (!isUrlMatchingBoardRevision(url, mismatchReason)) {
        s_otaPopActive  = true;
        s_otaDetailLine = mismatchReason;
        s_otaUiPhase       = OTA_UI_ERROR;
        s_otaAutoCloseAtMs = millis() + 10000UL;
        renderOtaModal(false);
        return false;
    }
    char* urlCopy = strdup(url.c_str());
    if (!urlCopy) return false;
    s_otaPopActive = true;
    BaseType_t ok  = xTaskCreatePinnedToCore(githubOtaCheckTask, "gh_ota_chk", 10240, urlCopy, 2, nullptr, 1);
    if (ok != pdPASS) {
        free(urlCopy);
        s_otaDetailLine = "Failed to start OTA check task";
        s_otaUiPhase       = OTA_UI_ERROR;
        s_otaAutoCloseAtMs = millis() + 10000UL;
        renderOtaModal(false);
        return false;
    }
    return true;
}

// ==================== PART 5 OF 8 ====================
// —————————————————————————————————————————————————————————————————————————————
// 📌📌📌  C O N N E C T   TO   W I F I  &  O T A  📌📌📌
// —————————————————————————————————————————————————————————————————————————————

bool connectToWiFi() {
    MWR_LOG_DEBUG("Connecting to WiFi...");
    ps_ptr<char> line(512);

    if (!pref.isKey("wifiStr0")) pref.putString("wifiStr0", "");
    if (!pref.isKey("wifiStr1")) pref.putString("wifiStr1", "");
    if (!pref.isKey("wifiStr2")) pref.putString("wifiStr2", "");
    if (!pref.isKey("wifiStr3")) pref.putString("wifiStr3", "");
    if (!pref.isKey("wifiStr4")) pref.putString("wifiStr4", "");
    if (!pref.isKey("wifiStr5")) pref.putString("wifiStr5", "");

    const char* SSID = _SSID;
    const char* PW   = _PW;
    if (SSID && SSID[0] && strcasecmp(SSID, "SSID") != 0) {
        line = SSID;
        line += "\t";
        line += PW ? PW : "";
        pref.putString("wifiStr0", line.c_get());
    } else {
        pref.putString("wifiStr0", "");
    }
    WiFi.mode(WIFI_STA);

    for (int i = 0; i < 6; i++) {
        line.clear();
        switch (i) {
            case 0: line = pref.getString("wifiStr0").c_str(); break;
            case 1: line = pref.getString("wifiStr1").c_str(); break;
            case 2: line = pref.getString("wifiStr2").c_str(); break;
            case 3: line = pref.getString("wifiStr3").c_str(); break;
            case 4: line = pref.getString("wifiStr4").c_str(); break;
            case 5: line = pref.getString("wifiStr5").c_str(); break;
        }
        if (line.strlen() < 2) continue;
        int pos = line.index_of("\t", 0);
        if (pos < 0) continue;
        line[pos] = '\0';
        char* ssid = line.get();
        char* pw   = line.get() + pos + 1;
        wifiMulti.addAP(ssid, pw);

        size_t offset   = 0;
        size_t pwlen    = strlen(pw);
        size_t dot_len  = strlen(emoji.blueCircle);
        size_t buf_size = pwlen * dot_len + 1;
        if (buf_size > 512) continue;
        ps_ptr<char> pass;
        pass.alloc(buf_size);
        char* pass_dst = pass.get();
        if (!pass_dst) continue;
        for (size_t j = 0; j < pwlen; j++) {
            if (offset + dot_len > buf_size - 1) break;
            memcpy(pass_dst + offset, emoji.blueCircle, dot_len);
            offset += dot_len;
        }
        pass_dst[offset] = '\0';
        printfln(s_tag.wifi_info, "add credentials: " ANSI_ESC_YELLOW "{} - {}" ANSI_ESC_RESET " [{}:{}]", ssid, pass_dst, __FILENAME__, __LINE__);
    }

    wifiMulti.setStrictMode(true);
    printfln(s_tag.wifi_info, ANSI_ESC_GREEN "Connecting WiFi...");

    WiFi.setSleep(false);
    if (WIFI_TX_POWER >= 2 && WIFI_TX_POWER <= 21) { WiFi.setTxPower((wifi_power_t)(WIFI_TX_POWER * 4)); }

    if (wifiMulti.run() != WL_CONNECTED) {
        int i = 0;
        while (WiFi.status() != WL_CONNECTED) {
            vTaskDelay(1000);
            if (++i > 25) break;
        }
    }

    if (WiFi.status() != WL_CONNECTED) {
        printfln(s_tag.wifi_info, ANSI_ESC_RED "WiFi credentials are not correct");
        return false;
    }
    printfln(s_tag.wifi_info, ANSI_ESC_GREEN "WiFi connected");
    WiFi.setSleep(false); // Re-assert WIFI_PS_NONE after association on ESP-Hosted C6
    if (esp_netif_t* staNetif = esp_netif_get_handle_from_ifkey("WIFI_STA_DEF")) {
        esp_netif_dns_info_t backupDns = {};
        backupDns.ip.type              = ESP_IPADDR_TYPE_V4;
        backupDns.ip.u_addr.ip4.addr   = esp_ip4addr_aton("1.1.1.1");
        esp_netif_set_dns_info(staNetif, ESP_NETIF_DNS_BACKUP, &backupDns);
    }
    s_myIP                    = WiFi.localIP().toString().c_str();
    s_f_wifi_credentials_fits = true;

    vTaskDelay(pdMS_TO_TICKS(200));
    printfln(s_tag.wifi_info,
             "connected to " ANSI_ESC_YELLOW "{}" ANSI_ESC_RESET ", IP address is " ANSI_ESC_ORANGE "{}" ANSI_ESC_RESET ", Received Signal Strength " ANSI_ESC_CYAN "{}" ANSI_ESC_RESET " dB",
             WiFi.SSID().c_str(), s_myIP, WiFi.RSSI());
    return true;
}
void setupOTA() {
    ArduinoOTA.setHostname("WebRadioOS");
    ArduinoOTA.onStart([]() {
        s_f_otaRunning = true;
        if (s_f_recording || recorder.running) {
            s_f_recording          = false;
            recorder.stopRequested = true;
            for (uint8_t w = 0; w < 50 && recorder.running; w++) vTaskDelay(pdMS_TO_TICKS(50));
        }
        ticker100ms.detach();
        audio.stopSong();
        printfln(s_tag.setup, ANSI_ESC_YELLOW "OTA update started, pausing radio, FTP, DLNA and display" ANSI_ESC_RESET);
    });
    ArduinoOTA.onEnd([]() { printfln(s_tag.setup, ANSI_ESC_GREEN "OTA update finished, rebooting" ANSI_ESC_RESET); });
    ArduinoOTA.onProgress([](uint32_t progress, uint32_t total) {
        static uint8_t lastPercent = 255;
        uint8_t        percent     = total ? (progress * 100) / total : 0;
        if (percent != lastPercent) {
            lastPercent = percent;
            printfln(s_tag.setup, "OTA progress: " ANSI_ESC_CYAN "{}%", percent);
        }
    });
    ArduinoOTA.onError([](ota_error_t error) {
        s_f_otaRunning = false;
        ticker100ms.attach(0.1, timer100ms);
        printfln(s_tag.setup, ANSI_ESC_RED "OTA error [{}], resuming normal operation", (int)error);
    });
}

void setWiFiCredentials(ps_ptr<char> ssid, ps_ptr<char> password) {
    if (ssid.strlen() < 1) return;
    ps_ptr<char> line = "";
    ps_ptr<char> credentials;
    int          i = 0, state = 0;

    for (i = 1; i < 6; i++) {
        switch (i) {
            case 1: line = pref.getString("wifiStr1").c_str(); break;
            case 2: line = pref.getString("wifiStr2").c_str(); break;
            case 3: line = pref.getString("wifiStr3").c_str(); break;
            case 4: line = pref.getString("wifiStr4").c_str(); break;
            case 5: line = pref.getString("wifiStr5").c_str(); break;
        }
        if (line.starts_with(ssid) && line[ssid.strlen()] == '\t') {
            if (password.strlen() == 0) {
                credentials = "\t";
            } else {
                credentials = ssid;
                credentials += "\t";
                credentials += password;
            }
            if (i == 0) { state = 0; goto exit; }
            if (i == 1) { pref.putString("wifiStr1", credentials.get()); state = 1; goto exit; }
            if (i == 2) { pref.putString("wifiStr2", credentials.get()); state = 1; goto exit; }
            if (i == 3) { pref.putString("wifiStr3", credentials.get()); state = 1; goto exit; }
            if (i == 4) { pref.putString("wifiStr4", credentials.get()); state = 1; goto exit; }
            if (i == 5) { pref.putString("wifiStr5", credentials.get()); state = 1; goto exit; }
        }
    }
    for (i = 1; i < 6; i++) {
        line.clear();
        switch (i) {
            case 1: line = pref.getString("wifiStr1").c_str(); break;
            case 2: line = pref.getString("wifiStr2").c_str(); break;
            case 3: line = pref.getString("wifiStr3").c_str(); break;
            case 4: line = pref.getString("wifiStr4").c_str(); break;
            case 5: line = pref.getString("wifiStr5").c_str(); break;
        }
        if (line.strlen() < 2) {
            credentials = ssid;
            credentials += "\t";
            credentials += password;
            if (i == 1) { pref.putString("wifiStr1", credentials.get()); state = 2; goto exit; }
            if (i == 2) { pref.putString("wifiStr2", credentials.get()); state = 2; goto exit; }
            if (i == 3) { pref.putString("wifiStr3", credentials.get()); state = 2; goto exit; }
            if (i == 4) { pref.putString("wifiStr4", credentials.get()); state = 2; goto exit; }
            if (i == 5) { pref.putString("wifiStr5", credentials.get()); state = 2; goto exit; }
        }
    }
    state = 3;

exit:
    if (state == 0) printfln(s_tag.wifi_info, ANSI_ESC_RED "SSID: {} password can't changed, it is hard coded", ssid);
    if (state == 1) printfln(s_tag.wifi_info, ANSI_ESC_GREEN "Password updated for SSID: {}", ssid);
    if (state == 2) printfln(s_tag.wifi_info, ANSI_ESC_GREEN "The SSID: {} has been added", ssid);
    if (state == 3) printfln(s_tag.wifi_info, ANSI_ESC_RED "No more memory to save the credentials for: {}", ssid);
}

bool isWiFiCredentialsSaved(const char* ssid) {
    if (!ssid || !ssid[0]) return false;
    size_t slen = strlen(ssid);
    for (int i = 0; i < 6; i++) {
        char key[12];
        snprintf(key, sizeof(key), "wifiStr%d", i);
        String s = pref.getString(key, "");
        if (s.length() > slen && strncmp(s.c_str(), ssid, slen) == 0 && s[slen] == '\t') return true;
    }
    return false;
}

bool getSavedWiFiSSID(uint8_t slot, char* outSsid, size_t maxLen) {
    if (!outSsid || maxLen < 2 || slot < 1 || slot > 5) return false;
    outSsid[0] = '\0';
    char key[12];
    snprintf(key, sizeof(key), "wifiStr%u", (unsigned)slot);
    String s = pref.getString(key, "");
    int tab = s.indexOf('\t');
    if (tab <= 0) return false;
    size_t n = (size_t)tab;
    if (n >= maxLen) n = maxLen - 1;
    memcpy(outSsid, s.c_str(), n);
    outSsid[n] = '\0';
    return true;
}

bool forgetWiFiCredentials(const char* ssid) {
    if (!ssid || !ssid[0]) return false;
    size_t slen = strlen(ssid);
    bool removed = false;
    for (int i = 1; i < 6; i++) {
        char key[12];
        snprintf(key, sizeof(key), "wifiStr%d", i);
        String s = pref.getString(key, "");
        if (s.length() > slen && strncmp(s.c_str(), ssid, slen) == 0 && s[slen] == '\t') {
            pref.putString(key, "");
            removed = true;
            printfln(s_tag.wifi_info, ANSI_ESC_YELLOW "Forgot saved Wi-Fi SSID: {} (slot {})", ssid, i);
        }
    }
    return removed;
}

/*****************************************************************************************************************************************************
 *                                                                     A U D I O                                                                     *
 *****************************************************************************************************************************************************/

static ps_ptr<char> resolveStreamUrl(ps_ptr<char> url, int* outHttpStatus = nullptr) {
    if (outHttpStatus) *outHttpStatus = 0;
    if (!url.valid() || url.strlen() < 10) return url;
    if (url.starts_with_icase("https://") && url.index_of("radio.co/", 0) > 0) { if (outHttpStatus) *outHttpStatus = 200; return url; }
    ps_ptr<char> current = url;

    auto readLineSafe = [](NetworkClient* c, String& out, uint32_t timeoutMs) -> bool {
        out = "";
        uint32_t deadline = millis() + timeoutMs;
        while (millis() < deadline) {
            if (c->available() > 0) {
                int ch = c->read();
                if (ch < 0) break;
                if (ch == '\n') return true;
                if (ch != '\r') out += (char)ch;
            } else {
                if (!c->connected()) break;
                vTaskDelay(2);
            }
        }
        return out.length() > 0;
    };

    bool allowUpgrade = true;
    for (uint8_t hop = 0; hop < 6; hop++) {
        if (outHttpStatus) *outHttpStatus = 0;
        bool isHttps = current.starts_with_icase("https://");
        bool isHttp  = current.starts_with_icase("http://");
        if (!isHttps && !isHttp) break;

        int32_t      hostStart = isHttps ? 8 : 7;
        int32_t      pathStart = current.index_of("/", hostStart);
        ps_ptr<char> hostPort  = (pathStart > 0) ? current.substr(hostStart, pathStart - hostStart) : current.substr(hostStart);
        ps_ptr<char> path      = (pathStart > 0) ? current.substr(pathStart) : "/";

        uint16_t     port     = isHttps ? 443 : 80;
        ps_ptr<char> host     = hostPort;
        int32_t      colonIdx = hostPort.index_of(":", 0);
        if (colonIdx > 0) {
            host = hostPort.substr(0, colonIdx);
            port = hostPort.substr(colonIdx + 1).to_uint16();
        }

        // Universal port-80 HTTPS upgrade (bypasses port-80 throttling) with automatic HTTP fallback
        bool         upgradedThisHop = false;
        ps_ptr<char> httpFallbackUrl;
        if (allowUpgrade && isHttp && port == 80 && host.valid() && host.strlen() > 0) {
            bool isIpAddr = true;
            for (const char* p = host.c_get(); *p; p++) {
                if (!isdigit((unsigned char)*p) && *p != '.') { isIpAddr = false; break; }
            }
            if (!isIpAddr) {
                httpFallbackUrl = current;
                current.assignf("https://{}{}", host, path);
                hostPort        = host;
                isHttps         = true;
                isHttp          = false;
                port            = 443;
                upgradedThisHop = true;
            }
        }
        allowUpgrade = true;

        NetworkClient       plainClient;
        NetworkClientSecure tlsClient;
        NetworkClient*      client = &plainClient;
        if (isHttps) {
            tlsClient.setInsecure();
            client = &tlsClient;
        }
        uint32_t hopMs = (isHttps && !upgradedThisHop) ? 3000 : 1500;
        client->setTimeout(hopMs);
        if (isHttps) esp_log_level_set("*", ESP_LOG_NONE);
        bool connected = client->connect(host.c_get(), port);
        if (isHttps) esp_log_level_set("*", ESP_LOG_WARN);
        if (!connected) {
            if (upgradedThisHop) {
                current      = httpFallbackUrl;
                allowUpgrade = false;
                continue;
            }
            break;
        }

        client->printf("GET %s HTTP/1.1\r\nHost: %s\r\nUser-Agent: WebRadioOS/6.7\r\nAccept: */*\r\nConnection: close\r\n\r\n",
                       path.c_get(), host.c_get());
        String statusLine;
        if (!readLineSafe(client, statusLine, hopMs)) {
            client->stop();
            if (upgradedThisHop) {
                current      = httpFallbackUrl;
                allowUpgrade = false;
                continue;
            }
            break;
        }
        int statusCode = 0;
        int sp         = statusLine.indexOf(' ');
        if (sp > 0) statusCode = statusLine.substring(sp + 1).toInt();
        if (upgradedThisHop && (statusCode < 200 || statusCode >= 400)) {
            client->stop();
            current      = httpFallbackUrl;
            allowUpgrade = false;
            continue;
        }
        if (outHttpStatus) *outHttpStatus = statusCode;

        String  location   = "";
        int32_t contentLen = -1;
        String  line;
        while (readLineSafe(client, line, 1500)) {
            line.trim();
            if (line.length() == 0) break;
            if (line.startsWith("Location:") || line.startsWith("location:")) {
                location = line.substring(9);
                location.trim();
            } else if (line.startsWith("Content-Length:") || line.startsWith("content-length:")) {
                contentLen = line.substring(15).toInt();
            }
        }

        if ((statusCode == 301 || statusCode == 302 || statusCode == 303 || statusCode == 307 || statusCode == 308) && location.length() > 0) {
            client->stop();
            if (location.startsWith("/")) {
                current.assignf("{}://{}{}", isHttps ? "https" : "http", hostPort, location.c_str());
            } else {
                current = location.c_str();
            }
            // Strip default :443 on HTTPS URLs so Host header stays clean
            if (current.starts_with_icase("https://")) {
                int32_t p443 = current.index_of(":443/", 8);
                if (p443 > 8) {
                    ps_ptr<char> cleanUrl;
                    cleanUrl.assignf("{}{}", current.substr(0, p443), current.substr(p443 + 4));
                    current = cleanUrl;
                }
            }
            // Stop immediately when redirected to a direct StreamTheWorld audio mount (prevents rapid double-connect drops)
            if (current.index_of("live.streamtheworld.com/", 0) > 0 && current.index_of(".m3u8", 0) < 0) {
                if (outHttpStatus) *outHttpStatus = 200;
                break;
            }
            continue;
        }

        if (statusCode == 200 && current.index_of(".m3u8", 0) > 0 && (contentLen == -1 || (contentLen > 0 && contentLen < 4096))) {
            int32_t limit = (contentLen > 0 && contentLen < 4096) ? contentLen : 4096;
            char*   body  = static_cast<char*>(ps_malloc(4097));
            if (!body) body = static_cast<char*>(malloc(4097));
            if (!body) {
                client->stop();
                break;
            }
            int32_t  got      = 0;
            uint32_t deadline = millis() + 600;
            while (got < limit && millis() < deadline) {
                int avail = client->available();
                if (avail > 0) {
                    int toRead = std::min<int>(avail, limit - got);
                    int n      = client->read((uint8_t*)(body + got), toRead);
                    if (n <= 0) break;
                    got += n;
                } else {
                    if (!client->connected()) break;
                    vTaskDelay(2);
                }
            }
            body[got] = '\0';
            client->stop();

            String   bestM3u8       = "";
            String   firstSeg       = "";
            uint32_t bestBw         = 0;
            bool     bestIsVideo    = true;
            uint32_t pendingBw      = 0;
            bool     pendingIsVideo = false;
            char*    p              = body;
            while (*p) {
                char* eol = strchr(p, '\n');
                if (eol) *eol = '\0';
                String bodyLine(p);
                bodyLine.trim();

                if (bodyLine.startsWith("#EXT-X-STREAM-INF:")) {
                    int bwPos = bodyLine.indexOf("BANDWIDTH=");
                    if (bwPos > 0 && bodyLine[bwPos - 1] == '-') {
                        bwPos = bodyLine.indexOf("BANDWIDTH=", bwPos + 10);
                    }
                    pendingBw      = (bwPos > 0) ? (uint32_t)bodyLine.substring(bwPos + 10).toInt() : 1;
                    pendingIsVideo = (bodyLine.indexOf("RESOLUTION=") >= 0 ||
                                      bodyLine.indexOf("avc1") >= 0 ||
                                      bodyLine.indexOf("hev1") >= 0 ||
                                      pendingBw > 400000);
                } else if (bodyLine.length() > 0 && !bodyLine.startsWith("#") && bodyLine.indexOf(".m3u8") > 0) {
                    bool better = false;
                    if (bestM3u8.length() == 0) {
                        better = true;
                    } else if (!pendingIsVideo && bestIsVideo) {
                        better = true;
                    } else if (pendingIsVideo == bestIsVideo) {
                        better = !pendingIsVideo ? (pendingBw > bestBw && pendingBw <= 384000) : (pendingBw < bestBw);
                    }
                    if (better) {
                        bestBw      = pendingBw;
                        bestIsVideo = pendingIsVideo;
                        bestM3u8    = bodyLine;
                    }
                    pendingBw      = 0;
                    pendingIsVideo = false;
                } else if (bodyLine.length() > 0 && !bodyLine.startsWith("#") &&
                           (bodyLine.indexOf(".aac") > 0 || bodyLine.indexOf(".ts") > 0 || bodyLine.indexOf(".m4s") > 0)) {
                    firstSeg = bodyLine;
                }
                if (!eol) break;
                p = eol + 1;
            }
            free(body);

            if (bestM3u8.length() == 0 && firstSeg.length() > 0) {
                ps_ptr<char> segUrl;
                if (firstSeg.startsWith("http://") || firstSeg.startsWith("https://")) {
                    segUrl = firstSeg.c_str();
                } else if (firstSeg.startsWith("/")) {
                    segUrl.assignf("{}://{}{}", isHttps ? "https" : "http", hostPort, firstSeg.c_str());
                } else {
                    int32_t      qIdx      = current.index_of("?", 0);
                    ps_ptr<char> noQuery   = (qIdx > 0) ? current.substr(0, qIdx) : current;
                    int32_t      lastSlash = noQuery.last_index_of('/');
                    ps_ptr<char> base      = (lastSlash > 0) ? noQuery.substr(0, lastSlash + 1) : noQuery;
                    if (qIdx > 0 && firstSeg.indexOf('?') < 0) {
                        segUrl.assignf("{}{}{}", base, firstSeg.c_str(), current.substr(qIdx));
                    } else {
                        segUrl.assignf("{}{}", base, firstSeg.c_str());
                    }
                }

                bool         segHttps  = segUrl.starts_with_icase("https://");
                int32_t      sHostSt   = segHttps ? 8 : 7;
                int32_t      sPathSt   = segUrl.index_of("/", sHostSt);
                ps_ptr<char> sHostPort = (sPathSt > 0) ? segUrl.substr(sHostSt, sPathSt - sHostSt) : segUrl.substr(sHostSt);
                ps_ptr<char> sPath     = (sPathSt > 0) ? segUrl.substr(sPathSt) : "/";
                uint16_t     sPort     = segHttps ? 443 : 80;
                ps_ptr<char> sHost     = sHostPort;
                int32_t      sCol      = sHostPort.index_of(":", 0);
                if (sCol > 0) {
                    sHost = sHostPort.substr(0, sCol);
                    sPort = sHostPort.substr(sCol + 1).to_uint16();
                }

                NetworkClient       segPlain;
                NetworkClientSecure segTls;
                NetworkClient*      segCli = &segPlain;
                if (segHttps) {
                    segTls.setInsecure();
                    segCli = &segTls;
                }
                segCli->setTimeout(1200);
                if (segHttps) esp_log_level_set("*", ESP_LOG_NONE);
                bool segConn = segCli->connect(sHost.c_get(), sPort);
                if (segHttps) esp_log_level_set("*", ESP_LOG_WARN);

                if (segConn) {
                    segCli->printf("GET %s HTTP/1.1\r\nHost: %s\r\nUser-Agent: WebRadioOS/6.7\r\nRange: bytes=0-0\r\nConnection: close\r\n\r\n",
                                   sPath.c_get(), sHost.c_get());
                    String segStatusLine;
                    if (readLineSafe(segCli, segStatusLine, 1200)) {
                        int spIdx   = segStatusLine.indexOf(' ');
                        int segCode = (spIdx > 0) ? segStatusLine.substring(spIdx + 1).toInt() : 0;
                        if (segCode == 403 || segCode == 404 || segCode == 410 || segCode == 500 || segCode == 502 || segCode == 503) {
                            if (outHttpStatus) *outHttpStatus = segCode;
                        }
                    }
                    segCli->stop();
                }
            }

            if (bestM3u8.length() > 0) {
                ps_ptr<char> resolvedChild;
                if (bestM3u8.startsWith("http://") || bestM3u8.startsWith("https://")) {
                    resolvedChild = bestM3u8.c_str();
                } else if (bestM3u8.startsWith("/")) {
                    resolvedChild.assignf("{}://{}{}", isHttps ? "https" : "http", hostPort, bestM3u8.c_str());
                } else {
                    int32_t      qIdx      = current.index_of("?", 0);
                    ps_ptr<char> noQuery   = (qIdx > 0) ? current.substr(0, qIdx) : current;
                    int32_t      lastSlash = noQuery.last_index_of('/');
                    ps_ptr<char> base      = (lastSlash > 0) ? noQuery.substr(0, lastSlash + 1) : noQuery;
                    if (qIdx > 0 && bestM3u8.indexOf('?') < 0) {
                        resolvedChild.assignf("{}{}{}", base, bestM3u8.c_str(), current.substr(qIdx));
                    } else {
                        resolvedChild.assignf("{}{}", base, bestM3u8.c_str());
                    }
                }
                if (!current.equals(resolvedChild)) {
                    current = resolvedChild;
                    continue;
                }
            }
        }

        client->stop();
        break;
    }

    if (!current.equals(url)) {
        printfln(s_tag.new_host, ANSI_ESC_GREEN "HLS/HTTP resolved -> {}", current);
    }
    return current;
}
// ==================== END OF PART 5 OF 8 ====================
// ==================== PART 6 OF 8 ====================
static void tokenizeAirName(const char* raw, std::vector<String>& tokens) {
    tokens.clear();
    if (!raw || !*raw) return;
    String cur;
    auto flushToken = [&]() {
        if (cur.length() == 0) return;
        if (cur == "bangalore") cur = "bengaluru";
        else if (cur == "bombay") cur = "mumbai";
        else if (cur == "calcutta") cur = "kolkata";
        else if (cur == "madras") cur = "chennai";
        else if (cur == "trivandrum") cur = "thiruvananthapuram";
        else if (cur == "vbs") cur = "vividh";
        if (cur != "air" && cur != "akashvani" && cur != "all" && cur != "india" &&
            cur != "radio" && cur != "station" && cur != "live" && cur != "online" &&
            cur != "channel" && cur != "pb" && cur != "prasar" && cur != "bharati" &&
            cur != "newsonair" && cur != "official" && cur != "in" && cur != "ind") {
            if (std::find(tokens.begin(), tokens.end(), cur) == tokens.end()) {
                tokens.push_back(cur);
            }
        }
        cur = "";
    };
    for (const char* p = raw; *p; p++) {
        unsigned char ch = (unsigned char)*p;
        if (isalnum(ch)) cur += (char)tolower(ch);
        else flushToken();
    }
    flushToken();
}

static size_t findLocalAirCandidates(const char* stationName, std::vector<ps_ptr<char>>& outUrls, size_t maxResults = 3) {
    outUrls.clear();
    if (!stationName || !*stationName || !SD_MMC.exists("/Stations/AIR.json")) return 0;

    std::vector<String> qToks;
    tokenizeAirName(stationName, qToks);
    if (qToks.empty()) return 0;

    File f = SD_MMC.open("/Stations/AIR.json", FILE_READ);
    if (!f) return 0;
    size_t fSize = f.size();
    if (fSize < 16 || fSize > 512 * 1024) {
        f.close();
        return 0;
    }
    char* buf = (char*)ps_malloc(fSize + 1);
    if (!buf) buf = (char*)malloc(fSize + 1);
    if (!buf) {
        f.close();
        return 0;
    }
    size_t rd = f.readBytes(buf, fSize);
    f.close();
    buf[rd] = '\0';

    cJSON* root = cJSON_Parse(buf);
    free(buf);
    if (!root || !cJSON_IsArray(root)) {
        if (root) cJSON_Delete(root);
        return 0;
    }

    struct ScoredUrl { int score; String url; };
    std::vector<ScoredUrl> matches;

    cJSON* row = nullptr;
    cJSON_ArrayForEach(row, root) {
        if (!cJSON_IsArray(row) || cJSON_GetArraySize(row) < 4) continue;
        cJSON* jName = cJSON_GetArrayItem(row, 2);
        cJSON* jUrl  = cJSON_GetArrayItem(row, 3);
        if (!cJSON_IsString(jName) || !cJSON_IsString(jUrl)) continue;
        if (strlen(jUrl->valuestring) < 10) continue;

        std::vector<String> cToks;
        tokenizeAirName(jName->valuestring, cToks);
        if (cToks.empty()) continue;

        int matched = 0;
        int score   = 0;
        for (const auto& qt : qToks) {
            bool hit = false;
            for (const auto& ct : cToks) {
                if (qt == ct) {
                    score += (qt == "fm") ? 8 : 25;
                    hit = true;
                    break;
                }
                if (qt.length() >= 4 && ct.length() >= 4 && (ct.startsWith(qt) || qt.startsWith(ct))) {
                    score += 12;
                    hit = true;
                    break;
                }
            }
            if (hit) matched++;
        }

        if (score >= 20 && matched > 0) {
            if (matched == (int)qToks.size()) score += 20;
            if (cToks.size() == (size_t)matched) score += 10;
            matches.push_back({score, String(jUrl->valuestring)});
        }
    }
    cJSON_Delete(root);

    std::sort(matches.begin(), matches.end(), [](const ScoredUrl& a, const ScoredUrl& b) {
        return a.score > b.score;
    });

    for (size_t i = 0; i < matches.size() && outUrls.size() < maxResults; i++) {
        ps_ptr<char> u;
        u = matches[i].url.c_str();
        outUrls.push_back(u);
    }
    return outUrls.size();
}
void connecttohost(ps_ptr<char> host) {
    int32_t      idx1, idx2;
    ps_ptr<char> url, user, pwd;

    s_cur_Codec          = 0;
    s_icyBitRate         = 0;
    s_f_newBitRate       = true;
    s_decoderBitRate     = 0;
    s_sampleRate         = 0;
    s_webConnectMs       = 0;
    s_f_webFailed        = false;
    s_f_isFSConnected    = false;
    bool forceHeal           = s_f_forceHealCurrent;
    s_f_forceHealCurrent     = false;
    s_f_healTriedForThisTune = forceHeal;
    s_f_streamLoopAbort      = false;
    s_f_decodeFailHeal       = false;
    s_f_audioDecodedOk       = false;
    s_f_audioStreamFail      = false;
    s_audioFailReason[0]     = '\0';
    s_reconnBurstCount       = 0;
    s_reconnBurstStartMs     = 0;
    s_syncwordFailCount      = 0;
    s_f_hlsResync            = false;
    s_midStream404Count      = 0;
    s_midStream404StartMs    = 0;
    s_curStreamHost          = host.c_get() ? host.c_get() : "";

    idx1 = host.index_of("|", 0);
    if (idx1 == -1) {
        int          httpStatus = 0;
        ps_ptr<char> resolved;
        if (forceHeal) {
            resolved   = host;
            httpStatus = 422;
        } else {
            resolved = resolveStreamUrl(host, &httpStatus);
            if (httpStatus == 0 && WiFi.isConnected()) {
                vTaskDelay(pdMS_TO_TICKS(250));
                resolved = resolveStreamUrl(host, &httpStatus);
            }
        }

        bool linkExpired = forceHeal ||
                           (httpStatus == 403 || httpStatus == 404 || httpStatus == 410 ||
                            httpStatus == 502 || httpStatus == 503 || httpStatus == 0);
        String lowerName = (s_cur_station > 0) ? String(getStationName().c_get()) : String("");
        lowerName.toLowerCase();
        bool nameIsAir = lowerName.indexOf("akashvani") >= 0 || lowerName.indexOf("all india radio") >= 0 ||
                         lowerName.startsWith("air ") || lowerName.indexOf(" air ") >= 0 ||
                         lowerName.indexOf("fm gold") >= 0 || lowerName.indexOf("fm rainbow") >= 0 ||
                         lowerName.indexOf("vividh bharati") >= 0;

        bool isAirContext = s_stationFile.ends_with("/AIR.json") ||
                            s_stationFile.ends_with("/AKASHVANI.json") ||
                            nameIsAir ||
                            host.index_of("cloudfront.net", 0) >= 0 ||
                            host.index_of("wavespb.com", 0) >= 0 ||
                            host.index_of("bitgravity.com", 0) >= 0;

        bool recovered = false;
        if (linkExpired && isAirContext && !modernUI.isMediaMode() && WiFi.isConnected()) {
            printfln(s_tag.new_host, ANSI_ESC_YELLOW "AIR stream expired (HTTP {}) -> running on-the-fly resolver...", httpStatus);
            ps_ptr<char> healedDurableUrl;

            // Tier 1: Re-resolve CloudFront /<hex>/<hex>.m3u8 via radio.wavespb.com/live/
            int32_t cfPos = host.index_of("cloudfront.net/", 0);
            if (cfPos > 0 && host.index_of("/assets/", 0) < 0) {
                ps_ptr<char> relPath = host.substr(cfPos + 15);
                int32_t      qPos    = relPath.index_of("?", 0);
                if (qPos > 0) relPath = relPath.substr(0, qPos);
                if (relPath.strlen() > 8 && relPath.index_of(".m3u8", 0) > 0) {
                    ps_ptr<char> wavesUrl;
                    wavesUrl.assignf("https://radio.wavespb.com/live/{}", relPath);
                    int          t1Status   = 0;
                    ps_ptr<char> t1Resolved = resolveStreamUrl(wavesUrl, &t1Status);
                    if (t1Status == 200) {
                        resolved         = t1Resolved;
                        healedDurableUrl = wavesUrl;
                        httpStatus       = 200;
                        recovered        = true;
                        printfln(s_tag.new_host, ANSI_ESC_GREEN "AIR Tier-1 recovered via wavespb.com -> {}", resolved);
                    }
                }
            }

            // Tier 1.5: Fast local lookup against freshly synced /Stations/AIR.json (official Akashvani URLs)
            if (!recovered && s_cur_station > 0 && !s_stationFile.ends_with("/AIR.json")) {
                ps_ptr<char>              staName = getStationName();
                std::vector<ps_ptr<char>> localCands;
                findLocalAirCandidates(staName.c_get(), localCands, 3);
                for (size_t i = 0; i < localCands.size(); i++) {
                    if (forceHeal && host.c_get() && strcmp(localCands[i].c_get(), host.c_get()) == 0) continue;
                    int          lStatus   = 0;
                    ps_ptr<char> lResolved = resolveStreamUrl(localCands[i], &lStatus);
                    if (lStatus == 200) {
                        resolved         = lResolved;
                        healedDurableUrl = localCands[i];
                        httpStatus       = 200;
                        recovered        = true;
                        printfln(s_tag.new_host, ANSI_ESC_GREEN "AIR Tier-1.5 recovered '{}' from /Stations/AIR.json -> {}", staName, resolved);
                        break;
                    }
                }
            }
            // Tier 2: Live RadioBrowser lookup by station name
            if (!recovered && s_cur_station > 0) {
                ps_ptr<char>              staName = getStationName();
                std::vector<ps_ptr<char>> candidates;
                rbSync.findAirCandidateUrls(staName.c_get(), host.c_get(), resolved.c_get(), candidates, 3);
                for (size_t i = 0; i < candidates.size(); i++) {
                    int          cStatus   = 0;
                    ps_ptr<char> cResolved = resolveStreamUrl(candidates[i], &cStatus);
                    if (cStatus == 200) {
                        resolved         = cResolved;
                        healedDurableUrl = candidates[i];
                        httpStatus       = 200;
                        recovered        = true;
                        printfln(s_tag.new_host, ANSI_ESC_GREEN "AIR Tier-2 recovered '{}' -> {}", staName, resolved);
                        break;
                    }
                }
            }

            // Tier 3: Persist healed URL in RAM + /Stations/AIR.json
            if (recovered && s_cur_station > 0 && healedDurableUrl.valid()) {
                s_stationURL = healedDurableUrl;
                staMgnt.updateStationUrl(s_cur_station, healedDurableUrl, !s_f_recording && !s_f_otaRunning);
            }
        }

        if (linkExpired && !recovered &&
            (forceHeal || httpStatus == 403 || httpStatus == 404 || httpStatus == 410 ||
             httpStatus == 500 || httpStatus == 502 || httpStatus == 503)) {
            audio.stopSong();
            s_f_isWebConnected = false;
            if (forceHeal) s_streamTitle = "Stream audio corrupt / unsupported";
            else if (isAirContext) s_streamTitle.assignf("AIR Off-Air (HTTP {})", httpStatus);
            else s_streamTitle.assignf("Stream offline (HTTP {})", httpStatus);
            s_f_newStreamTitle = true;
            printfln(s_tag.new_host, ANSI_ESC_YELLOW "Stream unavailable (HTTP {}, AIR={}) - link kept in list", httpStatus, isAirContext ? "YES" : "NO");
            ps_ptr<char> skipReason;
            DeadPopKind  popKind = isAirContext ? DEAD_POP_AIR_OFFAIR : DEAD_POP_GENERIC;
            if (isAirContext) {
                if (httpStatus == 404 || httpStatus == 410) {
                    skipReason.assignf("AIR HTTP {} - Off-air / scheduled closedown (link kept)", httpStatus);
                } else if (httpStatus >= 500) {
                    skipReason.assignf("AIR HTTP {} - Prasar Bharati encoder paused (link kept)", httpStatus);
                } else if (httpStatus == 401 || httpStatus == 403) {
                    skipReason.assignf("AIR HTTP {} - Stream temporarily restricted (link kept)", httpStatus);
                } else {
                    skipReason.assign("AIR stream unavailable right now (link kept)");
                }
            } else if (httpStatus == 404 || httpStatus == 410) {
                skipReason.assignf("HTTP {} - Stream removed / dead URL", httpStatus);
            } else if (httpStatus == 401 || httpStatus == 403) {
                skipReason.assignf("HTTP {} - Access denied / geo-blocked", httpStatus);
            } else if (httpStatus >= 500) {
                skipReason.assignf("HTTP {} - Stream server error", httpStatus);
            } else if (httpStatus > 0) {
                skipReason.assignf("HTTP {} - Dead or invalid stream response", httpStatus);
            } else {
                skipReason.assign("Dead or corrupt stream URL (unreachable)");
                popKind = DEAD_POP_NET_TIMEOUT;
            }
            armDeadStationPopupEx(skipReason.c_get(), 0, popKind);
            return;
        }
        uint32_t t0 = millis();
        s_f_isWebConnected = audio.connecttohost(resolved.c_get());
        uint32_t cthElapsed = millis() - t0;
        if (!s_f_isWebConnected && httpStatus == 200 && WiFi.isConnected() && cthElapsed < 4000UL) {
            vTaskDelay(pdMS_TO_TICKS(250));
            t0 = millis();
            s_f_isWebConnected = audio.connecttohost(resolved.c_get());
            cthElapsed = millis() - t0;
        }
        bool triedHttpsFallback = false;
        if (!s_f_isWebConnected && resolved.starts_with_icase("https://") && cthElapsed < 3500UL) {
            triedHttpsFallback = true;
            ps_ptr<char> rest = resolved.substr(8);
            int32_t      p443 = rest.index_of(":443/", 0);
            int32_t      sl   = rest.index_of("/", 0);
            ps_ptr<char> httpUrl;
            if (p443 > 0 && p443 == sl - 4) {
                httpUrl.assignf("http://{}{}", rest.substr(0, p443), rest.substr(sl));
            } else {
                httpUrl.assignf("http://{}", rest);
            }
            printfln(s_tag.new_host, ANSI_ESC_YELLOW "HTTPS playback failed (TLS cert) -> falling back to {}", httpUrl);
            s_f_isWebConnected = audio.connecttohost(httpUrl.c_get());
        } else if (!s_f_isWebConnected && resolved.starts_with_icase("https://")) {
            printfln(s_tag.new_host, ANSI_ESC_YELLOW "HTTPS timed out ({} ms) -> skipping HTTP fallback", (unsigned)cthElapsed);
        }
        s_cthFailCounter   = s_f_isWebConnected ? 0 : (s_cthFailCounter + 1);
        if (!s_f_isWebConnected) {
            ps_ptr<char> reasonTxt;
            DeadPopKind  popKind = DEAD_POP_NET_TIMEOUT;
            if (httpStatus == 404 || httpStatus == 410) {
                reasonTxt.assignf(isAirContext ? "AIR HTTP {} - Off-air / scheduled closedown" : "HTTP {} - Stream removed / dead URL", httpStatus);
                popKind = isAirContext ? DEAD_POP_AIR_OFFAIR : DEAD_POP_GENERIC;
            } else if (httpStatus == 401 || httpStatus == 403) {
                reasonTxt.assignf(isAirContext ? "AIR HTTP {} - Temporarily unavailable" : "HTTP {} - Access denied / geo-blocked", httpStatus);
                popKind = isAirContext ? DEAD_POP_AIR_OFFAIR : DEAD_POP_GENERIC;
            } else if (httpStatus >= 500) {
                reasonTxt.assignf("HTTP {} - Stream server error", httpStatus);
                popKind = isAirContext ? DEAD_POP_AIR_OFFAIR : DEAD_POP_GENERIC;
            } else if (triedHttpsFallback) {
                reasonTxt.assign("TLS / HTTPS & HTTP stream connection failed");
            } else if (resolved.starts_with_icase("https://")) {
                reasonTxt.assign("TLS handshake failed or server unreachable");
            } else {
                reasonTxt.assign("Connection failed / stream server unreachable");
            }
            armDeadStationPopupEx(reasonTxt.c_get(), 0, popKind);
        }
    } else {
        idx2 = host.index_of("|", idx1 + 1);
        if (idx2 == -1) {
            s_f_isWebConnected = audio.connecttohost(host.c_get());
            s_cthFailCounter   = s_f_isWebConnected ? 0 : (s_cthFailCounter + 1);
        } else {
            url  = host.substr(0, idx1);
            user = host.substr(idx1 + 1, idx2 - idx1 - 1);
            pwd  = host.substr(idx2 + 1);
            printfln(s_tag.new_host, ANSI_ESC_YELLOW "\"{}\"" ANSI_ESC_RESET ", user: " ANSI_ESC_YELLOW "\"{}\"" ANSI_ESC_RESET ", pwd: " ANSI_ESC_YELLOW "\"{}\"", url, user, pwd);
            s_f_isWebConnected = audio.connecttohost(url.c_get(), user.c_get(), pwd.c_get());
        }
    }

    s_webConnectMs = s_f_isWebConnected ? millis() : 0;

    if (s_cthFailCounter >= 3) {
        s_cthFailCounter = 0;
        s_settings.lastconnectedhost.assign("");
    }
}

void connecttoFS(const char* FS, ps_ptr<char> filename, uint32_t fileStartTime) {
    (void)FS;
    if (!filename) return;
    s_icyBitRate       = 0;
    s_f_newBitRate     = true;
    s_decoderBitRate   = 0;
    s_cur_Codec        = 0;
    s_f_webFailed      = false;
    s_f_isFSConnected  = audio.connecttoFS(SD_MMC, filename.c_get(), fileStartTime);
    s_f_isWebConnected = false;
    if (!filename.starts_with("/Media/") && !filename.starts_with("/audiofiles/")) return;
    if (s_f_isFSConnected && isAudio(filename)) {
        s_settings.lastconnectedfile = filename;
        s_SD_content.setLastConnectedFile(filename);
        s_cur_AudioFolder   = s_SD_content.getLastConnectedFolder();
        s_cur_AudioFileName = s_SD_content.getLastConnectedFileName();
        s_cur_AudioFileNr   = s_SD_content.getPosByFileName(s_cur_AudioFileName);
        if (s_cur_AudioFileNr == -1) s_cur_AudioFileNr = 0;
    }
}

void stopSong() {
    audio.stopSong();
    s_f_isFSConnected  = false;
    s_f_isWebConnected = false;
    if (s_f_playlistEnabled) {
        s_PLS_content.clear();
        s_f_playlistEnabled = false;
        printfln(s_tag.playlist, ANSI_ESC_YELLOW "playlist stopped");
        webSrv.send("SD_playFile=", "playlist stopped");
    }
    s_f_pauseResume      = false;
    s_f_playlistNextFile = false;
    s_f_mediaEof         = false;
}

// —————————————————————————————————————————————————————————————————————————————
// 📌📌📌  H A R D W A R E   I N I T  📌📌📌
// —————————————————————————————————————————————————————————————————————————————

static bool i2c_read_reg(TwoWire* twi, uint8_t addr, uint8_t reg, uint8_t& value) {
    twi->beginTransmission(addr);
    twi->write(reg);
    if (twi->endTransmission(false) != 0) return false;
    if (twi->requestFrom((uint16_t)addr, (uint8_t)1, (uint8_t)true) != 1) return false;
    if (!twi->available()) return false;
    value = twi->read();
    return true;
}

static bool i2c_looks_like_es8311(TwoWire* twi, uint8_t addr) {
    uint8_t r00 = 0, r01 = 0, r02 = 0, r03 = 0;
    if (!i2c_read_reg(twi, addr, 0x00, r00)) return false;
    if (!i2c_read_reg(twi, addr, 0x01, r01)) return false;
    if (!i2c_read_reg(twi, addr, 0x02, r02)) return false;
    if (!i2c_read_reg(twi, addr, 0x03, r03)) return false;
    return true;
}

static void i2c_recover_bus(int8_t sda, int8_t scl) {
    pinMode(sda, INPUT_PULLUP);
    pinMode(scl, OUTPUT_OPEN_DRAIN);
    digitalWrite(scl, HIGH);
    delayMicroseconds(10);
    for (uint8_t i = 0; i < 9; i++) {
        digitalWrite(scl, LOW);
        delayMicroseconds(10);
        digitalWrite(scl, HIGH);
        delayMicroseconds(10);
    }
    pinMode(sda, OUTPUT_OPEN_DRAIN);
    digitalWrite(sda, LOW);
    delayMicroseconds(10);
    digitalWrite(scl, HIGH);
    delayMicroseconds(10);
    digitalWrite(sda, HIGH);
    delayMicroseconds(10);
}

static bool probe_gt911_addr(TwoWire* twi, uint8_t addr) {
    twi->beginTransmission(addr);
    if (twi->endTransmission() == 0) return true;
    twi->beginTransmission(addr);
    twi->write(0x81);
    twi->write(0x40);
    if (twi->endTransmission(false) == 0 && twi->requestFrom((uint16_t)addr, (uint8_t)4, (uint8_t)true) == 4) {
        while (twi->available()) twi->read();
        return true;
    }
    return false;
}

bool detect_i2_c_devices(TwoWire* twi, int8_t sda, int8_t scl, i2c_items_s* i2c_items) {
    if (sda < 0 || scl < 0 || sda == scl) return false;

    vTaskDelay(pdMS_TO_TICKS(100));
    i2c_recover_bus(sda, scl);

    bool ok = twi->begin(sda, scl, 100000);
    printfln(s_tag.setup, "I2C bus init (SDA={}, SCL={}): {}", sda, scl, ok ? "OK" : "FAILED");
    if (!ok) return false;

    uint8_t arr[128]   = {0};
    uint8_t foundCount = 0;
    for (uint8_t i = 0x08; i <= 0x77; i++) {
        twi->beginTransmission(i);
        if (twi->endTransmission() == 0) {
            arr[i] = 1;
            foundCount++;
        }
    }
    if (foundCount == 0) {
        const uint8_t known[] = {0x14, 0x18, 0x40, 0x5D};
        for (uint8_t addr : known) {
            if (probe_gt911_addr(twi, addr)) {
                arr[addr] = 1;
                foundCount++;
            }
        }
    }
    if (foundCount == 0) return false;

    for (uint8_t addr = 0; addr < 128; addr++) {
        if (!arr[addr]) continue;
        if (addr == 0x18 || addr == 0x19) {
            if (i2c_looks_like_es8311(twi, addr)) {
                i2c_items->es8311_found = true;
                i2c_items->es8311_addr  = addr;
                printfln(s_tag.setup, "es8311 (Mono Audio Codec) found at " ANSI_ESC_CYAN "0x{:X}", addr);
                continue;
            }
        }
        if (addr == 0x14 || addr == 0x5D) {
            i2c_items->gt911_found = true;
            i2c_items->gt911_addr  = addr;
            printfln(s_tag.setup, "gt911 (Capacitive Touch Controller) found at " ANSI_ESC_CYAN "0x{:X}", addr);
            continue;
        }
        if (addr == 0x23 || addr == 0x5C) {
            i2c_items->bh1750_found = true;
            i2c_items->bh1750_addr  = addr;
            printfln(s_tag.setup, "BH1750 (digital Ambient Light Sensor) found at " ANSI_ESC_CYAN "0x{:X}", addr);
            continue;
        }
        if (addr == 0x4C) {
            i2c_items->pcm5122_found = true;
            i2c_items->pcm5122_addr  = addr;
            printfln(s_tag.setup, "PCM5122 (I2S DAC) found at " ANSI_ESC_CYAN "0x{:X}", addr);
            continue;
        }
        if (addr == 0x40) {
            i2c_items->es7210_found = true;
            i2c_items->es7210_addr  = addr;
            printfln(s_tag.setup, "es7210 (Dual-Mic Audio ADC) found at " ANSI_ESC_CYAN "0x{:X}", addr);
            continue;
        }
        MWR_LOG_WARN("Unknown I2C Device at 0x{:X} found", addr);
    }
    return true;
}

void set_tft_items() {
#ifdef TFT_LAYOUT_L
    s_h_resolution = 800;
    s_v_resolution = 480;
#endif
#ifdef TFT_MODE_DSI
    getTFT().begin(DSI_TIMING);
    getTFT().setRotation(TFT_ROTATION);
    getTFT().setDisplayInversion(DISPLAY_INVERSION);
    vTaskDelay(100 / portTICK_PERIOD_MS);
#endif
}

void set_tp_items() {
#ifdef TP_MODE_GT911
    if (!s_i2c_items.gt911_found || s_i2c_items.gt911_addr < 0x08 || s_i2c_items.gt911_addr > 0x77) {
        const uint8_t gtAddrs[2] = {0x5D, 0x14};
        for (uint8_t attempt = 0; attempt < 3 && !s_i2c_items.gt911_found; attempt++) {
            for (uint8_t addr : gtAddrs) {
                if (probe_gt911_addr(&i2cBusOne, addr)) {
                    s_i2c_items.gt911_found = true;
                    s_i2c_items.gt911_addr  = addr;
                    printfln(s_tag.setup, "gt911 found on post-TFT retry at " ANSI_ESC_CYAN "0x{:X}", addr);
                    break;
                }
            }
            if (!s_i2c_items.gt911_found) vTaskDelay(pdMS_TO_TICKS(50));
        }
    }
    uint8_t tpAddr = (s_i2c_items.gt911_addr >= 0x08 && s_i2c_items.gt911_addr <= 0x77)
                         ? static_cast<uint8_t>(s_i2c_items.gt911_addr)
                         : 0x5D;
    getTP().begin(&i2cBusOne, tpAddr, s_h_resolution, s_v_resolution);
    getTP().setRotation(TP_ROTATION);
    getTP().setMirror(TP_H_MIRROR, TP_V_MIRROR);
#endif
}

bool init_SD_card() {
    printfln(s_tag.sd_card, "Init SD card (40 MHz 4-bit SD_MMC)");
    pinMode(SD_MMC_CMD, INPUT_PULLUP);
    pinMode(SD_MMC_D0, INPUT_PULLUP);
    if (SD_MMC_D1 != -1) { pinMode(SD_MMC_D1, INPUT_PULLUP); pinMode(SD_MMC_D2, INPUT_PULLUP); pinMode(SD_MMC_D3, INPUT_PULLUP); }
    int32_t sdmmc_frequency = SDMMC_FREQUENCY / 1000;

    if (SD_MMC_D1 == -1) {
        SD_MMC.setPins(SD_MMC_CLK, SD_MMC_CMD, SD_MMC_D0);
        s_f_sd_card_found = SD_MMC.begin("/sdcard", true, false, sdmmc_frequency);
    } else {
        SD_MMC.setPins(SD_MMC_CLK, SD_MMC_CMD, SD_MMC_D0, SD_MMC_D1, SD_MMC_D2, SD_MMC_D3);
        s_f_sd_card_found = SD_MMC.begin("/sdcard", false, false, sdmmc_frequency);
    }

    if (!s_f_sd_card_found) {
        clearAll(TFT_BLACK);
        setTFTbrightness(200);

        constexpr int16_t  mx = 100, my = 48, mw = 600, mh = 384;
        constexpr uint16_t cCard  = 0x1082; // Dark OLED popup surface
        constexpr uint16_t cRed   = 0xF1C7; // Studio crimson border
        constexpr uint16_t cRedHi = 0xFACB; // Bright alert red
        constexpr uint16_t cRedDk = 0x3061; // Deep burgundy header/pill fill
        constexpr uint16_t cWhite = 0xF7BE; // Crisp pure white (matches C_TEXT)
        constexpr uint16_t cGold  = 0xFEA0; // Gold accent & SD pins
        constexpr uint16_t cMuted = 0x6B6D; // Subtle secondary text

        xSemaphoreTake(mutex_display, portMAX_DELAY);

        // Modal card frame
        getTFT().fillRoundRect(mx, my, mw, mh, 18, cCard);
        getTFT().drawRoundRect(mx, my, mw, mh, 18, cRed);
        getTFT().drawRoundRect(mx + 1, my + 1, mw - 2, mh - 2, 17, cRed);

        // Header banner
        getTFT().fillRoundRect(mx + 14, my + 14, mw - 28, 48, 12, cRedDk);
        getTFT().drawRoundRect(mx + 14, my + 14, mw - 28, 48, 12, cRed);
        getTFT().setFontSize(25);
        getTFT().setTextColor(cRedHi);
        getTFT().writeText("SD CARD NOT MOUNTED", mx + 14, my + 14, mw - 28, 48, HAlign::Center, VAlign::Middle, true, false);

        // Vector SD Card symbol (centered)
        constexpr int16_t sx = 356, sy = 122, sw = 88, sh = 104;
        getTFT().fillRoundRect(sx, sy, sw, sh, 8, cWhite);
        // Classic SD card top-right corner notch
        getTFT().fillTriangle(sx + sw - 24, sy, sx + sw + 1, sy, sx + sw + 1, sy + 24, cCard);
        getTFT().drawLine(sx + sw - 24, sy, sx + sw, sy + 24, 0x2987);
        // Gold contact pins along top edge
        for (int16_t p = 0; p < 5; p++) {
            getTFT().fillRect(sx + 10 + p * 11, sy + 8, 6, 20, cGold);
        }
        // Inner card label recess
        getTFT().fillRoundRect(sx + 10, sy + 40, sw - 20, sh - 50, 5, 0x18E3);
        getTFT().setFontSize(21);
        getTFT().setTextColor(cWhite);
        getTFT().writeText("SD", sx + 10, sy + 40, sw - 20, sh - 50, HAlign::Center, VAlign::Middle, true, false);

        // Red X error badge overlaid at bottom-right of SD card
        constexpr int16_t bx = sx + sw - 4, by = sy + sh - 10;
        getTFT().fillCircle(bx, by, 24, cCard);
        getTFT().fillCircle(bx, by, 21, 0xF800);
        getTFT().fillCircle(bx, by, 17, cRedDk);
        for (int8_t d = -2; d <= 2; d++) {
            getTFT().drawLine(bx - 9 + d, by - 9, bx + 9 + d, by + 9, 0xF800);
            getTFT().drawLine(bx + 9 + d, by - 9, bx - 9 + d, by + 9, 0xF800);
            getTFT().drawLine(bx - 9, by - 9 + d, bx + 9, by + 9 + d, 0xF800);
            getTFT().drawLine(bx + 9, by - 9 + d, bx - 9, by + 9 + d, 0xF800);
        }

        // Diagnostic message text
        getTFT().setFontSize(25);
        getTFT().setTextColor(cGold);
        getTFT().writeText("SD Card Mount Failed", mx + 24, my + 210, mw - 48, 34, HAlign::Center, VAlign::Middle, true, false);

        getTFT().setFontSize(21);
        getTFT().setTextColor(cWhite);
        getTFT().writeText("Please insert a FAT32 SD card and restart.", mx + 24, my + 248, mw - 48, 30, HAlign::Center, VAlign::Middle, true, false);

        getTFT().setFontSize(18);
        getTFT().setTextColor(cMuted);
        getTFT().writeText("Check SD card seating & contacts (4-bit SD_MMC)", mx + 24, my + 280, mw - 48, 26, HAlign::Center, VAlign::Middle, true, false);

        // Bottom instruction pill
        getTFT().fillRoundRect(mx + 120, my + 320, mw - 240, 46, 12, cRedDk);
        getTFT().drawRoundRect(mx + 120, my + 320, mw - 240, 46, 12, cRed);
        getTFT().setFontSize(21);
        getTFT().setTextColor(cWhite);
        getTFT().writeText("INSERT SD CARD & REBOOT", mx + 120, my + 320, mw - 240, 46, HAlign::Center, VAlign::Middle, true, false);

        xSemaphoreGive(mutex_display);
        printfln(s_tag.sd_card, ANSI_ESC_RED "SD Card Mount Failed");
        return false;
    }

    float cardSize = ((float)SD_MMC.cardSize()) / (1024 * 1024);
    float freeSize = ((float)SD_MMC.cardSize() - SD_MMC.usedBytes()) / (1024 * 1024);
    printfln(s_tag.sd_card, "SD card found, " ANSI_ESC_CYAN "{:.1}" ANSI_ESC_RESET " MB by " ANSI_ESC_CYAN "{:.1} " ANSI_ESC_RESET "MB free", freeSize, cardSize);
    return true;
}

ps_ptr<char> scaleImage(ps_ptr<char> path) {
    if (path.strlen() == 0) return "/common/unknown.png";
    bool ok = path.ends_with("bmp") || path.ends_with("jpg") || path.ends_with("gif") || path.ends_with("png");
    if (path.starts_with("/png")) ok = false;
    if (!ok) return path;

    int idx = path.index_of('/', 1);
    if (idx < 0) return path;
    ps_ptr<char> tfts = displayConfig.tftSize;
    tfts += "/";
    path.insert(tfts, idx + 1);
    return path;
}
// ==================== END OF PART 6 OF 8 ====================
// ==================== PART 7A OF 8 ====================
void setVolume(uint8_t vol) {
    static bool initialized = false;
    if (initialized && vol == s_volume.cur_volume) return;
    s_volume.cur_volume = std::min<uint8_t>(vol, s_volume.volumeSteps);
    initialized         = true;
    if (modernUI.isHomeVisible()) modernUI.updateVolume();
    printfln(s_tag.action, "current volume is " ANSI_ESC_CYAN "{}", s_volume.cur_volume);
}

uint8_t downvolume() {
    uint8_t steps = std::max<uint8_t>(s_volume.volumeSteps / 20, 1);
    if (s_volume.cur_volume == 0) return 0;
    s_volume.cur_volume = (s_volume.cur_volume > steps) ? (s_volume.cur_volume - steps) : 0;
    s_f_mute            = false;
    muteChanged(false);
    return s_volume.cur_volume;
}

uint8_t upvolume() {
    uint8_t steps = std::max<uint8_t>(s_volume.volumeSteps / 20, 1);
    if (s_volume.cur_volume >= s_volume.volumeSteps) return s_volume.cur_volume;
    s_volume.cur_volume = std::min<uint8_t>(s_volume.cur_volume + steps, s_volume.volumeSteps);
    s_f_mute            = false;
    muteChanged(false);
    return s_volume.cur_volume;
}

void setStation(ps_ptr<char> url, ps_ptr<char> extension) {
    if (!url.valid()) {
        MWR_LOG_ERROR("url is empty");
        return;
    }
    s_stationName_air = url;
    if (extension.strlen()) url.appendf("&{}", extension);
    s_stationURL  = url;
    s_cur_station = 0;
    setStation(0);
}

void queueFastStationTune(const char* filePath,
                          uint16_t staNr,
                          const char* previewName) {
    if (rbSync.isRunning()) {
        if (!s_f_sleeping && !modernUI.isMediaMode() &&
            !modernUI.isPaused()) s_f_syncResumeAudio = true;
        return;
    }
    cancelDeadStationPopup();
    stopSong();
    modernUI.clearPaused();
    modernUI.clearMediaMode();
    s_cur_Codec      = 0;
    s_icyBitRate     = 0;
    s_decoderBitRate = 0;
    s_sampleRate     = 0;
    s_audioChannels  = 0;
    s_homepage.reset();
    s_icyDescription.reset();
    s_genre.reset();
    s_streamTitle.assign("Connecting...");
    if (previewName && previewName[0]) {
        s_stationName_air = previewName;
    }
    bool same = (!filePath || !filePath[0] ||
                 s_stationFile.equals(filePath));
    if (same && staNr >= 1 &&
        staNr <= staMgnt.getSumStations()) {
        s_cur_station = staNr;
    } else {
        s_cur_station = 0;
    }
    s_pendingTuneFile = (filePath && filePath[0])
        ? String(filePath) : String("");
    s_pendingTuneSta  = staNr;
    s_f_pendingTune   = true;
    modernUI.showHome();
}

void setStation(uint16_t sta) {
    if (rbSync.isRunning()) {
        if (!s_f_sleeping && !modernUI.isMediaMode() &&
            !modernUI.isPaused()) s_f_syncResumeAudio = true;
        printfln(s_tag.action,
          ANSI_ESC_YELLOW "Blocked tune during active sync");
        return;
    }
    s_f_syncResumeAudio = false;
    cancelDeadStationPopup();
    s_cthFailCounter = 0;
    if (s_f_playlistEnabled) stopSong();
    modernUI.clearPaused();
    modernUI.clearMediaMode();
    if (sta == 0) {
        connecttohost(s_stationURL);
        s_stationName_air = s_stationURL;
    } else {
        if (sta > staMgnt.getSumStations()) sta = s_cur_station;
        s_stationURL = staMgnt.getStationUrl(sta);
        connecttohost(s_stationURL);
    }
    printfln(s_tag.action, "switch to station " ANSI_ESC_CYAN "{}", sta);
    printfln(s_tag.country, "Country of origin " ANSI_ESC_YELLOW "{}", staMgnt.getStationCountry(s_cur_station));
    s_homepage.reset();
    s_streamTitle.reset();
    s_icyDescription.reset();
    s_genre.reset();
    s_sampleRate          = 0;
    s_audioChannels       = 0;
    s_f_newStreamTitle    = true;
    s_f_newIcyDescription = true;
    s_f_newMetadata       = true;
    showLogoAndStationName();

    bool isAirList = s_stationFile.valid() &&
        (s_stationFile.ends_with("/AIR.json") || s_stationFile.ends_with("/air.json") || s_stationFile.equals("AIR.json"));
    if (!isAirList && !s_f_recording && !recorder.running) {
        ps_ptr<char> staName = getStationName();
        ps_ptr<char> jpgPath = "/logo/" + staName + ".jpg";
        ps_ptr<char> pngPath = "/logo/" + staName + ".png";
        if (!SD_MMC.exists(scaleImage(jpgPath).c_get()) && !SD_MMC.exists(scaleImage(pngPath).c_get())) {
            rbSync.requestStationLogo(staName.c_get(), s_stationURL.c_get());
        }
    }
}

void nextStation()                   { setStation(staMgnt.nextStation()); }
void nextFavStation()                { setStation(staMgnt.nextFavStation()); }
void prevStation()                   { setStation(staMgnt.prevStation()); }
void prevFavStation()                { setStation(staMgnt.prevFavStation()); }
void setStationByNumber(uint16_t nr) { setStation(staMgnt.setStationByNumber(nr)); }

void savefile(ps_ptr<char> fileName, uint32_t contentLength, ps_ptr<char> contentType) {
    if (!fileName.starts_with("/")) fileName = "/" + fileName;
    if (webSrv.uploadfile(SD_MMC, fileName, contentLength, contentType)) {
        printfln(s_tag.sd_card, "save file " ANSI_ESC_CYAN "{}", fileName);
        webSrv.sendStatus(200);
    } else {
        printfln(s_tag.sd_card, "save file " ANSI_ESC_CYAN "{}" ANSI_ESC_RESET " to SD failed", fileName);
        webSrv.sendStatus(400);
    }
}

void saveImage(ps_ptr<char> fileName, uint32_t contentLength) {
    if (fileName.ends_with("jpg")) {
        ps_ptr<char> fn;
        fn.assign("/logo/");
        fn.append(displayConfig.tftSize);
        if (!fileName.starts_with("/")) fn.append("/");
        fn.append(fileName);
        if (webSrv.uploadB64image(SD_MMC, fn, contentLength)) {
            printfln(s_tag.sd_card, "save image (jpg) " ANSI_ESC_YELLOW "{}" ANSI_ESC_RESET " to SD card was successfully", fn);
            webSrv.sendStatus(200);
        } else {
            webSrv.sendStatus(400);
        }
    }
}

void setI2STone() {
    audio.setTone(s_tone.LP, s_tone.BP, s_tone.HP);
    audio.setBalance(s_tone.BAL);
}

ps_ptr<char> getI2STone() {
    ps_ptr<char> tone;
    tone.assignf("LowPass={}\nBandPass={}\nHighPass={}\nBalance={}\n", s_tone.LP, s_tone.BP, s_tone.HP, s_tone.BAL);
    return tone;
}

void SD_playFile(ps_ptr<char> pathWoFileName, ps_ptr<char> fileName) {
    pathWoFileName += fileName;
    int32_t idx = pathWoFileName.index_of("\033[", 1);
    SD_playFile((idx == -1) ? pathWoFileName : pathWoFileName.substr(0, idx), 0, true);
}

void SD_playFile(ps_ptr<char> path, uint32_t fileStartTime, bool showFN) {
    (void)showFN;
    if (!path.valid()) return;
    if (path.ends_with("m3u")) {
        if (playlist.create_playlist_from_file(path)) s_f_playlistEnabled = true;
        return;
    }

    int32_t idx = path.last_index_of('/');
    if (idx < 0) return;
    s_cur_AudioFolder      = path.substr(0, idx);
    ps_ptr<char> file_name = path.substr(idx + 1);

    printfln(s_tag.file_name, ANSI_ESC_MAGENTA "{}", file_name);
    connecttoFS("SD_MMC", path, fileStartTime);
    if (s_f_isFSConnected) s_settings.lastconnectedfile = path;
    modernUI.showExternalMedia(file_name.c_get(), path.c_get(), false);
}

static String normalizeSdPath(const char* raw) {
    if (!raw || !raw[0]) return "";
    String p(raw);
    p.trim();
    while (p.indexOf("//") >= 0) p.replace("//", "/");
    if (!p.startsWith("/")) p = "/" + p;
    while (p.length() > 1 && p.endsWith("/")) p.remove(p.length() - 1);
    if (p.indexOf("..") >= 0 || p.indexOf('\\') >= 0) return "";
    return p;
}

static bool SD_deleteRecursive(const String& path, uint8_t depth = 0) {
    if (depth > 8 || path.length() <= 1 || path == "/") return false;
    if (!SD_MMC.exists(path.c_str())) return false;
    File f = SD_MMC.open(path.c_str(), "r");
    if (!f) return false;
    if (!f.isDirectory()) {
        f.close();
        return SD_MMC.remove(path.c_str());
    }
    std::vector<String> children;
    while (true) {
        File entry = f.openNextFile();
        if (!entry) break;
        String nm(entry.name());
        int sl = nm.lastIndexOf('/');
        if (sl >= 0) nm = nm.substring(sl + 1);
        entry.close();
        if (nm.length() > 0 && nm != "." && nm != "..") {
            children.push_back(path + "/" + nm);
        }
        vTaskDelay(1);
    }
    f.close();
    for (const auto& child : children) {
        if (!SD_deleteRecursive(child, depth + 1)) return false;
        vTaskDelay(1);
    }
    return SD_MMC.rmdir(path.c_str());
}

bool SD_rename(ps_ptr<char> src, ps_ptr<char> dest) {
    if (s_f_recording || recorder.running || rbSync.isRunning()) return false;
    String s = normalizeSdPath(src.c_get());
    String d = normalizeSdPath(dest.c_get());
    if (s.length() <= 1 || d.length() <= 1 || s == d) return false;
    if (!SD_MMC.exists(s.c_str()) || SD_MMC.exists(d.c_str())) return false;
    return SD_MMC.rename(s.c_str(), d.c_str());
}

bool SD_newFolder(ps_ptr<char> folderPathName) {
    if (s_f_recording || recorder.running || rbSync.isRunning()) return false;
    String p = normalizeSdPath(folderPathName.c_get());
    if (p.length() <= 1 || SD_MMC.exists(p.c_str())) return false;
    return SD_MMC.mkdir(p.c_str());
}

bool SD_delete(ps_ptr<char> itemPath) {
    if (s_f_recording || recorder.running || rbSync.isRunning()) return false;
    String p = normalizeSdPath(itemPath.c_get());
    if (p.length() <= 1 || p == "/") return false;
    return SD_deleteRecursive(p, 0);
}

void fall_asleep() {
    if (s_f_recording || recorder.running) {
        s_f_recording          = false;
        recorder.stopRequested = true;
        for (uint8_t w = 0; w < 50 && recorder.running; w++) vTaskDelay(pdMS_TO_TICKS(50));
    }
    s_f_sleeping          = true;
    s_f_screensaverActive = false;
    s_f_displayOff        = false;
    modernUI.hide();
    muteChanged(true);

    s_f_playlistEnabled = false;
    s_f_isFSConnected   = false;
    s_f_isWebConnected  = false;
    audio.stopSong();
    changeState(SLEEP, (s_sleepMode == 0) ? 0 : 2);

    cls_weather.setNowPlaying("", "", false);
    if (s_bt_emitter.found) bt_emitter.power_off();
    printfln(s_tag.action, "falling asleep");
    rbSync.requestAutoSync("Soft Power / Table Clock");
}

void wake_up(int8_t state, int8_t subState) {
    s_f_sleeping          = false;
    s_f_screensaverActive = false;
    s_f_displayOff        = false;
    s_lastActivityMs      = millis();
    s_wakeGuardUntil      = millis() + 400;
    if (s_bt_emitter.found && s_bt_emitter.enabled) bt_emitter.power_on(s_bt_emitter.mode);
    muteChanged(false);
    audio.setVolume(s_volume.cur_volume, 1);
    printfln(s_tag.action, "awake");
    cls_weather.hide();
    cls_weather.setScreensaverMode(false);
    audio.settings.VU_LEVEL = s_f_vu_meter_enabled;
    audio.settings.SPECTRUM = s_f_spectrum_enabled;
    setTFTbrightness(s_brightness);
    changeState(state, subState);
    if (state == RADIO) {
        showLogoAndStationName();
        s_f_newStreamTitle = true;
    }
}

void setRTC(ps_ptr<char> TZString) {
    rtc.stop();
    rtc.begin(TZString);
}

ps_ptr<char> getTZString(ps_ptr<char> s_TZName) {
    ps_ptr<char> key;
    ps_ptr<char> tzString = "CET-1CEST,M3.5.0,M10.5.0/3";
    key.assignf("[\"{}\",\"", s_TZName);
    const char* p = strstr(timezones_json, key.c_get());
    if (!p) return tzString;
    p += key.strlen();
    const char* e = strchr(p, '"');
    if (!e || e == p) return tzString;
    tzString.assign(p, e - p);
    return tzString;
}

boolean isAlarm(uint8_t weekDay, uint8_t alarmDays, uint16_t minuteOfTheDay, int16_t* alarmTime) {
    uint8_t mask = 0b00000001 << weekDay;
    return (alarmDays & mask) && (alarmTime[weekDay] == minuteOfTheDay);
}

boolean copySDtoFFat(const char* path) {
    if (!s_f_FFatFound) return false;
    uint8_t buffer[1024];
    size_t  r = 0, w = 0, len = 0;
    File    file1 = SD_MMC.open(path, "r");
    File    file2 = FFat.open(path, "w");
    while (true) {
        r = file1.read(buffer, 1024);
        w = file2.write(buffer, r);
        if (r != w) {
            file1.close();
            file2.close();
            FFat.remove(path);
            return false;
        }
        len += r;
        if (r == 0) break;
    }
    bool ok = (file1.size() == len);
    file1.close();
    file2.close();
    return ok;
}

void muteChanged(bool m) {
    s_f_muteIsPressed = false;
    if (m) {
        s_f_mute = true;
        audio.setVolume(0);
        vTaskDelay(pdMS_TO_TICKS(15));
        if (AMP_ENABLED != -1) {
            digitalWrite(AMP_ENABLED, (AMP_EN_INVERSION == 0) ? LOW : HIGH);
            printfln(s_tag.action, "mute, On Board Amplifier is off");
        }
        webSrv.send("mute=", "1");
    } else {
        s_f_mute = false;
        audio.setVolume(0);
        if (AMP_ENABLED != -1) {
            digitalWrite(AMP_ENABLED, (AMP_EN_INVERSION == 0) ? HIGH : LOW);
            vTaskDelay(pdMS_TO_TICKS(15));
            printfln(s_tag.action, "unmute, On Board Amplifier is on");
        }
        audio.setVolume(s_volume.cur_volume, 1);
        webSrv.send("mute=", "0");
    }
    if (modernUI.isActive()) modernUI.updateMute();
    updateSettings();
}

void logAlarmItems() {
    const char wd[7][11] = {"Sunday:   ", "Monday:   ", "Tuesday:  ", "Wednesday:", "Thursday: ", "Friday:   ", "Saturday: "};
    uint8_t    mask      = 0b00000001;
    for (uint8_t i = 0; i < 7; i++) {
        if (s_alarmdays & mask) {
            printfln(s_tag.alarm_time, ANSI_ESC_YELLOW "{} " ANSI_ESC_CYAN "{:02}:{:02}", wd[i], s_alarmtime[i] / 60, s_alarmtime[i] % 60);
        } else {
            printfln(s_tag.alarm_time, ANSI_ESC_YELLOW "{} No alarm is set", wd[i]);
        }
        mask <<= 1;
    }
}

void setTimeCounter(uint8_t sec) {
    (void)sec;
    s_timeCounter.active = false;
}

void handleTimeCounter() {
    s_timeCounter.active = false;
}

void setTFTbrightness(uint8_t brightness) {
    uint8_t minBr = std::max<uint8_t>((uint8_t)BRIGHTNESS_MIN, 20);
    uint8_t duty  = std::clamp<uint8_t>(brightness, minBr, 255);
    if (BRIGHTNESS_INVERSION) duty = 255 - duty;
    if ((s_f_sleeping && s_sleepMode == 0) || s_f_displayOff) duty = BRIGHTNESS_INVERSION ? 255 : 0;

    if (TFT_BL >= 0) {
        ledc_set_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0, duty);
        ledc_update_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0);
    }
}

void enterDisplayOff() {
    s_f_displayOff       = true;
    s_dispOffFirstTapMs  = 0;
    s_f_dispOffPressDown = false;
    s_wakeGuardUntil     = millis() + 450;
    s_lastActivityMs     = millis();
    modernUI.hide();
    audio.settings.VU_LEVEL = false;
    audio.settings.SPECTRUM = false;
    xSemaphoreTake(mutex_display, portMAX_DELAY);
    getTFT().fillRect(0, 0, displayConfig.dispWidth, displayConfig.dispHeight, TFT_BLACK);
    xSemaphoreGive(mutex_display);
    if (TFT_BL >= 0) {
        uint8_t offDuty = BRIGHTNESS_INVERSION ? 255 : 0;
        ledc_set_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0, offDuty);
        ledc_update_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0);
    }
    printfln(s_tag.action, ANSI_ESC_YELLOW "Display turned OFF (audio running) - double-tap screen to wake");
}

void wakeFromDisplayOff() {
    s_f_displayOff       = false;
    s_dispOffFirstTapMs  = 0;
    s_f_dispOffPressDown = false;
    s_wakeGuardUntil     = millis() + 450;
    s_lastActivityMs     = millis();
    setTFTbrightness(s_brightness);
    modernUI.resumeFromSaver();
    syncAudioMeterTaskState();
    printfln(s_tag.action, ANSI_ESC_GREEN "Display turned ON via double-tap");
}

void applySaverBrightness() {
    uint8_t minBr  = std::max<uint8_t>((uint8_t)BRIGHTNESS_MIN, 20);
    uint8_t scaled = static_cast<uint8_t>((static_cast<uint16_t>(s_brightness) * s_saver_opacity) / 100);
    setTFTbrightness(std::max<uint8_t>(scaled, minBr));
}

void safeRestart(bool saveSettings) {
    if (s_f_recording || recorder.running) {
        s_f_recording          = false;
        recorder.stopRequested = true;
        for (uint8_t w = 0; w < 50 && recorder.running; w++) vTaskDelay(pdMS_TO_TICKS(50));
    }
    if (saveSettings) updateSettings();
    stopSong();
    audio.setVolume(0);
    if (AMP_ENABLED >= 0) {
        digitalWrite(AMP_ENABLED, (AMP_EN_INVERSION == 0) ? LOW : HIGH);
    }
    xSemaphoreTake(mutex_display, portMAX_DELAY);
    getTFT().fillRect(0, 0, displayConfig.dispWidth, displayConfig.dispHeight, TFT_BLACK);
    xSemaphoreGive(mutex_display);
    if (TFT_BL >= 0) {
        uint8_t offDuty = BRIGHTNESS_INVERSION ? 255 : 0;
        ledc_set_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0, offDuty);
        ledc_update_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0);
    }
    vTaskDelay(pdMS_TO_TICKS(150));
    ESP.restart();
}
// ==================== END OF PART 7A OF 8 ====================
// ==================== PART 7B OF 8 ====================
// —————————————————————————————————————————————————————————————————————————————
// 📌📌📌  C H A N G E   S T A T E  (100% Native Radio UI)  📌📌📌
// —————————————————————————————————————————————————————————————————————————————

void changeState(int8_t state, int8_t subState) {
    printfln(s_tag.action, "current state is " ANSI_ESC_GREEN "{}({})" ANSI_ESC_RESET ", required state " ANSI_ESC_GREEN "{}({})",
             (s_state >= 0) ? statusItems[s_state].name : "NONE", s_subState, (state >= 0) ? statusItems[state].name : "NONE", subState);
    bool newState     = (state != s_state);
    s_subState        = subState;
    s_subState_radio  = UNDEFINED;
    s_subState_player = UNDEFINED;
    s_subState_clock  = UNDEFINED;

    switch (state) {
        case RADIO: {
            if (newState) {
                webSrv.send("changeState=", "RADIO");
                if (s_state == PLAYER || s_state == DLNA) modernUI.clearMediaMode();
                if (!s_f_isWebConnected && !modernUI.isMediaMode() && (!modernUI.isPaused() || s_state == PLAYER || s_state == DLNA)) {
                    setStation(s_cur_station);
                }
            }
            modernUI.showHome();
            s_subState_radio = 0;
            break;
        }
        case STATIONSLIST:
            modernUI.showStations();
            break;
        case PLAYER:
        case AUDIOFILESLIST: {
            if (newState) {
                stopSong();
                webSrv.send("changeState=", "PLAYER");
            }
            modernUI.setMediaMode(true);
            if (subState == 1) modernUI.showHome();
            else               modernUI.showMedias();
            s_subState_player = subState;
            break;
        }
        case DLNA:
        case DLNAITEMSLIST:
            webSrv.send("changeState=", "DLNA");
            modernUI.showDlna();
            break;
        case CLOCK:
            modernUI.showWeatherSaver();
            break;
        case ALARMCLOCK:
        case SLEEPTIMER:
            modernUI.showAlarmSleep();
            break;
        case SETTINGS:
        case IR_SETTINGS:
            modernUI.showSettings();
            break;
        case BRIGHTNESS:
            modernUI.showDisplay();
            break;
        case EQUALIZER:
            modernUI.showEq();
            break;
        case BLUETOOTH:
            if (newState) webSrv.send("changeState=", "BLUETOOTH");
            modernUI.showBluetooth();
            break;
        case RINGING: {
            s_f_syncPopupActive = false;
            s_f_displayOff      = false;
            if (s_volume.ringVolume > 0) {
                setTFTbrightness(s_brightness);
                printfln(s_tag.action, ANSI_ESC_MAGENTA "Alarm Ringing");
                setVolume(s_volume.ringVolume);
                audio.setVolume(s_volume.ringVolume);
                muteChanged(false);
                connecttoFS("SD_MMC", "/ring/alarm_clock.mp3");
                modernUI.showAlarmRinging();
            } else {
                s_f_eof_alarm = true;
            }
            break;
        }
        case WIFI_SETTINGS:
            modernUI.showWifiSetup();
            break;
        case SLEEP: {
            modernUI.hide();
            clearAll(TFT_BG_IS_BLACK);
            if (subState == 0) {
                setTFTbrightness(0);
            } else {
                applySaverBrightness();
                cls_weather.setScreensaverMode(true);
                cls_weather.show();
            }
            break;
        }
        case WEATHER:
            modernUI.showWeatherFull();
            break;
        default:
            modernUI.showHome();
            break;
    }

    s_ir_btn_select = UNDEFINED;
    s_state         = state;
}

ps_ptr<char> get_WiFi_PW(const char* ssid) {
    ps_ptr<char> line;
    ps_ptr<char> password = "";
    for (int j = 0; j < 6; j++) {
        if (j == 0) line = pref.getString("wifiStr0").c_str();
        if (j == 1) line = pref.getString("wifiStr1").c_str();
        if (j == 2) line = pref.getString("wifiStr2").c_str();
        if (j == 3) line = pref.getString("wifiStr3").c_str();
        if (j == 4) line = pref.getString("wifiStr4").c_str();
        if (j == 5) line = pref.getString("wifiStr5").c_str();
        if (line.starts_with(ssid) && line[strlen(ssid)] == '\t') {
            int idx  = line.index_of("\t", 0);
            password = line.substr(idx + 1);
        }
    }
    return password;
}

/*  ╔═══════════════════════════════════════════════════════════════════════════════════════════╗
    ║                                  A U D I O  &  I R   E V E N T S                          ║
    ╚═══════════════════════════════════════════════════════════════════════════════════════════╝   */

void my_audio_info(Audio::msg_t m) {
    ps_ptr<char> msg = m.msg;
    switch (m.e) {
        case Audio::evt_info:
            if (msg.ends_with("failed!")) {
                printflnCut(s_tag.audio_info, "", ANSI_ESC_YELLOW, msg);
                s_streamTitle.assignf(ANSI_ESC_ORANGE "{}", msg);
                s_f_newStreamTitle = true;
                s_f_webFailed      = true;
                if (!s_f_audioDecodedOk && !modernUI.isMediaMode() && !modernUI.isPaused()) {
                    snprintf(s_audioFailReason, sizeof(s_audioFailReason), "%s", msg.c_get() ? msg.c_get() : "Stream request failed");
                    s_f_audioStreamFail = true;
                }
                return;
            }
            if (msg.starts_with("FLAC")) { printflnCut(s_tag.audio_info, "", ANSI_ESC_GREEN, msg); return; }
            if (msg.ends_with("Stream lost")) { printflnCut(s_tag.audio_info, "", ANSI_ESC_YELLOW, msg); return; }
            if (msg.starts_with("The host has disconnected")) {
                printflnCut(s_tag.audio_info, "", ANSI_ESC_YELLOW, msg);
                uint32_t nowMs = millis();
                if (s_reconnBurstStartMs == 0 || (nowMs - s_reconnBurstStartMs) > 20000UL) {
                    s_reconnBurstStartMs = nowMs;
                    s_reconnBurstCount   = 1;
                } else {
                    s_reconnBurstCount++;
                }
                if (s_reconnBurstCount >= 4) {
                    s_reconnBurstCount  = 0;
                    s_f_streamLoopAbort = true;
                }
                return;
            }
            if (msg.starts_with("syncword not found") && !s_f_audioDecodedOk && !modernUI.isMediaMode()) {
                if (++s_syncwordFailCount >= 8) {
                    s_syncwordFailCount = 0;
                    s_f_decodeFailHeal  = true;
                }
            }
            if (msg.starts_with("authent")) { printflnCut(s_tag.audio_info, "", ANSI_ESC_GREEN, msg); return; }
            if (msg.starts_with("StreamTitle=")) return;
            if (msg.starts_with("SampleRate (Hz)")) {
                s_f_audioDecodedOk  = true;
                s_syncwordFailCount = 0;
                uint32_t sampleRate = static_cast<uint32_t>(m.arg1);
                s_sampleRate        = sampleRate;
                s_f_newMetadata     = true;
                if (s_i2c_items.pcm5122_found) pcm5122.setSampleRate(sampleRate);
            }
            if (msg.starts_with("Channels:")) {
                s_audioChannels = static_cast<uint8_t>(m.arg1);
                s_f_newMetadata = true;
            }
            if (msg.starts_with("HTTP/") && msg.strlen() > 9 && msg[9] > '3') {
                printflnCut(s_tag.audio_info, "", ANSI_ESC_RED, msg);
                if (!s_f_audioDecodedOk && !modernUI.isMediaMode() && !modernUI.isPaused()) {
                    snprintf(s_audioFailReason, sizeof(s_audioFailReason), "%s", msg.c_get());
                    s_f_audioStreamFail = true;
                } else if (s_f_audioDecodedOk && !modernUI.isMediaMode() && !modernUI.isPaused() &&
                           (msg.index_of("404", 0) > 0 || msg.index_of("503", 0) > 0)) {
                    uint32_t nowMs = millis();
                    if (s_midStream404StartMs == 0 || (nowMs - s_midStream404StartMs) > 15000UL) {
                        s_midStream404StartMs = nowMs;
                        s_midStream404Count   = 1;
                    } else if (++s_midStream404Count >= 2) {
                        s_midStream404Count = 0;
                        s_f_hlsResync       = true;
                    }
                }
                return;
            }
            if (msg.starts_with("ERROR:")) { printflnCut(s_tag.audio_info, "", ANSI_ESC_RED, msg); return; }
            if (CORE_DEBUG_LEVEL >= ARDUHAL_LOG_LEVEL_WARN) { printfln(s_tag.audio_info, ANSI_ESC_GREEN "{}", msg); return; }
            break;

        case Audio::evt_name:
            s_stationName_air = msg;
            printfln(s_tag.audio_info, "StationName: " ANSI_ESC_MAGENTA "{}", msg);
            s_f_newStationName = true;
            break;

        case Audio::evt_streamtitle: {
            ps_ptr<char> norm = normalizeStreamTitle(msg);
            if (norm.starts_with("HTTP/")) {
                printfln(s_tag.audio_info, ANSI_ESC_YELLOW "Suppressed HTTP status in StreamTitle: {}", norm);
                if (s_f_audioDecodedOk && !modernUI.isMediaMode() && !modernUI.isPaused() &&
                    (norm.index_of("404", 0) > 0 || norm.index_of("503", 0) > 0)) {
                    uint32_t nowMs = millis();
                    if (s_midStream404StartMs == 0 || (nowMs - s_midStream404StartMs) > 15000UL) {
                        s_midStream404StartMs = nowMs;
                        s_midStream404Count   = 1;
                    } else if (++s_midStream404Count >= 2) {
                        s_midStream404Count = 0;
                        s_f_hlsResync       = true;
                    }
                }
                break;
            }
            if (!s_streamTitle.valid() || !s_streamTitle.equals(norm)) {
                s_streamTitle = norm;
                printfln(s_tag.audio_info, "StreamTitle: " ANSI_ESC_YELLOW "{}", s_streamTitle);
                s_f_newStreamTitle = true;
            }
            break;
        }

        case Audio::evt_eof:
            s_f_isWebConnected = false;
            s_f_isFSConnected  = false;
            s_f_eof            = true;
            printflnCut(s_tag.audio_info, "end of file: ", ANSI_ESC_YELLOW, msg);
            if (modernUI.isMediaMode()) {
                webSrv.send("SD_playFile=", "end of audiofile");
                if (!s_f_playlistEnabled) s_f_mediaEof = true;
            }
            if (s_state == RINGING && msg.starts_with("alarm")) {
                s_f_eof_alarm = true;
            }
            break;

        case Audio::evt_lasthost:
            if (s_f_playlistEnabled) return;
            if (s_state == RADIO && !modernUI.isMediaMode()) s_settings.lastconnectedhost = msg;
            printflnCut(s_tag.audio_info, "lastURL: ", ANSI_ESC_YELLOW, msg);
            webSrv.send("stationURL=", msg);
            break;

        case Audio::evt_icyurl:
            if (msg.strlen() > 5) {
                printflnCut(s_tag.audio_info, "icy-url: ", ANSI_ESC_YELLOW, msg);
                s_homepage = msg;
                if (!s_homepage.starts_with("http")) s_homepage = "http://" + s_homepage;
            }
            break;

        case Audio::evt_icylogo:
            if (msg.strlen() > 5) printflnCut(s_tag.audio_info, "icy-logo: ", ANSI_ESC_RESET, msg);
            break;

        case Audio::evt_id3data:
            printfln(s_tag.audio_info, "id3data: " ANSI_ESC_GREEN "{}", msg);
            break;

        case Audio::evt_image:
            for (size_t i = 0; i < m.vec1.size(); i += 2) {
                printfln(s_tag.audio_info, "CoverImage: " ANSI_ESC_GREEN "segment {:02}, pos {:08}, len {:08}", i / 2, m.vec1[i], m.vec1[i + 1]);
            }
            break;

        case Audio::evt_icydescription:
            s_icyDescription      = msg;
            s_f_newIcyDescription = true;
            if (msg.strlen()) printfln(s_tag.audio_info, "icy-descr: " ANSI_ESC_YELLOW "{}", msg);
            break;

        case Audio::evt_bitrate:
            if (!msg.strlen()) return;
            s_icyBitRate    = msg.to_uint32();
            s_f_newBitRate  = true;
            s_f_newMetadata = true;
            printfln(s_tag.audio_info, "bitRate: " ANSI_ESC_CYAN "{}", s_icyBitRate);
            break;

        case Audio::evt_lyrics:
            printfln(s_tag.audio_info, "sync lyrics: " ANSI_ESC_YELLOW "{}", msg);
            s_lyrics      = msg;
            s_f_newLyrics = true;
            break;

        case Audio::evt_genre:
            s_genre         = msg;
            s_f_newMetadata = true;
            printfln(s_tag.audio_info, "genre: " ANSI_ESC_YELLOW "{}", msg);
            break;

        case Audio::evt_vu: {
            static uint32_t lastVuMs = 0;
            if (modernUI.isHomeVisible() && !modernUI.isModalOpen() && !s_f_displayOff && !s_f_sleeping && !s_f_screensaverActive && !s_otaPopActive && !s_f_syncPopupActive && !s_deadPopActive) {
                uint32_t now = millis();
                if (now - lastVuMs >= (s_f_audioLowBuf ? 120UL : ((s_f_recording || recorder.running) ? 75UL : 35UL))) {
                    lastVuMs = now;
                    if (m.vec1.size() >= 4) modernUI.updateVU(m.vec1[0], m.vec1[1], m.vec1[2], m.vec1[3]);
                }
            }
        } break;

        case Audio::evt_spectrum: {
            static uint32_t lastSpecMs = 0;
            if (modernUI.isHomeVisible() && !modernUI.isModalOpen() && !s_f_displayOff && !s_f_sleeping && !s_f_screensaverActive && !s_otaPopActive && !s_f_syncPopupActive && !s_deadPopActive) {
                uint32_t now = millis();
                if (now - lastSpecMs >= (s_f_audioLowBuf ? 120UL : ((s_f_recording || recorder.running) ? 75UL : 35UL))) {
                    lastSpecMs = now;
                    modernUI.updateSpectrum(m.vec1, m.vec2);
                }
            }
        } break;

        case Audio::evt_bt:  printfln(s_tag.audio_info, "bt_source: " ANSI_ESC_GREEN "{}", msg); break;
        case Audio::evt_log: printfln(m.s, "{}", msg); break;
        default:             printfln("message", "{}", msg); break;
    }
}

void on_BH1750(uint16_t lux) {
    constexpr float MIN_PWM = 0.0f;
    constexpr float MAX_PWM = 255.0f;
    float           L0      = 512 - 2 * s_brightness;
    constexpr float k       = 2.0f;
    if (lux <= 0) lux = 1;
    float x = std::clamp(MAX_PWM / (1.0f + powf(L0 / static_cast<float>(lux), k)), MIN_PWM, MAX_PWM);
    setTFTbrightness(static_cast<uint8_t>(x));
}

void ftp_debug(const char* info) {
    ps_ptr<char> i = info;
    if (i.starts_with("File Name")) return;
    printfln(s_tag.ftp_server, "{}", info);
}
void RTIME_info(const char* info) { printfln(s_tag.rtime_info, "{}", info); }
void tft_info(const char* info)   { printfln(s_tag.tft_info, "{}", info); }
void tp_info(const char* info)    { printfln(s_tag.tp_info, "{}", info); }

void ir_code(uint8_t addr, uint8_t cmd) {
    printfln(s_tag.ir_info, "ir_code: " ANSI_ESC_YELLOW "IR address " ANSI_ESC_BLUE "0x{:02X}, " ANSI_ESC_YELLOW "IR command " ANSI_ESC_BLUE "0x{:02X}", addr, cmd);
    ps_ptr<char> buff;
    buff.assignf("0x{:02X}", addr); webSrv.send("IR_address=", buff);
    buff.assignf("0x{:02X}", cmd);  webSrv.send("IR_command=", buff);
}

void ir_res(uint32_t res) {
    if (s_state != RADIO || s_f_sleeping) return;
    printfln(s_tag.ir_info, "ir_result: " ANSI_ESC_YELLOW "Stationnumber " ANSI_ESC_BLUE "{}", (long unsigned)res);
    setStationByNumber(res);
    if (modernUI.isHomeVisible()) modernUI.updateNowPlaying();
}

void ir_number(uint16_t num) { (void)num; }

void ir_released(int8_t key) {
    printfln(s_tag.ir_info, "ir_code: " ANSI_ESC_YELLOW "released ir key nr: " ANSI_ESC_BLUE "{:02}, <{}>", key, ir_symbols[key]);
    tp_released(0, 0);
}

void ir_long_key(int8_t key) {
    printfln(s_tag.ir_info, "ir_code: " ANSI_ESC_YELLOW "long pressed ir key nr: " ANSI_ESC_BLUE "{:02}, <{}>", key, ir_symbols[key]);
    if (key == 16) {
        if (!s_f_sleeping) fall_asleep();
        else               wake_up(RADIO, 0);
    }
}

void ir_short_key(int8_t key) {
    s_f_ok_from_ir = false;
    printfln(s_tag.ir_info, "ir_code: " ANSI_ESC_YELLOW "short pressed ir key nr: " ANSI_ESC_BLUE "{:02}, <{}>", key, ir_symbols[key]);
    if (s_f_sleeping && key != 20) return;

    switch (key) {
        case 10: muteChanged(!s_f_mute); break;
        case 11:
            if (modernUI.isMediaMode()) modernUI.stepMedia(+1);
            else nextFavStation();
            break;
        case 12:
            if (modernUI.isMediaMode()) modernUI.stepMedia(-1);
            else prevFavStation();
            break;
        case 13: case 27: downvolume(); break;
        case 14: case 26: upvolume();   break;
        case 15:
            if (s_state == SETTINGS) changeState(RADIO, 0);
            else                     changeState(SETTINGS, 0);
            break;
        case 16:
            if (s_state == RINGING) { stopSong(); s_f_eof_alarm = true; }
            else modernUI.togglePlayPause();
            break;
        case 18: modernUI.togglePlayPause(); break;
        case 19:
            if (s_state == RINGING) { stopSong(); s_f_eof_alarm = true; }
            else { stopSong(); modernUI.updateNowPlaying(); }
            break;
        case 20:
            if (!s_f_sleeping) fall_asleep();
            else               wake_up(RADIO, 0);
            break;
        case 21: if (s_state != RADIO)      { setStation(s_cur_station); changeState(RADIO, 0); } break;
        case 22: if (s_state != PLAYER)     changeState(PLAYER, 0);     break;
        case 23: if (s_state != DLNA)       changeState(DLNA, 0);       break;
        case 24: if (s_state != WEATHER)    changeState(WEATHER, 0);    break;
        case 25: if (s_state != SLEEPTIMER) changeState(SLEEPTIMER, 0); break;
        case 28: if (audio.isRunning() && modernUI.isMediaMode()) audio.setTimeOffset(-30); break;
        case 29: if (audio.isRunning() && modernUI.isMediaMode()) audio.setTimeOffset(+30); break;
        case 30: nextStation(); break;
        case 31: prevStation(); break;
        default: MWR_LOG_WARN("unknown IR code: {}", key); break;
    }
}
// ==================== END OF PART 7B OF 8 ====================
// ==================== PART 8 OF 8 (END OF FILE) ====================
// —————————————————————————————————————————————————————————————————————————————
// 📌📌📌  W E B S R V  &  S U B S Y S T E M   C A L L B A C K S  📌📌📌
// —————————————————————————————————————————————————————————————————————————————

// clang-format off
void WEBSRV_onCommand(ps_ptr<char> cmd, ps_ptr<char> param, ps_ptr<char> arg) {
    if (CORE_DEBUG_LEVEL == ARDUHAL_LOG_LEVEL_DEBUG) {
        printfln(s_tag.webserver, "WS_onCmd: " ANSI_ESC_YELLOW "cmd=\"{}\", params=\"{}\", arg=\"{}\"", cmd, param, arg);
    }
    #define CMD_EQUALS(x) if (cmd.equals(x) == true)

    CMD_EQUALS("ping")                 { webSrv.send("pong", ""); return; }
    CMD_EQUALS("set_terminal")         { s_f_webTerminal = (param == "1" || param == "true"); return; }
    CMD_EQUALS("index.html")           { printfln(s_tag.webserver, "Webpage: " ANSI_ESC_ORANGE "index.html"); webSrv.show(index_html, webSrv.TEXT); return; }
    CMD_EQUALS("index.js")             { printfln(s_tag.webserver, "Script: " ANSI_ESC_ORANGE "index.js"); webSrv.show(index_js, webSrv.JS); return; }
    CMD_EQUALS("favicon.ico")          { webSrv.streamfile(SD_MMC, "/favicon.ico"); return; }

    CMD_EQUALS("test")                 { ps_ptr<char> p;
                                         p.assignf("free heap: {}, Inbuff filled: {}, Inbuff free: {}, PSRAM filled {}, PSRAM free {},",
                                                   ESP.getFreeHeap(), audio.inBufferFilled(), audio.inBufferFree(),
                                                   (ESP.getPsramSize() - ESP.getFreePsram()), ESP.getFreePsram());
                                         webSrv.send("test=", p);
                                         printfln(s_tag.webserver, "audiotask .. stackHighWaterMark: {} bytes", (long unsigned)audio.getHighWatermark() * 4);
                                         printfln(s_tag.webserver, "looptask ... stackHighWaterMark: {} bytes", (long unsigned)uxTaskGetStackHighWaterMark(NULL) * 4);
                                         printfln(s_tag.webserver, "maxAllocHeap {}, maxAllocPsram {} ", ESP.getMaxAllocHeap(), ESP.getMaxAllocPsram());
                                         return; }

    CMD_EQUALS("get_mute")             { webSrv.send("mute=", s_f_mute ? "1" : "0"); return; }
    CMD_EQUALS("set_mute")             { muteChanged(!s_f_mute); return; }
    CMD_EQUALS("upvolume")             { webSrv.send("volume=", upvolume()); return; }
    CMD_EQUALS("downvolume")           { webSrv.send("volume=", downvolume()); return; }
    CMD_EQUALS("get_volumeSteps")      { webSrv.send("volumeSteps=", s_volume.volumeSteps); return; }

    CMD_EQUALS("set_volumeSteps")      { uint32_t newSteps = std::max<uint32_t>(param.to_uint32(), 21);
                                         s_volume.cur_volume       = map_l(s_volume.cur_volume, 0, s_volume.volumeSteps, 0, newSteps);
                                         s_volume.ringVolume       = map_l(s_volume.ringVolume, 0, s_volume.volumeSteps, 0, newSteps); webSrv.send("ringVolume=", s_volume.ringVolume);
                                         s_volume.volumeAfterAlarm = map_l(s_volume.volumeAfterAlarm, 0, s_volume.volumeSteps, 0, newSteps); webSrv.send("volAfterAlarm=", s_volume.volumeAfterAlarm);
                                         s_volume.volumeSteps      = newSteps; webSrv.send("volumeSteps=", s_volume.volumeSteps); audio.setVolumeSteps(s_volume.volumeSteps);
    audio.setVolumeCurve([](float t) {
        float inv = 1.0f - t;
        return -42.0f * inv * inv; // Clean 0.0 dB ceiling + smooth loudness taper
    });
                                         setVolume(s_volume.cur_volume); updateSettings();
                                         printfln(s_tag.webserver, "new volume steps: " ANSI_ESC_CYAN "{}", s_volume.volumeSteps);
                                         return; }

    CMD_EQUALS("get_ringVolume")       { webSrv.send("ringVolume=", s_volume.ringVolume); return; }
    CMD_EQUALS("set_ringVolume")       { s_volume.ringVolume = param.to_int32(); webSrv.send("ringVolume=", s_volume.ringVolume); updateSettings();
                                         printfln(s_tag.webserver, "new ring volume: " ANSI_ESC_CYAN "{}", s_volume.ringVolume); return; }

    CMD_EQUALS("get_volAfterAlarm")    { webSrv.send("volAfterAlarm=", s_volume.volumeAfterAlarm); return; }
    CMD_EQUALS("set_volAfterAlarm")    { s_volume.volumeAfterAlarm = param.to_int32(); webSrv.send("volAfterAlarm=", s_volume.volumeAfterAlarm); updateSettings();
                                         printfln(s_tag.webserver, "new volume after alarm: " ANSI_ESC_CYAN "{}", s_volume.volumeAfterAlarm); return; }

    CMD_EQUALS("homepage")             { webSrv.send("homepage=", s_homepage); return; }
    CMD_EQUALS("to_listen")            { webSrv_send_station_items(); return; }
    CMD_EQUALS("get_tone")             { webSrv.send("settone=", getI2STone()); return; }
    CMD_EQUALS("get_streamtitle")      { webSrv.reply(s_streamTitle, webSrv.TEXT); return; }

    CMD_EQUALS("LowPass")              { s_tone.LP  = param.to_int32(); setI2STone(); updateSettings(); modernUI.refreshSettings(); return; }
    CMD_EQUALS("BandPass")             { s_tone.BP  = param.to_int32(); setI2STone(); updateSettings(); modernUI.refreshSettings(); return; }
    CMD_EQUALS("HighPass")             { s_tone.HP  = param.to_int32(); setI2STone(); updateSettings(); modernUI.refreshSettings(); return; }
    CMD_EQUALS("Balance")              { s_tone.BAL = param.to_int32(); setI2STone(); updateSettings(); modernUI.refreshSettings(); return; }

    CMD_EQUALS("prev_station")         { prevFavStation(); return; }
    CMD_EQUALS("next_station")         { nextFavStation(); return; }
    CMD_EQUALS("set_station")          { uint16_t staNr = param.to_uint32(); if (staNr != s_cur_station) setStationByNumber(staNr); return; }
    CMD_EQUALS("stationURL")           { setStation(param, arg); printfln(s_tag.webserver, "StationName: " ANSI_ESC_MAGENTA "{}", param); return; }

    CMD_EQUALS("webFileURL")           { stopSong(); modernUI.setMediaMode(true); connecttohost(param);
                                         modernUI.showExternalMedia(param.c_get(), param.c_get(), true); return; }

    CMD_EQUALS("get_networks")         { webSrv.send("networks=", WiFi.SSID().c_str()); return; }
    CMD_EQUALS("forget_wifi")          { bool ok = forgetWiFiCredentials(param.c_get()); webSrv.send("wifi_forget=", ok ? "1" : "0"); return; }
    CMD_EQUALS("get_ota_url")          { String u = pref.isKey("otaUrl") ? pref.getString("otaUrl", DEFAULT_GITHUB_OTA_URL) : String(DEFAULT_GITHUB_OTA_URL); webSrv.send("ota_url=", u.c_str()); printfln(s_tag.setup, "GitHub OTA URL: {}", u.c_str()); return; }
    CMD_EQUALS("set_ota_url")          { if (param.strlen() >= 12) { pref.putString("otaUrl", param.c_get()); webSrv.send("ota_url=", param.c_get()); printfln(s_tag.setup, ANSI_ESC_GREEN "Saved GitHub OTA URL: {}", param.c_get()); } return; }
    CMD_EQUALS("ota_github")           { bool ok = startGitHubOTA(param.c_get()); webSrv.send("ota_status=", ok ? "started" : "error"); return; }
    CMD_EQUALS("get_tftSize")          { webSrv.send("tftSize=", displayConfig.tftSize); return; }
    CMD_EQUALS("get_timeZones")        { webSrv.send("timezones=", timezones_json); return; }
    CMD_EQUALS("get_locations")        { webSrv.send("location=", locations_json); return; }

    CMD_EQUALS("set_timeZone")         { s_TZName = param; s_TZString = arg;
                                         printfln(s_tag.webserver, "Timezone: .. " ANSI_ESC_BLUE "{}, {}", param, arg);
                                         setRTC(s_TZString); meteo.set_timeZone(s_TZName); updateSettings(); return; }

    CMD_EQUALS("set_location")         { s_location = param;
                                         int32_t sep = arg.index_of("|", 0);
                                         if (sep < 0 || arg.index_of("|", sep + 1) >= 0) return;
                                         s_latiitude = arg.substr(0, sep); s_longitude = arg.substr(sep + 1);
                                         meteo.set_coordinates(s_latiitude, s_longitude); cls_weather.setCityName(s_location);
                                         printfln(s_tag.webserver, "Location: .. " ANSI_ESC_BLUE "{}, lat: {}, long: {}", s_location, s_latiitude, s_longitude);
                                         meteo.send_request(); updateSettings(); return; }

    CMD_EQUALS("get_timeZoneName")     { webSrv.reply(s_TZName, webSrv.TEXT); return; }
    CMD_EQUALS("get_myLocation")       { ps_ptr<char> loc = s_location; loc.appendf("&{}|{}", s_latiitude, s_longitude); webSrv.reply(loc, webSrv.TEXT); return; }

    CMD_EQUALS("get_temperature_unit") { webSrv.send("temperature_unit=", s_temperature_unit); return; }
    CMD_EQUALS("set_temperature_unit") { s_temperature_unit = param; updateSettings(); meteo.send_request(); printfln(s_tag.meteo_info, ANSI_ESC_GREEN "Update Meteo [°{}]", s_temperature_unit); return; }
    CMD_EQUALS("get_pressure_unit")    { webSrv.send("pressure_unit=", s_pressure_unit); return; }
    CMD_EQUALS("set_pressure_unit")    { s_pressure_unit = param; updateSettings(); meteo.send_request(); printfln(s_tag.meteo_info, ANSI_ESC_GREEN "Update Meteo [{}]", s_pressure_unit); return; }
    CMD_EQUALS("get_wind_speed_unit")  { webSrv.send("wind_speed_unit=", s_wind_speed_unit); return; }
    CMD_EQUALS("set_wind_speed_unit")  { s_wind_speed_unit = param; updateSettings(); meteo.send_request(); printfln(s_tag.meteo_info, ANSI_ESC_GREEN "Update Meteo [{}]", s_wind_speed_unit); return; }

    CMD_EQUALS("change_state")         { if (param == "RADIO" && (s_state != RADIO || modernUI.isMediaMode())) {
                                             bool wasMedia = modernUI.isMediaMode();
                                             if (wasMedia || s_f_playlistEnabled) stopSong();
                                             modernUI.clearMediaMode();
                                             if (s_state == RADIO) {
                                                 if (wasMedia || !s_f_isWebConnected) setStation(s_cur_station);
                                                 modernUI.showHome();
                                             } else {
                                                 changeState(RADIO, 0);
                                             }
                                             return;
                                         }
                                         else if (param == "PLAYER"      && s_state != PLAYER)      { stopSong(); changeState(PLAYER, 0); return; }
                                         else if (param == "DLNA"        && s_state != DLNA)        { stopSong(); changeState(DLNA, 0);   return; }
                                         else if (param == "BLUETOOTH"   && s_state != BLUETOOTH)   { changeState(BLUETOOTH, 0); return; }
                                         else if (param == "IR_SETTINGS" && s_state != IR_SETTINGS) { changeState(IR_SETTINGS, 0); return; }
                                         return; }

    CMD_EQUALS("stopfile")             { if (!s_f_isFSConnected && !s_f_isWebConnected) { webSrv.send("resumefile=", "There is no audio file active"); return; }
                                         stopSong(); webSrv.send("stopfile=", "audiofile stopped");
                                         if (modernUI.isActive()) modernUI.updateNowPlaying();
                                         else changeState(PLAYER, 0);
                                         return; }

    CMD_EQUALS("pause_resume")         { if (!s_f_isFSConnected && !s_f_isWebConnected) { webSrv.send("resumefile=", "There is no audio file active"); return; }
                                         audio.pauseResume();
                                         s_f_pauseResume = !audio.isRunning();
                                         webSrv.send("resumefile=", audio.isRunning() ? "audiofile resumed" : "audiofile paused");
                                         if (modernUI.isActive()) modernUI.updateNowPlaying();
                                         return; }

    CMD_EQUALS("get_alarmdays")        { ps_ptr<char> ad; ad.assignf("{}", s_alarmdays); webSrv.send("alarmdays=", ad); return; }
    CMD_EQUALS("set_alarmdays")        { s_alarmdays = param.to_uint32(); updateSettings(); return; }
    CMD_EQUALS("get_alarmtime")        { return; }
    CMD_EQUALS("set_alarmtime")        { return; }

    CMD_EQUALS("get_timeAnnouncement") { webSrv.send("timeAnnouncement=", s_f_timeAnnouncement ? "1" : "0"); return; }
    CMD_EQUALS("set_timeAnnouncement") { if (param == "true"  || param == "1") s_f_timeAnnouncement = true;
                                         if (param == "false" || param == "0") s_f_timeAnnouncement = false;
                                         updateSettings(); modernUI.refreshSettings();
                                         printfln(s_tag.webserver, "Timespeech, hourly time announcement is " ANSI_ESC_YELLOW "{}", s_f_timeAnnouncement ? "on" : "off");
                                         return; }

    CMD_EQUALS("get_timeSpeechLang")   { webSrv.send("get_timeSpeechLang=", s_timeSpeechLang); printfln(s_tag.webserver, "Timespeech language is " ANSI_ESC_YELLOW "{}", s_timeSpeechLang); return; }
    CMD_EQUALS("set_timeSpeechLang")   { if (param.strlen() > 2) { MWR_LOG_ERROR("set_timeSpeechLang too long {}", param); return; }
                                         s_timeSpeechLang = param; updateSettings();
                                         printfln(s_tag.webserver, "Timespeech, set language " ANSI_ESC_YELLOW "{}", param); return; }

    CMD_EQUALS("DLNA_getServer")       { webSrv.send("DLNA_Names=", dlna.stringifyServer()); s_currDLNAsrvNr = -1; return; }
    CMD_EQUALS("DLNA_GetFolder")       { webSrv.sendStatus(306); return; }
    CMD_EQUALS("DLNA_getRoot")         { s_currDLNAsrvNr = param.to_uint32(); dlna.browseServer(s_currDLNAsrvNr, "0"); return; }
    CMD_EQUALS("DLNA_playFile")        { stopSong(); modernUI.setMediaMode(true); connecttohost(param);
                                         modernUI.showExternalMedia(arg.valid() && arg.strlen() ? arg.c_get() : "DLNA Track", param.c_get(), true); return; }
    CMD_EQUALS("DLNA_getContent")      { s_dlnaHistory[s_dlnaLevel].objId = param; s_totalNumberReturned = 0;
                                         dlna.browseServer(s_currDLNAsrvNr, s_dlnaHistory[s_dlnaLevel].objId); return; }

    CMD_EQUALS("SD/")                  { param = scaleImage(param); if (!SD_MMC.exists(param.c_get())) param = scaleImage("/common/unknown.png");
                                         if (!webSrv.streamfile(SD_MMC, param)) printfln(s_tag.webserver, "The file could not be transferred " ANSI_ESC_RED "\"{}\"", param);
                                         return; }
    CMD_EQUALS("SD_Download")          { webSrv.streamfile(SD_MMC, param); printfln(s_tag.webserver, "Load from SD  " ANSI_ESC_YELLOW "\"{}\"", param); return; }
    CMD_EQUALS("SD_GetFolder")         { webSrv.reply(s_SD_content.stringifyDirContent(param), webSrv.JS); printfln(s_tag.webserver, "GetFolder " ANSI_ESC_YELLOW "\"{}\"", param); return; }
    CMD_EQUALS("SD_newFolder")         { bool ok = SD_newFolder(param);
                                         printfln(s_tag.webserver, "NewFolder " ANSI_ESC_YELLOW "\"{}\" -> {}", param, ok ? "OK" : "FAIL");
                                         if (ok) webSrv.reply("OK", webSrv.TEXT); else webSrv.sendStatus(400);
                                         return; }
    CMD_EQUALS("SD_playFile")          { stopSong(); webSrv.reply("SD_playFile=" + param, webSrv.TEXT); printfln(s_tag.webserver, "Play " ANSI_ESC_YELLOW "\"{}\"", param); SD_playFile(param); return; }
    CMD_EQUALS("SD_playAllFiles")      { stopSong(); webSrv.send("SD_playFolder=", param); printfln(s_tag.webserver, "Play Folder" ANSI_ESC_YELLOW "\"{}\"", param);
                                         if (playlist.create_playlist_from_SD_folder(param)) { s_f_playlistEnabled = true; s_subState_player = 1; }
                                         return; }
    CMD_EQUALS("SD_rename")            { int32_t ampIdx = arg.index_of("&", 0);
                                         ps_ptr<char> _arg = (ampIdx >= 0) ? arg.substr(0, ampIdx) : arg;
                                         printfln(s_tag.webserver, "Rename " ANSI_ESC_YELLOW "old \"{}\" new \"{}\"", param, _arg);
                                         if (SD_rename(param, _arg)) webSrv.reply("refresh", webSrv.TEXT); else webSrv.sendStatus(400);
                                         return; }

    CMD_EQUALS("set_IRcmd")            { int32_t command = param.to_int32(16), btnNr = arg.to_int32(10);
                                         printfln(s_tag.webserver, "set_IR_cmd: " ANSI_ESC_YELLOW "IR command " ANSI_ESC_CYAN "0x{:02X}, " ANSI_ESC_YELLOW "IR Button Number " ANSI_ESC_CYAN "{:02}", command, btnNr);
                                         ir.set_irButtons(btnNr, command); s_settings.irbuttons[btnNr].val = command; return; }
    CMD_EQUALS("set_IRaddr")           { printfln(s_tag.webserver, "set_IR_addr: " ANSI_ESC_CYAN "{}", param);
                                         int32_t address = param.to_int32(16); ir.set_irAddress(address); s_settings.irbuttons[42].val = address; return; }

    CMD_EQUALS("get_sleepMode")        { ps_ptr<char> sm; sm.assignf("{}", s_sleepMode); webSrv.send("sleepMode=", sm); return; }
    CMD_EQUALS("set_sleepMode")        { s_sleepMode = param.to_uint32(); updateSettings();
                                         if (s_sleepMode == 0) printfln(s_tag.webserver, "SleepMode: " ANSI_ESC_YELLOW "Display off");
                                         if (s_sleepMode == 1) printfln(s_tag.webserver, "SleepMode: " ANSI_ESC_YELLOW "Show the time");
                                         if (s_sleepMode == 2) printfln(s_tag.webserver, "SleepMode: " ANSI_ESC_YELLOW "Weather Clock");
                                         return; }

    CMD_EQUALS("get_screensaver")      { webSrv.send("screensaver=", s_screensaver_min); return; }
    CMD_EQUALS("set_screensaver")      { uint8_t v = param.to_uint32();
                                         if (v == 0 || v == 1 || v == 3 || v == 5 || v == 10 || v == 15 || v == 30) {
                                             s_screensaver_min = v; s_lastActivityMs = millis(); updateSettings(); webSrv.send("screensaver=", s_screensaver_min);
                                         }
                                         printfln(s_tag.webserver, "Screensaver timeout: " ANSI_ESC_YELLOW "{} min", s_screensaver_min); return; }

    CMD_EQUALS("get_saverOpacity")     { webSrv.send("saverOpacity=", s_saver_opacity); return; }
    CMD_EQUALS("set_saverOpacity")     { s_saver_opacity = std::clamp<uint8_t>(param.to_uint32(), 20, 100);
                                         cls_weather.setSaverOpacity(s_saver_opacity);
                                         if (s_f_screensaverActive || (s_f_sleeping && s_sleepMode == 2)) applySaverBrightness();
                                         updateSettings(); webSrv.send("saverOpacity=", s_saver_opacity);
                                         printfln(s_tag.webserver, "Screensaver opacity: " ANSI_ESC_YELLOW "{}%", s_saver_opacity); return; }

    CMD_EQUALS("KCX_BT_connected")     { if (!bt_emitter.get_power_state()) { webSrv.send("KCX_BT_connected=", "-1"); }
                                         else { webSrv.send("KCX_BT_connected=", bt_emitter.isConnected() ? "1" : "0"); }
                                         return; }
    CMD_EQUALS("KCX_BT_clearItems")    { bt_emitter.deleteVMlinks(); return; }
    CMD_EQUALS("KCX_BT_addName")       { bt_emitter.addLinkName(param); return; }
    CMD_EQUALS("KCX_BT_addAddr")       { bt_emitter.addLinkAddr(param); return; }
    CMD_EQUALS("KCX_BT_mem")           { bt_emitter.getVMlinks(); return; }
    CMD_EQUALS("KCX_BT_scanned")       { webSrv.send("KCX_BT_SCANNED=", bt_emitter.stringifyScannedItems()); return; }
    CMD_EQUALS("KCX_BT_getMode")       { webSrv.send("KCX_BT_MODE=", bt_emitter.getMode()); return; }
    CMD_EQUALS("KCX_BT_changeMode")    { s_bt_emitter.mode = s_bt_emitter.mode.equals("RX") ? "TX" : "RX"; updateSettings(); return; }
    CMD_EQUALS("KCX_BT_pause")         { bt_emitter.pauseResume(); return; }
    CMD_EQUALS("KCX_BT_downvolume")    { bt_emitter.downvolume(); return; }
    CMD_EQUALS("KCX_BT_upvolume")      { bt_emitter.upvolume(); return; }
    CMD_EQUALS("KCX_BT_getPower")      { webSrv.send("KCX_BT_power=", bt_emitter.get_power_state() ? "1" : "0"); return; }
    CMD_EQUALS("KCX_BT_power")         { s_bt_emitter.enabled = !s_bt_emitter.enabled; updateSettings(); return; }

    CMD_EQUALS("set_bt_power")         { s_f_bt_power = (param == "true"); audio.settings.BT_SOURCE = s_f_bt_power; updateSettings(); return; }
    CMD_EQUALS("get_bt_power")         { webSrv.send("BT_power=", s_f_bt_power ? "1" : "0"); return; }
    CMD_EQUALS("set_BTname")           { s_BTName = param; audio.settings.BT_DEV_NANE = s_BTName; updateSettings(); printfln(s_tag.webserver, "BT dev name is: " ANSI_ESC_CYAN "'{}'", s_BTName); return; }
    CMD_EQUALS("get_BTname")           { webSrv.send("BTname=", s_BTName); return; }

    CMD_EQUALS("hardcopy")             { printfln(s_tag.webserver, "Webpage: " ANSI_ESC_YELLOW "create a display hardcopy"); make_hardcopy_on_sd(); webSrv.send("hardcopy=", "/hardcopy.bmp"); return; }
    CMD_EQUALS("sync_stations")        { bool started = startSyncWithAudioPause("Web UI"); webSrv.send("syncStatus=", started ? "Sync started..." : rbSync.getStatus()); return; }
    CMD_EQUALS("get_stationFile")      { webSrv.send("stationFile=", s_stationFile); return; }

    CMD_EQUALS("get_stationGroups")    { if (staMgnt.getGroupCount() == 0) staMgnt.scanStationGroups();
                                         auto appendEsc = [](ps_ptr<char>& dst, const char* s) {
                                             if (!s) return;
                                             while (*s) {
                                                 char c = *s++;
                                                 if (c == '"' || c == '\\') dst.append("\\");
                                                 if ((unsigned char)c >= 0x20) { char b[2] = {c, '\0'}; dst.append(b); }
                                             }
                                         };
                                         ps_ptr<char> j; j.assign("[");
                                         uint16_t cnt = staMgnt.getGroupCount();
                                         for (uint16_t i = 0; i < cnt; i++) {
                                             if (i > 0) j.append(",");
                                             ps_ptr<char> gn = staMgnt.getGroupName(i); const char* gnDisp = (gn.valid() && strcasecmp(gn.c_get(), "AIR") == 0) ? "AKASHVANI" : (gn.valid() ? gn.c_get() : ""); j.append("[\""); appendEsc(j, gnDisp);
                                             j.append("\",\""); appendEsc(j, staMgnt.getGroupFilePath(i).c_get());
                                             j.appendf("\",{}]", staMgnt.getGroupStationCount(i));
                                         }
                                         j.append("]");
                                         webSrv.send("stationGroups=", j); return; }

    CMD_EQUALS("set_group_station")    { if (param.starts_with("/") && !param.equals(s_stationFile)) {
                                             if (staMgnt.loadStationFile(param)) s_stationFile = staMgnt.getActiveFilePath();
                                         }
                                         uint16_t staNr = arg.to_uint32();
                                         if (staNr >= 1) { setStationByNumber(staNr); updateSettings(); }
                                         return; }

    CMD_EQUALS("search_stations")      { std::vector<WorldSearchHit> hits;
                                         searchWorldwideStations(param.c_get(), hits, 50);
                                         auto appendEsc = [](ps_ptr<char>& dst, const char* s) {
                                             if (!s) return;
                                             while (*s) {
                                                 char c = *s++;
                                                 if (c == '"' || c == '\\') dst.append("\\");
                                                 if ((unsigned char)c >= 0x20) { char b[2] = {c, '\0'}; dst.append(b); }
                                             }
                                         };
                                         ps_ptr<char> j; j.assign("[");
                                         for (size_t i = 0; i < hits.size(); i++) {
                                             if (i > 0) j.append(",");
                                             j.append("[\""); appendEsc(j, hits[i].groupName.c_str());
                                             j.append("\",\""); appendEsc(j, hits[i].filePath.c_str());
                                             j.appendf("\",{},\"", hits[i].staNr); appendEsc(j, hits[i].stationName.c_str());
                                             j.append("\",\""); appendEsc(j, hits[i].cc.c_str()); j.append("\"]");
                                         }
                                         j.append("]");
                                         webSrv.send("searchResults=", j);
                                         printfln(s_tag.webserver, "Worldwide search '{}': {} matches", param, hits.size()); return; }

    CMD_EQUALS("get_syncStatus")       { webSrv.send("syncStatus=", rbSync.getStatus());
                                         webSrv.send("syncInfo=", rbSync.getSyncInfoJson()); return; }
    CMD_EQUALS("sync_now")             { bool started = startSyncWithAudioPause("Browser URL");
                                         webSrv.reply(started ? "Radio Browser sync started! Watch the Terminal tab or Serial Monitor." : rbSync.getStatus(), webSrv.TEXT); return; }

    #undef CMD_EQUALS
    printfln(s_tag.webserver, ANSI_ESC_RED "unknown HTMLcommand(onCommand): {}, param: {}, arg: {}", cmd, param, arg);
    webSrv.sendStatus(400);
}

void WEBSRV_onRequest(ps_ptr<char> cmd, ps_ptr<char> param, ps_ptr<char> arg, ps_ptr<char> contentType, uint32_t contentLength) {
    (void)arg;
    MWR_LOG_WARN("cmd: {}, param: {}, ct: {}, cl: {}", cmd, param, contentType, contentLength);
    if (cmd == "SD_Upload") {
        savefile(param, contentLength, contentType);
        if (param == "/stations.json" || param.starts_with("/Stations/")) {
            staMgnt.scanStationGroups();
            staMgnt.loadStationFile(s_stationFile, true);
            s_f_stationsChanged = true;
        }
        return;
    }
    if (cmd == "upload_player2sd") { savefile(param, contentLength, contentType); return; }
    if (cmd == "upload_text_file") { savefile(param, contentLength, contentType); return; }
    if (cmd == "uploadfile")       { saveImage(param, contentLength); return; }
    printfln(s_tag.webserver, ANSI_ESC_RED "unknown HTMLcommand(onRequest): {}, param={}", cmd, param);
    webSrv.sendStatus(400);
}

void WEBSRV_onDelete(ps_ptr<char> cmd, ps_ptr<char> param, ps_ptr<char> arg) {
    (void)arg;
    if (cmd.starts_with("SD")) {
        webSrv.sendStatus(SD_delete(param) ? 200 : 400);
        printfln(s_tag.webserver, "Delete " ANSI_ESC_ORANGE "\"{}\"", param);
        return;
    }
    printfln(s_tag.webserver, ANSI_ESC_RED "unknown HTMLcommand(onDelete): {}, param={}", cmd, param);
    webSrv.sendStatus(400);
}
// clang-format on

void on_dlna_client(const DLNA_Client::msg_s& msg) {
    if (msg.e == DLNA_Client::evt_content) {
        if (!msg.items) return;
        for (size_t i = 0; i < msg.items->size(); i++) {
            const auto& item = msg.items->at(i);
            if (item.isAudio) {
                if (item.duration.equals("?") != 0) {
                    if (item.itemSize) printfln(s_tag.dlna_server, "title " ANSI_ESC_YELLOW "{}" ANSI_ESC_RESET ", itemSize " ANSI_ESC_CYAN "{}", item.title, item.itemSize);
                    else               printfln(s_tag.dlna_server, "title " ANSI_ESC_YELLOW "{}", item.title);
                } else {
                    printfln(s_tag.dlna_server, "title " ANSI_ESC_YELLOW "{}" ANSI_ESC_RESET ", duration {}", item.title, item.duration);
                }
            } else if (item.childCount >= 0) {
                printfln(s_tag.dlna_server, "title " ANSI_ESC_YELLOW "{}" ANSI_ESC_RESET ", childCount " ANSI_ESC_CYAN "{}", item.title, item.childCount);
            } else {
                printfln(s_tag.dlna_server, "title " ANSI_ESC_YELLOW "{}", item.title);
            }
        }
        if (msg.totalMatches >= 0) printfln(s_tag.dlna_server, "returned " ANSI_ESC_CYAN "{}" ANSI_ESC_RESET " from " ANSI_ESC_CYAN "{}", msg.numberReturned, msg.totalMatches);
        s_dlnaMaxItems = msg.totalMatches;
        s_totalNumberReturned += msg.numberReturned;
        if (msg.numberReturned == 50 && !s_f_dlnaMakePlaylistOTF) {
            if (s_totalNumberReturned < msg.totalMatches && s_totalNumberReturned < 500) s_f_dlnaBrowseServer = true;
        }
        s_f_dlnaWaitForResponse = false;
        webSrv.send("dlnaContent=", dlna.stringifyContent());
        if (s_totalNumberReturned == msg.totalMatches || s_totalNumberReturned == 500 || s_f_dlnaMakePlaylistOTF) {
            s_totalNumberReturned = 0;
            s_f_dlna_browseReady  = true;
        }
        if (modernUI.isActive()) modernUI.onDlnaContentUpdated();
    }
    if (msg.e == DLNA_Client::evt_server) {
        for (size_t i = 0; i < msg.server->size(); i++) {
            const auto& server = msg.server->at(i);
            printfln(s_tag.dlna_server, "[{}] " ANSI_ESC_ORANGE "{}:{} " ANSI_ESC_YELLOW " {}", i, server.ip, server.port, server.friendlyName);
        }
        s_dlnaMaXServers = msg.server->size();
        printfln(s_tag.dlna_server, ANSI_ESC_CYAN "{}" ANSI_ESC_RESET " media server found", msg.server->size());
        if (modernUI.isActive()) modernUI.onDlnaServersUpdated();
    }
}

void on_meteo(const METEO::msg_s& msg) {
    cls_weather.update_meteo_data(msg.hourly, msg.daily);
    if (modernUI.isActive()) modernUI.onMeteoUpdated();
    printfln(s_tag.meteo_info, ANSI_ESC_GREEN "Meteo data updated");
}

void on_kcx_bt_emitter(const KCX_BT_Emitter::msg_s& msg) {
    if (msg.e == KCX_BT_Emitter::evt_info) { printfln(s_tag.bt_emitter, "Info: " ANSI_ESC_GREEN "{}", msg.arg); }
    if (msg.e == KCX_BT_Emitter::evt_found) {
        s_bt_emitter.found = true;
        printfln(s_tag.bt_emitter, "Info: " ANSI_ESC_YELLOW "KCX_BT_Emitter found");
        bt_emitter.userCommand("AT+GMR?");
        bt_emitter.userCommand("AT+PAUSE?");
        bt_emitter.userCommand("AT+NAME+BT-WebRadio");
        bt_emitter.setVolume(s_bt_emitter.volume);
    }
    if (msg.e == KCX_BT_Emitter::evt_connect) {
        s_bt_emitter.connect = true;
        webSrv.send("KCX_BT_MODE=", s_bt_emitter.mode.equals("TX") ? "TX" : "RX");
        webSrv.send("KCX_BT_connected=", "1");
        printfln(s_tag.bt_emitter, "Info: " ANSI_ESC_YELLOW "connected");
    }
    if (msg.e == KCX_BT_Emitter::evt_disconnect) {
        s_bt_emitter.connect = false;
        webSrv.send("KCX_BT_connected=", "0");
        printfln(s_tag.bt_emitter, "Info: " ANSI_ESC_YELLOW "disconnected");
    }
    if (msg.e == KCX_BT_Emitter::evt_reset) {
        s_bt_emitter.connect = false;
        printfln(s_tag.bt_emitter, "Info: " ANSI_ESC_YELLOW "reset");
    }
    if (msg.e == KCX_BT_Emitter::evt_power_on) {
        webSrv.send("KCX_BT_power=", "1");
        webSrv.send("KCX_BT_connected=", "0");
        printfln(s_tag.bt_emitter, "Info: " ANSI_ESC_YELLOW "power on");
        bt_emitter.userCommand("AT+BT_MODE?");
    }
    if (msg.e == KCX_BT_Emitter::evt_power_off) {
        webSrv.send("KCX_BT_power=", "0");
        webSrv.send("KCX_BT_connected=", "-1");
        printfln(s_tag.bt_emitter, "Info: " ANSI_ESC_YELLOW "power off");
    }
    if (msg.e == KCX_BT_Emitter::evt_scan) {
        s_bt_emitter.connect = false;
        printfln(s_tag.bt_emitter, "Info: " ANSI_ESC_YELLOW "scan...");
    }
    if (msg.e == KCX_BT_Emitter::evt_volume) {
        s_bt_emitter.volume = msg.val;
        printfln(s_tag.bt_emitter, "Volume: " ANSI_ESC_CYAN "{}", msg.val);
    }
    if (msg.e == KCX_BT_Emitter::evt_version) {
        s_bt_emitter.version = msg.arg;
        printfln(s_tag.bt_emitter, "Version: " ANSI_ESC_CYAN "{}", msg.arg);
    }
    if (msg.e == KCX_BT_Emitter::evt_mode) {
        webSrv.send("KCX_BT_MODE=", msg.arg);
        s_bt_emitter.mode = msg.arg;
        printfln(s_tag.bt_emitter, "RX_TX_mode: " ANSI_ESC_YELLOW "{}", msg.arg);
    }
    if (msg.e == KCX_BT_Emitter::evt_pause) { s_bt_emitter.play = false; printfln(s_tag.bt_emitter, "Info: " ANSI_ESC_YELLOW "pause"); }
    if (msg.e == KCX_BT_Emitter::evt_play)  { s_bt_emitter.play = true;  printfln(s_tag.bt_emitter, "Info: " ANSI_ESC_YELLOW "play"); }
    if (modernUI.isActive()) modernUI.onBluetoothUpdated();
}

void on_websrv(const WebSrv::msg_s& msg) {
    if (msg.e == WebSrv::evt_info) {
        if (msg.arg.starts_with("WebSocket")) return;
        if (msg.arg.starts_with("ping")) return;
        if (msg.arg.starts_with("to_listen")) return;
        if (msg.arg.starts_with("Command client")) return;
        if (msg.arg.starts_with("test=")) return;
        if (msg.arg.starts_with("get_")) return;
        if (msg.arg.starts_with("set_")) return;
        if (msg.arg.starts_with("SD")) return;
        if (msg.arg.starts_with("Length")) return;
        printfln(s_tag.webserver, ANSI_ESC_GREEN "{} ", msg.arg);
    }
    if (msg.e == WebSrv::evt_error)   { printfln(s_tag.webserver, ANSI_ESC_RED "{}", msg.arg); }
    if (msg.e == WebSrv::evt_warn)    { printfln(s_tag.webserver, ANSI_ESC_YELLOW "{}", msg.arg); }
    if (msg.e == WebSrv::evt_command) { WEBSRV_onCommand(msg.cmd, msg.param, msg.arg); }
    if (msg.e == WebSrv::evt_request) { WEBSRV_onRequest(msg.cmd, msg.param, msg.arg, msg.ct, msg.cl); }
    if (msg.e == WebSrv::evt_delete)  { WEBSRV_onDelete(msg.cmd, msg.param, msg.arg); }
}

void kcx_bt_memItems(const char* jsonItems)  { webSrv.send("KCX_BT_MEM=", jsonItems); }
void kcx_bt_scanItems(const char* jsonItems) { webSrv.send("KCX_BT_SCANNED=", jsonItems); }

// —————————————————————————————————————————————————————————————————————————————
// 📌📌📌  T O U C H  (100% Native Radio UI)  📌📌📌
// —————————————————————————————————————————————————————————————————————————————

void tp_pressed(uint16_t x, uint16_t y) {
    s_lastActivityMs = millis();
    if (millis() < s_wakeGuardUntil) return;
    if (s_f_displayOff) {
        s_f_dispOffPressDown = true;
        return;
    }
    if (isOtaModalActive()) {
        handleOtaModalTouch((int16_t)x, (int16_t)y);
        s_wakeGuardUntil = millis() + 250;
        return;
    }
    if (s_deadPopActive) {
        if (handleDeadStationTouch((int16_t)x, (int16_t)y)) {
            s_wakeGuardUntil   = millis() + 400;
        }
        return;
    }
    if (s_f_syncPopupActive) {
        handleSyncPopupTouch((int16_t)x, (int16_t)y);
        s_wakeGuardUntil   = millis() + 400;
        return;
    }
    if (s_f_sleeping || s_f_screensaverActive) {
        s_f_wakeOnTouch = true;
        return;
    }
    if (modernUI.isActive()) modernUI.onPress(x, y);
}

void tp_long_pressed(uint16_t x, uint16_t y) {
    (void)x;
    (void)y;
}

void tp_moved(uint16_t x, uint16_t y) {
    if (s_f_displayOff || s_otaPopActive || s_deadPopActive || s_f_syncPopupActive) return;
    if (modernUI.isActive()) modernUI.onMove(x, y);
}

void tp_released(uint16_t x, uint16_t y) {
    s_lastActivityMs = millis();
    if (millis() < s_wakeGuardUntil) return;
    if (s_otaPopActive || s_deadPopActive || s_f_syncPopupActive) return;

    if (s_f_displayOff) {
        if (s_f_dispOffPressDown || (x > 0 && y > 0)) {
            s_f_dispOffPressDown = false;
            uint32_t nowMs = millis();
            if (s_dispOffFirstTapMs > 0 && (nowMs - s_dispOffFirstTapMs) >= 60UL && (nowMs - s_dispOffFirstTapMs) <= 650UL) {
                s_dispOffFirstTapMs = 0;
                wakeFromDisplayOff();
            } else {
                s_dispOffFirstTapMs = nowMs;
            }
        }
        return;
    }

    if (s_f_screensaverActive && (s_f_wakeOnTouch || (x > 0 && y > 0))) {
        s_f_wakeOnTouch       = false;
        s_f_screensaverActive = false;
        s_wakeGuardUntil      = millis() + 400;
        cls_weather.hide();
        cls_weather.setScreensaverMode(false);
        setTFTbrightness(s_brightness);
        modernUI.resumeFromSaver();
        modernUI.flushPendingSyncCompleteModal();
        syncAudioMeterTaskState();
        return;
    }

    if (s_f_sleeping && (s_f_wakeOnTouch || (x > 0 && y > 0))) {
        s_f_wakeOnTouch = false;
        wake_up(RADIO, 0);
        return;
    }
    if (modernUI.isActive()) modernUI.onRelease(x, y);
}

void tp_long_released(uint16_t x, uint16_t y) {
    (void)x;
    (void)y;
}
// ==================== END OF PART 8 OF 8 ====================