#pragma once
#include <furi.h>
typedef struct { int dummy; } GpioPin;
typedef struct { int dummy; } FuriHalSpiBusHandle;
extern const GpioPin gpio_display_rst_n, gpio_display_di;
extern FuriHalSpiBusHandle furi_hal_spi_bus_handle_display;
static inline void furi_hal_gpio_write(const GpioPin* p, bool v) { (void)p; (void)v; }
static inline bool furi_hal_spi_bus_tx(FuriHalSpiBusHandle* h, const uint8_t* b, size_t s, uint32_t t) { (void)h; (void)b; (void)s; (void)t; return true; }
static inline void furi_hal_spi_acquire(FuriHalSpiBusHandle* h) { (void)h; }
static inline void furi_hal_spi_release(FuriHalSpiBusHandle* h) { (void)h; }
typedef enum { FuriHalVersionDisplayUnknown, FuriHalVersionDisplayErc, FuriHalVersionDisplayMgg } FuriHalVersionDisplay;
static inline FuriHalVersionDisplay furi_hal_version_get_hw_display(void) { return FuriHalVersionDisplayErc; }
