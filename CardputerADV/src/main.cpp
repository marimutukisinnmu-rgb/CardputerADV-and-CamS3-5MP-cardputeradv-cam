#include <M5Cardputer.h>
#include <algorithm>

static constexpr int UART_TX_PIN = 1; // Grove G1 white
static constexpr int UART_RX_PIN = 2; // Grove G2 yellow
static constexpr uint32_t UART_BAUD = 115200;

String rxLine;

void sendCommand(const char* command) {
  Serial1.println(command);
  Serial.printf("[TX] %s\\n", command);
}

void setup() {
  auto cfg = M5.config();
  M5Cardputer.begin(cfg, true);

  Serial.begin(115200);
  Serial1.begin(UART_BAUD, SERIAL_8N1, UART_RX_PIN, UART_TX_PIN);

  M5Cardputer.Display.setRotation(1);
  M5Cardputer.Display.setTextSize(2);
  M5Cardputer.Display.println("ADV Camera Remote");
  M5Cardputer.Display.println("SPACE: capture");
  M5Cardputer.Display.println("P: ping");

  Serial.println("Ready. PING/CAPTURE can also be sent over USB serial.");
}

void loop() {
  M5Cardputer.update();

  if (M5Cardputer.Keyboard.isChange() &&
      M5Cardputer.Keyboard.isPressed()) {
    const auto keys = M5Cardputer.Keyboard.keysState();

    if (std::find(keys.word.begin(), keys.word.end(), ' ') != keys.word.end()) {
      sendCommand("CAPTURE");
      M5Cardputer.Display.println("Capture requested...");
    }

    if (std::find(keys.word.begin(), keys.word.end(), 'p') != keys.word.end() ||
        std::find(keys.word.begin(), keys.word.end(), 'P') != keys.word.end()) {
      sendCommand("PING");
    }
  }

  while (Serial1.available()) {
    const char c = static_cast<char>(Serial1.read());

    if (c == '\\n') {
      rxLine.trim();
      if (rxLine.length()) {
        Serial.printf("[RX] %s\\n", rxLine.c_str());
        M5Cardputer.Display.println(rxLine);
      }
      rxLine = "";
    } else if (c != '\\r' && rxLine.length() < 120) {
      rxLine += c;
    }
  }

  while (Serial.available()) {
    String cmd = Serial.readStringUntil('\\n');
    cmd.trim();
    if (cmd == "PING" || cmd == "CAPTURE") {
      sendCommand(cmd.c_str());
    }
  }
}
