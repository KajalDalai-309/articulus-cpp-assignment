#pragma once

#include "types.hpp"
#include <vector>

namespace articulus {

/**
 * Fits a 2D ellipse to N points using the numerically stable Halir-Flusser
 * direct least-squares conic fitting algorithm (guaranteed ellipse constraint:
 * 4*A*C - B^2 > 0), with centroid-centering and isotropic scaling.
 */
FitEllipseResult fitBestEllipse(const std::vector<Point2D>& points);

/**
 * Evaluates the shortest geometric distance approximation / radial distance
 * from a point to an ellipse (used for RMS error reporting).
 */
double pointToEllipseDistance(const Point2D& p, const Ellipse& e);

} // namespace articulus
