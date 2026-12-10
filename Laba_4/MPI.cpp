#include <mpi.h>
#include <iostream>
#include <vector>
#include <string>
#include <random>
#include <iomanip>
#include <cmath>
#include <cstdlib>
#include <algorithm>
#ifdef _WIN32
#include <windows.h>
#endif
using namespace std;
inline double poly(double a, double b) {
    return 1.25 * a * a - 0.55 * a * b + 0.95 * b * b + 0.4 * a - 1.5 * b + 2.5;
}
bool parseN(const string& s, long long& n) {
    try { size_t p; n = stoll(s, &p); return p == s.size() && n >= 10000 && n <= 1000000; }
    catch (...) { return false; }
}
int main(int argc, char** argv) {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
#endif
    MPI_Init(&argc, &argv);
    int rank, size;
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &size);
    long long n = 0;
    if (rank == 0) {
        string s = argc > 1 ? argv[1] : "";
        while (!parseN(s, n)) {
            if (!s.empty()) cout << "Помилка: N має бути цілим числом від 10000 до 1000000.\n";
            cout << "Розмір масивів N (10000..1000000): " << flush;
            if (!(cin >> s)) { n = -1; break; }
        }
    }
    MPI_Bcast(&n, 1, MPI_LONG_LONG, 0, MPI_COMM_WORLD);
    if (n < 0) {MPI_Finalize(); return 1;}
    const int REP = 100;
    vector<double> A, B, C, Cs;
    double tSeq = 0, sumSeq = 0;
    if (rank == 0) {
        A.resize(n); B.resize(n); C.resize(n);
        mt19937 gen(42); uniform_real_distribution<double> d(-10.0, 10.0);
        for (long long i = 0; i < n; i++) {A[i] = d(gen); B[i] = d(gen);}
        double t0 = MPI_Wtime();
        for (int r = 0; r < REP; r++) {
            sumSeq = 0;
            for (long long i = 0; i < n; i++) { C[i] = poly(A[i], B[i]); sumSeq += C[i]; }
        }
        tSeq = (MPI_Wtime() - t0) / REP;
        Cs = C;
    }
    vector<int> counts(size), displs(size);
    for (int p = 0; p < size; p++) {
        counts[p] = (int)(n / size + (p < n % size ? 1 : 0));
        displs[p] = p == 0 ? 0 : displs[p - 1] + counts[p - 1];
    }
    int local = counts[rank];
    vector<double> a(local), b(local), c(local);
    MPI_Barrier(MPI_COMM_WORLD);
    double t0 = MPI_Wtime(), tComp = 0, sumPar = 0;
    for (int r = 0; r < REP; r++) {
        MPI_Scatterv(rank == 0 ? A.data() : nullptr, counts.data(), displs.data(), MPI_DOUBLE, a.data(), local, MPI_DOUBLE, 0, MPI_COMM_WORLD);
        MPI_Scatterv(rank == 0 ? B.data() : nullptr, counts.data(), displs.data(), MPI_DOUBLE, b.data(), local, MPI_DOUBLE, 0, MPI_COMM_WORLD);
        double tc = MPI_Wtime(), ls = 0;
        for (int i = 0; i < local; i++) { c[i] = poly(a[i], b[i]); ls += c[i]; }
        tComp += MPI_Wtime() - tc;
        MPI_Gatherv(c.data(), local, MPI_DOUBLE, rank == 0 ? C.data() : nullptr, counts.data(), displs.data(), MPI_DOUBLE, 0, MPI_COMM_WORLD);
        MPI_Reduce(&ls, &sumPar, 1, MPI_DOUBLE, MPI_SUM, 0, MPI_COMM_WORLD);
    }
    double tPar = (MPI_Wtime() - t0) / REP;
    tComp /= REP;
    vector<double> comp(size);
    MPI_Gather(&tComp, 1, MPI_DOUBLE, comp.data(), 1, MPI_DOUBLE, 0, MPI_COMM_WORLD);
    if (rank == 0) {
        cout << fixed << setprecision(4);
        cout << "N = " << n << ", процесів: " << size << ", середній час одного проходу (" << REP << " повторів)\n";
        cout << "Послідовно:            " << tSeq * 1000 << " мс, сума C = " << setprecision(3) << sumSeq << setprecision(4) << "\n";
        for (int p = 0; p < size; p++)
            cout << "  процес " << p << ": обчислення " << counts[p] << " елементів, " << comp[p] * 1000 << " мс\n";
        cout << "MPI (з пересиланням):  " << tPar * 1000 << " мс, сума C = " << setprecision(3) << sumPar << setprecision(4) << "\n";
        cout << "Прискорення: " << setprecision(2) << tSeq / tPar << "\n";
        double diff = 0;
        for (long long i = 0; i < n; i++) diff = max(diff, fabs(C[i] - Cs[i]));
        cout << setprecision(4) << "\nПеревірка: перші 5 елементів (послідовно і з MPI)\n";
        cout << "  i        A[i]        B[i]   C[i] посл.     C[i] MPI\n";
        for (int i = 0; i < 5; i++)
            cout << setw(3) << i << setw(12) << A[i] << setw(12) << B[i] << setw(13) << Cs[i] << setw(13) << C[i] << "\n";
        double a = A[0], b = B[0];
        cout << "\nРучна перевірка C[0] = 1.25*A^2 - 0.55*A*B + 0.95*B^2 + 0.4*A - 1.5*B + 2.5\n";
        cout << "  = " << 1.25 * a * a << " + " << -0.55 * a * b << " + " << 0.95 * b * b << " + " << 0.4 * a
             << " + " << -1.5 * b << " + " << 2.5 << " = " << poly(a, b) << "\n";
        cout << "\nМаксимальна різниця C між послідовною і MPI-версією по всіх " << n << " елементах: " << diff
             << (diff == 0 ? "  -> результати однакові\n" : "  -> є розбіжності\n");
#ifdef _WIN32
        system("pause");
#endif
    }
    MPI_Finalize();
    return 0;
}

