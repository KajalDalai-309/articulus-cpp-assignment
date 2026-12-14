#include "circle_rasterizer.hpp"

#include <algorithm>
#include <cmath>
#include <limits>
#include <set>

namespace articulus {

RasterizedCircleResult rasterizeCircle(Point2D centerGrid,
                                       double radiusGrid,
                                       double pointRadiusGrid,
                                       int gridSize) {
    RasterizedCircleResult result;
    result.original.center = centerGrid;
    result.original.radius = radiusGrid;
    result.original.valid = (radiusGrid > 1e-6);

    if (!result.original.valid || gridSize <= 0) {
        return result;
    }

    std::set<GridPoint> selected;

    auto addIfInGrid = [&](int col, int row) {
        if (col >= 0 && col < gridSize && row >= 0 && row < gridSize) {
            selected.insert(GridPoint{col, row});
        }
    };

    // Sweep columns for the top/bottom octants (|dx| <= |dy|)
    for (int col = 0; col < gridSize; ++col) {
        double dx = static_cast<double>(col) - centerGrid.x;
        if (std::abs(dx) <= radiusGrid) {
            double dy = std::sqrt(std::max(0.0, radiusGrid * radiusGrid - dx * dx));
            if (std::abs(dx) <= dy + 1e-9) {
                int rowTop = static_cast<int>(std::lround(centerGrid.y - dy));
                int rowBot = static_cast<int>(std::lround(centerGrid.y + dy));
                addIfInGrid(col, rowTop);
                addIfInGrid(col, rowBot);
            }
        }
    }

    // Sweep rows for the left/right octants (|dy| <= |dx|)
    for (int row = 0; row < gridSize; ++row) {
        double dy = static_cast<double>(row) - centerGrid.y;
        if (std::abs(dy) <= radiusGrid) {
            double dx = std::sqrt(std::max(0.0, radiusGrid * radiusGrid - dy * dy));
            if (std::abs(dy) <= dx + 1e-9) {
                int colLeft = static_cast<int>(std::lround(centerGrid.x - dx));
                int colRight = static_cast<int>(std::lround(centerGrid.x + dx));
                addIfInGrid(colLeft, row);
                addIfInGrid(colRight, row);
            }
        }
    }

    result.highlightedPoints.assign(selected.begin(), selected.end());

    if (!result.highlightedPoints.empty()) {
        double minDist = std::numeric_limits<double>::infinity();
        double maxDist = 0.0;

        for (const GridPoint& pt : result.highlightedPoints) {
            double d = std::hypot(static_cast<double>(pt.col) - centerGrid.x,
                                  static_cast<double>(pt.row) - centerGrid.y);
            minDist = std::min(minDist, d);
            maxDist = std::max(maxDist, d);
        }

        // Bound the highlighted grid-point circles tightly from inside and outside
        // (matching StackOverflow #36948761: lower bound = d_min - r, upper bound = d_max + r).
        double dotR = std::max(0.0, pointRadiusGrid);
        result.inner.center = centerGrid;
        result.inner.radius = std::max(0.0, minDist - dotR);
        result.inner.valid = true;

        result.outer.center = centerGrid;
        result.outer.radius = maxDist + dotR;
        result.outer.valid = true;
    }

    return result;
}

} // namespace articulus
