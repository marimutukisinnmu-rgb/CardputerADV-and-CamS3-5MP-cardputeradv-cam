# Grove UART Live View Test

## Goal

A first wired-only live-view prototype:
- Grove cable only (no extra GPIO wiring)
- No Wi-Fi
- Cardputer ADV display: 240x135
- Initial target: 19 FPS
- JPEG frames over UART at 2,000,000 baud

This is an experimental test project. It does not replace the production firmware.

## Wiring

Use one Grove cable, color-to-color:
- Cardputer ADV G1 TX (white) -> CamS3-5MP G19 RX (white)
- Cardputer ADV G2 RX (yellow) <- CamS3-5MP G20 TX (yellow)
- GND (black) common
- Red is 5V. Use only one board/source to power the setup; do not connect two independently powered 5V sources together.

CamS3-5MP G19/G20 are also native USB D-/D+. Disconnect the Grove cable when flashing the CamS3 over USB. USB CDC is not expected to work while the Grove UART is active.

## Projects

- `CamS3-5MP/uart_liveview_test`
- `CardputerADV/uart_liveview_test`

Build/upload each project from the repository root:

```powershell
pio run -d .\CamS3-5MP\uart_liveview_test -t upload -e cams3_5mp_uart_liveview
pio run -d .\CardputerADV\uart_liveview_test -t upload -e cardputer_adv_uart_liveview
```

Flash CamS3 first with Grove disconnected, then Cardputer. Reconnect Grove after both are flashed and power the boards safely.

## Protocol

Cardputer sends one byte `F` to request a frame.
CamS3 replies with a packed 12-byte little-endian header:
- uint32 magic = `0x314D4143` ("CAM1")
- uint32 sequence
- uint32 JPEG length

The JPEG payload follows immediately. A zero length indicates a camera/frame error.

## Important limitations

- This first pass uses 2 Mbps UART and QVGA JPEG. 19 FPS is a measurement target, not a guarantee.
- At 2 Mbps, the ideal payload ceiling is about 200 KB/s before UART framing and software overhead. Average JPEG size must be sufficiently small to approach 19 FPS.
- The Cardputer has no PSRAM. The receiver allocates a 60 KiB JPEG buffer from heap; allocation may fail or leave insufficient heap for decoding.
- The current prototype does not save photos/videos and does not yet include a reconnect UI.
- Verify the actual Cardputer display JPEG draw API and build both projects. If compilation fails, adjust against the installed M5GFX version.
- The 320x240 image is scaled to 240x180 then center-cropped to 240x135.
