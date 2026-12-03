#define TRIG_PIN 3
#define ECHO_PIN 4

const float containerHeight = 37.5;

void setup() {
  Serial.begin(115200);

  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);

  Serial.println("HC-SR04 ULTRASONIC TEST");
}

void loop() {

  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);

  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);

  digitalWrite(TRIG_PIN, LOW);

  unsigned long duration =
    pulseIn(ECHO_PIN, HIGH, 30000);

  if (duration == 0) {

    Serial.println("ERROR: No ultrasonic response!");

  } else {

    float distance =
      duration * 0.0343 / 2.0;

    float waterLevel =
      containerHeight - distance;

    if (waterLevel < 0) {
      waterLevel = 0;
    }

    Serial.print("Distance: ");
    Serial.print(distance, 2);
    Serial.print(" cm | Water Level: ");

    Serial.print(waterLevel, 2);
    Serial.println(" cm");
  }

  delay(1000);
}