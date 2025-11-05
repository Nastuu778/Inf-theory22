#include <iostream>
#include <vector>
#include <string>
#include <sstream>
#include <cstdint>

// Функция для преобразования шестнадцатеричной строки в вектор байтов
std::vector<uint8_t> hexStringToBytes(const std::string &hexStr)
{
    std::vector<uint8_t> bytes;
    std::stringstream ss(hexStr);
    std::string byteStr;

    while (ss >> byteStr)
    {
        bytes.push_back(static_cast<uint8_t>(std::stoi(byteStr, nullptr, 16)));
    }

    return bytes;
}

// Функция для преобразования вектора байтов в шестнадцатеричную строку
std::string bytesToHexString(const std::vector<uint8_t> &bytes)
{
    std::stringstream ss;
    ss << std::hex << std::uppercase;

    for (size_t i = 0; i < bytes.size(); ++i)
    {
        if (i > 0)
            ss << " ";
        if (bytes[i] < 16)
            ss << "0";
        ss << static_cast<int>(bytes[i]);
    }

    return ss.str();
}

// Функция RLE сжатия для формата PCX
std::vector<uint8_t> rleCompress(const std::vector<uint8_t> &input)
{
    std::vector<uint8_t> output;
    size_t i = 0;
    size_t n = input.size();

    while (i < n)
    {
        // Поиск последовательности одинаковых байтов
        uint8_t current = input[i];
        size_t count = 1;

        while (i + count < n && input[i + count] == current && count < 63)
        {
            count++;
        }

        if (count > 1)
        {
            // Кодируем последовательность одинаковых байтов
            output.push_back(0xC0 + count);
            output.push_back(current);
            i += count;
        }
        else
        {
            // Одиночный байт
            if ((current & 0xC0) == 0xC0)
            {
                // Специальный байт - кодируем с счетчиком C1
                output.push_back(0xC1);
                output.push_back(current);
            }
            else
            {
                // Обычный байт - копируем как есть
                output.push_back(current);
            }
            i++;
        }
    }

    return output;
}

int main()
{
    // Исходные данные
    std::string inputStr = "DB AE FD BA FD AB FD BA ED FA BE DF AE BD FE AB DF AB ED FF AD BB BB BB BB BB BB BB BB BB BB BB BB BB BB BB BB BB BB BB BB BB BB BB BB BB AE BD DD BA EB DF";

    std::cout << "Исходные данные: " << inputStr << std::endl;
    std::cout << "Длина исходных данных: " << inputStr.length() << " символов" << std::endl;

    // Преобразуем в вектор байтов
    std::vector<uint8_t> inputBytes = hexStringToBytes(inputStr);
    std::cout << "Количество байтов: " << inputBytes.size() << std::endl;

    // Выполняем RLE сжатие
    std::vector<uint8_t> compressed = rleCompress(inputBytes);

    // Преобразуем результат в строку
    std::string compressedStr = bytesToHexString(compressed);

    std::cout << "\nСжатые данные: " << compressedStr << std::endl;
    std::cout << "Длина сжатых данных: " << compressedStr.length() << " символов" << std::endl;
    std::cout << "Количество байтов после сжатия: " << compressed.size() << std::endl;

    return 0;
}