#include <Wire.h>
#include <Adafruit_Sensor.h>
#include <Adafruit_BNO055.h>
#include <utility/imumaths.h>
#include <Ultrasonic.h>

// --- Base Motor Pins ---
#define L_PWM 2
#define L_DIR 42
#define R_PWM 12
#define R_DIR 44 

// --- DRV8833 Motor Pins ---
#define DRV_AIN1 4
#define DRV_AIN2 5
#define DRV_BIN1 6
#define DRV_BIN2 7

const int currentSensorPin1 = A13;  // Custom current sensor: 1V = 14A
const int currentSensorPin2 = A15;  // Standard sensor: ACS-like (0.0264 * ADC - 13.51)

const int voltageSensorPin1 = A12;  // Custom voltage divider
const int voltageSensorPin2 = A14;  // Standard voltage divider

const float vCC = 5.00;  // Arduino analog reference voltage (5V)
const float customVoltageFactor = 2.28;    // Calibrated based on multimeter
const float standardVoltageFactor = 4.67;  // Calibrated based on multimeter


//  Ultrasonic Sensor 
Ultrasonic frontSensor(53, 46);  // Trigger, Echo
const int obstacleThreshold = 20; // in cm

// Motion Control
const int baseSpeed = 80;
const float Kp = 1.2;
const float yawTolerance = 1.0;

//  Timing Constants 
const int backTime = 160;          // Backward duration
const int diameterShiftTime = 2600; // Move forward by robot diameter
const int settleDelay = 200;       // Pause before realigning

// -BNO055 Sensor 
Adafruit_BNO055 bno = Adafruit_BNO055(55);
float rawYaw = 0, yaw = 0, refYaw = 0;

int laneCount = 1;
int drvSpeed = 30;

void setup() {
  Serial.begin(115200);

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

  updateYaw();
  refYaw = yaw;

  // DRV8833 Motor Control
  // Motor A Forward
  analogWrite(DRV_AIN1, 0);
  analogWrite(DRV_AIN2, drvSpeed);

  // Motor B Forward
  analogWrite(DRV_BIN1, 0);
  analogWrite(DRV_BIN2, drvSpeed);
}

void loop() {
  updateYaw();

  Serial.print("Raw Yaw: "); Serial.print(rawYaw, 2);
  Serial.print(" | Adjusted Yaw: "); Serial.println(yaw, 2);

  if (checkObstacle()) {
    Serial.println("Obstacle detected → Performing S-pattern");
    performSPatternTurn();
    laneCount++;
    refYaw = yaw;
  } else {
    moveForward();
  }

  delay(100);
}

// Yaw Update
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

//  Obstacle Detection 
bool checkObstacle() {
  long distance = frontSensor.read();
  if (distance > 0 && distance < obstacleThreshold) {
    Serial.print("Obstacle at: ");
    Serial.print(distance);
    Serial.println(" cm");
    return true;
  }
  return false;
}

//  Forward Motion 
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

// Precise Turn 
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

  analogWrite(L_PWM, 0);
  analogWrite(R_PWM, 0);
}

// S Pattern Turn ---------------------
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

// --------------------- Timed Drive ---------------------
void drive(int leftSpeed, int rightSpeed, int duration) {
  digitalWrite(L_DIR, leftSpeed >= 0 ? LOW : HIGH);
  analogWrite(L_PWM, abs(leftSpeed));
  digitalWrite(R_DIR, rightSpeed >= 0 ? HIGH : LOW);
  analogWrite(R_PWM, abs(rightSpeed));
  delay(duration);
  analogWrite(L_PWM, 0);
  analogWrite(R_PWM, 0);
}

// current calculations 

