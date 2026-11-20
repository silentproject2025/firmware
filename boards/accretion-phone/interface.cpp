/*
 * Accretion Phone
 * Board interface implementation for Bruce firmware
 *
 * Hardware (pin source: ren_phone, ST7796 variant):
 *   - ESP32-S3 N16R8 (16 MB flash, 8 MB OPI PSRAM)
 *   - ST7796 480x320 TFT on SPI (see the .ini for the pins)
 *   - FT6236 capacitive touch on I2C (SDA 6 / SCL 7, 0x38, polled, no RST/INT)
 *   - microSD over SDMMC 1-bit (CLK 39 / CMD 38 / D0 40)
 *   - INMP441 I2S microphone (SCK 47 / WS 46 / SD 45)
 *   - MPU6050 + INA219 on a second I2C bus (SDA 5 / SCL 4)
 *   - UART link to the ESP32-CAM coprocessor (S3 TX 41 / RX 42)
 *   - Neopixel on GPIO 48, vibration motor on GPIO 18
 * No physical buttons: navigation is touch only.
 */

#include "core/bus_HAL.h"
#include "core/powerSave.h"
#include "core/utils.h"
#include "hal/bright/bright.h"
#include "hal/device.h"
#include "hal/inputs/touch.h"
#include <Wire.h>
#include <globals.h>
#include <interface.h>

// Touch (FT6236)
#define AP_TOUCH_SDA 6
#define AP_TOUCH_SCL 7
#define AP_TOUCH_ADDR 0x38

// microSD (SDMMC, 1-bit)
#define AP_SD_CLK 39
#define AP_SD_CMD 38
#define AP_SD_D0 40

// INMP441 microphone
#define AP_MIC_SCK 47
#define AP_MIC_WS 46
#define AP_MIC_SD 45

// MPU6050 + INA219 (second bus)
#define AP_SENS_SDA 5
#define AP_SENS_SCL 4

// ESP32-CAM coprocessor link
#define AP_CAM_TX 41 // S3 TX -> CAM RX
#define AP_CAM_RX 42 // S3 RX <- CAM TX

#define AP_VIB_PIN 18

// Raw touch reads in the panel's native 320x480 portrait frame (same panel + chip family as
// boards/waveshare-c5-35). If a rotation comes out mirrored/swapped on the real unit, adjust
// the arrays below (ren_phone has the equivalent knobs RP_TOUCH_SWAP_XY/FLIP_X/FLIP_Y).
static DeviceTouch touchCfg() {
    DeviceTouch cfg;
    cfg.pin_sda = AP_TOUCH_SDA;
    cfg.pin_scl = AP_TOUCH_SCL;
    cfg.pin_rst = -1;
    cfg.pin_irq = -1;
    // rotation:        0      1      2      3
    const bool swapXY[4] = {false, true, false, true};
    const bool mirrorX[4] = {false, false, true, true};
    const bool mirrorY[4] = {false, true, true, false};
    for (int i = 0; i < 4; i++) {
        cfg.SwapXY[i] = swapXY[i];
        cfg.MirrorX[i] = mirrorX[i];
        cfg.MirrorY[i] = mirrorY[i];
    }
    return cfg;
}

/***************************************************************************************
** Function name: _setup_gpio()
** Description:   initial setup for the device
***************************************************************************************/
void _setup_gpio() {
    // microSD over SDMMC: no SPI pins
    bruceConfigPins.SDCARD_bus = {(gpio_num_t)-1, (gpio_num_t)-1, (gpio_num_t)-1, (gpio_num_t)-1};
    SD.setPins(AP_SD_CLK, AP_SD_CMD, AP_SD_D0);

    // INMP441: standard (Philips) I2S. clk, data, ws, type
    bruceConfigPins.mic_bus = {
        (gpio_num_t)AP_MIC_SCK, (gpio_num_t)AP_MIC_SD, (gpio_num_t)AP_MIC_WS, MIC_TYPE_I2S_PHILIPS
    };

    // sys_i2c = touch bus (Wire); i2c_bus = sensor bus (MPU6050/INA219) on its own pins
    bruceConfigPins.sys_i2c = {(gpio_num_t)AP_TOUCH_SDA, (gpio_num_t)AP_TOUCH_SCL}; // sda, scl
    bruceConfigPins.i2c_bus = {(gpio_num_t)AP_SENS_SDA, (gpio_num_t)AP_SENS_SCL};   // sda, scl

    // Link to the ESP32-CAM coprocessor
    bruceConfigPins.uart_bus = {(gpio_num_t)AP_CAM_RX, (gpio_num_t)AP_CAM_TX}; // rx, tx

    bruceConfigPins.rotation = 1;

    pinMode(AP_VIB_PIN, OUTPUT);
    digitalWrite(AP_VIB_PIN, LOW);

    setSysI2CBus(&Wire); // FT6236 lives on the default Wire object
    if (!hal_touch_init(touchCfg(), AP_TOUCH_ADDR)) Serial.println("Touch IC not Started");
}

/***************************************************************************************
** Function name: _post_setup_gpio()
** Description:   second stage gpio setup after TFT is initialized
***************************************************************************************/
void _post_setup_gpio() {
    // Backlight via PWM (must be after TFT init)
    hal_bright_attach(TFT_BL);
    hal_bright_set(TFT_BL, 100);
}

/*********************************************************************
** Function: _setBrightness
** set brightness value
**********************************************************************/
void _setBrightness(uint8_t brightval) { hal_bright_set(TFT_BL, brightval); }

/*********************************************************************
** Function: InputHandler
** Touch only: sets PrevPress/NextPress/SelPress/EscPress/AnyKeyPress through the HAL
**********************************************************************/
void InputHandler(void) {
    static unsigned long tm = 0;
    if (millis() - tm < 200 && !LongPress) return;

    BruceTouchPoint t;
    if (hal_touch_read(touchCfg(), t)) {
        tm = millis();
        hal_touch_apply(t);
    }
}

/*********************************************************************
** Function: powerOff
** Turns off the screen and goes to deep sleep (RST wakes the board)
**********************************************************************/
void powerOff() {
    _setBrightness(0);
    tft.writecommand(0x10); // SLPIN
    esp_deep_sleep_start();
}
