#include "data_manager.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>
#include <locale.h>

DataStore data_store;
unsigned char master_key[32] = {0};

void setupConsole() {
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
    setlocale(LC_ALL, "ru_RU.UTF-8");
    system("chcp 65001 > nul");
}

void clearInputBuffer() {
    int c;
    while ((c = getchar()) != '\n' && c != EOF);
}

void safeInput(char* buffer, int size) {
    if (fgets(buffer, size, stdin)) {
        buffer[strcspn(buffer, "\n")] = '\0';
    }
}

// Простая функция для проверки файла
int fileExists(const char* filename) {
    FILE* file = fopen(filename, "rb");
    if (file) {
        fclose(file);
        return 1;
    }
    return 0;
}

// Установка пароля и создание файла
void setupPassword() {
    char password[100];
    
    printf("=== Установка мастер-пароля ===\n");
    printf("Введите новый мастер-пароль: ");
    safeInput(password, sizeof(password));
    
    if (strlen(password) < 1) {
        printf("Пароль не может быть пустым!\n");
        return;
    }
    
    // Генерируем ключ
    generateKey(password, master_key);
    printf("Ключ сгенерирован\n");
    
    // Создаем пустую базу
    initDataStore(&data_store);
    
    // Сохраняем
    if (saveAppData("data/vault.dat", &data_store, master_key)) {
        printf("✓ Файл данных создан\n");
    } else {
        printf("✗ Ошибка создания файла!\n");
    }
}

// Загрузка с паролем
int loadWithPassword(const char* password) {
    printf("Попытка загрузки с паролем...\n");
    
    unsigned char test_key[32];
    generateKey(password, test_key);
    
    DataStore test_store;
    if (loadAppData("data/vault.dat", &test_store, test_key)) {
        printf("✓ Данные загружены успешно! Записей: %d\n", test_store.count);
        memcpy(&data_store, &test_store, sizeof(DataStore));
        memcpy(master_key, test_key, 32);
        return 1;
    }
    
    printf("✗ Ошибка загрузки данных!\n");
    return 0;
}

void addNewEntry() {
    char title[MAX_TITLE_SIZE];
    char data[MAX_DATA_SIZE];
    
    printf("\n=== Добавление записи ===\n");
    printf("Введите название: ");
    safeInput(title, sizeof(title));
    
    printf("Введите данные: ");
    safeInput(data, sizeof(data));
    
    int id = addEntry(&data_store, title, data);
    if (id > 0) {
        printf("Запись добавлена (ID: %d)\n", id);
        
        // СОХРАНЯЕМ СРАЗУ
        if (saveAppData("data/vault.dat", &data_store, master_key)) {
            printf("✓ Данные сохранены!\n");
            
            // ПРОВЕРЯЕМ, что сохранилось
            DataStore verify_store;
            if (loadAppData("data/vault.dat", &verify_store, master_key)) {
                printf("✓ Проверка: загружено %d записей\n", verify_store.count);
            } else {
                printf("✗ Ошибка проверки!\n");
            }
        } else {
            printf("✗ Ошибка сохранения!\n");
        }
    }
}

void showEntries() {
    printf("\n=== Список записей ===\n");
    listEntries(&data_store);
}

// ИЗМЕНИЛ НАЗВАНИЕ ФУНКЦИИ - было deleteEntry, стало deleteEntryMenu
void deleteEntryMenu() {
    showEntries();
    
    if (data_store.count > 0) {
        int id;
        printf("Введите ID для удаления: ");
        if (scanf("%d", &id) == 1) {
            clearInputBuffer();
            
            // ИСПРАВИЛ ВЫЗОВ ФУНКЦИИ
            if (deleteEntry(&data_store, id)) {
                printf("Запись удалена\n");
                
                // СОХРАНЯЕМ
                if (saveAppData("data/vault.dat", &data_store, master_key)) {
                    printf("✓ Данные сохранены!\n");
                }
            } else {
                printf("Ошибка удаления записи\n");
            }
        }
    }
}

int main() {
    setupConsole();
    system("mkdir data 2>nul");
    
    printf("=== Secure Data Manager ===\n");
    
    if (fileExists("data/vault.dat")) {
        printf("Найден файл данных.\n");
        
        char password[100];
        int attempts = 3;
        int loaded = 0;
        
        while (attempts > 0 && !loaded) {
            printf("Введите пароль: ");
            safeInput(password, sizeof(password));
            
            if (loadWithPassword(password)) {
                loaded = 1;
            } else {
                attempts--;
                if (attempts > 0) {
                    printf("Осталось попыток: %d\n", attempts);
                }
            }
        }
        
        if (!loaded) {
            printf("Доступ запрещен.\n");
            return 1;
        }
    } else {
        printf("Файл данных не найден.\n");
        setupPassword();
    }
    
    // Главное меню
    int choice;
    do {
        printf("\n1. Добавить запись\n");
        printf("2. Показать записи\n");
        printf("3. Удалить запись\n");
        printf("4. Выход\n");
        printf("Выбор: ");
        
        if (scanf("%d", &choice) == 1) {
            clearInputBuffer();
            
            switch (choice) {
                case 1: addNewEntry(); break;
                case 2: showEntries(); break;
                case 3: deleteEntryMenu(); break; // ИСПРАВИЛ ВЫЗОВ
                case 4: printf("Выход\n"); break;
                default: printf("Неверный выбор\n");
            }
        } else {
            clearInputBuffer();
            printf("Ошибка ввода\n");
        }
    } while (choice != 4);
    
    return 0;
}