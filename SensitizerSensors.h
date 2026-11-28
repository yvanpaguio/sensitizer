// =====================================================
//  SensitizerSensors  -  ONE library for all sensors
//  (plus the pump, buzzer and LED that the sensors control)
// =====================================================
#ifndef SENSITIZER_SENSORS_H
#define SENSITIZER_SENSORS_H

#include <Arduino.h>
#include <VL53L0X.h>
#include <HX711.h>

// ---------- Hand sensor: VL53L0X time-of-flight ----------
class HandSensor {
  public:
    bool begin(uint16_t nearMm, uint16_t farMm, unsigned long holdMs, unsigned long readMs);
    void update();                         // call every loop (non-blocking)
    bool consumeTrigger();                 // true ONCE per hand that stayed long enough
    int  distanceMm() const { return _dist; }   // -1 = no valid reading
    bool inZone() const     { return _inZone; }
    bool isOnline() const   { return _online; }
  private:
    VL53L0X _lox;
    bool _online  = false;
    int  _dist    = -1;
    bool _inZone  = false;
    bool _fired   = false;
    bool _trigger = false;
    uint16_t _near = 50, _far = 150;
    unsigned long _hold = 300, _interval = 100;
    unsigned long _last = 0, _since = 0;
};

// ---------- Supply sensor: load cell + HX711 ----------
class SupplySensor {
  public:
    void  begin(uint8_t dtPin, uint8_t sckPin, float scale, long offset, float emptyG, float fullG);
    void  update();                        // call every loop (non-blocking)
    void  sleep();                         // HX711 power-down
    void  wake();                          // HX711 power-up
    bool  hasReading() const { return _have; }
    float weightG() const     { return _weight; }
    int   percent() const;                 // 0..100, or -1 if no reading yet
  private:
    HX711 _hx;
    bool  _have   = false;
    float _weight = 0.0;
    float _empty  = 0.0, _full = 1000.0;
};

// ---------- Spill sensor: capacitive level sensor, power-controlled ----------
class SpillSensor {
  public:
    void begin(uint8_t powerPin, uint8_t dataPin, uint8_t activeLevel, bool usePullup);
    void update();                         // call every loop (non-blocking)
    void powerOff();                       // for sleep
    void powerOn();
    bool isWet() const { return _wet; }
  private:
    static const unsigned long CHECK_MS  = 1000;   // how often to check
    static const unsigned long SETTLE_MS = 150;    // sensor power-up time
    uint8_t _pwr = 0, _data = 0, _active = HIGH;
    bool _settling = false;
    bool _wet = false;
    uint8_t _diff = 0;                     // consecutive readings that disagree
    unsigned long _t = 0;
};

// ---------- Pump (optocoupler + TIP127) ----------
class Pump {
  public:
    void begin(uint8_t pin);
    void startDose(unsigned long ms);      // run for ms, then stop by itself
    void stop();
    void update();
    bool isRunning() const { return _on; }
  private:
    uint8_t _pin = 0;
    bool _on = false;
    unsigned long _start = 0, _dur = 0;
};

// ---------- Buzzer (active) ----------
class Buzzer {
  public:
    void begin(uint8_t pin);
    void beep(unsigned long ms);           // one short beep
    void setAlarm(bool on);                // repeating beeps while true
    void setManual(bool on);               // steady on/off (MAINTENANCE test)
    void silence();                        // everything off
    void update();
    bool isOn() const { return _out; }
  private:
    uint8_t _pin = 0;
    bool _out = false, _alarm = false, _manual = false, _beeping = false;
    unsigned long _bStart = 0, _bLen = 0;
};


#endif
