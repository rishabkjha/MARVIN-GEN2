#include <Servo.h>

// LED pins
#define LED1 39  // Forward
#define LED2 38  // Left
#define LED3 36  // Right
#define LED4 34  // Backward

// ESC signal pin
#define ESC_PIN 3

Servo esc1;
String inputBuffer;

void setup() {
  Serial3.begin(115200);  // From ESP8266
  Serial.begin(9600);   // Debug to PC

  esc1.attach(ESC_PIN);
  esc1.writeMicroseconds(1000); // Safe startup for most ESCs

  pinMode(LED1, OUTPUT);
  pinMode(LED2, OUTPUT);
  pinMode(LED3, OUTPUT);
  pinMode(LED4, OUTPUT);

  turnOffAllLEDs();

  Serial.println("Arduino Mega Ready");
}

void loop() {
  // Read serial input from ESP8266
  while (Serial3.available()) {
    char c = Serial3.read();

    // Newline = end of command
    if (c == '\n' || c == '\r') {
      inputBuffer.trim();  // Remove extra whitespace

      if (inputBuffer.length() > 0) {
        if (isDigit(inputBuffer[0])) {
          int speed = inputBuffer.toInt();     // Expecting range: 1000 to 2000
          processSpeed(speed);
        } else {
          processCommand(inputBuffer);         // Process text command
        }
      }
      inputBuffer = "";  // Clear buffer
    } else {
      inputBuffer += c;  // Append to buffer
    }
  }
}

// ---------------------------- ESC SPEED ----------------------------
void processSpeed(int speed) {
  speed = constrain(speed, 1000, 2000);  // Clamp to safe ESC range

  Serial.print("ESC Speed received: ");
  Serial.println(speed);

  esc1.writeMicroseconds(speed);
}

// ---------------------------- TEXT COMMANDS ----------------------------
void processCommand(String cmd) {
  Serial.print("CMD: ");
  Serial.println(cmd);

  turnOffAllLEDs();

  if (cmd == "forward") {
    digitalWrite(LED1, HIGH);
  } else if (cmd == "left") {
    digitalWrite(LED2, HIGH);
  } else if (cmd == "right") {
    digitalWrite(LED3, HIGH);
  } else if (cmd == "backward") {
    digitalWrite(LED4, HIGH);
  } else if (cmd == "stop") {
    // Optional stop command
    esc1.writeMicroseconds(1000);
    turnOffAllLEDs();
    Serial.println("STOP command received");
  } else {
    Serial.println("Unknown command");
  }
}

// ---------------------------- HELPER ----------------------------
void turnOffAllLEDs() {
  digitalWrite(LED1, LOW);
  digitalWrite(LED2, LOW);
  digitalWrite(LED3, LOW);
  digitalWrite(LED4, LOW);
}
