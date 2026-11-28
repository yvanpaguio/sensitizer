#include <Wire.h>
#include <VL53L0X.h>
#include <HX711.h>
#include <avr/sleep.h>
#include <SPI.h>
#include <SD.h>

#include "Config.h"
#include "SensitizerSensors.h"     s
#include "SensitizerComm.h"
#include "SensitizerLog.h"        

// ---------------- Modes ----------------
enum SystemMode : uint8_t { MODE_SLEEP, MODE_AUTO, MODE_MAINTENANCE };
SystemMode mode = MODE_AUTO;

// ---------------- Objects ----------------
HandSensor     hand;
SupplySensor   supply;
SpillSensor    spillUpper; 
SpillSensor    spillLower;       
Pump           pump;
Buzzer         buzzer;
SensitizerComm comm;

// ---------------- State ----------------
volatile bool irqFlag = false;    
unsigned long lastStatus = 0;
unsigned long lastLog = 0;
uint8_t spillState  = 255;         
uint8_t supplyState = 255;     

// ---------------- Prototypes ----------------
void onCommandIrq();
void onWakeIrq();
char modeChar(SystemMode m);
void setMode(SystemMode m);
void handleCommand(CommandType c);
void waitForCommand(unsigned long maxMs);
void disableUnusedPins();
void updateDevices();
void evaluateStates();
bool canDispense();
StatusData makeStatus();
void runAuto();
void runMaintenance();
void goToSleep();


// =====================================================
//  Interrupt routines
// =====================================================
void onCommandIrq() { irqFlag = true; }   
void onWakeIrq() { }                     

// =====================================================
//  setup
// =====================================================
void setup() {
  pinMode(PIN_SPILL_UP_PWR, OUTPUT);  digitalWrite(PIN_SPILL_UP_PWR, HIGH);
  pinMode(PIN_SPILL_LOW_PWR, OUTPUT); digitalWrite(PIN_SPILL_LOW_PWR, HIGH);
  Serial.begin(COMM_BAUD);
  comm.begin(Serial);

  disableUnusedPins();
  sdLog.begin(PIN_SD_CS);
  pinMode(PIN_WAKE, INPUT_PULLUP);

  Wire.begin();
  Wire.setClock(100000);
  delay(1500);
  hand.begin(HAND_NEAR_MM, HAND_FAR_MM, HAND_HOLD_MS, HAND_READ_MS);
  supply.begin(PIN_HX711_DT, PIN_HX711_SCK, HX711_SCALE, HX711_OFFSET, SUPPLY_EMPTY_G, SUPPLY_FULL_G);
  spillUpper.begin(PIN_SPILL_UP_PWR,  PIN_SPILL_UP_DATA,  SPILL_ACTIVE_LEVEL, SPILL_USE_PULLUP);
  spillLower.begin(PIN_SPILL_LOW_PWR, PIN_SPILL_LOW_DATA, SPILL_ACTIVE_LEVEL, SPILL_USE_PULLUP);
  pump.begin(PIN_PUMP);
  buzzer.begin(PIN_BUZZER);

  attachInterrupt(digitalPinToInterrupt(PIN_WAKE), onCommandIrq, FALLING);

  mode = MODE_AUTO;
  lastLog = millis() - LOG_INTERVAL_MS + FIRST_LOG_DELAY_MS;

  comm.sendEvent(F("BOOT"), 1);
  comm.sendEvent(F("SD"), sdLog.isReady() ? 1 : 0);
  comm.sendEvent(F("HAND_SENSOR"), hand.isOnline() ? 1 : 0);
  comm.sendMode(modeChar(mode));
}

// =====================================================
//  loop  -  commands first, then the mode state machine
// =====================================================
void loop() {
    if (irqFlag) {
    irqFlag = false;
    if (DEBUG_EVENTS) comm.sendEvent(F("IRQ"), 1);
    waitForCommand(50);
    if (DEBUG_EVENTS) {
      waitForCommand(60);
      comm.sendEvent(F("RXBYTES"), comm.rxBytes());
      comm.sendEvent(F("BADLINES"), comm.badLines());
      comm.sendEvent(F("BADFIRST"), comm.badFirst());
      comm.sendEvent(F("BADLEN"), comm.badLen());
    }
  }
  CommandType c = comm.poll();
  if (c != CMD_NONE) handleCommand(c);

  switch (mode) {
    case MODE_AUTO:        runAuto();        break;
    case MODE_MAINTENANCE: runMaintenance(); break;
    case MODE_SLEEP:       goToSleep();      break;   
  }
}

// =====================================================
//  Commands and modes
// =====================================================
void waitForCommand(unsigned long maxMs) {
  unsigned long t = millis();
  while (millis() - t < maxMs) {
    CommandType c = comm.poll();
    if (c != CMD_NONE) {
      handleCommand(c);
      return;
    }
  }
}

char modeChar(SystemMode m) {
  switch (m) {
    case MODE_AUTO:        return 'A';
    case MODE_MAINTENANCE: return 'M';
    default:               return 'S';
  }
}

void setMode(SystemMode m) {
  if (m != mode) {
    pump.stop();
    buzzer.silence();
    mode = m;
    if (mode == MODE_AUTO) {
      spillState = 255;
      supplyState = 255;
      lastLog = millis() - LOG_INTERVAL_MS + FIRST_LOG_DELAY_MS;
    }
  }
  comm.sendMode(modeChar(mode));                      
  lastStatus = millis() - STATUS_INTERVAL_AUTO_MS;    
}

void handleCommand(CommandType c) {
  if (DEBUG_EVENTS) comm.sendEvent(F("CMD"), (long)c);
  switch (c) {
    case CMD_MODE_AUTO:  setMode(MODE_AUTO);        break;
    case CMD_MODE_MAINT: setMode(MODE_MAINTENANCE); break;
    case CMD_SLEEP:      setMode(MODE_SLEEP);       break;
    case CMD_WAKE:       if (mode == MODE_SLEEP) setMode(MODE_AUTO);
                         else comm.sendMode(modeChar(mode));
                         break;
    case CMD_PUMP_ON:    if (mode == MODE_MAINTENANCE) pump.startDose(PUMP_MANUAL_MAX_MS);
                         comm.sendStatus('S', makeStatus());  break;
    case CMD_PUMP_OFF:   pump.stop();
                         comm.sendStatus('S', makeStatus());  break;
    case CMD_BUZZ_ON:    if (mode == MODE_MAINTENANCE) buzzer.setManual(true);
                         buzzer.update();
                         comm.sendStatus('S', makeStatus());  break;
    case CMD_BUZZ_OFF:   buzzer.setManual(false);
                         buzzer.update();
                         comm.sendStatus('S', makeStatus());  break;
    case CMD_READ:       comm.sendStatus('S', makeStatus()); break;
    default:             break;
  }
}

// =====================================================
//  Helpers
// =====================================================
void disableUnusedPins() {
  for (uint8_t i = 0; i < sizeof(UNUSED_PINS); i++) {
    pinMode(UNUSED_PINS[i], OUTPUT);
    digitalWrite(UNUSED_PINS[i], LOW);
  }
}

void updateDevices() {
  hand.update();
  supply.update();
  spillUpper.update();
  spillLower.update();
  pump.update();
  buzzer.update();
}

StatusData makeStatus() {
  StatusData d;
  d.mode       = modeChar(mode);
  d.distanceMm = hand.distanceMm();
  d.hand       = hand.inZone();
  d.weightG    = supply.weightG();
  d.supplyPct  = supply.percent();
  d.spillLower = spillLower.isWet();
  d.spillUpper = spillUpper.isWet();
  d.pump       = pump.isRunning();
  d.buzzer     = buzzer.isOn();
  return d;
}

bool canDispense() {
  if (pump.isRunning()) return false;
  if (spillState == 2) return false;       
  if (supplyState == 2) return false;     
  return true;
}

// Work out spill / supply state, send events when they change, drive LED and buzzer
void evaluateStates() {
  uint8_t newSpill = spillUpper.isWet() ? 2 : (spillLower.isWet() ? 1 : 0);

  uint8_t newSupply = 0;
  if (SUPPLY_CALIBRATED) {
    int pct = supply.percent();
    if (pct >= 0) {
      if (pct <= SUPPLY_EMPTY_PCT)    newSupply = 2;
      else if (pct <= SUPPLY_LOW_PCT) newSupply = 1;
    }
  }

  if (newSpill != spillState) {
    spillState = newSpill;
    comm.sendEvent(F("SPILL"), spillState);
    if (spillState == 1) buzzer.beep(300);
  }
  if (newSupply != supplyState) {
    supplyState = newSupply;
    comm.sendEvent(F("SUPPLY"), supplyState);
    if (supplyState == 1) buzzer.beep(300);
  }

  buzzer.setAlarm(spillState == 2);

}

// =====================================================
//  AUTO mode
// =====================================================
void runAuto() {
  updateDevices();
  evaluateStates();

  if (hand.consumeTrigger()) {
    if (canDispense()) {
      pump.startDose(PUMP_DOSE_MS);
      comm.sendEvent(F("DISPENSE"), (long)PUMP_DOSE_MS);
      buzzer.beep(80);
    } else {
      buzzer.beep(150);                
    }
  }

  unsigned long now = millis();
  if (now - lastStatus >= STATUS_INTERVAL_AUTO_MS) {
    lastStatus = now;
    comm.sendStatus('S', makeStatus());
  }
  if (now - lastLog >= LOG_INTERVAL_MS) {
    lastLog = now;
    comm.sendStatus('L', makeStatus());    
  }
}

// =====================================================
//  MAINTENANCE mode  (automatic operation paused)
// =====================================================
void runMaintenance() {
  updateDevices();
  hand.consumeTrigger();                  

  unsigned long now = millis();
  if (now - lastStatus >= STATUS_INTERVAL_MAINT_MS) {
    lastStatus = now;
    comm.sendStatus('S', makeStatus());
  }
}

// =====================================================
//  SLEEP mode: Power-Down with BOD disabled.
//  Only the ESP-01 stays awake; it pulls D2 LOW to wake us.
// =====================================================
void goToSleep() {
  // 1. everything into a safe, low-power state
  pump.stop();
  buzzer.silence();
  spillUpper.powerOff();
  spillLower.powerOff();
  supply.sleep();
  comm.sendEvent(F("SLEEP"), 1);
  comm.flush();

  // 2. the wake line must be released (HIGH) or we would wake up immediately
  unsigned long t = millis();
  while (digitalRead(PIN_WAKE) == LOW && (millis() - t) < 1500) { }

  // 3. sleep
  detachInterrupt(digitalPinToInterrupt(PIN_WAKE));
  ADCSRA &= ~_BV(ADEN);                   
  set_sleep_mode(SLEEP_MODE_PWR_DOWN);
  noInterrupts();
  sleep_enable();
  attachInterrupt(digitalPinToInterrupt(PIN_WAKE), onWakeIrq, LOW);   
  sleep_bod_disable();                     
  interrupts();                            
  sleep_cpu();                             

  // 4. awake again
  sleep_disable();
  detachInterrupt(digitalPinToInterrupt(PIN_WAKE));
  ADCSRA |= _BV(ADEN);
  supply.wake();
  spillUpper.powerOn();
  spillLower.powerOn();

  comm.sendEvent(F("WAKE"), 1);    
  comm.flush();

  unsigned long t2 = millis();
  while (digitalRead(PIN_WAKE) == LOW && (millis() - t2) < 500) { }
  attachInterrupt(digitalPinToInterrupt(PIN_WAKE), onCommandIrq, FALLING);
  irqFlag = false;

  setMode(MODE_AUTO);
}
