// =============================================================================
// L298N ARCADE DRIVE - CH1: Throttle (Pins 5,6,7 & 10,11,12)
// CH2: Steering (Differential mixing for Left/Right)
// =============================================================================

// --- L298N Pin Definitions ---
const int ENA = 5;  const int IN1 = 6;  const int IN2 = 7;  // Motor Group A (Left)
const int ENB = 10; const int IN3 = 11; const int IN4 = 12; // Motor Group B (Right)

// --- Interrupt PWM variables ---
volatile unsigned long pulseStart1 = 0, pulseWidth1 = 1500;
volatile unsigned long pulseStart2 = 0, pulseWidth2 = 1500;
volatile unsigned long lastSignalTime1 = 0, lastSignalTime2 = 0;

// --- PWM signal specs ---
const int pwmMin = 1000, pwmCenter = 1500, pwmMax = 2000;
const int deadband = 35; // Prevents motor "humming" at center
const unsigned long timeout = 300; // Failsafe timeout
const int MIN_PWM = 70;  // Minimum power to move L298N motors

// --- Smoothed values ---
float smoothThrottle = 0, smoothSteer = 0;
const float alpha = 0.15f; // Smoothing factor

void setup() {
  pinMode(ENA, OUTPUT); pinMode(IN1, OUTPUT); pinMode(IN2, OUTPUT);
  pinMode(ENB, OUTPUT); pinMode(IN3, OUTPUT); pinMode(IN4, OUTPUT);
  
  stopMotors();

  // Pixhawk 3.3V Safe Inputs
  pinMode(2, INPUT); 
  pinMode(3, INPUT); 

  attachInterrupt(digitalPinToInterrupt(2), pwmInput1Change, CHANGE);
  attachInterrupt(digitalPinToInterrupt(3), pwmInput2Change, CHANGE);

  Serial.begin(115200);
}

void loop() {
  unsigned long ch1, ch2, sig1, sig2;
  unsigned long now = millis();

  // ATOMIC COPY
  noInterrupts();
  ch1 = pulseWidth1; ch2 = pulseWidth2;
  sig1 = lastSignalTime1; sig2 = lastSignalTime2;
  interrupts();

  // 1. Map CH1 to Throttle (-255 to 255) and CH2 to Steering (-255 to 255)
  int targetThrottle = (now - sig1 < timeout) ? mapPulseToSpeed(ch1) : 0;
  int targetSteer    = (now - sig2 < timeout) ? mapPulseToSpeed(ch2) : 0;

  // 2. Smoothing
  smoothThrottle = (alpha * targetThrottle) + (1.0f - alpha) * smoothThrottle;
  smoothSteer    = (alpha * targetSteer)    + (1.0f - alpha) * smoothSteer;

  // 3. Arcade Mixing
  // Forward/Backward (CH1) affects both motors equally.
  // Steering (CH2) creates the difference between them to turn.
  int leftMotorSpeed  = constrain((int)(smoothThrottle + smoothSteer), -255, 255);
  int rightMotorSpeed = constrain((int)(smoothThrottle - smoothSteer), -255, 255);

  // 4. Drive L298N Hardware
  driveMotorA(leftMotorSpeed);   // Pins 5, 6, 7
  driveMotorB(rightMotorSpeed);  // Pins 10, 11, 12

  delay(20);
}

// Motor A (Left) Logic
void driveMotorA(int speed) {
  if (abs(speed) < 5) {
    digitalWrite(IN1, LOW); digitalWrite(IN2, LOW);
    analogWrite(ENA, 0);
  } else {
    int pwmOut = map(abs(speed), 0, 255, MIN_PWM, 255);
    digitalWrite(IN1, speed > 0 ? HIGH : LOW);
    digitalWrite(IN2, speed > 0 ? LOW : HIGH);
    analogWrite(ENA, pwmOut);
  }
}

// Motor B (Right) Logic
void driveMotorB(int speed) {
  if (abs(speed) < 5) {
    digitalWrite(IN3, LOW); digitalWrite(IN4, LOW);
    analogWrite(ENB, 0);
  } else {
    int pwmOut = map(abs(speed), 0, 255, MIN_PWM, 255);
    digitalWrite(IN3, speed > 0 ? HIGH : LOW);
    digitalWrite(IN4, speed > 0 ? LOW : HIGH);
    analogWrite(ENB, pwmOut);
  }
}

void stopMotors() {
  digitalWrite(IN1, LOW); digitalWrite(IN2, LOW); analogWrite(ENA, 0);
  digitalWrite(IN3, LOW); digitalWrite(IN4, LOW); analogWrite(ENB, 0);
}

int mapPulseToSpeed(unsigned long pulse) {
  long p = constrain((long)pulse, (long)pwmMin, (long)pwmMax);
  if (p > (pwmCenter + deadband)) return map(p, pwmCenter + deadband, pwmMax, 0, 255);
  if (p < (pwmCenter - deadband)) return map(p, pwmMin, pwmCenter - deadband, -255, 0);
  return 0;
}

// ISRs - Measure PWM Precisely
void pwmInput1Change() {
  if (digitalRead(2) == HIGH) pulseStart1 = micros();
  else {
    pulseWidth1 = micros() - pulseStart1;
    lastSignalTime1 = millis();
  }
}

void pwmInput2Change() {
  if (digitalRead(3) == HIGH) pulseStart2 = micros();
  else {
    pulseWidth2 = micros() - pulseStart2;
    lastSignalTime2 = millis();
  }
}