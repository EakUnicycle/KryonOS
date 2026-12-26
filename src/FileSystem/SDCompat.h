#ifndef KRYONOS_SD_COMPAT_H
#define KRYONOS_SD_COMPAT_H

// Central SD mapping for every storage call site.
//
// Most boards use a SPI microSD card and talk to the global "SD" object from <SD.h>.
// The ES3C28P has no SPI card slot: its card is wired to the SDMMC host (4-bit on
// CLK=38, CMD=40, D0..D3=39/41/48/47), so the only usable object is SD_MMC.
//
// For that board <SD.h> is still included first (so SDClass stays declared and any
// later "#include <SD.h>" is a harmless no-op), then the token "SD" is remapped to
// SD_MMC. Existing code such as SD.open(), SD.exists() or &SD therefore reaches the
// mounted SDMMC card without per-call changes. Other boards are untouched.
#if defined(BOARD_ES3C28P)

#include <SD.h>
#include <SD_MMC.h>

#undef SD
#define SD SD_MMC

#else

#include <SD.h>

#endif

#endif // KRYONOS_SD_COMPAT_H
