#include <algorithm>
#include <chrono>
#include <cstdint>
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <limits>
#include <queue>
#include <random>
#include <sstream>
#include <string>
#include <vector>

#ifdef _WIN32
#define NOMINMAX
#include <windows.h>
#endif

using namespace std;

using Matrix  = vector<vector<int>>;
using AdjList = vector<vector<int>>;

static mt19937 rng;
static unsigned long long g_seed = 0;

static void setSeed(unsigned long long s) {
    g_seed = s;
    rng.seed(static_cast<uint32_t>(s));
}

static bool chance(double p) {                 // true с вероятностью p
    return (rng() % 1000000u) < static_cast<unsigned>(p * 1000000.0);
}

static int randInt(int lo, int hi) {           // целое из [lo, hi]
    return lo + static_cast<int>(rng() % static_cast<unsigned>(hi - lo + 1));
}

static bool readLine(string& s) {
    if (!getline(cin, s)) return false;
    return true;
}

static int readInt(const string& prompt, int lo, int hi, int def = numeric_limits<int>::min()) {
    while (true) {
        cout << prompt;
        string line;
        if (!readLine(line)) exit(0);                      // конец ввода
        stringstream ss(line);
        int x;
        if (line.find_first_not_of(" \t\r") == string::npos && def != numeric_limits<int>::min())
            return def;
        if ((ss >> x) && (ss >> ws).eof() && x >= lo && x <= hi) return x;
        cout << "  Ошибка: введите целое число от " << lo << " до " << hi << ".\n";
    }
}

static double readDouble(const string& prompt, double lo, double hi, double def) {
    while (true) {
        cout << prompt;
        string line;
        if (!readLine(line)) exit(0);
        if (line.find_first_not_of(" \t\r") == string::npos) return def;
        for (char& c : line) if (c == ',') c = '.';
        stringstream ss(line);
        double x;
        if ((ss >> x) && (ss >> ws).eof() && x >= lo && x <= hi) return x;
        cout << "  Ошибка: введите число от " << lo << " до " << hi << ".\n";
    }
}

static Matrix generateGraph(int n, double p) {
    Matrix G(n, vector<int>(n, 0));
    int edges = 0;
    for (int i = 0; i < n; ++i)
        for (int j = i + 1; j < n; ++j)
            if (chance(p)) { G[i][j] = G[j][i] = 1; ++edges; }
    if (edges == 0 && n >= 2) {                            // хотя бы одно ребро
        int i = randInt(0, n - 1), j;
        do { j = randInt(0, n - 1); } while (j == i);
        G[i][j] = G[j][i] = 1;
    }
    return G;
}

static AdjList toAdjList(const Matrix& G) {
    int n = static_cast<int>(G.size());
    AdjList adj(n);
    for (int i = 0; i < n; ++i)
        for (int j = 0; j < n; ++j)
            if (G[i][j] == 1) adj[i].push_back(j);
    return adj;
}

static int countEdges(const Matrix& G) {
    int n = static_cast<int>(G.size()), m = 0;
    for (int i = 0; i < n; ++i)
        for (int j = i + 1; j < n; ++j) m += G[i][j];
    return m;
}

static void printMatrix(const Matrix& G) {
    int n = static_cast<int>(G.size());
    cout << "Матрица смежности (" << n << " x " << n << "):\n    ";
    for (int j = 0; j < n; ++j) cout << setw(3) << j;
    cout << "\n";
    for (int i = 0; i < n; ++i) {
        cout << setw(3) << i << " ";
        for (int j = 0; j < n; ++j) cout << setw(3) << G[i][j];
        cout << "\n";
    }
}

static void printAdjList(const AdjList& adj) {
    cout << "Списки смежности:\n";
    for (size_t i = 0; i < adj.size(); ++i) {
        cout << setw(3) << i << ": ";
        if (adj[i].empty()) cout << "-";
        for (size_t k = 0; k < adj[i].size(); ++k) cout << adj[i][k] << (k + 1 < adj[i].size() ? ", " : "");
        cout << "\n";
    }
}

static string padRight(const string& s, size_t width) {   // выравнивание с учётом UTF-8
    size_t len = 0;
    for (unsigned char c : s) if ((c & 0xC0) != 0x80) ++len;
    return s + string(len < width ? width - len : 0, ' ');
}

static string padLeft(const string& s, size_t width) {    // выравнивание по правому краю (UTF-8)
    size_t len = 0;
    for (unsigned char c : s) if ((c & 0xC0) != 0x80) ++len;
    return string(len < width ? width - len : 0, ' ') + s;
}

static string vecToStr(const vector<int>& v) {            // {1, 2, 3}
    string s = "{";
    for (size_t i = 0; i < v.size(); ++i) s += (i ? ", " : "") + to_string(v[i]);
    return s + "}";
}

static string queueToStr(queue<int> q) {                  // копия очереди для вывода
    vector<int> v;
    while (!q.empty()) { v.push_back(q.front()); q.pop(); }
    return vecToStr(v);
}


static void printDist(const vector<int>& dist, int s, const vector<int>* order = nullptr) {
    int n = static_cast<int>(dist.size());
    if (order) cout << "Порядок обхода: " << [&] { string t; for (size_t i = 0; i < order->size(); ++i) t += (i ? " " : "") + to_string((*order)[i]); return t; }() << "\n";
    cout << "Вершина:    ";
    for (int i = 0; i < n; ++i) cout << setw(3) << i;
    cout << "\nDIST:       ";
    for (int i = 0; i < n; ++i) cout << setw(3) << dist[i];
    cout << "\n";
    int maxd = *max_element(dist.begin(), dist.end());
    for (int d = 0; d <= maxd; ++d) {
        cout << "Расстояние " << d << ": ";
        bool any = false;
        for (int i = 0; i < n; ++i)
            if (dist[i] == d) { cout << i << ' '; any = true; }
        if (!any) cout << "-";
        cout << "\n";
    }
    vector<int> unreach;
    for (int i = 0; i < n; ++i) if (dist[i] == -1) unreach.push_back(i);
    if (!unreach.empty()) {
        cout << "Недостижимы из вершины " << s << " (DIST = -1): ";
        for (int v : unreach) cout << v << ' ';
        cout << "\n";
    }
}


static vector<int> bfsDistMatrix(const Matrix& G, int s, bool verbose,
                                 vector<int>* orderOut = nullptr) {
    int n = static_cast<int>(G.size());
    vector<int> DIST(n, -1);                               // п. 1.1
    queue<int> Q;                                          // п. 2.1
    Q.push(s);                                             // п. 2.2
    DIST[s] = 0;                                           // п. 2.3
    if (verbose) cout << "Поиск расстояний от вершины " << s << ": Q = {" << s << "}\n";
    int iter = 0;
    while (!Q.empty()) {                                   // п. 2.4
        int v = Q.front();                                 // п. 2.5
        Q.pop();                                           // п. 2.6
        if (orderOut) orderOut->push_back(v);              // п. 2.7
        vector<int> added;
        for (int i = 0; i < n; ++i)                        // п. 2.8
            if (G[v][i] == 1 && DIST[i] == -1) {           // п. 2.9
                Q.push(i);                                 // п. 2.11
                DIST[i] = DIST[v] + 1;                     // п. 2.12
                added.push_back(i);
            }
        if (verbose) {
            cout << "  Итерация " << ++iter << ": текущая вершина " << v
                 << " (DIST = " << DIST[v] << "), добавлены ";
            if (added.empty()) cout << "-";
            for (size_t k = 0; k < added.size(); ++k)
                cout << added[k] << "(" << DIST[added[k]] << ")" << (k + 1 < added.size() ? ", " : "");
            cout << ", Q = " << queueToStr(Q) << "\n";
        }
    }
    return DIST;
}

static vector<int> bfsDistList(const AdjList& adj, int s, bool verbose,
                               vector<int>* orderOut = nullptr) {
    int n = static_cast<int>(adj.size());
    vector<int> DIST(n, -1);
    queue<int> Q;
    Q.push(s);
    DIST[s] = 0;
    if (verbose) cout << "Поиск расстояний от вершины " << s << ": Q = {" << s << "}\n";
    int iter = 0;
    while (!Q.empty()) {
        int v = Q.front();
        Q.pop();
        if (orderOut) orderOut->push_back(v);
        vector<int> added;
        for (int i : adj[v])                             
            if (DIST[i] == -1) {
                Q.push(i);
                DIST[i] = DIST[v] + 1;
                added.push_back(i);
            }
        if (verbose) {
            cout << "  Итерация " << ++iter << ": текущая вершина " << v
                 << " (DIST = " << DIST[v] << "), добавлены ";
            if (added.empty()) cout << "-";
            for (size_t k = 0; k < added.size(); ++k)
                cout << added[k] << "(" << DIST[added[k]] << ")" << (k + 1 < added.size() ? ", " : "");
            cout << ", Q = " << queueToStr(Q) << "\n";
        }
    }
    return DIST;
}

struct DfsStats { long long visits = 0; };

static void dfsMatrixRec(const Matrix& G, int v, vector<int>& DIST, bool refine,
                         bool verbose, int depth, DfsStats& st) {
    ++st.visits;
    int n = static_cast<int>(G.size());
    for (int i = 0; i < n; ++i) {
        if (G[v][i] != 1) continue;
        bool first = (DIST[i] == -1);
        if (first || (refine && DIST[v] + 1 < DIST[i])) {
            int old = DIST[i];
            DIST[i] = DIST[v] + 1;
            if (verbose) {
                cout << string(2 * depth + 2, ' ') << v << " -> " << i
                     << ": DIST[" << i << "] = DIST[" << v << "] + 1 = " << DIST[i];
                if (!first) cout << "  (уточнение, было " << old << ")";
                cout << "\n";
            }
            dfsMatrixRec(G, i, DIST, refine, verbose, depth + 1, st);
        }
    }
}

static vector<int> dfsDistMatrix(const Matrix& G, int s, bool refine, bool verbose,
                                 DfsStats* stOut = nullptr) {
    vector<int> DIST(G.size(), -1);
    DIST[s] = 0;
    DfsStats st;
    if (verbose) cout << "Поиск расстояний от вершины " << s << " (DFS), DIST[" << s << "] = 0\n";
    dfsMatrixRec(G, s, DIST, refine, verbose, 0, st);
    if (stOut) *stOut = st;
    return DIST;
}

static void dfsListRec(const AdjList& adj, int v, vector<int>& DIST, bool refine,
                       bool verbose, int depth, DfsStats& st) {
    ++st.visits;
    for (int i : adj[v]) {
        bool first = (DIST[i] == -1);
        if (first || (refine && DIST[v] + 1 < DIST[i])) {
            int old = DIST[i];
            DIST[i] = DIST[v] + 1;
            if (verbose) {
                cout << string(2 * depth + 2, ' ') << v << " -> " << i
                     << ": DIST[" << i << "] = DIST[" << v << "] + 1 = " << DIST[i];
                if (!first) cout << "  (уточнение, было " << old << ")";
                cout << "\n";
            }
            dfsListRec(adj, i, DIST, refine, verbose, depth + 1, st);
        }
    }
}

static vector<int> dfsDistList(const AdjList& adj, int s, bool refine, bool verbose,
                               DfsStats* stOut = nullptr) {
    vector<int> DIST(adj.size(), -1);
    DIST[s] = 0;
    DfsStats st;
    if (verbose) cout << "Поиск расстояний от вершины " << s << " (DFS), DIST[" << s << "] = 0\n";
    dfsListRec(adj, s, DIST, refine, verbose, 0, st);
    if (stOut) *stOut = st;
    return DIST;
}

struct Graph {
    Matrix  G;
    AdjList adj;
    bool    ready = false;
    void set(const Matrix& m) { G = m; adj = toAdjList(G); ready = true; }
    int  n() const { return static_cast<int>(G.size()); }
};

static bool needGraph(const Graph& g) {
    if (!g.ready) { cout << "Сначала создайте граф (пункт 1, 2 или 10).\n"; return false; }
    return true;
}

static int askStart(const Graph& g) {
    bool hasLinked = false;
    for (int i = 0; i < g.n(); ++i)
        if (!g.adj[i].empty()) { hasLinked = true; break; }
    if (!hasLinked) {
        cout << "  В графе нет ни одной вершины со связями (все изолированы).\n"
                "  Обход невозможен — постройте другой граф (пункт 1, 2 или 10).\n";
        return -1;
    }
    while (true) {
        int s = readInt("Начальная вершина (0.." + to_string(g.n() - 1) + ", Enter = 0): ",
                        0, g.n() - 1, 0);
        if (g.adj[s].empty()) {
            cout << "  Вершина " << s << " изолирована (нет смежных вершин).\n"
                    "  Обход из неё невозможен — введите другую вершину.\n";
            continue;
        }
        return s;
    }
}

static void menuGenerate(Graph& g) {
    int n = readInt("Число вершин n (2..20, Enter = 8): ", 2, 20, 8);
    double p = readDouble("Вероятность ребра (0..1, Enter = 0.3): ", 0.0, 1.0, 0.3);
    g.set(generateGraph(n, p));
    cout << "Сгенерирован граф: " << n << " вершин, " << countEdges(g.G) << " рёбер (seed = " << g_seed << ").\n\n";
    printMatrix(g.G);
}

static void menuManual(Graph& g) {
    int n = readInt("Число вершин n (2..20): ", 2, 20);
    Matrix M(n, vector<int>(n, 0));
    cout << "Введите матрицу смежности по строкам (элементы 0 или 1):\n";
    for (int i = 0; i < n; ++i) {
        while (true) {
            cout << "  строка " << i << ": ";
            string line;
            if (!readLine(line)) exit(0);
            stringstream ss(line);
            vector<int> row;
            int x;
            while (ss >> x) row.push_back(x);
            bool ok = static_cast<int>(row.size()) == n && ss.eof();
            for (int v : row) if (v != 0 && v != 1) ok = false;
            if (ok) { M[i] = row; break; }
            cout << "  Ошибка: нужно ровно " << n << " чисел, каждое 0 или 1.\n";
        }
    }
    for (int i = 0; i < n; ++i) {
        if (M[i][i] != 0) { cout << "Ошибка: на диагонали должны стоять нули (петли не допускаются). Граф не сохранён.\n"; return; }
        for (int j = i + 1; j < n; ++j)
            if (M[i][j] != M[j][i]) { cout << "Ошибка: матрица несимметрична (элементы [" << i << "][" << j << "] и [" << j << "][" << i << "]). Граф не сохранён.\n"; return; }
    }
    g.set(M);
    cout << "Граф сохранён: " << n << " вершин, " << countEdges(M) << " рёбер.\n";
}

static void menuExample(Graph& g) {                        // граф из рисунка 1 методических указаний
    Matrix M = {{0,1,1,0,0,1},
                {1,0,0,1,0,0},
                {1,0,0,0,1,0},
                {0,1,0,0,0,0},
                {0,0,1,0,0,0},
                {1,0,0,0,0,0}};
    g.set(M);
    cout << "Загружен граф из методических указаний (рисунок 1). Вершины нумеруются с нуля:\n"
         << "вершина k здесь соответствует вершине k+1 на рисунке.\n\n";
    printMatrix(g.G);
    cout << "\n";
    printAdjList(g.adj);
}

static void menuShow(const Graph& g) {
    if (!needGraph(g)) return;
    cout << "Граф: " << g.n() << " вершин, " << countEdges(g.G) << " рёбер.\n\n";
    printMatrix(g.G);
    cout << "\n";
    printAdjList(g.adj);
}

static void menuBfsMatrix(const Graph& g) {
    if (!needGraph(g)) return;
    int s = askStart(g);
    if (s < 0) return;
    cout << "\n1-2. Поиск расстояний (обход в ширину, матрица смежности, std::queue)\n";
    vector<int> order;
    vector<int> d = bfsDistMatrix(g.G, s, true, &order);
    cout << "\n";
    printDist(d, s, &order);
}

static void menuBfsList(const Graph& g) {
    if (!needGraph(g)) return;
    int s = askStart(g);
    if (s < 0) return;
    cout << "\n3*. Поиск расстояний (обход в ширину, списки смежности)\n";
    vector<int> order;
    vector<int> d = bfsDistList(g.adj, s, true, &order);
    cout << "\n";
    printDist(d, s, &order);
    bool same = (d == bfsDistMatrix(g.G, s, false));
    cout << "Совпадение с результатом для матрицы смежности: " << (same ? "да" : "НЕТ") << "\n";
}

static void menuDfsMatrix(const Graph& g) {
    if (!needGraph(g)) return;
    int s = askStart(g);
    if (s < 0) return;
    cout << "\n2*.1. Поиск расстояний (обход в глубину, матрица смежности)\n";
    vector<int> d = dfsDistMatrix(g.G, s, false, true);
    cout << "\n";
    printDist(d, s);
    vector<int> b = bfsDistMatrix(g.G, s, false);
    int diff = 0;
    for (int i = 0; i < g.n(); ++i) if (d[i] != b[i]) ++diff;
    cout << "Вершин, где расстояние DFS отличается от кратчайшего (BFS): " << diff << "\n";
    if (diff)
        cout << "  (DFS находит длину пути по дереву обхода, а не кратчайшего пути)\n";
    cout << "\nДля сравнения - DFS с уточнением расстояний (повторный заход при более коротком пути):\n";
    DfsStats st;
    vector<int> r = dfsDistMatrix(g.G, s, true, true, &st);
    cout << "\n";
    printDist(r, s);
    cout << "Совпадение с BFS: " << (r == b ? "да" : "НЕТ") << ", заходов в вершины: " << st.visits << "\n";
}

static void menuDfsList(const Graph& g) {
    if (!needGraph(g)) return;
    int s = askStart(g);
    if (s < 0) return;
    cout << "\n2*.2. Поиск расстояний (обход в глубину, списки смежности)\n";
    vector<int> d = dfsDistList(g.adj, s, false, true);
    cout << "\n";
    printDist(d, s);
    cout << "Совпадение с DFS по матрице смежности: "
         << (d == dfsDistMatrix(g.G, s, false, false) ? "да" : "НЕТ") << "\n";
    vector<int> b = bfsDistList(g.adj, s, false);
    int diff = 0;
    for (int i = 0; i < g.n(); ++i) if (d[i] != b[i]) ++diff;
    cout << "Вершин, где расстояние DFS отличается от кратчайшего (BFS): " << diff << "\n";
    DfsStats st;
    vector<int> r = dfsDistList(g.adj, s, true, false, &st);
    cout << "DFS с уточнением совпадает с BFS: " << (r == b ? "да" : "НЕТ") << " (заходов в вершины: " << st.visits << ")\n";
}

static void menuCompare(const Graph& g) {
    if (!needGraph(g)) return;
    int n = g.n();
    int s = askStart(g);
    if (s < 0) return;
    vector<int> bm = bfsDistMatrix(g.G, s, false);
    vector<int> bl = bfsDistList(g.adj, s, false);
    vector<int> dm = dfsDistMatrix(g.G, s, false, false);
    vector<int> dl = dfsDistList(g.adj, s, false, false);
    vector<int> rm = dfsDistMatrix(g.G, s, true, false);
    vector<int> rl = dfsDistList(g.adj, s, true, false);
    cout << "\nСравнение векторов расстояний от вершины " << s << ":\n";
    cout << padRight("Вершина", 34);
    for (int i = 0; i < n; ++i) cout << setw(3) << i;
    cout << "\n";
    auto row = [&](const string& name, const vector<int>& d) {
        cout << padRight(name, 34);
        for (int x : d) cout << setw(3) << x;
        cout << "\n";
    };
    row("BFS, матрица (std::queue)", bm);
    row("BFS, списки", bl);
    row("DFS, матрица", dm);
    row("DFS, списки", dl);
    row("DFS с уточнением, матрица", rm);
    row("DFS с уточнением, списки", rl);
    cout << "\nПроверки:\n";
    cout << "  BFS матрица == BFS списки:             " << (bm == bl ? "да" : "НЕТ") << "\n";
    cout << "  DFS матрица == DFS списки:             " << (dm == dl ? "да" : "НЕТ") << "\n";
    cout << "  DFS с уточнением == BFS (оба вида):    " << (rm == bm && rl == bm ? "да" : "НЕТ") << "\n";
    int diff = 0;
    for (int i = 0; i < n; ++i) if (dm[i] != bm[i]) ++diff;
    cout << "  Вершин, где обычный DFS не даёт кратчайшее расстояние: " << diff << " из " << n << "\n";
    bool ok = true;                  
    for (int u = 0; u < n; ++u)
        for (int v : g.adj[u])
            if ((bm[u] == -1) != (bm[v] == -1) || (bm[u] != -1 && abs(bm[u] - bm[v]) > 1)) ok = false;
    cout << "  Для каждого ребра (u,v): |DIST[u] - DIST[v]| <= 1:      " << (ok ? "да" : "НЕТ") << "\n";
}

static volatile long long g_sink = 0;

template <class F>
static double bestTimeUs(F&& f, int reps, int series) {
    using clk = chrono::steady_clock;
    double best = 1e300;
    for (int k = 0; k < series; ++k) {
        auto t0 = clk::now();
        for (int r = 0; r < reps; ++r) f();
        auto t1 = clk::now();
        double us = chrono::duration<double, micro>(t1 - t0).count() / reps;
        best = min(best, us);
    }
    return best;
}

static void menuTiming() {
    const double P = 0.1;
    const vector<int> sizes = {50, 100, 200, 500, 1000, 2000, 3000};
    cout << "\n2*.3. Время работы поиска расстояний (вероятность ребра " << P << ", начальная вершина 0).\n"
         << "Время одного запуска в микросекундах (лучшее из серий повторов); генерация графа\n"
         << "и построение списков смежности в измерения не входят. Подождите...\n\n";

    cout << padLeft("n", 6) << padLeft("m", 10)
         << padLeft("BFS матр.", 14) << padLeft("BFS спис.", 14)
         << padLeft("DFS матр.", 14) << padLeft("DFS спис.", 14)
         << padLeft("DFS/BFS", 12) << "\n";
    cout << string(70, '-') << "\n";

    struct Row { int n; int m; double bm, bl, dm, dl; };
    vector<Row> rows;
    mt19937 saved = rng;
    for (int n : sizes) {
        Matrix G = generateGraph(n, P);
        AdjList adj = toAdjList(G);
        int m = countEdges(G);
        int reps = max(1, static_cast<int>(50000000LL / (static_cast<long long>(n) * n)));
        int series = 5;
        Row r{n, m, 0, 0, 0, 0};
        r.bm = r.bl = r.dm = r.dl = 1e300;
        for (int k = 0; k < series; ++k) {
            r.bm = min(r.bm, bestTimeUs([&] { g_sink += bfsDistMatrix(G, 0, false)[n - 1]; }, reps, 1));
            r.bl = min(r.bl, bestTimeUs([&] { g_sink += bfsDistList(adj, 0, false)[n - 1]; }, reps, 1));
            r.dm = min(r.dm, bestTimeUs([&] { g_sink += dfsDistMatrix(G, 0, false, false)[n - 1]; }, reps, 1));
            r.dl = min(r.dl, bestTimeUs([&] { g_sink += dfsDistList(adj, 0, false, false)[n - 1]; }, reps, 1));
        }
        rows.push_back(r);
        cout << fixed << setprecision(1)
             << setw(6) << n << setw(10) << m
             << setw(14) << r.bm << setw(14) << r.bl
             << setw(14) << r.dm << setw(14) << r.dl
             << setw(12) << setprecision(2) << r.dm / r.bm << "\n" << flush;
    }
    rng = saved;
    cout << "\nВремя в мкс. DFS/BFS - отношение времени DFS к времени BFS для матрицы смежности.\n";
    cout << "Сравнение матрицы и списков (BFS): ";
    for (const Row& r : rows) cout << "n=" << r.n << " - в " << fixed << setprecision(1) << r.bm / r.bl << " раз; ";
    cout << "\n";

    cout << "\nDFS с уточнением расстояний (кратчайшие расстояния), время в мкс:\n";
    cout << padLeft("n", 6) << padLeft("m", 10) << padLeft("DFS ут. матр.", 16)
         << padLeft("DFS ут. спис.", 16) << padLeft("заходов в вершины", 20) << "\n";
    cout << string(68, '-') << "\n";
    for (int n : {20, 50, 100, 200, 500}) {
        Matrix G = generateGraph(n, P);
        AdjList adj = toAdjList(G);
        int reps = n <= 100 ? 20 : 1;
        DfsStats st;
        double tm = 1e300, tl = 1e300;
        for (int k = 0; k < 3; ++k) {
            tm = min(tm, bestTimeUs([&] { g_sink += dfsDistMatrix(G, 0, true, false, &st)[n - 1]; }, reps, 1));
            tl = min(tl, bestTimeUs([&] { g_sink += dfsDistList(adj, 0, true, false)[n - 1]; }, reps, 1));
        }
        cout << fixed << setprecision(1) << setw(6) << n << setw(10) << countEdges(G)
             << setw(16) << tm << setw(16) << tl << setw(20) << st.visits << "\n" << flush;
    }
    cout << "Заходов в вершины больше n: вершины приходится обходить повторно, поэтому такой вариант\n"
            "на больших графах непрактичен; кратчайшие расстояния надёжно даёт обход в ширину.\n";
    cout << "\nОжидаемая трудоёмкость: матрица смежности - O(n^2), списки смежности - O(n + m).\n";
}

static void menuSeed() {
    int s = readInt("Новое значение seed (0..2000000000): ", 0, 2000000000);
    setSeed(static_cast<unsigned long long>(s));
    cout << "Seed установлен: " << g_seed << ".\n";
}

int main(int argc, char* argv[]) {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif
    unsigned long long seed = static_cast<unsigned long long>(
        chrono::steady_clock::now().time_since_epoch().count() % 1000000007LL);
    if (argc > 1) seed = strtoull(argv[1], nullptr, 10);
    setSeed(seed);

    Graph g;
    while (true) {
        if (g.ready) cout << "Текущий граф: " << g.n() << " вершин, " << countEdges(g.G) << " рёбер. ";
        else         cout << "Граф не создан. ";
        cout << "Seed = " << g_seed << "\n";
        cout << " 1. Сгенерировать случайный граф\n"
                " 2. Ввести матрицу смежности вручную\n"
                " 3. Показать матрицу и списки смежности\n"
                " 4. Задание 1 (1-2): расстояния, обход в ширину, матрица смежности (std::queue)\n"
                " 5. Задание 1 (3*):  расстояния, обход в ширину, списки смежности\n"
                " 6. Задание 2* (1):  расстояния, обход в глубину, матрица смежности\n"
                " 7. Задание 2* (2):  расстояния, обход в глубину, списки смежности\n"
                " 8. Сравнить все реализации и проверить результаты\n"
                " 9. Задание 2* (3):  оценка времени работы BFS и DFS\n"
                "10. Загрузить граф из методических указаний (рисунок 1)\n"
                "11. Задать seed генератора\n"
                " 0. Выход\n";
        int c = readInt("Ваш выбор: ", 0, 11);
        cout << "\n";
        switch (c) {
            case 1:  menuGenerate(g);  break;
            case 2:  menuManual(g);    break;
            case 3:  menuShow(g);      break;
            case 4:  menuBfsMatrix(g); break;
            case 5:  menuBfsList(g);   break;
            case 6:  menuDfsMatrix(g); break;
            case 7:  menuDfsList(g);   break;
            case 8:  menuCompare(g);   break;
            case 9:  menuTiming();     break;
            case 10: menuExample(g);   break;
            case 11: menuSeed();       break;
            case 0:  return 0;
        }
    }
}