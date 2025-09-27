#ifndef DATA_MANAGER_H
#define DATA_MANAGER_H

#include <openssl/aes.h>
#include <openssl/evp.h>

#define MAX_ENTRIES 100
#define MAX_DATA_SIZE 4096
#define MAX_TITLE_SIZE 100

typedef struct {
    int id;
    char title[MAX_TITLE_SIZE];
    char data[MAX_DATA_SIZE];
    time_t created_at;
    time_t updated_at;
} DataEntry;

typedef struct {
    DataEntry entries[MAX_ENTRIES];
    int count;
} DataStore;

// Функции для работы с данными
void initDataStore(DataStore* store);
int addEntry(DataStore* store, const char* title, const char* data);
int deleteEntry(DataStore* store, int id);
void listEntries(const DataStore* store);
DataEntry* findEntry(DataStore* store, int id);

// Функции шифрования/расшифровки
void encryptData(const unsigned char* key, const char* plaintext, unsigned char* ciphertext, int* ciphertext_len);
void decryptData(const unsigned char* key, const unsigned char* ciphertext, int ciphertext_len, char* plaintext);
void generateKey(const char* password, unsigned char* key);

// Функции работы с файлами
int saveAppData(const char* filename, const DataStore* store, const unsigned char* key);
int loadAppData(const char* filename, DataStore* store, const unsigned char* key);

#endif