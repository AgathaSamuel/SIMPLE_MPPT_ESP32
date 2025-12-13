#include "Buzzer.h"

Buzzer::Buzzer(uint8_t buzzerPin) {
    pin = buzzerPin;
    currentPattern = PATTERN_NONE;
    lastUpdateTime = 0;
    patternStep = 0;
    isActive = false;
}

void Buzzer::begin() {
    pinMode(pin, OUTPUT);
    buzzerOff();
}

void Buzzer::buzzerOn() {
    digitalWrite(pin, HIGH);
    isActive = true;
}

void Buzzer::buzzerOff() {
    digitalWrite(pin, LOW);
    isActive = false;
}

void Buzzer::playPattern(BuzzerPattern pattern) {
    currentPattern = pattern;
    patternStep = 0;
    lastUpdateTime = millis();
    buzzerOn();
}

void Buzzer::stop() {
    currentPattern = PATTERN_NONE;
    patternStep = 0;
    buzzerOff();
}

bool Buzzer::isPlaying() {
    return currentPattern != PATTERN_NONE;
}

void Buzzer::update() {
    if (currentPattern == PATTERN_NONE) {
        return;
    }
    
    unsigned long currentTime = millis();
    unsigned long elapsed = currentTime - lastUpdateTime;
    
    switch (currentPattern) {
        case PATTERN_OFF_MODE:
            // Step 0: ON (100ms) -> Step 1: OFF -> Done
            if (patternStep == 0 && elapsed >= SHORT_BEEP) {
                buzzerOff();
                patternStep++;
                lastUpdateTime = currentTime;
            } else if (patternStep == 1 && elapsed >= PAUSE_SHORT) {
                currentPattern = PATTERN_NONE;
                patternStep = 0;
            }
            break;
            
        case PATTERN_ON_MODE:
            // Step 0: ON -> Step 1: OFF -> Step 2: ON -> Step 3: OFF -> Done
            if (patternStep == 0 && elapsed >= SHORT_BEEP) {
                buzzerOff();
                patternStep++;
                lastUpdateTime = currentTime;
            } else if (patternStep == 1 && elapsed >= PAUSE_SHORT) {
                buzzerOn();
                patternStep++;
                lastUpdateTime = currentTime;
            } else if (patternStep == 2 && elapsed >= SHORT_BEEP) {
                buzzerOff();
                patternStep++;
                lastUpdateTime = currentTime;
            } else if (patternStep == 3 && elapsed >= PAUSE_LONG) {
                currentPattern = PATTERN_NONE;
                patternStep = 0;
            }
            break;
            
        case PATTERN_BULK_MODE:
            // Step 0: ON -> Step 1: OFF -> Step 2: ON -> Step 3: OFF -> 
            // Step 4: ON -> Step 5: OFF -> Done
            if (patternStep == 0 && elapsed >= SHORT_BEEP) {
                buzzerOff();
                patternStep++;
                lastUpdateTime = currentTime;
            } else if (patternStep == 1 && elapsed >= PAUSE_SHORT) {
                buzzerOn();
                patternStep++;
                lastUpdateTime = currentTime;
            } else if (patternStep == 2 && elapsed >= SHORT_BEEP) {
                buzzerOff();
                patternStep++;
                lastUpdateTime = currentTime;
            } else if (patternStep == 3 && elapsed >= PAUSE_SHORT) {
                buzzerOn();
                patternStep++;
                lastUpdateTime = currentTime;
            } else if (patternStep == 4 && elapsed >= SHORT_BEEP) {
                buzzerOff();
                patternStep++;
                lastUpdateTime = currentTime;
            } else if (patternStep == 5 && elapsed >= PAUSE_LONG) {
                currentPattern = PATTERN_NONE;
                patternStep = 0;
            }
            break;
            
        case PATTERN_FLOAT_MODE:
            // Step 0: LONG ON -> Step 1: OFF -> Step 2: SHORT ON -> 
            // Step 3: OFF -> Step 4: SHORT ON -> Step 5: OFF -> Done
            if (patternStep == 0 && elapsed >= LONG_BEEP) {
                buzzerOff();
                patternStep++;
                lastUpdateTime = currentTime;
            } else if (patternStep == 1 && elapsed >= PAUSE_SHORT) {
                buzzerOn();
                patternStep++;
                lastUpdateTime = currentTime;
            } else if (patternStep == 2 && elapsed >= SHORT_BEEP) {
                buzzerOff();
                patternStep++;
                lastUpdateTime = currentTime;
            } else if (patternStep == 3 && elapsed >= PAUSE_SHORT) {
                buzzerOn();
                patternStep++;
                lastUpdateTime = currentTime;
            } else if (patternStep == 4 && elapsed >= SHORT_BEEP) {
                buzzerOff();
                patternStep++;
                lastUpdateTime = currentTime;
            } else if (patternStep == 5 && elapsed >= PAUSE_LONG) {
                currentPattern = PATTERN_NONE;
                patternStep = 0;
            }
            break;
            
        default:
            currentPattern = PATTERN_NONE;
            break;
    }
}