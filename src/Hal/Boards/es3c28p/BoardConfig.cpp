#if defined(BOARD_ES3C28P)

#include "../Board.h"
#include "BoardConfig.h"
#include <SD_MMC.h>
#include <Wire.h>
class TouchDriver {
public:
    static void init(TFT_eSPI *tft);
    static bool getTouch(uint16_t *x, uint16_t *y, uint16_t threshold = 600);
    static bool getTouchRaw(uint16_t *x, uint16_t *y);
};


// Globally accessible TFT_eSPI driver instance
TFT_eSPI tft = TFT_eSPI();

// --- Board Capabilities ---
bool hasTouch(void) { return true; }
bool hasKeyboard(void) { return false; }
bool hasBattery(void) { return true; }
bool hasTrackball(void) { return false; }
bool hasSpeaker(void) { return true; }
bool hasGPS(void) { return false; }
const char* getBoardModelName(void) { return "ES3C28P"; }
void setGpsHardwareConfirmed(bool present) { (void)present; }

// --- Direct Touch Read Interface (delegated to TouchDriver FT6336G) ---

bool isTouched(void) {
    uint16_t x = 0, y = 0;
    return TouchDriver::getTouch(&x, &y);
}

bool getTouchRaw(uint16_t *x, uint16_t *y) {
    return TouchDriver::getTouchRaw(x, y);
}

bool getTouch(uint16_t *x, uint16_t *y) {
    return TouchDriver::getTouch(x, y);
}

void loadTouchCalibration(void) {
    // Capacitive FT6336G is factory calibrated.
}

// --- Hardware Controls ---

static uint8_t s_es3c28p_bl = 100;

void setBacklight(uint8_t brightness) {
#if defined(TFT_BL)
    analogWrite(TFT_BL, brightness);
#endif
}

void setBacklightLevel(uint8_t percent) {
    s_es3c28p_bl = constrain(percent, 0, 100);
    setBacklight((uint8_t)map(s_es3c28p_bl, 0, 100, 0, 255));
}

uint8_t getBacklightLevel(void) {
    return s_es3c28p_bl;
}

void setKeyboardBacklight(bool enable) { (void)enable; }
void setKeyboardBacklightLevel(uint8_t percent) { (void)percent; }
uint8_t getKeyboardBacklightLevel(void) { return 0; }

void setRGBLED(uint8_t red, uint8_t green, uint8_t blue, bool true_color) {
    // ES3C28P uses a single-wire addressable RGB LED (WS2812B) on IO42.
    // neopixelWrite() sends the GRB order and the reset pulse itself.
    (void)true_color;
    neopixelWrite(ES3C28P_RGB_LED, red, green, blue);
}

// --- Hardware Lifecycle ---

bool es3c28pEnsureI2CBus(void) {
    static bool s_busBegun = false;
    if (s_busBegun) return true;
    // Touch FT6336G (0x38) and the ES8311 codec (0x18) share this bus.
    s_busBegun = Wire.begin(TP_I2C_SDA, TP_I2C_SCL, 400000);
    if (s_busBegun) {
        Serial.printf("[Board ES3C28P] I2C bus ready on SDA=%d SCL=%d\n", TP_I2C_SDA, TP_I2C_SCL);
    } else {
        Serial.printf("[Board ES3C28P] I2C bus begin failed on SDA=%d SCL=%d\n", TP_I2C_SDA, TP_I2C_SCL);
    }
    return s_busBegun;
}

void initHardware(void) {
    Serial.println("[Board ES3C28P] Initializing Pins & Hardware...");

#if defined(TFT_CS)
    pinMode(TFT_CS, OUTPUT);
    digitalWrite(TFT_CS, HIGH);
#endif

#if defined(TFT_BL)
    pinMode(TFT_BL, OUTPUT);
    digitalWrite(TFT_BL, HIGH);
#endif

    // Disable speaker amplifier by default (IO1: LOW = enable, HIGH = disable)
    pinMode(ES3C28P_SPK_EN, OUTPUT);
    digitalWrite(ES3C28P_SPK_EN, HIGH);

    // Battery ADC input (IO9)
    pinMode(ES3C28P_BAT_ADC, INPUT);

    Serial.println("[Board ES3C28P] Hardware initialized.");
}

void initDisplay(void) {
    Serial.println("[Board ES3C28P] Initializing ILI9341V via TFT_eSPI...");
    tft.init();
    tft.setRotation(0);
    tft.fillScreen(TFT_BLACK);
}

void initTouch(void) {
    Serial.println("[Board ES3C28P] Initializing FT6336G capacitive touch...");
    TouchDriver::init(&tft);
    Serial.println("[Board ES3C28P] Touch FT6336G ready!");
}

// --- SD Card Management (4-bit SDIO: CLK=38, CMD=40, D0..D3=39,41,48,47) ---

fs::FS* initSD(void) {
    if (SD_MMC.cardType() != CARD_NONE) {
        return &SD_MMC;
    }

    Serial.println("[Board ES3C28P] Initializing microSD (SDIO 4-bit)...");
    bool pinsOk = SD_MMC.setPins(ES3C28P_SD_CLK, ES3C28P_SD_CMD,
                                 ES3C28P_SD_D0, ES3C28P_SD_D1,
                                 ES3C28P_SD_D2, ES3C28P_SD_D3);
    if (!pinsOk) {
        Serial.println("[Board ES3C28P] Failed to assign SDIO 4-bit pins.");
    }

    if (!pinsOk || !SD_MMC.begin("/sd", false)) {
        Serial.println("[Board ES3C28P] 4-bit mount failed. Retrying in 1-bit mode...");
        SD_MMC.end();
        if (!SD_MMC.setPins(ES3C28P_SD_CLK, ES3C28P_SD_CMD, ES3C28P_SD_D0)) {
            Serial.println("[Board ES3C28P] Failed to assign SDIO 1-bit pins. No microSD support.");
            return nullptr;
        }
        if (!SD_MMC.begin("/sd", true)) {
            Serial.println("[Board ES3C28P] 1-bit mount also failed. Check the card and FAT32 format.");
            return nullptr;
        }
        Serial.println("[Board ES3C28P] microSD mounted in 1-bit fallback mode.");
    }

    if (SD_MMC.cardType() == CARD_NONE) {
        Serial.println("[Board ES3C28P] No microSD card detected.");
        return nullptr;
    }

    Serial.printf("[Board ES3C28P] SD Mounted. Size: %llu MB\n", SD_MMC.cardSize() / (1024 * 1024));
    return &SD_MMC;
}

void deinitSD(void) {
    if (SD_MMC.cardType() != CARD_NONE) {
        SD_MMC.end();
        Serial.println("[Board ES3C28P] microSD unmounted.");
    }
}

uint64_t getSDTotalBytes(void) {
    if (SD_MMC.cardType() == CARD_NONE) return 0;
    uint64_t total = SD_MMC.totalBytes();
    if (total == 0) total = SD_MMC.cardSize();
    return total;
}

uint64_t getSDUsedBytes(void) {
    if (SD_MMC.cardType() == CARD_NONE) return 0;
    return SD_MMC.usedBytes();
}

bool isSDMounted(void) {
    return SD_MMC.cardType() != CARD_NONE;
}

// --- Keyboard & Trackball Dummies ---

BoardKey getKeyInput(void) { return BOARD_KEY_NONE; }
void updateModifiers(BoardKey) {}
void clearModifiers(void) {}
char keyToChar(BoardKey) { return '\0'; }
bool isShiftActive(void) { return false; }
bool isFnActive(void) { return false; }
void clearKeyboardBuffer(void) {}
bool hasKeyInput(void) { return false; }

TrackballState getTrackballState(void) {
    TrackballState s = {};
    return s;
}
void getTrackballDelta(int16_t* dx, int16_t* dy) {
    if (dx) *dx = 0;
    if (dy) *dy = 0;
}
bool isTrackballPressed(void) { return false; }
bool isTrackballClicked(void) { return false; }
void resetTrackball(void) {}
void getTrackballRawCounts(uint8_t* up, uint8_t* down, uint8_t* left, uint8_t* right) {
    if (up) *up = 0;
    if (down) *down = 0;
    if (left) *left = 0;
    if (right) *right = 0;
}

// --- Battery ADC (IO9) ---

float getBatteryVoltage(void) {
    uint32_t mv = analogReadMilliVolts(ES3C28P_BAT_ADC);
    return (mv * 2.0f) / 1000.0f; // Assumes 1:2 voltage divider
}

int getBatteryPercent(void) {
    float v = getBatteryVoltage();
    if (v <= 3.30f) return 0;
    if (v >= 4.20f) return 100;
    return (int)(((v - 3.30f) / (4.20f - 3.30f)) * 100.0f);
}

bool isChargerConnected(void) { return false; }
int getEstimatedChargeTimeMins(void) { return 0; }
int getEstimatedDischargeTimeMins(void) { return 0; }

#endif // BOARD_ES3C28P
