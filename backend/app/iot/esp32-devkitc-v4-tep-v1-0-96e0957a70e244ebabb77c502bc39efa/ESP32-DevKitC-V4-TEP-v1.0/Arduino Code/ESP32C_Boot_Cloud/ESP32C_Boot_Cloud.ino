// ESP32-DevKitC V4: Wi-Fi scan, NTP clock and uploads to a ThingSpeak-style server - every 20 s and when you press BOOT.
// The DevKitC V4 has no user LED; its BOOT button is GPIO0 (a header pin too), read here with an interrupt.
// The Engineering Projects - www.TheEngineeringProjects.com
//
// Board:  Tools > Board > TEP Boards for Proteus > ESP32-DevKitC V4 (TEP Proteus)   (or the real "ESP32 Dev Module")
// Wiring: nothing - the board alone (BOOT is on the board)
// In Proteus: the uploads go to the virtual internet host (the panel's CLOUD tab shows them); on a real board put your
// ThingSpeak Write API Key in apiKey.

#include <WiFi.h>
#include <HTTPClient.h>
#include <time.h>

const char *ssid = "TEP-WiFi";
const char *password = "12345678";
const char *apiKey = "TEPDEMOKEY";
const int BOOT_PIN = 0;
const unsigned long UPLOAD_EVERY = 20000;   // ThingSpeak takes one update per 15 s

volatile unsigned int bootPresses = 0;
unsigned int pressesSeen = 0;
unsigned long lastUpload = 0, lastClock = 0;
unsigned int uploads = 0;
bool waitingUpload = false;

void IRAM_ATTR onBoot() {
  bootPresses++;
}

void printClock() {
  struct tm now;
  if (!getLocalTime(&now)) { Serial.println("Clock: no NTP time yet"); return; }   // waits up to 5 s
  Serial.printf("Clock %02d:%02d:%02d  RSSI %d dBm\n", now.tm_hour, now.tm_min, now.tm_sec, (int)WiFi.RSSI());
}

void upload(const char *why) {
  if (WiFi.status() != WL_CONNECTED) { Serial.println("Upload skipped: not on Wi-Fi"); return; }
  HTTPClient http;
  String url = "http://api.thingspeak.com/update?api_key=";
  url += apiKey;
  url += "&field1=";
  url += bootPresses;
  url += "&field2=";
  url += String(temperatureRead(), 1);
  http.begin(url);
  int code = http.GET();
  ++uploads;
  lastUpload = millis();
  Serial.printf("Upload %u (%s): ", uploads, why);
  if (code == 200) {
    String body = http.getString();
    if (body == "0") Serial.println("refused (less than 15 s)");
    else Serial.println("stored as entry " + body);
  } else {
    Serial.printf("HTTP error %d\n", code);
  }
  http.end();
}

void setup() {
  Serial.begin(115200);
  pinMode(BOOT_PIN, INPUT_PULLUP);
  attachInterrupt(digitalPinToInterrupt(BOOT_PIN), onBoot, FALLING);
  Serial.println("ESP32-DevKitC V4: BOOT button + cloud");
  WiFi.mode(WIFI_STA);
  int n = WiFi.scanNetworks();
  Serial.printf("Scan: %d network%s\n", n, n == 1 ? "" : "s");
  for (int i = 0; i < n; ++i) Serial.printf("  %s  %d dBm  channel %d\n", WiFi.SSID(i).c_str(), (int)WiFi.RSSI(i), (int)WiFi.channel(i));
  Serial.print("Connecting to ");
  Serial.print(ssid);
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println();
  Serial.print("IP address: ");
  Serial.println(WiFi.localIP());
  configTime(5 * 3600, 0, "pool.ntp.org");     // UTC+5 (PKT): change for your time zone
  printClock();
  upload("start");
}

void loop() {
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("Wi-Fi lost, joining again ...");
    while (WiFi.status() != WL_CONNECTED) delay(500);
    Serial.print("Back on Wi-Fi: ");
    Serial.println(WiFi.localIP());
  }
  unsigned int presses = bootPresses;
  if (presses != pressesSeen) {
    pressesSeen = presses;
    Serial.printf("BOOT pressed (%u)\n", presses);
    waitingUpload = true;
  }
  if (waitingUpload && millis() - lastUpload >= 15000) {
    waitingUpload = false;
    upload("BOOT");
  }
  if (millis() - lastUpload >= UPLOAD_EVERY) upload("timer");
  if (millis() - lastClock >= 10000) {
    lastClock = millis();
    printClock();
  }
}
