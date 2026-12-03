#include <OneWire.h>
#include <DallasTemperature.h>
#include <DHT.h>
#include <avr/wdt.h>

// ============================================================
// PIN DEFINITIONS
// ============================================================

// pH Sensor
#define PH_PIN A0

// TDS Sensor
#define TDS_PIN A1

// DS18B20 Water Temperature
#define DS18B20_PIN 2

// DHT22 Air Temperature + Humidity
#define DHT_PIN 7
#define DHT_TYPE DHT22

// Ultrasonic Sensor
#define TRIG_PIN 3
#define ECHO_PIN 4

// TDS Relays
#define TDS_VCC_RELAY 8
#define TDS_GND_RELAY 9


// ============================================================
// DHT22
// ============================================================

DHT dht(DHT_PIN, DHT_TYPE);

float dhtTemperature = NAN;
float dhtHumidity = NAN;

// DHT22 correction multipliers
const float DHT_HUMIDITY_MULTIPLIER = 27.25;   // 66.0 / 2.40
const float DHT_TEMPERATURE_MULTIPLIER = 0.3444; // 30.0 / 83.40


// ============================================================
// DS18B20
// ============================================================

OneWire oneWire(DS18B20_PIN);
DallasTemperature sensors(&oneWire);

float initialWaterTemperature = -127.0;


// ============================================================
// ULTRASONIC SETTINGS
// ============================================================

const float containerHeight = 37.5 ;
const float maxWaterLevel = 25.0;


// ============================================================
// pH SETTINGS
// ============================================================

const int PH_READINGS = 3;

float phValues[PH_READINGS];
int phCount = 0;

// pH calibration
const float PH_SLOPE = -5.2714;
const float PH_INTERCEPT = 29.6211;


// ============================================================
// TDS SETTINGS
// ============================================================

const int TDS_READINGS = 3;

float tdsValues[TDS_READINGS];
int tdsCount = 0;

const float TDS_FACTOR = 0.3507;
const float MAX_TDS = 3000.0;

const unsigned long TDS_SETTLE_TIME = 300;

const int SAMPLE_COUNT = 20;
const int SAMPLE_DELAY = 10;


// ============================================================
// TIMING
// ============================================================

const unsigned long READING_INTERVAL = 10000;


// ============================================================
// STATE MACHINE
// ============================================================

enum State {
  PH_PHASE,
  TDS_PHASE,
  DONE
};

State currentState = PH_PHASE;

unsigned long lastReadingTime = 0;
unsigned long phaseStartTime = 0;

bool tdsSettled = false;


// ============================================================
// FUNCTION DECLARATIONS
// ============================================================

float readPH();
float readTDS();
float readWaterLevel();

void readDHT22();

void finishCycle();
void restartArduino();


// ============================================================
// SETUP
// ============================================================

void setup() {

  // Disable watchdog after reset
  MCUSR = 0;
  wdt_disable();

  // ----------------------------------------------------------
  // SERIAL
  // ----------------------------------------------------------

  Serial.begin(115200);

  delay(1000);

  Serial.println();
  Serial.println("==========================================");
  Serial.println(" HydroSmart Arduino Controller");
  Serial.println("==========================================");

  Serial.println();
  Serial.println("NEW SENSOR CYCLE / INITIALIZATION");
  Serial.println("==========================================");


  // ==========================================================
  // DHT22 INITIALIZATION
  // ==========================================================

  Serial.println();
  Serial.println("[0A] Initializing DHT22...");

  dht.begin();

  delay(2000);

  readDHT22();


  // ==========================================================
  // DS18B20 INITIALIZATION
  // ==========================================================

  Serial.println();
  Serial.println("[0B] Initializing DS18B20 FIRST...");

  sensors.begin();

  Serial.print("DS18B20 devices detected: ");
  Serial.println(sensors.getDeviceCount());

  delay(100);

  // Read DS18B20 exactly like the working initialization test
  sensors.requestTemperatures();

  float waterTemperature =
    sensors.getTempCByIndex(0);

  // Store the successful initialization reading
  initialWaterTemperature = waterTemperature;

  Serial.print("Initial water temperature: ");
  Serial.print(waterTemperature, 2);
  Serial.println(" °C");

  if (waterTemperature == DEVICE_DISCONNECTED_C ||
      waterTemperature <= -100.0) {

    Serial.println(
      "DS18B20: ERROR - disconnected or read failed"
    );

  } else {

    Serial.println("DS18B20: OK");
  }


  // ==========================================================
  // PIN INITIALIZATION
  // ==========================================================

  pinMode(TDS_VCC_RELAY, OUTPUT);
  pinMode(TDS_GND_RELAY, OUTPUT);

  // Relays OFF
  digitalWrite(TDS_VCC_RELAY, HIGH);
  digitalWrite(TDS_GND_RELAY, HIGH);

  // Ultrasonic
  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);

  digitalWrite(TRIG_PIN, LOW);


  // ==========================================================
  // RESET SENSOR COUNTERS
  // ==========================================================

  phCount = 0;
  tdsCount = 0;
  tdsSettled = false;


  // ==========================================================
  // START pH
  // ==========================================================

  Serial.println();
  Serial.println("[1] Starting pH readings...");

  currentState = PH_PHASE;

  // First pH reading immediately
  lastReadingTime =
    millis() - READING_INTERVAL;
}


// ============================================================
// MAIN LOOP
// ============================================================

void loop() {

  unsigned long currentTime = millis();


  // ==========================================================
  // pH PHASE
  // ==========================================================

  if (currentState == PH_PHASE) {

    if (currentTime - lastReadingTime >=
        READING_INTERVAL) {

      lastReadingTime = currentTime;

      if (phCount < PH_READINGS) {

        float ph = readPH();

        phValues[phCount] = ph;
        phCount++;

        Serial.print("pH reading ");
        Serial.print(phCount);
        Serial.print(": ");
        Serial.println(ph, 2);


        // ----------------------------------------------------
        // Read DHT22 during the pH phase
        // ----------------------------------------------------

        readDHT22();


        // After 3 pH readings
        if (phCount >= PH_READINGS) {

          Serial.println();
          Serial.println("pH readings complete.");

          // Turn TDS relays ON
          digitalWrite(TDS_VCC_RELAY, LOW);
          digitalWrite(TDS_GND_RELAY, LOW);

          Serial.println("TDS relays ON");

          tdsSettled = false;
          phaseStartTime = millis();

          currentState = TDS_PHASE;
        }
      }
    }
  }


  // ==========================================================
  // TDS PHASE
  // ==========================================================

  else if (currentState == TDS_PHASE) {

    // --------------------------------------------------------
    // TDS settling
    // --------------------------------------------------------

    if (!tdsSettled) {

      if (millis() - phaseStartTime >=
          TDS_SETTLE_TIME) {

        tdsSettled = true;

        // First TDS reading immediately
        lastReadingTime =
          millis() - READING_INTERVAL;

        Serial.println();
        Serial.println("TDS settled.");
        Serial.println("Starting TDS readings...");
      }
    }


    // --------------------------------------------------------
    // TDS readings
    // --------------------------------------------------------

    else {

      if (millis() - lastReadingTime >=
          READING_INTERVAL) {

        lastReadingTime = millis();

        if (tdsCount < TDS_READINGS) {

          float tds = readTDS();

          tdsValues[tdsCount] = tds;
          tdsCount++;

          Serial.print("TDS reading ");
          Serial.print(tdsCount);
          Serial.print(": ");
          Serial.print(tds, 2);
          Serial.println(" ppm");


          // Read DHT22 again
          readDHT22();


          // After 3 TDS readings
          if (tdsCount >= TDS_READINGS) {

            currentState = DONE;
          }
        }
      }
    }
  }


  // ==========================================================
  // DONE
  // ==========================================================

  else if (currentState == DONE) {

    finishCycle();
  }
}


// ============================================================
// READ DHT22
// ============================================================

void readDHT22() {

  float humidity = dht.readHumidity();
  float temperature = dht.readTemperature();


  // ----------------------------------------------------------
  // Check for failed reading
  // ----------------------------------------------------------

  if (isnan(humidity) || isnan(temperature)) {

    Serial.println("DHT22 read failed!");

    // Keep previous valid values
    return;
  }


  // ----------------------------------------------------------
  // Store valid values
  // ----------------------------------------------------------

  // Humidity: corrected with multiplier, clamped to a valid 0-100% range
  dhtHumidity = constrain(humidity * DHT_HUMIDITY_MULTIPLIER, 0.0, 100.0);
  dhtTemperature = temperature * DHT_TEMPERATURE_MULTIPLIER;


  // ----------------------------------------------------------
  // Display reading
  // ----------------------------------------------------------

  Serial.print("DHT22 Temperature: ");
  Serial.print(dhtTemperature, 1);

  Serial.print(" °C | Humidity: ");
  Serial.print(dhtHumidity, 1);

  Serial.println(" %");
}


// ============================================================
// READ pH
// ============================================================

float readPH() {

  long totalADC = 0;

  for (int i = 0; i < SAMPLE_COUNT; i++) {

    totalADC += analogRead(PH_PIN);

    delay(SAMPLE_DELAY);
  }

  float averageADC =
    totalADC / (float)SAMPLE_COUNT;

  float voltage =
    averageADC * (4.60 / 1023.0);

  float phValue =
    (PH_SLOPE * voltage) + PH_INTERCEPT;


  Serial.print("pH ADC: ");
  Serial.print(averageADC, 1);

  Serial.print(" | Voltage: ");
  Serial.print(voltage, 3);

  Serial.print(" V | pH: ");
  Serial.println(phValue, 2);


  return phValue;
}


// ============================================================
// READ TDS
// ============================================================

float readTDS() {

  long totalADC = 0;

  for (int i = 0; i < SAMPLE_COUNT; i++) {

    totalADC += analogRead(TDS_PIN);

    delay(SAMPLE_DELAY);
  }

  float averageADC =
    totalADC / (float)SAMPLE_COUNT;

  float voltage =
    averageADC * (4.40 / 1023.0);


  // Temperature compensation
  // Using approximately 29°C water temperature
  float compensationCoefficient =
    1.0 + 0.02 * (29.0 - 25.0);

  float compensationVoltage =
    voltage / compensationCoefficient;


  // RAW TDS VALUE
  float rawTDS =
    ((133.42 * pow(compensationVoltage, 3)
     - 255.86 * pow(compensationVoltage, 2)
     + 857.39 * compensationVoltage)
    * 0.5) * TDS_FACTOR;


  Serial.print("TDS ADC: ");
  Serial.print(averageADC, 1);

  Serial.print(" | Voltage: ");
  Serial.print(voltage, 3);

  Serial.print(" V | RawTDS: ");
  Serial.print(rawTDS, 2);

  Serial.println(" ppm");


  // Reject abnormal values
  if (rawTDS > MAX_TDS ||
      rawTDS < 0) {

    Serial.println(
      "TDS value rejected as abnormal."
    );


    // Use previous valid TDS reading
    if (tdsCount > 0) {
      return tdsValues[tdsCount - 1];
    }

    return 0;
  }


  return rawTDS;
}


// ============================================================
// READ WATER LEVEL
// ============================================================

float readWaterLevel() {

  digitalWrite(TRIG_PIN, LOW);

  delayMicroseconds(2);

  digitalWrite(TRIG_PIN, HIGH);

  delayMicroseconds(10);

  digitalWrite(TRIG_PIN, LOW);


  unsigned long duration =
    pulseIn(ECHO_PIN, HIGH, 30000);


  if (duration == 0) {

    Serial.println("Water Level: ERROR");

    return -1.0;
  }


  float distance =
    duration * 0.0343 / 2.0;


  float waterLevel =
    containerHeight - distance;


  if (waterLevel < 0) {
    waterLevel = 0;
  }


  Serial.print("Water Level: ");
  Serial.print(waterLevel, 2);

  Serial.println(" cm");


  return waterLevel;
}


// ============================================================
// FINISH SENSOR CYCLE
// ============================================================

void finishCycle() {

  Serial.println();
  Serial.println("==========================================");
  Serial.println("FINISHING SENSOR CYCLE");
  Serial.println("==========================================");


  // ==========================================================
  // TURN TDS RELAYS OFF
  // ==========================================================

  digitalWrite(TDS_VCC_RELAY, HIGH);
  digitalWrite(TDS_GND_RELAY, HIGH);

  Serial.println("TDS relays OFF");

  delay(500);


  // ==========================================================
  // pH AVERAGE
  // ==========================================================

  float phAverage = 0;


  if (phCount >= 3) {

    // Average readings 2 and 3
    phAverage =
      (phValues[1] + phValues[2]) / 2.0;

  } else {

    for (int i = 0; i < phCount; i++) {

      phAverage += phValues[i];
    }

    if (phCount > 0) {

      phAverage /= phCount;
    }
  }


  // ==========================================================
  // TDS AVERAGE
  // ==========================================================

  float tdsAverage = 0;


  if (tdsCount > 0) {

    // Use first TDS reading
    tdsAverage = tdsValues[0];
  }


  // ==========================================================
  // WATER LEVEL
  // ==========================================================

  float waterLevel =
    readWaterLevel();


  // ==========================================================
  // WATER TEMPERATURE
  //
  // IMPORTANT:
  // This is the temperature captured during initialization.
  // We do NOT read the DS18B20 again here.
  // ==========================================================

  float waterTemperature =
    initialWaterTemperature;


  // ==========================================================
  // FINAL SENSOR DATA
  // ==========================================================

  Serial.println();
  Serial.println("==========================================");
  Serial.println("FINAL SENSOR DATA");
  Serial.println("==========================================");


  Serial.print("pH: ");
  Serial.println(phAverage, 2);


  Serial.print("TDS: ");
  Serial.print(tdsAverage, 2);
  Serial.println(" ppm");


  Serial.print("Water Temperature: ");
  Serial.print(waterTemperature, 2);
  Serial.println(" °C");


  Serial.print("Water Level: ");
  Serial.print(waterLevel, 2);
  Serial.println(" cm");


  Serial.print("DHT22 Temperature: ");

  if (isnan(dhtTemperature)) {
    Serial.println("ERROR");
  } else {
    Serial.print(dhtTemperature, 1);
    Serial.println(" °C");
  }


  Serial.print("DHT22 Humidity: ");

  if (isnan(dhtHumidity)) {
    Serial.println("ERROR");
  } else {
    Serial.print(dhtHumidity, 1);
    Serial.println(" %");
  }


  Serial.println("==========================================");


  // ==========================================================
  // SEND DATA TO RASPBERRY PI
  //
  // FORMAT:
  //
  // DATA,pH,TDS,WaterTemp,WaterLevel,DHTTemp,DHTHumidity
  //
  // ==========================================================

  Serial.print("DATA,");

  Serial.print(phAverage, 2);
  Serial.print(",");

  Serial.print(tdsAverage, 2);
  Serial.print(",");

  Serial.print(waterTemperature, 2);
  Serial.print(",");

  Serial.print(waterLevel, 2);
  Serial.print(",");


  // DHT22 temperature
  if (isnan(dhtTemperature)) {
    Serial.print(-999.0, 1);
  } else {
    Serial.print(dhtTemperature, 1);
  }

  Serial.print(",");


  // DHT22 humidity (calibrated)
  if (isnan(dhtHumidity)) {
    Serial.println(-999.0, 1);
  } else {
    Serial.println(dhtHumidity, 1);
  }


  Serial.println();

  // Make sure everything is transmitted
  Serial.flush();

  delay(500);


  // ==========================================================
  // RESTART ARDUINO
  // ==========================================================

  Serial.println("Restarting Arduino...");
  Serial.flush();

  delay(100);

  restartArduino();
}


// ============================================================
// RESTART ARDUINO USING WATCHDOG
// ============================================================

void restartArduino() {

  wdt_enable(WDTO_15MS);

  while (true) {
    // Wait for watchdog reset
  }
}
