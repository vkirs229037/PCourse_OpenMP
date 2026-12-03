#include "algs.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <vector>

#include <omp.h>

constexpr double INF = std::numeric_limits<double>::infinity();

// Проверка размеров матрицы и границ искомой пары вершин.
// has_negative устанавливается в true, если в графе есть отрицательные веса.
bool check_input(const std::vector<double>& graph, std::size_t s,
                 std::size_t t, std::size_t& n, bool& has_negative) {
    if (graph.empty()) return false;

    const double root = std::sqrt(graph.size());
    n = static_cast<std::size_t>(std::llround(root));
    if (n == 0 || n * n != graph.size()) return false;
    if (s >= n || t >= n) return false;

    has_negative = false;
    for (const double w : graph) {
        if (w < 0.0) {
            has_negative = true;
            break;
        }
    }
    return true;
}

// Параллельный алгоритм Дейкстры для поиска расстояния между парой вершин.
//
// Распараллелены две операции, дающие основную долю работы:
//   1) поиск непосещённой вершины с минимальным расстоянием — каждый поток
//      ищет минимум в своём блоке, затем минимумы потоков сводятся
//      последовательно;
//   2) релаксация рёбер выбранной вершины — выполняется параллельно по
//      столбцам строки матрицы смежности.
// Сама последовательность извлечения вершин остаётся последовательной:
// такова природа алгоритма Дейкстры.
std::optional<double> dijkstra(std::vector<double> graph, std::size_t s,
                               std::size_t t) {
    std::size_t n = 0;
    bool has_negative = false;
    if (!check_input(graph, s, t, n, has_negative)) return std::nullopt;
    // Корректность Дейкстры гарантируется только при неотрицательных весах.
    if (has_negative) return std::nullopt;

    std::vector<double> dist(n, INF);
    // vector<char>, а не vector<bool>: отдельные байты можно безопасно читать
    // из разных потоков без гонок на битовых словах.
    std::vector<char> visited(n, 0);
    dist[s] = 0.0;

    const int max_threads = std::max(1, omp_get_max_threads());
    std::vector<double> block_best(max_threads, INF);
    std::vector<std::size_t> block_vertex(max_threads, n);

    for (std::size_t step = 0; step < n; ++step) {
        // Сброс результатов предыдущего шага: параллельная область может
        // использовать меньше потоков, чем max_threads.
        std::fill(block_best.begin(), block_best.end(), INF);
        std::fill(block_vertex.begin(), block_vertex.end(), n);

        #pragma omp parallel num_threads(max_threads)
        {
            const int tid = omp_get_thread_num();
            double best = INF;
            std::size_t best_vertex = n;

            #pragma omp for schedule(static) nowait
            for (std::size_t v = 0; v < n; ++v) {
                if (!visited[v] && dist[v] < best) {
                    best = dist[v];
                    best_vertex = v;
                }
            }

            block_best[tid] = best;
            block_vertex[tid] = best_vertex;
        }

        // Последовательное сведение минимумов потоков.
        // Блоки идут в порядке номеров потоков, поэтому при равных расстояниях
        // выбирается вершина с наименьшим индексом — результат детерминирован.
        double min_dist = INF;
        std::size_t u = n;
        for (int tid = 0; tid < max_threads; ++tid) {
            if (block_vertex[tid] != n && block_best[tid] < min_dist) {
                min_dist = block_best[tid];
                u = block_vertex[tid];
            }
        }

        // Все оставшиеся вершины недостижимы.
        if (u == n) break;
        visited[u] = 1;
        // Расстояние до t окончательно: вершины выбираются по возрастанию dist.
        if (u == t) break;

        // Строка u матрицы смежности: рёбра u -> v с весами row[v].
        const double* row = graph.data() + u * n;
        const double dist_u = dist[u];

        #pragma omp parallel for schedule(static)
        for (std::size_t v = 0; v < n; ++v) {
            const double w = row[v];
            // 0 — ребра нет; отрицательных весов здесь быть не может.
            if (w <= 0.0 || visited[v]) continue;
            const double candidate = dist_u + w;
            if (candidate < dist[v]) dist[v] = candidate;
        }
    }

    return dist[t];
}

// Параллельный алгоритм Беллмана-Форда для неориентированного графа.
//
// Матрица смежности неориентированного графа симметрична, поэтому веса рёбер,
// инцидентных вершине v, лежат в строке v: graph[v * n + from] — вес ребра
// {v, from}. Благодаря этому строка читается подряд и транспонирование
// матрицы не требуется.
//
// Выполняется не более n проходов релаксации: n - 1 проходов достаточно для
// кратчайших простых путей, а n-й нужен только для обнаружения отрицательного
// цикла. На каждом проходе новые расстояния считаются в отдельный массив
// (двойная буферизация), поэтому вершины можно обрабатывать параллельно без
// гонок: каждая вершина v читает неизменяемый массив dist предыдущего прохода
// и пишет только в next[v].
std::optional<double> bellman_ford(std::vector<double> graph, std::size_t s,
                                   std::size_t t) {
    std::size_t n = 0;
    bool has_negative = false;
    if (!check_input(graph, s, t, n, has_negative)) return std::nullopt;
    (void)has_negative;

    std::vector<double> dist(n, INF);
    std::vector<double> next(n, INF);
    dist[s] = 0.0;

    for (std::size_t pass = 0; pass < n; ++pass) {
        std::size_t changes = 0;
        #pragma omp parallel for schedule(static) reduction(+ : changes)
        for (std::size_t v = 0; v < n; ++v) {
            double best = dist[v];
            for (std::size_t from = 0; from < n; ++from) {
                const double w = graph[v * n + from];  // ребро {v, from}
                if (w == 0.0) continue;  // ребра {v, from} нет
                if (dist[from] == INF) continue;
                const double candidate = dist[from] + w;
                if (candidate < best) best = candidate;
            }
            next[v] = best;
            if (best < dist[v]) ++changes;
        }
        dist.swap(next);

        // Ни одно расстояние не изменилось — дальше релаксировать нечего.
        if (changes == 0) break;
        // Улучшения на n-м проходе возможны только при отрицательном цикле.
        if (pass + 1 == n) return std::nullopt;
    }

    return dist[t];
}
