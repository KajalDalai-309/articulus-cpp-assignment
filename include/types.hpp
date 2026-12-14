#pragma once

#include <string>
#include <vector>

namespace articulus {

constexpr int GRID_SIZE = 20;

struct Point2D {
    double x = 0.0;
    double y = 0.0;
};

struct GridPoint {
    int col = 0;
    int row = 0;

    bool operator==(const GridPoint& other) const {
        return col == other.col && row == other.row;
    }

    bool operator<(const GridPoint& other) const {
        if (row != other.row) {
            return row < other.row;
        }
        return col < other.col;
    }
};

struct Circle {
    Point2D center{};
    double radius = 0.0;
    bool valid = false;
};

struct Ellipse {
    Point2D center{};
    double semiMajor = 0.0;
    double semiMinor = 0.0;
    double angleRad = 0.0; // Rotation of semi-major axis in radians
    bool valid = false;
};

struct RasterizedCircleResult {
    Circle original{};
    Circle inner{};
    Circle outer{};
    std::vector<GridPoint> highlightedPoints;
};

struct FitCircleResult {
    Circle circle{};
    double rmsError = 0.0;
    bool valid = false;
    std::string errorMessage;
};

struct FitEllipseResult {
    Ellipse ellipse{};
    double rmsError = 0.0;
    bool valid = false;
    std::string errorMessage;
};

} // namespace articulus
