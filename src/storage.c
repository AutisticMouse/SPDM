#include <data_manager.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int saveAppData(const char* filename, const DataStore* store, const unsigned char* key) {
    printf("Сохранение данных в %s...\n", filename);
    printf("Количество записей для сохранения: %d\n", store->count);
    
    // Простая сериализация
    char buffer[50000] = ""; // Буфер побольше
    int pos = 0;
    
    // Заголовок с количеством записей
    pos += sprintf(buffer + pos, "COUNT:%d\n", store->count);
    
    // Данные каждой записи
    for (int i = 0; i < store->count; i++) {
        const DataEntry* entry = &store->entries[i];
        pos += sprintf(buffer + pos, "ENTRY:%d:%s:%s:%ld:%ld\n",
                      entry->id, entry->title, entry->data,
                      entry->created_at, entry->updated_at);
    }
    
    printf("Размер данных для шифрования: %d байт\n", (int)strlen(buffer));
    
    // Шифрование
    unsigned char ciphertext[50000];
    int ciphertext_len;
    encryptData(key, buffer, ciphertext, &ciphertext_len);
    
    printf("Размер после шифрования: %d байт\n", ciphertext_len);
    
    // Запись в файл
    FILE* file = fopen(filename, "wb");
    if (!file) {
        printf("Ошибка открытия файла для записи!\n");
        return 0;
    }
    
    // Пишем размер и данные
    if (fwrite(&ciphertext_len, sizeof(int), 1, file) != 1) {
        printf("Ошибка записи размера!\n");
        fclose(file);
        return 0;
    }
    
    if (fwrite(ciphertext, 1, ciphertext_len, file) != ciphertext_len) {
        printf("Ошибка записи данных!\n");
        fclose(file);
        return 0;
    }
    
    fclose(file);
    printf("✓ Файл успешно сохранен\n");
    return 1;
}

int loadAppData(const char* filename, DataStore* store, const unsigned char* key) {
    printf("Загрузка данных из %s...\n", filename);
    
    FILE* file = fopen(filename, "rb");
    if (!file) {
        printf("Файл не найден!\n");
        return 0;
    }
    
    // Читаем размер
    int ciphertext_len;
    if (fread(&ciphertext_len, sizeof(int), 1, file) != 1) {
        printf("Ошибка чтения размера!\n");
        fclose(file);
        return 0;
    }
    
    printf("Размер зашифрованных данных: %d байт\n", ciphertext_len);
    
    if (ciphertext_len <= 0 || ciphertext_len > 50000) {
        printf("Неверный размер данных!\n");
        fclose(file);
        return 0;
    }
    
    // Читаем данные
    unsigned char ciphertext[50000];
    if (fread(ciphertext, 1, ciphertext_len, file) != ciphertext_len) {
        printf("Ошибка чтения данных!\n");
        fclose(file);
        return 0;
    }
    fclose(file);
    
    // Расшифровка
    char buffer[50000];
    decryptData(key, ciphertext, ciphertext_len, buffer);
    
    printf("Данные расшифрованы, размер: %d байт\n", (int)strlen(buffer));
    
    // Парсинг
    initDataStore(store);
    
    char* line = strtok(buffer, "\n");
    if (!line) {
        printf("Пустой файл!\n");
        return 1; // Пустой файл - это нормально
    }
    
    // Первая строка - количество записей
    if (strncmp(line, "COUNT:", 6) == 0) {
        store->count = atoi(line + 6);
        printf("Ожидается записей: %d\n", store->count);
    }
    
    // Читаем записи
    for (int i = 0; i < store->count; i++) {
        line = strtok(NULL, "\n");
        if (!line) break;
        
        if (strncmp(line, "ENTRY:", 6) == 0) {
            DataEntry* entry = &store->entries[i];
            
            char* token = strtok(line + 6, ":");
            if (token) entry->id = atoi(token);
            
            token = strtok(NULL, ":");
            if (token) strncpy(entry->title, token, MAX_TITLE_SIZE - 1);
            
            token = strtok(NULL, ":");
            if (token) strncpy(entry->data, token, MAX_DATA_SIZE - 1);
            
            token = strtok(NULL, ":");
            if (token) entry->created_at = atol(token);
            
            token = strtok(NULL, ":");
            if (token) entry->updated_at = atol(token);
        }
    }
    
    printf("✓ Загружено записей: %d\n", store->count);
    return 1;
}