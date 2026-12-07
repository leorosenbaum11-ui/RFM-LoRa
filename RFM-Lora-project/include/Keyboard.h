#ifndef KEYBOARD_H
#define KEYBOARD_H

#include <Arduino.h>
#include <BBQ10Keyboard.h>

struct KeyInput {
    char key; //ASCII char
    bool isPress; //true on initial press, if longer than ~500ms switches to isLong
    bool isLong; //switches to this if key is held for longer than 500ms
};

class Keyboard {
    private:
        static constexpr uint8_t INT_PIN = 15;
        static BBQ10Keyboard kbd;
        static volatile bool intTriggered;

        static void IRAM_ATTR onKeyISR();

    public:
        static bool begin();
        static bool pollEvent(KeyInput& outEvent);
};

#endif