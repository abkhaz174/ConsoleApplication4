#include <iostream>     // Для ввода/вывода
#include <windows.h>    // Windows API (консоль, время)
#include <ctime>        // Для srand и time
#include <cstdlib>      // Для rand / srand
#include <locale>       // Для setlocale
#include <io.h>         // Для _setmode
#include <fcntl.h>      // Для _O_U16TEXT

using namespace std;    // Стандартное пространство имён

// =================== САМОДЕЛЬНЫЕ КОНТЕЙНЕРЫ ===================

// -------------- Чисто виртуальный контейнер --------------
template<typename T>
class List {
public:
    virtual void push_back(const T& value) = 0;      // Добавление в конец
    virtual void insert(int pos, const T& value) = 0;// Вставка на позицию
    virtual void remove(int pos) = 0;               // Удаление элемента
    virtual int size() const = 0;                   // Количество элементов
    virtual T& operator[](int index) = 0;           // Доступ по индексу
    virtual ~List() {}                              // Виртуальный деструктор
};

// -------------- LinkedList (для символов и линий) --------------
template<typename T>
class LinkedList : public List<T> {
    struct Node {                                   // Узел списка
        T data;
        Node* next;
        Node(const T& value) : data(value), next(nullptr) {}
    };
    Node* head;                                     // Голова списка
    int count;                                      // Количество элементов
public:
    LinkedList() : head(nullptr), count(0) {}      // Конструктор

    void push_back(const T& value) override {      // Добавление в конец
        Node* newNode = new Node(value);
        if (!head) head = newNode;
        else {
            Node* temp = head;
            while (temp->next) temp = temp->next;
            temp->next = newNode;
        }
        count++;
    }

    void insert(int pos, const T& value) override { // Вставка на позицию
        if (pos < 0 || pos > count) return;
        Node* newNode = new Node(value);
        if (pos == 0) {                            // Вставка в начало
            newNode->next = head;
            head = newNode;
        }
        else {                                   // Вставка внутрь списка
            Node* temp = head;
            for (int i = 0; i < pos - 1; i++) temp = temp->next;
            newNode->next = temp->next;
            temp->next = newNode;
        }
        count++;
    }

    void remove(int pos) override {                 // Удаление элемента
        if (pos < 0 || pos >= count || !head) return;
        Node* temp = head;
        if (pos == 0) {                             // Удаляем голову
            head = head->next;
            delete temp;
        }
        else {                                    // Удаляем внутри списка
            for (int i = 0; i < pos - 1; i++) temp = temp->next;
            Node* toDelete = temp->next;
            temp->next = toDelete->next;
            delete toDelete;
        }
        count--;
    }

    T& operator[](int index) override {            // Доступ по индексу
        Node* temp = head;
        for (int i = 0; i < index; i++) temp = temp->next;
        return temp->data;
    }

    int size() const override { return count; }    // Количество элементов

    ~LinkedList() {                                // Деструктор
        while (head) {
            Node* temp = head;
            head = head->next;
            delete temp;
        }
    }
};

// -------------- ArrayList (для миллисекунд) --------------
template<typename T>
class ArrayList : public List<T> {
    T* data;
    int capacity;
    int count;

    void resize() {                                // Увеличение массива
        capacity *= 2;
        T* newData = new T[capacity];
        for (int i = 0; i < count; i++) newData[i] = data[i];
        delete[] data;
        data = newData;
    }

public:
    ArrayList(int initial = 4) : capacity(initial), count(0) {
        data = new T[capacity];
    }

    void push_back(const T& value) override {      // Добавление в конец
        if (count >= capacity) resize();
        data[count++] = value;
    }

    void insert(int pos, const T& value) override {// Вставка на позицию
        if (pos < 0 || pos > count) return;
        if (count >= capacity) resize();
        for (int i = count; i > pos; i--) data[i] = data[i - 1];
        data[pos] = value;
        count++;
    }

    void remove(int pos) override {                // Удаление элемента
        if (pos < 0 || pos >= count) return;
        for (int i = pos; i < count - 1; i++) data[i] = data[i + 1];
        count--;
    }

    T& operator[](int index) override {            // Доступ по индексу
        return data[index];
    }

    int size() const override { return count; }    // Количество элементов

    ~ArrayList() { delete[] data; }
};

// ================== УТИЛИТЫ КОНСОЛИ ==================
class ConsoleUtils {
public:
    static void init() {
        _setmode(_fileno(stdout), _O_U16TEXT);    // UTF-16 вывод
        _setmode(_fileno(stdin), _O_U16TEXT);     // UTF-16 ввод
        setlocale(LC_ALL, "");                     // Локаль
        system("cls");                             // Очистка экрана
    }

    static void setCursor(int x, int y) {
        COORD pos{ (SHORT)x, (SHORT)y };
        SetConsoleCursorPosition(GetStdHandle(STD_OUTPUT_HANDLE), pos);
    }

    static void setColor(int color) {
        SetConsoleTextAttribute(GetStdHandle(STD_OUTPUT_HANDLE), color);
    }

    static int randomColor() { return 1 + rand() % 15; } // Случайный цвет
};

// ================== АБСТРАКТНЫЙ КЛАСС ФИГУР ==================
class Figure {
public:
    virtual void update() = 0;                       // Обновление
    virtual bool isActive() const = 0;              // Проверка активности
    virtual ~Figure() {}
};

// ================== СИМВОЛ ==================
class MatrixSymbol {
    wchar_t ch;
public:
    MatrixSymbol() { ch = 33 + rand() % 94; }       // Генерация символа
    void draw(int x, int y, int color) const {
        ConsoleUtils::setCursor(x, y);
        ConsoleUtils::setColor(color);
        wcout << ch;
    }
    static void erase(int x, int y) {
        ConsoleUtils::setCursor(x, y);
        wcout << L' ';
    }
};

// ================== ВЗРЫВ ==================
class Explosion : public Figure {
    int cx, cy, minR, maxR, currentR;
    DWORD64 lastUpdate;
    bool active;
public:
    Explosion(int x, int y, int minR, int maxR)
        : cx(x), cy(y), minR(minR), maxR(maxR), currentR(minR),
        lastUpdate(GetTickCount64()), active(true) {
    }

    void update() override {
        DWORD64 now = GetTickCount64();
        if (now - lastUpdate < 500) return;         // Скорость взрыва 2 символа/сек
        lastUpdate = now;
        int color = ConsoleUtils::randomColor();
        for (int dx = -currentR; dx <= currentR; dx++)
            for (int dy = -currentR; dy <= currentR; dy++)
                if (dx * dx + dy * dy <= currentR * currentR) {
                    ConsoleUtils::setCursor(cx + dx, cy + dy);
                    ConsoleUtils::setColor(color);
                    wcout << L'*';
                }
        currentR++;
        if (currentR > maxR) active = false;
    }

    bool isActive() const override { return active; }
};

// ================== ЛИНИЯ ==================
class MatrixLine : public Figure {
    LinkedList<MatrixSymbol> symbols;
    int x, y, speed, length, explodeChance, minR, maxR;
    bool active;
    DWORD64 lastMove;
    LinkedList<Explosion*>& explosions;
public:
    MatrixLine(int row, int spd, int len,
        int chance, int minR, int maxR,
        LinkedList<Explosion*>& ex)
        : y(row), speed(spd), length(len), explodeChance(chance),
        minR(minR), maxR(maxR), x(-len), active(true),
        lastMove(GetTickCount64()), explosions(ex) {
    }

    void update() override {
        DWORD64 now = GetTickCount64();
        if (now - lastMove < 1000 / speed) return;
        lastMove = now;

        if (symbols.size() < length) symbols.push_back(MatrixSymbol());

        if (rand() % 1000 < explodeChance && length > 0) {
            explosions.push_back(new Explosion(x, y, minR, maxR));
            length--;
            symbols.remove(symbols.size() - 1);
        }

        for (int i = 0; i < symbols.size(); i++) {
            int drawX = x + i;
            if (drawX >= 0 && drawX < 80) symbols[i].draw(drawX, y, 2);
        }

        if (x >= 0) MatrixSymbol::erase(x - 1, y);
        x++;
        if (length <= 0 || x > 80) active = false;
    }

    bool isActive() const override { return active; }
};

// ================== МЕНЕДЖЕР ==================
class ApplicationManager {
    int speed = 0, length = 0, explodeChance = 0, minR = 0, maxR = 0;
    LinkedList<MatrixLine*> lines;
    LinkedList<Explosion*> explosions;
public:
    void input() {
        do { wcout << L"Скорость линий (1-30): "; wcin >> speed; } while (speed < 1 || speed > 30);
        do { wcout << L"Длина линий (1-30): "; wcin >> length; } while (length < 1 || length > 30);
        do { wcout << L"Вероятность взрыва (1-1000): "; wcin >> explodeChance; } while (explodeChance < 1 || explodeChance > 1000);
        do { wcout << L"Минимальный радиус (1-10): "; wcin >> minR; } while (minR < 1 || minR > 10);
        do { wcout << L"Максимальный радиус (>=min, <=10): "; wcin >> maxR; } while (maxR < minR || maxR > 10);
    }

    void run() {
        ConsoleUtils::init();
        srand((unsigned)time(nullptr));
        input();

        while (true) {
            if (lines.size() < 5) lines.push_back(new MatrixLine(rand() % 20, speed, length, explodeChance, minR, maxR, explosions));

            for (int i = 0; i < lines.size(); i++) lines[i]->update();
            for (int i = 0; i < explosions.size(); i++) explosions[i]->update();

            for (int i = lines.size() - 1; i >= 0; i--) {
                if (!lines[i]->isActive()) { delete lines[i]; lines.remove(i); }
            }

            for (int i = explosions.size() - 1; i >= 0; i--) {
                if (!explosions[i]->isActive()) { delete explosions[i]; explosions.remove(i); }
            }
        }
    }
};

// ================== MAIN ==================
int main() {
    ApplicationManager app;
    app.run();
    return 0;
}
