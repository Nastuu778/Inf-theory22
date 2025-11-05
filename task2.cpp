#include <iostream>
#include <vector>
#include <string>
#include <sstream>
#include <cstdint>
#include <iomanip>

// Преобразование строки с пробелами в байты
std::vector<uint8_t> parseHexWithSpaces(const std::string &input)
{
    std::vector<uint8_t> bytes;
    std::stringstream ss(input);
    std::string byteStr;

    while (ss >> byteStr)
    {
        uint8_t byte = static_cast<uint8_t>(std::stoi(byteStr, nullptr, 16));
        bytes.push_back(byte);
    }

    return bytes;
}

// Декодирование RLE (управляющий байт: старшие два бита 11)
std::vector<uint8_t> rleDecode(const std::vector<uint8_t> &compressedData)
{
    std::vector<uint8_t> decodedData;
    size_t i = 0;

    while (i < compressedData.size())
    {
        uint8_t currentByte = compressedData[i];

        if ((currentByte & 0xC0) != 0xC0)
        {
            // Обычный байт
            decodedData.push_back(currentByte);
            i++;
        }
        else
        {
            // Управляющий байт
            if (i + 1 >= compressedData.size())
            {
                std::cerr << "Ошибка: управляющий байт без значения!" << std::endl;
                break;
            }

            int count = currentByte & 0x3F; // младшие 6 бит — количество повторов
            uint8_t valueByte = compressedData[i + 1];

            for (int j = 0; j < count; ++j)
                decodedData.push_back(valueByte);

            i += 2;
        }
    }

    return decodedData;
}

// Печать байтов в hex (по 16 байт в строке)
void printHex(const std::vector<uint8_t> &data)
{
    for (size_t i = 0; i < data.size(); ++i)
    {
        std::cout << std::uppercase << std::hex << std::setfill('0') << std::setw(2)
                  << static_cast<int>(data[i]) << " ";
        if ((i + 1) % 16 == 0)
            std::cout << std::endl;
    }
    std::cout << std::dec << std::endl;
}

// Главная функция
int main()
{
    std::string inputHex = "61 C1 CA C1 DB CE C1 DC C1 FA C1 C1 C1 FB C6 24 AC C4 AD";

    // Преобразуем строку в байты
    std::vector<uint8_t> compressedData = parseHexWithSpaces(inputHex);

    // Распаковываем
    std::vector<uint8_t> decompressedData = rleDecode(compressedData);

    // Печатаем
    std::cout << "Распакованные данные (" << decompressedData.size() << " байт):" << std::endl;
    printHex(decompressedData);

    return 0;
}
