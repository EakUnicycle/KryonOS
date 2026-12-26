#if defined(BOARD_ES3C28P)

#include "../Board.h"
#include "BoardConfig.h"
#include <SD_MMC.h>
#include "Touch/TouchDriver.h"

// Globally accessible TFT_eSPI driver instance
TFT_eSPI tft = TFT_eSPI();

// --- Board Input Capabilities ---
bool hasTouch(void) { return true; }
bool hasKeyboard(void) { return false; }
bool hasBattery(void) { return true; }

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
    // ES3C28P uses a single-wire addressable RGB LED on IO42.
    (void)red;
    (void)green;
    (void)blue;
    (void)true_color;
}

// --- Hardware Lifecycle ---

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
    pinMode(1, OUTPUT);
    digitalWrite(1, HIGH);

    // Battery ADC input (IO9)
    pinMode(9, INPUT);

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

    Serial.println("[Board ES3C28P] Initializing microSD (SDIO)...");
    if (!SD_MMC.setPins(38, 40, 39, 41, 48, 47)) {
        Serial.println("[Board ES3C28P] Failed to assign SDIO pins.");
        return nullptr;
    }

    if (!SD_MMC.begin("/sd", false)) {
        Serial.println("[Board ES3C28P] Failed to mount microSD. Check FAT32 format.");
        return nullptr;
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

// --- Keyboard Dummies & Battery ADC (IO9) ---

BoardKey getKeyInput(void) { return BOARD_KEY_NONE; }
void updateModifiers(BoardKey) {}
void clearModifiers(void) {}
char keyToChar(BoardKey) { return '\0'; }
bool isShiftActive(void) { return false; }
bool isFnActive(void) { return false; }

float getBatteryVoltage(void) {
    uint32_t mv = analogReadMilliVolts(9);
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
