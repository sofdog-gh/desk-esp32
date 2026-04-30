# Desk E-Paper Status Display

ESP32-S3 firmware for a Waveshare 2.9 inch black/white e-paper display. The first version shows:

```text
TAKEN
Sofia
```

The status source is isolated in `src/status_source.cpp`. By default it uses a local fallback, and it can be configured to fetch status from Google Sheets through a small Apps Script JSON endpoint.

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

1. Build once. The board does not need to be connected for this step. If you have not configured remote updates yet, the firmware uses the fallback status.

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

## Remote Status Setup

Remote updates use Google Sheets for editing and Apps Script as a small JSON endpoint for the ESP32. This setup is manual in the browser and does not require `gws`.

1. Create a new Google Sheet.

2. Rename the first tab to `Status`, then add this row structure:

| desk_id | available | booked_by |
| --- | --- | --- |
| desk-1 | FALSE | Sofia |

Use `TRUE` for a free desk. Use `FALSE` and a name for a taken desk.

3. Add a second tab named `Config`. Put `token` in cell `A1`. Leave `B1` empty for now.

4. In the Sheet, open `Extensions -> Apps Script`.

5. Replace the default script with the contents of `google/apps_script/Code.js`, then save.

6. Deploy it:

   - Click `Deploy -> New deployment`.
   - Choose type `Web app`.
   - Set `Execute as` to `Me`.
   - Set access to `Anyone`.
   - Click `Deploy`, approve permissions, then copy the web app URL. It should end in `/exec`.

7. Generate ignored local firmware config using the copied web app URL:

```sh
/usr/bin/python3 scripts/create_local_config.py --web-app-url "PASTE_WEB_APP_URL_HERE"
```

The script prints a token and writes `include/config.local.h`.

8. Paste the printed token into the Google Sheet `Config` tab cell `B1`.

9. Open `include/config.local.h` and fill in:

```cpp
#define DESK_WIFI_SSID "your-wifi-name"
#define DESK_WIFI_PASSWORD "your-wifi-password"
```

`include/config.local.h` is ignored by Git. It contains Wi-Fi details, the Apps Script URL, and the shared token. Do not commit it.
The firmware verifies the Google HTTPS certificate using an embedded Google Trust Services root certificate.

10. Test the endpoint in your browser using the test URL printed by the config script. Expected response:

```json
{"ok":true,"desk_id":"desk-1","available":false,"booked_by":"Sofia"}
```

11. Build and upload again:

```sh
PLATFORMIO_CORE_DIR=.platformio .venv/bin/platformio run -t upload
```

12. Open the serial monitor:

```sh
PLATFORMIO_CORE_DIR=.platformio .venv/bin/platformio device monitor
```

Expected remote logs include `Wi-Fi connected.`, `Desk status: taken by Sofia`, and `Display updated.`

If `Anyone` is not available in the deployment access menu, the ESP32 will not be able to call this endpoint because it cannot complete Google login. Use a Google account or workspace where public web app access is allowed, or switch to a different backend.

## Local Fallback Status

Without `include/config.local.h`, or if `DESK_REMOTE_STATUS_ENABLED` is `0`, the firmware displays the fallback:

```text
TAKEN
Sofia
```

To change the fallback, edit `fallbackDeskStatus()` in `src/status_source.cpp`.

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

8. Test remote updates: change the Sheet `available` cell to `TRUE`. Within about 60 seconds, the display should update to `FREE` / `Desk available`.

9. Change the Sheet back to `FALSE` and set `booked_by` to another name. Within about 60 seconds, the display should update to `TAKEN` / that name.

10. If the display stays blank, verify BUSY/DC/RST/CS wiring first. If text is corrupted or the panel never finishes refreshing, check that the module is the black/white SPI version and try changing the driver class in `src/main.cpp` from `GxEPD2_290_T94_V2` to the matching 2.9 inch class for your panel revision.

## Refresh the Display

After changing the code, rebuild and upload. Uploading restarts the ESP32 and redraws the display:

```sh
PLATFORMIO_CORE_DIR=.platformio .venv/bin/platformio run -t upload
```

To force a redraw without changing code, press the ESP32-S3 `RESET` button.

The e-paper image stays visible after unplugging USB, but the ESP32 needs power to update it. Keep it connected to USB or a USB power adapter when you want it to refresh. The firmware checks the source every 60 seconds and refreshes only when the status changes.
