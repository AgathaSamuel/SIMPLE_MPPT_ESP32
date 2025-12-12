#include "mppt.h"
#include "buck.h"
#include "sensors.h"
#include <Arduino.h>

// Define global variables
ChargerMode mode = OFF_MODE;
float vout_target = VOUT_START;
float delta_vout = 0.07f;
float prevPower = 0.0f;
int off_count = OFF_NUM;
unsigned long last_charge_time = 0;

void set_vout(float vout) {
    // Clamp voltage to safe limits
    if (vout > VOUT_MAX) vout = VOUT_MAX;
    else if (vout < VOUT_MIN) vout = VOUT_MIN;
    
    vout_target = vout;
    buck_set_output_voltage(vout_target);
}

void run_charger() {
    switch (mode) {
        
        // ===== OFF MODE =====
        case OFF_MODE:
            buck_off();
            
            // Countdown sebelum cek kondisi start
            if (off_count > 0) {
                off_count--;
            }
            else {
                // Cek apakah bisa mulai charging
                // Kondisi 1: Battery sudah di float voltage dan PV cukup
                if ((Vbatt >= BATT_FLOAT) && (Vpv > Vbatt)) {
                    mode = FLOAT_MODE;
                    off_count = OFF_NUM; // Reset counter
                    buck_on();
                    Serial.println("OFF -> FLOAT_MODE");
                }
                // Kondisi 2: Battery normal dan PV cukup
                else if ((Vbatt > MIN_BATT_VOLTS) && (Vbatt < BATT_FLOAT) && (Vpv > Vbatt)) {
                    mode = BULK;
                    off_count = OFF_NUM; // Reset counter
                    buck_on();
                    Serial.println("OFF -> BULK");
                }
            }
            break;
        
        // ===== ON MODE (Low power mode) =====
        case ON_MODE:
            // Jika daya solar terlalu rendah, matikan
            if (Ppv < MIN_SOL_WATTS) {
                mode = OFF_MODE;
                off_count = OFF_NUM;
                buck_off();
                Serial.println("ON_MODE -> OFF (low power)");
            }
            // Jika battery mencapai float voltage
            else if (Vbatt > (BATT_FLOAT - FLOAT_HYST)) {
                mode = FLOAT_MODE;
                Serial.println("ON_MODE -> FLOAT_MODE");
            }
            // Jika daya solar sangat rendah, set output maksimal
            else if (Ppv < LOW_SOL_WATTS) {
                set_vout(VOUT_MAX);
            }
            // Jika daya cukup, hitung vout berdasarkan ratio tegangan
            else {
                // Approximate boost ratio needed
                set_vout(Vbatt + 0.5f);  
                mode = BULK;
                Serial.println("ON_MODE -> BULK");

            }
            break;
        
        // ===== BULK MODE (MPPT Perturb & Observe) =====
        case BULK:
            // Jika daya solar terlalu rendah, matikan
            if (Ppv < MIN_SOL_WATTS) {
                mode = OFF_MODE;
                off_count = OFF_NUM;
                buck_off();
                Serial.println("BULK -> OFF (low power)");
            }
            // Jika battery mencapai float voltage
            else if (Vbatt >= BATT_FLOAT) {
                mode = FLOAT_MODE;
                Serial.println("BULK -> FLOAT_MODE");
            }
            // Jika daya solar rendah, pindah ke ON mode
            else if (Ppv < LOW_SOL_WATTS) {
                mode = ON_MODE;
                buck_on();
                Serial.println("BULK -> ON_MODE (low power)");
            }
            // Jalankan MPPT algorithm (Perturb & Observe)
            else {
                // Cek apakah daya turun setelah perubahan terakhir
                if (prevPower >= Ppv) {
                    // Daya turun, balik arah
                    delta_vout = -delta_vout;
                }
                
                // Update target voltage
                vout_target += delta_vout;
                set_vout(vout_target);
                
                prevPower = Ppv;
                
                // Debug MPPT
                Serial.print("MPPT: Ppv=");
                Serial.print(Ppv, 3);
                Serial.print(" vout=");
                Serial.print(vout_target, 3);
                Serial.print(" delta=");
                Serial.println(delta_vout, 3);
            }
            break;
        
        // ===== FLOAT MODE (Maintain float voltage) =====
        case FLOAT_MODE:
            // Jika daya solar terlalu rendah, matikan
            if (Ppv < MIN_SOL_WATTS) {
                mode = OFF_MODE;
                off_count = OFF_NUM;
                buck_off();
                set_vout(VOUT_START);
                Serial.println("FLOAT_MODE -> OFF (low power)");
            }
            // Jika battery di atas float voltage, matikan buck
            else if (Vbatt > BATT_FLOAT) {
                buck_off();
                set_vout(VOUT_MAX);
            }
            // Jika battery di bawah float voltage, nyalakan buck
            else if (Vbatt < BATT_FLOAT) {
                set_vout(VOUT_MAX);
                buck_on();
                
                // Jika turun cukup jauh, kembali ke bulk
                if (Vbatt < (BATT_FLOAT - FLOAT_HYST)) {
                    mode = BULK;
                    Serial.println("FLOAT_MODE -> BULK");
                }
            }
            break;
        
        default:
            buck_off();
            mode = OFF_MODE;
            break;
    }
}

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
    Serial.print("V | Buck="); Serial.println(digitalRead(PIN_BUCK_EN) ? "OFF" : "ON");
}