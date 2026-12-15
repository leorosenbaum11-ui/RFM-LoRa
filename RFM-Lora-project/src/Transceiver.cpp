#include "Transceiver.h"

LR2021 Transceiver::radio = nullptr;
volatile bool Transceiver::transmittedFlag = false;
volatile bool Transceiver::receivedFlag = false;
volatile bool Transceiver::transmitting = false;
int Transceiver::transmissionState = RADIOLIB_ERR_NONE;

void Transceiver::setFlag(void) {
    if(transmitting == false)
    {
        receivedFlag = true;
    }
    else
    {
        transmittedFlag = true;
    }
}

int Transceiver::init_lr2021_lora(int frequency, int bandwidth, int spreadingFactor, int codingRate, int power) {
    radio = new Module(NSS, IRQ, NRST, BUSY);

    transmittedFlag = false;
    receivedFlag = false;
    transmitting = false;
    transmissionState = RADIOLIB_ERR_NONE;

    radio.tcxoVoltage = RadioLibTCXOVoltage_t::Voltage3V0;
    radio.irqDioNum = 7;

    //begin radio and set settings
    Serial.print(F("LR2021 Initializing ... "));
    ConfigLoRa_t config;
    config.frequency = RADIOLIB_UNIT_MEGA(frequency); //recommended 915 Mhz
    config.bandwidth = RADIOLIB_UNIT_KILO(bandwidth); //recommended 125 kHz
    config.spreadingFactor = spreadingFactor; //recommended 9
    config.codingRate = codingRate; //recommended 7
    config.power = power; //recommended 22 dBm

    int state = radio.begin(config);
    if(state == RADIOLIB_ERR_NONE)
    {
        Serial.println(F("success!"));
    } 
    else
    {
        Serial.print(F("failed, code "));
        Serial.println(state);
        return state;
    }
    radio.setIrqAction(setFlag);

    start_listen_irq();

    return RADIOLIB_ERR_NONE;
}

int Transceiver::start_listen_irq() {
    Serial.print(F("LR2021 Starting to listen ... "));
    int state = radio.startReceive();
    if (state == RADIOLIB_ERR_NONE)
    {
        Serial.println(F("success!"));
    }
    else
    {
        Serial.print(F("failed, code "));
        Serial.println(state);
        return state;
    }
    return RADIOLIB_ERR_NONE;
}

int Transceiver::transmitRawAsync(uint8_t* buffer, size_t len) {
    if (transmitting) return RADIOLIB_ERR_TX_TIMEOUT; //busy

    transmitting = true;
    transmittedFlag = false;
    transmissionState = radio.startTransmit(buffer, len);

    if (transmissionState != RADIOLIB_ERR_NONE)
    {
        Serial.print(F("Transmission failed, code: "));
        Serial.println(transmissionState);
        transmitting = false;
        start_listen_irq();
    }
    return transmissionState;
}

//-------------------
//open text broadcast
//-------------------
int Transceiver::transmitOpenText(const char* text) {
    size_t textLen = strnlen(text, sizeof(TextPayload::text) - 1);
    uint8_t packet[17 + sizeof(TextPayload::text)]; //packet byte arr to send

    //build packet
    packet[0] = openTextHeader;
    uint64_t dest = BROADCAST_ID;
    memcpy(&packet[1], &dest, 8);
    memcpy(&packet[9], &IdentityManager::myNodeId, 8);
    memcpy(&packet[17], text, textLen);
    packet[17 + textLen] = '\0';

    return transmitRawAsync(packet, 17 + textLen + 1);
}

//-----------------------------
//encrypted 1 to 1 text message
//-----------------------------
int Transceiver::transmitEncryptText(uint64_t destId, const char* text) {
    uint8_t theirPub[32];
    if (!IdentityManager::getPublicKeyForNode(destId, theirPub))
    {
        Serial.println(F("Failed, recipient address not in contacts"));
        return RADIOLIB_ERR_INVALID_CALLSIGN;
    }

    size_t textLen = strnlen(text, sizeof(TextPayload::text) - 1) + 1;
    uint8_t packet[255];

    //encrypt packet
    size_t totalLen = CryptoEngine::encryptPacket(
        encryptedTextHeader, destId, theirPub,
        (const uint8_t*)text, textLen, packet
    );

    if (totalLen == 0) return RADIOLIB_ERR_UNKNOWN;
    return transmitRawAsync(packet, totalLen);
}

//-----------------------------------------------------------
//location (broadcast if no second parameter, else encrypted)
//-----------------------------------------------------------
int Transceiver::transmitLocation(const LocationPayload& loc, uint64_t destId) {
    uint8_t packet[255];

    if (destId == BROADCAST_ID) {
        //build packet if broadcasting
        packet[0] = locationHeader;
        memcpy(&packet[1], &destId, 8);
        memcpy(&packet[9], &IdentityManager::myNodeId, 8);
        memcpy(&packet[17], &loc, sizeof(LocationPayload));

        return transmitRawAsync(packet, 17 + sizeof(LocationPayload));
    }
    else
    {
        uint8_t theirPub[32];
        if (!IdentityManager::getPublicKeyForNode(destId, theirPub))
        {
            Serial.println(F("Failed, recipient address not in contacts"));
            return RADIOLIB_ERR_INVALID_CALLSIGN;
        }

        //encrypt packet if sending individually
        size_t totalLen = CryptoEngine::encryptPacket(
            locationHeader, destId, theirPub,
            (const uint8_t*)&loc, sizeof(LocationPayload), packet
        );

        return (totalLen > 0) ? transmitRawAsync(packet, totalLen) : RADIOLIB_ERR_PACKET_TOO_SHORT;
    }
}

//--------------------------------------------------------------
//sensor data (broadcast if no second parameter, else encrypted)
//--------------------------------------------------------------
int Transceiver::transmitSensor(const SensorPayload& sens, uint64_t destId) {
    uint8_t packet[255];

    if (destId == BROADCAST_ID)
    {
        //build packet if broadcasting
        packet[0] = sensorHeader;
        memcpy(&packet[1], &destId, 8);
        memcpy(&packet[9], &IdentityManager::myNodeId, 8);
        memcpy(&packet[17], &sens, sizeof(SensorPayload));

        return transmitRawAsync(packet, 17 + sizeof(SensorPayload));
    }
    else
    {
        uint8_t theirPub[32];
        if (!IdentityManager::getPublicKeyForNode(destId, theirPub))
        {
            Serial.println(F("Failed, recipient address not in contacts"));
            return RADIOLIB_ERR_INVALID_CALLSIGN;
        }

        //encrypt packet if sending individually
        size_t totalLen = CryptoEngine::encryptPacket(
            sensorHeader, destId, theirPub,
            (const uint8_t*)&sens, sizeof(SensorPayload), packet
        );

        return (totalLen > 0) ? transmitRawAsync(packet, totalLen) : RADIOLIB_ERR_PACKET_TOO_SHORT;
    }
}

//---------------------------------------------------------
//identity exchange packet for wireless contact acquirement
//---------------------------------------------------------
int Transceiver::transmitAnnounce() {
    //build announce payload with your own data - myNodeId, myPublicKey, myCallsign
    AnnouncePayload ann;
    memcpy(ann.publicKey, IdentityManager::myPublicKey, 32);
    strncpy(ann.callsign, IdentityManager::myCallsign, sizeof(ann.callsign) - 1);
    ann.callsign[sizeof(ann.callsign) - 1] = '\0';

    //build full packet with announce payload
    uint8_t packet[17 + sizeof(AnnouncePayload)];
    packet[0] = announceHeader;
    uint64_t dest = BROADCAST_ID;
    memcpy(&packet[1], &dest, 8);
    memcpy(&packet[9], &IdentityManager::myNodeId, 8);
    memcpy(&packet[17], &ann, sizeof(AnnouncePayload));

    return transmitRawAsync(packet, sizeof(packet));
}

void Transceiver::process_tx_queue() {
    //wait until finished transmitting
    if (transmitting) return;

    OutgoingPacket pkt;
    if (xQueueReceive(txQueue, &pkt, 0) == pdTRUE)
    {
        switch (pkt.type)
        {
            case PacketType::OPEN_TEXT:
                transmitOpenText(pkt.data.text.text);
                break;

            case PacketType::ENCRYPTED_TEXT:
                transmitEncryptText(pkt.destNodeId, pkt.data.text.text);
                break;

            case PacketType::LOCATION:
                transmitLocation(pkt.data.loc, pkt.destNodeId);
                break;

            case PacketType::SENSOR:
                transmitSensor(pkt.data.sens, pkt.destNodeId);
                break;

            case PacketType::ANNOUNCE:
                transmitAnnounce();
                break;
        }
    }
}

int Transceiver::receive_irq() {
    //check for packet received
    if (!receivedFlag)
    {
        return RADIOLIB_ERR_NONE;
    }
    receivedFlag = false;

    int numBytes = radio.getPacketLength();
    //check for packet out of boundaries
    if (numBytes <= 0 || numBytes > 255)
    {
        start_listen_irq();
        return RADIOLIB_ERR_PACKET_TOO_SHORT;
    }

    uint8_t byteArr[255];
    int state = radio.readData(byteArr, numBytes);

    //check for packet reception error, including CRC mismatch
    if (state != RADIOLIB_ERR_NONE)
    {
        start_listen_irq();
        return state;
    }

    //check for packet with no header
    if (numBytes < 17)
    {
        return RADIOLIB_ERR_PACKET_TOO_SHORT;
    }

    uint8_t pktType = byteArr[0];
    uint64_t destId = 0;
    uint64_t srcId = 0;
    memcpy(&destId, &byteArr[1], 8);
    memcpy(&srcId, &byteArr[9], 8);

    //drop individual packets meant for someone else
    bool isBroadcast = (destId == BROADCAST_ID);
    if (!isBroadcast && destId != IdentityManager::myNodeId)
    {
        return RADIOLIB_ERR_NONE;
    }

    uint8_t plainBuf[255];
    int plainLen = 0;

    //check for broadcast, if so add to buffer
    if (isBroadcast)
    {
        plainLen = numBytes - 17;
        memcpy(plainBuf, &byteArr[17], plainLen);
    }
    else //else if encrypted, decrypt then add to buffer
    {
        uint8_t senderPub[32];
        if (!IdentityManager::getPublicKeyForNode(srcId, senderPub))
        {
            Serial.println(F("Unknown sender ID for encrypted broadcast, cannot decrypt"));
            return RADIOLIB_ERR_NONE;
        }

        plainLen = CryptoEngine::decryptPacket(byteArr, numBytes, senderPub, plainBuf);
        if (plainLen < 0)
        {
            Serial.println(F("Decryption/auth tag failed, packet dropped"));
            return RADIOLIB_ERR_CRC_MISMATCH;
        }
    }

    //build IncomingPacket struct for core 0 / rxQueue
    IncomingPacket pkt;
    pkt.srcNodeId = srcId;
    pkt.rssi = radio.getRSSI();
    pkt.snr = radio.getSNR();

    //build each different packet type depending on the header
    switch (pktType)
    {
        case openTextHeader:
            if (!isBroadcast)
            {
                return RADIOLIB_ERR_NONE;
            }
            pkt.type = PacketType::OPEN_TEXT;
            memset(pkt.data.text.text, 0, sizeof(pkt.data.text.text));
            memcpy(pkt.data.text.text, plainBuf, min((size_t)plainLen, sizeof(pkt.data.text.text) - 1));
            break;
        
        case encryptedTextHeader:
            if (isBroadcast) return RADIOLIB_ERR_NONE;
            pkt.type = PacketType::ENCRYPTED_TEXT;
            memset(pkt.data.text.text, 0, sizeof(pkt.data.text.text));
            memcpy(pkt.data.text.text, plainBuf, min((size_t)plainLen, sizeof(pkt.data.text.text) - 1));
            break;
        
        case locationHeader:
            if (plainLen < (int)sizeof(LocationPayload))
            {
                return RADIOLIB_ERR_PACKET_TOO_SHORT;
            }
            pkt.type = PacketType::LOCATION;
            memcpy(&pkt.data.loc, plainBuf, sizeof(LocationPayload));
            break;

        case sensorHeader:
            if (plainLen < (int)sizeof(SensorPayload))
            {
                return RADIOLIB_ERR_PACKET_TOO_SHORT;
            }
            pkt.type = PacketType::SENSOR;
            memcpy(&pkt.data.sens, plainBuf, sizeof(SensorPayload));
            break;

        case announceHeader:
            if (!isBroadcast || plainLen < (int)sizeof(AnnouncePayload))
            {
                return RADIOLIB_ERR_PACKET_TOO_SHORT;
            }
            pkt.type = PacketType::ANNOUNCE;
            memcpy(&pkt.data.announce, plainBuf, sizeof(AnnouncePayload));
            break;

        default:
            return RADIOLIB_ERR_NONE;
    }

    //send completed IncomingPacket to rxQueue
    xQueueSend(rxQueue, &pkt, 0);
    return RADIOLIB_ERR_NONE;
}

int Transceiver::clean_irq() {
    if(transmittedFlag) //check for finished transmission
    {
        //reset flags
        transmittedFlag = false;
        transmitting = false;

        if (transmissionState == RADIOLIB_ERR_NONE)
        {
            Serial.println("Transmission finished!");
        }
        else
        {
            Serial.print("Failed, code ");
            Serial.println(transmissionState);
        }

        radio.finishTransmit(); //clean up after transmission
        start_listen_irq();
        
        return transmissionState;
    }
    return RADIOLIB_ERR_NONE;
}