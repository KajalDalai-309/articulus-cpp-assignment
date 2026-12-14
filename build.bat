@echo off
setlocal
if not exist bin mkdir bin

set CXXFLAGS=-std=c++14 -O2 -Wall -Wextra -Iinclude
set GUILIBS=-mwindows -lgdiplus -lgdi32 -luser32

echo Building Problem 1: Circle Rasterization...
g++ %CXXFLAGS% src\problem1_main.cpp src\circle_rasterizer.cpp src\grid_window.cpp %GUILIBS% -o bin\problem1_circle_rasterization.exe || exit /b 1

echo Building Problem 2: Best-Fit Circle...
g++ %CXXFLAGS% src\problem2_main.cpp src\circle_fitter.cpp src\linear_algebra.cpp src\grid_window.cpp %GUILIBS% -o bin\problem2_best_fit_circle.exe || exit /b 1

echo Building Extra Credit: Best-Fit Ellipse...
g++ %CXXFLAGS% src\extra_credit_main.cpp src\ellipse_fitter.cpp src\linear_algebra.cpp src\grid_window.cpp %GUILIBS% -o bin\extra_credit_best_fit_ellipse.exe || exit /b 1

echo Building Unit Tests...
g++ %CXXFLAGS% tests\test_algorithms.cpp src\circle_rasterizer.cpp src\circle_fitter.cpp src\ellipse_fitter.cpp src\linear_algebra.cpp -o bin\test_algorithms.exe || exit /b 1

echo Running Unit Tests...
bin\test_algorithms.exe || exit /b 1

echo.
echo Build complete! Executables are in bin\:
echo   bin\problem1_circle_rasterization.exe
echo   bin\problem2_best_fit_circle.exe
echo   bin\extra_credit_best_fit_ellipse.exe
