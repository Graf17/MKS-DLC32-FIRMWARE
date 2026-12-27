# MKS-DLC32-FIRMWARE

Firmware source for the MKS DLC32 laser controller.

## Current features

When configured in station (STA) mode, the firmware waits up to 20 seconds
for WiFi to connect at startup. If the connection fails, it starts its access
point and retries the saved STA connection every 60 seconds. Each retry is
limited to 20 seconds. The access point stays available during retries and
after STA reconnects.

The HTTP server processes requests in its own FreeRTOS task, so SD-card uploads
through the web interface do not block the controller's command-processing
task. Uploads are staged in a temporary file and replace an existing target
only after the transfer completes; while a job is running, uploads must use a
new filename. The currently processed file cannot be replaced.

The touchscreen XY home icon requests a move to the current work-coordinate
zero; it does not perform limit-switch homing. Its confirmation only means the
command was queued, not that the move completed. Alarms are not automatically
unlocked after a reset. A reset also discards commands still queued by the
touchscreen.

### Frame preview

- The frame contour uses `F6000` (6000 mm/min).
- Bounds come from `Bounds` metadata when available. Otherwise, the firmware
  calculates them from absolute `G0`/`G1` moves in millimeters or inches.
- If bounds cannot be determined safely (for example, relative moves or arcs
  without metadata), the preview stops rather than moving on guessed bounds.
- Framing repeats along the outline until the user confirms starting the job or
  cancels. A decision made during a frame takes effect after that outline
  completes; only then does the head return to the work origin.
- An alarm or reset ends the preview; it is not repeated afterwards.
- The frame is queued as one block, including laser-off. The laser is switched
  on with `M3 S5` only after the move to the start point. This is a nonzero,
  low-power command, so keep the laser module disconnected for first tests.

### Web UI

- German is available in the language selector. The selection is saved in the
  browser, and the language buttons adapt to narrow screens.
- This language selection applies to the browser UI; the touchscreen falls
  back to English because other touchscreen translations are not implemented.
- SD uploads are staged and only replace an existing target after the upload
  completes. During a running job, use a new filename; the active file cannot
  be replaced.
- HTTP requests run in a separate FreeRTOS task so Web-UI uploads do not block
  controller command processing.

### Wi-Fi

In station (STA) mode, the firmware waits up to 20 seconds for Wi-Fi at
startup. If it cannot connect, it starts its access point and retries the
saved STA connection every 60 seconds. Each retry is limited to 20 seconds;
the access point stays available during retries and after STA reconnects.

## Firmware backup

An official Makerbase firmware image matching the installed version
`V2.30 (8M.H35.20231206)` / `1.1h.2023120602` is archived in
[`Firmware/backups/`](Firmware/backups/README.md). It is a vendor flash image,
not a PlatformIO build or an OTA application image; see its README for
provenance, checksums, and restore cautions.

## Build and tests

Build the default MKS DLC32 v2.1 firmware with PlatformIO:

```sh
pio run -d Firmware -e mks_dlc32_v2_1
```

Run the Web-UI browser smoke test with Chromium installed:

```sh
python3 -m unittest Firmware/embedded/tests/test_mock_webui.py -v
```

The test loads the bundled Web UI in Chromium and mocks the controller
identification response. It checks language selection, persistence, fallback
for an unsupported language, and the narrow-screen language-button layout. It
does not emulate the controller hardware or exercise real Wi-Fi, SD, motor, or
laser behavior.

The German UI patch is maintained in
`Firmware/embedded/german-ui-patch.js`. After replacing the bundled ESP3D page,
apply it with:

```sh
python3 Firmware/embedded/apply_webui_patch.py
```

Verify that the bundled `index.html.gz` includes the current patch with:

```sh
python3 Firmware/embedded/apply_webui_patch.py --check
```

The default PlatformIO environment is `mks_dlc32_v2_1`. For a CoreXY machine,
select `mks_dlc32_v2_1_CoreXY` in `Firmware/ini/mks_dlc32.ini`.
For a Creality Falcon 1 with X/Y axes only, the separate
`mks_dlc32_v2_1_falcon1_xy` environment excludes the unused Z motor and limit
input and uses the `LASER` spindle type on the laser output, so `$32=1` keeps
the laser off during `G0` moves and `M4` works. A `$Spindle/Type` value stored
on the controller takes precedence over this default.

The start page matches the Makerbase layout (Engrave, Control, Tool), without the
Z row. After homing both axes read 0, one pull-off (1 mm) away from the
switches.

The touchscreen hides Z and probe controls and the manual spindle button. The
control page offers **HHome** (limit-switch homing) and **Set Zero** (set the
current position as work zero). The file page offers both plus **Frame** and
**Engrave**. Frame and Engrave require an idle controller. After power-on the
machine homes X and Y automatically, so keep the travel area clear. Opening the
USB serial port can restart the controller, which homes again.
The probe input itself is unchanged. Verify machine wiring, endstops, and
configuration before use.

