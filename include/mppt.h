#ifndef MPPT_H
#define MPPT_H

#include <Arduino.h>

// ======= Charging Parameters =======
const float MIN_SOL_WATTS = 0.06f;    // Minimum solar power to start charging
const float LOW_SOL_WATTS = 1.0f;    // Low solar power threshold
const float MIN_BATT_VOLTS = 11.0f;  // Minimum battery voltage
const float MAX_BATT_VOLTS = 13.2f;  // Maximum battery voltage
const float BATT_FLOAT = 12.6f;      // Float voltage target
const float FLOAT_HYST = 0.1f;       // Float hysteresis

const float VOUT_MAX = 12.6f;        // Maximum buck output voltage
const float VOUT_MIN = 11.4f;        // Minimum buck output voltage
const float VOUT_START = 12.6f;      // Starting output voltage

// ======= MPPT Parameters =======
extern float vout_target;
extern float delta_vout;
extern float prevPower;

//======Timing Control =======
extern unsigned long last_charge_time;
const unsigned long charge_interval = 200;

// ======= OFF Mode Counter =======
const int OFF_NUM = 9;               
extern int off_count;

enum ChargerMode { OFF_MODE, ON_MODE, BULK, FLOAT_MODE };
extern ChargerMode mode;

// ======= Function Prototypes =======
void set_vout(float vout);
void run_charger();
void print_status();

#endif