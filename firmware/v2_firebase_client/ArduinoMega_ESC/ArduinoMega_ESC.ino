#include <Servo.h>

Servo esc1;
#define LED1 39
#define LED2 38
#define LED3 36
#define LED4 34

void setup() {
  esc1.attach(3);   // Debug
  Serial.begin(9600);  // From ESP8266

  pinMode(LED1, OUTPUT);
  pinMode(LED2, OUTPUT);
  pinMode(LED3, OUTPUT);
  pinMode(LED4, OUTPUT);

  digitalWrite(LED1, LOW);
  digitalWrite(LED2, LOW);
  digitalWrite(LED3, LOW);
  digitalWrite(LED4, LOW);
}

void loop() {
  if (Serial.available()) {
    String cmd = Serial.readStringUntil('\n');
    cmd.trim();

    if (cmd == "L1_ON") digitalWrite(LED1, HIGH);
    else if (cmd == "L1_OFF") digitalWrite(LED1, LOW);
    else if (cmd == "L2_ON") digitalWrite(LED2, HIGH);
    else if (cmd == "L2_OFF") digitalWrite(LED2, LOW);
    else if (cmd == "L3_ON") digitalWrite(LED3, HIGH);
    else if (cmd == "L3_OFF") digitalWrite(LED3, LOW);
    else if (cmd == "L4_ON") digitalWrite(LED4, HIGH);
    else if (cmd == "L4_OFF") digitalWrite(LED4, LOW);

    else if (cmd.startsWith("SPEED:")) {
      int val = cmd.substring(6).toInt();
      if (val >= 1000 && val <= 2000) {
        esc1.writeMicroseconds(val);
      }
    }
  }
}
