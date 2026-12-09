#include "IdentityManager.h"

uint8_t IdentityManager::myPrivateKey[32] = {0};
uint8_t IdentityManager::myPublicKey[32] = {0};
uint64_t IdentityManager::myNodeId = 0;
char IdentityManager::myCallsign[16] = {0};
std::vector<Contact> IdentityManager::contacts;
SemaphoreHandle_t IdentityManager::contactsMutex = nullptr;

bool IdentityManager::getPublicKeyForNode(uint64_t id, uint8_t outPubKey[32]) {
    if (contactsMutex) xSemaphoreTake(contactsMutex, portMAX_DELAY);

    bool found = false;
    for(const auto& c : contacts)
    {
        if (c.nodeId == id)
        {
            memcpy(outPubKey, c.publicKey, 32);
            found = true;
            break;
        }
    }
    if (contactsMutex) xSemaphoreGive(contactsMutex);
    return found;
}

int IdentityManager::hardwareRng(void* ctx, unsigned char* output, size_t len) {
    esp_fill_random(output, len);
    return 0;
}

void IdentityManager::initIdentity(const char* newCallsign = "Node", bool forceReset = false) {
    //create NVS memory folder for self identity
    Preferences prefs;
    prefs.begin("radio_id", false);

    //if identity is already in NVS file, load it into ram
    if (!forceReset && prefs.isKey("priv") && prefs.isKey("pub"))
    {
        //set ram identity to NVS flash identity
        prefs.getBytes("priv", myPrivateKey, 32);
        prefs.getBytes("pub", myPublicKey, 32);
        prefs.getString("name", myCallsign, sizeof(myCallsign));
    }
    else //if not, create identity and store in NVS partition
    {
        IdentityManager::generateNewKeypair(); //set ram identity to new generated keypairs

        strncpy(myCallsign, newCallsign, sizeof(myCallsign) - 1);
        myCallsign[sizeof(myCallsign) - 1] = '\0';

        //add ram identity to NVS flash
        prefs.putBytes("priv", myPrivateKey, 32);
        prefs.putBytes("pub", myPublicKey, 32);
        prefs.putString("name", myCallsign);
    }
    prefs.end();

    myNodeId = deriveNodeId(myPublicKey);
}

void IdentityManager::generateNewKeypair() {
    //set up elliptic curve diffie hellman struct with curve25519
    mbedtls_ecdh_context ctx;
    mbedtls_ecdh_init(&ctx);
    mbedtls_ecdh_setup(&ctx, MBEDTLS_ECP_DP_CURVE25519);

    //generate private scalar d, and public curve point Q
    mbedtls_ecdh_gen_public(&ctx.grp, &ctx.d, &ctx.Q, hardwareRng, nullptr);

    //write keys to ram identity
    mbedtls_mpi_write_binary_le(&ctx.d, myPrivateKey, 32);
    mbedtls_mpi_write_binary_le(&ctx.Q.X, myPublicKey, 32);

    mbedtls_ecdh_free(&ctx);
}

uint64_t IdentityManager::deriveNodeId(const uint8_t pubKey[32]) {
    uint8_t hash[32];
    //hash public key with SHA-256
    mbedtls_sha256(pubKey, 32, hash, 0);

    //return first 8 bytes
    uint64_t id = 0;
    memcpy(&id, hash, 8);
    return id;
}

bool IdentityManager::addOrUpdateContact(uint64_t id, const uint8_t pubKey[32], const char* name) {
    if(contactsMutex) xSemaphoreTake(contactsMutex, portMAX_DELAY);

    bool found = false;
    //check if contact already exists by nodeId
    for (auto& c : contacts)
    {
        if (c.nodeId == id)
        {
            memcpy(c.publicKey, pubKey, 32);
            strncpy(c.callsign, name, sizeof(c.callsign) - 1);
            c.callsign[sizeof(c.callsign) - 1] = '\0';
            found = true;
            break;
        }
    }

    //if it doesnt exists, create new contact
    if (!found)
    {
        Contact newC;
        newC.nodeId = id;
        memcpy(newC.publicKey, pubKey, 32);
        strncpy(newC.callsign, name, sizeof(newC.callsign) - 1);
        newC.callsign[sizeof(newC.callsign) - 1] = '\0';
        contacts.push_back(newC);

    }
    
    if(contactsMutex) xSemaphoreGive(contactsMutex);

    //push to SD
    return saveContactsToSD();
}

void IdentityManager::updateCallsignOnly(const char* newName) {
    if (contactsMutex) xSemaphoreTake(contactsMutex, portMAX_DELAY);

    strncpy(myCallsign, newName, sizeof(myCallsign) - 1);
    myCallsign[sizeof(myCallsign) - 1] = '\0';

    Preferences prefs;
    prefs.begin("radio_id", false);
    prefs.putString("name", myCallsign);
    prefs.end();
    if (contactsMutex) xSemaphoreGive(contactsMutex);
}

bool IdentityManager::deleteContactAt(size_t index) {
    if (contactsMutex) xSemaphoreTake(contactsMutex, portMAX_DELAY);

    if (index >= contacts.size())
    {
        if (contactsMutex) xSemaphoreGive(contactsMutex);
        return false;
    }

    contacts.erase(contacts.begin() + index);
    if (contactsMutex) xSemaphoreGive(contactsMutex);
    return saveContactsToSD();
}

void IdentityManager::loadContactsFromSD() {
    //clear current vector
    contacts.clear();
    File f = SD.open("/contacts.bin", FILE_READ);
    if (!f)
    {
        return;
    }

    //read 56 bytes from SD to Contact c until file end
    Contact c;
    while(f.read((uint8_t*)&c, sizeof(Contact)) == sizeof(Contact))
    {
        //push c to contacts vector in ram
        contacts.push_back(c);
    }
    f.close();
}

bool IdentityManager::saveContactsToSD() {
    //clear SD contacts before replacing
    if (SD.exists("/contacts.bin")) {
        SD.remove("/contacts.bin");
    }

    File f = SD.open("/contacts.bin", FILE_WRITE);
    if(!f)
    {
        return false;
    }

    if (contactsMutex) xSemaphoreTake(contactsMutex, portMAX_DELAY);
    //go through contacts vector in ram
    for (const auto& c : contacts) 
    {
        //write each Contact to SD card
        f.write((const uint8_t*)&c, sizeof(Contact));
    }
    if (contactsMutex) xSemaphoreGive(contactsMutex);

    f.close();
    return true;
}