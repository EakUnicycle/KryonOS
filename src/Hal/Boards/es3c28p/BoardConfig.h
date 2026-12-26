#ifndef ES3C28P_BOARD_CONFIG_H
#define ES3C28P_BOARD_CONFIG_H

#include <Arduino.h>

// --- Display Resolution ---
#ifndef DISP_HOR_RES
#define DISP_HOR_RES 240
#endif

#ifndef DISP_VER_RES
#define DISP_VER_RES 320
#endif

// --- Backlight (Active HIGH on IO45) ---
#ifndef TFT_BL
#define TFT_BL 45
#endif

// --- Capacitive Touch FT6336G (I2C) ---
#ifndef TP_I2C_SDA
#define TP_I2C_SDA 16
#endif
#ifndef TP_I2C_SCL
#define TP_I2C_SCL 15
#endif
#ifndef TP_RST
#define TP_RST 18
#endif
#ifndef TP_INT
#define TP_INT 17
#endif
#ifndef TP_I2C_ADDR
#define TP_I2C_ADDR 0x38
#endif

// --- MicroSD (4-bit SDIO) ---
#define ES3C28P_SD_CLK 38
#define ES3C28P_SD_CMD 40
#define ES3C28P_SD_D0  39
#define ES3C28P_SD_D1  41
#define ES3C28P_SD_D2  48
#define ES3C28P_SD_D3  47

// --- Audio & Battery ---
#define ES3C28P_SPK_EN  1   // LOW = enable, HIGH = disable
#define ES3C28P_BAT_ADC 9

// --- Addressable RGB LED (WS2812B, single wire) ---
#define ES3C28P_RGB_LED 42

// --- Shared I2C bus (touch FT6336G and ES8311 codec use SDA=16 / SCL=15) ---
// Starts Wire on the touch pins at most once. Touch and audio both call this.
bool es3c28pEnsureI2CBus(void);

#endif // ES3C28P_BOARD_CONFIG_H
