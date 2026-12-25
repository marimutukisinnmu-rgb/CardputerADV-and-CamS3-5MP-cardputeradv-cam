# CamS3-5MP USB CDC test

This is a separate, minimal PlatformIO project for checking whether the CamS3-5MP exposes USB CDC serial during normal boot.

It does not modify the main camera firmware in `../src/main.cpp`.

## Build and upload

From the repository root:

```powershell
pio run -d .\CamS3-5MP\usb_cdc_test -t upload -e cams3_5mp_usb_cdc_test --upload-port COM4
```

Replace `COM4` with the port currently shown by Windows. If the board does not enter download mode automatically, use the documented G0-to-GND download-mode procedure.

After upload, unplug and reconnect USB for a normal boot.

## Monitor

```powershell
pio device monitor -p COM4 -b 115200
```

Expected output:

```text
CamS3-5MP USB CDC TEST
USB SERIAL OK
USB SERIAL OK
```

If a COM port appears in normal boot with this test but disappears with the main firmware, investigate the main firmware's peripheral initialization and the UART assignment on GPIO19/GPIO20. Those pins are also the native USB D-/D+ pins on this unit.

This test intentionally does not initialize the camera, microSD, or Grove UART.
