  // =====================================================
//  SensitizerComm  -  text protocol Pro Mini <-> ESP-01
//
//  Pro Mini -> ESP   (one line each, ends with newline)
//    S,<mode>,<dist_mm>,<hand>,<weight_g>,<supply_pct>,<spillLow>,<spillUp>,<pump>,<buzzer>   live status
//    L,<same fields>                                                                         3-minute log
//    E,<NAME>,<value>                                                                         event
//    E,MODE,<A|M|S>                                                                           mode changed
//
//  ESP -> Pro Mini
//    CMD,MODE,AUTO   CMD,MODE,MAINT   CMD,SLEEP   CMD,WAKE
//    CMD,PUMP,ON     CMD,PUMP,OFF     CMD,BUZZ,ON  CMD,BUZZ,OFF   CMD,READ
// =====================================================
#ifndef SENSITIZER_COMM_H
#define SENSITIZER_COMM_H

#include <Arduino.h>

enum CommandType : uint8_t {
  CMD_NONE = 0,
  CMD_MODE_AUTO,
  CMD_MODE_MAINT,
  CMD_SLEEP,
  CMD_WAKE,
  CMD_PUMP_ON,
  CMD_PUMP_OFF,
  CMD_BUZZ_ON,
  CMD_BUZZ_OFF,
  CMD_READ
};

struct StatusData {
  char  mode;         
  int   distanceMm;   
  bool  hand;
  float weightG;
  int   supplyPct;    
  bool  spillLower;
  bool  spillUpper;
  bool  pump;
  bool  buzzer;
};

class SensitizerComm {
  public:
    void begin(Stream &port);
    CommandType poll();                                    // non-blocking, returns a command when a full line arrived
    void sendStatus(char tag, const StatusData &d);        // tag 'S' = live, 'L' = log
    void sendEvent(const __FlashStringHelper *name, long value);
    void sendMode(char mode);
    void flush();
    unsigned int rxBytes() const { return _rxBytes; }
    unsigned int badLines() const { return _bad; }
    unsigned int badFirst() const { return _badFirst; }
    unsigned int badLen() const { return _badLen; }
  private:
    static const unsigned long LINE_IDLE_MS = 40;
    CommandType parse();
    CommandType finishLine();
    Stream *_port = nullptr;
    char _buf[32];
    uint8_t _len = 0;
    unsigned long _lastRx = 0;
    unsigned int _rxBytes = 0, _bad = 0, _badFirst = 0, _badLen = 0;
};

#endif
