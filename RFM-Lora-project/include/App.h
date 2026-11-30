#ifndef APP_H
#define APP_H

#include <Arduino.h>
#include "Screen.h"
#include "PinExtender.h"
#include <vector>

extern QueueHandle_t strQueue;
extern QueueHandle_t locQueue;
extern QueueHandle_t sensQueue;

enum class AppState {
    OPEN, //opening screen, or homescreen
    SELF, //own data for sensor apps, broadcast for radio
    OTHER, //others data for sensor apps, individual encrypted messages for radio
    NEARBY, //specially for contacts, nearby broadcast keys
    SETTINGS
};

//base app class
class App {
    protected:
        LGFX& tft; //screen reference
        AppState currentState = AppState::OPEN; //apps start open
        bool redraw = true; //flag to only occasionally redraw
    
    public:
        App(LGFX& display) : tft(display) {}
        virtual ~App() = default;

        void setState(AppState newState);

        //virtual functions for each app
        virtual void onEnter() = 0;
        virtual void update() = 0;
        virtual void render() = 0;
};

//homescreen app, will switch to other apps
class Homescreen : public App {
    private:
        static constexpr uint8_t ROWS = 2;
        static constexpr uint8_t COLS = 3;
        static constexpr uint8_t TOTAL = ROWS * COLS;
        static constexpr int32_t PADDING = 8;

        const char* homescreenApps[TOTAL] = {
            "Radio", "Location", "Sensor",
            "Contacts", "Network", "Settings"
        };

        uint8_t selectedApp = 0;
    public:
        Homescreen(LGFX& display) : App(display) {}
        
        void onEnter() override;
        void update() override;
        void render() override;
};

class RadioApp : public App {
    private:
        std::vector<String> history;

    public:
        RadioApp(LGFX& display) : App(display) {}

        void onEnter() override;
        void update() override;
        void render() override;
};

#endif