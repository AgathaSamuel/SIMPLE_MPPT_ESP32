#ifndef BUZZER_H
#define BUZZER_H

#include <Arduino.h>



enum BuzzerPattern {
    PATTERN_NONE = 0,
    PATTERN_OFF_MODE,         // 1x beep pendek
    PATTERN_ON_MODE,          // 2x beep pendek
    PATTERN_BULK_MODE,        // 3x beep pendek
    PATTERN_FLOAT_MODE        // 1x panjang, 2x pendek
};

class Buzzer {
private:
    uint8_t pin;
    BuzzerPattern currentPattern;
    unsigned long lastUpdateTime;
    uint8_t patternStep;
    bool isActive;
    
    // Durasi dalam milliseconds
    const uint16_t SHORT_BEEP = 100;
    const uint16_t LONG_BEEP = 500;
    const uint16_t PAUSE_SHORT = 150;
    const uint16_t PAUSE_LONG = 300;
    
    void buzzerOn();
    void buzzerOff();
    
public:
    Buzzer(uint8_t buzzerPin);
    void begin();
    void update();
    void playPattern(BuzzerPattern pattern);
    void stop();
    bool isPlaying();
};

#endif