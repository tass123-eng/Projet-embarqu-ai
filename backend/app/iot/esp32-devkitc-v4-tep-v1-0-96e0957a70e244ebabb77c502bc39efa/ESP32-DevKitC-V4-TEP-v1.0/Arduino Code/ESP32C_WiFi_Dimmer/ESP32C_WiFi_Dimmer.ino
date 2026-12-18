// ESP32-DevKitC V4 Wi-Fi dimmer: an LED on GPIO15 dimmed with the LEDC PWM from a phone, a touch pad (T0 = GPIO4) that
// switches it on and off, and the BOOT button (GPIO0) that turns it off.
// The Engineering Projects - www.TheEngineeringProjects.com
//
// Board:  Tools > Board > TEP Boards for Proteus > ESP32-DevKitC V4 (TEP Proteus)   (or the real "ESP32 Dev Module")
// Wiring: GPIO15 to a 220R, the 220R to the LED's anode, its cathode to GND
//         GPIO4 = touch pad T0 (a wire or a pad to touch; in Proteus: TOUCH on the panel's Pins page)
// Pages:  /                     the page: brightness, the links OFF 25 % 50 % 75 % 100 %, the touch pad
//         /set?level=50         0 .. 100
// In Proteus: the board's panel has a phone (Wi-Fi page, OPEN ESP32 PAGE).

#include <WiFi.h>
#include <WebServer.h>
#include <ESPmDNS.h>

const char *ssid = "TEP-WiFi";
const char *password = "12345678";
const int LED_PIN = 15;
const int TOUCH_PIN = T0;            // GPIO4
const int BOOT_PIN = 0;
const int TOUCH_LIMIT = 30;          // below = a finger on the pad

WebServer server(80);
int level = 0;                       // 0 .. 100 %
int lastOn = 50;                     // the touch pad switches back to this
bool touchedWas = false;
volatile bool bootPressed = false;

void IRAM_ATTR onBoot() {
  bootPressed = true;
}

void setLevel(int percent, const char *why) {
  level = constrain(percent, 0, 100);
  if (level > 0) lastOn = level;
  ledcWrite(LED_PIN, level * 255 / 100);
  Serial.printf("LED %d %% (%s)\n", level, why);
}

void sendPage() {
  String html = F("<html><head><title>ESP32 Dimmer</title></head><body><h1>ESP32-DevKitC V4</h1><p>LED on GPIO15: <b>");
  html += level;
  html += F(" %</b></p><p><a href=\"/set?level=0\">OFF</a> <a href=\"/set?level=25\">25 %</a> <a href=\"/set?level=50\">50 %</a></p>");
  html += F("<p><a href=\"/set?level=75\">75 %</a> <a href=\"/set?level=100\">100 %</a></p><p>Touch pad T0: ");
  html += touchRead(TOUCH_PIN);
  html += F("</p><p>Chip ");
  html += String(temperatureRead(), 1);
  html += F(" C, RSSI ");
  html += WiFi.RSSI();
  html += F(" dBm</p></body></html>");
  server.send(200, "text/html", html);
}

void handleRoot() {
  Serial.print("GET / from ");
  Serial.println(server.client().remoteIP());
  sendPage();
}

void handleSet() {
  if (!server.hasArg("level")) { server.send(400, "text/plain", "level=0..100"); return; }
  setLevel(server.arg("level").toInt(), "phone");
  sendPage();
}

void setup() {
  Serial.begin(115200);
  ledcAttach(LED_PIN, 5000, 8);      // 5 kHz, 8 bits (Arduino-ESP32 3.x; 2.x: ledcSetup + ledcAttachPin)
  pinMode(BOOT_PIN, INPUT_PULLUP);
  attachInterrupt(digitalPinToInterrupt(BOOT_PIN), onBoot, FALLING);
  setLevel(0, "start");
  Serial.println("ESP32-DevKitC V4 Wi-Fi dimmer");
  Serial.print("Connecting to ");
  Serial.print(ssid);
  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println();
  Serial.print("IP address: ");
  Serial.println(WiFi.localIP());
  if (MDNS.begin("dimmer")) Serial.println("mDNS: http://dimmer.local");
  server.on("/", handleRoot);
  server.on("/set", handleSet);
  server.begin();
  Serial.println("HTTP server started: /  /set?level=0..100");
}

void loop() {
  server.handleClient();
  static unsigned long lastTouch = 0;
  if (millis() - lastTouch >= 100) {
    lastTouch = millis();
    bool touched = touchRead(TOUCH_PIN) < TOUCH_LIMIT;
    if (touched && !touchedWas) setLevel(level ? 0 : lastOn, "touch");
    touchedWas = touched;
  }
  if (bootPressed) {
    bootPressed = false;
    setLevel(0, "BOOT");
  }
}
