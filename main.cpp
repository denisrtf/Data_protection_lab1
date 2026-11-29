// Лабораторна робота 1
// Програма працює з 24-бітними BMP картинками.

#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <cstdlib>

using namespace std;

int width;   // ширина картинки
int height;  // висота картинки
vector<unsigned char> pic; // пікселі: для кожного пікселя 3 байти (синій, зелений, червоний)

int lfsr; // стан генератора LFSR

// читає число з 4 байт заголовка BMP
int readInt(unsigned char h[], int pos) {
    return h[pos] + h[pos + 1] * 256 + h[pos + 2] * 256 * 256 + h[pos + 3] * 256 * 256 * 256;
}

// записує число в 4 байти заголовка BMP
void writeInt(unsigned char h[], int pos, int value) {
    h[pos] = value % 256;
    h[pos + 1] = (value / 256) % 256;
    h[pos + 2] = (value / 256 / 256) % 256;
    h[pos + 3] = (value / 256 / 256 / 256) % 256;
}

// скільки байт займає один рядок у файлі BMP (має ділитися на 4)
int rowSize() {
    int size = width * 3;
    while (size % 4 != 0) {
        size++;
    }
    return size;
}

bool loadBMP(string fileName) {
    ifstream file(fileName, ios::binary);
    if (!file) {
        cout << "Не вдалося відкрити файл " << fileName << endl;
        return false;
    }

    unsigned char header[54];
    file.read((char*)header, 54);

    if (header[0] != 'B' || header[1] != 'M') {
        cout << "Це не BMP файл" << endl;
        return false;
    }
    if (header[28] != 24) {
        cout << "Потрібна 24-бітна BMP картинка" << endl;
        return false;
    }

    width = readInt(header, 18);
    height = readInt(header, 22);
    int start = readInt(header, 10);

    pic.resize(width * height * 3);
    vector<unsigned char> row(rowSize());

    file.seekg(start);
    // у BMP рядки записані знизу вгору
    for (int y = height - 1; y >= 0; y--) {
        file.read((char*)&row[0], rowSize());
        for (int i = 0; i < width * 3; i++) {
            pic[y * width * 3 + i] = row[i];
        }
    }
    return true;
}

bool saveBMP(string fileName) {
    ofstream file(fileName, ios::binary);
    if (!file) {
        cout << "Не вдалося створити файл " << fileName << endl;
        return false;
    }

    unsigned char header[54];
    for (int i = 0; i < 54; i++) {
        header[i] = 0;
    }
    header[0] = 'B';
    header[1] = 'M';
    writeInt(header, 2, 54 + rowSize() * height); 
    writeInt(header, 10, 54);                     
    writeInt(header, 14, 40);                     
    writeInt(header, 18, width);
    writeInt(header, 22, height);
    header[26] = 1;  // кількість площин
    header[28] = 24; // біт на піксель
    writeInt(header, 34, rowSize() * height);
    file.write((char*)header, 54);

    vector<unsigned char> row(rowSize(), 0);
    for (int y = height - 1; y >= 0; y--) {
        for (int i = 0; i < width * 3; i++) {
            row[i] = pic[y * width * 3 + i];
        }
        file.write((char*)&row[0], rowSize());
    }
    return true;
}

// ---------- LFSR ----------
// 16-бітний регістр, поліном x^16 + x^14 + x^13 + x^11 + 1
// Беремо біти 0, 2, 3, 5, складаємо їх (XOR = сума по модулю 2),
// зсуваємо регістр вправо, а новий біт ставимо зліва.
int lfsrBit() {
    int b0 = lfsr % 2;
    int b2 = (lfsr / 4) % 2;
    int b3 = (lfsr / 8) % 2;
    int b5 = (lfsr / 32) % 2;
    int bit = (b0 + b2 + b3 + b5) % 2;
    lfsr = lfsr / 2 + bit * 32768;
    return bit;
}

// випадкове число з 16 бітів LFSR
int lfsrNumber() {
    int number = 0;
    for (int i = 0; i < 16; i++) {
        number = number * 2 + lfsrBit();
    }
    return number;
}

// таблиця перестановки: table[i] - номер блоку оригіналу, який стане на місце i
void makeTable(int key, int table[], int n) {
    lfsr = key;
    for (int i = 0; i < n; i++) {
        table[i] = i;
    }
    // тасування Фішера-Єйтса
    for (int i = n - 1; i > 0; i--) {
        int j = lfsrNumber() % (i + 1);
        int temp = table[i];
        table[i] = table[j];
        table[j] = temp;
    }
}

// ставить блоки на нові місця: на місце i ставиться блок from[i]
void moveBlocks(int from[], int cols, int rows) {
    int bw = width / cols;  // ширина блоку
    int bh = height / rows; // висота блоку
    vector<unsigned char> result = pic;

    for (int i = 0; i < cols * rows; i++) {
        int toX = (i % cols) * bw;
        int toY = (i / cols) * bh;
        int fromX = (from[i] % cols) * bw;
        int fromY = (from[i] / cols) * bh;

        // копіюємо блок по пікселях
        for (int y = 0; y < bh; y++) {
            for (int x = 0; x < bw; x++) {
                for (int c = 0; c < 3; c++) {
                    result[((toY + y) * width + toX + x) * 3 + c] = pic[((fromY + y) * width + fromX + x) * 3 + c];
                }
            }
        }
    }
    pic = result;
}

void encrypt(int key, int cols, int rows) {
    int table[1000];
    makeTable(key, table, cols * rows);
    moveBlocks(table, cols, rows);
}

void decrypt(int key, int cols, int rows) {
    int table[1000];
    int back[1000];
    makeTable(key, table, cols * rows);
    for (int i = 0; i < cols * rows; i++) {
        back[table[i]] = i;
    }
    moveBlocks(back, cols, rows);
}

// ---------- Злам перебором ----------
// Пробуємо всі ключі від 1 до 65535. Для кожного "розшифровуємо" картинку
// і рахуємо, наскільки відрізняються пікселі на межах блоків.
// У правильній картинці межі гладкі, тому різниця найменша.

// різниця кольорів двох пікселів
int diff(int x1, int y1, int x2, int y2) {
    int sum = 0;
    for (int c = 0; c < 3; c++) {
        sum += abs(pic[(y1 * width + x1) * 3 + c] - pic[(y2 * width + x2) * 3 + c]);
    }
    return sum;
}

int crack(int cols, int rows) {
    int bw = width / cols;
    int bh = height / rows;
    int n = cols * rows;
    int table[1000];
    int back[1000];

    int bestKey = 1;
    long long bestScore = -1;

    for (int key = 1; key <= 65535; key++) {
        makeTable(key, table, n);
        for (int i = 0; i < n; i++) {
            back[table[i]] = i;
        }
        // після розшифрування на місці p стоятиме блок back[p] із зашифрованої картинки
        long long score = 0;
        for (int p = 0; p < n; p++) {
            int ax = (back[p] % cols) * bw;
            int ay = (back[p] / cols) * bh;

            // порівнюємо з блоком праворуч
            if (p % cols != cols - 1) {
                int bx = (back[p + 1] % cols) * bw;
                int by = (back[p + 1] / cols) * bh;
                for (int y = 0; y < bh; y++) {
                    score += diff(ax + bw - 1, ay + y, bx, by + y);
                }
            }
            // порівнюємо з блоком знизу
            if (p + cols < n) {
                int bx = (back[p + cols] % cols) * bw;
                int by = (back[p + cols] / cols) * bh;
                for (int x = 0; x < bw; x++) {
                    score += diff(ax + x, ay + bh - 1, bx + x, by);
                }
            }
        }
        if (bestScore == -1 || score < bestScore) {
            bestScore = score;
            bestKey = key;
        }
    }
    return bestKey;
}

int main() {
#ifdef _WIN32
    system("chcp 65001 > nul"); // Українська для консоі
#endif

    int choice;
    cout << "1 - зашифрувати" << endl;
    cout << "2 - розшифрувати" << endl;
    cout << "3 - підібрати ключ" << endl;
    cout << "Ваш вибір: ";
    cin >> choice;

    string inFile, outFile;
    cout << "Вхідний файл (.bmp): ";
    cin >> inFile;
    cout << "Вихідний файл (.bmp): ";
    cin >> outFile;

    int cols, rows;
    cout << "Скільки блоків по ширині і по висоті через пробіл (наприклад 4 3)(до 30 30): ";
    cin >> cols >> rows;
    if (cols < 1 || rows < 1 || cols * rows > 1000) {
        cout << "Неправильна кількість блоків" << endl;
        return 1;
    }

    if (!loadBMP(inFile)) {
        return 1;
    }

    if (choice == 1 || choice == 2) {
        int key;
        cout << "Ключ (від 1 до 65535): ";
        cin >> key;
        if (key < 1 || key > 65535) {
            cout << "Неправильний ключ" << endl;
            return 1;
        }
        if (choice == 1) {
            encrypt(key, cols, rows);
            cout << "Картинку зашифровано" << endl;
        } else {
            decrypt(key, cols, rows);
            cout << "Картинку розшифровано" << endl;
        }
    } else if (choice == 3) {
        cout << "Перебор ключів..." << endl;
        int key = crack(cols, rows);
        cout << "Знайдено ключ: " << key << endl;
        decrypt(key, cols, rows);
    } else {
        cout << "Такого пункту немає" << endl;
        return 1;
    }

    if (saveBMP(outFile)) {
        cout << "Результат збережено у файл " << outFile << endl;
    }
    return 0;
}
