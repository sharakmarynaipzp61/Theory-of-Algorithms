#include <iostream>
#include <fstream>
#include <vector>
#include <queue>
#include <algorithm>
#include <climits>
#include <chrono>
#include <iomanip>
#include <string>
#include <stdexcept>
#ifdef _WIN32
#include <windows.h>
#endif

using namespace std;
using Matrix = vector<vector<int>>;

struct Result {
    int flow = 0;                 // Величина максимального потоку
    int iterations = 0;           // Кількість збільшень потоку
    long long checks = 0;         // Кількість перевірених елементів R
    vector<vector<int>> paths;     // Знайдені збільшувальні шляхи
    vector<int> increments;        // Значення Δ для кожного шляху
};

// Пошук у глибину (DFS), використовується методом Форда — Фалкерсона.
bool dfs(const Matrix& R, int u, int t, vector<int>& parent,
         long long& checks) {
    if (u == t)
        return true;

    for (int v = 0; v < static_cast<int>(R.size()); v++) {
        checks++;
        // Перевіряємо, чи вершину ще не відвідали та чи є залишкова місткість.
        if (parent[v] == -1 && R[u][v] > 0) {
            parent[v] = u;
            if (dfs(R, v, t, parent, checks))
                return true;
        }
    }
    return false;
}

// Пошук у ширину (BFS), використовується алгоритмом Едмондса — Карпа.
bool bfs(const Matrix& R, int s, int t, vector<int>& parent,
         long long& checks) {
    queue<int> q;
    q.push(s);

    while (!q.empty()) {
        int u = q.front();
        q.pop();

        for (int v = 0; v < static_cast<int>(R.size()); v++) {
            checks++;
            if (parent[v] == -1 && R[u][v] > 0) {
                parent[v] = u;
                if (v == t)
                    return true;
                q.push(v);
            }
        }
    }
    return false;
}

// Спільна частина алгоритмів: збільшення потоку в залишковій мережі.
// useBFS = false — Форд — Фалкерсон; true — Едмондс — Карп.
Result maxFlow(const Matrix& C, int s, int t, bool useBFS,
               bool savePaths = true) {
    Matrix R = C;
    int V = static_cast<int>(C.size());
    Result result;

    if (s == t)
        throw invalid_argument("Джерело і стік повинні бути різними.");

    while (true) {
        vector<int> parent(V, -1);
        parent[s] = s;

        bool found = useBFS
            ? bfs(R, s, t, parent, result.checks)
            : dfs(R, s, t, parent, result.checks);

        if (!found)
            break;

        // Знаходимо мінімальну залишкову здатність на шляху.
        int delta = INT_MAX;
        for (int v = t; v != s; v = parent[v]) {
            int u = parent[v];
            delta = min(delta, R[u][v]);
        }

        // Оновлюємо залишкову матрицю: прямі й зворотні дуги.
        for (int v = t; v != s; v = parent[v]) {
            int u = parent[v];
            R[u][v] -= delta;
            R[v][u] += delta;
        }

        result.flow += delta;
        result.iterations++;

        // Зберігаємо шлях для виведення результату.
        if (savePaths) {
            vector<int> path;
            for (int v = t; v != s; v = parent[v])
                path.push_back(v + 1); // Номери вершин від 1 до 11
            path.push_back(s + 1);
            reverse(path.begin(), path.end());
            result.paths.push_back(path);
            result.increments.push_back(delta);
        }
    }

    return result;
}

Result fordFulkerson(const Matrix& C, int s, int t) {
    return maxFlow(C, s, t, false);
}

Result edmondsKarp(const Matrix& C, int s, int t) {
    return maxFlow(C, s, t, true);
}

// Середній час одного виконання за серією повторів без виведення.
double measureTime(const Matrix& C, int s, int t, bool useBFS,
                   int expectedFlow, int repetitions) {
    auto start = chrono::steady_clock::now();

    for (int i = 0; i < repetitions; i++) {
        Result r = maxFlow(C, s, t, useBFS, false);
        if (r.flow != expectedFlow)
            throw runtime_error("Помилка при повторному обчисленні.");
    }

    auto finish = chrono::steady_clock::now();
    double total = chrono::duration<double, micro>(finish - start).count();
    return total / repetitions;
}

void printResult(const string& name, const Result& r, double time,
                 int repetitions) {
    cout << "\n" << name << "\n";
    cout << "------------------------------------------\n";

    for (size_t i = 0; i < r.paths.size(); i++) {
        cout << "Шлях " << i + 1 << ": ";
        for (size_t j = 0; j < r.paths[i].size(); j++) {
            if (j > 0)
                cout << " -> ";
            cout << r.paths[i][j];
        }
        cout << "; збільшення потоку = " << r.increments[i] << " авто/год\n";
    }

    cout << "Максимальний потік: " << r.flow << " авто/год\n";
    cout << "Кількість ітерацій: " << r.iterations << "\n";
    cout << "Перевірено елементів матриці: " << r.checks << "\n";
    cout << fixed << setprecision(3)
         << "Середній час (" << repetitions << " повторів): "
         << time << " мкс\n";
}

// Формування базового графа згідно з таблицею вхідних даних.
Matrix kyivGraph() {
    Matrix C(11, vector<int>(11, 0));
    const int arcs[][3] = {
        {7, 1, 800},  {1, 7, 800},
        {1, 4, 800},  {4, 1, 800},
        {4, 9, 1200}, {9, 4, 1200},
        {9, 2, 400},  {2, 9, 400},
        {2, 3, 400},  {3, 9, 400},
        {9, 5, 400},  {5, 3, 400},
        {4, 8, 800},
        {8, 5, 1600}, {5, 8, 1600},
        {5, 10, 1600}, {10, 5, 1600},
        {3, 10, 400}, {10, 3, 400},
        {10, 6, 400}, {6, 10, 800},
        {11, 6, 400},
        {2, 11, 400}, {11, 2, 400}
    };
    for (const auto& arc : arcs)
        C[arc[0] - 1][arc[1] - 1] = arc[2];
    return C;
}

double median(vector<double> values) {
    sort(values.begin(), values.end());
    return values[values.size()/2];
}

int main() {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
#endif
    const Matrix C = kyivGraph();
    const int s = 7 - 1;
    const int repetitions = 10000;
    const int targets[]  = {11, 2, 3, 6, 10};
    const int expected[] = {400, 400, 800, 800, 800};
    ofstream file("routes_results.csv");
    if (!file) throw runtime_error("Не вдалося створити CSV.");
    file << "target;expected;FF_flow;EK_flow;FF_iter;EK_iter;FF_checks;EK_checks;FF_us;EK_us;status\n";
    cout << "Дослідження продуктивності на початковому графі Києва\n";
    cout << "11 вершин, 24 дуги, джерело 7 (КПІ).\n";
    cout << "ФФ - Форд-Фалкерсон; ЕК - Едмондс-Карп.\n\n";
    for (int i = 0; i < 5; i++) {
        int t = targets[i] - 1;
        Result ff = maxFlow(C, s, t, false, false);
        Result ek = maxFlow(C, s, t, true, false);
        bool ok = ff.flow == expected[i] && ek.flow == expected[i];
        if (!ok) throw runtime_error("Тест не пройдено.");

        // 5 серій по 10000 запусків без виведення; медіана середніх.
        vector<double> ffTimes, ekTimes;
        for (int trial = 0; trial < 5; trial++) {
            if (trial % 2 == 0) {
                ffTimes.push_back(measureTime(C,s,t,false,ff.flow,repetitions));
                ekTimes.push_back(measureTime(C,s,t,true,ek.flow,repetitions));
            } else {
                ekTimes.push_back(measureTime(C,s,t,true,ek.flow,repetitions));
                ffTimes.push_back(measureTime(C,s,t,false,ff.flow,repetitions));
            }
        }
        double ffUs = median(ffTimes), ekUs = median(ekTimes);
        cout << "7 -> " << targets[i] << ": очікувано " << expected[i]
             << "; ФФ = " << ff.flow << "; ЕК = " << ek.flow << " авто/год [OK]\n";
        cout << "  Ітерації ФФ / ЕК: " << ff.iterations << " / " << ek.iterations
             << "; перевірки: " << ff.checks << " / " << ek.checks << "\n";
        cout << fixed << setprecision(3) << "  Час ФФ / ЕК (мкс): "
             << ffUs << " / " << ekUs << "\n";
        file << targets[i] << ";" << expected[i] << ";" << ff.flow << ";" << ek.flow
             << ";" << ff.iterations << ";" << ek.iterations << ";" << ff.checks
             << ";" << ek.checks << ";" << fixed << setprecision(6)
             << ffUs << ";" << ekUs << ";OK\n";
    }
    cout << "\nУсі 5 тестів пройдено. Дані збережено у routes_results.csv.\n";
}
