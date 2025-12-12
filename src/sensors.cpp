#include "sensors.h"
#include <Arduino.h>

Adafruit_INA219 ina_pv(0x40);
Adafruit_INA219 ina_batt(0x45);
Adafruit_INA219 ina_load(0x44);

float Vpv = 0.0f, Ipv = 0.0f, Ppv = 0.0f;
float Vbatt = 0.0f, Ibatt = 0.0f, Pbatt = 0.0f;
float Vload = 0.0f, Iload = 0.0f, Pload = 0.0f;

void sensors_init(TwoWire *i2c_bus) {
    if (!ina_pv.begin(i2c_bus)) {
        Serial.println("INA PV init failed");
    }
    if (!ina_batt.begin(i2c_bus)) {
        Serial.println("INA BATT init failed");
    }
    if (!ina_load.begin(i2c_bus)) {
        Serial.println("INA LOAD init failed");
    }
}

void sensors_read() {
    Vpv   = ina_pv.getBusVoltage_V() + ina_pv.getShuntVoltage_mV() / 1000.0f;
    Ipv   = ina_pv.getCurrent_mA() / 1000.0f;
    Ppv   = Vpv * Ipv;
    
    Vbatt = ina_batt.getBusVoltage_V() + ina_batt.getShuntVoltage_mV() / 1000.0f;
    Ibatt = ina_batt.getCurrent_mA() / 1000.0f;
    Pbatt = Vbatt * Ibatt;
    
    Vload = ina_load.getBusVoltage_V() + ina_load.getShuntVoltage_mV() / 1000.0f;
    Iload = ina_load.getCurrent_mA() / 1000.0f;
    Pload = Vload * Iload;
}