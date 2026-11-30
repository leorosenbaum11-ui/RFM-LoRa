#include "CryptoEngine.h"

bool CryptoEngine::deriveSharedKey(const uint8_t theirPub[32], uint8_t outKey[32]) {
    //set up elliptic curve diffie hellman struct with curve25519
    mbedtls_ecdh_context ctx;
    mbedtls_ecdh_init(&ctx);
    mbedtls_ecdh_setup(&ctx, MBEDTLS_ECP_DP_CURVE25519);

    //load our private key into d
    mbedtls_mpi_read_binary_le(&ctx.d, IdentityManager::myPrivateKey, 32);

    //load their public key into Qp
    mbedtls_mpi_lset(&ctx.Qp.Z, 1);
    mbedtls_mpi_read_binary_le(&ctx.Qp.X, theirPub, 32);

    //compute shared key
    int ret = mbedtls_ecdh_compute_shared(&ctx.grp, &ctx.z, &ctx.Qp, &ctx.d, IdentityManager::hardwareRng, nullptr);

    if (ret != 0) 
    {
        mbedtls_ecdh_free(&ctx);
        return false;
    }

    //get raw shared key from ecdh
    uint8_t rawShared[32];
    mbedtls_mpi_write_binary_le(&ctx.z, rawShared, 32);
    mbedtls_ecdh_free(&ctx);

    //hash with SHA-256
    mbedtls_sha256(rawShared, 32, outKey, 0);
    return true;
}

size_t CryptoEngine::encryptPacket(uint8_t packetType, uint64_t destId, const uint8_t theirPub[32], const uint8_t* plaintext, size_t plainLen, uint8_t* outPacket) {
    uint8_t symKey[32];
    if (!deriveSharedKey(theirPub, symKey))
    {
        return 0;
    }

    //build 17 byte header
    outPacket[0] = packetType; //[0] = packet type
    memcpy(&outPacket[1], &destId, 8); //[1-8] = recipient NodeID
    memcpy(&outPacket[9], &IdentityManager::myNodeId, 8); //[9-16] = self NodeID

    //generate 12 byte nonce
    uint8_t* nonce = &outPacket[17]; //[17-28] = nonce
    esp_fill_random(nonce, 12);

    //encrypt and authenticate with chacha20-poly1305
    uint8_t* ciphertext = &outPacket[29];
    uint8_t* tag = &outPacket[29 + plainLen];

    mbedtls_chachapoly_context chacha;
    mbedtls_chachapoly_init(&chacha);
    mbedtls_chachapoly_setkey(&chacha, symKey);

    //encrypt, then generate tag with both the ciphertext and the header
    int ret = mbedtls_chachapoly_encrypt_and_tag(&chacha, plainLen, nonce, outPacket, 17, plaintext, ciphertext, tag);
    mbedtls_chachapoly_free(&chacha);

    return (ret == 0) ? (17 + 12 + plainLen + 16) : 0;
}

int CryptoEngine::decryptPacket(const uint8_t* inPacket, size_t packetLen, const uint8_t theirPub[32], uint8_t* outPlainText) {
    if (packetLen < 45)
    {
        return -1;
    }

    uint8_t symKey[32];
    if (!deriveSharedKey(theirPub, symKey))
    {
        return -1;
    }

    size_t plainLen = packetLen - 45;

    //pointers to blocks of data inside received packet
    const uint8_t* nonce = &inPacket[17];
    const uint8_t* ciphertext = &inPacket[29];
    const uint8_t* tag = &inPacket[29 + plainLen];

    mbedtls_chachapoly_context chacha;
    mbedtls_chachapoly_init(&chacha);
    mbedtls_chachapoly_setkey(&chacha, symKey);

    //decrypt ciphertext and verify poly1305 tag
    int ret = mbedtls_chachapoly_auth_decrypt(&chacha, plainLen, nonce, inPacket, 17, tag, ciphertext, outPlainText);

    mbedtls_chachapoly_free(&chacha);

    return (ret == 0) ? (int)plainLen : -1;
}