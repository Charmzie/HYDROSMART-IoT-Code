#include <OneWire.h>
#include <DallasTemperature.h>

#define DS18B20_PIN 2

OneWire oneWire(DS18B20_PIN);
DallasTemperature sensors(&oneWire);

void setup() {
  Serial.begin(115200);

  sensors.begin();

  Serial.println("DS18B20 WATER TEMPERATURE TEST");

  Serial.print("Devices detected: ");
  Serial.println(sensors.getDeviceCount());
}

void loop() {
  sensors.requestTemperatures();

  float waterTemperature =
    sensors.getTempCByIndex(0);

  if (waterTemperature == DEVICE_DISCONNECTED_C ||
      waterTemperature <= -100.0) {

    Serial.println("DS18B20 ERROR: Sensor disconnected!");

  } else {

    Serial.print("Water Temperature: ");
    Serial.print(waterTemperature, 2);
    Serial.println(" °C");
  }

  delay(1000);
}