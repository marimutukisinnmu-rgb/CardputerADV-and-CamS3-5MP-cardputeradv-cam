#include <Arduino.h>

void setup() {
  Serial.begin(115200);
  delay(1500);

  Serial.println("CamS3-5MP USB CDC TEST");
}

void loop() {
  Serial.println("USB SERIAL OK");
  delay(1000);
}
