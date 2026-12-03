#include <cmath>
#include <cstddef>
#include <exception>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <iterator>
#include <optional>
#include <sstream>
#include <string>
#include <vector>

#include <omp.h>

#include "algs.hpp"

// Разобранные и проверенные аргументы командной строки.
struct Args {
    std::string algo;
    std::string filename;
    int n_threads = 0;
    std::size_t s = 0;
    std::size_t t = 0;
    std::optional<std::string> output;
};

void usage(const char* progname) {
    std::cout << "Использование:\n"
              << "  " << progname
              << " <алгоритм> <входной файл> <число потоков>"
                 " <начальная вершина> <конечная вершина> [выходной файл]\n"
              << "  <алгоритм> — dijkstra или bellman_ford\n";
}

// Целочисленный аргумент командной строки; nullopt, если строка не является
// числом целиком (например, "3x" или пустая строка).
std::optional<int> parse_int(const char* text) {
    const std::string value(text);
    std::size_t processed = 0;
    int result = 0;
    try {
        result = std::stoi(value, &processed);
    } catch (const std::exception&) {
        return std::nullopt;
    }
    if (processed != value.size()) return std::nullopt;
    return result;
}

// Разбор аргументов командной строки. При ошибке выводит диагностику
// и возвращает nullopt.
std::optional<Args> parse_argv(int argc, char** argv) {
    if (argc != 6 && argc != 7) {
        usage(argv[0]);
        std::cout << "Ошибка: неверное число аргументов\n";
        return std::nullopt;
    }

    Args args;
    args.algo = argv[1];
    if (args.algo != "dijkstra" && args.algo != "bellman_ford") {
        usage(argv[0]);
        std::cout << "Ошибка: неизвестный алгоритм " << args.algo << '\n';
        return std::nullopt;
    }
    args.filename = argv[2];

    const std::optional<int> n_threads = parse_int(argv[3]);
    if (!n_threads || *n_threads < 1) {
        std::cout << "Ошибка: число потоков должно быть положительным целым\n";
        return std::nullopt;
    }
    args.n_threads = *n_threads;

    const std::optional<int> s = parse_int(argv[4]);
    const std::optional<int> t = parse_int(argv[5]);
    if (!s || !t) {
        std::cout << "Ошибка: начальная и конечная вершины должны быть целыми\n";
        return std::nullopt;
    }
    if (*s < 0 || *t < 0) {
        std::cout << "Ошибка: номера вершин не могут быть отрицательными\n";
        return std::nullopt;
    }
    args.s = static_cast<std::size_t>(*s);
    args.t = static_cast<std::size_t>(*t);

    if (argc == 7) args.output = argv[6];
    return args;
}

// Чтение матрицы смежности из файла. Числа разделены пробельными
// символами (пробелы, переводы строк, табуляции). Запятые также
// заменяются на пробелы — на случай старых входных файлов.
std::optional<std::vector<double>> read_matrix(const std::string& filename) {
    std::ifstream input(filename);
    if (!input.good()) return std::nullopt;

    std::string content((std::istreambuf_iterator<char>(input)),
                        std::istreambuf_iterator<char>());
    for (char& c : content) {
        if (c == ',') c = ' ';
    }

    std::istringstream stream(content);
    std::vector<double> values;
    double value = 0.0;
    while (stream >> value) values.push_back(value);

    // Цикл прервался не на конце файла — в файле есть посторонние символы.
    if (!stream.eof()) return std::nullopt;
    if (values.empty()) return std::nullopt;
    return values;
}

// Печать результата и времени выполнения.
// Формат вывода: алгоритм, значение, время — по строке на элемент.
void print_result(const std::string& algo, double distance, double elapsed) {
    std::cout << algo << '\n';
    std::cout << std::setprecision(15) << distance << '\n';
    std::cout << "Время выполнения (с):\n";
    std::cout << std::setprecision(9) << elapsed << '\n';
}

int main(int argc, char** argv) {
    const std::optional<Args> args = parse_argv(argc, argv);
    if (!args) return 1;

    const std::optional<std::vector<double>> graph = read_matrix(args->filename);
    if (!graph) {
        std::cout << "Ошибка: файл " << args->filename
                  << " не может быть прочитан как матрица смежности\n";
        return 1;
    }

    const double root = std::sqrt(graph->size());
    const std::size_t n = static_cast<std::size_t>(std::llround(root));
    if (n == 0 || n * n != graph->size()) {
        std::cout << "Ошибка: число элементов матрицы (" << graph->size()
                  << ") не является полным квадратом\n";
        return 1;
    }
    if (args->s >= n || args->t >= n) {
        std::cout << "Ошибка: вершины должны принадлежать диапазону [0, "
                  << n - 1 << "]\n";
        return 1;
    }

    omp_set_dynamic(0);
    omp_set_num_threads(args->n_threads);

    // Список рёбер для Беллмана-Форда строится до таймера: измеряется
    // только время проходов релаксации, как и в FPTL-версии.
    EdgeList edges;
    if (args->algo == "bellman_ford") {
        edges = build_incoming_edges(*graph, n);
    }

    const auto start = omp_get_wtime();
    const std::optional<double> distance =
        (args->algo == "dijkstra")
            ? dijkstra(*graph, args->s, args->t)
            : bellman_ford(edges, n, args->s, args->t);
    const double elapsed = omp_get_wtime() - start;

    if (!distance) {
        std::cout << "Ошибка: алгоритм не применим к входным данным "
                     "(отрицательные веса или отрицательный цикл)\n";
        return 2;
    }

    print_result(args->algo, *distance, elapsed);

    if (args->output) {
        std::ofstream output(*args->output);
        if (!output.good()) {
            std::cout << "Ошибка: файл для вывода " << *args->output
                      << " не может быть открыт\n";
            return 3;
        }
        output << std::setprecision(15) << *distance << '\n';
    }

    return 0;
}
