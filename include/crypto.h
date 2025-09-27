#ifndef CRYPTO_H
#define CRYPTO_H

#include <openssl/evp.h>
#include <openssl/evp.h>

void encryptData(const unsigned char* key, const char* plaintext, unsigned char* ciphertext);
void decryptData(const unsigned char* key, const unsigned char* ciphertext, char* plaintext);
void generateKey(const char* password, unsigned char* key);
void saveData(const char* filename, const char* data, const unsigned char* key);
void loadData(const char* filename, char* data, const unsigned char* key);
#endif