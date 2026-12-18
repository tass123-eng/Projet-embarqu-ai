
#include <Wire.h>
#include <BH1750.h>
#include <DHT.h>

// ==========================================
// SERIAL INGESTION CONFIGURATION
// ==========================================

// Set this to a registered plant UUID.
const char* PLANT_ID = "fa992c22-dc52-470b-b328-1d3f8d394ffa";

// ==========================================
// UART CONFIGURATION
// ==========================================

#define BRIDGE_BAUD 9600
#define ESP32_RX2 16
#define ESP32_TX2 17

// ==========================================
// SENSOR PINS
// ==========================================

#define PH_PIN 34
#define TDS_PIN 35

#define TRIG_PIN 33
#define ECHO_PIN 5

#define SDA_PIN 21
#define SCL_PIN 22

#define DHT_PIN 32
#define DHT_TYPE DHT22

#define DS18B20_PIN 19

#define TDS_MAX_VOLTAGE 2.3

const unsigned long echoTimeoutUs = 30000UL;

// ==========================================
// SENSOR OBJECTS
// ==========================================

BH1750 lightMeter;
DHT dht(DHT_PIN, DHT_TYPE);

bool bh1750Available = false;
byte bh1750Address = 0;

int raw_temp;
float waterTemperature = -1;

unsigned long int avgValue;
int buf[10], temp;


// ==========================================
// BH1750 DETECTION
// ==========================================

byte findBH1750()
{
  byte addresses[] = {0x23, 0x5C};

  for (byte i = 0; i < 2; i++)
  {
    Wire.beginTransmission(addresses[i]);

    if (Wire.endTransmission() == 0)
      return addresses[i];
  }

  return 0;
}


// ==========================================
// DS18B20 FUNCTIONS
// ==========================================

bool ds18b20_start()
{
  digitalWrite(DS18B20_PIN, LOW);
  pinMode(DS18B20_PIN, OUTPUT);
  delayMicroseconds(500);

  pinMode(DS18B20_PIN, INPUT);
  delayMicroseconds(100);

  if (!digitalRead(DS18B20_PIN))
  {
    delayMicroseconds(400);
    return true;
  }

  return false;
}

void ds18b20_write_bit(bool value)
{
  digitalWrite(DS18B20_PIN, LOW);
  pinMode(DS18B20_PIN, OUTPUT);
  delayMicroseconds(2);

  digitalWrite(DS18B20_PIN, value);
  delayMicroseconds(80);

  pinMode(DS18B20_PIN, INPUT);
  delayMicroseconds(2);
}

void ds18b20_write_byte(byte value)
{
  for (byte i = 0; i < 8; i++)
    ds18b20_write_bit(bitRead(value, i));
}

bool ds18b20_read_bit()
{
  digitalWrite(DS18B20_PIN, LOW);
  pinMode(DS18B20_PIN, OUTPUT);
  delayMicroseconds(2);

  pinMode(DS18B20_PIN, INPUT);
  delayMicroseconds(5);

  bool value = digitalRead(DS18B20_PIN);

  delayMicroseconds(100);

  return value;
}

byte ds18b20_read_byte()
{
  byte value = 0;

  for (byte i = 0; i < 8; i++)
    bitWrite(value, i, ds18b20_read_bit());

  return value;
}

bool ds18b20_read(int *raw_temp_value)
{
  if (!ds18b20_start())
    return false;

  ds18b20_write_byte(0xCC);
  ds18b20_write_byte(0x44);

  unsigned long startTime = millis();

  while (ds18b20_read_bit() == 0)
  {
    if (millis() - startTime > 1000)
      return false;
  }

  if (!ds18b20_start())
    return false;

  ds18b20_write_byte(0xCC);
  ds18b20_write_byte(0xBE);

  byte lowByte = ds18b20_read_byte();
  byte highByte = ds18b20_read_byte();

  *raw_temp_value =
      (int16_t)((highByte << 8) | lowByte);

  return true;
}


// ==========================================
// GENERATE AND SEND JSON
// ==========================================

void formatJsonValue(char* buffer, size_t bufferSize, float value)
{
  snprintf(buffer, bufferSize, value == -1 ? "null" : "%.2f", value);
}

void sendSensorJSON(
  float ph,
  float tds,
  float waterLevel,
  float light,
  float airTemp,
  float humidity,
  float waterTemp
)
{
  char temperatureJson[16];
  char humidityJson[16];
  char waterTemperatureJson[16];
  char waterLevelJson[16];
  char lightJson[16];
  char json[384];

  formatJsonValue(temperatureJson, sizeof(temperatureJson), airTemp);
  formatJsonValue(humidityJson, sizeof(humidityJson), humidity);
  formatJsonValue(waterTemperatureJson, sizeof(waterTemperatureJson), waterTemp);
  formatJsonValue(waterLevelJson, sizeof(waterLevelJson), waterLevel);
  formatJsonValue(lightJson, sizeof(lightJson), light);

  snprintf(
    json,
    sizeof(json),
    "{\"plant_id\":\"%s\",\"temperature\":%s,\"humidity\":%s,"
    "\"water_temperature\":%s,\"water_level\":%s,"
    "\"ph\":%.2f,\"tds\":%.2f,\"light\":%s}",
    PLANT_ID,
    temperatureJson,
    humidityJson,
    waterTemperatureJson,
    waterLevelJson,
    ph,
    tds,
    lightJson
  );

  // Keep the UART bridge JSON-only for existing Proteus serial consumers.
  Serial.println(json);
  Serial2.println(json);
}


// ==========================================
// SETUP
// ==========================================

void setup()
{
  Serial.begin(9600);

  Serial2.begin(
    BRIDGE_BAUD,
    SERIAL_8N1,
    ESP32_RX2,
    ESP32_TX2
  );

  analogReadResolution(12);

  pinMode(PH_PIN, INPUT);
  pinMode(TDS_PIN, INPUT);

  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);

  pinMode(DS18B20_PIN, INPUT);

  digitalWrite(TRIG_PIN, LOW);

  dht.begin();

  Wire.begin(SDA_PIN, SCL_PIN);
  Wire.setClock(100000);

  bh1750Address = findBH1750();

  if (bh1750Address != 0)
  {
    bh1750Available = lightMeter.begin(
      BH1750::CONTINUOUS_HIGH_RES_MODE,
      bh1750Address,
      &Wire
    );
  }
}


// ==========================================
// MAIN LOOP
// ==========================================

void loop()
{
  // ----------------------------------------
  // PH SENSOR
  // ----------------------------------------

  for (int i = 0; i < 10; i++)
  {
    buf[i] = analogRead(PH_PIN);
    delay(10);
  }

  for (int i = 0; i < 9; i++)
  {
    for (int j = i + 1; j < 10; j++)
    {
      if (buf[i] > buf[j])
      {
        temp = buf[i];
        buf[i] = buf[j];
        buf[j] = temp;
      }
    }
  }

  avgValue = 0;

  for (int i = 2; i < 8; i++)
    avgValue += buf[i];

  float phVoltage =
      (float)avgValue * 3.3 / 4095.0 / 6.0;

  float phValue = 3.5 * phVoltage;


  // ----------------------------------------
  // TDS SENSOR
  // ----------------------------------------

  int tdsAnalog = analogRead(TDS_PIN);

  float tdsVoltage =
      (tdsAnalog * 3.3) / 4095.0;

  float tdsValue =
      (tdsVoltage * 1000.0) / TDS_MAX_VOLTAGE;


  // ----------------------------------------
  // ULTRASONIC SENSOR
  // ----------------------------------------

  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);

  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);

  digitalWrite(TRIG_PIN, LOW);

  unsigned long durationUs =
      pulseIn(ECHO_PIN, HIGH, echoTimeoutUs);

  float distanceCm = -1;

  if (durationUs != 0)
    distanceCm = durationUs / 58.0f;


  // ----------------------------------------
  // BH1750
  // ----------------------------------------

  float luxValue = -1;

  if (bh1750Available)
  {
    luxValue = lightMeter.readLightLevel();

    if (isnan(luxValue) || luxValue < 0)
      luxValue = -1;
  }


  // ----------------------------------------
  // DHT22
  // ----------------------------------------

  float airTemperature = dht.readTemperature();
  float airHumidity = dht.readHumidity();

  if (isnan(airTemperature) || isnan(airHumidity))
  {
    airTemperature = -1;
    airHumidity = -1;
  }


  // ----------------------------------------
  // DS18B20
  // ----------------------------------------

  float currentWaterTemperature = -1;

  if (ds18b20_read(&raw_temp))
  {
    waterTemperature = (float)raw_temp / 16.0;
    currentWaterTemperature = waterTemperature;
  }


  // ----------------------------------------
  // PRINT AND TRANSMIT JSON ONLY
  // ----------------------------------------

  sendSensorJSON(
    phValue,
    tdsValue,
    distanceCm,
    luxValue,
    airTemperature,
    airHumidity,
    currentWaterTemperature
  );

  delay(2500);
}
