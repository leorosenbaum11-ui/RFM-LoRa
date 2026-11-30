#ifndef CRYPTOENGINE_H
#define CRYPTOENGINE_H

#include "IdentityManager.h"

class CryptoEngine {
    private:
        static bool deriveSharedKey(const uint8_t theirPub[32], uint8_t outKey[32]);
    public:
        static size_t encryptPacket(uint8_t packetType, uint64_t destId, const uint8_t theirPub[32],
                                    const uint8_t* plaintext, size_t plainLen, uint8_t* outPacket);
                                    
        static int decryptPacket(const uint8_t* inPacket, size_t packetLen, const uint8_t theirPub[32],
                                 uint8_t* outPlainText);
};

#endif