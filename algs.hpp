#include <vector>
#include <unistd.h>
#include <cmath>
#include <limits>
#include <omp.h>
#include <algorithm>
#include <optional>

std::optional<double> dijkstra(std::vector<double> graph, int s, int t);
std::optional<double> bellman_ford(std::vector<double> graph, int s, int t);