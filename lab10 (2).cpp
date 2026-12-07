#include <iostream>
#include <vector>
#include <queue>
#include <random>
#include <ctime>
#include <iomanip>
#include <cstring>
#include <cstdlib>
#include <cctype>
#include <sstream>
#include <fstream>
#include <string>
#include <algorithm>
#include <limits>

#ifdef _WIN32
#define NOMINMAX
#include <windows.h>
#endif

using namespace std;

using Matrix = vector<vector<int>>;

const int MAX_N = 30;
const int MAX_W = 9;

mt19937 rng;

struct Settings
{
    bool directed = false;
    bool weighted = true;
};

// ---------- предварительные объявления ----------
void printUsage();
bool parseIntArg(const char* text, int& x);
bool parseDoubleArg(const char* text, double& x);
bool setupFromArgs(const vector<string>& args, Settings& s, Matrix& G,
                   int& start, bool& wantHelp);

// ---------------------------------------------------------------
// Генерация и валидация
// ---------------------------------------------------------------
Matrix generateGraph(int n, const Settings& s, double p)
{
    Matrix G(n, vector<int>(n, 0));
    uniform_real_distribution<double> prob(0.0, 1.0);
    uniform_int_distribution<int> weight(1, MAX_W);

    for (int i = 0; i < n; i++)
    {
        int start = s.directed ? 0 : i + 1;

        for (int j = start; j < n; j++)
        {
            if (i != j && prob(rng) < p)
            {
                int w = s.weighted ? weight(rng) : 1;
                G[i][j] = w;
                if (!s.directed)
                    G[j][i] = w;
            }
        }
    }

    return G;
}

string validateMatrix(const Matrix& G, const Settings& s)
{
    int n = (int)G.size();

    if (n < 2 || n > MAX_N)
        return "Число вершин должно быть от 2 до " + to_string(MAX_N) + ".";

    for (int i = 0; i < n; i++)
    {
        if ((int)G[i].size() != n)
            return "Матрица должна быть квадратной (строка " + to_string(i + 1) +
                   " содержит " + to_string(G[i].size()) + " элементов, ожидалось " +
                   to_string(n) + ").";

        for (int j = 0; j < n; j++)
        {
            int x = G[i][j];

            if (x < 0)
                return "Отрицательные значения недопустимы (элемент [" +
                       to_string(i + 1) + "][" + to_string(j + 1) + "]).";

            if (!s.weighted && x > 1)
                return "В невзвешенном графе допустимы только 0 и 1 (элемент [" +
                       to_string(i + 1) + "][" + to_string(j + 1) + "]).";

            if (i == j && x != 0)
                return "На главной диагонали должны стоять нули (петли не допускаются).";
        }
    }

    if (!s.directed)
        for (int i = 0; i < n; i++)
            for (int j = i + 1; j < n; j++)
                if (G[i][j] != G[j][i])
                    return "Неориентированный граф: матрица должна быть симметричной (элементы [" +
                           to_string(i + 1) + "][" + to_string(j + 1) + "] и [" +
                           to_string(j + 1) + "][" + to_string(i + 1) + "] различаются).";

    return "";
}

bool parseRow(const string& text, vector<int>& row)
{
    string t = text;
    for (char& c : t)
        if (c == ',')
            c = ' ';

    stringstream ss(t);
    row.clear();
    int x;

    while (ss >> x)
        row.push_back(x);

    ss.clear();
    return (ss >> ws).eof();
}

// ---------------------------------------------------------------
// Вывод
// ---------------------------------------------------------------
void printHeader(int n)
{
    cout << "     ";
    for (int j = 0; j < n; j++)
        cout << setw(4) << j + 1;
    cout << "\n";
}

void printGraph(const Matrix& G)
{
    int n = (int)G.size();

    cout << "\nМатрица смежности:\n";
    printHeader(n);

    for (int i = 0; i < n; i++)
    {
        cout << setw(4) << i + 1 << " ";
        for (int j = 0; j < n; j++)
            cout << setw(4) << G[i][j];
        cout << "\n";
    }
}

void printDistanceMatrix(const Matrix& D)
{
    int n = (int)D.size();

    cout << "\nМатрица расстояний (\"-\" - путь отсутствует):\n";
    printHeader(n);

    for (int i = 0; i < n; i++)
    {
        cout << setw(4) << i + 1 << " ";
        for (int j = 0; j < n; j++)
        {
            if (D[i][j] == -1)
                cout << setw(4) << "-";
            else
                cout << setw(4) << D[i][j];
        }
        cout << "\n";
    }
}

void printDistances(const vector<int>& DIST, int start)
{
    cout << "\nРасстояния от вершины " << start + 1 << ":\n";

    for (int i = 0; i < (int)DIST.size(); i++)
    {
        cout << "До вершины " << i + 1 << ": ";
        if (DIST[i] == -1)
            cout << "недостижима";
        else
            cout << DIST[i];
        cout << "\n";
    }
}

// ---------------------------------------------------------------
// Поиск расстояний
// ---------------------------------------------------------------
vector<int> findDistances(const Matrix& G, int start, bool weighted,
                          vector<int>* order = nullptr)
{
    int n = (int)G.size();
    vector<int> DIST(n, -1);

    if (!weighted)
    {
        queue<int> Q;
        Q.push(start);
        DIST[start] = 0;

        while (!Q.empty())
        {
            int v = Q.front();
            Q.pop();

            if (order)
                order->push_back(v);

            for (int i = 0; i < n; i++)
            {
                if (G[v][i] > 0 && DIST[i] == -1)
                {
                    Q.push(i);
                    DIST[i] = DIST[v] + 1;
                }
            }
        }
    }
    else
    {
        typedef pair<int, int> P;
        priority_queue<P, vector<P>, greater<P>> Q;
        vector<bool> done(n, false);

        DIST[start] = 0;
        Q.push(P(0, start));

        while (!Q.empty())
        {
            P top = Q.top();
            Q.pop();

            int v = top.second;
            if (done[v])
                continue;
            done[v] = true;

            if (order)
                order->push_back(v);

            for (int i = 0; i < n; i++)
            {
                if (G[v][i] > 0 && (DIST[i] == -1 || DIST[v] + G[v][i] < DIST[i]))
                {
                    DIST[i] = DIST[v] + G[v][i];
                    Q.push(P(DIST[i], i));
                }
            }
        }
    }

    return DIST;
}

Matrix buildDistanceMatrix(const Matrix& G, bool weighted)
{
    int n = (int)G.size();
    Matrix D(n);
    for (int i = 0; i < n; i++)
        D[i] = findDistances(G, i, weighted);
    return D;
}

bool checkStartVertex(const Matrix& G, int start, const Settings& s)
{
    int n = (int)G.size();
    bool out = false, in = false;

    for (int j = 0; j < n; j++)
    {
        if (G[start][j] > 0) out = true;
        if (G[j][start] > 0) in = true;
    }

    if (!out && !in)
    {
        cout << "ОШИБКА: вершина " << start + 1
             << " изолирована (нет ни одного ребра). Обход из неё невозможен.\n";
        return false;
    }

    if (!out && s.directed)
    {
        cout << "ОШИБКА: из вершины " << start + 1
             << " не выходит ни одного ребра (есть только входящие). Обход из неё невозможен.\n";
        return false;
    }

    return true;
}

void calculateCharacteristics(const Matrix& D)
{
    int n = (int)D.size();
    vector<int> ecc(n, 0);

    for (int i = 0; i < n; i++)
    {
        for (int j = 0; j < n; j++)
        {
            if (D[i][j] == -1)
            {
                cout << "\nНе все вершины достижимы.\n";
                cout << "Радиус и диаметр определить нельзя.\n";
                return;
            }
            ecc[i] = max(ecc[i], D[i][j]);
        }
    }

    int radius = *min_element(ecc.begin(), ecc.end());
    int diameter = *max_element(ecc.begin(), ecc.end());

    cout << "\nЭксцентриситеты вершин:\n";
    for (int i = 0; i < n; i++)
        cout << "Вершина " << i + 1 << ": " << ecc[i] << "\n";

    cout << "\nРадиус графа: " << radius;
    cout << "\nДиаметр графа: " << diameter;
    cout << "\n\nЦентральные вершины: ";
    for (int i = 0; i < n; i++)
        if (ecc[i] == radius)
            cout << i + 1 << " ";

    cout << "\nПериферийные вершины: ";
    for (int i = 0; i < n; i++)
        if (ecc[i] == diameter)
            cout << i + 1 << " ";
    cout << "\n";
}

bool processGraph(const Matrix& G, const Settings& s, int start)
{
    cout << "\n" << (s.directed ? "ОРИЕНТИРОВАННЫЙ ГРАФ" : "НЕОРИЕНТИРОВАННЫЙ ГРАФ") << "\n";
    cout << (s.weighted ? "Взвешенный граф" : "Невзвешенный граф") << "\n";

    printGraph(G);

    if (!checkStartVertex(G, start, s))
        return false;

    vector<int> order;
    vector<int> DIST = findDistances(G, start, s.weighted, &order);

    cout << "\nПорядок обхода от вершины " << start + 1 << ": ";
    for (int v : order)
        cout << v + 1 << " ";
    cout << "\n";

    printDistances(DIST, start);

    Matrix D = buildDistanceMatrix(G, s.weighted);
    printDistanceMatrix(D);

    cout << "\nХарактеристики графа\n";
    calculateCharacteristics(D);

    return true;
}

// ---------------------------------------------------------------
// Ввод в интерактивном режиме
// ---------------------------------------------------------------
bool readLine(string& line)
{
    return (bool)getline(cin, line);
}

int readInt(const string& prompt, int lo, int hi, int def = numeric_limits<int>::min())
{
    while (true)
    {
        cout << prompt;

        string line;
        if (!readLine(line))
            exit(0);

        if (line.find_first_not_of(" \t\r") == string::npos && def != numeric_limits<int>::min())
            return def;

        stringstream ss(line);
        int x;

        if ((ss >> x) && (ss >> ws).eof() && x >= lo && x <= hi)
            return x;

        cout << "  Ошибка: введите целое число от " << lo << " до " << hi << ".\n";
    }
}

double readDouble(const string& prompt, double lo, double hi, double def)
{
    while (true)
    {
        cout << prompt;

        string line;
        if (!readLine(line))
            exit(0);

        if (line.find_first_not_of(" \t\r") == string::npos)
            return def;

        for (char& c : line)
            if (c == ',')
                c = '.';

        stringstream ss(line);
        double x;

        if ((ss >> x) && (ss >> ws).eof() && x >= lo && x <= hi)
            return x;

        cout << "  Ошибка: введите число от " << lo << " до " << hi << ".\n";
    }
}

int askStart(const Matrix& G, const Settings& s)
{
    int n = (int)G.size();

    while (true)
    {
        int v = readInt("Начальная вершина (1.." + to_string(n) + ", Enter = 1): ", 1, n, 1) - 1;

        if (checkStartVertex(G, v, s))
            return v;

        cout << "Выберите другую вершину.\n";
    }
}

// ---------------------------------------------------------------
// Пункты интерактивного меню
// ---------------------------------------------------------------
void menuGenerate(Matrix& G, bool& ready, const Settings& s)
{
    int n = readInt("Число вершин n (2.." + to_string(MAX_N) + ", Enter = 6): ", 2, MAX_N, 6);
    double p = readDouble("Вероятность появления ребра (0..1, Enter = 0.5): ", 0.0, 1.0, 0.5);

    G = generateGraph(n, s, p);
    ready = true;

    cout << "\nГраф сгенерирован.\n";
    printGraph(G);
}

void menuManual(Matrix& G, bool& ready, const Settings& s)
{
    int n = readInt("Число вершин n (2.." + to_string(MAX_N) + "): ", 2, MAX_N);

    cout << "Введите матрицу смежности по строкам, элементы через пробел или запятую\n";
    cout << (s.weighted ? "(вес ребра - целое число, 0 - ребра нет):\n"
                        : "(0 - ребра нет, 1 - ребро есть):\n");

    Matrix M(n);

    for (int i = 0; i < n; i++)
    {
        while (true)
        {
            cout << "  строка " << i + 1 << ": ";

            string line;
            if (!readLine(line))
                exit(0);

            vector<int> row;

            if (parseRow(line, row) && (int)row.size() == n)
            {
                M[i] = row;
                break;
            }

            cout << "  Ошибка: нужно ровно " << n << " целых чисел.\n";
        }
    }

    string err = validateMatrix(M, s);

    if (!err.empty())
    {
        cout << "Ошибка: " << err << "\nГраф не сохранён.\n";
        return;
    }

    G = M;
    ready = true;

    cout << "\nГраф сохранён.\n";
    printGraph(G);
}

// ---------------------------------------------------------------
// Вспомогательные функции для параметров командной строки
// ---------------------------------------------------------------
void printUsage()
{
    cout << "Использование:\n"
            "  lab                      - интерактивный режим\n"
            "  lab [параметры]          - консольный режим\n\n"
            "Параметры:\n"
            "  -type weighted|unweighted       тип графа (по умолчанию weighted)\n"
            "  -direction directed|undirected  ориентация (по умолчанию undirected)\n"
            "  -start K                        номер начальной вершины, 1..n (по умолчанию 1)\n"
            "  -n N                            число вершин при генерации (по умолчанию 6)\n"
            "  -prob P                         вероятность появления ребра, 0..1 (по умолчанию 0.5)\n"
            "  -matrix \"0 3 0;3 0 5;0 5 0\"     матрица смежности вручную (строки через ';')\n"
            "  -file путь                      матрица смежности из файла\n"
            "  -seed S                         начальное значение генератора случайных чисел\n"
            "  -help                           эта справка\n\n"
            "Примеры:\n"
            "  lab -type unweighted -direction undirected -start 3 -n 8 -prob 0.3\n"
            "  lab -type weighted -direction directed -matrix \"0 2 0;0 0 3;1 0 0\" -start 2\n";
}

bool parseIntArg(const char* text, int& x)
{
    char* end;
    long v = strtol(text, &end, 10);

    if (*text == '\0' || *end != '\0')
        return false;

    x = (int)v;
    return true;
}

bool parseDoubleArg(const char* text, double& x)
{
    string t = text;
    for (char& c : t)
        if (c == ',')
            c = '.';

    char* end;
    double v = strtod(t.c_str(), &end);

    if (t.empty() || *end != '\0')
        return false;

    x = v;
    return true;
}

// Разбор строки команды: слова разделены пробелами, кавычки "..." и '...' группируют
vector<string> splitCommandLine(const string& line)
{
    vector<string> args;
    string cur;
    bool inQuote = false;
    char quoteChar = 0;

    for (char c : line)
    {
        if (inQuote)
        {
            if (c == quoteChar) inQuote = false;
            else cur += c;
        }
        else
        {
            if (c == '"' || c == '\'') { inQuote = true; quoteChar = c; }
            else if (isspace((unsigned char)c))
            {
                if (!cur.empty()) { args.push_back(cur); cur.clear(); }
            }
            else cur += c;
        }
    }
    if (!cur.empty()) args.push_back(cur);
    return args;
}

// Настройка графа и Settings по массиву параметров (без argv[0]).
// Возвращает true при успехе; при ошибке выводит сообщение и возвращает false.
// Если в параметрах встретился -help, выставляет wantHelp = true и возвращает true.
bool setupFromArgs(const vector<string>& args, Settings& s, Matrix& G,
                   int& start, bool& wantHelp)
{
    wantHelp = false;

    Settings parsed = s;   // сохраняем текущие настройки как значения по умолчанию
    int n = 6;
    double p = 0.5;
    string matrixText, filePath;
    bool haveMatrix = false, haveFile = false, haveN = false, haveProb = false;
    unsigned seed = (unsigned)time(0);
    bool haveSeed = false;
    start = 1;

    for (size_t i = 0; i < args.size(); i++)
    {
        const string& a = args[i];

        if (a == "-help" || a == "--help" || a == "-h")
        {
            printUsage();
            wantHelp = true;
            return true;
        }

        if (i + 1 >= args.size())
        {
            cout << "Ошибка: у параметра " << a << " не указано значение.\n\n";
            printUsage();
            return false;
        }

        const char* val = args[++i].c_str();

        if (a == "-type")
        {
            if (strcmp(val, "weighted") == 0)
                parsed.weighted = true;
            else if (strcmp(val, "unweighted") == 0)
                parsed.weighted = false;
            else
            {
                cout << "Неверный тип графа (нужно weighted или unweighted).\n";
                return false;
            }
        }
        else if (a == "-direction")
        {
            if (strcmp(val, "directed") == 0)
                parsed.directed = true;
            else if (strcmp(val, "undirected") == 0)
                parsed.directed = false;
            else
            {
                cout << "Неверная ориентация графа (нужно directed или undirected).\n";
                return false;
            }
        }
        else if (a == "-start")
        {
            if (!parseIntArg(val, start))
            {
                cout << "Ошибка: -start должен быть целым числом.\n";
                return false;
            }
        }
        else if (a == "-n")
        {
            if (!parseIntArg(val, n) || n < 2 || n > MAX_N)
            {
                cout << "Ошибка: -n должно быть целым числом от 2 до " << MAX_N << ".\n";
                return false;
            }
            haveN = true;
        }
        else if (a == "-prob")
        {
            if (!parseDoubleArg(val, p) || p < 0.0 || p > 1.0)
            {
                cout << "Ошибка: -prob должно быть числом от 0 до 1.\n";
                return false;
            }
            haveProb = true;
        }
        else if (a == "-matrix")
        {
            matrixText = val;
            haveMatrix = true;
        }
        else if (a == "-file")
        {
            filePath = val;
            haveFile = true;
        }
        else if (a == "-seed")
        {
            int sd;
            if (!parseIntArg(val, sd) || sd < 0)
            {
                cout << "Ошибка: -seed должно быть неотрицательным целым числом.\n";
                return false;
            }
            seed = (unsigned)sd;
            haveSeed = true;
        }
        else
        {
            cout << "Неизвестный параметр: " << a << "\n\n";
            printUsage();
            return false;
        }
    }

    if (haveSeed)
        rng.seed(seed);

    if ((haveMatrix || haveFile) && (haveN || haveProb))
    {
        cout << "Ошибка: матрица задана вручную, параметры -n и -prob с ней не используются.\n";
        return false;
    }

    if (haveMatrix && haveFile)
    {
        cout << "Ошибка: укажите либо -matrix, либо -file.\n";
        return false;
    }

    Matrix localG;

    if (haveMatrix || haveFile)
    {
        vector<string> lines;

        if (haveMatrix)
        {
            stringstream ss(matrixText);
            string part;
            while (getline(ss, part, ';'))
                lines.push_back(part);
        }
        else
        {
            ifstream f(filePath);
            if (!f)
            {
                cout << "Ошибка: не удалось открыть файл " << filePath << ".\n";
                return false;
            }
            string line;
            while (getline(f, line))
                lines.push_back(line);
        }

        for (const string& line : lines)
        {
            if (line.find_first_not_of(" \t\r") == string::npos)
                continue;

            vector<int> row;

            if (!parseRow(line, row))
            {
                cout << "Ошибка: в матрице есть нечисловые элементы.\n";
                return false;
            }

            localG.push_back(row);
        }

        string err = validateMatrix(localG, parsed);
        if (!err.empty())
        {
            cout << "Ошибка: " << err << "\n";
            return false;
        }
    }
    else
    {
        localG = generateGraph(n, parsed, p);
    }

    int size = (int)localG.size();
    if (start < 1 || start > size)
    {
        cout << "Ошибка: номер начальной вершины должен быть от 1 до " << size << ".\n";
        return false;
    }

    s = parsed;
    G = localG;
    return true;
}

// ---------------------------------------------------------------
// Интерактивный режим
// ---------------------------------------------------------------
void interactiveMode()
{
    Settings s;
    Matrix G;
    bool ready = false;

    cout << "ИНТЕРАКТИВНЫЙ РЕЖИМ\n";

    while (true)
    {
        cout << "\n\n";
        cout << "Тип: " << (s.weighted ? "взвешенный" : "невзвешенный")
             << ", " << (s.directed ? "ориентированный" : "неориентированный") << ". ";

        if (ready)
            cout << "Граф: " << G.size() << " вершин.\n";
        else
            cout << "Граф не создан.\n";

        cout << " 1. Сгенерировать случайный граф (задать n и вероятность ребра)\n"
                " 2. Ввести матрицу смежности вручную\n"
                " 3. Показать матрицу смежности\n"
                " 4. Поиск расстояний от выбранной вершины\n"
                " 5. Матрица расстояний\n"
                " 6. Характеристики графа\n"
                " 7. Выполнить всё (обход, расстояния, матрица, характеристики)\n"
                " 8. Сменить тип графа (взвешенность / ориентированность)\n"
                " 9. Задать граф параметрами командной строки\n"
                " 0. Выход\n";

        int c = readInt("Ваш выбор: ", 0, 9);

        if (c == 0)
            return;

        if (c == 1)
        {
            menuGenerate(G, ready, s);
            continue;
        }

        if (c == 2)
        {
            menuManual(G, ready, s);
            continue;
        }

        if (c == 8)
        {
            s.weighted = readInt("Граф взвешенный? (1 - да, 0 - нет, Enter = " +
                                 to_string((int)s.weighted) + "): ", 0, 1, s.weighted) == 1;
            s.directed = readInt("Граф ориентированный? (1 - да, 0 - нет, Enter = " +
                                 to_string((int)s.directed) + "): ", 0, 1, s.directed) == 1;
            ready = false;
            cout << "Тип изменён, текущий граф сброшен - создайте новый.\n";
            continue;
        }

        if (c == 9)
        {
            cout << "\nВведите параметры командной строки, например:\n"
                    "  -type weighted -direction undirected -matrix \"0 3 0;3 0 5;0 5 0\"\n"
                    "  -type unweighted -direction undirected -n 8 -prob 0.3\n"
                    "  -type weighted -direction directed -file matrix.txt -start 2\n"
                    " (введите -help для справки)\n> ";

            string line;
            if (!readLine(line))
                return;

            vector<string> args = splitCommandLine(line);

            if (args.empty())
            {
                cout << "Параметры не введены.\n";
                continue;
            }

            bool wantHelp = false;
            Settings newS = s;
            Matrix newG = G;
            int newStart = 1;

            if (!setupFromArgs(args, newS, newG, newStart, wantHelp))
                continue;
            if (wantHelp)
                continue;

            // проверяем, был ли явно указан -start
            bool startGiven = false;
            for (const string& a : args)
                if (a == "-start") { startGiven = true; break; }

            s = newS;
            G = newG;
            ready = true;

            cout << "\nГраф задан параметрами командной строки.\n";
            printGraph(G);

            if (startGiven)
            {
                cout << "\nЗапуск обработки с начальной вершиной " << newStart << ":\n";
                if (!processGraph(G, s, newStart - 1))
                    cout << "Начальная вершина недопустима - выберите другую в пункте 4 или 7.\n";
            }

            continue;
        }

        if (!ready)
        {
            cout << "Сначала создайте граф (пункт 1, 2 или 9).\n";
            continue;
        }

        if (c == 3)
        {
            printGraph(G);
        }
        else if (c == 4)
        {
            int start = askStart(G, s);

            vector<int> order;
            vector<int> DIST = findDistances(G, start, s.weighted, &order);

            cout << "\nПорядок обхода: ";
            for (int v : order)
                cout << v + 1 << " ";
            cout << "\n";

            printDistances(DIST, start);
        }
        else if (c == 5)
        {
            printDistanceMatrix(buildDistanceMatrix(G, s.weighted));
        }
        else if (c == 6)
        {
            calculateCharacteristics(buildDistanceMatrix(G, s.weighted));
        }
        else if (c == 7)
        {
            int start = askStart(G, s);
            processGraph(G, s, start);
        }
    }
}

// ---------------------------------------------------------------
// Консольный режим
// ---------------------------------------------------------------
int consoleMode(int argc, char* argv[])
{
    vector<string> args;
    for (int i = 1; i < argc; i++)
        args.push_back(argv[i]);

    Settings s;
    Matrix G;
    int start = 1;
    bool wantHelp = false;

    if (!setupFromArgs(args, s, G, start, wantHelp))
        return 1;

    if (wantHelp)
        return 0;

    if (!processGraph(G, s, start - 1))
    {
        cout << "Выберите другую начальную вершину (-start) или другой граф.\n";
        return 1;
    }

    return 0;
}

int main(int argc, char* argv[])
{
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif

    rng.seed((unsigned)time(0));

    if (argc == 1)
        interactiveMode();
    else
        return consoleMode(argc, argv);

    return 0;
}