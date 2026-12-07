#include "Keyboard.h"

inline BBQ10Keyboard Keyboard::kbd;
inline volatile bool Keyboard::intTriggered = false;

void Keyboard::onKeyISR() {
    intTriggered = true;
}

bool Keyboard::begin() {
    //Wire.begin() must already be called
    kbd.begin(); //i2c address 0x1F

    pinMode(INT_PIN, INPUT_PULLUP);
    attachInterrupt(digitalPinToInterrupt(INT_PIN), onKeyISR, FALLING);

    //drain old events in stm32 FIFO
    while (kbd.keyCount() > 0)
    {
        kbd.keyEvent();
    }
    intTriggered = false;
    return true;
}

bool Keyboard::pollEvent(KeyInput& outEvent) {
    //if no interrupt trigger, dont even go through FIFO
    if (!intTriggered && digitalRead(INT_PIN) == HIGH)
    {
        return false;
    }

    //go through FIFO
    while (kbd.keyCount() > 0)
    {
        const BBQ10Keyboard::KeyEvent raw = kbd.keyEvent();
        //if it is a press or long press, fill out outEvent
        if (raw.state == BBQ10Keyboard::StatePress || raw.state == BBQ10Keyboard::StateLongPress)
        {
            outEvent.key = raw.key;
            outEvent.isPress = (raw.state == BBQ10Keyboard::StatePress);
            outEvent.isLong = (raw.state == BBQ10Keyboard::StateLongPress);
            return true; //return true immediately, core 0 will call pollEvent() again until empty FIFO
        }
    }

    //once finished polling, reset interrupt
    intTriggered = false;
    return false;
}