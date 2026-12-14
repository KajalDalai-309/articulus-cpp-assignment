#include "circle_fitter.hpp"
#include "circle_rasterizer.hpp"
#include "ellipse_fitter.hpp"

#include <cassert>
#include <cmath>
#include <iostream>
#include <vector>

using namespace articulus;

namespace {

constexpr double kPi = 3.14159265358979323846;

bool approxEqual(double a, double b, double tol = 1e-6) {
    return std::abs(a - b) <= tol;
}

void testCircleRasterization() {
    const double dotR = 0.2;
    auto res = rasterizeCircle(Point2D{9.0, 9.0}, 5.0, dotR, 20);

    assert(res.original.valid);
    assert(res.inner.valid);
    assert(res.outer.valid);
    assert(!res.highlightedPoints.empty());

    // Inner and outer circles must tightly bound every highlighted grid dot.
    for (const GridPoint& pt : res.highlightedPoints) {
        double d = std::hypot(pt.col - 9.0, pt.row - 9.0);
        assert(d - dotR >= res.inner.radius - 1e-9);
        assert(d + dotR <= res.outer.radius + 1e-9);
        assert(std::abs(d - 5.0) <= 0.71);
    }

    // Check classic cardinal points (9,14), (9,4), (14,9), (4,9) are included.
    auto hasPoint = [&](int c, int r) {
        for (const GridPoint& pt : res.highlightedPoints) {
            if (pt.col == c && pt.row == r) return true;
        }
        return false;
    };
    assert(hasPoint(9, 14));
    assert(hasPoint(9, 4));
    assert(hasPoint(14, 9));
    assert(hasPoint(4, 9));

    // Check non-integer center & radius also works cleanly.
    auto res2 = rasterizeCircle(Point2D{9.5, 9.5}, 4.3, dotR, 20);
    assert(res2.original.valid && !res2.highlightedPoints.empty());
    assert(res2.inner.radius < res2.original.radius);
    assert(res2.outer.radius > res2.original.radius);

    // Zero radius should produce invalid result.
    auto resZero = rasterizeCircle(Point2D{5.0, 5.0}, 0.0, dotR, 20);
    assert(!resZero.original.valid);
    assert(resZero.highlightedPoints.empty());

    std::cout << "[PASS] testCircleRasterization (" << res.highlightedPoints.size()
              << " highlighted points for R=5)\n";
}

void testBestFitCircle() {
    // 1. Exact circle points
    std::vector<Point2D> exactPts;
    const double cx = 9.5, cy = 10.2, r = 5.7;
    for (int i = 0; i < 12; ++i) {
        double a = 2.0 * kPi * i / 12.0;
        exactPts.push_back(Point2D{cx + r * std::cos(a), cy + r * std::sin(a)});
    }
    auto res = fitBestCircle(exactPts);
    assert(res.valid);
    assert(approxEqual(res.circle.center.x, cx, 1e-6));
    assert(approxEqual(res.circle.center.y, cy, 1e-6));
    assert(approxEqual(res.circle.radius, r, 1e-6));
    assert(res.rmsError < 1e-9);

    // 2. Too few points
    auto resFew = fitBestCircle({{1, 2}, {3, 4}});
    assert(!resFew.valid);

    // 3. Collinear points
    auto resCollinear = fitBestCircle({{1, 1}, {2, 2}, {3, 3}, {4, 4}});
    assert(!resCollinear.valid);

    std::cout << "[PASS] testBestFitCircle\n";
}

void testBestFitEllipse() {
    // 1. Axis-aligned ellipse
    {
        std::vector<Point2D> pts;
        const double cx = 10.0, cy = 9.0, a = 6.0, b = 3.0;
        for (int i = 0; i < 16; ++i) {
            double t = 2.0 * kPi * i / 16.0;
            pts.push_back(Point2D{cx + a * std::cos(t), cy + b * std::sin(t)});
        }
        auto res = fitBestEllipse(pts);
        assert(res.valid);
        assert(approxEqual(res.ellipse.center.x, cx, 1e-5));
        assert(approxEqual(res.ellipse.center.y, cy, 1e-5));
        assert(approxEqual(res.ellipse.semiMajor, a, 1e-5));
        assert(approxEqual(res.ellipse.semiMinor, b, 1e-5));
        assert(approxEqual(std::abs(res.ellipse.angleRad), 0.0, 1e-5));
        assert(res.rmsError < 1e-6);
    }

    // 2. Vertical ellipse (semi-major along y, angle = +-pi/2)
    {
        std::vector<Point2D> pts;
        const double cx = 8.0, cy = 11.0, a = 5.5, b = 2.5;
        for (int i = 0; i < 14; ++i) {
            double t = 2.0 * kPi * i / 14.0;
            pts.push_back(Point2D{cx + b * std::cos(t), cy + a * std::sin(t)});
        }
        auto res = fitBestEllipse(pts);
        assert(res.valid);
        assert(approxEqual(res.ellipse.center.x, cx, 1e-5));
        assert(approxEqual(res.ellipse.center.y, cy, 1e-5));
        assert(approxEqual(res.ellipse.semiMajor, a, 1e-5));
        assert(approxEqual(res.ellipse.semiMinor, b, 1e-5));
        assert(approxEqual(std::abs(res.ellipse.angleRad), 0.5 * kPi, 1e-5));
    }

    // 3. Rotated ellipse (35 degrees) passing near (0,0) to verify translation invariance
    {
        std::vector<Point2D> pts;
        const double cx = 5.0, cy = 4.0, a = 5.0, b = 2.2, theta = 35.0 * kPi / 180.0;
        double ct = std::cos(theta), st = std::sin(theta);
        for (int i = 0; i < 18; ++i) {
            double t = 2.0 * kPi * i / 18.0;
            double lx = a * std::cos(t);
            double ly = b * std::sin(t);
            pts.push_back(Point2D{cx + lx * ct - ly * st, cy + lx * st + ly * ct});
        }
        auto res = fitBestEllipse(pts);
        assert(res.valid);
        assert(approxEqual(res.ellipse.center.x, cx, 1e-5));
        assert(approxEqual(res.ellipse.center.y, cy, 1e-5));
        assert(approxEqual(res.ellipse.semiMajor, a, 1e-5));
        assert(approxEqual(res.ellipse.semiMinor, b, 1e-5));
        assert(approxEqual(res.ellipse.angleRad, theta, 1e-5));
        assert(res.rmsError < 1e-6);
    }

    // 4. Degenerate cases
    assert(!fitBestEllipse({{1, 1}, {2, 2}, {3, 1}, {4, 2}}).valid); // < 5 points
    assert(!fitBestEllipse({{0, 0}, {1, 1}, {2, 2}, {3, 3}, {4, 4}, {5, 5}}).valid); // collinear

    std::cout << "[PASS] testBestFitEllipse\n";
}

} // namespace

int main() {
    testCircleRasterization();
    testBestFitCircle();
    testBestFitEllipse();
    std::cout << "All algorithm tests passed!\n";
    return 0;
}
