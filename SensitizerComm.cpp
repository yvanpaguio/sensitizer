#include "SensitizerComm.h"
#include "SensitizerLog.h"
#include <string.h>
#include <avr/pgmspace.h>

void SensitizerComm::begin(Stream &port) {
  _port = &port;
  _len = 0;
}

CommandType SensitizerComm::poll() {
  if (_port == nullptr) return CMD_NONE;
  while (_port->available() > 0) {
    char c = (char)_port->read();
    _lastRx = millis();
    _rxBytes++;
    if (c == '\r' || c == '\n') {
      CommandType t = finishLine();
      if (t != CMD_NONE) return t;
      continue;
    }
    if (_len >= sizeof(_buf) - 1) _len = 0;
    _buf[_len++] = c;
  }
  if (_len > 0 && (millis() - _lastRx) >= LINE_IDLE_MS) return finishLine();
  return CMD_NONE;
}

CommandType SensitizerComm::finishLine() {
  _buf[_len] = '\0';
  uint8_t n = _len;
  _len = 0;
  CommandType t = parse();
  if (t == CMD_NONE && n > 0) { _bad++; _badLen = n; _badFirst = (uint8_t)_buf[0]; }
  return t;
}

CommandType SensitizerComm::parse() {
  char *p = strstr_P(_buf, PSTR("CMD,"));
  if (p == nullptr) return CMD_NONE;
  size_t n = strlen(p);
  while (n > 0 && (p[n - 1] == ' ' || p[n - 1] == '\t')) p[--n] = '\0';

  if (strcasecmp_P(p, PSTR("CMD,MODE,AUTO")) == 0)  return CMD_MODE_AUTO;
  if (strcasecmp_P(p, PSTR("CMD,MODE,MAINT")) == 0) return CMD_MODE_MAINT;
  if (strcasecmp_P(p, PSTR("CMD,SLEEP")) == 0)      return CMD_SLEEP;
  if (strcasecmp_P(p, PSTR("CMD,WAKE")) == 0)       return CMD_WAKE;
  if (strcasecmp_P(p, PSTR("CMD,PUMP,ON")) == 0)    return CMD_PUMP_ON;
  if (strcasecmp_P(p, PSTR("CMD,PUMP,OFF")) == 0)   return CMD_PUMP_OFF;
  if (strcasecmp_P(p, PSTR("CMD,BUZZ,ON")) == 0)    return CMD_BUZZ_ON;
  if (strcasecmp_P(p, PSTR("CMD,BUZZ,OFF")) == 0)   return CMD_BUZZ_OFF;
  if (strcasecmp_P(p, PSTR("CMD,READ")) == 0)       return CMD_READ;
  return CMD_NONE;
}

void SensitizerComm::sendStatus(char tag, const StatusData &d) {
  if (tag == 'L') sdLog.reading(d);
  if (_port == nullptr) return;
  _port->print(tag);                    _port->print(',');
  _port->print(d.mode);                 _port->print(',');
  _port->print(d.distanceMm);           _port->print(',');
  _port->print(d.hand ? 1 : 0);         _port->print(',');
  _port->print(d.weightG, 1);           _port->print(',');
  _port->print(d.supplyPct);            _port->print(',');
  _port->print(d.spillLower ? 1 : 0);   _port->print(',');
  _port->print(d.spillUpper ? 1 : 0);   _port->print(',');
  _port->print(d.pump ? 1 : 0);         _port->print(',');
  _port->println(d.buzzer ? 1 : 0);
}

void SensitizerComm::sendEvent(const __FlashStringHelper *name, long value) {
  sdLog.event(name, value);
  if (_port == nullptr) return;
  _port->print(F("E,"));
  _port->print(name);
  _port->print(',');
  _port->println(value);
}

void SensitizerComm::sendMode(char mode) {
  sdLog.eventChar(F("MODE"), mode);
  if (_port == nullptr) return;
  _port->print(F("E,MODE,"));
  _port->println(mode);
}

void SensitizerComm::flush() {
  if (_port != nullptr) _port->flush();
}
