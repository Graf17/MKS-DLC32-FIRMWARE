# MKS-DLC32-FIRMWARE
The source code of MKS DLC32.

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

The frame preview uses `F3000` for its contour. It uses `Bounds` metadata when
available; otherwise it calculates bounds from absolute `G0`/`G1` moves in
millimeters or inches. Without metadata, relative moves, arcs, or unsupported
coordinate changes cause the preview to stop instead of moving on uncertain
bounds. The preview sends `M3 S5`, a nonzero low-power command, so the laser
output may be active during the frame motion. Framing repeats until the user
confirms starting the job or cancels; a decision made during a frame takes
effect after that frame completes.

The Web-UI includes a German language option with persistent selection and
mobile-friendly language buttons. Its small maintained patch is in
`Firmware/embedded/german-ui-patch.js`; run
`python3 Firmware/embedded/apply_webui_patch.py` after replacing the bundled
ESP3D page, and use `--check` to verify the generated `index.html.gz`.
Run the browser smoke test with
`python3 -m unittest Firmware/embedded/tests/test_mock_webui.py`; it uses
Chromium and a mock controller identification reply.

## Environment construction:

- vscode

- platformIO

PlatformIOc needs to be installed on vscode.

Open Firmware with vscode, and platformIO will be started, In the platform.ini file，

`default_envs = mks_dlc32_v2_1` 

Note:We will make a pin suitable for V1.0，Settings corresponding to the selection of coreXY.

Then compile and download.

