cmake_minimum_required(VERSION 3.16)
project(Course LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# По умолчанию собираем оптимизированную версию: время выполнения —
# один из результатов лабораторной работы.
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Тип сборки" FORCE)
endif()

# Поиск библиотеки OpenMP
find_package(OpenMP REQUIRED)

add_executable(course main.cpp algs.cpp)

target_link_libraries(course PRIVATE OpenMP::OpenMP_CXX)

target_compile_options(course PRIVATE
    $<$<CXX_COMPILER_ID:GNU,Clang>:-Wall -Wextra -Wpedantic>)
