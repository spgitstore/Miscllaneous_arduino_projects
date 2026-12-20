// Mux select line pins (change to match your wiring)
const int S0 = 22;
const int S1 = 23;
const int S2 = 24;
const int S3 = 25;

const long holdTime = 1000; // 10 seconds in milliseconds

void setup() {
  pinMode(S0, OUTPUT);
  pinMode(S1, OUTPUT);
  pinMode(S2, OUTPUT);
  pinMode(S3, OUTPUT);

  Serial.begin(9600);
}

void setMuxChannel(int channel) {
  // channel is 0-15; convert to binary and set each select pin
  int s0State = (channel & 0x01) ? HIGH : LOW;
  int s1State = (channel & 0x02) ? HIGH : LOW;
  int s2State = (channel & 0x04) ? HIGH : LOW;
  int s3State = (channel & 0x08) ? HIGH : LOW;

  digitalWrite(S0, s0State);
  digitalWrite(S1, s1State);
  digitalWrite(S2, s2State);
  digitalWrite(S3, s3State);

  // Print which select lines are active for this channel
  Serial.print("Channel: ");
  Serial.print(channel);
  Serial.print("  |  S0: ");
  Serial.print(s0State == HIGH ? "HIGH" : "LOW");
  Serial.print("  S1: ");
  Serial.print(s1State == HIGH ? "HIGH" : "LOW");
  Serial.print("  S2: ");
  Serial.print(s2State == HIGH ? "HIGH" : "LOW");
  Serial.print("  S3: ");
  Serial.println(s3State == HIGH ? "HIGH" : "LOW");
}

void loop() {
  for (int channel = 0; channel < 16; channel++) {
    setMuxChannel(channel);
    delay(holdTime);
  }
}