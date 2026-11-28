#ifndef SENSITIZER_LOG_H
#define SENSITIZER_LOG_H
#include <Arduino.h>
#include "SensitizerComm.h"
class SensitizerLog {
  public:
    bool begin(uint8_t csPin);
    bool isReady() const { return _ready; }
    void event(const __FlashStringHelper *name, long value);
    void eventChar(const __FlashStringHelper *name, char value);
    void reading(const StatusData &d);
  private:
    bool skip(const __FlashStringHelper *name);
    bool ensureReady();
    bool _ready = false;
    uint8_t _cs = 10;
    unsigned long _lastTry = 0;
};
extern SensitizerLog sdLog;
#endif
