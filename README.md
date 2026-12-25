# WebRadio OS v6.5 — Waveshare ESP32-P4-WIFI6-Touch-LCD-4.3

A standalone, native Radio UI touch Internet Radio, SD/DLNA Media Player, Moving Weather Clock, and Audio Hub engineered for the **[Waveshare ESP32-P4-WIFI6-Touch-LCD-4.3](https://docs.waveshare.com/ESP32-P4-WIFI6-Touch-LCD-4.3)** (4.3" 800×480 MIPI-DSI Capacitive Touch Display, ESP32-P4 Dual-Core + ESP32-C6 Wi-Fi 6 Co-Processor).

* **Current Release:** `v6.5` (Build Date: `12 Dec 2026`)
* **Supported Silicon Revisions:**
  * **ESP32-P4 Rev 3.x** (e.g., `v3.2`, 400 MHz CPU) — PlatformIO environment `esp32p4` (`firmware_p4_rev3.bin`)
  * **ESP32-P4 Rev 1.3** (Engineering Sample `< v3.0`, 360 MHz CPU) — PlatformIO environment `esp32p4_es` (`firmware_p4_rev1.bin`)
* **Framework Stack:** Arduino `4.0.0` + ESP-IDF `6.1.1` (`pioarduino/platform-espressif32 @ 61.04.00`) + `ESP32-audioI2S @ 4.0.1j`

---

## 1. Hardware Platform & Architecture

### Core Specifications
* **SoC:** Espressif `ESP32-P4` dual-core RISC-V processor (Rev 3.2 @ 400 MHz / Rev 1.3 @ 360 MHz)
* **Memory:** 32 MB Octal PSRAM (XIP enabled, ~28.8 MB usable heap/ring-buffer pool) + 32 MB Quad SPI Flash (`80 MHz`, `DIO` mode)
* **Flash Partition Layout (`WebRadioOS32MB.csv`):**
  * `otadata` (`0x00E000`, `8 KB`) — Dual-slot OTA boot selector
  * `nvs` (`0x010000`, `256 KB`) — Wi-Fi slots (`wifiStr0`–`wifiStr5`) and custom OTA URL (`otaUrl`)
  * `app0` (`0x050000`, `6 MB`) — Primary OTA application partition
  * `app1` (`0x650000`, `6 MB`) — Secondary OTA application partition
  * `ffat` (`0xC50000`, `19.6 MB`) & `coredump` (`0x1FF0000`, `64 KB`)
* **Wireless Co-Processor:** Onboard **ESP32-C6-MINI-1** connected via 4-bit SDIO (`ESP-Hosted`), supporting **Wi-Fi 6** (`WIFI_PS_NONE` low-latency mode) and **Co-Processor OTA updates** (`c6ota`)
* **Display:** 4.3" IPS MIPI-DSI `ST7701` (`480×800` native, rotated 90° CW to **800×480** landscape, double-buffered with offscreen framebuffer `FB2` compositing)
* **Capacitive Touch:** `GT911` touch controller over I2C (`0x5D` / `0x14` auto-probe with I2C bus recovery)
* **Onboard Audio Output:** `ES8311` Mono Audio Codec (`0x18`) + `NS4150B` Class-D Speaker Amplifier (`GPIO53`), calibrated at boot (`32-bit` Philips I2S, Delta-Sigma dither ON, DRC OFF, soft ramp + DAC EQ bypass, `+2.0 dB` headroom on Rev 3.x / `0.0 dB` unity on Rev 1.3)
* **Onboard Audio Input:** `ES7210` Dual-Microphone Audio ADC (`0x40`) with onboard dual-mic array
* **Storage:** MicroSD card slot operating in 4-bit **SD_MMC** mode at `40 MHz` (FAT32)

### Onboard GPIO Pinout (`src/settings.h`)

| Subsystem | Signal | GPIO | Notes |
| :--- | :--- | :---: | :--- |
| **Display & Backlight** | `LCD_RESET` / `TFT_BL` | `27` / `26` | LEDC PWM backlight (`BRIGHTNESS_INVERSION=1`, floor `20..255`, instant off before reset) |
| **I2C Bus (Shared)** | `I2C_SDA` / `I2C_SCL` | `7` / `8` | `GT911` (`0x5D`/`0x14`), `ES8311` (`0x18`), `ES7210` (`0x40`), optional `BH1750` (`0x23`/`0x5C`), optional `PCM5122` (`0x4C`) |
| **MicroSD (SD_MMC 4-bit)** | `D0`–`D3` / `CLK` / `CMD` | `39`–`42` / `43` / `44` | `40 MHz` 4-bit SDIO; displays vector diagnostic card if unmounted |
| **Onboard I2S (`ES8311`)** | `DOUT` / `BCLK` / `LRC` / `MCLK` | `9` / `12` / `10` / `13` | `AMP_ENABLED = GPIO53` (active HIGH); `I2S_DIN = GPIO11` (mic) |
| **ESP32-C6 Wi-Fi 6 SDIO** | `D0`–`D3` / `CLK` / `CMD` / `RST` | `14`–`17` / `18` / `19` / `54` | Managed by `ESP-Hosted` |

### Supported Optional Expansion Hardware

| Peripheral | Interface / Pins | Behavior |
| :--- | :--- | :--- |
| **External Stereo I2S DAC** (`PCM5122`, `PCM5102A`, `MAX98357A`, `UDA1334A`, `PT8211`) | I2S + I2C (`0x4C` for `PCM5122`) | Auto-detects `PCM5122` on I2C `0x4C` and syncs sample rate dynamically (`setSampleRate`). |
| **Bluetooth Audio Module** (`KCX_BT_EMITTER`) | UART (`RX=28`, `TX=29`, `LINK=30`, `MODE=31`, `CONNECT=34`) | Auto-detected at boot; supports `TX` (emitter) / `RX` (receiver) switching, pairing, volume, and play/pause from Touchscreen & Web UI. |
| **Ambient Light Sensor** (`BH1750`) | Shared I2C (`0x23` or `0x5C`) | Auto-detected at boot (`ONE_TIME_H_RESOLUTION_MODE`); dynamically scales TFT backlight brightness. |
| **IR Receiver & NEC Remote** (`TSOP4838` / `HS0038A2D`) | `IR_PIN = GPIO5` | 38 kHz NEC protocol; direct numeric station entry + 32 remappable keys stored in `/ir_buttons.json`. |

---

## 2. Native Radio UI Touchscreen System (`modern_ui.hpp` & `graphical.hpp`)

WebRadio OS v6.5 uses a **100% Native Radio UI 3D OLED-Black Graphics Engine** (legacy widget registry removed) with offscreen `FB2` double-buffered text/gradient rendering for zero-flicker updates:

### Persistent Chrome
* **Top Status Bar:** Live `HH:MM` clock, formatted date, tappable Open-Meteo temperature + city badge (opens Weather Forecast), live source pill (`LIVE` / `MEDIA` / `PAUSED` / `RADIO`), Bluetooth status badge (opens Bluetooth Hub), and color-coded Wi-Fi signal/SSID indicator (opens Wi-Fi Connection Info modal).
* **Bottom 6-Button Vector Dock:** Instant one-tap switching between **Home**, **Stations / Media Browser**, **Worldwide / Media Search**, **Source Toggle (Radio ↔ SD Media)**, **Mute Toggle**, and **Settings Hub**.

### All 15 Native Touchscreen Pages
1. **Boot Splash (`showBootSplash`):** Retro radio vector emblem with a smooth FreeRTOS-animated spinning orange/gold ring and 15%–100% initialization progress bar.
2. **Home / Now Playing (`PAGE_HOME`):**
   * Station title (`43 px` gold) + smooth offscreen-composited marquee ticker (`34 px` cyan) for long track metadata.
   * Broadcast tech bar showing active codec (`MP3`, `AAC`, `FLAC`, `OPUS`, `WAV`), bitrate (`kbps`), sample rate (`kHz`), channel mode (`STEREO` / `MONO`), **HD badge** (active for `≥ 250 kbps` or lossless `FLAC`/`WAV`), and live buffer fill (`BUF %`) or media track elapsed/total timer.
   * **Borderless `144×144` Station Logo:** Automatically crops and bilinear-scales square/rectangular PNG/JPG logos in `FB2` to `144×144`, with fallback to `/common/unknown_station.*` or a native vector **WEB RADIO ONLINE** globe emblem.
   * **Action Block:** One-tap **REC** (live WAV recording to `/Media/Recordings/` with live `MM:SS` timer) and **FAV** (star toggle saved to `/favourites.json`).
   * **Real-Time Audio Meters:** `15-band` FFT Spectrum Analyzer (`32 Hz`–`16 kHz`) + `2-band` Stereo VU Meter (`L`/`R` with peak hold), strictly isolated by mutex and popup guards so bars never bleed through active modals.
   * **Transport & Volume Bar:** Touch-draggable volume slider with `-` / `+` step buttons, numeric readout, and `Prev` / ringed `Play-Pause` / `Next` controls.
3. **Stations, Countries & Favourites (`PAGE_STATIONS`):**
   * Four tabs: **AKASHVANI** (`/Stations/AIR.json` pinned #1), **INDIA** (`/Stations/INDIA.json`), **COUNTRIES** (`230+` country lists with station counts and drill-down), and **FAVOURITES** (`/favourites.json` cross-country saved favourites with one-tap `X` delete).
   * Automatically snaps to the active station's page on open and marks the currently playing station with an animated broadcast tower icon.
4. **SD Card Media Browser (`PAGE_MEDIAS`):** Locked safely to `/Media` (and 1 subfolder level) with alphabetical `[DIR]` and audio file listing (`.mp3`, `.aac`, `.m4a`, `.wav`, `.flac`, `.opus`, `.ogg`), auto-advancing tracks on EOF.
5. **DLNA / UPnP LAN Browser (`PAGE_DLNA`):** Discovers local UPnP media servers on the LAN, navigates nested folder breadcrumbs, streams tracks over HTTP, and caches browsed tracks for instant search.
6. **Worldwide & Media Search (`PAGE_SEARCH`):**
   * Full-width on-screen QWERTY keyboard with `SPACE`, `<- DEL`, `CLEAR`, and `GO >`.
   * Searches across all `230+` country station JSON files in Radio mode, or across `/Media`, indexed DLNA tracks, and DLNA servers when in Media mode.
7. **Settings Hub (`PAGE_SETTINGS`):** 2×4 3D icon grid (**Wi-Fi**, **Audio & EQ**, **Display**, **Bluetooth**, **Media / DLNA**, **Alarm & Sleep**, **Weather**, **System & Sync**) plus **STANDBY** button.
8. **Audio & 3-Band EQ (`PAGE_EQ`):** Touch sliders for **BASS** (`-12..+12 dB`), **MID** (`-12..+12 dB`), **TREBLE** (`-12..+12 dB`), and **BALANCE** (`L -16..R +16`), with one-tap **USER** preset memory and **FLAT** reset.
9. **Display, Meters & Voice (`PAGE_DISPLAY`):** Backlight brightness slider (`20..255`) plus toggles for **VU Meter (2-Band)**, **Spectrum (15-Band)**, **Hourly Time Speak**, and **SD Audio Recorder**.
10. **Alarm & Sleep Timer (`PAGE_ALARM_SLEEP`):** Per-weekday (`Su`–`Sa`) alarm scheduler with `H+`/`H-`/`M+`/`M-` controls and `OFF` / `15` / `30` / `45` / `60` / `90 min` sleep timer presets.
11. **Weather & Screensaver (`PAGE_WEATHER_SAVER`):** Celsius/Fahrenheit toggle, idle timeout selector (`Off`, `1m`, `3m`, `5m`, `10m`, `30m`), saver brightness opacity slider (`20%–100%`), **Screensaver Now**, and **Display Off** (double-tap screen to wake while audio continues).
12. **Moving OLED Weather Clock Screensaver (`WeatherClock` in `graphical.hpp`):** Burn-in-safe drifting `HH:MM` 7-segment vector clock with blinking colons, dimmed weather icon, temperature, wind speed, city, date, sunrise/sunset, and scrolling Now-Playing/Sync footer.
13. **Full Weather Forecast (`PAGE_WEATHER_FULL`):** Current conditions, 24-hour temperature curve + hourly precipitation probability bar chart, wind gusts, barometric pressure, daily rainfall, and manual **REFRESH**.
14. **Wi-Fi Scanner & 3-Mode Password Keyboard (`PAGE_WIFI_SETUP`):** Live AP scanner merging up to 5 NVS saved slots (`wifiStr1`–`wifiStr5`), **FORGET** credential button, and 3-mode (`abc` / `ABC` / `#+=`) password keyboard with reboot prompt.
15. **Bluetooth Audio Hub (`PAGE_BLUETOOTH`), System & Station Sync (`PAGE_SYSTEM`), and Alarm Ringing (`PAGE_RINGING`):** Full hardware info (`Chip Rev`, `Heap`, `PSRAM`, `IP`, `MAC`, `SD free/total`), **OTA Update** button, **Information** modal (auto-closes silently after 10s), **Radio Browser Sync** status card with animated cloud arrows, **Soft Restart** (2-step confirm), and **Factory Reset**.

---

## 3. Dual-Core Audio Engine, Auto-Healing & RadioBrowser Sync

### Audio Pipeline (`main.cpp`)
* **Core 0 Audio Task (`AUDIOTASK_CORE=0`):** Runs `ESP32-audioI2S` with a `640 KB` (`655,349` bytes) PSRAM input buffer, quadratic volume taper (`-42.0 * (1 - t)^2 dB`), and multi-pass loop draining so high-bitrate streams (`320 kbps` AAC/MP3) never starve during UI redraws.
* **Smart Stream & HLS Resolver (`resolveStreamUrl`):**
  * Automatically upgrades eligible port-80 HTTP streams to HTTPS (with automatic HTTP fallback if TLS fails), follows up to 6 HTTP `301`/`302`/`303`/`307`/`308` redirects, and parses `.m3u8` master playlists to select audio-only variants over video-muxed streams.
* **3-Tier Akashvani / All India Radio (AIR) Self-Healing:**
  * When an AIR/CloudFront/WavesPB URL expires (`HTTP 403/404/410`) or fails codec syncword checks, WebRadio OS automatically resolves a fresh token via:
    1. **Tier 1:** `radio.wavespb.com/live/` redirect re-resolution
    2. **Tier 1.5:** Fuzzy token lookup against local `/Stations/AIR.json`
    3. **Tier 2:** Live `radio-browser.info` mirror search (`findAirCandidateUrls`)
    4. **Tier 3:** Persists the healed URL directly back into `/Stations/AIR.json`
* **Dead Station Recovery (`checkDeadStationPopup`):** Detects stalled streams (`> 8 s` no audio), rebuffer stalls (`> 12 s`), or repeated disconnects, displays a diagnostic modal, and automatically advances to the next station after 10 seconds (or opens the station list on **OK**).
* **SD WAV Recorder (`wavWriterTask`):** Captures decoded PCM audio into PSRAM ring buffers (`rec_buffer` / `writeBuffer`) and writes standard WAV files to `/Media/Recordings/` on Core 0.

### Worldwide RadioBrowser Sync (`radiobrowser.hpp`)
* Queries `de1`, `de2`, `fi1`, and `all.api.radio-browser.info` mirrors with chunked HTTP/TLS streaming into PSRAM (`8 KB` object parser) so `67,000+` stations across `230+` countries sync without heap fragmentation.
* Syncs official **Akashvani** stations into `/Stations/AIR.json`, deduplicates AIR entries out of `/Stations/INDIA.json`, and merges 13 Indian regional language feeds (`Hindi`, `Telugu`, `Tamil`, `Kannada`, `Malayalam`, `Marathi`, `Sanskrit`, `Punjabi`, `Bengali`, `Gujarati`, `Odia`, `Urdu`, `Regional`) into `/Stations/INDIA.json`.
* Fetches missing station favicons on demand via `wsrv.nl` (`144×144` cover crop) with direct favicon fallback.

---

## 4. Dual-Revision GitHub OTA Update System (`main.cpp`)

WebRadio OS v6.5 includes a self-verifying Over-The-Air update engine (`githubOtaCheckTask` + `githubOtaTask`) that pulls precompiled binaries directly from GitHub Releases (`vj4mqntm/WebRadio_OS_Master`):

* **Automatic Latest-Release Version Check:** Queries `https://api.github.com/repos/vj4mqntm/WebRadio_OS_Master/releases/latest`, compares `"tag_name"` against the running `s_version`, and displays a centered **WebRadio OS Update Status** modal:
  * **Up to Date:** Displays `"Your WebRadio OS is already up to date"`, `"No Updates Available"`, and `"Your device is Current version : 6.5"` — dismisses on **OK** or automatically after 10 seconds with no countdown text.
  * **Update Available:** Shows the remote release tag and version details with **Update Now** and **Cancel** buttons.
* **Cross-Revision Wrong-Board Protection:** Inspects both the configured URL and resolved redirect URL against the compiled silicon target (`CONFIG_ESP32P4_REV_MIN_FULL >= 300`):
  * Blocks `firmware_p4_rev1.bin` / `_es` images on **Rev 3.x** hardware.
  * Blocks `firmware_p4_rev3.bin` images on **Rev 1.3** hardware.
  * Displays `"OTA Update Failed"` with the board mismatch reason without stopping audio or touching flash.
* **Pre-Resolved Redirects & Clean Restart:** Resolves GitHub's `302` redirect to `release-assets.githubusercontent.com` before invoking `httpUpdate.update()` (with 3 retry attempts and live `0%–100%` progress bar), then prompts **Restart** and turns off the TFT backlight before `ESP.restart()` to eliminate blue DSI flash on reboot.
* **Popup Isolation:** Mutual-exclusion flags (`s_otaPopActive`, `s_f_syncPopupActive`, `s_deadPopActive`) prevent spectrum/VU meters, scrolling clock colons, or nightly auto-sync reminders from overlapping active modals.

---

## 5. Web Interface, WebSocket API & Serial Commands

### Web UI (`http://<device-ip>/` or `http://WebRadio.local/`)
* **HTTP Port `80` + WebSocket Port `81`:** Full browser control panel (`index_html` / `index_js`) with country selector, worldwide station search, EQ sliders, volume/mute, SD file manager & upload, DLNA browser, IR key learner, alarm/sleep/weather settings, display screenshot capture (`hardcopy` → `/hardcopy.bmp`), and live serial terminal log stream.
* **FTP Server (Port `21`):** Direct SD card file management (`FTP_USERNAME` / `FTP_PASSWORD` in `src/settings.h`).

### Key WebSocket / HTTP Commands (`WEBSRV_onCommand`)
* **OTA Control:**
  * `ota_github` / `ota_github=<url>` — Trigger GitHub release check & OTA modal
  * `get_ota_url` / `set_ota_url=<url>` — Read or save custom OTA release URL in NVS (`Pref/otaUrl`)
* **Playback & Stations:** `prev_station`, `next_station`, `set_station=<nr>`, `stationURL=<url>`, `set_group_station=<file>&<nr>`, `search_stations=<query>`, `pause_resume`, `stopfile`
* **Audio & EQ:** `upvolume`, `downvolume`, `set_volumeSteps=<n>`, `set_mute`, `LowPass=<val>`, `BandPass=<val>`, `HighPass=<val>`, `Balance=<val>`
* **Sync & System:** `sync_stations`, `sync_now`, `get_syncStatus`, `hardcopy`, `set_screensaver=<min>`, `set_saverOpacity=<pct>`, `forget_wifi=<ssid>`

### Serial Monitor Commands (`115200` baud)
* `popup` — Trigger the **Worldwide Station Auto-Sync** modal immediately for UI verification
* `c6ota` — Check and run ESP32-C6 co-processor OTA update via `ESP-Hosted`
* `sync` — Start a manual RadioBrowser worldwide sync
* `ss=<0|1|3|5|10|15|30>` — Set screensaver idle timeout in minutes
* `op=<20..100>` — Set screensaver brightness opacity percentage

---

## 6. Build, Flash & Release Workflow (PlatformIO)

### Build Both ESP32-P4 Revisions
```powershell
Set-Location X:\WebRadio_OS_Master
pio run -e esp32p4 -e esp32p4_es
