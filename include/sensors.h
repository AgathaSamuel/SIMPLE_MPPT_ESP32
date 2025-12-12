#ifndef SENSORS_H
#define SENSORS_H

#include <Adafruit_INA219.h>
#include <Wire.h>

extern Adafruit_INA219 ina_pv;
extern Adafruit_INA219 ina_batt;
extern Adafruit_INA219 ina_load;

// Measurement variables
extern float Vpv, Ipv, Ppv;
extern float Vbatt, Ibatt, Pbatt;
extern float Vload, Iload, Pload;

void sensors_init(TwoWire *i2c_bus);
void sensors_read();

#endif