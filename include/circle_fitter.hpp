#pragma once

#include "types.hpp"
#include <vector>

namespace articulus {

/**
 * Fits a circle to N 2D points using linear least squares:
 *   (x - a)^2 + (y - b)^2 = r^2  =>  2*a*x + 2*b*y + c = x^2 + y^2
 * where c = r^2 - a^2 - b^2.
 * Coordinates are centroid-centered internally for numerical stability.
 */
FitCircleResult fitBestCircle(const std::vector<Point2D>& points);

} // namespace articulus
