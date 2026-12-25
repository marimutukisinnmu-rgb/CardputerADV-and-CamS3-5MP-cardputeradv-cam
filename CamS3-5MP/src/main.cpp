#include <Arduino.h>
#include <SPI.h>
#include <SD.h>
#include "esp_camera.h"
static constexpr int UART_RX_PIN = 19; // Grove white
static constexpr int UART_TX_PIN = 20; // Grove yellow
static constexpr uint32_t UART_BAUD = 115200;
static constexpr int SD_CS=9, SD_SCK=39, SD_MISO=40, SD_MOSI=38;
HardwareSerial GroveUART(1);
String commandLine;
uint32_t imageNumber=0;
bool cameraReady=false, sdReady=false;

bool initCamera() {
  camera_config_t c = {};
  c.pin_pwdn=-1; c.pin_reset=21; c.pin_xclk=11;
  c.pin_sccb_sda=17; c.pin_sccb_scl=41;
  c.pin_d0=6; c.pin_d1=15; c.pin_d2=16; c.pin_d3=7;
  c.pin_d4=5; c.pin_d5=10; c.pin_d6=4; c.pin_d7=13;
  c.pin_vsync=42; c.pin_href=18; c.pin_pclk=12;
  c.xclk_freq_hz=20000000;
  c.ledc_timer=LEDC_TIMER_0; c.ledc_channel=LEDC_CHANNEL_0;
  c.pixel_format=PIXFORMAT_JPEG;
  c.frame_size=FRAMESIZE_UXGA;
  c.jpeg_quality=12; c.fb_count=1;
  c.fb_location=CAMERA_FB_IN_PSRAM;
  c.grab_mode=CAMERA_GRAB_LATEST;
  return esp_camera_init(&c)==ESP_OK;
}
void captureImage() {
  if (!cameraReady) { GroveUART.println("ERROR,CAMERA_INIT"); return; }
  if (!sdReady) { GroveUART.println("ERROR,SD_INIT"); return; }
  camera_fb_t* fb=esp_camera_fb_get();
  if (!fb) { GroveUART.println("ERROR,CAPTURE"); return; }
  char path[32];
  do { snprintf(path,sizeof(path),"/IMG_%06lu.JPG",(unsigned long)imageNumber++); }
  while (SD.exists(path));
  File file=SD.open(path,FILE_WRITE);
  size_t written=file ? file.write(fb->buf,fb->len) : 0;
  if (file) file.close();
  esp_camera_fb_return(fb);
  if (!written) GroveUART.println("ERROR,SD_WRITE");
  else {
    GroveUART.printf("OK,%s,%u\\n",path,(unsigned)written);
    Serial.printf("Saved %s (%u bytes)\\n",path,(unsigned)written);
  }
}
void handleCommand(String cmd) {
  cmd.trim();
  if (cmd=="PING") GroveUART.println("PONG");
  else if (cmd=="CAPTURE") captureImage();
  else if (cmd.length()) GroveUART.println("ERROR,UNKNOWN_COMMAND");
}
void setup() {
  Serial.begin(115200);
  GroveUART.begin(UART_BAUD,SERIAL_8N1,UART_RX_PIN,UART_TX_PIN);
  SPI.begin(SD_SCK,SD_MISO,SD_MOSI,SD_CS);
  sdReady=SD.begin(SD_CS,SPI,20000000);
  cameraReady=initCamera();
  Serial.printf("SD: %s, Camera: %s\\n",sdReady?"OK":"FAIL",cameraReady?"OK":"FAIL");
  GroveUART.println("READY");
}
void loop() {
  while (GroveUART.available()) {
    char c=(char)GroveUART.read();
    if (c=='\\n') { handleCommand(commandLine); commandLine=""; }
    else if (c!='\\r' && commandLine.length()<80) commandLine+=c;
  }
  while (Serial.available()) handleCommand(Serial.readStringUntil('\\n'));
}
