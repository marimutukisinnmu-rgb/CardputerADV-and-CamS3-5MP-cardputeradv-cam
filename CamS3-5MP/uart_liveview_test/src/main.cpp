#include <Arduino.h>
#include "esp_camera.h"

// Grove only: CamS3-5MP Grove RX=GPIO19, TX=GPIO20.
// These are also native USB D-/D+; do not expect USB CDC while UART is active.
static constexpr int UART_RX_PIN = 19;
static constexpr int UART_TX_PIN = 20;
static constexpr uint32_t UART_BAUD = 2000000;
static constexpr uint32_t FRAME_MAGIC = 0x314D4143; // "CAM1"
static constexpr uint32_t MAX_FRAME_BYTES = 60 * 1024;

HardwareSerial GroveUART(1);

struct __attribute__((packed)) FrameHeader {
  uint32_t magic;
  uint32_t sequence;
  uint32_t length;
};

static uint32_t sequenceNumber = 0;

bool initCamera() {
  camera_config_t c = {};
  c.pin_pwdn = -1;
  c.pin_reset = 21;
  c.pin_xclk = 11;
  c.pin_sccb_sda = 17;
  c.pin_sccb_scl = 41;
  c.pin_d0 = 6; c.pin_d1 = 15; c.pin_d2 = 16; c.pin_d3 = 7;
  c.pin_d4 = 5; c.pin_d5 = 10; c.pin_d6 = 4; c.pin_d7 = 13;
  c.pin_vsync = 42;
  c.pin_href = 18;
  c.pin_pclk = 12;
  c.xclk_freq_hz = 20000000;
  c.ledc_timer = LEDC_TIMER_0;
  c.ledc_channel = LEDC_CHANNEL_0;
  c.pixel_format = PIXFORMAT_JPEG;
  c.frame_size = FRAMESIZE_QVGA; // 320x240; receiver center-crops to 16:9
  c.jpeg_quality = 16;
  c.fb_count = 2;
  c.fb_location = CAMERA_FB_IN_PSRAM;
  c.grab_mode = CAMERA_GRAB_LATEST;
  return esp_camera_init(&c) == ESP_OK;
}

void setup() {
  GroveUART.setTxBufferSize(64 * 1024);
  GroveUART.setRxBufferSize(256);
  GroveUART.begin(UART_BAUD, SERIAL_8N1, UART_RX_PIN, UART_TX_PIN);

  if (!initCamera()) {
    // A single byte status is sent for a receiver-side diagnostic.
    GroveUART.write('E');
    while (true) delay(1000);
  }
  GroveUART.write('R');
}

void loop() {
  // Stop-and-wait: only capture/transmit after the Cardputer requests a frame.
  if (!GroveUART.available()) return;
  const int request = GroveUART.read();
  if (request != 'F') return;

  camera_fb_t* fb = esp_camera_fb_get();
  if (!fb) {
    FrameHeader error{FRAME_MAGIC, sequenceNumber++, 0};
    GroveUART.write(reinterpret_cast<const uint8_t*>(&error), sizeof(error));
    return;
  }

  const size_t length = fb->len;
  if (fb->format != PIXFORMAT_JPEG || length == 0 || length > MAX_FRAME_BYTES) {
    FrameHeader error{FRAME_MAGIC, sequenceNumber++, 0};
    GroveUART.write(reinterpret_cast<const uint8_t*>(&error), sizeof(error));
    esp_camera_fb_return(fb);
    return;
  }

  FrameHeader header{FRAME_MAGIC, sequenceNumber++, static_cast<uint32_t>(length)};
  GroveUART.write(reinterpret_cast<const uint8_t*>(&header), sizeof(header));
  const size_t sent = GroveUART.write(fb->buf, length);
  GroveUART.flush();
  esp_camera_fb_return(fb);

  if (sent != length) {
    // The next request will resynchronize at the next frame boundary.
  }
}
