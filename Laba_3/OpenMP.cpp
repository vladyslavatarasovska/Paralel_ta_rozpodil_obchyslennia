#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <limits>
#include <iomanip>
#include <random>
#include <omp.h>
#include <cmath>
#ifdef _WIN32
#include <windows.h>
#endif
using namespace std;
long long readNum(const string& prompt, long long lo, long long hi) {
    string s;
    while (true) {
        cout << prompt;
        if (!(cin >> s)) exit(0);
        try { size_t p; long long x = stoll(s, &p); if (p == s.size() && x >= lo && x <= hi) return x; } catch (...) {}
        cout << "Помилка: введіть ціле число від " << lo << " до " << hi << ".\n";
    }
}
inline double poly(double a, double b) {
    return 1.1 * a * a - 0.6 * a * b + 0.9 * b * b + 0.3 * a - 1.7 * b + 2.2;
}
double polySeq(const vector<double>& A, const vector<double>& B, vector<double>& C) {
    double sum = 0;
    for (size_t i = 0; i < A.size(); i++) { C[i] = poly(A[i], B[i]); sum += C[i]; }
    return sum;
}
double polyPar(const vector<double>& A, const vector<double>& B, vector<double>& C, int threads) {
    double sum = 0;
    long long n = A.size();
#pragma omp parallel for num_threads(threads) reduction(+:sum) schedule(static)
    for (long long i = 0; i < n; i++) { C[i] = poly(A[i], B[i]); sum += C[i]; }
    return sum;
}
void task1() {
    long long n = readNum("Розмір масивів N (10000..1000000): ", 10000, 1000000);
    int t1 = (int)readNum("Кількість потоків, варіант 1 (1..64): ", 1, 64);
    int t2 = (int)readNum("Кількість потоків, варіант 2 (1..64): ", 1, 64);
    const int REP = 100;                        // повторів для стабільного заміру
    vector<double> A(n), B(n), C(n), Cp(n);
    mt19937 gen(42); uniform_real_distribution<double> dist(-10.0, 10.0);
    for (long long i = 0; i < n; i++) { A[i] = dist(gen); B[i] = dist(gen); }
    double s = 0, t0 = omp_get_wtime();
    for (int r = 0; r < REP; r++) s = polySeq(A, B, C);
    double tSeq = (omp_get_wtime() - t0) / REP;
    double s1 = 0; t0 = omp_get_wtime();
    for (int r = 0; r < REP; r++) s1 = polyPar(A, B, Cp, t1);
    double tP1 = (omp_get_wtime() - t0) / REP;
    double diff1 = 0;
    for (long long i = 0; i < n; i++) diff1 = max(diff1, fabs(Cp[i] - C[i]));
    double s2 = 0; t0 = omp_get_wtime();
    for (int r = 0; r < REP; r++) s2 = polyPar(A, B, Cp, t2);
    double tP2 = (omp_get_wtime() - t0) / REP;
    double diff2 = 0;
    for (long long i = 0; i < n; i++) diff2 = max(diff2, fabs(Cp[i] - C[i]));
    cout << fixed << setprecision(3);
    cout << "\nN = " << n << ", середній час одного проходу (" << REP << " повторів)\n\n";
    cout << "Версія       Потоків   Час, мс   S = T1/Tp   E = S/p   Сума C\n";
    cout << "-----------------------------------------------------------------\n";
    cout << "Послідовна   " << setw(7) << 1 << setw(10) << tSeq * 1000 << setw(12) << 1.0 << setw(9) << "100%" << "   " << s << "\n";
    int th[2] = {t1, t2}; double tp[2] = {tP1, tP2}, sp[2] = {s1, s2};
    for (int v = 0; v < 2; v++) {
        double S = tSeq / tp[v], E = S / th[v] * 100;
        cout << "OpenMP       " << setw(7) << th[v] << setw(10) << tp[v] * 1000 << setw(12) << S
             << setw(8) << setprecision(1) << E << "%" << setprecision(3) << "   " << sp[v] << "\n";
    }
    bool same = (s1 - s) / s < 1e-9 && (s - s1) / s < 1e-9 && (s2 - s) / s < 1e-9 && (s - s2) / s < 1e-9;
    cout << "\nСуми C " << (same ? "однакові - паралельні версії рахують правильно" : "РІЗНІ - перевірте програму") << "\n";
    cout << fixed << setprecision(4);
    cout << "\nПеревірка: перші 5 елементів (послідовно і паралельно на " << t2 << " потоках)\n";
    cout << "  i        A[i]        B[i]   C[i] посл.   C[i] парал.\n";
    for (int i = 0; i < 5; i++)
        cout << setw(3) << i << setw(12) << A[i] << setw(12) << B[i] << setw(13) << C[i] << setw(14) << Cp[i] << "\n";
    double a = A[0], b = B[0];
    cout << "\nРучна перевірка C[0] = 1.1*A^2 - 0.6*A*B + 0.9*B^2 + 0.3*A - 1.7*B + 2.2\n";
    cout << "  = " << 1.1 * a * a << " + " << -0.6 * a * b << " + " << 0.9 * b * b << " + " << 0.3 * a
         << " + " << -1.7 * b << " + " << 2.2 << " = " << 1.1 * a * a - 0.6 * a * b + 0.9 * b * b + 0.3 * a - 1.7 * b + 2.2 << "\n";
    cout << "\nМаксимальна різниця C між послідовною і паралельною версіями по всіх " << n << " елементах:\n";
    cout << "  " << t1 << " потоки: " << diff1 << ",  " << t2 << " потоки: " << diff2
         << ((diff1 == 0 && diff2 == 0) ? "  -> результати однакові\n" : "  -> є розбіжності\n");
    cout.unsetf(ios::fixed);
}
const long long INF = numeric_limits<long long>::max() / 4;
const long long NEG_INF = -INF;
typedef vector<vector<long long>> Mat;
typedef vector<vector<int>> IMat;
bool parseCell(const string& s, long long& v) {
    if (s == "INF" || s == "inf" || s == "Inf" || s == "\xE2\x88\x9E") { v = INF; return true; }
    try { size_t p; long long x = stoll(s, &p); if (p != s.size() || x > 1000000000LL || x < -1000000000LL) return false; v = x; return true; }
    catch (...) { return false; }
}
bool readMatrix(istream& in, Mat& d) {
    string tok; int n;
    if (!(in >> tok)) return false;
    try { n = stoi(tok); } catch (...) { cout << "Помилка: n має бути цілим числом.\n"; return false; }
    if (n < 1 || n > 3000) { cout << "Помилка: n має бути від 1 до 3000.\n"; return false; }
    d.assign(n, vector<long long>(n));
    for (int i = 0; i < n; i++)
        for (int j = 0; j < n; j++) {
            if (!(in >> tok)) { cout << "Помилка: замало елементів у матриці.\n"; return false; }
            if (!parseCell(tok, d[i][j])) { cout << "Помилка: некоректне значення '" << tok << "'.\n"; return false; }
        }
    for (int i = 0; i < n; i++) d[i][i] = 0;
    return true;
}
void initNext(const Mat& d, IMat& nxt) {
    int n = d.size(); nxt.assign(n, vector<int>(n, -1));
    for (int i = 0; i < n; i++) for (int j = 0; j < n; j++) if (d[i][j] < INF) nxt[i][j] = j;
}
void markNegative(Mat& d, IMat& nxt) {
    int n = d.size();
    for (int k = 0; k < n; k++)
        if (d[k][k] < 0)
            for (int i = 0; i < n; i++) for (int j = 0; j < n; j++)
                if (d[i][k] < INF && d[k][j] < INF) { d[i][j] = NEG_INF; nxt[i][j] = -1; }
}
void floydSeq(Mat& d, IMat& nxt) {
    int n = d.size(); initNext(d, nxt);
    for (int k = 0; k < n; k++)
        for (int i = 0; i < n; i++) {
            if (d[i][k] >= INF) continue;
            for (int j = 0; j < n; j++)
                if (d[k][j] < INF && d[i][k] + d[k][j] < d[i][j]) { d[i][j] = d[i][k] + d[k][j]; nxt[i][j] = nxt[i][k]; }
        }
    markNegative(d, nxt);
}
void floydPar(Mat& d, IMat& nxt, int threads, vector<double>& busy) {
    int n = d.size(); initNext(d, nxt);
    vector<long long> rowk(n), colk(n);
    vector<int> nxtColk(n);
    busy.assign(threads, 0.0);
#pragma omp parallel num_threads(threads)
    {
        int tid = omp_get_thread_num();
        double my = 0;
        for (int k = 0; k < n; k++) {
#pragma omp single
            for (int t = 0; t < n; t++) { rowk[t] = d[k][t]; colk[t] = d[t][k]; nxtColk[t] = nxt[t][k]; }
            double t0 = omp_get_wtime();
#pragma omp for schedule(static) nowait
            for (int i = 0; i < n; i++) {
                if (colk[i] >= INF) continue;
                for (int j = 0; j < n; j++)
                    if (rowk[j] < INF && colk[i] + rowk[j] < d[i][j]) { d[i][j] = colk[i] + rowk[j]; nxt[i][j] = nxtColk[i]; }
            }
            my += omp_get_wtime() - t0;
#pragma omp barrier
        }
        busy[tid] = my;
    }
    markNegative(d, nxt);
}
string cell(long long v) { return v >= INF ? "INF" : (v <= NEG_INF ? "-INF" : to_string(v)); }
void printResult(const Mat& d, const IMat& nxt) {
    int n = d.size();
    if (n > 15) { cout << "Матриці не виводяться (n > 15).\n"; return; }
    cout << "Матриця мінімальних відстаней:\n     ";
    for (int j = 0; j < n; j++) cout << setw(6) << j + 1;
    cout << "\n";
    for (int i = 0; i < n; i++) { cout << setw(4) << i + 1 << " "; for (int j = 0; j < n; j++) cout << setw(6) << cell(d[i][j]); cout << "\n"; }
    cout << "Матриця шляхів (наступна вершина на шляху i -> j):\n     ";
    for (int j = 0; j < n; j++) cout << setw(4) << j + 1;
    cout << "\n";
    for (int i = 0; i < n; i++) { cout << setw(4) << i + 1 << " "; for (int j = 0; j < n; j++) cout << setw(4) << (nxt[i][j] < 0 ? string("-") : to_string(nxt[i][j] + 1)); cout << "\n"; }
}
void printPair(const Mat& d, const IMat& nxt, int u, int v) {
    cout << "Відстань " << u + 1 << " -> " << v + 1 << ": " << cell(d[u][v]) << "\nШлях: ";
    if (d[u][v] >= INF) cout << "шляху немає\n";
    else if (d[u][v] <= NEG_INF) cout << "проходить через від'ємний цикл\n";
    else { cout << u + 1; for (int c = u; c != v;) { c = nxt[c][v]; cout << " -> " << c + 1; } cout << "\n"; }
}
void task2(Mat& w) {
    cout << "\n1. Завантажити матрицю з файлу\n2. Згенерувати випадковий граф (для замірів часу)\n3. Всі пари\n4. Одна пара\n5. Порівняти час (послідовно / 2 варіанти потоків)\n0. Назад\n";
    int ch = (int)readNum("Ваш вибір: ", 0, 5);
    if (ch == 0) return;
    if (ch == 1) {
        string name; cout << "Ім'я файлу: "; cin >> name; ifstream f(name);
        if (!f) { cout << "Не вдалося відкрити файл.\n"; return; }
        if (readMatrix(f, w)) cout << "Завантажено граф, n = " << w.size() << "\n"; else w.clear();
        return;
    }
    if (ch == 2) {
        int n = (int)readNum("Кількість вершин (2..3000): ", 2, 3000);
        mt19937 g(7); uniform_int_distribution<int> wd(1, 100), pr(0, 99);
        w.assign(n, vector<long long>(n, INF));
        for (int i = 0; i < n; i++) for (int j = 0; j < n; j++) w[i][j] = (i == j) ? 0 : (pr(g) < 30 ? wd(g) : INF);
        int edges = 0;
        for (int i = 0; i < n; i++) for (int j = 0; j < n; j++) if (i != j && w[i][j] < INF) edges++;
        cout << "Згенеровано граф: " << n << " вершин, " << edges << " ребер (ймовірність ребра 30%, ваги 1..100)\n";
        if (n <= 15) {
            cout << "Матриця відстаней згенерованого графа:\n     ";
            for (int j = 0; j < n; j++) cout << setw(6) << j + 1;
            cout << "\n";
            for (int i = 0; i < n; i++) { cout << setw(4) << i + 1 << " "; for (int j = 0; j < n; j++) cout << setw(6) << cell(w[i][j]); cout << "\n"; }
        } else cout << "Матриця не виводиться (n > 15), але граф збережено для пунктів 3, 4, 5.\n";
        return;
    }
    if (w.empty()) { cout << "Спочатку задайте матрицю.\n"; return; }
    int threads = (ch == 5) ? 0 : (int)readNum("Кількість потоків (1..64): ", 1, 64);
    Mat d; IMat nxt; vector<double> busy;
    if (ch == 3 || ch == 4) {
        d = w; double t0 = omp_get_wtime(); floydPar(d, nxt, threads, busy); double tot = omp_get_wtime() - t0;
        if (ch == 3) printResult(d, nxt);
        else { int n = w.size(); int u = (int)readNum("Початкова вершина: ", 1, n) - 1, v = (int)readNum("Кінцева вершина: ", 1, n) - 1; printPair(d, nxt, u, v); }
        cout << fixed << setprecision(3);
        for (int t = 0; t < threads; t++) cout << "Потік " << t << ": " << busy[t] * 1000 << " мс\n";
        cout << "Загальний час: " << tot * 1000 << " мс\n"; cout.unsetf(ios::fixed);
        return;
    }
    int t1 = (int)readNum("Кількість потоків, варіант 1 (1..64): ", 1, 64);
    int t2 = (int)readNum("Кількість потоків, варіант 2 (1..64): ", 1, 64);
    Mat ds = w; IMat ns; double t0 = omp_get_wtime(); floydSeq(ds, ns); double tSeq = omp_get_wtime() - t0;
    int th[2] = {t1, t2}; double tot[2]; bool ok[2]; vector<double> bz[2];
    for (int v = 0; v < 2; v++) {
        d = w; t0 = omp_get_wtime(); floydPar(d, nxt, th[v], busy); tot[v] = omp_get_wtime() - t0;
        bz[v] = busy; ok[v] = (d == ds);
    }
    long long nn = w.size();
    cout << fixed << setprecision(3);
    cout << "\nn = " << nn << " вершин, перевірок n^3 = " << nn * nn * nn << "\n\n";
    cout << "Версія       Потоків     Час, мс   S = T1/Tp   E = S/p   Результат\n";
    cout << "--------------------------------------------------------------------\n";
    cout << "Послідовна   " << setw(7) << 1 << setw(12) << tSeq * 1000 << setw(12) << 1.0 << setw(9) << "100%" << "   еталон\n";
    for (int v = 0; v < 2; v++) {
        double S = tSeq / tot[v], E = S / th[v] * 100;
        cout << "OpenMP       " << setw(7) << th[v] << setw(12) << tot[v] * 1000 << setw(12) << S
             << setw(8) << setprecision(1) << E << "%" << setprecision(3)
             << (ok[v] ? "   збігається з послідовним" : "   ВІДРІЗНЯЄТЬСЯ") << "\n";
    }
    cout << "\nЧас обчислень кожного потоку, мс (без очікування на бар'єрах):\n";
    for (int v = 0; v < 2; v++) {
        cout << "  " << th[v] << " потоки:";
        for (int t = 0; t < th[v]; t++) cout << "  потік " << t << " = " << bz[v][t] * 1000 << (t + 1 < th[v] ? ";" : "");
        cout << "\n";
    }
    cout.unsetf(ios::fixed);
}

int main() {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8); SetConsoleCP(CP_UTF8);
#endif
    cout << "Доступно процесорів: " << omp_get_num_procs() << "\n";
    Mat w;
    while (true) {
        cout << "\n=== Лабораторна 3 (OpenMP) ===\n1. Завдання 1: сума поліномів\n2. Завдання 2: Флойд-Уоршелл\n0. Вихід\n";
        int ch = (int)readNum("Ваш вибір: ", 0, 2);
        if (ch == 0) break;
        if (ch == 1) task1(); else task2(w);
    }
}
