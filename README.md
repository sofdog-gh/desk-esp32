# Desk E-Paper Status Display

ESP32-S3 firmware for a Waveshare 2.9 inch black/white e-paper display. The first version shows:

```text
TAKEN
Sofia
```

The status source is isolated in `src/status_source.cpp` so it can later be replaced with a Wi-Fi fetch from Google Sheets, Apps Script, or another small JSON endpoint.

## Hardware

- ESP32-S3-N16R8 DevKitC-style board
- Waveshare 2.9 inch black/white SPI e-paper module, 296x128
- Jumper wires

## Wire the Display

1. Keep the ESP32-S3 unplugged while wiring.
2. Connect display power first: `VCC -> 3V3` and `GND -> GND`.
3. Connect the signal wires:

| Display pin | ESP32-S3 pin |
| --- | --- |
| VCC | 3V3 |
| GND | GND |
| DIN / MOSI | GPIO11 / IO11 / 11 |
| CLK / SCK | GPIO12 / IO12 / 12 |
| CS | GPIO10 / IO10 / 10 |
| DC | GPIO7 / IO7 / 7 |
| RST | GPIO8 / IO8 / 8 |
| BUSY | GPIO9 / IO9 / 9 |

Notes:

- `GPIO11`, `IO11`, and `11` mean the same pin. Match the number printed on your board.
- The wires can be on either side of the ESP32 board. The side does not matter; the pin label does.
- One `GND -> GND` wire is enough.
- Do not connect the display to `5V`, `VIN`, or `VBUS`.

## Build and Upload

From this repository:

1. Build once. The board does not need to be connected for this step.

```sh
PLATFORMIO_CORE_DIR=.platformio .venv/bin/platformio run
```

2. Connect the ESP32-S3 to your laptop with USB. USB powers both the ESP32 and the display while testing.

3. Upload the firmware:

```sh
PLATFORMIO_CORE_DIR=.platformio .venv/bin/platformio run -t upload
```

4. If upload fails, put the board in bootloader mode and retry:

```text
Hold BOOT -> tap RESET -> release BOOT -> run the upload command again
```

5. Open the serial monitor:

```sh
PLATFORMIO_CORE_DIR=.platformio .venv/bin/platformio device monitor
```

Expected logs include `Desk e-paper status display starting.`, `Desk status: taken by Sofia`, and `Display updated.`

6. Confirm the display refreshes and shows:

```text
TAKEN
Sofia
```

`PLATFORMIO_CORE_DIR=.platformio` keeps PlatformIO's downloaded packages inside this repo. The directory is ignored by Git.

## Change the Displayed Status

Edit `src/status_source.cpp`:

```cpp
return DeskStatus{Availability::Taken, "Sofia"};
```

For a free desk:

```cpp
return DeskStatus{Availability::Free, ""};
```

Rebuild and upload after changing it.

## Future Remote Updates

The next step should replace only `loadDeskStatus()` in `src/status_source.cpp`.

A good first remote source is Google Sheets plus Apps Script returning:

```json
{"available": false, "booked_by": "Sofia"}
```

The firmware can then add Wi-Fi, fetch that JSON periodically, and keep the existing display rendering unchanged.

## Test Plan

1. Build without the board connected:

   ```sh
   PLATFORMIO_CORE_DIR=.platformio .venv/bin/platformio run
   ```

2. Connect the display using the wiring table above. Double-check `3V3`, `GND`, and the numbered signal pins.

3. Upload:

   ```sh
   PLATFORMIO_CORE_DIR=.platformio .venv/bin/platformio run -t upload
   ```

4. If upload fails, hold the board's `BOOT` button, tap `RESET`, release `BOOT`, and run the upload command again.

5. Open serial monitor:

   ```sh
   PLATFORMIO_CORE_DIR=.platformio .venv/bin/platformio device monitor
   ```

6. Confirm the screen refreshes and shows `TAKEN` / `Sofia`.

7. Confirm refresh skipping: leave the monitor open for at least 60 seconds and check that it logs `Status unchanged; display refresh skipped.`

8. Test the alternate display path: change `src/status_source.cpp` to `Availability::Free`, rebuild, upload, and confirm the screen shows `FREE` / `Desk available`.

9. If the display stays blank, verify BUSY/DC/RST/CS wiring first. If text is corrupted or the panel never finishes refreshing, check that the module is the black/white SPI version and try changing the driver class in `src/main.cpp` from `GxEPD2_290_T94_V2` to the matching 2.9 inch class for your panel revision.

## Refresh the Display

After changing the code, rebuild and upload. Uploading restarts the ESP32 and redraws the display:

```sh
PLATFORMIO_CORE_DIR=.platformio .venv/bin/platformio run -t upload
```

To force a redraw without changing code, press the ESP32-S3 `RESET` button.

The e-paper image stays visible after unplugging USB, but the ESP32 needs power to update it. Keep it connected to USB or a USB power adapter when you want it to refresh. In the future remote-update version, the firmware will check the source every 60 seconds and refresh only when the status changes.
