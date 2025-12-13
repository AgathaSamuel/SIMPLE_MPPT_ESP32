#include "blynk.h"
#include "sensors.h"
#include "mppt.h"
#include <Arduino.h>
#include <WiFi.h>
#include <BlynkSimpleEsp32.h>

// ============ KONFIGURASI WIFI & BLYNK ============
// Ganti dengan kredensial Anda
const char* wifi_ssid = "MPPT";
const char* wifi_password = "123456789";
const char* blynk_auth = BLYNK_AUTH_TOKEN;

extern SemaphoreHandle_t dataMutex;
extern ChargerMode mode;
extern float vout_target;

// Blynk Timer
BlynkTimer timer;

void blynk_init() {
    // Connect to WiFi
    Serial.println("Connecting to WiFi...");
    WiFi.begin(wifi_ssid, wifi_password);
    
    int wifi_retry = 0;
    while (WiFi.status() != WL_CONNECTED && wifi_retry < 20) {
        delay(500);
        Serial.print(".");
        wifi_retry++;
    }
    
    if (WiFi.status() == WL_CONNECTED) {
        Serial.println("\nWiFi Connected!");
        Serial.print("IP Address: ");
        Serial.println(WiFi.localIP());
        
        // Connect to Blynk
        Blynk.config(blynk_auth);
        Blynk.connect();
        
        if (Blynk.connected()) {
            Serial.println("Blynk Connected!");
        } else {
            Serial.println("Blynk connection failed");
        }
    } else {
        Serial.println("\nWiFi connection failed");
    }
}

void send_to_blynk() {
    if (!Blynk.connected()) {
        return;
    }
    
    // Ambil data dengan mutex protection
    xSemaphoreTake(dataMutex, portMAX_DELAY);
    
    float local_Vpv = Vpv;
    float local_Ipv = Ipv;
    float local_Ppv = Ppv;
    float local_Vbatt = Vbatt;
    float local_Ibatt = Ibatt;
    float local_Pbatt = Pbatt;
    float local_Vload = Vload;
    float local_Iload = Iload;
    float local_Pload = Pload;
    ChargerMode local_mode = mode;
    
    xSemaphoreGive(dataMutex);
    
    // V0 - MODE (String)
    String modeStr = "OFF";
    if (local_mode == ON_MODE) modeStr = "ON";
    else if (local_mode == BULK) modeStr = "MPPT";
    else if (local_mode == FLOAT_MODE) modeStr = "FLOAT";
    Blynk.virtualWrite(VPIN_MODE, modeStr);
    
    // V11 - BATT_STATUS (String: CHG/DISCHG)
    String battStatus = (local_Ibatt < 0) ? "CHARGING" : "DISCHARGING";
    Blynk.virtualWrite(VPIN_BATT_STATUS, battStatus);
    
    // V2 - BATT_VOLTAGE
    Blynk.virtualWrite(VPIN_BATT_VOLTAGE, local_Vbatt);
    
    // V3 - BATT_CURRENT
    Blynk.virtualWrite(VPIN_BATT_CURRENT, fabs(local_Ibatt));
    
    // V4 - BATT_POWER
    Blynk.virtualWrite(VPIN_BATT_POWER, fabs(local_Pbatt));
    
    // V5 - SOL_VOLTAGE
    Blynk.virtualWrite(VPIN_SOL_VOLTAGE, local_Vpv);
    
    // V6 - SOL_POWER
    Blynk.virtualWrite(VPIN_SOL_POWER, fabs(local_Ppv));
    
    // V7 - SOL_CURRENT
    Blynk.virtualWrite(VPIN_SOL_CURRENT, fabs(local_Ipv));
    
    // V8 - LOAD_CURRENT
    Blynk.virtualWrite(VPIN_LOAD_CURRENT, fabs(local_Iload));
    
    // V9 - LOAD_POWER
    Blynk.virtualWrite(VPIN_LOAD_POWER, fabs(local_Pload));
    
    // V10 - LOAD_VOLTAGE
    Blynk.virtualWrite(VPIN_LOAD_VOLTAGE, local_Vload);
    
    // V12 - LOAD_STATUS (String: CN/NC)
    String loadStatus = (fabs(local_Pload) > 0.01f) ? "CONNECTED" : "NOT CONNECTED";
    Blynk.virtualWrite(VPIN_LOAD_STATUS, loadStatus);
}

void blynkTask(void *pvParameters) {
    (void) pvParameters;
    
    // Inisialisasi WiFi dan Blynk
    blynk_init();
    
    while (1) {
        // Jika Blynk terkoneksi
        if (Blynk.connected()) {
            Blynk.run();
            
            // Kirim data setiap loop (task delay 1000ms = 1 detik)
            send_to_blynk();
        } 
        // Jika terputus, coba reconnect
        else {
            if (WiFi.status() == WL_CONNECTED) {
                Serial.println("Reconnecting to Blynk...");
                Blynk.connect();
            } else {
                Serial.println("WiFi disconnected. Reconnecting...");
                WiFi.reconnect();
            }
        }
        
        // Delay 1 detik untuk update Blynk
        vTaskDelay(pdMS_TO_TICKS(10000));
    }
}