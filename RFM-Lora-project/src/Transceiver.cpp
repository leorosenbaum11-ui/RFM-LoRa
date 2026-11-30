#include "Transceiver.h"

LR2021 Transceiver::radio = nullptr;
volatile bool Transceiver::transmittedFlag = false;
volatile bool Transceiver::receivedFlag = false;
volatile bool Transceiver::transmitting = false;
int Transceiver::transmissionState = RADIOLIB_ERR_NONE;

void Transceiver::setFlag(void) {
    if(transmitting == false)
    {
        receivedFlag = true;
    }
    else
    {
        transmittedFlag = true;
    }
}

int Transceiver::init_lr2021_lora(int frequency, int bandwidth, int spreadingFactor, int codingRate, int power) {
    radio = new Module(NSS, IRQ, NRST, BUSY);

    transmittedFlag = false;
    receivedFlag = false;
    transmitting = false;
    transmissionState = RADIOLIB_ERR_NONE;

    radio.tcxoVoltage = RadioLibTCXOVoltage_t::Voltage3V0;
    radio.irqDioNum = 7;

    //begin radio and set settings
    Serial.print(F("LR2021 Initializing ... "));
    ConfigLoRa_t config;
    config.frequency = RADIOLIB_UNIT_MEGA(frequency); //recommended 915 Mhz
    config.bandwidth = RADIOLIB_UNIT_KILO(bandwidth); //recommended 125 kHz
    config.spreadingFactor = spreadingFactor; //recommended 9
    config.codingRate = codingRate; //recommended 7
    config.power = power; //recommended 22 dBm

    int state = radio.begin(config);
    if(state == RADIOLIB_ERR_NONE)
    {
        Serial.println(F("success!"));
    } 
    else
    {
        Serial.print(F("failed, code "));
        Serial.println(state);
        return state;
    }
    radio.setIrqAction(setFlag);

    Transceiver::start_listen_irq();

    return RADIOLIB_ERR_NONE;
}

int Transceiver::start_listen_irq() {
    Serial.print(F("LR2021 Starting to listen ... "));
    int state = radio.startReceive();
    if (state == RADIOLIB_ERR_NONE)
    {
        Serial.println(F("success!"));
    }
    else
    {
        Serial.print(F("failed, code "));
        Serial.println(state);
        return state;
    }
    return RADIOLIB_ERR_NONE;
}

int Transceiver::receive_irq() {
    if(receivedFlag) //check for received data
    {
        receivedFlag = false;

        //read data into byte array
        int numBytes = radio.getPacketLength();
        byte byteArr[numBytes];
        int state = radio.readData(byteArr, numBytes);

        if(state == RADIOLIB_ERR_NONE)
        {
            if(numBytes < 17)
            {
                return RADIOLIB_ERR_PACKET_TOO_SHORT;
            }
            Serial.println(F("LR2021 Received packet! Type: "));
            
            //decryption and rxQueue stuff goes here
        }
        else if (state == RADIOLIB_ERR_CRC_MISMATCH)
        {
            Serial.println(F("CRC error! Packet malformed!"));
            
            return RADIOLIB_ERR_CRC_MISMATCH;
        }
        else
        {
            Serial.print(F("Failed, code "));
            Serial.println(state);
            return state;
        }
    }
    return RADIOLIB_ERR_NONE;
}

int Transceiver::clean_irq() {
    if(transmittedFlag) //check for finished transmission
    {
        //reset flags
        transmittedFlag = false;
        transmitting = false;

        if (transmissionState == RADIOLIB_ERR_NONE)
        {
            Serial.println("Transmission finished!");
        }
        else
        {
            Serial.print("Failed, code ");
            Serial.println(transmissionState);
        }

        radio.finishTransmit(); //clean up after transmission
        Transceiver::start_listen_irq();
        
        return transmissionState;
    }
    return RADIOLIB_ERR_NONE;
}