// Combined EMG-Controlled Stepper Motor
// Biceps EMG (A5) -> Forward
// Triceps EMG (A0) -> Backward

#include "A4988.h"

// ---------------- Pin connections ----------------
#define dirPin 2
#define stepPin 3
#define stepper_enable_pin 4
#define SLEEP 5

#define MS1 10
#define MS2 11
#define MS3 12

// EMG Pins
#define bicepsPin A5
#define tricepsPin A0

// ---------------- Stepper settings ----------------
#define MOTOR_STEPS 200
#define MICROSTEPS 16

float motor_max_rpm = 100.0;

A4988 stepper(MOTOR_STEPS, dirPin, stepPin, SLEEP, MS1, MS2, MS3);

// ---------------- EMG averaging ----------------
const int numReadings = 10;

// Biceps averaging
int bicepsReadings[numReadings];
int bicepsIndex = 0;
long bicepsTotal = 0;
int bicepsAverage = 0;

// Triceps averaging
int tricepsReadings[nuamReadings];
int tricepsIndex = 0;
long tricepsTotal = 0;
int tricepsAverage = 0;

// Thresholds
const int BICEPS_THRESHOLD = 130; 
const int TRICEPS_THRESHOLD = 54;

// ---------------- Timing ----------------
uint32_t previous_micros_motor = 0;
uint32_t motor_interval = 100;

// ---------------- Motor state ----------------
bool motorOn = false;
int motorDirection = 0; // 1 = forward, -1 = backward

void setup() {

  Serial.begin(9600);

  // Initialize stepper
  stepper.begin(motor_max_rpm, MICROSTEPS);
  stepper.enable();
  stepper.setMicrostep(MICROSTEPS);

  pinMode(dirPin, OUTPUT);
  pinMode(stepPin, OUTPUT);
  pinMode(stepper_enable_pin, OUTPUT);

  // Disable motor initially
  digitalWrite(stepper_enable_pin, HIGH);

  // Calculate motor interval
  motor_interval =
    600UL / (MOTOR_STEPS * MICROSTEPS * motor_max_rpm);

  // Initialize arrays
  for (int i = 0; i < numReadings; i++) {
    bicepsReadings[i] = 0;
    tricepsReadings[i] = 0;
  }
}

void loop() {

  // -------- Read Biceps EMG --------
  int bicepsValue = analogRead(bicepsPin);

  bicepsTotal -= bicepsReadings[bicepsIndex];
  bicepsReadings[bicepsIndex] = bicepsValue;
  bicepsTotal += bicepsReadings[bicepsIndex];

  bicepsIndex++;
  if (bicepsIndex >= numReadings) {
    bicepsIndex = 0;
  }

  bicepsAverage = bicepsTotal / numReadings;

  // -------- Read Triceps EMG --------
  int tricepsValue = analogRead(tricepsPin);

  tricepsTotal -= tricepsReadings[tricepsIndex];
  tricepsReadings[tricepsIndex] = tricepsValue;
  tricepsTotal += tricepsReadings[tricepsIndex];

  tricepsIndex++;
  if (tricepsIndex >= numReadings) {
    tricepsIndex = 0;
  }

  tricepsAverage = tricepsTotal / numReadings;

  // -------- Motor Control Logic --------

  // Biceps controls FORWARD
  if (bicepsAverage > BICEPS_THRESHOLD &&
      bicepsAverage > tricepsAverage) {

    motorOn = true;
    motorDirection = 1;

    digitalWrite(stepper_enable_pin, LOW);
  }

  // Triceps controls BACKWARD
  else if (tricepsAverage > TRICEPS_THRESHOLD &&
           tricepsAverage < bicepsAverage) {

    motorOn = true;
    motorDirection = -1;

    digitalWrite(stepper_enable_pin, LOW);
  }

  // No strong EMG signal
  else {

    motorOn = false;

    digitalWrite(stepper_enable_pin, HIGH);
  }

  // -------- Move Motor --------
  if (motorOn) {
    stepMotor();
  }

  // -------- Serial Monitor --------
  Serial.print("Biceps Avg: ");
  Serial.print(bicepsAverage);

  Serial.print(" | Triceps Avg: ");
  Serial.print(tricepsAverage);

  Serial.print(" | Direction: ");

  if (motorDirection == 1) {
    Serial.println("FORWARD");
  }
  else if (motorDirection == -1) {
    Serial.println("BACKWARD");
  }
  else {
    Serial.println("STOP");
  }

  delay(10);
}

// ---------------- Step Motor ----------------
void stepMotor() {

  uint32_t currentMicros = micros();

  if (currentMicros - previous_micros_motor >= motor_interval) {

    previous_micros_motor = currentMicros;

    if (motorDirection == 1) {
      stepper.move(100);   // Forward
    }

    else if (motorDirection == -1) {
      stepper.move(-100);  // Backward
    }
  }
}