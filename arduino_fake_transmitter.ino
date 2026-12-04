float current = 0.0;

void setup() {
  Serial.begin(115200);
  Serial1.begin(9600);
}

void loop() {

  // Send value to ESP32
  Serial1.println(current, 2);

  // Print value to Arduino Serial Monitor
  Serial.print("Sending: ");
  Serial.println(current, 2);

  // Generate artificial measurements
  current += 0.5;

  if (current > 20.0) {
    current = 0.0;
  }

  delay(1000);
}