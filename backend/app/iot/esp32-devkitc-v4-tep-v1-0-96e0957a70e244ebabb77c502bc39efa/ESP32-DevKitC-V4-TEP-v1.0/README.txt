ESP32-DEVKITC V4 LIBRARY FOR PROTEUS - V1.0 (YOUR ESP32 SKETCH, WI-FI, UDP, PHONE PANEL)
Designed by The Engineering Projects
www.TheEngineeringProjects.com

IMPORTANT LINKS
Article (read it first - pictures, step by step, every feature explained):
  https://www.theengineeringprojects.com/2026/10/esp32-devkitc-v4-library-for-proteus.html
Report a bug or suggest a feature (our forum):
  https://www.theengineeringprojects.com/forum/category/esp32-devkitc-v4-proteus-library
The third demo pairs the DevKitC V4 with our ESP32 DevKit V1 (included) - its own
article:
  https://www.theengineeringprojects.com/2026/10/esp32-devkit-v1-library-for-proteus-v2-0.html
The built-in monitors are our TEP Serial Monitor Advance - its own article:
  https://www.theengineeringprojects.com/2026/10/serial-monitor-advance-proteus-library.html
Support us (the libraries are free):
  https://www.theengineeringprojects.com/donate

FILE STRUCTURE
ESP32-DevKitC-V4-TEP-v1.0/
|-- Proteus Library Files/
|   |-- TEPESP32DEVKITC.LIB                                    39.0 KB   the ESP32-DevKitC V4 board, to LIBRARY
|   |-- TEPESP32V1.LIB                                         36.6 KB   our ESP32 DevKit V1 V2.0 (demo 3), to LIBRARY
|-- Proteus Model Files/
|   |-- TEPNET.DLL                                             1.34 MB   the ESP32 boards + the Wi-Fi network, to MODELS
|-- Proteus Simulation/
|   |-- ESP32_UDP_Receiver.hex                                 35.7 KB   U2 of demo 3
|   |-- ESP32C_Boot_Cloud.hex                                  53.6 KB   U1 of demo 1
|   |-- ESP32C_UDP_Remote.hex                                  37.2 KB   U1 of demo 3
|   |-- ESP32C_WiFi_Dimmer.hex                                 59.5 KB   U1 of demo 2
|   |-- ESP32-DevKitC-and-DevKit-V1-UDP.pdsprj                 20.1 KB   demo 3: DevKitC + DevKit V1, UDP
|   |-- ESP32-DevKitC-V4-Board.pdsprj                          16.4 KB   demo 1: the board, BOOT + cloud
|   |-- ESP32-DevKitC-V4-WiFi-Dimmer.pdsprj                    17.7 KB   demo 2: Wi-Fi dimmer, LED GPIO15
|   |-- TEPNET.DLL                                             1.34 MB   copy of the model
|-- Arduino Code/
|   |-- ESP32_UDP_Receiver/ESP32_UDP_Receiver.ino               2.2 KB   DevKit V1 sketch
|   |-- ESP32C_Boot_Cloud/ESP32C_Boot_Cloud.ino                 3.5 KB   DevKitC V4 sketch
|   |-- ESP32C_UDP_Remote/ESP32C_UDP_Remote.ino                 3.4 KB   DevKitC V4 sketch
|   |-- ESP32C_WiFi_Dimmer/ESP32C_WiFi_Dimmer.ino               3.6 KB   DevKitC V4 sketch
|   |-- TEP Boards for Proteus/hardware/tep/avr/              462.7 KB   the Arduino IDE add-on 1.1.0 (118 files)
|-- README.txt                                                ~21.4 KB   this file
Total: 3.48 MB (unzipped). The C++ source code of the models is not included.

WHAT IS IT?
Proteus 8 has no ESP32 processor model (the ESP32's Xtensa core is not in
Proteus), so this is NOT a real ESP32 chip. It is Espressif's ESP32-DevKitC V4
board (38 pins) that runs YOUR ESP32 Arduino sketch in Proteus:
  * You write a normal ESP32 sketch (GPIO numbers, analogRead 0-4095,
    ledcWrite, attachInterrupt, touchRead, WiFi, WiFiUDP, WebServer,
    HTTPClient, ESPmDNS, configTime ...) and compile it in the Arduino IDE with
    our board package "TEP Boards for Proteus" 1.1.0 (in Arduino Code - see
    INSTALLATION).
  * Inside the board, Proteus's own ATmega2560 model runs the compiled sketch
    at 16 MHz; our model (TEPNET.DLL) wraps it: the DevKitC's 38 pins with their
    GPIO numbers, the ESP32's analog / PWM / interrupt rules, the EN and BOOT
    buttons (BOOT is GPIO0, also a header pin), the red PWR LED, the built-in
    serial monitor and the Wi-Fi radio.
  * Wi-Fi: a virtual router (TEP-WiFi, password 12345678 - the WIFISSID /
    WIFIPASS properties) with DHCP (192.168.1.101 for U1, .102 for U2 ...),
    a scan list, RSSI, mDNS names (dimmer.local), NTP time, TCP and UDP
    between all the TEP Wi-Fi parts in the design (ESP32 boards and ESP-01
    modules), and a virtual internet host that answers HTTP (any name, e.g. a
    ThingSpeak-style /update).
The board is drawn at its real proportions (54.4 x 27.9 mm, smaller than the
UNO), seen from above: the micro-USB on the left, EN and BOOT, the AMS1117,
the CP2102N, the PWR LED, the ESP32-WROOM-32E module with its PCB antenna past
the board's edge (as on the real board), and the 19 + 19 header pins with their
labels (top: 5V CMD SD3 SD2 13 GND 12 14 27 26 25 33 32 35 34 VN VP EN 3V3;
bottom: CLK SD0 SD1 15 2 0 4 16 17 5 18 19 GND 21 RX TX 22 23 GND).
The real DevKitC V4 has no user LED - neither has ours (LED_BUILTIN is not
defined for it; wire an LED to a GPIO).
TEP additions: the antenna changes colour (gold not joined, green on Wi-Fi,
orange sending, cyan receiving), the PANEL pad opens the board's panel, the
USB port opens the serial monitor.
Limits (say them before you start): 16 MHz, 8 KB of RAM, 256 KB of flash, int
is 16 bits (use long / int32_t for big numbers, and cast int32_t values to int
for printf %d), no FreeRTOS tasks, no Bluetooth / BLE, no ESP-IDF, no real
TLS, no soft AP. See MODEL SCOPE AND LIMITS.

ONE DEVICE (search "ESP32" in Pick Devices):
  ESP32 DEVKITC V4  "ESP32-DevKitC V4" V1.0 (category Microprocessor ICs > ESP32
                    Boards), prefix U, model TEPNET.DLL
  The panel (a TEP pop-up window, the look of the TEP Serial Monitor; it opens
  at Run, the PANEL pad opens it again). Tabs:
    Wi-Fi     a phone with three tabs - BROWSER (OPEN ESP32 PAGE: the phone
              opens the sketch's web page, tap its links), ROUTER (the DHCP
              list of every board and phone), CLOUD (the internet host's last
              requests); WI-FI SIGNAL GOOD / WEAK / OUT OF RANGE; the cards
              BOARD, WI-FI and TRAFFIC (connections and requests as they happen)
    Pins      the 26 GPIOs live (HIGH, LOW, PWM with its duty, interrupt,
              input, pull-up, the analog voltage) and TOUCH buttons on the
              touch pins (touchRead)
    Test      Web request test (the phone opens the page n times: connect,
              first byte, full page, bytes, HTTP code - measured) and Wi-Fi
              re-join test (the router out of range for 3 s - measured)
    Settings  theme, text size, open at Run, window size
    Help      report a bug, suggest a feature, article, updates, donate,
              forum; Copy diagnostics for a bug report
  The serial monitor (TX / RX, 115200 baud by default) has its own window with
  Monitor, Plotter and Board tabs (Board: the PWR LED, EN (RESET), BOOT, the
  pins, the analog voltages, the supply pins, the speed of the simulation).
The same TEPNET.DLL also runs the ESP32 DevKit V1 (TEPESP32V1.LIB, included for
the third demo) and the ESP-01; it replaces the TEPNET.DLL of the ESP32 DevKit
V1 package (keep only this newer one in MODELS).

TEST STATUS
V1.0: verified in Proteus 8.5 on 19 Oct 2026 (the three demo projects as
shipped, the window off-screen, posted clicks; EN and BOOT pressed with the
mouse).
What the runs showed:
  * ESP32C_Boot_Cloud: the PWR LED on, the scan found 3 networks (TEP-WiFi
    -46 dBm channel 6, Neighbour_WiFi, Guest_Network), joined TEP-WiFi in
    2.18 s (IP 192.168.1.101, MAC 24:0A:C4:00:00:01), NTP time, the first
    upload stored by the internet host ("entry 1"), the antenna orange while
    sending and cyan while receiving; OUT OF RANGE on the phone: "Wi-Fi lost",
    GOOD: joined again; EN held: the board in reset, released: it booted
    again; BOOT held: GPIO0 LOW, "BOOT pressed (1)".
  * ESP32C_WiFi_Dimmer: the phone opened the page (HTTP 200, 440 bytes); 75 %
    from the phone: the Pins page "PWM 75 % - 5.0 kHz" and 2.43 V on GPIO15;
    TOUCH on T0 (GPIO4) switched the LED off and on again; 100 %: the LED lit;
    the Web request test 3 of 3 pages (8.0 ms to connect, 56.2 ms for the full
    page).
  * DevKitC + DevKit V1 (UDP): the pot at 30 % sent "DIM 30", the DevKit V1
    answered "OK DIM 30" and its blue LED glowed dim; 100, BLINK and 60 typed
    in U1's monitor were answered at once ("OK DIM 100", "OK BLINK", "OK DIM
    60"); PING / PONG every 5 s ("PONG up 10 s, -47 dBm").
  * Speed: one board about 0.5 x real time; the two boards about 0.3 x real
    time (each hides Proteus's own ATmega2560 model).
  * The PC tests of TEP Network (the ESP-01 model, its sketches, the adapter,
    the ESP32 station with an ESP-01 in both directions) pass.

INSTALLATION (about 3 minutes)
1. Close Proteus. Extract the WHOLE ZIP to a normal folder (e.g. Desktop).
2. Copy everything in "Proteus Library Files" to the LIBRARY folder of Proteus,
   for example:
     C:\Program Files (x86)\Labcenter Electronics\Proteus 8 Professional\LIBRARY
   (on some PCs: C:\ProgramData\Labcenter Electronics\Proteus 8 Professional\
   LIBRARY - use the folder that already holds Proteus's own .LIB files).
   TEPESP32DEVKITC.LIB is the DevKitC V4; TEPESP32V1.LIB (our ESP32 DevKit V1)
   is for the third demo.
3. Copy TEPNET.DLL from "Proteus Model Files" to the MODELS folder
   (...\Proteus 8 Professional\MODELS) - replace an older TEPNET.DLL.
4. Delete TEPESP32DEVKITC.IDX and TEPESP32V1.IDX from the LIBRARY folder if
   they are there.
5. The Arduino IDE (only to compile your own sketches - the demos have their
   HEX files): copy the folder "Arduino Code\TEP Boards for Proteus\hardware"
   into your sketchbook folder (normally Documents\Arduino), so that
   Documents\Arduino\hardware\tep\avr\boards.txt exists (replace an older
   copy); restart the IDE. The Arduino AVR Boards platform must be installed
   (it comes with IDE 1.8.x; in IDE 2.x install "Arduino AVR Boards" from the
   Boards Manager once).
   Tools > Board > TEP Boards for Proteus > ESP32-DevKitC V4 (TEP Proteus).
6. Start Proteus. In Pick Devices (P) search "ESP32".

RUN THE DEMOS
Keep the .hex files and TEPNET.DLL beside the projects in "Proteus Simulation".
1. ESP32-DevKitC-V4-Board.pdsprj - the board alone, ESP32C_Boot_Cloud.hex: press
   Run. The monitor and the panel open (move them aside). The sketch scans,
   joins (the antenna turns green), sets its clock from NTP and every 20 s
   sends the BOOT presses and the chip temperature to the internet host (the
   panel's CLOUD tab). Press BOOT on the board: "BOOT pressed (1)" and an
   upload as soon as 15 s have passed since the last one. On the phone: OUT
   OF RANGE drops the Wi-Fi, GOOD brings it back. Hold EN: the board resets.
2. ESP32-DevKitC-V4-WiFi-Dimmer.pdsprj - ESP32C_WiFi_Dimmer.hex: a green LED
   with 220 ohm on GPIO15 (LEDC PWM, 5 kHz). Press Run; on the panel tap OPEN
   ESP32 PAGE: tap OFF, 25 %, 50 %, 75 % or 100 %. On the Pins page TOUCH on
   IO4 (touch pad T0) switches the LED off and on; BOOT turns it off.
3. ESP32-DevKitC-and-DevKit-V1-UDP.pdsprj - U1 the DevKitC V4
   (ESP32C_UDP_Remote.hex) with a 10k pot (RV1) on GPIO34 between its 3V3 and
   ground; U2 our ESP32 DevKit V1 (ESP32_UDP_Receiver.hex). Press Run: U1
   sends "DIM 30" (the pot) by UDP to 192.168.1.102 port 4210, U2 dims its
   blue LED and answers "OK DIM 30". Turn the pot (its arrows), or type a
   level 0 to 100 or BLINK in U1's monitor. Every 5 s U1 sends PING, U2
   answers PONG with its up time and signal.
Closed a window? The board's USB port opens the monitor, the PANEL pad the
panel.

PINS (the label on the board, the GPIO, what it can do in the simulation)
  0 (GPIO0)         the BOOT button (LOW while pressed, 10k pull-up), GPIO,
                    touch T1, ADC2
  2 4 15 13 12 14 27   GPIO, PWM, touch, ADC2 (it reads here; on a real ESP32
                    ADC2 fails while the Wi-Fi is on - use the ADC1 pins)
  32 33 34 35 VP (36) VN (39)   ADC1 (0-4095 for 0-3.3 V); 34 35 VP VN are
                    input only; 32 33 touch
  25 26             DAC (dacWrite, 0-3.3 V), ADC2, PWM
  5 18 19 23        SPI (SS, SCK, MISO, MOSI), GPIO, PWM
  21 22             Wire (SDA, SCL), GPIO, PWM
  RX / TX (3 / 1)   Serial - the board's monitor
  16 / 17           Serial2 (RX2 / TX2)
  CLK SD0 SD1 SD2 SD3 CMD (GPIO6 - 11)   the module's flash: on the header,
                    not usable (as on the real board)
  EN                reset (LOW = held in reset), the EN button
  3V3 / 5V / GND    3.3 V out (the board's regulator), 5 V, ground
attachInterrupt works on every GPIO; analogWrite / ledc PWM on every output
GPIO. The pins are 3.3 V logic in the simulation. PWM into an analog load (an
LED and its resistor): see MODEL SCOPE AND LIMITS.

THE DEMO SKETCHES (Arduino Code)
  ESP32C_Boot_Cloud       scan, Wi-Fi, NTP clock every 10 s; an HTTP GET
                          /update?api_key=...&field1=<BOOT presses>&field2=<chip
                          temperature> every 20 s and after a BOOT press
                          (attachInterrupt on GPIO0)
  ESP32C_WiFi_Dimmer      the page (/) with OFF 25 % 50 % 75 % 100 %,
                          /set?level=0..100 (ledcWrite on GPIO15), the touch
                          pad T0 toggles the LED, BOOT turns it off
  ESP32C_UDP_Remote       (DevKitC V4) the pot on GPIO34 sends DIM 0..100 by
                          UDP, BOOT sends BLINK, PING every 5 s; a level or
                          BLINK typed in the monitor is sent too
  ESP32_UDP_Receiver      (DevKit V1) UDP port 4210: DIM sets the blue LED's
                          PWM, BLINK blinks it, PING answers PONG
Commands are not case-sensitive; type them in the board's monitor and press
Enter.

PROPERTIES (double-click the board > Edit Properties)
  PROGRAM   the sketch's HEX (Arduino IDE: Sketch > Export Compiled Binary with
            the board ESP32-DevKitC V4 (TEP Proteus))
  WIFISSID  the router in range (default TEP-WiFi)
  WIFIPASS  its password (default 12345678); a sketch with another name or
            password gets WL_NO_SSID_AVAIL / WL_CONNECT_FAILED, as on the bench
  MONITOR   YES = the built-in serial monitor on TX / RX
  BAUD      the monitor's speed (115200 by default, or AUTO)
  AUTOOPEN  YES = the monitor window opens at Run (the demos: YES)
  TIME      the clock NTP gives the sketch: PC (the PC's clock) or a fixed
            start time YYYY-MM-DD HH:MM:SS in UTC
Every run starts again from the properties. The IP address follows the part's
number: U1 192.168.1.101, U2 .102 ... (ESP-01 modules too) - give every Wi-Fi
part its own number.

LINKS.INI (OPTIONAL)
The Help page cards open web pages. To point them somewhere else without a new
DLL, put a text file named links.ini next to TEPNET.DLL with lines KEY=URL,
for example:
  ARTICLE=https://www.theengineeringprojects.com/...
Keys: WEBSITE, FORUM, BUG_REPORT, FEATURE_REQUEST, ARTICLE, USER_GUIDE,
UPDATE_CHECK, DONATE. Only http:// and https:// links are used; lines starting
with # are comments.

TROUBLESHOOTING
* Nothing happens at Run / "the sketch's core is link version ...": the HEX was
  not built with TEP Boards for Proteus (a plain Arduino Mega or a real ESP32
  binary does not run here) - select ESP32-DevKitC V4 (TEP Proteus) and export
  the binary again.
* "LED_BUILTIN was not declared": the DevKitC V4 has no user LED - use the
  GPIO of your own LED.
* The board stays on "Connecting...": the sketch's SSID / password differ from
  the WIFISSID / WIFIPASS properties, or the phone's WI-FI SIGNAL is OUT OF
  RANGE.
* A UDP message is lost at the start: the other board was not on Wi-Fi yet -
  UDP does not repeat, the sketch does (as ESP32C_UDP_Remote repeats an
  unanswered DIM).
* printf shows -1 or odd numbers: int is 16 bits here; cast int32_t values
  (WiFi.RSSI(i), WiFi.channel(i)) to int or print them with %ld.
* An LED on a PWM pin stays dark at a low duty: Proteus shows an LED on or off;
  the model gives it the PWM's average voltage (see MODEL SCOPE AND LIMITS).
* Two boards on one network with the same address: they have the same part
  number - renumber one.
* No monitor window: click the USB port; no panel: click the PANEL pad, or
  turn "Open the panel at Run" back on (Settings).

BUG REPORTS AND FEATURE REQUESTS
Please post them in our forum with a screenshot, the Serial Monitor text, the
simulation log and the Copy diagnostics text of the panel:
  https://www.theengineeringprojects.com/forum/category/esp32-devkitc-v4-proteus-library

SUPPORT US
This library is free. If it saves you time, please support our work:
  https://www.theengineeringprojects.com/donate

WEBSITE
  https://www.theengineeringprojects.com/

LICENCES AND THIRD-PARTY NOTES
* The board models and the Wi-Fi network (TEPNET.DLL), the symbols and artwork
  (TEPESP32DEVKITC.LIB, TEPESP32V1.LIB) are made by The Engineering Projects.
  The boards' processor is Proteus's own ATmega2560 model (Labcenter's AVR
  model). The model uses only standard Windows libraries; no Visual C++
  redistributable is needed. The C++ source code of the models is not
  included.
* TEP Boards for Proteus (Arduino Code\TEP Boards for Proteus): its core
  (cores\tep32), the variants and the EEPROM, SPI and Wire libraries are
  modified copies of the Arduino AVR core 1.8.6 - GNU Lesser General Public
  License 2.1 (the licence text is included: LICENSE-LGPL-2.1.txt; the
  original source: https://github.com/arduino/ArduinoCore-avr/tree/1.8.6).
  Its WiFi, WebServer, HTTPClient, ESPmDNS, Preferences, ESP32Servo and Servo
  libraries and our core files are MIT (LICENSE-MIT.txt). The API follows
  the Arduino-ESP32 core of Espressif (names only - no Espressif code).
* The .hex files are built from the demo sketches with TEP Boards for Proteus.
* Proteus is a product of Labcenter Electronics and is not included. ESP32,
  ESP32-DevKitC and ESP32-WROOM-32E are names of Espressif Systems, Arduino is
  a trademark of Arduino SA. This library is not made or endorsed by Espressif,
  Arduino or Labcenter.

REBUILDING THE FIRMWARE (OPTIONAL)
The HEX files are supplied; the Arduino IDE is not needed to run the demos.
Install TEP Boards for Proteus (INSTALLATION step 5), open a sketch in
Arduino Code, select ESP32-DevKitC V4 (TEP Proteus) - for ESP32_UDP_Receiver
ESP32 DevKit V1 (TEP Proteus) - and use Sketch > Export Compiled Binary.
Flash / RAM: ESP32C_Boot_Cloud 19,522 / 1,717 bytes, ESP32C_WiFi_Dimmer 21,642
/ 2,185, ESP32C_UDP_Remote 13,540 / 1,444, ESP32_UDP_Receiver 12,996 / 1,645.
Put the exported HEX in place of the simulation's .hex.

MODEL SCOPE AND LIMITS
Modelled: the ESP32-DevKitC V4's 38 pins with the ESP32's GPIO numbers on a
hidden ATmega2560 (Proteus's AVR model, 16 MHz); digital I/O, analogRead
0-4095 for 0-3.3 V (the AVR's 10-bit converter scaled to 12 bits), PWM (ledc /
analogWrite) on every output pin and attachInterrupt on every pin through the
board model; touchRead, dacWrite, temperatureRead, the EN and BOOT buttons
(BOOT on GPIO0's pin), the PWR LED, Serial and Serial2, Wire and SPI (the AVR's
hardware on the ESP32's default pins), EEPROM and Preferences; Wi-Fi station
mode (begin, status, scan, RSSI, disconnect, re-join), DHCP addresses, TCP
client and server, UDP, mDNS names, NTP time, the virtual internet host (HTTP);
ESP32 DevKit V1 boards and ESP-01 modules on the same network.
How it works with the circuit: the pins are the AVR's pins, driven and read by
Proteus's AVR model (digital levels; the ADC reads the analog voltage); the
board model adds the PWM, the interrupts and the pull-downs on the same nets;
3V3 is a 3.3 V source, 5V a 5 V source, GND ground.
PWM: a digital part (a servo, a logic analyser) sees the real pulses. Proteus
cannot follow a 5 kHz PWM on an analog load, so a PWM of 1 kHz or more into an
analog part (an LED and its resistor) gives that net the PWM's AVERAGE voltage
(75 % of 3.3 V = 2.48 V, measured 2.43 V with the LED) - Proteus draws an LED
only on or off, so a PWM LED lights near full duty. This works on the 16
GPIOs that sit on the hidden AVR's analog pins (0, 2, 4, 12, 13, 14, 15, 25,
26, 27, 32, 33, 34, 35, 36, 39 - 34 to 39 are input only); on the UART, I2C and
SPI pins (1, 3, 16, 17, 21, 22, 5, 18, 19, 23) the PWM drives digital parts
only. The Pins page shows every PWM's duty.
Not modelled: the ESP32's own processor (Xtensa, 240 MHz, 520 KB RAM, two
cores) - the sketch runs at 16 MHz with 8 KB of RAM; FreeRTOS tasks, Bluetooth
/ BLE, ESP-IDF calls, the soft AP, WPA enterprise, real TLS, OTA updates,
the flash file systems (SPIFFS / LittleFS), the ESP32's analog details (ADC
non-linearity, the attenuation settings are accepted), the radio's real
timing (the join, DHCP and network delays are realistic values, not a radio
simulation). Upload over USB is not used (Proteus loads the HEX).
The model's own choices: every board in the design sees the same router; the
internet host answers HTTP on ports 80 and 443 (no certificates); the clock
starts from the PC's time or the TIME property; the simulation runs below real
time.

VERSION
TEP ESP32-DevKitC V4 library V1.0 (Oct 2026). Device ESP32 DEVKITC V4
(TEPESP32DEVKITC.LIB / TEPNET.DLL, which also runs ESP32 DEVKIT V1 - V2.0 -
and the ESP-01), TEP Boards for Proteus 1.1.0 (adds ESP32-DevKitC V4). Demo
sketches ESP32C_Boot_Cloud V1.0, ESP32C_WiFi_Dimmer V1.0 (LED GPIO15, touch
T0, BOOT), ESP32C_UDP_Remote V1.0 (pot GPIO34) and ESP32_UDP_Receiver V1.0
(DevKit V1, blue LED GPIO2).
