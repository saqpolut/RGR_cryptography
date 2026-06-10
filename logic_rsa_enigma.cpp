#include "logic_rsa_enigma.h"
#include "plugin_loader_rsa_enigma.h"
#include "rsa_enigma_file.h"
#include <iostream>
#include <vector>
#include <string>
#include <stdexcept>
#include <cstring>
#include <chrono>
#include <thread>

enum Menu{
    EXIT = 0,
    KEY_GENERATION = 1,
    TEXT_PROCESSING = 2,
    FILE_PROCESSING = 3
};

static void handle_key_generation(Plugin& rsa, Plugin& enigma) {
    std::cout << "\nДоступные алгоритмы:\n";
    std::cout << "1. " << rsa.get_name() << " (Ключ: " << rsa.get_format() << ")\n";
    std::cout << "2. " << enigma.get_name() << " (Ключ: " << enigma.get_format() << ")\n";
    std::cout << "Выберите алгоритм (1 или 2): ";
    
    int choice = 0;
    std::cin >> choice;
    std::cin.ignore(32767, '\n');
    
    char key[256];
    if (choice == 1) {
        rsa.gen_key(key, sizeof(key));
        std::cout << "\n--- Ключи RSA сгенерированы ---\n";
        std::cout << "Ключ (n,e,d): " << key << "\n";
        std::cout << "Сохраните этот ключ! Формат: n,e для шифрования, n,d для дешифрования\n";
    } else if (choice == 2) {
        enigma.gen_key(key, sizeof(key));
        std::cout << "\n--- Ключ Энигмы сгенерирован ---\n";
        std::cout << "Позиции роторов: " << key << "\n";
    } else {
        throw std::runtime_error("Неверный выбор алгоритма.");
    }
}

static void handle_processing(Plugin& rsa, Plugin& enigma, bool is_file_mode) {
    std::cout << "\nДоступные алгоритмы:\n";
    std::cout << "1. " << rsa.get_name() << "\n";
    std::cout << "2. " << enigma.get_name() << "\n";
    std::cout << "Выберите (1 или 2): ";
    
    int choice = 0;
    std::cin >> choice;
    std::cin.ignore(32767, '\n');
    
    if (choice != 1 && choice != 2) {
        throw std::runtime_error("Неверный выбор.");
    }

    char key_buf[256];
    std::cout << "Введите ключ (" << (choice == 1 ? rsa.get_format() : enigma.get_format()) << "): ";
    std::cin.getline(key_buf, sizeof(key_buf));
    
    if (std::strlen(key_buf) == 0) {
        throw std::runtime_error("Ошибка: Ключ не может быть пустым.");
    }

    std::cout << "Режим (1 - Шифрование, 2 - Дешифрование): ";
    int mode = 0;
    std::cin >> mode;
    std::cin.ignore(32767, '\n');

    Plugin& active = (choice == 1) ? rsa : enigma;

    if (!is_file_mode){
        std::cout << "Введите данные (поддерживается кириллица, латиница, цифры, спецсимволы): ";
        std::string input_text;
        std::getline(std::cin, input_text);
        
        std::vector<uint8_t> input(input_text.begin(), input_text.end());
        std::vector<uint8_t> output(input.size());
        
        auto start = std::chrono::high_resolution_clock::now();
        active.process(input.data(), input.size(), key_buf, output.data());
        auto end = std::chrono::high_resolution_clock::now();
        
        std::cout << "\nРезультат: ";
        if (choice == 1) {
            for (uint8_t b : output) {
                std::cout << std::hex << (int)b << " ";
            }
            std::cout << std::dec << "\n";
        } else {
            std::string res(output.begin(), output.end());
            std::cout << res << "\n";
        }
        
        auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end - start);
        std::cout << "Время выполнения: " << duration.count() << " мс\n";
    } else {
        std::string in_path, out_path;
        std::cout << "Путь к входному файлу: ";
        std::getline(std::cin, in_path);
        std::cout << "Путь к выходному файлу: ";
        std::getline(std::cin, out_path);

        std::cout << "Чтение файла... " << std::flush;
        std::vector<uint8_t> input_data = file::read_binary_file(in_path);
        std::cout << "Прочитано " << input_data.size() << " байт\n";
        
        std::vector<uint8_t> output_data(input_data.size());

        std::cout << "Обработка данных...\n";
        auto start = std::chrono::high_resolution_clock::now();
        
        const size_t CHUNK_SIZE = 1024 * 1024;  
        for (size_t i = 0; i < input_data.size(); i += CHUNK_SIZE) {
            size_t chunk_len = std::min(CHUNK_SIZE, input_data.size() - i);
            active.process(input_data.data() + i, chunk_len, key_buf, output_data.data() + i);
        }
        std::cout << "\n";
        
        auto end = std::chrono::high_resolution_clock::now();
        auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end - start);
        
        std::cout << "Запись результата... " << std::flush;
        file::write_binary_file(out_path, output_data);
        std::cout << "Готово!\n";
        std::cout << "Результат сохранен в: " << out_path << "\n";
        std::cout << "Время выполнения: " << duration.count() << " мс\n";
        std::cout << "Скорость: " << (input_data.size() * 1000.0 / duration.count() / 1024.0) << " KB/s\n";
    }
}

void run_application() {
    Plugin rsa{}, enigma{};
    
    std::cout << "Загрузка плагинов...\n";
    
#ifdef _WIN32
    if (!load_plugin("rsa_plugin.dll", rsa)) {
        throw std::runtime_error("Не удалось загрузить плагин RSA. Проверьте наличие rsa_plugin.dll");
    }
    if (!load_plugin("enigma_plugin.dll", enigma)) {
        throw std::runtime_error("Не удалось загрузить плагин Enigma. Проверьте наличие enigma_plugin.dll");
    }
#else
    if (!load_plugin("./librsa_plugin.so", rsa)) {
        throw std::runtime_error("Не удалось загрузить плагин RSA. Проверьте наличие librsa_plugin.so");
    }
    if (!load_plugin("./libenigma_plugin.so", enigma)) {
        throw std::runtime_error("Не удалось загрузить плагин Enigma. Проверьте наличие libenigma_plugin.so");
    }
#endif

    std::cout << "Плагины успешно загружены:\n";
    std::cout << " - " << rsa.get_name() << " (" << rsa.get_format() << ")\n";
    std::cout << " - " << enigma.get_name() << " (" << enigma.get_format() << ")\n";

#ifdef _WIN32
    system("chcp 65001 > nul");
#else
    setlocale(LC_ALL, "ru_RU.UTF-8");
#endif

    bool running = true;
    while (running) {
        std::cout << "\n=== Encryption Algorithm RGR ===\n";
        std::cout << "1. Генерация ключей шифрования\n";
        std::cout << "2. Обработка текстовых данных (шифрование/дешифрование)\n";
        std::cout << "3. Обработка файлов (шифрование/дешифрование)\n";
        std::cout << "0. Завершение работы программы\n";
        std::cout << "Выберите действие: ";
        
        int choice = 0;
        if (!(std::cin >> choice)) {
            std::cin.clear();
            std::cin.ignore(32767, '\n');
            std::cout << "Неверный ввод. Пожалуйста, введите число.\n";
            continue;
        }
        std::cin.ignore(32767, '\n');

        try {
            switch (choice) {
                case KEY_GENERATION:
                    handle_key_generation(rsa, enigma);
                    break;
                case TEXT_PROCESSING:
                    handle_processing(rsa, enigma, false);
                    break;
                case FILE_PROCESSING:
                    handle_processing(rsa, enigma, true);
                    break;
                case EXIT:
                    running = false;
                    std::cout << "Завершение работы.\n";
                    break;
                default:
                    std::cout << "Неверный выбор. Пожалуйста, выберите 0-3.\n";
            }
        } catch (const std::exception& e) {
            std::cerr << "\n[ОШИБКА] " << e.what() << "\n\n";
        }
    }

    free_plugin(rsa);
    free_plugin(enigma);
}