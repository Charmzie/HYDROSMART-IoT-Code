#define PH_PIN A0

const float PH_SLOPE = -5.2714;
const float PH_INTERCEPT = 29.6211;

void setup() {
  Serial.begin(115200);
  Serial.println("pH SENSOR TEST");
}

void loop() {
  int adcValue = analogRead(PH_PIN);

  float voltage = adcValue * (4.60 / 1023.0);

  float phValue = (PH_SLOPE * voltage) + PH_INTERCEPT;

  Serial.print("ADC: ");
  Serial.print(adcValue);

  Serial.print(" | Voltage: ");
  Serial.print(voltage, 3);

  Serial.print(" V | pH: ");
  Serial.println(phValue, 2);

  delay(1000);
}