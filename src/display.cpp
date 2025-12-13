#include "display.h"
#include "sensors.h"
#include "hardware.h"
#include "mppt.h"
#include <Arduino.h>

// Deklarasi pointer untuk I2C bus
Adafruit_SH1106G display(SCREEN_WIDTH, SCREEN_HEIGHT, &I2C_1, OLED_RESET);

extern SemaphoreHandle_t dataMutex;
extern ChargerMode mode;
extern float vout_target;

void display_init(TwoWire *i2c_bus) {
  display.begin(0x3C, true);
  display.clearDisplay();
  display.setRotation(2);
  display.setTextColor(SH110X_WHITE);
  display.setTextSize(1);
  display.display();
}

void displayTask(void *pvParameters) {
    (void) pvParameters;
    
    while (1) {
        xSemaphoreTake(dataMutex, portMAX_DELAY);
        float dvpv = Vpv;
        float divp = Ipv;
        float dpvp = Ppv;
        float dvb  = Vbatt;
        float dib  = Ibatt;
        float dpb = Pbatt;
        float dvload = Vload;
        float diload = Iload;
        float dpload = Pload;
        float display_vout_target = vout_target;
        ChargerMode display_mode = mode;
        xSemaphoreGive(dataMutex);

        display.clearDisplay();
        display.setTextSize(1);
        display.setTextColor(SH110X_WHITE);

        // Header
        display.setCursor(0, 0);
        display.print("PV");
        display.setCursor(52, 0);
        display.print("BATT");
        display.setCursor(91, 0);
        display.print("LOAD");

        char buf[32];

        // Voltage row
        display.setCursor(0, 10);
        snprintf(buf, sizeof(buf), "V %.2f", dvpv);
        display.print(buf);
        display.setCursor(52, 10);
        snprintf(buf, sizeof(buf), "%.2f", dvb);
        display.print(buf);
        display.setCursor(91, 10);
        snprintf(buf, sizeof(buf), "%.2f", dvload);
        display.print(buf);

        // Current row
        display.setCursor(0, 20);
        snprintf(buf, sizeof(buf), "I %.2f", fabs(divp));
        display.print(buf);
        display.setCursor(52, 20);
        snprintf(buf, sizeof(buf), "%.2f", fabs(dib));
        display.print(buf);
        display.setCursor(91, 20);
        snprintf(buf, sizeof(buf), "%.2f", fabs(diload));
        display.print(buf);

        // Power row
        display.setCursor(0, 30);
        snprintf(buf, sizeof(buf), "P %.2f", fabs(dpvp));
        display.print(buf);
        display.setCursor(52, 30);
        snprintf(buf, sizeof(buf), "%.2f", fabs(dpb));
        display.print(buf);
        display.setCursor(91, 30);
        snprintf(buf, sizeof(buf), "%.2f", fabs(dpload));
        display.print(buf);

        // Mode display
        display.setCursor(0, 43);
        display.print("MODE:");
        if (display_mode == ON_MODE) display.print("ON");
        else if (display_mode == BULK) display.print("MPPT");
        else if (display_mode == FLOAT_MODE) display.print("FLOAT");
        else display.print("OFF");

        // Vout target
        display.setCursor(0, 53);
        if(mode != OFF_MODE)
        {
            snprintf(buf, sizeof(buf), "VOUT:%.1fV", display_vout_target);
            display.print(buf);
        }
        else
        {
            display.print("VOUT:0.0V");
        }

        
        display.setCursor(62, 43);
        display.print("LOAD:");
        if(fabs(dpload) > 0.01f) {
            display.print("CN");
        } else {
            display.print("NC");
        }
        
        display.setCursor(62,53);
        display.print("BT:");
        if(dib > 0)
        {
            display.print("DISCHG");
        }
        else 
        {
            display.print("CHG");
        }

        display.display();

        vTaskDelay(pdMS_TO_TICKS(300));
    }
}