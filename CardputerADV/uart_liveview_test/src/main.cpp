#include <Arduino.h>
#include <M5Cardputer.h>

static constexpr int UART_TX_PIN = 1; // Cardputer ADV Grove G1
static constexpr int UART_RX_PIN = 2; // Cardputer ADV Grove G2
static constexpr uint32_t UART_BAUD = 2000000;
static constexpr uint32_t FRAME_MAGIC = 0x314D4143; // "CAM1"
static constexpr uint32_t MAX_FRAME_BYTES = 60 * 1024;

HardwareSerial GroveUART(1);
static uint8_t* jpegBuffer = nullptr;

struct __attribute__((packed)) FrameHeader {
  uint32_t magic;
  uint32_t sequence;
  uint32_t length;
};

bool readExact(uint8_t* dst, size_t length, uint32_t timeoutMs) {
  const uint32_t started = millis();
  size_t received = 0;
  while (received < length && millis() - started < timeoutMs) {
    const int available = GroveUART.available();
    if (available > 0) {
      const size_t count = min(static_cast<size_t>(available), length - received);
      const size_t got = GroveUART.readBytes(dst + received, count);
      received += got;
    } else {
      delay(0);
    }
  }
  return received == length;
}

void setup() {
  auto cfg = M5.config();
  M5Cardputer.begin(cfg, true);
  M5Cardputer.Display.setRotation(1);
  M5Cardputer.Display.fillScreen(TFT_BLACK);
  M5Cardputer.Display.setTextSize(1);
  M5Cardputer.Display.setCursor(4, 4);
  M5Cardputer.Display.println("Grove UART Live View");
  M5Cardputer.Display.println("Waiting for camera...");

  Serial.begin(115200);
  GroveUART.setRxBufferSize(64 * 1024);
  GroveUART.setTxBufferSize(256);
  GroveUART.begin(UART_BAUD, SERIAL_8N1, UART_RX_PIN, UART_TX_PIN);
  GroveUART.setTimeout(100);

  jpegBuffer = static_cast<uint8_t*>(malloc(MAX_FRAME_BYTES));
  if (!jpegBuffer) {
    M5Cardputer.Display.println("JPEG buffer allocation failed");
    while (true) delay(1000);
  }
}

void loop() {
  static uint32_t frames = 0;
  static uint32_t windowStart = millis();
  static float fps = 0.0f;

  // Request one frame. CamS3 replies with a 12-byte header and JPEG payload.
  GroveUART.write('F');
  GroveUART.flush();

  FrameHeader header{};
  if (!readExact(reinterpret_cast<uint8_t*>(&header), sizeof(header), 1200)) {
    M5Cardputer.Display.setCursor(4, 4);
    M5Cardputer.Display.setTextColor(TFT_YELLOW, TFT_BLACK);
    M5Cardputer.Display.println("Camera frame timeout");
    delay(20);
    return;
  }

  if (header.magic != FRAME_MAGIC || header.length == 0 || header.length > MAX_FRAME_BYTES) {
    while (GroveUART.available()) GroveUART.read();
    M5Cardputer.Display.setCursor(4, 4);
    M5Cardputer.Display.setTextColor(TFT_RED, TFT_BLACK);
    M5Cardputer.Display.println("Invalid frame header");
    delay(50);
    return;
  }

  if (!readExact(jpegBuffer, header.length, 1200)) {
    M5Cardputer.Display.setCursor(4, 4);
    M5Cardputer.Display.setTextColor(TFT_RED, TFT_BLACK);
    M5Cardputer.Display.println("JPEG receive timeout");
    delay(20);
    return;
  }

  // QVGA is 4:3. Draw scaled to 240x180 and crop 22px top/bottom
  // to fill the Cardputer ADV's 240x135 16:9 display.
  const uint32_t decodeStart = millis();
  M5Cardputer.Display.drawJpg(jpegBuffer, header.length, 0, -22, 240, 180);
  const uint32_t decodeMs = millis() - decodeStart;

  ++frames;
  const uint32_t now = millis();
  if (now - windowStart >= 1000) {
    fps = frames * 1000.0f / (now - windowStart);
    frames = 0;
    windowStart = now;
    Serial.printf("FPS=%.1f seq=%lu jpeg=%lu decode_ms=%lu baud=%lu\n",
                  fps, static_cast<unsigned long>(header.sequence),
                  static_cast<unsigned long>(header.length),
                  static_cast<unsigned long>(decodeMs),
                  static_cast<unsigned long>(UART_BAUD));
  }
}
