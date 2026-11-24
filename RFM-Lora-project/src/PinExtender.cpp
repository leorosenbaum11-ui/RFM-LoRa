#include "PinExtender.h"

bool PinExtender::init_extender(void) {
    Wire.begin();
    if (!mcp.begin_I2C(extenderAddr))
    {
        return false;
    }

    //reset screen at extender init since LGFX can't call it
    mcp.pinMode(screenRstPin, OUTPUT);
    mcp.digitalWrite(screenRstPin, HIGH);
    return true;
}

void PinExtender::resetScreen(void) {
    mcp.digitalWrite(screenRstPin, LOW);
    vTaskDelay(pdMS_TO_TICKS(20));
    mcp.digitalWrite(screenRstPin, HIGH);
    vTaskDelay(pdMS_TO_TICKS(150));
}