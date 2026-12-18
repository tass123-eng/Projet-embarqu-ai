// ESP32 DevKit V1 UDP receiver: its blue LED (GPIO2) dims as the ESP32-DevKitC V4 remote says (ESP32C_UDP_Remote), blinks on
// BLINK and answers PING with its up time and Wi-Fi signal.
// The Engineering Projects - www.TheEngineeringProjects.com
//
// Board:  Tools > Board > TEP Boards for Proteus > ESP32 DevKit V1 (TEP Proteus)   (or the real "DOIT ESP32 DEVKIT V1")
// Wiring: nothing - the blue LED is on the board (GPIO2)
// Messages (UDP port 4210): "DIM 0..100", "BLINK", "PING"; the answers go back to the sender.

#include <WiFi.h>
#include <WiFiUdp.h>

const char *ssid = "TEP-WiFi";
const char *password = "12345678";
const uint16_t PORT = 4210;
const int BLUE_LED = 2;

WiFiUDP udp;
int level = 0;

void answer(const String &msg) {
  udp.beginPacket(udp.remoteIP(), udp.remotePort());
  udp.print(msg);
  udp.endPacket();
}

void setBlue(int percent) {
  level = constrain(percent, 0, 100);
  ledcWrite(BLUE_LED, level * 255 / 100);
}

void setup() {
  Serial.begin(115200);
  ledcAttach(BLUE_LED, 5000, 8);     // 5 kHz, 8 bits (Arduino-ESP32 3.x; 2.x: ledcSetup + ledcAttachPin)
  setBlue(0);
  Serial.println("ESP32 DevKit V1 UDP receiver");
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
  udp.begin(PORT);
  Serial.printf("Listening on UDP port %u\n", PORT);
}

void loop() {
  int size = udp.parsePacket();
  if (size <= 0) return;
  char buf[64];
  int n = udp.read(buf, sizeof buf - 1);
  buf[n > 0 ? n : 0] = 0;
  String msg = buf;
  Serial.print("From ");
  Serial.print(udp.remoteIP());
  Serial.print(": ");
  Serial.println(msg);
  if (msg.startsWith("DIM ")) {
    setBlue(msg.substring(4).toInt());
    answer("OK DIM " + String(level));
  } else if (msg == "BLINK") {
    int was = level;
    for (int i = 0; i < 3; ++i) { setBlue(100); delay(150); setBlue(0); delay(150); }
    setBlue(was);
    answer("OK BLINK");
  } else if (msg == "PING") {
    answer("PONG up " + String(millis() / 1000) + " s, " + String(WiFi.RSSI()) + " dBm");
  } else {
    answer("? " + msg);
  }
}
