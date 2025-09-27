#include <data_manager.h>
#include <string.h>  
#include <openssl/rand.h>
#include <openssl/evp.h>

// Шифрование данных произвольной длины
void encryptData(const unsigned char* key, const char* plaintext, 
                unsigned char* ciphertext, int* ciphertext_len) {
    EVP_CIPHER_CTX* ctx = EVP_CIPHER_CTX_new();
    int len;
    int plaintext_len = strlen(plaintext);
    
    // Генерируем случайный IV
    unsigned char iv[AES_BLOCK_SIZE];
    RAND_bytes(iv, AES_BLOCK_SIZE);
    
    // Копируем IV в начало шифротекста
    memcpy(ciphertext, iv, AES_BLOCK_SIZE);
    
    EVP_EncryptInit_ex(ctx, EVP_aes_256_cbc(), NULL, key, iv);
    EVP_EncryptUpdate(ctx, ciphertext + AES_BLOCK_SIZE, &len, 
                     (unsigned char*)plaintext, plaintext_len);
    *ciphertext_len = len + AES_BLOCK_SIZE;
    
    EVP_EncryptFinal_ex(ctx, ciphertext + AES_BLOCK_SIZE + len, &len);
    *ciphertext_len += len;
    
    EVP_CIPHER_CTX_free(ctx);
}

// Расшифровка данных
void decryptData(const unsigned char* key, const unsigned char* ciphertext, 
                int ciphertext_len, char* plaintext) {
    EVP_CIPHER_CTX* ctx = EVP_CIPHER_CTX_new();
    int len;
    int plaintext_len;
    
    if (ciphertext_len <= AES_BLOCK_SIZE) {
        strcpy(plaintext, "");
        EVP_CIPHER_CTX_free(ctx);
        return;
    }
    
    // Извлекаем IV из начала шифротекста
    unsigned char iv[AES_BLOCK_SIZE];
    memcpy(iv, ciphertext, AES_BLOCK_SIZE);
    
    EVP_DecryptInit_ex(ctx, EVP_aes_256_cbc(), NULL, key, iv);
    EVP_DecryptUpdate(ctx, (unsigned char*)plaintext, &len, 
                     ciphertext + AES_BLOCK_SIZE, ciphertext_len - AES_BLOCK_SIZE);
    plaintext_len = len;
    
    EVP_DecryptFinal_ex(ctx, (unsigned char*)plaintext + len, &len);
    plaintext_len += len;
    plaintext[plaintext_len] = '\0';
    
    EVP_CIPHER_CTX_free(ctx);
}

void generateKey(const char* password, unsigned char* key) {
    unsigned char salt[16];
    RAND_bytes(salt, 16);
    PKCS5_PBKDF2_HMAC(password, strlen(password), salt, 16, 10000, EVP_sha256(), 32, key);
}