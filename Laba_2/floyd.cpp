#include <iostream>
#include <fstream>
#include <sstream>
#include <vector>
#include <string>
#include <limits>
#include <iomanip>
#ifdef _WIN32
#include <windows.h>
#endif
using namespace std;
const long long INF = numeric_limits<long long>::max() / 4;
const long long NEG_INF = -INF;
bool parseCell(const string& s, long long& v) {
    if (s == "INF" || s == "inf" || s == "Inf" || s == "\xE2\x88\x9E") { v = INF; return true; }
    try {
        size_t pos; long long x = stoll(s, &pos);
        if (pos != s.size() || x > 1000000000LL || x < -1000000000LL) return false;
        v = x; return true;
    } catch (...) { return false; }
}
// Прибирає пробіли, \r і лапки на початку та в кінці рядка
// (лапки з'являються, якщо скопіювати шлях через "Копіювати як шлях" у Провіднику)
string trimName(string s) {
    const string junk = " \t\r\n\"'";
    size_t b = s.find_first_not_of(junk);
    if (b == string::npos) return "";
    size_t e = s.find_last_not_of(junk);
    return s.substr(b, e - b + 1);
}
bool readMatrix(istream& in, vector<vector<long long>>& d, bool interactive) {
    string tok; int n;
    if (interactive) cout << "Кількість вершин n (1..100): ";
    if (!(in >> tok)) return false;
    // Блокнот може зберегти файл з BOM (EF BB BF) на початку - прибираємо його
    if (tok.size() >= 3 && tok.compare(0, 3, "\xEF\xBB\xBF") == 0) tok.erase(0, 3);
    try { n = stoi(tok); } catch (...) { cout << "Помилка: n має бути цілим числом.\n"; return false; }
    if (n < 1 || n > 100) { cout << "Помилка: n має бути від 1 до 100.\n"; return false; }
    d.assign(n, vector<long long>(n));
    if (interactive) cout << "Введіть матрицю " << n << "x" << n << " (INF - немає ребра):\n";
    for (int i = 0; i < n; i++)
        for (int j = 0; j < n; j++) {
            if (!(in >> tok)) { cout << "Помилка: замало елементів у матриці.\n"; return false; }
            if (!parseCell(tok, d[i][j])) { cout << "Помилка: некоректне значення '" << tok << "' у рядку " << i + 1 << ".\n"; return false; }
        }
    for (int i = 0; i < n; i++)
        if (d[i][i] != 0 && d[i][i] != INF) { cout << "Увага: d[" << i + 1 << "][" << i + 1 << "] != 0, використано 0.\n"; d[i][i] = 0; }
        else d[i][i] = 0;
    return true;
}
void floyd(vector<vector<long long>>& d, vector<vector<int>>& nxt) {
    int n = d.size();
    nxt.assign(n, vector<int>(n, -1));
    for (int i = 0; i < n; i++)
        for (int j = 0; j < n; j++)
            if (d[i][j] < INF) nxt[i][j] = j;
    for (int k = 0; k < n; k++)
        for (int i = 0; i < n; i++) {
            if (d[i][k] >= INF) continue;
            for (int j = 0; j < n; j++)
                if (d[k][j] < INF && d[i][k] + d[k][j] < d[i][j]) {
                    d[i][j] = d[i][k] + d[k][j];
                    nxt[i][j] = nxt[i][k];
                }
        }
    for (int k = 0; k < n; k++)
        if (d[k][k] < 0)
            for (int i = 0; i < n; i++)
                for (int j = 0; j < n; j++)
                    if (d[i][k] < INF && d[k][j] < INF) { d[i][j] = NEG_INF; nxt[i][j] = -1; }
}
string cell(long long v) {
    if (v >= INF) return "INF";
    if (v <= NEG_INF) return "-INF";
    return to_string(v);
}
void printMatrix(const vector<vector<long long>>& d, const string& title) {
    int n = d.size();
    cout << title << "\n     ";
    for (int j = 0; j < n; j++) cout << setw(6) << j + 1;
    cout << "\n";
    for (int i = 0; i < n; i++) {
        cout << setw(4) << i + 1 << " ";
        for (int j = 0; j < n; j++) cout << setw(6) << cell(d[i][j]);
        cout << "\n";
    }
}
void printNext(const vector<vector<int>>& nxt) {
    int n = nxt.size();
    cout << "Матриця шляхів (наступна вершина на шляху i -> j, '-' - шляху немає):\n     ";
    for (int j = 0; j < n; j++) cout << setw(4) << j + 1;
    cout << "\n";
    for (int i = 0; i < n; i++) {
        cout << setw(4) << i + 1 << " ";
        for (int j = 0; j < n; j++) cout << setw(4) << (nxt[i][j] < 0 ? string("-") : to_string(nxt[i][j] + 1));
        cout << "\n";
    }
}
string pathStr(const vector<vector<long long>>& d, const vector<vector<int>>& nxt, int u, int v) {
    if (d[u][v] >= INF) return "шляху немає";
    if (d[u][v] <= NEG_INF) return "шлях проходить через від'ємний цикл (довжина -INF)";
    string s = to_string(u + 1);
    for (int cur = u; cur != v; ) { cur = nxt[cur][v]; s += " -> " + to_string(cur + 1); }
    return s;
}
int readChoice(const string& prompt, int lo, int hi) {
    string s;
    while (true) {
        cout << prompt;
        if (!(cin >> s)) exit(0);
        try { size_t p; int x = stoi(s, &p); if (p == s.size() && x >= lo && x <= hi) return x; } catch (...) {}
        cout << "Помилка: введіть число від " << lo << " до " << hi << ".\n";
    }
}
// Пауза, щоб результат не "з'їхав" угору під меню
void pause() {
    cout << "\nНатисніть Enter, щоб повернутися до меню...";
    cin.ignore(numeric_limits<streamsize>::max(), '\n'); // прибираємо Enter після останнього введеного числа
    cin.get();                                           // чекаємо, поки користувач натисне Enter
}
int main() {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8); SetConsoleCP(CP_UTF8);
#endif
    vector<vector<long long>> w, d; vector<vector<int>> nxt;
    while (true) {
        cout << "\n=== Флойд-Уоршелл ===\n1. Завантажити матрицю з файлу\n2. Ввести матрицю з клавіатури\n"
                "3. Найкоротші шляхи для всіх пар\n4. Найкоротший шлях між двома вершинами\n0. Вихід\n";
        int ch = readChoice("Ваш вибір: ", 0, 4);
        if (ch == 0) break;
        if (ch == 1) {
            string name;
            cout << "Ім'я файлу: ";
            cin.ignore(numeric_limits<streamsize>::max(), '\n'); // прибираємо Enter після вибору пункту меню
            getline(cin, name);                                   // читаємо весь рядок, разом із пробілами
            name = trimName(name);
            if (name.empty()) { cout << "Помилка: ім'я файлу порожнє.\n"; continue; }
            ifstream f(name);
            if (!f) { cout << "Не вдалося відкрити файл \"" << name << "\".\n"; continue; }
            if (readMatrix(f, w, false)) { printMatrix(w, "Матриця відстаней:"); } else w.clear();
        } else if (ch == 2) {
            if (!readMatrix(cin, w, true)) { w.clear(); cin.clear(); cin.ignore(numeric_limits<streamsize>::max(), '\n'); }
        } else {
            if (w.empty()) { cout << "Спочатку задайте матрицю.\n"; continue; }
            d = w; floyd(d, nxt);
            bool neg = false;
            for (size_t i = 0; i < d.size(); i++) if (d[i][i] < 0) neg = true;
            if (neg) cout << "Граф містить від'ємний цикл: частина відстаней дорівнює -INF.\n";
            if (ch == 3) {
                printMatrix(d, "Матриця мінімальних відстаней:");
                printNext(nxt);
            } else {
                int n = w.size();
                int u = readChoice("Початкова вершина (1.." + to_string(n) + "): ", 1, n) - 1;
                int v = readChoice("Кінцева вершина (1.." + to_string(n) + "): ", 1, n) - 1;
                cout << "Відстань " << u + 1 << " -> " << v + 1 << ": " << cell(d[u][v]) << "\n";
                cout << "Шлях: " << pathStr(d, nxt, u, v) << "\n";
            }
            pause();
        }
    }
    return 0;
}
