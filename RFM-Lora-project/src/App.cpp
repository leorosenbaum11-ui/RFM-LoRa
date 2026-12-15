#include "App.h"

inline App* App::activeApp = nullptr;

//app methods
void App::switchApp(App* newApp) {
    if (newApp != nullptr && activeApp != newApp)
    {
        activeApp = newApp;
        activeApp->onEnter();
    }
}

void App::setState(AppState newState) {
    if (currentState != newState)
    {
        currentState = newState;
        redraw = true;
    }
}

void App::nextState() {
    uint8_t next = (static_cast<uint8_t>(currentState) + 1) % static_cast<uint8_t>(AppState::COUNT);
    setState(static_cast<AppState>(next));
}

void App::prevState() {
    uint8_t total = static_cast<uint8_t>(AppState::COUNT);
    uint8_t prev = (static_cast<uint8_t>(currentState) + total - 1) % total;
    setState(static_cast<AppState>(prev));
}

//Homescreen methods
void Homescreen::onEnter() {
    tft.fillScreen(TFT_BLACK);
    redraw = true;
}

void Homescreen::handleInput(const KeyInput& input) {
    if (input.key == 0x03) //left arrow
    {
        selectedIndex = (selectedIndex == 0) ? (TOTAL - 1) : (selectedIndex - 1);
        redraw = true;
    }
    if (input.key == 0x04) //right arrow
    {
        selectedIndex = (selectedIndex + 1) % TOTAL;
        redraw = true;
    }

    if (input.key == '\n') //enter
    {
        //if enter pressed, open selected app
        App::switchApp(apps[selectedIndex]);
    }
}

void Homescreen::render() {
    if (!redraw)
    {
        return;
    }

    int32_t appWidth = (tft.width() - (PADDING * (COLS + 1))) / COLS;
    int32_t appHeight = (tft.height() - (PADDING * (ROWS + 1))) / ROWS;

    tft.setTextDatum(MC_DATUM); //center text
    tft.setTextSize(2);

    for (int row = 0; row < ROWS; row++)
    {
        for (int col = 0; col < COLS; col++)
        {   
            uint8_t index = (row * COLS) + col;
            int32_t x = PADDING + (col * (appWidth + PADDING));
            int32_t y = PADDING + (row * (appHeight + PADDING));

            uint16_t fillColor = (index == selectedIndex) ? TFT_GOLDENROD : TFT_BLACK;
            uint16_t borderColor = (index == selectedIndex) ? TFT_BLACK : TFT_GOLDENROD;

            tft.fillRoundRect(x, y, appWidth, appHeight, 6, borderColor);
            tft.fillRoundRect(x + 2, y + 2, appWidth - 4, appHeight - 4, 6, fillColor);

            tft.setTextColor(borderColor);
            tft.drawString(homescreenApps[index], x + (appWidth / 2), y + (appHeight / 2));
        }
    }

    tft.setTextDatum(TL_DATUM);
    redraw = false;
}