#include "App.h"

//app methods
void App::setState(AppState newState) {
    if (currentState != newState)
    {
        currentState = newState;
        redraw = true;
    }
}

//Homescreen methods
void Homescreen::onEnter() {
    tft.fillScreen(TFT_BLACK);
    redraw = true;
}

void Homescreen::update() {
    bool leftPressed = false; //replace with keyboard left pressed
    bool rightPressed = false; //replace with keyboard right pressed
    bool enterPressed = false; //replace with keyboard enter pressed
    
    if (leftPressed) 
    {
        selectedApp = (selectedApp == 0) ? (TOTAL - 1) : (selectedApp - 1);
        redraw = true;
    }
    if (rightPressed)
    {
        selectedApp = (selectedApp + 1) % TOTAL;
        redraw = true;
    }

    if (enterPressed)
    {
        //open selectedApp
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

            uint16_t fillColor = (index == selectedApp) ? TFT_GRAY : TFT_BLACK;
            uint16_t borderColor = TFT_GOLDENROD;

            tft.fillRoundRect(x, y, appWidth, appHeight, 6, borderColor);
            tft.fillRoundRect(x + 2, y + 2, appWidth - 4, appHeight - 4, 6, fillColor);

            tft.setTextColor(borderColor);
            tft.drawString(homescreenApps[index], x + (appWidth / 2), y + (appHeight / 2));
        }
    }

    tft.setTextDatum(TL_DATUM);
    redraw = false;
}