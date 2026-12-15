#include <Arduino.h>
#include "Transceiver.h"
#include "Screen.h"
#include "PinExtender.h"
#include "App.h"
#include <SD.h>
#include "IdentityManager.h"
#include "ContactsApp.h"

//queues
QueueHandle_t rxQueue = nullptr;
QueueHandle_t txQueue = nullptr;

//hardware classes
PinExtender extend;
LGFX tft;

//screen and sd spi
SPIClass sdSPI(HSPI);

//apps, TDL
RadioApp radioApp(tft);
LocationApp locationApp(tft);
SensorApp sensorApp(tft);
ContactsApp contactsApp(tft);
NetworkApp networkApp(tft);
SettingsApp settingsApp(tft);
Homescreen homescreenApp(tft, &radioApp, &locationApp, &sensorApp, &contactsApp, &networkApp, &settingsApp);

//radio processes go one core 1, everything else goes on core 0
void core0(void *pvParameters);

void setup() {
    Serial.begin(9600);
    
    //semaphore mutex for crash safety
    IdentityManager::contactsMutex = xSemaphoreCreateMutex();
    if (IdentityManager::contactsMutex == nullptr)
    {
        Serial.println("failed to create contactsMutex");
    }

    //set up queue for data pipeline from core to core
    rxQueue = xQueueCreate(50, sizeof(IncomingPacket));
    txQueue = xQueueCreate(10, sizeof(OutgoingPacket));
    if (rxQueue == nullptr)
    {
        Serial.println("failed to create queues, out of memory");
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
    Transceiver::process_tx_queue();

    vTaskDelay(pdMS_TO_TICKS(1));
}

void core0(void *pvParameters) {
    //init pin extender and screen
    extend.init_extender();
    extend.resetScreen();
    
    tft.init();

    tft.setRotation(1);
    tft.setBrightness(128);
    tft.setColorDepth(16);

    //set up SD card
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

    //core 0 loop
    for(;;)
    {
        //handle keypresses
        KeyInput key;
        while (Keyboard::pollEvent(key))
        {
            //global shortcuts
            if (key.key == 0x1B && App::activeApp != &homescreenApp) //esc key
            {
                App::switchApp(&homescreenApp);; //returns to homescreen
            }
            else if (key.key == 0x06 && App::activeApp != &homescreenApp) //left macro
            {
                App::activeApp->prevState();
            }
            else if (key.key == 0x07 && App::activeApp != &homescreenApp) //right macro
            {
                App::activeApp->nextState();
            }
            else if (App::activeApp != nullptr)
            {
                //let active app have access to key presses if it is not a global shortcut
                App::activeApp->handleInput(key);
            }
        }

        IncomingPacket pkt;
        while (xQueueReceive(rxQueue, &pkt, 0) == pdTRUE)
        {
            switch (pkt.type)
            {
                case PacketType::ANNOUNCE:
                    contactsApp.onAnnounceReceived(pkt.srcNodeId, pkt.data.announce);
                    break;
            }
        }

        //handle app background tasks
        contactsApp.update(); //run announce packet broadcast timer
        locationApp.update(); //run gps broadcast timer
        sensorApp.update(); //run sensor data broadcast timer

        //render activeApp
        if (App::activeApp != nullptr)
        {
            App::activeApp->render();
        }

        vTaskDelay(pdMS_TO_TICKS(15));
    }
}