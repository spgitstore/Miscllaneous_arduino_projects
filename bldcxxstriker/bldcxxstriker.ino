#include <Servo.h>

// Output Pins
#define MOTOR_PIN 9
#define REVERSE_PIN 13
#define SERVO_LEFT_PIN 5
#define SERVO_RIGHT_PIN 6

// Input PWM Pins
#define INPUT_THROTTLE_PIN 3
#define INPUT_STEERING_PIN 10

// Signal Constraints
#define MAX_SIGNAL 2000
#define MIN_SIGNAL 1000
#define DB_HIGH 1520  // Deadband Upper
#define DB_LOW 1400   // Deadband Lower

Servo motor, servoLeft, servoRight;

void setup() {
  Serial.begin(9600);

  // Initialize Input Pins
  pinMode(INPUT_THROTTLE_PIN, INPUT);
  pinMode(INPUT_STEERING_PIN, INPUT);
  
  // Attach Output Hardware
  motor.attach(MOTOR_PIN);
  servoLeft.attach(SERVO_LEFT_PIN);
  servoRight.attach(SERVO_RIGHT_PIN);
  pinMode(REVERSE_PIN, OUTPUT);

  // Initial Safety State
  motor.writeMicroseconds(MIN_SIGNAL);
  servoLeft.write(90);
  servoRight.write(90);
  digitalWrite(REVERSE_PIN, LOW);

  Serial.println("Direct PWM Control Ready. Monitoring Pins 3 and 10...");
}

void loop() {
  // Read the PWM pulse width in microseconds (timeout after 30ms)
  long pwmThrottle = pulseIn(INPUT_THROTTLE_PIN, HIGH, 30000);
  long pwmSteering = pulseIn(INPUT_STEERING_PIN, HIGH, 30000);

  // --- THROTTLE & REVERSE LOGIC ---
  if (pwmThrottle > DB_HIGH) {
    // Forward Mode
    digitalWrite(REVERSE_PIN, LOW);
    int motorOut = map(pwmThrottle, DB_HIGH, 2000, MIN_SIGNAL, MAX_SIGNAL);
    motor.writeMicroseconds(constrain(motorOut, MIN_SIGNAL, MAX_SIGNAL));
  } 
  else if (pwmThrottle < DB_LOW && pwmThrottle > 500) { 
    // Reverse Mode (Checks > 500 to ensure signal exists)
    digitalWrite(REVERSE_PIN, HIGH);
    // As input decreases from 1480 to 1000, output increases from 1000 to 2000
    int motorOut = map(pwmThrottle, DB_LOW, 1000, MIN_SIGNAL, MAX_SIGNAL);
    motor.writeMicroseconds(constrain(motorOut, MIN_SIGNAL, MAX_SIGNAL));
  } 
  else {
    // Deadband / No Signal
    motor.writeMicroseconds(MIN_SIGNAL);
    digitalWrite(REVERSE_PIN, LOW);
  }

  // --- STEERING LOGIC ---
  if (pwmSteering > DB_HIGH) {
    // Turn Right
    int rightAngle = map(pwmSteering, DB_HIGH, 2000, 90, 180);
    servoRight.write(constrain(rightAngle, 90, 180));
    servoLeft.write(90); // Keep other servo centered
  } 
  else if (pwmSteering < DB_LOW && pwmSteering > 500) {
    // Turn Left
    int leftAngle = map(pwmSteering, DB_LOW, 1000, 90, 0);
    servoLeft.write(constrain(leftAngle, 0, 90));
    servoRight.write(90); // Keep other servo centered
  } 
  else {
    // Center both
    servoLeft.write(90);
    servoRight.write(90);
  }

  // Optional Debugging
  
  Serial.print("T: "); Serial.print(pwmThrottle);
  Serial.print(" | S: "); Serial.println(pwmSteering);
  
}