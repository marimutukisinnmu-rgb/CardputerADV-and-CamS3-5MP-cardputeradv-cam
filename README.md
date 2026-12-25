# Cardputer ADV + CamS3-5MP Camera

Initial Grove UART prototype.

## Upload scripts

Requires PlatformIO Core CLI (pio).

- Cardputer ADV on COM3: upload_cardputer.bat
- CamS3-5MP on COM4: upload_cam.bat
- Both devices: upload_all.bat

The Cardputer sends PING or CAPTURE. Press P to ping and Space to capture. PING should return PONG. CAPTURE stores a JPEG on the CamS3 microSD and returns an OK response.

The initial camera frame size is UXGA for bring-up testing. Confirm the hardware revision and stable operation before switching to 5MP.

CamS3-5MP Grove UART uses GPIO19/20, shared with native USB D-/D+. Disconnect the Grove UART cable when USB flashing becomes unreliable. Do not feed the Grove 5V rail from multiple sources.

These sketches are an initial baseline and have not yet been compiled or tested on physical hardware.
