#pragma once

// Guition JC4827W543: 4.3" 480x272 IPS TFT, ESP32-S3-WROOM-1-N4R8 (4 MB flash,
// 8 MB octal PSRAM). NV3041A over QSPI, GT911 capacitive touch, NS4168 I2S amp.
// Pins from the vendor's demo code. The "C" suffix is the capacitive version;
// the resistive "R" (XPT2046) shares the panel but its touch isn't supported.

#define BOARD_NAME           "Guition JC4827W543"

// ---- Display geometry (natively landscape) ----
#define LCD_WIDTH            480
#define LCD_HEIGHT           272

// ---- QSPI display pins (NV3041A) ----
#define LCD_CS               45
#define LCD_SCLK             47
#define LCD_SDIO0            21
#define LCD_SDIO1            48
#define LCD_SDIO2            40
#define LCD_SDIO3            39
#define LCD_BL               1     // backlight, LEDC PWM, active high
// The panel's reset line isn't on a GPIO: the driver resets in software.

// ---- I2C bus (touch only) ----
#define IIC_SDA              8
#define IIC_SCL              4

// ---- Touch: GT911 ----
#define TP_INT               3
#define TP_RST               38
#define GT911_ADDR_PRIMARY   0x5D
#define GT911_ADDR_ALT       0x14

// ---- Speaker: NS4168 I2S amplifier, no codec, no enable line ----
#define SND_I2S_BCLK         42
#define SND_I2S_WS           2
#define SND_I2S_DOUT         41
#define SND_SAMPLE_RATE      22050
#define SND_VOLUME           100   // % of the ding's level (no codec volume)

// ---- Buttons ----
// BOOT is the only readable key, so it takes the PWR role.
#define BTN_PWR_GPIO         0
