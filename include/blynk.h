#ifndef BLYNK_H
#define BLYNK_H

#define BLYNK_TEMPLATE_ID "TMPL6ljXgUAyJ"
#define BLYNK_TEMPLATE_NAME "MPPT"
#define BLYNK_AUTH_TOKEN "cBV-E2JIg9n4YGlAAr-imArgX422R4Km"

#include <WiFi.h>



// Virtual Pin Definitions
#define VPIN_MODE           V0
#define VPIN_BATT_STATUS    V11
#define VPIN_BATT_VOLTAGE   V2
#define VPIN_BATT_CURRENT   V3
#define VPIN_BATT_POWER     V4
#define VPIN_SOL_VOLTAGE    V5
#define VPIN_SOL_POWER      V6
#define VPIN_SOL_CURRENT    V7
#define VPIN_LOAD_CURRENT   V8
#define VPIN_LOAD_POWER     V9
#define VPIN_LOAD_VOLTAGE   V10
#define VPIN_LOAD_STATUS    V12

// WiFi credentials
extern const char* wifi_ssid;
extern const char* wifi_password;

// Blynk credentials
extern const char* blynk_auth;

// Function prototypes
void blynk_init();
void blynkTask(void *pvParameters);

#endif