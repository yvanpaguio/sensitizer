#include "SensitizerSensors.h"
#include <Wire.h>

#include "Config.h"

// =====================================================
//  HandSensor
// =====================================================
bool HandSensor::begin(uint16_t nearMm, uint16_t farMm, unsigned long holdMs, unsigned long readMs) {
  _near = nearMm;
  _far = farMm;
  _hold = holdMs;
  _interval = readMs;

  Wire.begin();
#ifdef WIRE_HAS_TIMEOUT
  Wire.setWireTimeout(3000, true);         // never hang if the I2C bus gets stuck
#endif
  _lox.setTimeout(50);
  _online = _lox.init();
  if (_online) _lox.startContinuous(_interval > 20 ? (uint32_t)_interval : 20);
  return _online;
}

void HandSensor::update() {
  if (!_online) return;
  unsigned long now = millis();
  if (now - _last < _interval) return;
  _last = now;

  uint16_t r = _lox.readRangeContinuousMillimeters();
  bool valid = !_lox.timeoutOccurred() && (r < 2000);
  _dist = valid ? (int)r : -1;

  bool nowIn = valid && (_dist >= (int)_near) && (_dist <= (int)_far);
  now = millis();
  if (nowIn && !_inZone) _since = now;     // hand just entered the zone
  _inZone = nowIn;

  if (_inZone) {
    if (!_fired && (now - _since) >= _hold) {
      _fired = true;                       // only once until the hand leaves
      _trigger = true;
    }
  } else {
    _fired = false;
  }
}

bool HandSensor::consumeTrigger() {
  if (_trigger) {
    _trigger = false;
    return true;
  }
  return false;
}

// =====================================================
//  SupplySensor
// =====================================================
void SupplySensor::begin(uint8_t dtPin, uint8_t sckPin, float scale, long offset, float emptyG, float fullG) {
  _hx.begin(dtPin, sckPin);
  _hx.set_scale(scale);
  _hx.set_offset(offset);
  _empty = emptyG;
  _full = fullG;
}

void SupplySensor::update() {
  if (!_hx.is_ready()) return;             // never wait for the HX711
  float w = _hx.get_units(1);
  if (_have) _weight = 0.8 * _weight + 0.2 * w;   // light smoothing
  else { _weight = w; _have = true; }
}

void SupplySensor::sleep() { _hx.power_down(); }
void SupplySensor::wake()  { _hx.power_up(); }

int SupplySensor::percent() const {
  if (!_have) return -1;
  float span = _full - _empty;
  if (span < 1.0) return -1;
  float p = (_weight - _empty) / span * 100.0;
  if (p < 0.0) p = 0.0;
  if (p > 100.0) p = 100.0;
  return (int)(p + 0.5);
}

// =====================================================
//  SpillSensor  (power on -> wait -> read -> power off)
// =====================================================
void SpillSensor::begin(uint8_t powerPin, uint8_t dataPin, uint8_t activeLevel, bool usePullup) {
  _pwr = powerPin;
  _data = dataPin;
  _active = activeLevel;
  pinMode(_pwr, OUTPUT);
  digitalWrite(_pwr, SPILL_ALWAYS_ON ? HIGH : LOW);
  pinMode(_data, usePullup ? INPUT_PULLUP : INPUT);
  _t = millis();
}

void SpillSensor::update() {
  unsigned long now = millis();
  bool w;

  if (SPILL_ALWAYS_ON) {
    digitalWrite(_pwr, HIGH);                 // stays powered
    if (now - _t < CHECK_MS) return;
    _t = now;
    w = (digitalRead(_data) == _active);
  } else {
    if (!_settling) {
      if (now - _t >= CHECK_MS) {
        digitalWrite(_pwr, HIGH);
        _settling = true;
        _t = now;
      }
      return;
    }
    if (now - _t < SPILL_SETTLE_MS) return;
    w = (digitalRead(_data) == _active);
    digitalWrite(_pwr, LOW);
    _settling = false;
    _t = now;
  }

  if (w == _wet) {
    _diff = 0;
  } else if (++_diff >= 2) {                  // change must be seen twice in a row
    _wet = w;
    _diff = 0;
  }
}

void SpillSensor::powerOff() {
  digitalWrite(_pwr, LOW);
  _settling = false;
  _t = millis();
}

void SpillSensor::powerOn() {
  if (SPILL_ALWAYS_ON) digitalWrite(_pwr, HIGH);
  _settling = false;
  _diff = 0;
  _t = millis();
}

// =====================================================
//  Pump
// =====================================================
void Pump::begin(uint8_t pin) {
  _pin = pin;
  pinMode(_pin, OUTPUT);
  digitalWrite(_pin, LOW);
}

void Pump::startDose(unsigned long ms) {
  if (ms == 0) return;
  digitalWrite(_pin, HIGH);
  _on = true;
  _start = millis();
  _dur = ms;
}

void Pump::stop() {
  digitalWrite(_pin, LOW);
  _on = false;
}

void Pump::update() {
  if (_on && (millis() - _start >= _dur)) stop();
}

// =====================================================
//  Buzzer
// =====================================================
void Buzzer::begin(uint8_t pin) {
  _pin = pin;
  pinMode(_pin, OUTPUT);
  digitalWrite(_pin, LOW);
}

void Buzzer::beep(unsigned long ms) {
  _beeping = true;
  _bStart = millis();
  _bLen = ms;
}

void Buzzer::setAlarm(bool on)  { _alarm = on; }
void Buzzer::setManual(bool on) { _manual = on; }

void Buzzer::silence() {
  _alarm = false;
  _manual = false;
  _beeping = false;
  _out = false;
  digitalWrite(_pin, LOW);
}

void Buzzer::update() {
  unsigned long now = millis();
  if (_beeping && (now - _bStart >= _bLen)) _beeping = false;
  bool want = _manual || _beeping || (_alarm && (((now / 250UL) % 2UL) == 0UL));
  if (want != _out) {
    _out = want;
    digitalWrite(_pin, _out ? HIGH : LOW);
  }
}
