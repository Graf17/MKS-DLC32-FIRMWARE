# Official MKS DLC32 V2.30 firmware backup

`MKS-DLC32-V2.30-8M.H35.20231206.bin` is the firmware image matching the
controller's reported version:

- Board shown on the controller: `MKS DLC32 V2.1`
- Firmware shown on the controller: `V2.30 (8M.H35.20231206)`
- GRBL build identifier: `1.1h.2023120602`
- Firmware string found in the image: `Firmware:V2.30(8M.H35.20231206)`

## Provenance

The image was extracted from Makerbase's official archive:

- Archive: `DLC32_Laser_v2.1_2023120602.rar`
- Official download: [Makerbase MKS-DLC32 repository](https://github.com/makerbase-mks/MKS-DLC32/raw/refs/heads/main/MKS-DLC32-main/firmware/TS35/Laser/Normal/Board_V2.0/DLC32_Laser_v2.1_2023120602.rar)
- Archive size: 988,322 bytes
- GitHub blob SHA-1: `3bad6b3ba39b9cb492a4c69631cac836dded3dc0`
- Archive SHA-256: `bb0c0fac46295a50ba2ac77efd4ed30eb9a566b58ead5bece3eeac6db6a7c2a1`
- File inside archive: `DLC32_Laser_v2.2_2023120602/DLC32_Laser_v2.2_2023120602.bin`
- Archived image size: 8,327,168 bytes
- Archived image SHA-256: `eecf0131eab7130ffc73790f002fbe1e390eaa90b6c5de1fd1baa608c5bd5144`

The archive name and the inner image name differ (`v2.1` / `v2.2`); the
embedded firmware and build strings above match the version reported by the
controller.

## Restore caution

This is the vendor's flash image, not a standalone OTA application binary.
Its layout includes erased space before the ESP32 bootloader and the
partition table. Do not flash it with PlatformIO's normal `upload` or Web-UI
firmware update. If restoring, follow Makerbase's instructions for the MKS
ESP32 Download Tool and the DLC32 V2.x board. Verify the selected flash size,
image address, and target board before writing. No device was flashed while
creating this backup.

The image is retained for recovery and identification. Consult the original
Makerbase release and its applicable license terms before redistributing it.

## GRBL settings backup

[`creality-falcon1-mks-dlc32-settings.txt`](creality-falcon1-mks-dlc32-settings.txt)
contains the settings reported by a Creality Falcon 1 with an MKS DLC32 V2.1
controller running `V2.30 (8M.H35.20231206)`. They were captured on
2026-12-27 before installing the repository firmware. Verify setting
compatibility before restoring them to a different firmware version.
