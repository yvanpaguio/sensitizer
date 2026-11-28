#include "SensitizerLog.h"
#include <SPI.h>
#include <SD.h>
#include <avr/pgmspace.h>
#define LOG_NAME "SENS.CSV"
SensitizerLog sdLog;
bool SensitizerLog::begin(uint8_t csPin) {
  _cs = csPin; _lastTry = millis(); _ready = SD.begin(_cs);
  if (_ready) { File f = SD.open(LOG_NAME, FILE_WRITE);
    if (f) { if (f.size() == 0) f.println(F("uptime_s,type,v1,v2,v3,v4,v5,v6,v7,v8,v9")); f.close(); } else _ready = false; }
  return _ready;
}
bool SensitizerLog::ensureReady() { if (_ready) return true; if (millis() - _lastTry < 30000UL) return false; return begin(_cs); }
bool SensitizerLog::skip(const __FlashStringHelper *name) {
  char n[10]; strncpy_P(n, (const char *)name, sizeof(n) - 1); n[sizeof(n) - 1] = '\0';
  return strcmp_P(n, PSTR("IRQ")) == 0 || strcmp_P(n, PSTR("CMD")) == 0 || strcmp_P(n, PSTR("RXBYTES")) == 0 ||
         strcmp_P(n, PSTR("BADLINES")) == 0 || strcmp_P(n, PSTR("BADFIRST")) == 0 || strcmp_P(n, PSTR("BADLEN")) == 0;
}
void SensitizerLog::event(const __FlashStringHelper *name, long value) {
  if (skip(name) || !ensureReady()) return;
  File f = SD.open(LOG_NAME, FILE_WRITE); if (!f) { _ready = false; _lastTry = millis(); return; }
  f.print(millis() / 1000UL); f.print(F(",E,")); f.print(name); f.print(','); f.println(value); f.close();
}
void SensitizerLog::eventChar(const __FlashStringHelper *name, char value) {
  if (!ensureReady()) return;
  File f = SD.open(LOG_NAME, FILE_WRITE); if (!f) { _ready = false; _lastTry = millis(); return; }
  f.print(millis() / 1000UL); f.print(F(",E,")); f.print(name); f.print(','); f.println(value); f.close();
}
void SensitizerLog::reading(const StatusData &d) {
  if (!ensureReady()) return;
  File f = SD.open(LOG_NAME, FILE_WRITE); if (!f) { _ready = false; _lastTry = millis(); return; }
  f.print(millis() / 1000UL); f.print(F(",L,")); f.print(d.mode); f.print(','); f.print(d.distanceMm); f.print(',');
  f.print(d.hand ? 1 : 0); f.print(','); f.print(d.weightG, 1); f.print(','); f.print(d.supplyPct); f.print(',');
  f.print(d.spillLower ? 1 : 0); f.print(','); f.print(d.spillUpper ? 1 : 0); f.print(','); f.print(d.pump ? 1 : 0); f.print(',');
  f.println(d.buzzer ? 1 : 0); f.close();
}
