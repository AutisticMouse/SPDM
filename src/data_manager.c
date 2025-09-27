#include "data_manager.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

void initDataStore(DataStore* store) {
    store->count = 0;
    memset(store->entries, 0, sizeof(store->entries));
}

int addEntry(DataStore* store, const char* title, const char* data) {
    if (store->count >= MAX_ENTRIES) {
        printf("Достигнут лимит записей (%d)\n", MAX_ENTRIES);
        return -1;
    }
    
    if (strlen(data) >= MAX_DATA_SIZE) {
        printf("Слишком большой объем данных\n");
        return -2;
    }
    
    DataEntry* entry = &store->entries[store->count];
    entry->id = store->count + 1;
    strncpy(entry->title, title, MAX_TITLE_SIZE - 1);
    entry->title[MAX_TITLE_SIZE - 1] = '\0';
    strncpy(entry->data, data, MAX_DATA_SIZE - 1);
    entry->data[MAX_DATA_SIZE - 1] = '\0';
    entry->created_at = time(NULL);
    entry->updated_at = time(NULL);
    
    store->count++;
    return entry->id;
}

int deleteEntry(DataStore* store, int id) {
    for (int i = 0; i < store->count; i++) {
        if (store->entries[i].id == id) {
            // Сдвигаем записи
            for (int j = i; j < store->count - 1; j++) {
                store->entries[j] = store->entries[j + 1];
            }
            store->count--;
            return 1;
        }
    }
    return 0;
}

void listEntries(const DataStore* store) {
    printf("\n=== Ваши записи ===\n");
    if (store->count == 0) {
        printf("Записей нет.\n");
        return;
    }
    
    for (int i = 0; i < store->count; i++) {
        const DataEntry* entry = &store->entries[i];
        struct tm* timeinfo = localtime(&entry->created_at);
        printf("%d. %s (создано: %02d.%02d.%04d)\n", 
               entry->id, entry->title,
               timeinfo->tm_mday, timeinfo->tm_mon + 1, timeinfo->tm_year + 1900);
    }
}

DataEntry* findEntry(DataStore* store, int id) {
    for (int i = 0; i < store->count; i++) {
        if (store->entries[i].id == id) {
            return &store->entries[i];
        }
    }
    return NULL;
}