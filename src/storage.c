#include "data_manager.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// Сохранение данных
int saveAppData(const char* filename, const DataStore* store, const unsigned char* key) {
    // Создаем буфер для сериализации
    char buffer[100000] = ""; 
    int pos = 0;
    
    // Сохраняем количество записей
    pos += sprintf(buffer + pos, "%d\n", store->count);
    
    // Сохраняем каждую запись
    for (int i = 0; i < store->count; i++) {
        const DataEntry* entry = &store->entries[i];
        pos += sprintf(buffer + pos, "%d|%s|%s|%ld|%ld\n", 
                      entry->id, entry->title, entry->data,
                      entry->created_at, entry->updated_at);
    }
    
    // Шифруем данные
    unsigned char ciphertext[100000];
    int ciphertext_len;
    encryptData(key, buffer, ciphertext, &ciphertext_len);
    
    // Сохраняем в файл
    FILE* file = fopen(filename, "wb");
    if (!file) {
        printf("Ошибка: не могу создать файл %s\n", filename);
        return 0;
    }
    
    // Записываем размер и данные
    fwrite(&ciphertext_len, sizeof(int), 1, file);
    fwrite(ciphertext, 1, ciphertext_len, file);
    fclose(file);
    
    return 1;
}

// Загрузка данных
int loadAppData(const char* filename, DataStore* store, const unsigned char* key) {
    FILE* file = fopen(filename, "rb");
    if (!file) {
        return 0; // Файл не существует
    }
    
    // Читаем размер зашифрованных данных
    int ciphertext_len;
    if (fread(&ciphertext_len, sizeof(int), 1, file) != 1) {
        fclose(file);
        return 0;
    }
    
    // Проверяем размер
    if (ciphertext_len <= 0 || ciphertext_len > 100000) {
        fclose(file);
        return 0;
    }
    
    // Читаем зашифрованные данные
    unsigned char ciphertext[100000];
    if (fread(ciphertext, 1, ciphertext_len, file) != ciphertext_len) {
        fclose(file);
        return 0;
    }
    fclose(file);
    
    // Расшифровываем
    char buffer[100000];
    decryptData(key, ciphertext, ciphertext_len, buffer);
    
    // Парсим данные
    initDataStore(store);
    
    char* line = strtok(buffer, "\n");
    if (!line) return 0;
    
    store->count = atoi(line);
    if (store->count < 0 || store->count > MAX_ENTRIES) {
        store->count = 0;
        return 0;
    }
    
    for (int i = 0; i < store->count; i++) {
        line = strtok(NULL, "\n");
        if (!line) break;
        
        DataEntry* entry = &store->entries[i];
        
        char* token = strtok(line, "|");
        if (!token) break;
        entry->id = atoi(token);
        
        token = strtok(NULL, "|");
        if (!token) break;
        strncpy(entry->title, token, MAX_TITLE_SIZE - 1);
        entry->title[MAX_TITLE_SIZE - 1] = '\0';
        
        token = strtok(NULL, "|");
        if (!token) break;
        strncpy(entry->data, token, MAX_DATA_SIZE - 1);
        entry->data[MAX_DATA_SIZE - 1] = '\0';
        
        token = strtok(NULL, "|");
        if (!token) break;
        entry->created_at = atol(token);
        
        token = strtok(NULL, "|");
        if (!token) break;
        entry->updated_at = atol(token);
    }
    
    return 1;
}