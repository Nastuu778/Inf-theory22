#include <iostream>
#include <fstream>
#include <vector>
#include <algorithm>
#include <map>
#include <string>
#include <cmath>
#include <iomanip>
#include <memory>
#include <queue>

using namespace std;

// ==================== Структуры данных ====================

struct Symbol
{
    double prob;
    string code;
    int index;
};

struct Node
{
    string symbol;
    double prob;
    Node *left;
    Node *right;

    Node(string s, double p) : symbol(s), prob(p), left(nullptr), right(nullptr) {}
    Node(double p, Node *l, Node *r) : symbol(""), prob(p), left(l), right(r) {}
};

// ==================== Вспомогательные функции ====================

// Функция для вычисления энтропии и избыточности
double calculateEntropy(const map<string, int> &blocks, int totalBlocks, int alphabetSize, int blockSize)
{
    double entropy = 0.0;

    for (const auto &pair : blocks)
    {
        double probability = static_cast<double>(pair.second) / totalBlocks;
        if (probability > 0)
        {
            entropy -= probability * log2(probability);
        }
    }

    double maxEntropy = blockSize * log2(alphabetSize);
    return (maxEntropy > 0) ? 1 - entropy / maxEntropy : 0; // возвращаем избыточность
}

// Разделение текста на блоки
vector<string> splitIntoBlocks(const string &text, int blockSize)
{
    vector<string> blocks;
    for (size_t i = 0; i < text.length(); i += blockSize)
    {
        blocks.push_back(text.substr(i, blockSize));
    }
    return blocks;
}

// Подсчет частот блоков
map<string, int> countFrequencies(const vector<string> &blocks)
{
    map<string, int> freq;
    for (const auto &block : blocks)
    {
        freq[block]++;
    }
    return freq;
}

// ==================== Алгоритм Шеннона-Фано ====================

void shannonFano(vector<Symbol> &symbols, int start, int end)
{
    if (start >= end)
        return;

    double total = 0;
    for (int i = start; i <= end; i++)
    {
        total += symbols[i].prob;
    }

    double half = 0;
    int split = start;
    double minDiff = total;

    for (int i = start; i <= end; i++)
    {
        half += symbols[i].prob;
        double diff = abs(total - 2 * half);
        if (diff < minDiff)
        {
            minDiff = diff;
            split = i;
        }
    }

    for (int i = start; i <= split; i++)
    {
        symbols[i].code += "1";
    }
    for (int i = split + 1; i <= end; i++)
    {
        symbols[i].code += "0";
    }

    shannonFano(symbols, start, split);
    shannonFano(symbols, split + 1, end);
}

map<string, string> buildShannonFanoCodes(const map<string, int> &freq, int total)
{
    vector<Symbol> symbols;
    int index = 0;

    for (const auto &pair : freq)
    {
        Symbol s;
        s.prob = static_cast<double>(pair.second) / total;
        s.code = "";
        s.index = index++;
        symbols.push_back(s);
    }

    sort(symbols.begin(), symbols.end(), [](const Symbol &a, const Symbol &b)
         { return a.prob > b.prob; });

    shannonFano(symbols, 0, symbols.size() - 1);

    map<string, string> codes;
    auto it = freq.begin();
    for (size_t i = 0; i < symbols.size(); i++, it++)
    {
        codes[it->first] = symbols[i].code;
    }

    return codes;
}

// ==================== Алгоритм Хаффмана ====================

struct CompareNodes
{
    bool operator()(Node *a, Node *b)
    {
        return a->prob > b->prob;
    }
};

void findTwoMinNodes(vector<Node *> &nodes, Node *&min1, Node *&min2)
{
    min1 = nullptr;
    min2 = nullptr;

    for (Node *node : nodes)
    {
        if (!min1 || node->prob < min1->prob)
        {
            min2 = min1;
            min1 = node;
        }
        else if (!min2 || node->prob < min2->prob)
        {
            min2 = node;
        }
    }
}

void removeNode(vector<Node *> &nodes, Node *target)
{
    for (auto it = nodes.begin(); it != nodes.end(); ++it)
    {
        if (*it == target)
        {
            nodes.erase(it);
            break;
        }
    }
}

void generateCodes(Node *node, string code, map<string, string> &codes)
{
    if (!node)
        return;

    if (!node->left && !node->right)
    {
        codes[node->symbol] = code;
        return;
    }

    generateCodes(node->left, code + "0", codes);
    generateCodes(node->right, code + "1", codes);
}

void deleteTree(Node *node)
{
    if (!node)
        return;
    deleteTree(node->left);
    deleteTree(node->right);
    delete node;
}

map<string, string> buildHuffmanCodes(const map<string, int> &freq, int total)
{
    vector<Node *> nodes;

    for (const auto &pair : freq)
    {
        double probability = static_cast<double>(pair.second) / total;
        nodes.push_back(new Node(pair.first, probability));
    }

    while (nodes.size() > 1)
    {
        Node *min1 = nullptr;
        Node *min2 = nullptr;
        findTwoMinNodes(nodes, min1, min2);

        double newProb = min1->prob + min2->prob;
        Node *newNode = new Node(newProb, min1, min2);

        removeNode(nodes, min1);
        removeNode(nodes, min2);
        nodes.push_back(newNode);
    }

    map<string, string> codes;
    if (!nodes.empty())
    {
        generateCodes(nodes[0], "", codes);
        deleteTree(nodes[0]);
    }

    return codes;
}

// ==================== Классы для работы с битами ====================

class BitWriter
{
private:
    vector<unsigned char> buffer;
    unsigned char currentByte;
    int bitCount;

public:
    BitWriter() : currentByte(0), bitCount(0) {}

    void writeBit(int bit)
    {
        currentByte = (currentByte << 1) | (bit & 1);
        bitCount++;
        if (bitCount == 8)
        {
            buffer.push_back(currentByte);
            currentByte = 0;
            bitCount = 0;
        }
    }

    void writeBits(const string &bits)
    {
        for (char bit : bits)
        {
            writeBit(bit == '1' ? 1 : 0);
        }
    }

    void writeByte(unsigned char byte)
    {
        if (bitCount == 0)
        {
            buffer.push_back(byte);
        }
        else
        {
            for (int i = 7; i >= 0; i--)
            {
                writeBit((byte >> i) & 1);
            }
        }
    }

    void writeInt(int value)
    {
        for (int i = 0; i < 4; i++)
        {
            writeByte((value >> (24 - i * 8)) & 0xFF);
        }
    }

    vector<unsigned char> getData()
    {
        if (bitCount > 0)
        {
            buffer.push_back(currentByte << (8 - bitCount));
        }
        return buffer;
    }
};

class BitReader
{
private:
    const vector<unsigned char> &data;
    size_t bytePos;
    int bitPos;

public:
    BitReader(const vector<unsigned char> &input) : data(input), bytePos(0), bitPos(7) {}

    int readBit()
    {
        if (bytePos >= data.size())
            return -1;

        int bit = (data[bytePos] >> bitPos) & 1;
        bitPos--;

        if (bitPos < 0)
        {
            bitPos = 7;
            bytePos++;
        }

        return bit;
    }

    unsigned char readByte()
    {
        unsigned char byte = 0;
        for (int i = 0; i < 8; i++)
        {
            int bit = readBit();
            if (bit == -1)
                break;
            byte = (byte << 1) | bit;
        }
        return byte;
    }

    int readInt()
    {
        int value = 0;
        for (int i = 0; i < 4; i++)
        {
            unsigned char byte = readByte();
            value = (value << 8) | byte;
        }
        return value;
    }
};

// ==================== Основной класс архиватора ====================

class Archiver
{
private:
    int findOptimalBlockSize(const string &text)
    {
        int bestSize = 1;
        double bestRedundancy = 1.0;
        const int alphabetSize = 256;

        for (int blockSize = 1; blockSize <= 8; blockSize++)
        {
            auto blocks = splitIntoBlocks(text, blockSize);
            auto freq = countFrequencies(blocks);
            double redundancy = calculateEntropy(freq, blocks.size(), alphabetSize, blockSize);

            if (redundancy < bestRedundancy)
            {
                bestRedundancy = redundancy;
                bestSize = blockSize;
            }
        }

        return bestSize;
    }

public:
    void compress(const string &inputFile, const string &outputFile)
    {
        // Чтение входного файла
        ifstream in(inputFile, ios::binary);
        if (!in)
        {
            cerr << "Ошибка открытия файла: " << inputFile << endl;
            return;
        }

        string text((istreambuf_iterator<char>(in)), istreambuf_iterator<char>());
        in.close();

        // Подбор оптимального размера блока
        int blockSize = findOptimalBlockSize(text);
        cout << "Выбран размер блока: " << blockSize << endl;

        // Разделение на блоки и подсчет частот
        auto blocks = splitIntoBlocks(text, blockSize);
        auto freq = countFrequencies(blocks);

        // Построение кодов обоими алгоритмами
        auto shannonCodes = buildShannonFanoCodes(freq, blocks.size());
        auto huffmanCodes = buildHuffmanCodes(freq, blocks.size());

        // Выбор лучшего алгоритма
        map<string, string> bestCodes;
        string algorithmName;

        double shannonTotalBits = 0, huffmanTotalBits = 0;
        for (const auto &block : blocks)
        {
            shannonTotalBits += shannonCodes[block].length();
            huffmanTotalBits += huffmanCodes[block].length();
        }

        if (shannonTotalBits <= huffmanTotalBits)
        {
            bestCodes = shannonCodes;
            algorithmName = "Shannon-Fano";
        }
        else
        {
            bestCodes = huffmanCodes;
            algorithmName = "Huffman";
        }

        cout << "Выбран алгоритм: " << algorithmName << endl;
        cout << "Общий размер данных: " << (shannonTotalBits <= huffmanTotalBits ? shannonTotalBits : huffmanTotalBits) << " бит" << endl;

        // Запись сжатого файла
        BitWriter writer;

        // Заголовок
        writer.writeByte(blockSize);                               // размер блока
        writer.writeByte(algorithmName == "Shannon-Fano" ? 0 : 1); // алгоритм
        writer.writeInt(bestCodes.size());                         // количество кодов

        // Таблица кодов
        for (const auto &pair : bestCodes)
        {
            writer.writeByte(pair.first.length()); // длина блока
            for (char c : pair.first)
            {
                writer.writeByte(c); // сам блок
            }
            writer.writeByte(pair.second.length()); // длина кода
            writer.writeBits(pair.second);          // код
        }

        // Данные
        writer.writeInt(blocks.size()); // количество блоков
        for (const auto &block : blocks)
        {
            writer.writeBits(bestCodes[block]);
        }

        // Сохранение в файл
        ofstream out(outputFile, ios::binary);
        auto compressedData = writer.getData();
        out.write(reinterpret_cast<const char *>(compressedData.data()), compressedData.size());
        out.close();

        double compressionRatio = static_cast<double>(text.length()) / compressedData.size();
        cout << "Коэффициент сжатия: " << fixed << setprecision(2) << compressionRatio << endl;
    }

    void decompress(const string &inputFile, const string &outputFile)
    {
        // Чтение сжатого файла
        ifstream in(inputFile, ios::binary);
        if (!in)
        {
            cerr << "Ошибка открытия файла: " << inputFile << endl;
            return;
        }

        vector<unsigned char> compressedData((istreambuf_iterator<char>(in)), istreambuf_iterator<char>());
        in.close();

        BitReader reader(compressedData);

        // Чтение заголовка
        int blockSize = reader.readByte();
        int algorithm = reader.readByte();
        int codeTableSize = reader.readInt();

        // Чтение таблицы кодов
        map<string, string> codeTable;
        for (int i = 0; i < codeTableSize; i++)
        {
            int blockLen = reader.readByte();
            string block;
            for (int j = 0; j < blockLen; j++)
            {
                block += reader.readByte();
            }
            int codeLen = reader.readByte();
            string code;
            for (int j = 0; j < codeLen; j++)
            {
                int bit = reader.readBit();
                if (bit == -1)
                    break;
                code += (bit ? '1' : '0');
            }
            codeTable[code] = block;
        }

        // Чтение и декодирование данных
        int numBlocks = reader.readInt();
        string decodedText;
        string currentCode;

        for (int i = 0; i < numBlocks; i++)
        {
            while (true)
            {
                int bit = reader.readBit();
                if (bit == -1)
                    break;

                currentCode += (bit ? '1' : '0');

                if (codeTable.find(currentCode) != codeTable.end())
                {
                    decodedText += codeTable[currentCode];
                    currentCode.clear();
                    break;
                }
            }
        }

        // Запись распакованного файла
        ofstream out(outputFile, ios::binary);
        out.write(decodedText.c_str(), decodedText.length());
        out.close();

        cout << "Файл распакован. Размер: " << decodedText.length() << " байт" << endl;
    }
};

// ==================== Главная функция ====================

int main()
{
    Archiver archiver;
    int choice;

    cout << "Архиватор с алгоритмами Шеннона-Фано и Хаффмана" << endl;
    cout << "1. Сжать файл" << endl;
    cout << "2. Распаковать файл" << endl;
    cout << "Выберите действие: ";
    cin >> choice;

    string inputFile, outputFile;

    cout << "Входной файл: ";
    cin >> inputFile;
    cout << "Выходной файл: ";
    cin >> outputFile;

    if (choice == 1)
    {
        archiver.compress(inputFile, outputFile);
    }
    else if (choice == 2)
    {
        archiver.decompress(inputFile, outputFile);
    }
    else
    {
        cerr << "Неверный выбор" << endl;
        return 1;
    }

    return 0;
}