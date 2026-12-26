# Guition JC4827W543 — `guition_jc4827w543`

Hardware notes for this board. Shared firmware rules are in `firmware/CLAUDE.md`.

4.3" 480×272 landscape IPS TFT (NV3041A over QSPI), GT911 touch,
ESP32-S3-WROOM-1-N4R8. Preset `guition_jc4827w543`.

- **4 MB flash**: single app slot, so firmware updates go over USB only.
  PSRAM is octal (8 MB), as `qio_opi` expects.
- The panel has no reset GPIO and no brightness command: the driver resets in
  software and the backlight is PWM on GPIO 1.
- Touch (SDA 8, SCL 4, INT 3, RST 38): `board_init()` holds INT low through the
  reset to select 0x5D. Only the capacitive "C" version is supported; the "R"
  has an XPT2046 on the SD card's SPI pins.
- BOOT (GPIO 0) is the only readable key and has the PWR role: brightness,
  hold to pair.
- NS4168 speaker amp on I2S (BCLK 42, WS 2, DOUT 41), always on, speaker
  optional. The battery connector can't be measured; `is_vbus_in()` is true.
- Native USB (GPIO 19/20) is the console and flashing port.
