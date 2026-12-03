#include <iostream>
#include <fstream>
#include <iterator>
#include <vector>
#include <string>
#include "algs.hpp"
#include "omp.h"

void usage(char* progname) {
    std::cout << "Использование:" << std::endl;
    std::cout << progname << " <алгоритм>" << " <входной файл>" << " <начальная вершина> " << " <конечная вершина> " << " <число потоков>" << std::endl;
}

// Парсировка аргументов командной строки
std::vector<std::string> parse_argv(int argc, char** argv) {
    std::vector<std::string> result = {};
    // Проверка числа аргументов
    if (argc != 6) {
        usage(argv[0]);
        std::cout << "Ошибка: недостаточно аргументов" << std::endl;
        return result;
    }
    std::string algo = argv[1];
    std::string filename = argv[2];
    // Проверка на то, что был задан существующий алгоритм
    if (!(algo == "dijkstra" || algo == "bellman_ford")) {
        usage(argv[0]);
        std::cout << "Ошибка: неизвестный алгоритм " << algo << std::endl;
        return result;
    }
    // Проверка на существование доступа к входному файлу
    std::ifstream file(filename.c_str());
    if (!file.good()) {
        usage(argv[0]);
        std::cout << "Ошибка: файл " << filename << " не может быть открыт" << std::endl;
        return result; 
    }
    try {
        int n_threads = std::atoi(argv[3]);
    }
    catch (std::exception const& e) {
        std::cout << "Ошибка: число потоков не могло быть прочтено.\n" << e.what() << std::endl;
        return result;
    }
    try {
        int s = std::atoi(argv[4]);
        int t = std::atoi(argv[5]);
    }
    catch (std::exception const& e) {
        std::cout << "Ошибка: начальная или конечная вершина не могли быть прочтены.\n" << e.what() << std::endl;
        return result;
    }
    result.push_back(algo);
    result.push_back(filename);
    result.push_back(argv[3]);
    result.push_back(argv[4]);
    result.push_back(argv[5]);
    return result;
}

// Выполнение алгоритма, запись результата, вывод времени работы
bool execute(
    // Тип функции
    std::optional<double> (*func)(std::vector<double>, int, int),
    // Сама матрица графа
    std::vector<double> graph,
    // Название алгоритма и входного файла 
    std::string algo, std::string filename,
    // Начальная и конечная вершины
    int s, int t) {
        double start = omp_get_wtime();
        auto result = func(graph, s, t);
        double end = omp_get_wtime();

        if (!result.has_value()) {
            std::cout << "Ошибка: Алгоритм не мог быть выполнен" << std::endl;
            return false;
        }

        std::cout << "Результат:" << std::endl; 
        std::cout << result.value() << std::endl;
        std::cout << "Время выполнения (с):" << std::endl;
        std::cout << end - start << std::endl;

        std::string outfilename = algo + "_" + filename + ".txt";
        std::ofstream outfile(outfilename);
        if (!outfile.good()) {
            std::cout << "Ошибка: файл для вывода " << outfilename << " не мог быть открыть" << std::endl;
            return false;
        }
        
        outfile << result.value() << std::endl;
        outfile.close();
        return true;
    }

int main(int argc, char** argv) {
    std::vector args = parse_argv(argc, argv);
    if (args.empty()) return 1;

    std::ifstream infile(args[1]);
    std::istream_iterator<double> start(infile), end;
    std::vector<double> graph(start, end);

    // for (auto el : graph) {
    //     std::cout << el << " " << std::endl;
    // }

    auto algo = args[0];
    auto fname = args[1];
    int n_threads = std::atoi(args[2].c_str());
    omp_set_num_threads(n_threads);
    int s = std::atoi(args[3].c_str());
    int t = std::atoi(args[4].c_str());

    bool result;
    if (args[0] == "dijkstra") {
        std::cout << "dijkstra" << std::endl;
        result = execute(dijkstra, graph, fname, algo, s, t);
    }
    else if (args[0] == "bellman_ford")
    {
        std::cout << "bellman_ford" << std::endl;
        result = execute(bellman_ford, graph, fname, algo, s, t);
    }
    
    if (!result) {
        return 2;
    }
    return 0;
}
