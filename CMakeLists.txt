cmake_minimum_required(VERSION 3.14)
project(articulus_cpp_assignment LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 14)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_library(articulus_core STATIC
    src/linear_algebra.cpp
    src/circle_rasterizer.cpp
    src/circle_fitter.cpp
    src/ellipse_fitter.cpp
)
target_include_directories(articulus_core PUBLIC include)

if(WIN32)
    add_executable(problem1_circle_rasterization WIN32
        src/problem1_main.cpp
        src/grid_window.cpp
    )
    target_link_libraries(problem1_circle_rasterization PRIVATE articulus_core gdiplus gdi32 user32)

    add_executable(problem2_best_fit_circle WIN32
        src/problem2_main.cpp
        src/grid_window.cpp
    )
    target_link_libraries(problem2_best_fit_circle PRIVATE articulus_core gdiplus gdi32 user32)

    add_executable(extra_credit_best_fit_ellipse WIN32
        src/extra_credit_main.cpp
        src/grid_window.cpp
    )
    target_link_libraries(extra_credit_best_fit_ellipse PRIVATE articulus_core gdiplus gdi32 user32)
endif()

enable_testing()
add_executable(test_algorithms tests/test_algorithms.cpp)
target_link_libraries(test_algorithms PRIVATE articulus_core)
add_test(NAME AlgorithmTests COMMAND test_algorithms)
