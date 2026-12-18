// ESP32-DevKitC V4 UDP remote: the pot on GPIO34 sets the brightness of the blue LED on an ESP32 DevKit V1 over Wi-Fi (UDP),
// BOOT makes it blink, and every 5 s a PING asks the DevKit V1 how it is. The DevKit V1 runs ESP32_UDP_Receiver.
// Type a level (0 .. 100) or BLINK in the serial monitor to send it too.
// The Engineering Projects - www.TheEngineeringProjects.com
//
// Board:  Tools > Board > TEP Boards for Proteus > ESP32-DevKitC V4 (TEP Proteus)   (or the real "ESP32 Dev Module")
// Wiring: pot (10k): one end to 3V3, the other to GND, the wiper to GPIO34 (an ADC1 input: it works with Wi-Fi on)
// Messages (UDP port 4210): "DIM 0..100", "BLINK", "PING"; the answers: "OK DIM 40", "OK BLINK", "PONG up 12 s, -45 dBm"
// In Proteus the boards get their addresses from the router by their part number: U1 = 192.168.1.101, U2 = 192.168.1.102.

#include <WiFi.h>
#include <WiFiUdp.h>

const char *ssid = "TEP-WiFi";
const char *password = "12345678";
IPAddress receiverIp(192, 168, 1, 102);   // the ESP32 DevKit V1 (U2)
const uint16_t PORT = 4210;
const int POT_PIN = 34;
const int BOOT_PIN = 0;

WiFiUDP udp;
int potLevel = -1;                        // the pot's last level sent
int dimLevel = -1;                        // the last DIM sent (pot or monitor)
bool answered = false;                    // it got its OK (UDP may lose a datagram: it is sent again)
unsigned long lastPot = 0, lastPing = 0;
volatile bool bootPressed = false;

void IRAM_ATTR onBoot() {
  bootPressed = true;
}

void send(const String &msg) {
  if (msg.startsWith("DIM ")) { dimLevel = msg.substring(4).toInt(); answered = false; }
  udp.beginPacket(receiverIp, PORT);
  udp.print(msg);
  udp.endPacket();
  Serial.print("Sent: ");
  Serial.println(msg);
}

void setup() {
  Serial.begin(115200);
  pinMode(BOOT_PIN, INPUT_PULLUP);
  attachInterrupt(digitalPinToInterrupt(BOOT_PIN), onBoot, FALLING);
  Serial.println("ESP32-DevKitC V4 UDP remote");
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
  Serial.print("Remote for ");
  Serial.print(receiverIp);
  Serial.printf(":%u\n", PORT);
}

void loop() {
  if (millis() - lastPot >= 200) {             // the pot: send when it moved by 2 % or more
    lastPot = millis();
    int level = (analogRead(POT_PIN) * 100L + 2047) / 4095;   // 0 .. 100 %
    if (potLevel < 0 || abs(level - potLevel) >= 2) {
      potLevel = level;
      send("DIM " + String(level));
    }
  }
  if (bootPressed) {
    bootPressed = false;
    send("BLINK");
  }
  if (Serial.available()) {                    // the serial monitor: a level 0 .. 100, or BLINK
    String line = Serial.readStringUntil('\n');
    line.trim();
    if (line.equalsIgnoreCase("BLINK")) send("BLINK");
    else if (line.length()) send("DIM " + String(constrain(line.toInt(), 0, 100)));
  }
  if (millis() - lastPing >= 5000) {
    lastPing = millis();
    if (!answered && dimLevel >= 0) send("DIM " + String(dimLevel));     // no OK yet: again
    send("PING");
  }
  int size = udp.parsePacket();
  if (size > 0) {
    char buf[64];
    int n = udp.read(buf, sizeof buf - 1);
    buf[n > 0 ? n : 0] = 0;
    Serial.print("From ");
    Serial.print(udp.remoteIP());
    Serial.print(": ");
    Serial.println(buf);
    if (strncmp(buf, "OK DIM", 6) == 0) answered = true;
  }
}
