/* TEP Boards for Proteus - ESP32Servo: the ESP32Servo library's API (Servo, ESP32PWM::allocateTimer) on the board's LEDC PWM: 50 Hz,
 * 16-bit duty, pulses 500..2500 us by default (attach(pin, min, max) to change). Any GPIO that can output.
 * The Engineering Projects - www.TheEngineeringProjects.com - MIT licence. */
#ifndef TEP_ESP32SERVO_H
#define TEP_ESP32SERVO_H
#include <Arduino.h>

class ESP32PWM {
public:
    static void allocateTimer(int) {}
};

class Servo {
public:
    int attach(int pin) { return attach(pin, 500, 2500); }
    int attach(int pin, int minUs, int maxUs) {
        if (pin < 0 || pin >= 34) return 0;
        _pin = pin; _min = minUs; _max = maxUs;
        ledcAttach((uint8_t)pin, _hz, 16);
        writeMicroseconds(_us ? _us : (_min + _max) / 2);
        return 1;
    }
    void detach() { if (_pin >= 0) ledcDetach((uint8_t)_pin); _pin = -1; }
    void write(int value) {
        if (value < _min) {                                       /* an angle */
            if (value < 0) value = 0;
            if (value > 180) value = 180;
            value = map(value, 0, 180, _min, _max);
        }
        writeMicroseconds(value);
    }
    void writeMicroseconds(int us) {
        if (us < _min) us = _min;
        if (us > _max) us = _max;
        _us = us;
        if (_pin >= 0) ledcWrite((uint8_t)_pin, (uint32_t)((uint64_t)us * 65535UL * _hz / 1000000UL));
    }
    int read() { return map(_us, _min, _max, 0, 180); }
    int readMicroseconds() { return _us; }
    bool attached() { return _pin >= 0; }
    void setPeriodHertz(int hz) { if (hz > 0) _hz = hz; }

private:
    int _pin = -1, _min = 500, _max = 2500, _us = 0, _hz = 50;
};
#endif