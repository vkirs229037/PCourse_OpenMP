#ifndef COURSE_ALGS_HPP
#define COURSE_ALGS_HPP

#include <cstddef>
#include <limits>
#include <optional>
#include <vector>

// Матрица смежности передаётся построчно, как плоский массив размера n * n:
// graph[u * n + v] — вес ребра u -> v. Для неориентированного графа матрица
// симметрична. Значение 0 означает отсутствие ребра, любое ненулевое
// значение — вес ребра.
//
// Для Беллмана-Форда матрица один раз превращается в список входящих рёбер,
// чтобы проходы релаксации не просматривали все n^2 пар вершин. Построение
// списка выполняется отдельно и в измеряемое время алгоритма не входит.

// Список входящих рёбер в виде связанных списков:
//   head[v]  - номер первого входящего ребра вершины v (kNoEdge, если рёбер нет);
//   next[e]  - следующее ребро в списке;
//   pred[e]  - начало ребра;
//   weight[e]- вес ребра.
inline constexpr std::size_t kNoEdge =
    std::numeric_limits<std::size_t>::max();

struct EdgeList {
    std::vector<std::size_t> head;
    std::vector<std::size_t> next;
    std::vector<std::size_t> pred;
    std::vector<double> weight;
};

// Обе функции возвращают длину кратчайшего пути из вершины s в вершину t
// или +inf, если пути не существует.
//
// std::nullopt возвращается, если:
//   * размер матрицы не является полным квадратом;
//   * индексы s или t выходят за допустимые границы;
//   * алгоритм неприменим к входным данным:
//       - для Дейкстры — есть рёбра с отрицательным весом;
//       - для Беллмана-Форда — достижим отрицательный цикл.

std::optional<double> dijkstra(const std::vector<double>& graph, std::size_t s,
                               std::size_t t);

// Подготовка списка входящих рёбер; время построения не входит в таймер
// алгоритма.
EdgeList build_incoming_edges(const std::vector<double>& graph, std::size_t n);

std::optional<double> bellman_ford(const EdgeList& edges, std::size_t n,
                                   std::size_t s, std::size_t t);

#endif  // COURSE_ALGS_HPP
