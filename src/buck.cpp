#include "buck.h"

Adafruit_MCP4725 dac;

void buck_init(TwoWire *i2c_bus) {
    pinMode(PIN_BUCK_EN, OUTPUT);
    buck_off();
    dac.begin(0x60, i2c_bus);
}

void buck_on() {
    digitalWrite(PIN_BUCK_EN, LOW);
}

void buck_off() {
    digitalWrite(PIN_BUCK_EN, HIGH);
}

int vout_to_dac(float vout) {
    if (vout < 5.0f) vout = 5.0f;
    float Vdac = 2.84228f - 0.2f * vout;
    if (Vdac < 0.0f) Vdac = 0.0f;
    int val = (int)((Vdac / 3.3f) * 4095.0f);
    return constrain(val, 0, 4095);
}

void buck_set_output_voltage(float vout) {
    dac.setVoltage(vout_to_dac(vout), false);
}