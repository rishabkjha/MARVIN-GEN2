// --- Front Sensor ---
#define trigFront 35
#define echoFront 34

// --- Left Sensor ---
#define trigLeft 33
#define echoLeft 32

// --- Right Sensor ---
#define trigRight 37
#define echoRight 36

// --- Back Sensor (optional use) ---
#define trigBack 31
#define echoBack 30

// --- Motor Pins (L298N) ---
// Left Motor
#define L_EN 11
#define R_EN 10
#define L_RPM 13
#define R_RPM 12
// Right Motor
#define L_EN 7
#define R_EN 6
#define L_RPM 8
#define R_RPM 9

// Distance threshold to detect wall (in cm)
int wallThreshold = 15;

void setup() {
  // Sensor pins
  pinMode(trigFront, OUTPUT); pinMode(echoFront, INPUT);
  pinMode(trigLeft, OUTPUT);  pinMode(echoLeft, INPUT);
  pinMode(trigRight, OUTPUT); pinMode(echoRight, INPUT);
  pinMode(trigBack, OUTPUT);  pinMode(echoBack, INPUT);

  // Motor control pins
  pinMode(ENA, OUTPUT); pinMode(IN1, OUTPUT); pinMode(IN2, OUTPUT);
  pinMode(ENB, OUTPUT); pinMode(IN3, OUTPUT); pinMode(IN4, OUTPUT);

  Serial.begin(9600);  // Debugging
}

void loop() {
  int frontDist = getDistance(trigFront, echoFront);
  int leftDist  = getDistance(trigLeft, echoLeft);
  int rightDist = getDistance(trigRight, echoRight);

  // If front is clear, move forward
  if (frontDist > wallThreshold) {
    moveForward();
  } 
  else {
    stopMotors(); // Stop before turning
    delay(300);

    // Check side options
    if (leftDist > wallThreshold) {
      turnLeft90();
    } 
    else if (rightDist > wallThreshold) {
      turnRight90();
    } 
    else {
      turn180();  // Rotate back if cornered
    }

    delay(300);
  }
}

// ---------- Sensor Distance Function ----------
int getDistance(int trigPin, int echoPin) {
  digitalWrite(trigPin, LOW);
  delayMicroseconds(2);
  digitalWrite(trigPin, HIGH);
  delayMicroseconds(10);
  digitalWrite(trigPin, LOW);
  long duration = pulseIn(echoPin, HIGH);
  return duration * 0.034 / 2;  // Convert to cm
}

// ---------- Movement Functions ----------
void moveForward() {
  digitalWrite(IN1, HIGH); digitalWrite(IN2, LOW); analogWrite(ENA, 150);
  digitalWrite(IN3, HIGH); digitalWrite(IN4, LOW); analogWrite(ENB, 150);
}

void stopMotors() {
  analogWrite(ENA, 0);
  analogWrite(ENB, 0);
}

// ---------- Turning Functions ----------
void turnRight90() {
  digitalWrite(IN1, HIGH); digitalWrite(IN2, LOW); analogWrite(ENA, 130);
  digitalWrite(IN3, LOW);  digitalWrite(IN4, HIGH); analogWrite(ENB, 130);
  delay(700);  // Tune this value for accurate 90° turn
  stopMotors();
}

void turnLeft90() {
  digitalWrite(IN1, LOW);  digitalWrite(IN2, HIGH); analogWrite(ENA, 130);
  digitalWrite(IN3, HIGH); digitalWrite(IN4, LOW);  analogWrite(ENB, 130);
  delay(700);  // Tune this value as needed
  stopMotors();
}

void turn180() {
  digitalWrite(IN1, HIGH); digitalWrite(IN2, LOW); analogWrite(ENA, 130);
  digitalWrite(IN3, LOW);  digitalWrite(IN4, HIGH); analogWrite(ENB, 130);
  delay(1400);  // 2x 90° turn time
  stopMotors();
}