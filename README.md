# WebRadio OS (ESP32-P4) - Precompiled Binaries

Precompiled firmware binaries for ESP32-P4 hardware.

## Available Binaries

- firmware/esp32p4/firmware.factory.bin (full flash image)
- firmware/esp32p4/firmware.bin (app / OTA image, 0x50000)
- firmware/esp32p4_es/firmware.factory.bin (ES full flash image)
- firmware/esp32p4_es/firmware.bin (ES app / OTA image, 0x50000)

## Flashing via esptool

    esptool -p COM8 -b 921600 write_flash 0x0 <factory.bin>
