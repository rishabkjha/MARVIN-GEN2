#include <Servo.h>
#include <Wire.h>
#include <Adafruit_Sensor.h>
#include <Adafruit_BNO055.h>
#include <utility/imumaths.h>
#include <Ultrasonic.h>

// Base Motor Pins
#define L_PWM 2
#define L_DIR 42
#define R_PWM 12
#define R_DIR 44

// DRV8833 Motor Pins
#define DRV_AIN1 4
#define DRV_AIN2 5
#define DRV_BIN1 6
#define DRV_BIN2 7
#define DRV_CIN1 8
#define DRV_CIN2 9

// Voltage and Current Sensor Pins
const int currentSensorPin1 = A13;
const int currentSensorPin2 = A15;
const int voltageSensorPin1 = A12;
const int voltageSensorPin2 = A14;

const float vCC = 5.00;
const float customVoltageFactor = 2.28;
const float standardVoltageFactor = 4.67;

// Ultrasonic Sensor
Ultrasonic frontSensor(53, 46);
const int obstacleThreshold = 20;

// Motion
int baseSpeed = 80;
const float Kp = 1.2;
const float yawTolerance = 1.0;

// Timing
const int backTime = 160;
const int diameterShiftTime = 2600;
const int settleDelay = 200;

// BNO055
Adafruit_BNO055 bno = Adafruit_BNO055(55);
float rawYaw = 0, yaw = 0, refYaw = 0;

// ESC
#define ESC_PIN 3
Servo esc1;

int laneCount = 1;

String input;
int motorSpeed = 80;
int vaccumSpeed = 1000;

void setup() {
  Serial.begin(9600);
  Serial3.begin(115200);

  esc1.attach(ESC_PIN);
  esc1.writeMicroseconds(1000);
  pinMode(32, OUTPUT); digitalWrite(32, LOW);

  if (!bno.begin()) {
    Serial.println("BNO055 not detected!");
    while (1);
  }
  bno.setExtCrystalUse(true);
  delay(1000);

  pinMode(L_PWM, OUTPUT); pinMode(L_DIR, OUTPUT);
  pinMode(R_PWM, OUTPUT); pinMode(R_DIR, OUTPUT);
  pinMode(DRV_AIN1, OUTPUT); pinMode(DRV_AIN2, OUTPUT);
  pinMode(DRV_BIN1, OUTPUT); pinMode(DRV_BIN2, OUTPUT);
  pinMode(DRV_CIN1, OUTPUT); pinMode(DRV_CIN2, OUTPUT);

  updateYaw();
  refYaw = yaw;

  Serial.println("[MEGA] System Booted");
  Serial.println("[MEGA] Waiting for ESP8266...");
}

void loop() {
  updateYaw();

  while (Serial3.available()) {
    char c = Serial3.read();
    if (c == '\n' || c == '\r') {
      input.trim();

      // === Print the full received string from ESP ===
      Serial.print("[ESP->MEGA] Received: ");
      Serial.println(input);

      // === Parse the command ===
      if (input.startsWith("ESP_")) {
        Serial.println("[ESP MSG] " + input);
      } else if (input.startsWith("CMD:")) {
        processCommand(input.substring(4));      
      } else if (input.startsWith("VAC:")) {
        int vacSpeed = extractNumber(input);
        processVacuumSpeed(vacSpeed);
      } else if (input.startsWith("MOT:")) {
        int motSpeed = extractNumber(input);
        processMotorSpeed(motSpeed);
      }

      input = "";
    } else {
      input += c;
    }
  }

  // Sensor Monitoring
  float current1 = readCustomCurrentSensor(currentSensorPin1);
  float current2 = readStandardCurrentSensor(currentSensorPin2);
  float voltage1 = readVoltage(voltageSensorPin1, customVoltageFactor, "Custom Voltage Divider (A12)");
  float voltage2 = readVoltage(voltageSensorPin2, standardVoltageFactor, "Standard Voltage Sensor (A14)");
  calculateAndPrintPower(current1, voltage1, "Custom Sensor Power (A13 * A12)");
  calculateAndPrintPower(current2, voltage2, "Standard Sensor Power (A15 * A14)");

  Serial.println("-----");
  delay(100);
}

void processCommand(String cmd) {
  Serial.println("[CMD] " + cmd);
  if (cmd == "auto") {
    if (checkObstacle()) {
      Serial.println("Obstacle → S-Pattern");
      performSPatternTurn();
      DRV8833MotorControl(30);
      laneCount++;
      refYaw = yaw;
    } else {
      moveForward();
      DRV8833MotorControl(30);
    }
  } else if (cmd == "manual") {
    Serial.println("Manual mode activated");
  } else if (cmd == "forward") {
    moveForward();
  } else if (cmd == "backward") {
    moveBackward();
  } else if (cmd == "left") {
    rotateByAngle(-20);
  } else if (cmd == "right") {
    rotateByAngle(20);
  } else if (cmd == "stop") {
    stopMotors();
  } else {
    Serial.println("Unknown CMD: " + cmd);
  }
}

void processVacuumSpeed(int vacSpeed) {
  Serial.println("[VAC] " + vacSpeed);
  vaccumSpeed = map(vacSpeed, 0, 100, 1000, 1600);
  esc1.writeMicroseconds(vaccumSpeed);
  Serial.print("[Vacuum Updated] Speed: "); Serial.println(vaccumSpeed);
}

void processMotorSpeed(int motSpeed) {
  Serial.println("[MOT] " + motSpeed);
  motorSpeed = map(motSpeed, 0, 100, 0, 120);
  baseSpeed = motorSpeed;
  Serial.print("[Motor Updated] Speed: "); Serial.println(baseSpeed);
}

bool isNumeric(String str) {
  for (unsigned int i = 0; i < str.length(); i++) {
    if (!isDigit(str[i])) return false;
  }
  return true;
}

int extractNumber(String str) {
  String num = "";
  for (int i = 0; i < str.length(); i++) {
    if (isDigit(str[i])) {
      num += str[i];
    }
  }
  return num.toInt();
}

float readCustomCurrentSensor(int pin) {
  int rawADC = analogRead(pin);
  float voltage = (rawADC / 1023.0) * vCC;
  float current = voltage * 14.0;

  /*Serial.print("Custom Current Sensor (A13): ");
  Serial.print(current, 2);
  Serial.println(" A");*/

  return current;
}

float readStandardCurrentSensor(int pin) {
  float currentSum = 0;
  for (int i = 0; i < 1000; i++) {
    int rawADC = analogRead(pin);
    float current = 0.0264 * rawADC - 13.51;
    currentSum += current;
    delay(1);
  }
  float averageCurrent = currentSum / 1000.0;

  /*Serial.print("Standard Current Sensor (A15): ");
  Serial.print(averageCurrent, 2);
  Serial.println(" A");*/

  return averageCurrent;
}

float readVoltage(int pin, float factor, const char* label) {
  int rawADC = analogRead(pin);
  float voltage = (rawADC / 1023.0) * vCC * factor;

  /*Serial.print(label);
  Serial.print(": ");
  Serial.print(voltage, 2);
  Serial.println(" V");*/

  return voltage;
}

float calculateAndPrintPower(float current, float voltage, const char* label) {
  float power = current * voltage;

  /*Serial.print(label);
  Serial.print(": ");
  Serial.print(power, 2);
  Serial.println(" W");*/

  return power;
}

void updateYaw() {
  sensors_event_t ev;
  bno.getEvent(&ev, Adafruit_BNO055::VECTOR_EULER);
  rawYaw = ev.orientation.x;

  if (rawYaw > 180) rawYaw -= 360;
  if (rawYaw < -180) rawYaw += 360;

  yaw = rawYaw;
  if (yaw > 180) yaw -= 360;
  if (yaw < -180) yaw += 360;
}

bool checkObstacle() {
  int distance = frontSensor.read();
  if (distance > 0 && distance < obstacleThreshold) {
    Serial.print("Obstacle at: ");
    Serial.print(distance);
    Serial.println(" cm");
    return true;
  }
  return false;
}

void stopMotors() {
  analogWrite(L_PWM, 0);
  analogWrite(R_PWM, 0);
  DRV8833MotorControl(0);
  updateYaw();      
  refYaw = yaw;
}

void DRV8833MotorControl(int drvSpeed) {
  analogWrite(DRV_AIN1, 0);
  analogWrite(DRV_AIN2, drvSpeed);
  analogWrite(DRV_BIN1, 0);
  analogWrite(DRV_BIN2, drvSpeed);
  analogWrite(DRV_CIN1, 0);
  analogWrite(DRV_CIN2, drvSpeed);
}

void moveForward() {
  float err = yaw - refYaw;
  if (err > 180) err -= 360;
  if (err < -180) err += 360;

  float corr = (abs(err) < yawTolerance) ? 0 : constrain(Kp * err, -30, 30);
  int ls = constrain(baseSpeed - corr, 0, 255);
  int rs = constrain(baseSpeed + corr, 0, 255);

  digitalWrite(L_DIR, LOW); analogWrite(L_PWM, ls);
  digitalWrite(R_DIR, HIGH); analogWrite(R_PWM, rs);
}

void moveBackward() {
  float err = refYaw - yaw;
  if (err > 180) err -= 360;
  if (err < -180) err += 360;

  float corr = (abs(err) < yawTolerance) ? 0 : constrain(Kp * err, -30, 30);
  int ls = constrain(baseSpeed - corr, 0, 255);
  int rs = constrain(baseSpeed + corr, 0, 255);

  digitalWrite(L_DIR, HIGH); analogWrite(L_PWM, ls);
  digitalWrite(R_DIR, LOW); analogWrite(R_PWM, rs);
}

void rotateByAngle(float angle) {
  float target = yaw + angle;
  if (target > 180) target -= 360;
  if (target < -180) target += 360;

  while (true) {
    updateYaw();
    float diff = target - yaw;

    if (diff > 180) diff -= 360;
    if (diff < -180) diff += 360;

    if (abs(diff) < yawTolerance) break;

    int turnSpeed = 80;
    bool turnRight = diff > 0;

    digitalWrite(L_DIR, turnRight ? LOW : HIGH);
    analogWrite(L_PWM, turnSpeed);
    digitalWrite(R_DIR, turnRight ? LOW : HIGH);
    analogWrite(R_PWM, turnSpeed);

    delay(10);
  }

  stopMotors();
}

void performSPatternTurn() {
  drive(-baseSpeed, -baseSpeed, backTime);

  if (laneCount % 2 == 1)
    rotateByAngle(90);  // Right
  else
    rotateByAngle(-90); // Left

  drive(baseSpeed, baseSpeed, diameterShiftTime);
  delay(settleDelay);

  if (laneCount % 2 == 1)
    rotateByAngle(90);
  else
    rotateByAngle(-90);
}

void drive(int leftSpeed, int rightSpeed, int duration) {
  digitalWrite(L_DIR, leftSpeed >= 0 ? LOW : HIGH);
  analogWrite(L_PWM, abs(leftSpeed));
  digitalWrite(R_DIR, rightSpeed >= 0 ? HIGH : LOW);
  analogWrite(R_PWM, abs(rightSpeed));
  delay(duration);
  analogWrite(L_PWM, 0);
  analogWrite(R_PWM, 0);
}
