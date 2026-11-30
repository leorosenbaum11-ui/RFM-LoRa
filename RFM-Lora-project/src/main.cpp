#include <Arduino.h>
#include "Transceiver.h"
#include "Screen.h"
#include "PinExtender.h"
#include "App.h"
#include <SD.h>
#include "IdentityManager.h"

//queue
QueueHandle_t rxQueue = nullptr;

//hardware classes
PinExtender extend;
LGFX tft;

//apps
RadioApp radioApp(tft);

//screen and sd spi
SPIClass sdSPI(HSPI);

//radio processes go one core 1, everything else goes on core 0
void core0(void *pvParameters);

void setup() {
    Serial.begin(9600);
    //set up queue for data pipeline from core 1 to core 0
    IdentityManager::contactsMutex = xSemaphoreCreateMutex();
    if (IdentityManager::contactsMutex == nullptr)
    {
        Serial.println("failed to create contactsMutex");
    }

    rxQueue = xQueueCreate(50, 256);
    if (rxQueue == nullptr)
    {
        Serial.println("failed, out of memory");
    }

    IdentityManager::initIdentity("Node", false);

    //start core 0 task
    xTaskCreatePinnedToCore(
        core0,
        "Core0",
        8192,
        nullptr,
        1,
        nullptr,
        0
    );

    Transceiver::init_lr2021_lora(915, 125, 9, 7, 22);
}

void loop() {
    Transceiver::receive_irq();
    Transceiver::clean_irq();

    vTaskDelay(pdMS_TO_TICKS(1));
}

void core0(void *pvParameters) {
    //init pin extender and screen on core 0
    extend.init_extender();
    extend.resetScreen();
    
    tft.init();

    tft.setRotation(1);
    tft.setBrightness(128);
    tft.setColorDepth(16);

    sdSPI.begin(19, 17, 18, 6);
    if(SD.begin(6, sdSPI))
    {
        Serial.println("SD Card initialized");
        IdentityManager::loadContactsFromSD();
    }
    else
    {
        Serial.println("SD Card mount failed");
    }
}