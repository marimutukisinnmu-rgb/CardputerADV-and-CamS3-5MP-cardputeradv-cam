#include <Arduino.h>
#include <SPI.h>
#include <SD.h>
#include <Preferences.h>
#include "esp_camera.h"

static constexpr int UART_RX_PIN = 19; // Grove white
static constexpr int UART_TX_PIN = 20; // Grove yellow
static constexpr uint32_t UART_BAUD = 115200;

static constexpr int SD_CS = 9;
static constexpr int SD_SCK = 39;
static constexpr int SD_MISO = 40;
static constexpr int SD_MOSI = 38;
static constexpr char LOG_PATH[] = "/LOG.CSV";

HardwareSerial GroveUART(1);
Preferences preferences;

String commandLine;
uint32_t imageNumber = 0;
uint32_t bootId = 0;
bool cameraReady = false;
bool sdReady = false;

// CSV field escaping: quote fields containing comma, quote, CR, or LF;
// double any quote characters inside a quoted field.
String csvEscape(const String& value) {
  bool needsQuotes = value.indexOf(',') >= 0 ||
                     value.indexOf('"') >= 0 ||
                     value.indexOf('\r') >= 0 ||
                     value.indexOf('\n') >= 0;
  if (!needsQuotes) return value;

  String escaped = "\"";
  for (size_t i = 0; i < value.length(); ++i) {
    char ch = value[i];
    if (ch == '"') escaped += "\"\"";
    else if (ch != '\r' && ch != '\n') escaped += ch;
    else escaped += ' ';
  }
  escaped += '"';
  return escaped;
}

// Logs are appended only after SD initialization succeeds.
// The file is opened and closed for each row to reduce the chance of
// losing buffered log data if power is removed.
void logEvent(const char* level, const char* event, const String& detail) {
  if (!sdReady) return;

  bool needsHeader = !SD.exists(LOG_PATH);
  if (!needsHeader) {
    File existing = SD.open(LOG_PATH, FILE_READ);
    if (!existing || existing.size() == 0) needsHeader = true;
    if (existing) existing.close();
  }

  File file = SD.open(LOG_PATH, FILE_APPEND);
  if (!file) return;

  if (needsHeader) {
    file.println("boot_id,uptime_ms,level,event,detail");
  }

  file.printf("%lu,%lu,%s,%s,%s\n",
              (unsigned long)bootId,
              (unsigned long)millis(),
              csvEscape(String(level)).c_str(),
              csvEscape(String(event)).c_str(),
              csvEscape(detail).c_str());
  file.close();
}

bool initCamera() {
  camera_config_t c = {};
  c.pin_pwdn = -1;
  c.pin_reset = 21;
  c.pin_xclk = 11;
  c.pin_sccb_sda = 17;
  c.pin_sccb_scl = 41;
  c.pin_d0 = 6;
  c.pin_d1 = 15;
  c.pin_d2 = 16;
  c.pin_d3 = 7;
  c.pin_d4 = 5;
  c.pin_d5 = 10;
  c.pin_d6 = 4;
  c.pin_d7 = 13;
  c.pin_vsync = 42;
  c.pin_href = 18;
  c.pin_pclk = 12;
  c.xclk_freq_hz = 20000000;
  c.ledc_timer = LEDC_TIMER_0;
  c.ledc_channel = LEDC_CHANNEL_0;
  c.pixel_format = PIXFORMAT_JPEG;
  c.frame_size = FRAMESIZE_UXGA;
  c.jpeg_quality = 12;
  c.fb_count = 1;
  c.fb_location = CAMERA_FB_IN_PSRAM;
  c.grab_mode = CAMERA_GRAB_LATEST;
  return esp_camera_init(&c) == ESP_OK;
}

void captureImage() {
  logEvent("INFO", "CAPTURE_REQUEST", "Capture command received");

  if (!cameraReady) {
    logEvent("ERROR", "CAPTURE", "Camera is not initialized");
    GroveUART.println("ERROR,CAMERA_INIT");
    return;
  }
  if (!sdReady) {
    GroveUART.println("ERROR,SD_INIT");
    return;
  }

  camera_fb_t* fb = esp_camera_fb_get();
  if (!fb) {
    logEvent("ERROR", "CAPTURE", "Camera framebuffer unavailable");
    GroveUART.println("ERROR,CAPTURE");
    return;
  }

  char path[32];
  do {
    snprintf(path, sizeof(path), "/IMG_%06lu.JPG",
             (unsigned long)imageNumber++);
  } while (SD.exists(path));

  File file = SD.open(path, FILE_WRITE);
  size_t written = file ? file.write(fb->buf, fb->len) : 0;
  if (file) file.close();

  const size_t imageSize = fb->len;
  esp_camera_fb_return(fb);

  if (written != imageSize) {
    logEvent("ERROR", "SD_WRITE",
             String("Image write incomplete: ") + String(written) +
             "/" + String(imageSize) + " bytes");
    GroveUART.println("ERROR,SD_WRITE");
    return;
  }

  logEvent("INFO", "CAPTURE_SAVED",
           String(path) + " (" + String(written) + " bytes)");
  GroveUART.printf("OK,%s,%u\n", path, (unsigned)written);
}

void handleCommand(String cmd) {
  cmd.trim();
  if (cmd == "PING") {
    logEvent("INFO", "UART_COMMAND", "PING");
    GroveUART.println("PONG");
  } else if (cmd == "CAPTURE") {
    captureImage();
  } else if (cmd.length()) {
    logEvent("WARN", "UNKNOWN_COMMAND", cmd);
    GroveUART.println("ERROR,UNKNOWN_COMMAND");
  }
}

void setup() {
  // Grove UART uses GPIO19/20, which are also the ESP32-S3 native USB D-/D+.
  // Keep this UART assignment for Cardputer communication; USB CDC may not
  // enumerate normally while these pins are assigned to UART.
  GroveUART.begin(UART_BAUD, SERIAL_8N1, UART_RX_PIN, UART_TX_PIN);

  SPI.begin(SD_SCK, SD_MISO, SD_MOSI, SD_CS);
  sdReady = SD.begin(SD_CS, SPI, 20000000);

  if (!sdReady) {
    // An SD log cannot be written until the card is mounted successfully.
    return;
  }

  preferences.begin("cams3-log", false);
  bootId = preferences.getUInt("boot_id", 0) + 1;
  preferences.putUInt("boot_id", bootId);
  preferences.end();

  logEvent("INFO", "BOOT", "CamS3-5MP started");
  logEvent("INFO", "SD_INIT", "Success");

  cameraReady = initCamera();
  if (cameraReady) {
    logEvent("INFO", "CAMERA_INIT", "Success");
  } else {
    logEvent("ERROR", "CAMERA_INIT", "esp_camera_init failed");
  }

  logEvent("INFO", "SYSTEM",
           cameraReady ? "Ready" : "Ready with camera error");
  GroveUART.println("READY");
}

void loop() {
  while (GroveUART.available()) {
    char c = (char)GroveUART.read();
    if (c == '\n') {
      handleCommand(commandLine);
      commandLine = "";
    } else if (c != '\r' && commandLine.length() < 80) {
      commandLine += c;
    }
  }
}
