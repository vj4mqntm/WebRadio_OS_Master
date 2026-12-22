#pragma once
#include "Arduino.h"
#undef I2S_DOUT
#include "../lib/tftLib/tft_structures.h"

//———————————— Predifined Displays —————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————

#define ESP32_P4_WIFI6_TOUCH_LCD_43    // Waveshare          DSI display  800x480, 4.3",           ST7701,             GT911,   ESP32p4_es N32R32

//———————————— COMMONS ——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————
#define I2S_COMM_FMT         0        // (0) MAX98357A PCM5102A CS4344, (1) LSBJ (Least Significant Bit Justified format) PT8211
#define SDMMC_FREQUENCY      40000000 // 80000000 or 40000000 Hz
#define FTP_USERNAME         "esp32"  // user name in FTP Client
#define FTP_PASSWORD         "esp32"  // pw in FTP Client
#define CONN_TIMEOUT         2500     // unencrypted connection timeout in ms (http://...)
#define CONN_TIMEOUT_SSL     6000     // encrypted connection timeout in ms (https://...)
#define WIFI_TX_POWER        20       // 2 ... 21 (dBm) Adjust the WiFi transmission power to optimise power consumption or increase range, default: 10
#define LIST_TIMER           10        // After this time (seconds), the display returns from the list view

// ——————————— END OF COMMONS———————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————

// —————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————
// 📌📌📌  DSI-DISPLAY [800x480] ESP32-P4 WAVESHARE 4.3"   📌📌📌
// —————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————
#if (CONFIG_IDF_TARGET_ESP32P4 == 1)
    #ifdef ESP32_P4_WIFI6_TOUCH_LCD_43
        #define TFT_CONTROLLER      10 // (10)ST7701[480x800]
        #define TFT_ROTATION         1 // (0) none, (1) 90°CW, (2) 180°CW, (3) 270°CW
        #define TP_CONTROLLER        7 // (7)GT911
        #define TP_ROTATION          0 // (0) none, (1) 90°CW, (2) 180°CW, (3) 270°CW
        #define TP_H_MIRROR          0 // (0) default, (1) mirror left <-> right
        #define TP_V_MIRROR          0 // (0) default, (1) mirror up <-> down
        #define DISPLAY_INVERSION    0 // (0) off (1) on
        #define BRIGHTNESS_INVERSION 1 // (0) off (1) on, bg-led
        #define BRIGHTNESS_MIN       10 // you can’t see anything underneath
        #define AMP_EN_INVERSION     0 // (0) HIGH - amp is enabled, (1) LOW - amp is enabled

    const Timing DSI_TIMING = {.h_res = 480, .v_res = 800, .pixel_clock_mhz = 30, .hsync_pulse_width = 12, .hsync_back_porch = 42, .hsync_front_porch = 42, .vsync_pulse_width = 8, .vsync_back_porch = 2, .vsync_front_porch = 60, .lane_bit_rate_mbps = 500};

        #define TP_IRQ              -1

        #define SD_MMC_D0           39
        #define SD_MMC_D1           40
        #define SD_MMC_D2           41
        #define SD_MMC_D3           42
        #define SD_MMC_CLK          43
        #define SD_MMC_CMD          44

        // I2S ext. DAC
    //    #define I2S_DOUT             2
    //    #define I2S_BCLK             3
    //    #define I2S_LRC              4
    //    #define I2S_MCLK            -1

    //  I2S onboard DAC ES8311
        #define I2S_DOUT              9 // ES8311 DSDIN
        #define I2S_BCLK             12 // ES8311 SCLK
        #define I2S_LRC              10 // ES8311 LRCK
        #define I2S_MCLK             13 // ES8311 MCLK
       // #define I2S_DIN              11 // ES8311 DOUT (microphone input)

        #define IR_PIN               5 // IR Receiver (if available)
        #define BT_EMITTER_RX       28
        #define BT_EMITTER_TX       29
        #define BT_EMITTER_LINK     30
        #define BT_EMITTER_MODE     31
        #define BT_EMITTER_CONNECT  34

        #define LCD_RESET           27 //27 // 33  // 27 for Waveshare ESP32 P4 4.3
        #define TFT_BL              26 // 26// 32 //  26 for Waveshare ESP32 P4 4.3
        #define AMP_ENABLED         53 // control pin for extenal amplifier

        #define I2C_SDA              7 // I2C dala line for capacitive touchpad
        #define I2C_SCL              8 // I2C clock line for capacitive touchpad

        // Optional Future Upgrade: Rotary Encoder (set to free 40-pin header GPIOs when connected, -1 = disabled)
        #define ROTARY_ENC_A        -1
        #define ROTARY_ENC_B        -1
        #define ROTARY_ENC_BTN      -1

    #endif   // CONFIG_IDF_TARGET_ESP32 P4 4.3
#endif

// —————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————
//          END OF CONFIG_IDF_TARGET_ESP32 P4 4.3 Display
// —————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————
