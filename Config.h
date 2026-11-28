#ifndef CONFIG_H
#define CONFIG_H

#include <Arduino.h>

// ---------------- PINS (read from the new schematic - please verify) ----------------
const uint8_t PIN_WAKE           = 2;    
const uint8_t PIN_HX711_DT       = 3;    
const uint8_t PIN_HX711_SCK      = 4;    
const uint8_t PIN_PUMP           = 5;    
const uint8_t PIN_SPILL_UP_PWR   = 8;   
const uint8_t PIN_SPILL_LOW_PWR  = 7;    
const uint8_t PIN_SPILL_UP_DATA  = A2;   
const uint8_t PIN_SPILL_LOW_DATA = A1;   
const uint8_t PIN_BUZZER         = 9;    
const uint8_t PIN_SD_CS          = 10;   // micro SD module chip select (SPI: D11 MOSI, D12 MISO, D13 SCK)

const uint8_t UNUSED_PINS[] = { 6, A0, A3 };
const bool DEBUG_EVENTS = true;

// ---------------- SERIAL LINK TO THE ESP-01 ----------------
const unsigned long COMM_BAUD = 9600;

// ---------------- HAND SENSOR (VL53L0X) ----------------
const uint16_t      HAND_NEAR_MM = 0;      
const uint16_t      HAND_FAR_MM  = 200;    
const unsigned long HAND_HOLD_MS = 300;    
const unsigned long HAND_READ_MS = 100;    

// ---------------- SUPPLY (HX711 + load cell) ----------------
// Leave SUPPLY_CALIBRATED = false until you fill in the 4 numbers below.
const bool  SUPPLY_CALIBRATED = true;
const float HX711_SCALE       = -517.4040;
const long  HX711_OFFSET      = 626866;
const float SUPPLY_EMPTY_G    = 0.0;
const float SUPPLY_FULL_G     = 500;
const int   SUPPLY_LOW_PCT    = 20;
const int   SUPPLY_EMPTY_PCT  = 5;

// ---------------- SPILL SENSORS ----------------
const uint8_t SPILL_ACTIVE_LEVEL = LOW;    
const bool    SPILL_USE_PULLUP   = false;
const bool    SPILL_ALWAYS_ON    = true;   
const unsigned long SPILL_SETTLE_MS = 500; 

// ---------------- PUMP ----------------
const unsigned long PUMP_DOSE_MS       = 1000;   
const unsigned long PUMP_MANUAL_MAX_MS = 5000;   

// ---------------- TIMING ----------------
const unsigned long STATUS_INTERVAL_AUTO_MS  = 2000;     
const unsigned long STATUS_INTERVAL_MAINT_MS = 1000;
const unsigned long LOG_INTERVAL_MS          = 10000UL;  
const unsigned long FIRST_LOG_DELAY_MS       = 5000UL;   

#endif
