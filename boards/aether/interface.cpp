#include "core/powerSave.h"
#include "hal/bright/bright.h"
#include "hal/device.h"
#include "hal/inputs/buttons.h"
#include <interface.h>

#define PIN_PREV 10
#define PIN_SELECT 9
#define PIN_NEXT 8

// 3 buttons: btn1 = Prev, btn2 = Next, btn3 = Sel (Prev+Next = Esc)
static DeviceButtons buttonsCfg() { return DeviceButtons{PIN_PREV, PIN_NEXT, PIN_SELECT}; }

void _setup_gpio() {
    bruceConfigPins.irTx = -1;
    bruceConfigPins.irRx = 6;
    bruceConfigPins.rotation = 1;

    // Park TFT chip-select high until the display is initialised
    pinMode(TFT_CS, OUTPUT);
    digitalWrite(TFT_CS, HIGH);

    hal_buttons_init(buttonsCfg(), 3);
}

void _post_setup_gpio() {
    hal_bright_attach(TFT_BL);
    hal_bright_set(TFT_BL, 100);
}

void _setBrightness(uint8_t brightval) { hal_bright_set(TFT_BL, brightval); }

void InputHandler(void) { hal_buttons_poll_3(buttonsCfg()); }

void powerOff() {}

void checkReboot() {}
