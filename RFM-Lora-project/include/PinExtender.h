#ifndef PINEXTENDER_H
#define PINEXTENDER_H

#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_MCP23X17.h>

class PinExtender {
    private:
        //const address pins
        static constexpr uint8_t screenRstPin = 23, extenderAddr = 0x24;
        static constexpr uint8_t espIntPin = 15;

        static volatile bool intTriggered;

        static void IRAM_ATTR onInterruptISR();

    public:
        //public mcp in order to directly call digitalRead() and digitalWrite()
        Adafruit_MCP23X17 mcp;

        bool init_extender(void); //initialize mcp23017 pin extender, turn the mcp interrupt pin signal into an esp32 interrupt
        void enableInterrupt(uint8_t mcpPin); //setup specific mcp pin to trigger the interrupt
        void resetScreen(void);
};

#endif