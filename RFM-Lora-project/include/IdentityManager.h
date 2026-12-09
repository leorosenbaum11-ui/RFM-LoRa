#ifndef IDENTITYMANAGER_H
#define IDENTITYMANAGER_H

#include <Arduino.h>
#include <Preferences.h>
#include <SD.h>
#include <vector>
#include <mbedtls/ecdh.h>
#include <mbedtls/sha256.h>
#include <mbedtls/chachapoly.h>
#include <esp_system.h>

//contact structure
struct Contact {
    uint64_t nodeId;
    uint8_t publicKey[32];
    char callsign[16];
};

class IdentityManager {
    public:
        //ram identity details
        static uint8_t myPrivateKey[32];
        static uint8_t myPublicKey[32];
        static uint64_t myNodeId;
        static char myCallsign[16];
        static std::vector<Contact> contacts;

        //mutex for contacts
        static SemaphoreHandle_t contactsMutex;

        static bool getPublicKeyForNode(uint64_t id, uint8_t outPubKey[32]);

        static int hardwareRng(void* ctx, unsigned char* output, size_t len);

        static void initIdentity(const char* newCallsign = "Node", bool forceReset = false); //take stored identity from NVS flash to ram, or create new identity
        static void generateNewKeypair(); //generate new encryption keys to the ram identity
        static uint64_t deriveNodeId(const uint8_t pubKey[32]); //generate node id from public key
        static bool addOrUpdateContact(uint64_t id, const uint8_t pubKey[32], const char* name);
        static void updateCallsignOnly(const char* newName);
        static bool deleteContactAt(size_t index);

        static void loadContactsFromSD();
        static bool saveContactsToSD();
};

#endif