TEP Boards for Proteus 1.1.0 - Arduino IDE add-on
=================================================
The Engineering Projects - www.TheEngineeringProjects.com

What it is
----------
A board package for the Arduino IDE (1.8.x and 2.x) that compiles your ESP32 sketches for the TEP ESP32 boards in Proteus 8
(the ESP32 DevKit V1 and ESP32-DevKitC V4 libraries for Proteus). Proteus has no ESP32 (Xtensa) processor model, so the TEP board runs your sketch
on a hidden ATmega2560 at 16 MHz, and the board model (TEPNET.DLL) gives it the ESP32's pins, Wi-Fi and the rest. This add-on
is the matching core: GPIO numbers as on the ESP32, analogRead 0-4095, ledc PWM on any pin, attachInterrupt on any pin, and
the WiFi, WebServer, HTTPClient, ESPmDNS, Preferences and ESP32Servo libraries with the Arduino-ESP32 API.
It does not make a real ESP32 binary: for a real board use Espressif's "ESP32 Dev Module" (the same sketch compiles there).

Install
-------
1. The Arduino AVR Boards platform must be installed (it comes with the Arduino IDE 1.8.x; in IDE 2.x install
   "Arduino AVR Boards" from the Boards Manager once) - this add-on uses its compiler.
2. Copy the folder "hardware" (with tep\avr inside) into your sketchbook folder, normally
   Documents\Arduino   -  the result: Documents\Arduino\hardware\tep\avr\boards.txt
3. Restart the Arduino IDE.
4. Tools > Board > TEP Boards for Proteus > the board you placed in Proteus:
   ESP32 DevKit V1 (TEP Proteus) or ESP32-DevKitC V4 (TEP Proteus).

Compile for Proteus
-------------------
Sketch > Export Compiled Binary (Ctrl+Alt+S). The IDE writes Sketch.ino.hex next to the sketch (IDE 2.x: in the "build"
folder). In Proteus double-click the ESP32 board and set Program File to that .hex. Upload is not used.

What works / limits
-------------------
Works: digital pins, analogRead (12-bit), analogWrite / ledc PWM, attachInterrupt, Serial (TX0 / RX0, the board's monitor),
Serial2 (GPIO17 / GPIO16), Wire (GPIO21 / GPIO22), SPI (GPIO18 / 19 / 23 / 5), EEPROM / Preferences, touchRead, temperatureRead, DAC
(GPIO25 / GPIO26), WiFi station (begin, status, localIP, RSSI, scan), WiFiClient / WiFiServer / WiFiUDP, WebServer, HTTPClient
(http), ESPmDNS (name.local), configTime / getLocalTime (NTP), ESP.restart, deep sleep (as a restart).
Limits: 16 MHz, 8 KB RAM, 256 KB flash; int is 16 bits (use long / int32_t for big numbers); no FreeRTOS tasks (xTaskCreate is
not available; vTaskDelay = delay), no Bluetooth / BLE, no ESP-IDF, no real TLS (https:// and WiFiClientSecure reach the
virtual internet host without encryption), no soft AP (WiFi.softAP returns false).

Licences
--------
cores\tep32, libraries\EEPROM, libraries\SPI, libraries\Wire and the variant are modified copies of the Arduino AVR core 1.8.6
(https://github.com/arduino/ArduinoCore-avr/tree/1.8.6): GNU Lesser General Public License 2.1 (LICENSE-LGPL-2.1.txt). The
files we changed say so in their headers. libraries\WiFi, WebServer, HTTPClient, ESPmDNS, Preferences, ESP32Servo, Servo and
the files tep32_link.*, esp32-hal*, Esp.* are ours: MIT licence (LICENSE-MIT.txt). Not made or endorsed by Espressif or Arduino.

Boards
------
ESP32 DevKit V1 (30 pins): LED_BUILTIN = 2 (the blue LED); GPIO0 is the BOOT button only.
ESP32-DevKitC V4 (38 pins): no user LED (LED_BUILTIN is not defined); GPIO0 is a header pin and the BOOT button pulls it
LOW; GPIO6 .. 11 (CLK, SD0 .. SD3, CMD) belong to the module's flash and are not usable.

Versions
--------
1.1.0 (19 Oct 2026): the ESP32-DevKitC V4 board.
1.0.0 (19 Oct 2026): the ESP32 DevKit V1 board.
