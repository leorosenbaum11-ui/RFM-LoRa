#ifndef PINEXTENDER_H
#define PINEXTENDER_H

#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_MCP23X17.h>

class PinExtender {
    private:
        //const address pins
        static constexpr uint8_t screenRstPin = 23, extenderAddr = 0x24;

    public:
        //public mcp in order to directly call digitalRead() and digitalWrite()
        Adafruit_MCP23X17 mcp;

        bool init_extender(void);
        void resetScreen(void);
};

#endif