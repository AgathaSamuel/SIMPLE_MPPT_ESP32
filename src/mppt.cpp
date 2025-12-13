#include "mppt.h"
#include "buck.h"
#include "sensors.h"
#include "Buzzer.h"
#include <Arduino.h>

// =====================
// Global Variables
// =====================
ChargerMode mode = OFF_MODE;
ChargerMode previousMode = OFF_MODE;

float vout_target = VOUT_START;
float delta_vout = 0.07f;
float prevPower = 0.0f;

int off_count = OFF_NUM;

unsigned long last_charge_time = 0;


unsigned long lastBeepTime = 0;
const unsigned long beepInterval = 15000; 

extern Buzzer buzzer;


// ====================
// BUCK SET FUNCTION
// ====================
void set_vout(float vout) {
    if (vout > VOUT_MAX) vout = VOUT_MAX;
    else if (vout < VOUT_MIN) vout = VOUT_MIN;
    
    vout_target = vout;
    buck_set_output_voltage(vout_target);
}

void run_charger() {

    switch (mode) {
        case OFF_MODE:
            buck_off();

            if (off_count > 0) {
                off_count--;
            } else {
                if ((Vbatt >= BATT_FLOAT) && (Vpv > Vbatt)) {
                    mode = FLOAT_MODE;
                    off_count = OFF_NUM;
                    buck_on();
                    Serial.println("OFF -> FLOAT_MODE");
                }
                else if ((Vbatt > MIN_BATT_VOLTS) && (Vbatt < BATT_FLOAT) && (Vpv > Vbatt)) {
                    mode = BULK;
                    off_count = OFF_NUM;
                    buck_on();
                    Serial.println("OFF -> BULK");
                }
            }
            break;
        case ON_MODE:
            if (Ppv < MIN_SOL_WATTS) {
                mode = OFF_MODE;
                off_count = OFF_NUM;
                buck_off();
                Serial.println("ON -> OFF (low power)");
            }
            else if (Vbatt > (BATT_FLOAT - FLOAT_HYST)) {
                mode = FLOAT_MODE;
                Serial.println("ON -> FLOAT_MODE");
            }
            else if (Ppv < LOW_SOL_WATTS) {
                set_vout(VOUT_MAX);
            }
            else {
                set_vout(Vbatt + 0.5f);
                mode = BULK;
                Serial.println("ON -> BULK");
            }
            break;
        case BULK:
            if (Ppv < MIN_SOL_WATTS) {
                mode = OFF_MODE;
                off_count = OFF_NUM;
                buck_off();
                Serial.println("BULK -> OFF (low power)");
            }
            else if (Vbatt >= BATT_FLOAT) {
                mode = FLOAT_MODE;
                Serial.println("BULK -> FLOAT_MODE");
            }
            else if (Ppv < LOW_SOL_WATTS) {
                mode = ON_MODE;
                buck_on();
                Serial.println("BULK -> ON (low solar)");
            }
            else {
                if (prevPower >= Ppv) {
                    delta_vout = -delta_vout;
                }

                vout_target += delta_vout;
                set_vout(vout_target);

                prevPower = Ppv;

                Serial.print("MPPT: P=");
                Serial.print(Ppv, 3);
                Serial.print(" Vout=");
                Serial.print(vout_target, 3);
                Serial.print(" d=");
                Serial.println(delta_vout, 3);
            }
            break;
        case FLOAT_MODE:
            if (Ppv < MIN_SOL_WATTS) {
                mode = OFF_MODE;
                off_count = OFF_NUM;
                buck_off();
                set_vout(VOUT_START);
                Serial.println("FLOAT -> OFF (low power)");
            }
            else if (Vbatt > BATT_FLOAT) {
                buck_off();
                set_vout(VOUT_MAX);
            }
            else if (Vbatt < BATT_FLOAT) {
                set_vout(VOUT_MAX);
                buck_on();

                if (Vbatt < (BATT_FLOAT - FLOAT_HYST)) {
                    mode = BULK;
                    Serial.println("FLOAT -> BULK");
                }
            }
            break;
        default:
            buck_off();
            mode = OFF_MODE;
            break;
    }

    if (mode != previousMode) {
        previousMode = mode;
        lastBeepTime = millis();   // Reset timer

        switch (mode) {
            case OFF_MODE:   buzzer.playPattern(PATTERN_OFF_MODE);   break;
            case ON_MODE:    buzzer.playPattern(PATTERN_ON_MODE);    break;
            case BULK:       buzzer.playPattern(PATTERN_BULK_MODE);  break;
            case FLOAT_MODE: buzzer.playPattern(PATTERN_FLOAT_MODE); break;
        }
    }
    // 🔁 Jika mode tetap → ulangi setiap 30 detik
    else {
        if ((millis() - lastBeepTime >= beepInterval) && !buzzer.isPlaying()) {
            lastBeepTime = millis();

            switch (mode) {
                case OFF_MODE:   buzzer.playPattern(PATTERN_OFF_MODE);   break;
                case ON_MODE:    buzzer.playPattern(PATTERN_ON_MODE);    break;
                case BULK:       buzzer.playPattern(PATTERN_BULK_MODE);  break;
                case FLOAT_MODE: buzzer.playPattern(PATTERN_FLOAT_MODE); break;
            }
        }
    }
}



// =============== PRINT STATUS ===============
void print_status() {
    Serial.print("Mode: ");
    if (mode == OFF_MODE) Serial.print("OFF");
    else if (mode == ON_MODE) Serial.print("ON");
    else if (mode == BULK) Serial.print("BULK");
    else if (mode == FLOAT_MODE) Serial.print("FLOAT");

    Serial.print(" | Vbatt="); Serial.print(Vbatt, 3);
    Serial.print("V Ibatt="); Serial.print(Ibatt, 3);
    Serial.print("A | Vpv="); Serial.print(Vpv, 3);
    Serial.print("V Ppv="); Serial.print(Ppv, 3);
    Serial.print("W | Vout="); Serial.print(vout_target, 3);
    Serial.print("V | Buck=");
    Serial.println(digitalRead(PIN_BUCK_EN) ? "OFF" : "ON");
}
