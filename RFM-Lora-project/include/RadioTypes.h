#ifndef RADIOTYPES_H
#define RADIOTYPES_H

#include <Arduino.h>

//different packet types able to be sent
enum class PacketType : uint8_t {
    OPEN_TEXT, //Radio - SELF
    ENCRYPTED_TEXT, //Radio - OTHER
    LOCATION, //Location - OTHER
    SENSOR, //Sensor - OTHER
    ANNOUNCE //Contacts - NEARBY
};

//different types of payloads
struct TextPayload {
    char text[210];
};

struct LocationPayload {
    double lat;
    double lon;
    float alt;
};

struct SensorPayload {
    float accelX, accelY, accelZ;
    float magX, magY, magZ;
    float temp;
    float humid;
    float pres;
};

struct AnnouncePayload {
    uint8_t publicKey[32];
    char callsign[16];
};

//full packet structure
struct IncomingPacket {
    PacketType type;
    uint64_t srcNodeId;
    float rssi;
    float snr;

    //union so only how much memory from one type is used
    union {
        TextPayload text;
        LocationPayload loc;
        SensorPayload sens;
        AnnouncePayload announce;
    } data;

    IncomingPacket() {}
};

struct OutgoingPacket {
    PacketType type;
    uint64_t destNodeId; //0xFFFFFFFFFFFFFFFFULL for broadcast

    union {
        TextPayload text;
        LocationPayload loc;
        SensorPayload sens;
        //no payload needed for announce since it uses your own data no matter what
    } data;

    OutgoingPacket() {}
};

#endif