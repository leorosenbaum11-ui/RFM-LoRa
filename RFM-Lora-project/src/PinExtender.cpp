#include "PinExtender.h"

void PinExtender::onInterruptISR() {
    //to do: add pin distinction for interrupts
    intTriggered = true;
}

bool PinExtender::init_extender(void) {
    Wire.begin();
    if (!mcp.begin_I2C(extenderAddr))
    {
        return false;
    }

    //reset screen at extender init since LGFX can't call it
    mcp.pinMode(screenRstPin, OUTPUT);
    mcp.digitalWrite(screenRstPin, HIGH);

    //init mcp interrupt pin
    mcp.setupInterrupts(true, false, LOW);

    //make esp32 hardware interrupt to trigger when mcp interrupt triggers
    pinMode(espIntPin, INPUT_PULLUP);
    attachInterrupt(digitalPinToInterrupt(espIntPin), onInterruptISR, FALLING);

    return true;
}

void PinExtender::enableInterrupt(uint8_t mcpPin) {
    mcp.pinMode(mcpPin, INPUT_PULLUP);
    mcp.setupInterruptPin(mcpPin, CHANGE);
    
}

void PinExtender::resetScreen(void) {
    mcp.digitalWrite(screenRstPin, LOW);
    vTaskDelay(pdMS_TO_TICKS(20));
    mcp.digitalWrite(screenRstPin, HIGH);
    vTaskDelay(pdMS_TO_TICKS(150));
}