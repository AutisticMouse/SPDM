#include "data_manager.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>
#include <locale.h>

DataStore data_store;
unsigned char master_key[32] = {0};
int authenticated = 0;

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

// Простая проверка файла данных
int dataFileExists() {
    FILE* file = fopen("data/vault.dat", "rb");
    if (file) {
        fclose(file);
        return 1;
    }
    return 0;
}

// Установка мастер-пароля
int setupMasterPassword() {
    char password[100];
    char confirm[100];
    
    printf("=== Установка мастер-пароля ===\n");
    printf("Введите новый мастер-пароль: ");
    safeInput(password, sizeof(password));
    
    printf("Подтвердите мастер-пароль: ");
    safeInput(confirm, sizeof(confirm));
    
    if (strcmp(password, confirm) != 0) {
        printf("Ошибка: пароли не совпадают!\n");
        return 0;
    }
    
    if (strlen(password) < 1) {
        printf("Ошибка: пароль не может быть пустым!\n");
        return 0;
    }
    
    // Генерируем ключ из пароля
    generateKey(password, master_key);
    authenticated = 1;
    
    // Создаем и сохраняем пустую базу данных
    initDataStore(&data_store);
    if (saveAppData("data/vault.dat", &data_store, master_key)) {
        printf("✓ Мастер-пароль успешно установлен!\n");
        return 1;
    } else {
        printf("✗ Ошибка сохранения данных!\n");
        return 0;
    }
}

// Проверка пароля через попытку загрузки данных
int checkPassword(const char* password) {
    unsigned char test_key[32];
    DataStore test_store;
    
    generateKey(password, test_key);
    
    // Пробуем загрузить данные с этим ключом
    if (loadAppData("data/vault.dat", &test_store, test_key)) {
        // Если загрузка успешна - пароль верный
        return 1;
    }
    
    return 0;
}

void addNewEntry() {
    char title[MAX_TITLE_SIZE];
    char data[MAX_DATA_SIZE];
    
    printf("\n=== Добавление новой записи ===\n");
    printf("Введите название записи: ");
    safeInput(title, sizeof(title));
    
    printf("Введите данные: ");
    safeInput(data, sizeof(data));
    
    int id = addEntry(&data_store, title, data);
    if (id > 0) {
        printf("Запись успешно добавлена (ID: %d)\n", id);
        
        // НЕМЕДЛЕННО сохраняем данные
        if (saveAppData("data/vault.dat", &data_store, master_key)) {
            printf(" Данные сохранены на диск\n");
        } else {
            printf(" Ошибка сохранения данных!\n");
        }
    } else {
        printf("Ошибка добавления записи\n");
    }
}

void viewEntriesList() {
    listEntries(&data_store);
}

void viewEntry() {
    listEntries(&data_store);
    
    if (data_store.count > 0) {
        int id;
        printf("\nВведите ID записи для просмотра: ");
        if (scanf("%d", &id) == 1) {
            clearInputBuffer();
            
            DataEntry* entry = findEntry(&data_store, id);
            if (entry) {
                printf("\n=== %s ===\n", entry->title);
                printf("Данные: %s\n", entry->data);
                
                char time_buf[26];
                struct tm* timeinfo = localtime(&entry->created_at);
                strftime(time_buf, sizeof(time_buf), "%d.%m.%Y %H:%M:%S", timeinfo);
                printf("Создано: %s\n", time_buf);
            } else {
                printf("Запись не найдена!\n");
            }
        } else {
            clearInputBuffer();
            printf("Ошибка ввода!\n");
        }
    }
}

void deleteEntryMenu() {
    listEntries(&data_store);
    
    if (data_store.count > 0) {
        int id;
        printf("\nВведите ID записи для удаления: ");
        if (scanf("%d", &id) == 1) {
            clearInputBuffer();
            
            if (deleteEntry(&data_store, id)) {
                printf("Запись удалена!\n");
                
                // НЕМЕДЛЕННО сохраняем данные
                if (saveAppData("data/vault.dat", &data_store, master_key)) {
                    printf(" Данные сохранены на диск\n");
                } else {
                    printf(" Ошибка сохранения данных!\n");
                }
            } else {
                printf("Ошибка удаления!\n");
            }
        } else {
            clearInputBuffer();
            printf("Ошибка ввода!\n");
        }
    }
}

void changeMasterPassword() {
    char new_password[100];
    char confirm[100];
    char old_password[100];
    
    printf("\n=== Смена мастер-пароля ===\n");
    
    printf("Введите текущий мастер-пароль: ");
    safeInput(old_password, sizeof(old_password));
    
    if (!checkPassword(old_password)) {
        printf("Неверный текущий пароль!\n");
        return;
    }
    
    printf("Введите новый мастер-пароль: ");
    safeInput(new_password, sizeof(new_password));
    
    printf("Подтвердите новый мастер-пароль: ");
    safeInput(confirm, sizeof(confirm));
    
    if (strcmp(new_password, confirm) != 0) {
        printf("Ошибка: пароли не совпадают!\n");
        return;
    }
    
    // Сохраняем данные с новым паролем
    unsigned char new_key[32];
    generateKey(new_password, new_key);
    
    if (saveAppData("data/vault.dat", &data_store, new_key)) {
        memcpy(master_key, new_key, 32);
        printf("Мастер-пароль успешно изменен!\n");
    } else {
        printf("Ошибка сохранения нового пароля!\n");
    }
}

void showMainMenu() {
    printf("\n=== Secure Data Manager ===\n");
    printf("1. Добавить новую запись\n");
    printf("2. Просмотреть список записей\n");
    printf("3. Просмотреть запись\n");
    printf("4. Удалить запись\n");
    printf("5. Сменить мастер-пароль\n");
    printf("6. Выход\n");
    printf("Выберите действие: ");
}

int main() {
    setupConsole();
    system("mkdir data 2>nul");
    
    printf("=== Secure Data Manager ===\n");
    
    // Инициализируем хранилище
    initDataStore(&data_store);
    
    if (dataFileExists()) {
        // Файл существует - запрашиваем пароль
        char password[100];
        int attempts = 3;
        int success = 0;
        
        while (attempts > 0 && !success) {
            printf("Введите мастер-пароль: ");
            safeInput(password, sizeof(password));
            
            if (checkPassword(password)) {
                // Пароль верный - загружаем данные
                generateKey(password, master_key);
                if (loadAppData("data/vault.dat", &data_store, master_key)) {
                    printf("✓ Авторизация успешна! Загружено записей: %d\n", data_store.count);
                    success = 1;
                    authenticated = 1;
                } else {
                    printf("✗ Ошибка загрузки данных!\n");
                }
            } else {
                attempts--;
                if (attempts > 0) {
                    printf("✗ Неверный пароль. Осталось попыток: %d\n", attempts);
                }
            }
        }
        
        if (!success) {
            printf("Доступ запрещен. Выход...\n");
            return 1;
        }
    } else {
        // Первый запуск - устанавливаем пароль
        printf("Первоначальная настройка.\n");
        if (!setupMasterPassword()) {
            printf("Не удалось установить мастер-пароль. Выход...\n");
            return 1;
        }
    }
    
    // Основной цикл программы
    int choice;
    do {
        showMainMenu();
        if (scanf("%d", &choice) == 1) {
            clearInputBuffer();
            
            switch (choice) {
                case 1: addNewEntry(); break;
                case 2: viewEntriesList(); break;
                case 3: viewEntry(); break;
                case 4: deleteEntryMenu(); break;
                case 5: changeMasterPassword(); break;
                case 6: 
                    printf("Выход...\n");
                    break;
                default:
                    printf("Неверный выбор! Введите число от 1 до 6.\n");
            }
        } else {
            clearInputBuffer();
            printf("Ошибка ввода. Введите число от 1 до 6.\n");
        }
    } while (choice != 6);
    
    return 0;
}