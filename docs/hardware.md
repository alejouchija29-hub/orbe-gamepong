# Hardware

Orbe runs on the **Waveshare ESP32-S3-Knob-Touch-LCD-1.8** (the version with a battery). Support for the
**Waveshare ESP32-P4-Knob-Touch-AMOLED-1.75** is starting: see [the end of this page](#esp32-p4-board-early-support).

- Wiki, demos and schematic: <https://www.waveshare.com/wiki/ESP32-S3-Knob-Touch-LCD-1.8>
- Where to buy it: the link on the [Orbe web page](https://orbe.fardel.es/en/) ("The board").

## What is on it

| Part | Detail |
|---|---|
| Main MCU | ESP32-S3R8: 16 MB flash, 8 MB octal PSRAM. The Orbe firmware runs here |
| Second MCU | ESP32-U4WDH with its own factory firmware. It reads the dial's SW1 switch; Orbe never touches it |
| Dial | Alps SSCM110100, two bidirectional switches (not a quadrature encoder). SW2 reaches the S3 on GPIO8 (+1) and GPIO7 (-1), active low; SW1 goes to the second MCU. No push button |
| Screen | 1.8" round, 360x360, ST77916 over QSPI |
| Touch | CST816D at I2C 0x15 (own driver) |
| Haptics | DRV2605L at I2C 0x5A, LRA motor (own driver). Shares the I2C bus with the touch controller |
| Also on the board | PCM5100A audio DAC and a 3.5 mm jack, microphone, microSD, battery connector with charger. Orbe does not use sound or the SD card |
| Radio | The S3's Bluetooth 5 LE (Orbe uses it as a second "cable" for the protocol, DEVICE › BLUETOOTH, off by default). The controller keeps ~35 KB of internal RAM for good and turning it on costs ~75 KB more, which only come back at the next start (turning it off just stops advertising and drops the link) |
| USB | One USB-C port, see below |
| Printer (optional) | A pocket thermal "cat printer" with 384 dots per line (8 per mm) and the AE30 service: AE01 for commands, AE02 for notifications. Tested with an X6h (X6h-197A) at medium energy; names starting with X6, GB0, GT0 or MX are accepted, but only the X6h has been tried. The board connects as a BLE central (DEVICE › PRINTER) |

All pins are in `firmware/orbe/src/hw/s3/placa_s3.h`, included through `hw/placa.h`, which picks the board. Before assuming one, check Waveshare's demos or schematic.

## Typical problems

- **The board does not show up, or shows up as a different port.** The single USB-C port connects to
  the ESP32-S3 in one orientation (`/dev/ttyACM0` on Linux, `/dev/cu.usbmodem...` on macOS, a
  "USB JTAG/serial" device on Windows) and to the *second* MCU in the other (`/dev/ttyUSB0`, a CH340
  device). If you do not see the first, flip the cable.
- **ORBE-XXXX does not show up when choosing the board over Bluetooth.** DEVICE › BLUETOOTH is off
  (or the board has no games), the board is asleep (it does not advertise: turn the dial), someone
  else is already connected to it, or it was refused a moment ago (it waits 10 s before advertising
  again). The computer must have Bluetooth LE and a browser with Web Bluetooth (Chrome, Edge or Opera
  on a desktop computer).
- **The printer is not found (NOT FOUND).** It must be on, charged and not connected to anything
  else (a phone app or a browser tab). Searching takes 5 s and keeps the one with the best signal;
  a remembered printer that does not answer is not forgotten: search again in DEVICE › PRINTER to
  replace it. With the live feed over Bluetooth the board does not print (LIVE OVER BLUETOOTH);
  if the web is linked over Bluetooth, printing drops it (WEB CONNECTED if it does not let go).
- **Charge-only cable.** Many USB-C cables carry power but no data. If the board powers on and the
  computer sees nothing, try another cable.
- **The board does not respond.** Hold BOOT, press and release RESET, release BOOT and connect again.
  This puts the chip in download mode.
- **A flash stopped halfway.** The board is not damaged: connect it and repeat the installation.
- **The browser says it is not compatible.** The installer and the editor's "Send to the board" use
  Web Serial: Chrome, Edge or Opera on a desktop computer, or Firefox 151 or later. Phones and
  Safari do not work.
- **Nobody else can have the port open.** Close the Arduino serial monitor or any other program
  using the port before installing, sending a game or reading games.
- **Linux permissions.** Add your user to the `dialout` group (`sudo usermod -aG dialout $USER`) and log
  in again.
- **The screen is off.** After 30 s without touching it dims and after 2 min it turns off (both
  times can be changed in Device). The first turn or tap only wakes it up.
- **No battery percentage, or it is odd with USB.** The percentage is read from the "5V" rail through
  a divider; with a computer connected it is not meaningful. Unplug the USB to see it.
- **The board sleeps with no USB.** It uses light sleep, and in that state it releases the USB: a
  computer will not see it until you turn the dial.

## ESP32-P4 board (early support)

The Waveshare ESP32-P4-Knob-Touch-AMOLED-1.75 runs the same firmware, built with the `p4` profile
(see [development.md](development.md)). Its pins are in `firmware/orbe/src/hw/p4/placa_p4.h`.

| Part | Detail |
|---|---|
| Main MCU | ESP32-P4 (revision v3), 400 MHz, 32 MB flash, 32 MB PSRAM |
| Dial | The same kind of double switch as the S3 board: GPIO20 (+1) and GPIO21 (-1), active low |
| Screen | 1.75" round AMOLED, 466x466, CO5300 over MIPI-DSI. Orbe scales its 360x360 interface to the full 466x466 (bilinear, on the CPU) and clips it to the circle the S3 glass shows; brightness is a command to the panel |
| Touch | CST9217 at I2C 0x5A (own driver) |
| Haptics | An ERM motor driven by a DRV8837 bridge on GPIO22 and GPIO23 (own driver) |
| Power | AXP2101 at I2C 0x34: Orbe reads the USB and battery voltages from it |
| USB | A CH343 USB-serial bridge to UART0 (`/dev/cu.usbmodem…` on macOS). Uploading needs no button |
| Not used yet | Bluetooth (an ESP8689 co-processor that the core's BLE does not drive), light sleep (the display stream starves while the PSRAM sleeps), the IMU, RTC, audio and microSD. With the screen off the CPU drops to 100 MHz; while USB power is in, the board never sleeps |

