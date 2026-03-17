#include <Servo.h>
#include <Pixy2.h>

Pixy2 pixy;

// Servos
Servo doorServo;   // A1
Servo armServo;    // A0
Servo tiltServo;   // 9

// Motor pins
const int motorLeft_IN1 = 4;  
const int motorLeft_IN2 = 5;
const int motorLeft_EN  = 6;

const int motorRight_IN1 = 12;
const int motorRight_IN2 = 13;
const int motorRight_EN  = 11;

// Ultrasonic pins
const int trigPin = 3;
const int echoPin = 2;

// Servo angles
const int DOOR_CLOSED = 180;
const int DOOR_OPEN   = 0;

const int ARM_RETRACT = 180;
const int ARM_PARTIAL_EXT = 90;

const int TILT_NEUTRAL = 50;
const int TILT_GRAB_ANGLE = 100;
const int TILT_OPEN = 0;

// Flags
bool plantDetected = false;
bool plantPicked = false;
bool plantDelivered = false;

// Smooth move helper
void smoothMove(Servo &s, int targetAngle, int stepDelay = 12) {
  int current = s.read();
  if (current < targetAngle) {
    for (int a = current; a <= targetAngle; a++) {
      s.write(a);
      delay(stepDelay);
    }
  } else {
    for (int a = current; a >= targetAngle; a--) {
      s.write(a);
      delay(stepDelay);
    }
  }
}

// Motor control
void goForward(int speed = 150) {
  // Forward direction
  digitalWrite(motorLeft_IN1, HIGH);
  digitalWrite(motorLeft_IN2, LOW);
  digitalWrite(motorRight_IN1, HIGH);
  digitalWrite(motorRight_IN2, LOW);

  // Speed (0–255)
  analogWrite(motorLeft_EN, 150);
  analogWrite(motorRight_EN, 180);
}

void stopMotors() {
  digitalWrite(motorLeft_IN1, LOW);
  digitalWrite(motorLeft_IN2, LOW);
  digitalWrite(motorRight_IN1, LOW);
  digitalWrite(motorRight_IN2, LOW);

  analogWrite(motorLeft_EN, 0);
  analogWrite(motorRight_EN, 0);
}

// Ultrasonic distance
long getDistance() {
  digitalWrite(trigPin, LOW);
  delayMicroseconds(2);
  digitalWrite(trigPin, HIGH);
  delayMicroseconds(10);
  digitalWrite(trigPin, LOW);

  long dur = pulseIn(echoPin, HIGH, 30000);
  if (dur == 0) return 999;
  return dur * 0.034 / 2;
}

void setup() {
  Serial.begin(9600);
  pixy.init();
  Serial.println("Pixy initialized.");

  doorServo.attach(8);
  armServo.attach(10);
  tiltServo.attach(9);

  doorServo.write(DOOR_CLOSED);
  armServo.write(ARM_RETRACT);
  tiltServo.write(TILT_NEUTRAL);

  pinMode(motorLeft_IN1, OUTPUT);
  pinMode(motorLeft_IN2, OUTPUT);
  pinMode(motorLeft_EN, OUTPUT);

  pinMode(motorRight_IN1, OUTPUT);
  pinMode(motorRight_IN2, OUTPUT);
  pinMode(motorRight_EN, OUTPUT);

  digitalWrite(motorLeft_IN1, LOW);
  digitalWrite(motorLeft_IN2, LOW);
  digitalWrite(motorRight_IN1, LOW);
  digitalWrite(motorRight_IN2, LOW);

  pinMode(trigPin, OUTPUT);
  pinMode(echoPin, INPUT);

  Serial.println("Setup complete.");
}

void loop() {
  pixy.ccc.getBlocks();

  // ---------------- PLANT DETECTION ----------------
  if (pixy.ccc.numBlocks > 0) {
    if (!plantDetected) {
      plantDetected = true;
      Serial.println("Plant detected!");
    }
  } else {
    plantDetected = false;
  }

  // ---------------- PICK UP PLANT ----------------
  if (plantDetected && !plantPicked) {
    Serial.println("Starting grab sequence...");

    smoothMove(doorServo, DOOR_OPEN, 8);
    delay(400);

    smoothMove(tiltServo, TILT_NEUTRAL, 10);
    delay(200);

    smoothMove(armServo, ARM_PARTIAL_EXT, 10);
    delay(300);

    smoothMove(tiltServo, TILT_GRAB_ANGLE, 10);
    delay(300);

    delay(400); // hold grip

    smoothMove(armServo, ARM_RETRACT, 10);
    delay(600);

    smoothMove(doorServo, DOOR_CLOSED, 10);
    delay(400);

    plantPicked = true;
    Serial.println("Plant picked up!");
  }

  // ---------------- DRIVE TO GREENHOUSE ----------------
  if (plantPicked && !plantDelivered) {
    long distance = getDistance();
    Serial.print("Distance to greenhouse: "); Serial.println(distance);

    if (distance > 5) {
      goForward(150);
    } else {
      stopMotors();
      Serial.println("Reached greenhouse, starting drop sequence...");

      smoothMove(doorServo, DOOR_OPEN, 8);
      delay(400);

      smoothMove(armServo, ARM_PARTIAL_EXT, 10);
      delay(300);

      smoothMove(tiltServo, TILT_OPEN, 10);
      delay(300);

      smoothMove(tiltServo, TILT_GRAB_ANGLE, 10);
      delay(200);

      smoothMove(armServo, ARM_RETRACT, 10);
      delay(400);

      smoothMove(doorServo, DOOR_CLOSED, 10);
      delay(400);

      plantDelivered = true;
      Serial.println("Plant delivered!");
    }
  }
}

