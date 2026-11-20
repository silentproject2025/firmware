# Accretion Phone — pinout

Source: ren_phone (`firmware/phone/display_conf.h`, `hw_conf.h`, `docs/hardware.md`, ST7796 variant).
MCU: ESP32-S3 N16R8 (16 MB flash, 8 MB OPI PSRAM).

| Block | Signal → GPIO |
|---|---|
| Display ST7796 480×320 | SCLK 12 · MOSI 11 · MISO 13 · DC 2 · CS 10 · RST 14 · BL 21 |
| Touch FT6236 (I2C 0x38) | SDA 6 · SCL 7 (RST/INT not wired) |
| microSD (SDMMC 1-bit) | CLK 39 · CMD 38 · D0 40 |
| Microphone INMP441 (I2S) | SCK 47 · WS 46 · SD 45 |
| MPU6050 + INA219 (second I2C bus) | SDA 5 · SCL 4 |
| ESP32-CAM link (UART) | S3 TX 41 → CAM RX 13 · S3 RX 42 ← CAM TX 14 |
| Other | Vibration motor 18 · Neopixel 48 |

Not wired / not enabled: IR, sub-GHz RF, NFC, speaker (ren_phone outputs audio over Bluetooth via the CAM coprocessor).
Avoided: GPIO 26–32 (flash), 33–37 (octal PSRAM), 19/20 (USB).

Build: `pio run -e accretion-phone`
