#ifndef TRANSCEIVER_H
#define TRANSCEIVER_H

#include <Arduino.h>
#include <SPI.h>
#include <RadioLib.h>
#include "RadioTypes.h"
#include "IdentityManager.h"
#include "CryptoEngine.h"

//queues for data to go from core to core
extern QueueHandle_t rxQueue;
extern QueueHandle_t txQueue;

class Transceiver {
    private:
        static const int NSS = 9, IRQ = 5, NRST = 11, BUSY = 10;
        static constexpr uint64_t BROADCAST_ID = 0xFFFFFFFFFFFFFFFFULL;
        static LR2021 radio;

        static constexpr uint8_t openTextHeader = 0x01,
                                 encryptedTextHeader = 0x02, 
                                 locationHeader = 0x03,
                                 sensorHeader = 0x04,
                                 announceHeader = 0x05;


        //flags
        volatile static bool transmittedFlag;
        volatile static bool receivedFlag;
        volatile static bool transmitting;

        static int transmissionState;

        //helper for sending raw bytes
        static int transmitRawAsync(uint8_t* buffer, size_t len);

    public:
        #if defined(ESP8266) || defined(ESP32)
            ICACHE_RAM_ATTR
        #endif
        static void setFlag(void);

        static int init_lr2021_lora(int frequency, int bandwidth, int spreadingFactor, int codingRate, int power); //set up radio
        static int start_listen_irq(); //start listening

        static int transmitOpenText(const char* text);
        static int transmitEncryptText(uint64_t destId, const char* text);
        static int transmitLocation(const LocationPayload& loc, uint64_t destId = BROADCAST_ID);
        static int transmitSensor(const SensorPayload& sens, uint64_t destId = BROADCAST_ID);
        static int transmitAnnounce();

        static void process_tx_queue(); //drain transmission requests from apps and send the required packet type
        static int receive_irq(); //receive check, place in core 1 loop, decrypts data and places in rxQueue
        static int clean_irq(); //clean up finished transmission, place in core 1 loop
};

#endif