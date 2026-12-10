#include <iostream>
#include <fstream>
#include <sstream>
#include <iomanip>
#include <string>
#include <vector>
#ifdef _WIN32
#include <windows.h>
#endif
using namespace std;

typedef vector<vector<long long>> Matrix;
typedef vector<vector<int>> NextMatrix;

const long long INF = 1000000000000LL;

bool parseValue(const string& text, long long& value) {
    if (text == "INF" || text == "inf" || text == "\xE2\x88\x9E") {
        value = INF;
        return true;
    }
    try {
        size_t used;
        value = stoll(text, &used);
        return used == text.size() && value >= -1000000000 && value <= 1000000000;
    } catch (...) {
        return false;
    }
}

bool parseRow(const string& line, vector<long long>& row) {
    row.clear();
    istringstream stream(line);
    string word;
    long long value;
    while (stream >> word) {
        if (!parseValue(word, value)) return false;
        row.push_back(value);
    }
    return true;
}

int readNumber(const string& prompt, int low, int high) {
    while (true) {
        cout << prompt;
        string line;
        if (!getline(cin, line)) exit(0);
        try {
            size_t used;
            int number = stoi(line, &used);
            if (used == line.size() && number >= low && number <= high) return number;
        } catch (...) {}
        cout << "Введіть ціле число від " << low << " до " << high << "\n";
    }
}

bool readFromFile(const string& fileName, Matrix& w) {
    ifstream file(fileName);
    if (!file) {
        cout << "Не вдалося відкрити файл\n";
        return false;
    }
    w.clear();
    string line;
    vector<long long> row;
    while (getline(file, line)) {
        if (!parseRow(line, row)) {
            cout << "Некоректне значення у рядку: " << line << "\n";
            return false;
        }
        if (!row.empty()) w.push_back(row);
    }
    if (w.size() > 1 && w[0].size() == 1 && w[0][0] == (long long)w.size() - 1)
        w.erase(w.begin());
    if (w.empty() || w.size() > 100) {
        cout << "Кількість вершин має бути від 1 до 100\n";
        return false;
    }
    for (int i = 0; i < (int)w.size(); i++) {
        if (w[i].size() != w.size()) {
            cout << "Матриця не квадратна (рядок " << i + 1 << ")\n";
            return false;
        }
    }
    return true;
}

void readFromKeyboard(Matrix& w) {
    int n = readNumber("Кількість вершин n (1..100): ", 1, 100);
    w.assign(n, vector<long long>());
    cout << "Вводьте матрицю по рядках через пробіл (INF - немає ребра):\n";
    for (int i = 0; i < n; i++) {
        cout << "Рядок " << i + 1 << ": ";
        string line;
        if (!getline(cin, line)) exit(0);
        if (!parseRow(line, w[i]) || (int)w[i].size() != n) {
            cout << "Кількість значень у рядку має бути " << n << ", повторіть\n";
            i--;
        }
    }
}

void fixDiagonal(Matrix& w) {
    for (int i = 0; i < (int)w.size(); i++) {
        if (w[i][i] != 0) {
            cout << "Увага: елемент [" << i + 1 << "][" << i + 1 << "] замінено на 0\n";
            w[i][i] = 0;
        }
    }
}

void floydWarshall(Matrix& dist, NextMatrix& next) {
    int n = dist.size();
    next.assign(n, vector<int>(n, -1));
    for (int i = 0; i < n; i++)
        for (int j = 0; j < n; j++)
            if (dist[i][j] < INF) next[i][j] = j;

    for (int k = 0; k < n; k++)
        for (int i = 0; i < n; i++)
            for (int j = 0; j < n; j++)
                if (dist[i][k] < INF && dist[k][j] < INF && dist[i][k] + dist[k][j] < dist[i][j]) {
                    dist[i][j] = dist[i][k] + dist[k][j];
                    next[i][j] = next[i][k];
                }

    for (int k = 0; k < n; k++)
        if (dist[k][k] < 0)
            for (int i = 0; i < n; i++)
                for (int j = 0; j < n; j++)
                    if (dist[i][k] < INF && dist[k][j] < INF) {
                        dist[i][j] = -INF;
                        next[i][j] = -1;
                    }
}

string valueToText(long long value) {
    if (value >= INF) return "INF";
    if (value <= -INF) return "-INF";
    return to_string(value);
}

void printDistances(const Matrix& dist, const string& title) {
    int n = dist.size();
    cout << title << "\n    ";
    for (int j = 0; j < n; j++) cout << setw(6) << j + 1;
    cout << "\n";
    for (int i = 0; i < n; i++) {
        cout << setw(4) << i + 1;
        for (int j = 0; j < n; j++) cout << setw(6) << valueToText(dist[i][j]);
        cout << "\n";
    }
}

void printNext(const NextMatrix& next) {
    int n = next.size();
    cout << "Матриця шляхів:\n    ";
    for (int j = 0; j < n; j++) cout << setw(6) << j + 1;
    cout << "\n";
    for (int i = 0; i < n; i++) {
        cout << setw(4) << i + 1;
        for (int j = 0; j < n; j++) {
            if (next[i][j] < 0) cout << setw(6) << "-";
            else cout << setw(6) << next[i][j] + 1;
        }
        cout << "\n";
    }
}

string buildPath(const Matrix& dist, const NextMatrix& next, int from, int to) {
    if (dist[from][to] >= INF) return "шляху немає";
    if (dist[from][to] <= -INF) return "через від'ємний цикл";
    string path = to_string(from + 1);
    while (from != to) {
        from = next[from][to];
        path += " -> " + to_string(from + 1);
    }
    return path;
}

int main() {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif
    Matrix weights;

    while (true) {
        cout << "\n1. Матриця з файлу\n"
             << "2. Матриця з клавіатури\n"
             << "3. Найкоротші шляхи для всіх пар\n"
             << "4. Найкоротший шлях між двома вершинами\n"
             << "0. Вихід\n";
        int choice = readNumber("Ваш вибір: ", 0, 4);

        if (choice == 0) break;

        if (choice == 1) {
            cout << "Ім'я файлу: ";
            string fileName;
            getline(cin, fileName);
            if (readFromFile(fileName, weights)) {
                fixDiagonal(weights);
                printDistances(weights, "Матриця відстаней:");
            } else {
                weights.clear();
            }
        } else if (choice == 2) {
            readFromKeyboard(weights);
            fixDiagonal(weights);
        } else if (weights.empty()) {
            cout << "Спочатку задайте матрицю\n";
        } else {
            Matrix dist = weights;
            NextMatrix next;
            floydWarshall(dist, next);

            for (int i = 0; i < (int)dist.size(); i++) {
                if (dist[i][i] < 0) {
                    cout << "Граф містить від'ємний цикл\n";
                    break;
                }
            }

            if (choice == 3) {
                printDistances(dist, "Матриця мінімальних відстаней:");
                printNext(next);
            } else {
                int n = weights.size();
                int from = readNumber("Початкова вершина: ", 1, n) - 1;
                int to = readNumber("Кінцева вершина: ", 1, n) - 1;
                cout << "Відстань: " << valueToText(dist[from][to]) << "\n";
                cout << "Шлях: " << buildPath(dist, next, from, to) << "\n";
            }
        }
    }
    return 0;
}
