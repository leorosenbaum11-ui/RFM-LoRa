#include "ContactsApp.h"

void ContactsApp::drawThickOutline(int32_t x, int32_t y, int32_t w, int32_t h, uint16_t color) {
    tft.drawRect(x, y, w, h, color);
    if (w > 2 && h > 2)
    {
        tft.drawRect(x+1, y + 1, w - 2, h - 2, color);
    }
}

void ContactsApp::drawRowButton(uint8_t row, const char* label, bool isSelectable, bool isSelected) {
    int32_t w = tft.width();
    int32_t h = tft.height() / GRID_ROWS;
    int32_t y = row * h;
    if (row == GRID_ROWS - 1) h = tft.height() - y;

    //inverts to COLOR_ACCENT when selected
    uint16_t bg = (isSelectable && isSelected) ? COLOR_ACCENT : COLOR_BG;
    uint16_t fg = (isSelectable && isSelected) ? COLOR_BG : COLOR_ACCENT;

    tft.fillRect(0, y, w, h, COLOR_ACCENT);
    drawThickOutline(0, y, w, h, COLOR_ACCENT);

    tft.setTextDatum(MC_DATUM);
    tft.setTextColor(fg, bg);
    tft.drawString(label, w / 2, y + (h / 2));
}

void ContactsApp::drawRowTextbox(uint8_t row, const char* text, const char* placeholder, bool isSelected) {
    int32_t w = tft.width();
    int32_t h = tft.height() / GRID_ROWS;
    int32_t y = row * h;

    uint16_t bg = isSelected ? COLOR_GRAY : COLOR_BG;
    tft.fillRect(0, y, w, h, bg);
    drawThickOutline(0, y, w, h, COLOR_ACCENT);

    char displayStr[24];
    if (strlen(text) > 0)
    {
        snprintf(displayStr, sizeof(displayStr), "%s%s", text, isSelected ? "_" : "");
    }
    else
    {
        snprintf(displayStr, sizeof(displayStr), "%s", isSelected ? "_" : placeholder); //if no text, show either cursor if selected or placeholder if unselected
    }
    tft.drawString(displayStr, 10, y + (h / 2));
}

void ContactsApp::drawRowToggle(uint8_t row, const char* label, bool state, bool isSelected) {
    int32_t w = tft.width();
    int32_t h = tft.height() / GRID_ROWS;
    int32_t y = row * h;

    tft.fillRect(0, y, w, h, COLOR_BG);
    drawThickOutline(0, y, w, h, COLOR_ACCENT);

    //left label
    tft.setTextDatum(ML_DATUM);
    tft.setTextColor(COLOR_ACCENT, COLOR_BG);
    tft.drawString(label, 10, y + (h / 2));

    //switch
    int32_t swW = 56;
    int32_t swH = h - 14;
    int32_t swX = w - swW - 12;
    int32_t swY = y + 7;

    tft.fillRect(swX, swY, swW, swH, COLOR_GRAY);

    //sliding square
    int32_t knobSize = swH - 6;
    int32_t knobX = state ? (swX + swW - knobSize - 3) : (swX + 3);
    int32_t knobY = swY + 3;
    tft.fillRect(knobX, knobY, knobSize, knobSize, COLOR_ACCENT);

    //selection outline
    if (isSelected)
    {
        drawThickOutline(swX - 3, swY - 3, swW + 6, swH + 6, COLOR_ACCENT);
    }
}

void ContactsApp::formatNodeId(uint64_t id, char* outBuf, size_t bufLen) {
    //format 8 byte id as two 4 byte(8 uppercase character) hex codes side by side
    snprintf(outBuf, bufLen, "%08lX%08lX",
            (unsigned long)(id >> 32), (unsigned long)(id & 0xFFFFFFFFULL));
}

void ContactsApp::begin() {
    Preferences prefs;
    prefs.begin("contacts_cfg", true); //read only
    announceIntervalSec = prefs.getULong("ann_int", 30); //30 default if no interval saved yet
    autoSaveAnnounces = prefs.getBool("auto_save", false); //false default if no autosave preference yet
    prefs.end();

    //update textbox with nvs preferences
    snprintf(intervalBuf, sizeof(intervalBuf), "%lu", (unsigned long)announceIntervalSec);
    intervalLen = strlen(intervalBuf);
}

void ContactsApp::saveSettingsToNVS() {
    Preferences prefs;
    prefs.begin("contacts_cfs", false); //read/write
    prefs.putULong("ann_int", announceIntervalSec);
    prefs.putBool("auto_save", autoSaveAnnounces);
    prefs.end();
}

void ContactsApp::onAnnounceReceived(uint64_t srcId, const AnnouncePayload& ann) {
    if (srcId == IdentityManager::myNodeId)
    {
        return;
    }

    if (autoSaveAnnounces) {
        IdentityManager::addOrUpdateContact(srcId, ann.publicKey, ann.callsign);
        if (currentState == AppState::SELF) redraw = true;
        return;
    }

    //update callsign/key if nodeId is already discovered(not saved, just discovered)
    for (auto& d : discovered)
    {
        if (d.nodeId == srcId)
        {
            memcpy(d.publicKey, ann.publicKey, 32);
            strncpy(d.callsign, ann.callsign, sizeof(d.callsign) - 1);
            d.callsign[sizeof(d.callsign) - 1] = '\0';

            if (currentState == AppState::OTHER) redraw = true;
            return;
        }
    }

    //if new announce is received, add it to list of discovered(potential) contacts
    DiscoveredNode node;
    node.nodeId = srcId;
    memcpy(node.publicKey, ann.publicKey, 32);
    strncpy(node.callsign, ann.callsign, sizeof(node.callsign) - 1);
    node.callsign[sizeof(node.callsign) - 1] - '\0';
    discovered.push_back(node);

    if (currentState == AppState::OTHER) redraw = true;
}

void ContactsApp::onEnter() {
    tft.fillScreen(COLOR_BG);
    redraw = true;
}

void ContactsApp::update() {
    if (broadcastEnabled)
    {
        uint32_t now = millis();
        if (now - lastAnnounceMs >= (announceIntervalSec * 1000UL))
        {
            lastAnnounceMs = now;
            
            OutgoingPacket pkt;
            pkt.type = PacketType::ANNOUNCE;
            pkt.destNodeId = 0xFFFFFFFFFFFFFFFFULL;
            xQueueSend(txQueue, &pkt, 0);
        }
    }
}

void ContactsApp::handleInput(const KeyInput& input) {
    switch (currentState)
    {
        //OPEN tab, own data and identity update
        case AppState::OPEN:
        {
            if (input.key == 0x01) //up key, go up a button
            {
                openSelectedBtn = (openSelectedBtn == 0) ? 2 : (openSelectedBtn - 1);
                redraw = 0;
            }
            else if (input.key == 0x02) //down key, go down a button
            {
                openSelectedBtn = (openSelectedBtn + 1) % 3;
                redraw = true;
            }
            else if (input.key == '\b' || input.key == 127) //backspace key, delete last char from textbox(inputBuf)
            {
                if (inputLen > 0)
                {
                    inputBuf[--inputLen] = '\0';
                    redraw = true;
                }
            }
            else if (input.key == '\n' || input.key == '\r') //enter key
            {
                if (openSelectedBtn == 0 && inputLen > 0) //callsign update button
                {
                    IdentityManager::updateCallsignOnly(inputBuf);
                    inputLen = 0;
                    inputBuf[0] = '\0';
                }
                else if (openSelectedBtn == 1 && inputLen > 0) //new identity button
                {
                    IdentityManager::initIdentity(inputBuf, true);
                    inputLen = 0;
                    inputBuf[0] = '\0';
                }
                else if (openSelectedBtn == 2) //broadcast announce toggle switch
                {
                    broadcastEnabled = !broadcastEnabled;
                    if (broadcastEnabled)
                    {
                        lastAnnounceMs = 0;
                    }
                }
                redraw = true;
            }
            else if (input.key >= 32 && input.key <= 126 && inputLen < 15) //ASCII printable text char
            {
                inputBuf[inputLen++] = input.key;
                inputBuf[inputLen] = '\0';
                redraw = true;
            }
            break;
        }

        //SELF tab, saved contacts
        case AppState::SELF:
        {
            size_t total = IdentityManager::contacts.size();
            if (total == 0) break;

            if (input.key == 0x03) //left key, scroll left a contact
            {
                savedIndex = (savedIndex == 0) ? (total - 1) : (savedIndex - 1);
                redraw = true;
            }
            else if (input.key == 0x04) //right key, scroll right a contact
            {
                savedIndex = (savedIndex + 1) % total;
                redraw = true;
            }
            else if (input.key == '\n' || input.key == '\r') //enter key, delete contact button
            {
                IdentityManager::deleteContactAt(savedIndex);
                if (savedIndex >= IdentityManager::contacts.size() && savedIndex > 0)
                {
                    savedIndex--;
                }
                redraw = true;
            }
            break;
        }

        //OTHER tab, discovered(potential) contacts
        case AppState::OTHER:
        {
            size_t total = discovered.size();
            if (total == 0) break;
            
            size_t totalPages = (total + ITEMS_PER_PAGE - 1) / ITEMS_PER_PAGE;
            if (otherPage >= totalPages)
            {
                otherPage = totalPages - 1;
            }

            size_t startIndex = otherPage * ITEMS_PER_PAGE;
            size_t itemsOnPage = min(ITEMS_PER_PAGE, total - startIndex);

            if (input.key == 0x03) //left key, scroll left a page
            {
                otherPage = (otherPage == 0) ? (totalPages - 1) : (otherPage - 1);
                otherRowSelected = 0;
                redraw = true;
            }
            else if (input.key == 0x04) //right key, scroll right a page
            {
                otherPage = (otherPage + 1) % totalPages;
                otherRowSelected = 0;
                redraw = true;
            }
            else if (input.key == 0x01) //up key, scroll up a row/discovered contact
            {
                otherRowSelected = (otherRowSelected == 0) ? (itemsOnPage - 1) : (otherRowSelected - 1);
                redraw = true;
            }
            else if (input.key == 0x02) //down key, scroll down a row/discovered contact
            {
                otherRowSelected = (otherRowSelected + 1) % itemsOnPage;
                redraw = true;
            }
            else if (input.key == '\n' || input.key == '\r') //enter key, add selected discovered node to saved contacts
            {
                size_t actualIndex = startIndex + otherRowSelected;
                const auto& node = discovered[actualIndex];

                IdentityManager::addOrUpdateContact(node.nodeId, node.publicKey, node.callsign);
                discovered.erase(discovered.begin() + actualIndex);

                size_t newTotal = discovered.size();
                if (newTotal == 0)
                {
                    otherPage = 0;
                    otherRowSelected = 0;
                }
                else
                {
                    size_t newTotalPages = (newTotal + ITEMS_PER_PAGE - 1) / ITEMS_PER_PAGE;
                    if (otherPage >= newTotalPages)
                    {
                        otherPage = newTotalPages - 1;
                    }

                    size_t newItemsOnPage = min(ITEMS_PER_PAGE, newTotal - (otherPage * ITEMS_PER_PAGE));
                    if (otherRowSelected >= newItemsOnPage)
                    {
                        otherRowSelected = newItemsOnPage - 1;
                    }
                }
                redraw = true;
            }
            break;
        }

        //SETTINGS tab, change announce interval and toggle auto save
        case AppState::SETTINGS:
        {
            if (input.key == 0x01 || input.key == 0x02) //up key or down key, rotate button
            {
                settingsSelectedRow = (settingsSelectedRow == 0) ? 1 : 0;
                redraw = true;
            }
            else if (settingsSelectedRow == 0) //if text box selected
            {
                if ((input.key == '\b' || input.key == 127) && intervalLen > 0) //backspace key, delete last char from intervalBuf
                {
                    intervalBuf[--intervalLen] == '/0';
                    //default 30 seconds if interval textbox is left blank
                    announceIntervalSec = (intervalLen == 0) ? 30 : max(1L, atol(intervalBuf));
                    redraw = true;
                }
                else if (input.key >= '0' && input.key <= '9' && intervalLen < 4) //integer keys, add typed char to intervalBuf with max chars 4
                {
                    intervalBuf[intervalLen++] = input.key;
                    intervalBuf[intervalLen] = '\0';
                    //if 0 typed, default to 1 second
                    announceIntervalSec = max(1L, atol(intervalBuf));
                    redraw = true;
                }
                else if (input.key == '\n' || input.key == '\r') //only save to NVS when enter clicked
                {
                    saveSettingsToNVS();
                    redraw = true;
                }
            }
            else if (settingsSelectedRow == 1 && (input.key == '\n' || input.key == '\r')) //if announce autosave toggle selected and enter pressed, switch toggle
            {
                autoSaveAnnounces = !autoSaveAnnounces;
                saveSettingsToNVS();
                redraw = true;
            }
            break;
        }
    }
}

void ContactsApp::render() {
    if (!redraw) return;

    tft.setTextSize(2);
    int32_t rowH = tft.height() / GRID_ROWS;

    switch (currentState)
    {
        //OPEN tab, own data and identity update
        case AppState::OPEN:
        {
            //format top header
            char hexId[17];
            formatNodeId(IdentityManager::myNodeId, hexId, sizeof(hexId));
            char topHeader[36];
            snprintf(topHeader, sizeof(topHeader), "%s | %s", IdentityManager::myCallsign, hexId);

            //render 5 rows and fill last slot with black spacer
            drawRowButton(0, topHeader, false,  false);
            drawRowTextbox(1, inputBuf, "Enter Callsign...", true);
            drawRowButton(2, "Update Callsign", true, openSelectedBtn == 0);
            drawRowButton(3, "New Identity", true, openSelectedBtn == 1);
            drawRowToggle(4, "Broadcast ID", broadcastEnabled, openSelectedBtn == 2);
            tft.fillRect(0, 5 * rowH, tft.width(), tft.height() - (5 * rowH), COLOR_BG);
            break;
        }

        //SELF tab, saved contacts
        case AppState::SELF:
        {
            tft.fillScreen(COLOR_BG);
            size_t total = IdentityManager::contacts.size();

            if (total == 0)
            {
                drawRowButton(0, "No Saved Contacts", false, false);
                break;
            }

            if (savedIndex >= total)
            {
                savedIndex = total - 1;
            }
            const Contact& c = IdentityManager::contacts[savedIndex];

            char hexId[17];
            formatNodeId(c.nodeId, hexId, sizeof(hexId));
            char indexStr[24];
            snprintf(indexStr, sizeof(indexStr), "(%u / %u)", (unsigned)(savedIndex + 1), (unsigned)total);

            //render rows 0 - 2, rows 3 and 4 remain black spacers, then render row 5
            drawRowButton(0, c.callsign, false, false);
            drawRowButton(1, hexId, false, false);
            drawRowButton(2, indexStr, false, false);
            //3 and 4 black spacers
            drawRowButton(5, "Delete Contact", true, true);
            break;
        }

        //OTHER tab, discovered(potential) contacts
        case AppState::OTHER:
        {
            tft.fillScreen(COLOR_BG);
            size_t total = discovered.size();
            size_t totalPages = (total == 0) ? 1 : ((total + ITEMS_PER_PAGE - 1) / ITEMS_PER_PAGE);
            if (otherPage >= totalPages)
            {
                otherPage = totalPages - 1;
            }
            
            //format and render header showing page number
            char pageStr[24];
            snprintf(pageStr, sizeof(pageStr), "(%u / %u)", (unsigned)(otherPage + 1), (unsigned)(otherPage + 1), (unsigned)totalPages);
            drawRowButton(0, pageStr, false, false);

            if (total == 0) break;

            size_t startIndex = otherPage * ITEMS_PER_PAGE;
            tft.setTextSize(1); //fit callsign and 16 char nodeId hex in 320px row

            //render one callsign and nodeId pair for each contact on page
            for (uint8_t slot = 0; slot < ITEMS_PER_PAGE; slot++)
            {
                size_t itemIndex = startIndex + slot;
                if (itemIndex >= total) break;

                char hexId[17];
                formatNodeId(discovered[itemIndex].nodeId, hexId, sizeof(hexId));
                char rowLabel[36];
                snprintf(rowLabel, sizeof(rowLabel), "%s | %s", discovered[itemIndex].callsign, hexId);

                drawRowButton(slot + 1, rowLabel, true, slot == otherRowSelected);
            }
            break;
        }

        case AppState::SETTINGS:
        {
            tft.fillScreen(COLOR_BG);
            char intervalLabel[24];
            //if textbox left blank, default to 30 seconds
            if (intervalLen > 0)
            {
                snprintf(intervalLabel, sizeof(intervalLabel), "Announce Interval(sec): %s", intervalBuf);
            }
            else
            {
                snprintf(intervalLabel, sizeof(intervalLabel), "Announce Interval(sec): (30)");
            }
            drawRowTextbox(0, intervalLabel, "", settingsSelectedRow == 0);

            drawRowToggle(1, "Auto-Save Discovered Nodes", autoSaveAnnounces, settingsSelectedRow == 1);
            //rows 2-5 remain black spacers
            break;
        }
    }

    tft.setTextDatum(TL_DATUM);
    redraw = false;
}