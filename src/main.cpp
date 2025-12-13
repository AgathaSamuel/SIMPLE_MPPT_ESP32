#include <Arduino.h>
#include "hardware.h"
#include "buck.h"
#include "sensors.h"
#include "display.h"
#include "mppt.h"
#include "Buzzer.h"
#include "blynk.h"

#define BUZZER_PIN 16

// Define I2C buses
TwoWire I2C_0 = TwoWire(0);
TwoWire I2C_1 = TwoWire(1);

SemaphoreHandle_t dataMutex;

Buzzer buzzer(BUZZER_PIN);

void setup() {
    Serial.begin(115200);

    buzzer.begin();
    // Initialize I2C buses
    I2C_0.begin(19, 18);
    I2C_1.begin(OLED_SDA, OLED_SCL, 400000);

    // Initialize hardware modules
    buck_init(&I2C_0);
    sensors_init(&I2C_0);
    display_init(&I2C_1);

    dataMutex = xSemaphoreCreateMutex();
    if (dataMutex == NULL) {
        Serial.println("Failed to create mutex");
    }

    mode = OFF_MODE;
    off_count = OFF_NUM;
    sensors_read();
    vout_target = Vbatt+0.5f;


    xTaskCreatePinnedToCore(displayTask, "Display Task", 4096, NULL, 1, NULL, 1);
    xTaskCreatePinnedToCore(blynkTask, "Blynk Task", 8192, NULL, 1, NULL, 0);
}

void loop() {
  unsigned long current_time = millis();
    // Read all sensors
    xSemaphoreTake(dataMutex, portMAX_DELAY);
    sensors_read();
    xSemaphoreGive(dataMutex);

  if(current_time - last_charge_time >= charge_interval) {
      last_charge_time = current_time;
      run_charger();
    }
  buzzer.update();
    // Print status to serial
    // print_status();

    vTaskDelay(pdMS_TO_TICKS(1));
}