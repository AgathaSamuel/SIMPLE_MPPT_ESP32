#ifndef DISPLAY_H
#define DISPLAY_H

#include <Adafruit_GFX.h>
#include <Adafruit_SH110X.h>
#include <Wire.h>

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET -1
#define OLED_SDA 5
#define OLED_SCL 17

extern Adafruit_SH1106G display;

void display_init(TwoWire *i2c_bus);
void displayTask(void *pvParameters);
    
#endif