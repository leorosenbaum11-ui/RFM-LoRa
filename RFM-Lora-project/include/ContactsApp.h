#ifndef CONTACTSAPP_H
#define CONTACTSAPP_H

#include <Arduino.h>
#include "App.h"
#include "IdentityManager.h"
#include "RadioTypes.h"
#include <vector>

struct DiscoveredNode {
    uint64_t nodeId;
    uint8_t publicKey[32];
    char callsign[16];
};

class ContactsApp : public App {
    private:
        static constexpr uint8_t GRID_ROWS = 6;
        static constexpr uint16_t COLOR_BG = TFT_BLACK;
        static constexpr uint16_t COLOR_ACCENT = TFT_GOLDENROD;
        static constexpr uint16_t COLOR_GRAY = TFT_DARKGREY;

        //OPEN tab  - show self data
        char inputBuf[16] = {0};
        uint8_t inputLen = 0;
        uint8_t openSelectedBtn = 0; //0 = update callsign, 1 = new identity, 2 = broadcast announce toggle
        bool broadcastEnabled = false;
        uint32_t lastAnnounceMs = 0;

        //SELF tab  - show saved contacts
        size_t savedIndex = 0;

        //OTHER tab - show discovered nodes
        std::vector<DiscoveredNode> discovered;
        size_t otherPage = 0;
        uint8_t otherRowSelected = 0;
        static constexpr size_t ITEMS_PER_PAGE = 5; //row 0 = page count, other 5 are discovered nodes

        //SETTINGS tab
        uint8_t settingsSelectedRow = 0; //0 = interval textbox, 1 = auto save toggle
        char intervalBuf[6] = "30";
        uint8_t intervalLen = 2;
        uint32_t announceIntervalSec = 30;
        bool autoSaveAnnounces = false;

        //drawing
        void drawThickOutline(int32_t x, int32_t y, int32_t w, int32_t h, uint16_t color);
        void drawRowButton(uint8_t row, const char* label, bool isSelectable, bool isSelected);
        void drawRowTextbox(uint8_t row, const char* text, const char* placeholder, bool isSelected);
        void drawRowToggle(uint8_t row, const char* label, bool state, bool isSelected);

        static void formatNodeId(uint64_t id, char* outBuf, size_t bufLen);

    public:
        ContactsApp(LGFX& display) : App(display) {}

        //NVS flash helpers, store interval and autosave preferences
        void begin();
        void saveSettingsToNVS();

        //background packet handler for core 0 rxQueue router
        void onAnnounceReceived(uint64_t srcId, const AnnouncePayload& ann);

        void onEnter() override;
        void update() override;
        void handleInput(const KeyInput& input) override;
        void render() override;
};

#endif