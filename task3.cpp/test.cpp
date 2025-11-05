#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <algorithm>
#include <cstdint>

#pragma pack(push, 1)
struct BITMAPFILEHEADER
{
    uint16_t bfType;
    uint32_t bfSize;
    uint16_t bfReserved1;
    uint16_t bfReserved2;
    uint32_t bfOffBits;
};

struct BITMAPINFOHEADER
{
    uint32_t biSize;
    int32_t biWidth;
    int32_t biHeight;
    uint16_t biPlanes;
    uint16_t biBitCount;
    uint32_t biCompression;
    uint32_t biSizeImage;
    int32_t biXPelsPerMeter;
    int32_t biYPelsPerMeter;
    uint32_t biClrUsed;
    uint32_t biClrImportant;
};
#pragma pack(pop)

class BMPRLEEncoder
{
private:
    std::vector<uint8_t> palette;
    std::vector<uint8_t> pixelData;
    int width, height;
    int bytesPerLine;

    bool validateFormat(const BITMAPINFOHEADER &infoHeader)
    {
        if (infoHeader.biBitCount != 4)
        {
            std::cerr << "Error: Bit count is " << infoHeader.biBitCount << ", but should be 4 (16 colors)" << std::endl;
            return false;
        }
        // УБИРАЕМ ПРОВЕРКУ НА СЖАТИЕ, чтобы можно было загружать RLE-файлы для тестирования
        if ((width % 2) != 0)
        {
            std::cerr << "Error: Width is " << width << ", but should be even" << std::endl;
            return false;
        }
        return true;
    }

    void readPixelData(std::ifstream &file, const BITMAPFILEHEADER &fileHeader, const BITMAPINFOHEADER &infoHeader)
    {
        file.seekg(fileHeader.bfOffBits);

        if (infoHeader.biCompression == 0)
        {
            // Несжатые данные
            bytesPerLine = (width + 1) / 2;
            pixelData.resize(bytesPerLine * height);
            file.read(reinterpret_cast<char *>(pixelData.data()), pixelData.size());
        }
        else if (infoHeader.biCompression == 2)
        {
            // RLE4 сжатые данные - декодируем их
            decodeRLE4(file, infoHeader.biSizeImage);
        }
    }

    // Декодирование RLE4 данных
    void decodeRLE4(std::ifstream &file, uint32_t compressedSize)
    {
        std::vector<uint8_t> compressedData(compressedSize);
        file.read(reinterpret_cast<char *>(compressedData.data()), compressedSize);

        bytesPerLine = (width + 1) / 2;
        pixelData.resize(bytesPerLine * height, 0);

        int x = 0, y = height - 1; // BMP хранится снизу вверх
        size_t i = 0;

        while (i < compressedData.size() && y >= 0)
        {
            uint8_t count = compressedData[i++];
            uint8_t value = compressedData[i++];

            if (count == 0)
            {
                // Специальные коды
                if (value == 0)
                {
                    // Конец строки
                    x = 0;
                    y--;
                }
                else if (value == 1)
                {
                    // Конец bitmap
                    break;
                }
                else if (value == 2)
                {
                    // Delta (пропуск) - не реализовано для простоты
                    i += 2;
                }
                else
                {
                    // Абсолютный режим
                    int bytesToRead = (value + 1) / 2;
                    for (int j = 0; j < bytesToRead; j++)
                    {
                        if (i < compressedData.size())
                        {
                            uint8_t byteVal = compressedData[i++];
                            setPixel(x, y, byteVal >> 4);
                            x++;
                            if (x < width)
                            {
                                setPixel(x, y, byteVal & 0x0F);
                                x++;
                            }
                        }
                    }
                    // Выравнивание до четного байта
                    if (bytesToRead % 2 != 0)
                    {
                        i++;
                    }
                }
            }
            else
            {
                // Закодированный режим
                uint8_t color1 = value >> 4;
                uint8_t color2 = value & 0x0F;

                for (int j = 0; j < count; j++)
                {
                    setPixel(x, y, (j % 2 == 0) ? color1 : color2);
                    x++;
                    if (x >= width)
                    {
                        x = 0;
                        y--;
                        if (y < 0)
                            break;
                    }
                }
            }
        }
    }

    void setPixel(int x, int y, uint8_t color)
    {
        if (x < 0 || x >= width || y < 0 || y >= height)
            return;

        int byteIndex = y * bytesPerLine + x / 2;
        if (x % 2 == 0)
        {
            pixelData[byteIndex] = (pixelData[byteIndex] & 0x0F) | (color << 4);
        }
        else
        {
            pixelData[byteIndex] = (pixelData[byteIndex] & 0xF0) | color;
        }
    }

    uint8_t getPixel(const uint8_t *line, int pixelPos)
    {
        int bytePos = pixelPos / 2;
        if (pixelPos % 2 == 0)
        {
            return (line[bytePos] >> 4) & 0x0F;
        }
        else
        {
            return line[bytePos] & 0x0F;
        }
    }

    void rleEncode(std::vector<uint8_t> &output)
    {
        // Обрабатываем строки снизу вверх (BMP формат)
        for (int y = height - 1; y >= 0; --y)
        {
            const uint8_t *line = pixelData.data() + y * bytesPerLine;

            int x = 0;
            while (x < width)
            {
                uint8_t currentPixel = getPixel(line, x);
                int runLength = 1;

                // Ищем последовательность одинаковых пикселей
                while (x + runLength < width && runLength < 255 &&
                       getPixel(line, x + runLength) == currentPixel)
                {
                    runLength++;
                }

                if (runLength > 1)
                {
                    // Закодированный режим
                    output.push_back(static_cast<uint8_t>(runLength));
                    output.push_back((currentPixel << 4) | currentPixel);
                    x += runLength;
                }
                else
                {
                    // Абсолютный режим
                    int absCount = 1;
                    std::vector<uint8_t> absPixels;
                    absPixels.push_back(currentPixel);

                    // Собираем различные пиксели
                    while (x + absCount < width && absCount < 255)
                    {
                        uint8_t nextPixel = getPixel(line, x + absCount);

                        // Останавливаемся, если находим 2 одинаковых пикселя подряд
                        if (absCount + 1 < 255 && x + absCount + 1 < width &&
                            getPixel(line, x + absCount + 1) == nextPixel)
                        {
                            break;
                        }

                        absPixels.push_back(nextPixel);
                        absCount++;
                    }

                    output.push_back(0);
                    output.push_back(static_cast<uint8_t>(absPixels.size()));

                    // Упаковываем пиксели
                    for (size_t i = 0; i < absPixels.size(); i += 2)
                    {
                        uint8_t byteVal = absPixels[i] << 4;
                        if (i + 1 < absPixels.size())
                        {
                            byteVal |= absPixels[i + 1];
                        }
                        output.push_back(byteVal);
                    }

                    // Дополняем если нечетное количество пикселей
                    if (absPixels.size() % 2 != 0)
                    {
                        output.push_back(0);
                    }

                    x += absCount;
                }
            }

            // Конец строки
            output.push_back(0);
            output.push_back(0);
        }

        // Конец bitmap
        output.push_back(0);
        output.push_back(1);
    }

public:
    bool loadBMP(const std::string &filename)
    {
        std::ifstream file(filename, std::ios::binary);
        if (!file)
        {
            std::cerr << "Error: Cannot open file: " << filename << std::endl;
            std::cerr << "Make sure the file exists in the current directory." << std::endl;
            return false;
        }

        BITMAPFILEHEADER fileHeader;
        BITMAPINFOHEADER infoHeader;

        file.read(reinterpret_cast<char *>(&fileHeader), sizeof(fileHeader));
        if (file.gcount() != sizeof(fileHeader))
        {
            std::cerr << "Error: Cannot read file header" << std::endl;
            return false;
        }

        file.read(reinterpret_cast<char *>(&infoHeader), sizeof(infoHeader));
        if (file.gcount() != sizeof(infoHeader))
        {
            std::cerr << "Error: Cannot read info header" << std::endl;
            return false;
        }

        if (fileHeader.bfType != 0x4D42)
        {
            std::cerr << "Error: Not a BMP file (wrong signature)" << std::endl;
            return false;
        }

        width = infoHeader.biWidth;
        height = infoHeader.biHeight;

        std::cout << "BMP File Information:" << std::endl;
        std::cout << "  Signature: " << std::hex << fileHeader.bfType << std::dec << std::endl;
        std::cout << "  File size: " << fileHeader.bfSize << " bytes" << std::endl;
        std::cout << "  Image dimensions: " << width << "x" << height << std::endl;
        std::cout << "  Bits per pixel: " << infoHeader.biBitCount << std::endl;
        std::cout << "  Compression: " << infoHeader.biCompression << " (0=uncompressed, 2=RLE4)" << std::endl;
        std::cout << "  Image size: " << infoHeader.biSizeImage << " bytes" << std::endl;

        if (!validateFormat(infoHeader))
        {
            return false;
        }

        // Читаем палитру (16 цветов × 4 байта каждый)
        palette.resize(64);
        file.read(reinterpret_cast<char *>(palette.data()), 64);

        readPixelData(file, fileHeader, infoHeader);

        std::cout << "File loaded successfully!" << std::endl;
        return true;
    }

    // Создаем простой тестовый BMP с правильными цветами
    void createSimpleTestBMP()
    {
        width = 8;
        height = 8;
        bytesPerLine = (width + 1) / 2;

        // Создаем простой паттерн: шахматная доска
        pixelData.resize(bytesPerLine * height, 0);

        for (int y = 0; y < height; y++)
        {
            for (int x = 0; x < width; x++)
            {
                int byteIndex = y * bytesPerLine + x / 2;
                // Используем цвета 1 и 2 для лучшей видимости
                uint8_t color = ((x + y) % 2) ? 0x01 : 0x02;

                if (x % 2 == 0)
                {
                    pixelData[byteIndex] = (pixelData[byteIndex] & 0x0F) | (color << 4);
                }
                else
                {
                    pixelData[byteIndex] = (pixelData[byteIndex] & 0xF0) | color;
                }
            }
        }

        // Создаем правильную палитру (BGR формат, а не RGB)
        palette.resize(64, 0);

        // Цвет 0: Черный
        palette[0] = 0;
        palette[1] = 0;
        palette[2] = 0;
        palette[3] = 0;

        // Цвет 1: Красный
        palette[4] = 0;
        palette[5] = 0;
        palette[6] = 255;
        palette[7] = 0;

        // Цвет 2: Зеленый
        palette[8] = 0;
        palette[9] = 255;
        palette[10] = 0;
        palette[11] = 0;

        // Цвет 3: Синий
        palette[12] = 255;
        palette[13] = 0;
        palette[14] = 0;
        palette[15] = 0;

        // Остальные цвета (4-15) оставляем черными

        std::cout << "Simple test BMP created: 8x8 checkerboard (red and green)" << std::endl;
    }

    bool saveRLEBMP(const std::string &filename)
    {
        std::ofstream file(filename, std::ios::binary);
        if (!file)
        {
            std::cerr << "Error: Cannot create output file: " << filename << std::endl;
            return false;
        }

        // Подготавливаем RLE-закодированные данные
        std::vector<uint8_t> encodedData;
        rleEncode(encodedData);

        // Отладочная информация
        std::cout << "Encoded data size: " << encodedData.size() << " bytes" << std::endl;

        // Подготавливаем заголовок файла
        BITMAPFILEHEADER fileHeader = {};
        fileHeader.bfType = 0x4D42;
        fileHeader.bfOffBits = sizeof(fileHeader) + sizeof(BITMAPINFOHEADER) + palette.size();
        fileHeader.bfSize = fileHeader.bfOffBits + encodedData.size();

        // Подготавливаем информационный заголовок
        BITMAPINFOHEADER infoHeader = {};
        infoHeader.biSize = sizeof(infoHeader);
        infoHeader.biWidth = width;
        infoHeader.biHeight = height;
        infoHeader.biPlanes = 1;
        infoHeader.biBitCount = 4;
        infoHeader.biCompression = 2; // BI_RLE4
        infoHeader.biSizeImage = static_cast<uint32_t>(encodedData.size());
        infoHeader.biXPelsPerMeter = 2835; // 72 DPI
        infoHeader.biYPelsPerMeter = 2835; // 72 DPI
        infoHeader.biClrUsed = 16;
        infoHeader.biClrImportant = 16;

        // Записываем заголовки и данные
        file.write(reinterpret_cast<char *>(&fileHeader), sizeof(fileHeader));
        file.write(reinterpret_cast<char *>(&infoHeader), sizeof(infoHeader));
        file.write(reinterpret_cast<char *>(palette.data()), palette.size());
        file.write(reinterpret_cast<char *>(encodedData.data()), encodedData.size());

        std::cout << "RLE compressed file saved as: " << filename << std::endl;

        return true;
    }
};

int main()
{
    BMPRLEEncoder encoder;
    std::string inputFilename, outputFilename;
    std::string useTest;

    std::cout << "Do you want to use a test image? (yes/no): ";
    std::cin >> useTest;

    if (useTest == "yes" || useTest == "y")
    {
        // Используем тестовое изображение
        encoder.createSimpleTestBMP();
        outputFilename = "test_compressed.bmp";
        std::cout << "Using test image. Output file: " << outputFilename << std::endl;
    }
    else
    {
        // Используем пользовательское изображение
        std::cout << "Enter input BMP filename: ";
        std::cin >> inputFilename;

        if (!encoder.loadBMP(inputFilename))
        {
            std::cerr << "Failed to load BMP file!" << std::endl;
            std::cerr << "Please make sure:" << std::endl;
            std::cerr << "1. The file exists in the same directory as the program" << std::endl;
            std::cerr << "2. The file is a 16-color (4-bit) BMP" << std::endl;
            std::cerr << "3. The width is even" << std::endl;
            return 1;
        }

        std::cout << "Enter output filename: ";
        std::cin >> outputFilename;
    }

    if (!encoder.saveRLEBMP(outputFilename))
    {
        std::cerr << "Error saving compressed file!" << std::endl;
        return 1;
    }

    std::cout << "File processed successfully!" << std::endl;
    std::cout << "Check the output file: " << outputFilename << std::endl;

    // Тестируем загрузку сжатого файла
    std::cout << "\nTesting loading of compressed file..." << std::endl;
    BMPRLEEncoder testEncoder;
    if (testEncoder.loadBMP(outputFilename))
    {
        std::cout << "SUCCESS: Compressed file can be loaded and decoded!" << std::endl;
    }
    else
    {
        std::cout << "WARNING: Compressed file cannot be loaded" << std::endl;
    }

    return 0;
}