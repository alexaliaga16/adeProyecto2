// benchmark.cpp — standalone, sin Qt
// Compila: clang++ -std=c++17 -O2 -I src benchmark.cpp src/MovieParser.cpp -o benchmark
#include <iostream>
#include <iomanip>
#include <chrono>
#include <vector>
#include <numeric>
#include <algorithm>
#include "src/MiniDB.h"
#include "src/MovieParser.h"

using namespace std;
using namespace std::chrono;

// ── helpers ────────────────────────────────────────────
static long long now_us() {
    return duration_cast<microseconds>(high_resolution_clock::now().time_since_epoch()).count();
}

// Mide la mediana de 'reps' ejecuciones de f() en µs
template<typename F>
long long bench(F f, int reps = 7) {
    vector<long long> times(reps);
    for (int i = 0; i < reps; i++) {
        auto t1 = high_resolution_clock::now();
        f();
        auto t2 = high_resolution_clock::now();
        times[i] = duration_cast<microseconds>(t2 - t1).count();
    }
    sort(times.begin(), times.end());
    return times[reps / 2]; // mediana
}

// ── tabla de resultados ────────────────────────────────
struct Row {
    string operacion;
    int    n;
    long long rbt_us;
    long long lin_us;
    int    resultados;
};

void printTable(const vector<Row>& rows) {
    printf("\n%-28s %6s %10s %12s %10s %9s\n",
           "Operación", "n", "RBT (µs)", "Lineal (µs)", "k", "Speedup");
    printf("%s\n", string(78, '-').c_str());
    for (auto& r : rows) {
        double sp = r.lin_us > 0 ? (double)r.lin_us / max(r.rbt_us, 1LL) : 0.0;
        printf("%-28s %6d %10lld %12lld %10d %9.2fx\n",
               r.operacion.c_str(), r.n, r.rbt_us, r.lin_us, r.resultados, sp);
    }
    printf("\n");
}

int main(int argc, char* argv[]) {
    const string ITEM  = (argc > 1) ? argv[1] : "/Users/cardenas/Downloads/ml-100k/u.item";
    const string DATA  = (argc > 2) ? argv[2] : "/Users/cardenas/Downloads/ml-100k/u.data";

    // ── 1. Carga ──────────────────────────────────────────
    printf("=== BENCHMARK: Mini DB con RBT Aumentado ===\n");
    printf("Dataset: %s\n\n", ITEM.c_str());

    printf("[1/5] Cargando dataset...\n");
    auto t_parse_start = high_resolution_clock::now();
    vector<Record> records = MovieParser::parse(ITEM, DATA);
    auto t_parse_end   = high_resolution_clock::now();
    long long parse_us = duration_cast<microseconds>(t_parse_end - t_parse_start).count();

    MiniDB db;
    auto t_ins_start = high_resolution_clock::now();
    for (const auto& r : records) db.insertRecord(r);
    auto t_ins_end   = high_resolution_clock::now();
    long long ins_us = duration_cast<microseconds>(t_ins_end - t_ins_start).count();

    int N = db.size();
    printf("  Películas cargadas : %d\n", N);
    printf("  Parse u.item+u.data: %lld µs  (%.2f ms)\n", parse_us, parse_us / 1000.0);
    printf("  Inserción en MiniDB: %lld µs  (%.2f ms)\n", ins_us,   ins_us   / 1000.0);
    printf("  Inserción por reg  : %.2f µs/registro\n\n", (double)ins_us / N);

    // ── 2. Búsqueda por ID (HashTable) ───────────────────
    printf("[2/5] Búsqueda por ID (HashTable O(1))...\n");
    // Tomamos 5 IDs distribuidos
    vector<int> ids = {1, 300, 600, 900, 1200};
    vector<long long> id_times;
    for (int id : ids) {
        long long t = bench([&]{ db.findById(id); });
        id_times.push_back(t);
        printf("  findById(%4d): %lld µs\n", id, t);
    }
    long long id_avg = (long long)std::accumulate(id_times.begin(), id_times.end(), 0LL) / (long long)id_times.size();
    printf("  Promedio: %lld µs\n\n", id_avg);

    // ── 3. Consultas de rango RBT vs Lineal ──────────────
    printf("[3/5] Consultas de rango — RBT vs Escaneo Lineal...\n");

    struct RangeCase { double l, r; const char* label; };
    vector<RangeCase> cases = {
        {4.5, 5.0, "Pequeño  [4.5, 5.0]"},
        {3.5, 4.5, "Mediano  [3.5, 4.5]"},
        {2.0, 4.0, "Grande   [2.0, 4.0]"},
        {0.5, 5.0, "Total    [0.5, 5.0]"},
    };

    vector<Row> rangeRows;
    for (auto& c : cases) {
        int k   = db.countBetween(c.l, c.r);
        long long rbt = bench([&]{ db.findBetween(c.l, c.r); });
        long long lin = bench([&]{ db.linearScan(c.l, c.r); });
        printf("  %-22s  k=%-4d  RBT=%5lld µs  Lineal=%5lld µs  speedup=%.2fx\n",
               c.label, k, rbt, lin, lin > 0 ? (double)lin / max(rbt, 1LL) : 0.0);
        rangeRows.push_back({string(c.label), N, rbt, lin, k});
    }
    printf("\n");

    // ── 4. Operaciones estadísticas ───────────────────────
    printf("[4/5] Operaciones estadísticas (O(log n))...\n");

    long long t_med   = bench([&]{ db.median(); });
    long long t_p25   = bench([&]{ db.percentile(25); });
    long long t_p75   = bench([&]{ db.percentile(75); });
    long long t_p90   = bench([&]{ db.percentile(90); });
    long long t_rank  = bench([&]{ db.rank(3.5); });
    long long t_topK  = bench([&]{ db.topK(10); });
    long long t_topK2 = bench([&]{ db.topK(50); });

    double median_val = db.median();
    printf("  median()        : %.3f  — %lld µs\n", median_val, t_med);
    printf("  percentile(25)  : %.3f  — %lld µs\n", db.percentile(25), t_p25);
    printf("  percentile(75)  : %.3f  — %lld µs\n", db.percentile(75), t_p75);
    printf("  percentile(90)  : %.3f  — %lld µs\n", db.percentile(90), t_p90);
    printf("  rank(3.5)       : %d    — %lld µs\n",  db.rank(3.5), t_rank);
    printf("  topK(10)        : %lld µs\n", t_topK);
    printf("  topK(50)        : %lld µs\n\n", t_topK2);

    // Comparar rank/median vs escaneo lineal equivalente
    // rank lineal = contar cuántos tienen rating < 3.5 — usamos linearScan(0,3.499)
    long long t_rank_lin = bench([&]{ db.linearScan(0.0, 3.499); });
    printf("  rank(3.5) lineal equivalente: %lld µs  (speedup %.2fx)\n\n",
           t_rank_lin, t_rank_lin > 0 ? (double)t_rank_lin / max(t_rank, 1LL) : 0.0);

    // ── 5. Tabla resumen ──────────────────────────────────
    printf("[5/5] Tabla resumen comparativa:\n");

    vector<Row> summary;
    summary.push_back({"insert (por registro)",  N, (long long)((double)ins_us/N), 0, 1});
    summary.push_back({"findById",               N, id_avg,                        0, 1});
    for (auto& r : rangeRows) summary.push_back(r);
    summary.push_back({"median()",               N, t_med,   0,    1});
    summary.push_back({"percentile(90)",         N, t_p90,   0,    1});
    summary.push_back({"rank(3.5)",              N, t_rank,  t_rank_lin, db.rank(3.5)});
    summary.push_back({"topK(10)",               N, t_topK,  0,    10});
    summary.push_back({"topK(50)",               N, t_topK2, 0,    50});

    printTable(summary);

    // ── Info adicional del árbol ──────────────────────────
    printf("Datos del árbol RBT:\n");
    printf("  n (nodos únicos de rating): calculado a partir de claves únicas\n");
    printf("  subTreeSize raíz           : %d (= total registros)\n",
           db.getIndex()->getRoot()->subTreeSize);
    printf("  Altura teórica máx.        : 2 * log2(%d) ≈ %.1f niveles\n",
           N, 2.0 * log2(N));

    return 0;
}
