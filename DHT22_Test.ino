#include <DHT.h>

#define DHT_PIN 7
#define DHT_TYPE DHT22

DHT dht(DHT_PIN, DHT_TYPE);

const float DHT_HUMIDITY_MULTIPLIER = 27.25;
const float DHT_TEMPERATURE_MULTIPLIER = 0.3444;

void setup() {
  Serial.begin(115200);

  dht.begin();

  Serial.println("DHT22 SENSOR TEST");

  delay(2000);
}

void loop() {
  float humidity = dht.readHumidity();
  float temperature = dht.readTemperature();

  if (isnan(humidity) || isnan(temperature)) {
    Serial.println("DHT22 reading failed!");
    delay(2000);
    return;
  }

  float correctedHumidity =
    constrain(humidity * DHT_HUMIDITY_MULTIPLIER, 0.0, 100.0);

  float correctedTemperature =
    temperature * DHT_TEMPERATURE_MULTIPLIER;

  Serial.print("Raw Humidity: ");
  Serial.print(humidity, 1);

  Serial.print(" % | Corrected Humidity: ");
  Serial.print(correctedHumidity, 1);

  Serial.print(" % | Raw Air Temperature: ");
  Serial.print(temperature, 1);

  Serial.print(" °C | Corrected Air Temperature: ");
  Serial.print(correctedTemperature, 1);

  Serial.println(" °C");

  delay(2000);
}