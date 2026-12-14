#include "circle_fitter.hpp"
#include "linear_algebra.hpp"

#include <cmath>

namespace articulus {

FitCircleResult fitBestCircle(const std::vector<Point2D>& points) {
    FitCircleResult res;
    if (points.size() < 3) {
        res.errorMessage = "Select at least 3 non-collinear points to fit a circle.";
        return res;
    }

    // Center coordinates at the centroid for numerical conditioning.
    double mx = 0.0;
    double my = 0.0;
    for (const Point2D& p : points) {
        mx += p.x;
        my += p.y;
    }
    const double n = static_cast<double>(points.size());
    mx /= n;
    my /= n;

    // Linear least squares (Thomas Deegan):
    //   (u - a)^2 + (v - b)^2 = r^2
    //   2*u*a + 2*v*b + c = u^2 + v^2, where c = r^2 - a^2 - b^2
    linalg::Mat3 ATA{};
    linalg::Vec3 ATy{};

    for (const Point2D& p : points) {
        double u = p.x - mx;
        double v = p.y - my;
        double y = u * u + v * v;
        double row[3] = {2.0 * u, 2.0 * v, 1.0};

        for (int i = 0; i < 3; ++i) {
            ATy[i] += row[i] * y;
            for (int j = 0; j < 3; ++j) {
                ATA[i][j] += row[i] * row[j];
            }
        }
    }

    linalg::Vec3 sol{};
    if (!linalg::solve3x3(ATA, ATy, sol, 1e-10)) {
        res.errorMessage = "Points are collinear or degenerate; cannot fit a unique circle.";
        return res;
    }

    double a = sol[0];
    double b = sol[1];
    double c = sol[2];
    double rSq = a * a + b * b + c;
    if (rSq <= 1e-12) {
        res.errorMessage = "Fitted circle has zero radius; check selected points.";
        return res;
    }

    res.circle.center = Point2D{a + mx, b + my};
    res.circle.radius = std::sqrt(rSq);
    res.circle.valid = true;
    res.valid = true;

    double sumSqErr = 0.0;
    for (const Point2D& p : points) {
        double d = std::hypot(p.x - res.circle.center.x, p.y - res.circle.center.y);
        double err = d - res.circle.radius;
        sumSqErr += err * err;
    }
    res.rmsError = std::sqrt(sumSqErr / n);

    return res;
}

} // namespace articulus
