#ifndef BUCK_H
#define BUCK_H


#include <Adafruit_MCP4725.h>
#include <Arduino.h>
#include <Wire.h>

#define PIN_BUCK_EN 22

extern Adafruit_MCP4725 dac;

void buck_init(TwoWire *i2c_bus);  // ← Ubah ini
void buck_on();
void buck_off();
int vout_to_dac(float vout);
void buck_set_output_voltage(float vout);

#endif 