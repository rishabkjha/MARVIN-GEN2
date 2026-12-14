#include <Servo.h>

// ESC and LED pins
#define ESC_PIN 3
#define LED1 39
#define LED2 38
#define LED3 36
#define LED4 34



Servo esc1;
String input;

void setup() {
  Serial.begin(9600);        // For USB Serial Monitor
  Serial3.begin(115200);     // ESP8266 sends here
  esc1.attach(ESC_PIN);

  pinMode(LED1, OUTPUT);
  pinMode(LED2, OUTPUT);
  pinMode(LED3, OUTPUT);
  pinMode(LED4, OUTPUT);

  Serial.println("[MEGA] System Booted");
  Serial.println("[MEGA] Waiting for ESP8266...");
}

void loop() {
  while (Serial3.available()) {
    char c = Serial3.read();

    if (c == '\n' || c == '\r') {
      input.trim();

      // ----- Handle ESP status messages -----
      if (input == "ESP_BOOTING") {
        Serial.println("[ESP] Booting...");
      } else if (input == "ESP_CONNECTING_WIFI") {
        Serial.println("[ESP] Connecting to WiFi...");
      } else if (input == "ESP_WIFI_CONNECTED") {
        Serial.println("[ESP] ✅ WiFi Connected");
      } else if (input.startsWith("ESP_IP:")) {
        Serial.println("[ESP] IP Address: " + input.substring(7));
      } else if (input == "ESP_COMMAND_STREAM_READY") {
        Serial.println("[ESP] ✅ Command stream ready");
      } else if (input == "ESP_SPEED_STREAM_READY") {
        Serial.println("[ESP] ✅ Speed stream ready");
      } else if (input == "ESP_SETUP_DONE") {
        Serial.println("[ESP] ✅ All systems go");
      } else if (input.startsWith("ESP_COMMAND_STREAM_FAIL:")) {
        Serial.println("[ESP] ❌ CMD stream failed: " + input.substring(25));
      } else if (input.startsWith("ESP_SPEED_STREAM_FAIL:")) {
        Serial.println("[ESP] ❌ SPD stream failed: " + input.substring(24));
      } else if (input == "ESP_STREAM_TIMEOUT") {
        Serial.println("[ESP] ⚠ Firebase stream timeout");
      }

      // ----- Handle Firebase data -----
      else if (input.startsWith("CMD:")) {
        processCommand(input.substring(4));
      } else if (input.startsWith("SPD:")) {
        int speed = input.substring(4).toInt();
        processSpeed(speed);
      }

      input = ""; // Clear buffer
    } else {
      input += c;
    }
  }
}

void processCommand(String cmd) {
  if (cmd == "forward") {
    digitalWrite(LED1, HIGH); digitalWrite(LED2, LOW); digitalWrite(LED3, LOW); digitalWrite(LED4, LOW);
  } else if (cmd == "left") {
    digitalWrite(LED1, LOW); digitalWrite(LED2, HIGH); digitalWrite(LED3, LOW); digitalWrite(LED4, LOW);
  } else if (cmd == "right") {
    digitalWrite(LED1, LOW); digitalWrite(LED2, LOW); digitalWrite(LED3, HIGH); digitalWrite(LED4, LOW);
  } else if (cmd == "backward") {
    digitalWrite(LED1, LOW); digitalWrite(LED2, LOW); digitalWrite(LED3, LOW); digitalWrite(LED4, HIGH);
  } else {
    Serial.println("⚠ Unknown CMD: " + cmd);

  }
}

void processSpeed(int speed) {
  esc1.writeMicroseconds(speed);
  Serial.println("⚙ Speed set to: " + String(speed));
}
