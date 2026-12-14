#pragma once

#include "types.hpp"

namespace articulus {

/**
 * Rasterizes a circle onto a gridSize x gridSize lattice of points and computes
 * the inner (lower bound) and outer (upper bound) concentric circles that bound
 * the highlighted grid points.
 *
 * @param centerGrid       Circle center in grid coordinates [0, gridSize - 1].
 * @param radiusGrid       Circle radius in grid units.
 * @param pointRadiusGrid  Visual radius of each grid dot in grid units (used to
 *                         offset inner/outer bounding circles to the dot edges).
 * @param gridSize         Grid dimension (default 20).
 */
RasterizedCircleResult rasterizeCircle(Point2D centerGrid,
                                       double radiusGrid,
                                       double pointRadiusGrid = 0.0,
                                       int gridSize = GRID_SIZE);

} // namespace articulus
