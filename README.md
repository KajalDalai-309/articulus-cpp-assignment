# Articulus – Software Engineer (C++) Assignment

Interactive Win32 + GDI+ C++14 implementations for all three tasks of the Articulus assignment, with zero external dependencies beyond the standard Windows SDK / MinGW.

## Implemented Tasks

### 1. Problem 1 – Circle Rasterization (`bin/problem1_circle_rasterization.exe`)
- Displays a `20 × 20` grid of gray points (`0..19` coordinates).
- **Click and drag** with the left mouse button to draw a circle (center at mouse-down, radius controlled by drag).
- Highlights the grid points that best represent the circle using an octant-balanced column/row rounding sweep (generalized Midpoint Circle rasterization supporting arbitrary continuous center and radius).
- Computes and draws the **original** circle (solid blue), **inner (lower bound)** circle (dashed green), and **outer (upper bound)** circle (dashed red) tightly bounding the highlighted grid-point dots (`R_in = max(0, min(d_i) - r_dot)`, `R_out = max(d_i) + r_dot`).
- Automatically **resets** the previous result as soon as a new circle is drawn (also supports `C` or right-click to clear).

### 2. Problem 2 – Best-Fit Circle (`bin/problem2_best_fit_circle.exe`)
- Displays a `20 × 20` grid of gray points.
- **Left-click** any grid point to select or deselect it.
- Press **`G`** (or click `Fit (G)`) to calculate and display the least-squares best-fit circle (`2*a*x + 2*b*y + c = x^2 + y^2`, centroid-centered for numerical stability) along with its center and RMS radial error.
- Press **`C`** (or click `Reset (C)`) to clear the grid.
- Handles edge cases gracefully (fewer than 3 points or collinear points).

### 3. Extra Credit – Best-Fit Ellipse (`bin/extra_credit_best_fit_ellipse.exe`)
- Extends Problem 2 on the same interactive `20 × 20` grid.
- **Left-click** grid points to select/deselect, press **`G`** to fit and draw the rotated best-fit ellipse, and press **`C`** to reset.
- Uses the numerically stable **Halíř–Flusser (1998)** direct least-squares ellipse fitting algorithm with centroid-centering and isotropic scaling, guaranteeing `4AC - B² > 0` (always a valid ellipse when points are non-degenerate).

## Project Structure

```text
articulus-cpp-assignment/
├── include/
│   ├── types.hpp              # Shared geometry & result structs
│   ├── linear_algebra.hpp     # 3x3 solver, inverse, and real 3x3 eigensolver
│   ├── circle_rasterizer.hpp  # Problem 1 algorithm
│   ├── circle_fitter.hpp      # Problem 2 algorithm
│   ├── ellipse_fitter.hpp     # Extra Credit algorithm
│   └── grid_window.hpp        # Double-buffered Win32 + GDI+ 20x20 grid UI
├── src/
│   ├── linear_algebra.cpp
│   ├── circle_rasterizer.cpp
│   ├── circle_fitter.cpp
│   ├── ellipse_fitter.cpp
│   ├── grid_window.cpp
│   ├── problem1_main.cpp
│   ├── problem2_main.cpp
│   └── extra_credit_main.cpp
├── tests/
│   └── test_algorithms.cpp    # Unit tests for all three algorithms
├── Makefile                   # MinGW build file (mingw32-make)
├── build.bat                  # One-step Windows MinGW build & test script
└── CMakeLists.txt             # Optional CMake configuration
```

## Build & Run (Windows MinGW)

```bat
build.bat
```

Or with `mingw32-make`:

```bat
mingw32-make
mingw32-make test
```

Then run any of the generated GUI apps:
- `bin\problem1_circle_rasterization.exe`
- `bin\problem2_best_fit_circle.exe`
- `bin\extra_credit_best_fit_ellipse.exe`
