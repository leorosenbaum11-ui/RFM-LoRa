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

//screen and sd spi
SPIClass sdSPI(HSPI);

//apps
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

        //update and render activeApp
        if (App::activeApp != nullptr)
        {
            App::activeApp->update();
            App::activeApp->render();
        }

        vTaskDelay(pdMS_TO_TICKS(15));
    }
}