#include <Wire.h>
#include <Adafruit_Sensor.h>
#include <Adafruit_BNO055.h>
#include <utility/imumaths.h>
#include <Ultrasonic.h>
#include <Servo.h>  // For BLDC motor control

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

// --- Additional Motors ---
#define BLDC_PWM_PIN 3   // BLDC motor via ESC
#define N20_DIR 8         // N20 direction pin
#define N20_PWM 9     // N20 PWM pin

// --- Current/Voltage Sensors ---
const int currentSensorPin1 = A13;
const int currentSensorPin2 = A15;
const int voltageSensorPin1 = A12;
const int voltageSensorPin2 = A14;

const float vCC = 5.00;
const float customVoltageFactor = 2.28;
const float standardVoltageFactor = 4.67;

// --- Ultrasonic Sensor ---
Ultrasonic frontSensor(53, 46);  // Trigger, Echo
const int obstacleThreshold = 20; // in cm

// --- Motion Control ---
const int baseSpeed = 80;
const float Kp = 1.2;
const float yawTolerance = 1.0;

// --- Timing Constants ---
const int backTime = 160;
const int diameterShiftTime = 2600;
const int settleDelay = 200;

// --- BNO055 Sensor ---
Adafruit_BNO055 bno = Adafruit_BNO055(55);
float rawYaw = 0, yaw = 0, refYaw = 0;

int laneCount = 1;
int drvSpeed = 30;

// --- Motor Objects ---
Servo bldc;  // For BLDC motor via ESC

void setup() {
  Serial.begin(115200);

  // Initialize BNO055
  if (!bno.begin()) {
    Serial.println("BNO055 not detected!");
    while (1);
  }
  bno.setExtCrystalUse(true);
  delay(1000);

  // Set Motor Pins
  pinMode(L_PWM, OUTPUT); pinMode(L_DIR, OUTPUT);
  pinMode(R_PWM, OUTPUT); pinMode(R_DIR, OUTPUT);
  pinMode(DRV_AIN1, OUTPUT); pinMode(DRV_AIN2, OUTPUT);
  pinMode(DRV_BIN1, OUTPUT); pinMode(DRV_BIN2, OUTPUT);
  pinMode(N20_DIR, OUTPUT); pinMode(N20_PWM, OUTPUT);

  // Start DRV8833 Motors Forward
  analogWrite(DRV_AIN1, 0);
  analogWrite(DRV_AIN2, drvSpeed);
  analogWrite(DRV_BIN1, 0);
  analogWrite(DRV_BIN2, drvSpeed);

  // Start BLDC Motor
  bldc.attach(BLDC_PWM_PIN);
  bldc.writeMicroseconds(1000);  // Arm ESC with min throttle
  delay(2000);                   // Wait for ESC to arm
  bldc.writeMicroseconds(1100);  // Start slow spin

  // Start N20 Motor Forward
  digitalWrite(N20_DIR, HIGH);
  analogWrite(N20_PWM, 100);  // Adjust speed as needed

  // Read initial yaw
  updateYaw();
  refYaw = yaw;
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

// --- Yaw Update ---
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

// --- Obstacle Detection ---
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

// --- Forward Motion ---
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

// --- Precise Turn ---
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

// --- S Pattern Turn ---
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

// --- Timed Drive ---
void drive(int leftSpeed, int rightSpeed, int duration) {
  digitalWrite(L_DIR, leftSpeed >= 0 ? LOW : HIGH);
  analogWrite(L_PWM, abs(leftSpeed));
  digitalWrite(R_DIR, rightSpeed >= 0 ? HIGH : LOW);
  analogWrite(R_PWM, abs(rightSpeed));
  delay(duration);
  analogWrite(L_PWM, 0);
  analogWrite(R_PWM, 0);
}
