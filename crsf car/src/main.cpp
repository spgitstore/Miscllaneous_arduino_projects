#include <Arduino.h>
#include <HardwareSerial.h>

// --- UART & CRSF PINS ---
#define RXD2 16
#define TXD2 17
#define CRSF_SYNC 0xC8
#define CRSF_MAX_PACKET_LEN 64
#define CRSF_TYPE_CHANNELS 0x16

// --- BTS7960 PIN DEFINITIONS (ESP32) ---
struct MotorDriver {
  int rpwmPin;    // Forward PWM
  int lpwmPin;    // Reverse PWM
  int r_en;       // Right Enable (Connect to 3.3V or a GPIO)
  int l_en;       // Left Enable  (Connect to 3.3V or a GPIO)
  int chanForward;
  int chanReverse;
};

// ESP32 Pins for BTS7960
const MotorDriver LEFT_MOTOR  = {18, 19, 21, 21, 0, 1}; // RPWM, LPWM, EN pins, LEDC channels
const MotorDriver RIGHT_MOTOR = {25, 26, 27, 27, 2, 3}; 

// --- CONSTANTS ---
const int PWM_FREQ = 5000;
const int PWM_RES  = 8;   
const int PWM_MAX  = 255;

const int CRSF_MIN = 172;
const int CRSF_MID = 992;
const int CRSF_MAX = 1811;
const int CRSF_DEADZONE = 30;

const float MIN_RAMP_RATE = 100.0;
const float MAX_RAMP_RATE = 1000.0;

// --- GLOBALS ---
uint16_t channels[16];
uint8_t serialBuffer[CRSF_MAX_PACKET_LEN];
int targetLeftSpeed = 0, targetRightSpeed = 0;
float currentLeftSpeed = 0.0, currentRightSpeed = 0.0;
unsigned long lastTick = 0;
bool hasSignal = false;
unsigned long lastSignalTime = 0;

void initMotor(const MotorDriver &motor) {
  pinMode(motor.r_en, OUTPUT);
  pinMode(motor.l_en, OUTPUT);
  digitalWrite(motor.r_en, HIGH); // Keep driver enabled
  digitalWrite(motor.l_en, HIGH);

  ledcSetup(motor.chanForward, PWM_FREQ, PWM_RES);
  ledcSetup(motor.chanReverse, PWM_FREQ, PWM_RES);
  ledcAttachPin(motor.rpwmPin, motor.chanForward);
  ledcAttachPin(motor.lpwmPin, motor.chanReverse);
}

void setMotor(const MotorDriver &motor, int speed) {
  speed = constrain(speed, -PWM_MAX, PWM_MAX);
  if (speed >= 0) {
    ledcWrite(motor.chanForward, speed);
    ledcWrite(motor.chanReverse, 0);
  } else {
    ledcWrite(motor.chanForward, 0);
    ledcWrite(motor.chanReverse, -speed);
  }
}

int mapCRSF(int val) {
  if (abs(val - CRSF_MID) < CRSF_DEADZONE) return 0;
  return map(val, CRSF_MIN, CRSF_MAX, -PWM_MAX, PWM_MAX);
}

void setup() {
  Serial.begin(115200);
  Serial2.begin(420000, SERIAL_8N1, RXD2, TXD2);
  
  initMotor(LEFT_MOTOR);
  initMotor(RIGHT_MOTOR);
  
  lastTick = millis();
}

void loop() {
  // 1. READ UART CRSF DATA
  while (Serial2.available()) {
    uint8_t firstByte = Serial2.read();
    if (firstByte == CRSF_SYNC) {
      uint8_t len = Serial2.read();
      if (len > CRSF_MAX_PACKET_LEN || len < 2) continue;
      Serial2.readBytes(serialBuffer, len);

      if (serialBuffer[0] == CRSF_TYPE_CHANNELS) {
        uint8_t* p = serialBuffer + 1;
        channels[0] = (p[0] | p[1] << 8) & 0x07FF;         // CH1: Throttle
        channels[1] = (p[1] >> 3 | p[2] << 5) & 0x07FF;    // CH2: Steering
        channels[2] = (p[2] >> 6 | p[3] << 2 | p[4] << 10) & 0x07FF; // CH3: Pot
        
        hasSignal = true;
        lastSignalTime = millis();
      }
    }
  }

  // 2. FAILSAFE
  if (millis() - lastSignalTime > 500) hasSignal = false;

  // 3. MOTOR LOGIC
  int speedLimit = map(constrain(channels[2], CRSF_MIN, CRSF_MAX), CRSF_MIN, CRSF_MAX, 0, PWM_MAX);
  float currentRampRate = map(speedLimit, 0, PWM_MAX, MIN_RAMP_RATE, MAX_RAMP_RATE);

  int throttle = mapCRSF(channels[0]); 
  int steer    = mapCRSF(channels[1]); 

  if (hasSignal) {
    // Reversed Steering Logic
    targetLeftSpeed  = constrain(throttle - steer, -speedLimit, speedLimit);
    targetRightSpeed = constrain(throttle + steer, -speedLimit, speedLimit);
  } else {
    targetLeftSpeed = 0;
    targetRightSpeed = 0;
  }

  // 4. RAMPING
  unsigned long now = millis();
  float dt = (now - lastTick) / 1000.0f;
  lastTick = now;
  if (dt > 0.1f) dt = 0.1f;

  auto applyRamping = [&](float &current, int target) {
    if (target == 0) { current = 0; return; } 
    float step = currentRampRate * dt;
    if (current < target) current = min((float)target, current + step);
    else if (current > target) current = max((float)target, current - step);
  };

  applyRamping(currentLeftSpeed, targetLeftSpeed);
  applyRamping(currentRightSpeed, targetRightSpeed);

  // 5. DRIVE
  setMotor(LEFT_MOTOR, (int)currentLeftSpeed);
  setMotor(RIGHT_MOTOR, (int)currentRightSpeed);

  // 6. DEBUG
  static unsigned long lastPrint = 0;
  if (millis() - lastPrint > 100) {
    lastPrint = millis();
    Serial.printf("CH1:%d CH2:%d | L_OUT:%d R_OUT:%d\n", channels[0], channels[1], (int)currentLeftSpeed, (int)currentRightSpeed);
  }
}