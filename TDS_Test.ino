#define TDS_PIN A1

#define TDS_VCC_RELAY 8
#define TDS_GND_RELAY 9

const float TDS_FACTOR = 0.3507;

void setup() {
  Serial.begin(115200);

  pinMode(TDS_VCC_RELAY, OUTPUT);
  pinMode(TDS_GND_RELAY, OUTPUT);

  // Turn TDS relays ON (active LOW)
  digitalWrite(TDS_VCC_RELAY, LOW);
  digitalWrite(TDS_GND_RELAY, LOW);

  Serial.println("TDS SENSOR TEST");

  delay(300);
}

void loop() {
  int adcValue = analogRead(TDS_PIN);

  float voltage = adcValue * (4.40 / 1023.0);

  // Temperature compensation using 29°C
  float compensationCoefficient =
    1.0 + 0.02 * (29.0 - 25.0);

  float compensationVoltage =
    voltage / compensationCoefficient;

  float tdsValue =
    ((133.42 * pow(compensationVoltage, 3)
    - 255.86 * pow(compensationVoltage, 2)
    + 857.39 * compensationVoltage)
    * 0.5) * TDS_FACTOR;

  Serial.print("ADC: ");
  Serial.print(adcValue);

  Serial.print(" | Voltage: ");
  Serial.print(voltage, 3);

  Serial.print(" V | TDS: ");
  Serial.print(tdsValue, 2);

  Serial.println(" ppm");

  delay(1000);
}