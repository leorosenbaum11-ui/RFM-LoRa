#ifndef APP_H
#define APP_H

#include <Arduino.h>
#include "Screen.h"
#include "PinExtender.h"
#include "Keyboard.h"
#include <vector>

extern QueueHandle_t strQueue;
extern QueueHandle_t locQueue;
extern QueueHandle_t sensQueue;

enum class AppState {
    OPEN = 0, //opening screen, or homescreen
    SELF = 1, //own data for sensor apps, broadcast for radio
    OTHER = 2, //others data for sensor apps, individual encrypted messages for radio
    SETTINGS = 3,
    COUNT
};

//base app class
class App {
    protected:
        LGFX& tft; //screen reference
        AppState currentState = AppState::OPEN; //apps start open
        bool redraw = true; //flag to only occasionally redraw
    
    public:
        static App* activeApp;

        App(LGFX& display) : tft(display) {}
        virtual ~App() = default;

        //switch app, or set state(tab) of current app
        static void switchApp(App* newApp);
        void setState(AppState newState);

        void nextState();
        void prevState();

        //virtual functions for each app
        virtual void onEnter() = 0;
        virtual void update() {}
        virtual void render() = 0;
        virtual void handleInput(const KeyInput& input) = 0;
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

        App* apps[TOTAL]; //pointers to each different app for switching
        uint8_t selectedIndex = 0;
    public:
        Homescreen(LGFX& display, App* radio, App* loc, App* sens, App* contacts, App* net, App* settings)
         : App(display), apps{radio, loc, sens, contacts, net, settings} {}
        
        void onEnter() override;
        void render() override;
        void handleInput(const KeyInput& input) override;
};

#endif