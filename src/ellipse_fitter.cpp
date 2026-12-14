#include "ellipse_fitter.hpp"
#include "linear_algebra.hpp"

#include <algorithm>
#include <cmath>
#include <limits>

namespace articulus {

namespace {
constexpr double kPi = 3.14159265358979323846;
}

double pointToEllipseDistance(const Point2D& p, const Ellipse& e) {
    if (!e.valid || e.semiMajor <= 0.0 || e.semiMinor <= 0.0) {
        return 0.0;
    }
    // Transform point into ellipse's local frame (major axis along +x).
    double dx = p.x - e.center.x;
    double dy = p.y - e.center.y;
    double c = std::cos(e.angleRad);
    double s = std::sin(e.angleRad);
    double px = std::abs(c * dx + s * dy);
    double py = std::abs(-s * dx + c * dy);

    double a = e.semiMajor;
    double b = e.semiMinor;

    // Iterative closest-point projection on the first-quadrant ellipse arc.
    double t = std::atan2(a * py, b * px);
    if (px == 0.0 && py == 0.0) {
        return std::min(a, b);
    }

    for (int iter = 0; iter < 12; ++iter) {
        double ct = std::cos(t);
        double st = std::sin(t);
        double ex = a * ct;
        double ey = b * st;
        // f(t) = (ex - px)*(-a*st) + (ey - py)*(b*ct) = 0
        double f = -(ex - px) * a * st + (ey - py) * b * ct;
        double df = a * a * st * st - (ex - px) * a * ct + b * b * ct * ct - (ey - py) * b * st;
        if (std::abs(df) < 1e-14) {
            break;
        }
        double dt = f / df;
        t = std::max(0.0, std::min(0.5 * kPi, t - dt));
        if (std::abs(dt) < 1e-11) {
            break;
        }
    }

    double qx = a * std::cos(t);
    double qy = b * std::sin(t);
    return std::hypot(px - qx, py - qy);
}

FitEllipseResult fitBestEllipse(const std::vector<Point2D>& points) {
    FitEllipseResult res;
    if (points.size() < 5) {
        res.errorMessage = "Select at least 5 non-collinear points to fit an ellipse.";
        return res;
    }

    const double n = static_cast<double>(points.size());
    double mx = 0.0;
    double my = 0.0;
    for (const Point2D& p : points) {
        mx += p.x;
        my += p.y;
    }
    mx /= n;
    my /= n;

    double maxRadius = 0.0;
    for (const Point2D& p : points) {
        maxRadius = std::max(maxRadius, std::hypot(p.x - mx, p.y - my));
    }
    if (maxRadius < 1e-9) {
        res.errorMessage = "Points are identical; cannot fit an ellipse.";
        return res;
    }
    const double scale = maxRadius;

    // Halir-Flusser (1998) Direct Least Squares Ellipse Fitting:
    //   D1 = [u^2, u*v, v^2], D2 = [u, v, 1]
    linalg::Mat3 S1{};
    linalg::Mat3 S2{};
    linalg::Mat3 S3{};

    for (const Point2D& p : points) {
        double u = (p.x - mx) / scale;
        double v = (p.y - my) / scale;
        double d1[3] = {u * u, u * v, v * v};
        double d2[3] = {u, v, 1.0};

        for (int i = 0; i < 3; ++i) {
            for (int j = 0; j < 3; ++j) {
                S1[i][j] += d1[i] * d1[j];
                S2[i][j] += d1[i] * d2[j];
                S3[i][j] += d2[i] * d2[j];
            }
        }
    }

    linalg::Mat3 invS3{};
    if (!linalg::invert3x3(S3, invS3, 1e-12)) {
        res.errorMessage = "Points are collinear; cannot fit an ellipse.";
        return res;
    }

    // S2^T
    linalg::Mat3 S2T{};
    for (int i = 0; i < 3; ++i) {
        for (int j = 0; j < 3; ++j) {
            S2T[i][j] = S2[j][i];
        }
    }

    // T = -inv(S3) * S2^T
    linalg::Mat3 invS3_S2T = linalg::multiply3x3(invS3, S2T);
    linalg::Mat3 T{};
    for (int i = 0; i < 3; ++i) {
        for (int j = 0; j < 3; ++j) {
            T[i][j] = -invS3_S2T[i][j];
        }
    }

    // P = S1 + S2 * T
    linalg::Mat3 S2T_mul = linalg::multiply3x3(S2, T);
    linalg::Mat3 P{};
    for (int i = 0; i < 3; ++i) {
        for (int j = 0; j < 3; ++j) {
            P[i][j] = S1[i][j] + S2T_mul[i][j];
        }
    }

    // M = inv(C1) * P, where inv(C1) = [[0, 0, 0.5], [0, -1, 0], [0.5, 0, 0]]
    linalg::Mat3 M{};
    for (int j = 0; j < 3; ++j) {
        M[0][j] = 0.5 * P[2][j];
        M[1][j] = -P[1][j];
        M[2][j] = 0.5 * P[0][j];
    }

    std::vector<double> eigenvalues;
    std::vector<linalg::Vec3> eigenvectors;
    linalg::realEigen3x3(M, eigenvalues, eigenvectors);

    bool found = false;
    double bestScore = std::numeric_limits<double>::infinity();
    linalg::Vec3 bestA1{};

    for (size_t idx = 0; idx < eigenvectors.size(); ++idx) {
        const linalg::Vec3& a1 = eigenvectors[idx];
        double cond = 4.0 * a1[0] * a1[2] - a1[1] * a1[1];
        if (cond > 1e-12) {
            linalg::Vec3 Pa1 = linalg::multiplyMatVec3(P, a1);
            double quadErr = a1[0] * Pa1[0] + a1[1] * Pa1[1] + a1[2] * Pa1[2];
            double score = quadErr / cond;
            if (!found || score < bestScore) {
                found = true;
                bestScore = score;
                bestA1 = a1;
            }
        }
    }

    if (!found) {
        res.errorMessage = "Points do not define a valid ellipse (try spreading points around a loop).";
        return res;
    }

    linalg::Vec3 a2 = linalg::multiplyMatVec3(T, bestA1);

    double A = bestA1[0];
    double B = bestA1[1];
    double C = bestA1[2];
    double D = a2[0];
    double E = a2[1];
    double F = a2[2];

    if (A < 0.0) {
        A = -A; B = -B; C = -C; D = -D; E = -E; F = -F;
    }

    double det2 = B * B - 4.0 * A * C;
    if (det2 >= -1e-12) {
        res.errorMessage = "Fitted conic is not an ellipse.";
        return res;
    }

    double uc = (2.0 * C * D - B * E) / det2;
    double vc = (2.0 * A * E - B * D) / det2;

    double Fc = A * uc * uc + B * uc * vc + C * vc * vc + D * uc + E * vc + F;
    double rhs = -Fc;
    if (rhs <= 1e-12) {
        res.errorMessage = "Fitted ellipse is degenerate (zero or imaginary axes).";
        return res;
    }

    double q00 = A / rhs;
    double q01 = (0.5 * B) / rhs;
    double q11 = C / rhs;

    double tr = q00 + q11;
    double diff = q00 - q11;
    double disc = std::sqrt(diff * diff + 4.0 * q01 * q01);
    double lam1 = 0.5 * (tr - disc); // Smaller eigenvalue => semi-major axis
    double lam2 = 0.5 * (tr + disc); // Larger eigenvalue  => semi-minor axis

    if (lam1 <= 1e-12 || lam2 <= 1e-12) {
        res.errorMessage = "Fitted ellipse has unbounded axis.";
        return res;
    }

    double semiMajor = scale / std::sqrt(lam1);
    double semiMinor = scale / std::sqrt(lam2);

    // Guard against huge near-parabolic ellipses on almost-collinear point sets.
    if (semiMajor > 500.0 * scale) {
        res.errorMessage = "Points are nearly collinear; ellipse fit is unstable.";
        return res;
    }

    // Eigenvector for lam1 (semi-major axis)
    double vx1 = q11 - lam1;
    double vy1 = -q01;
    double n1Sq = vx1 * vx1 + vy1 * vy1;

    double vx2 = -q01;
    double vy2 = q00 - lam1;
    double n2Sq = vx2 * vx2 + vy2 * vy2;

    double angleRad = (n1Sq >= n2Sq) ? std::atan2(vy1, vx1) : std::atan2(vy2, vx2);
    // Canonicalize angle to [-pi/2, pi/2)
    while (angleRad >= 0.5 * kPi) angleRad -= kPi;
    while (angleRad < -0.5 * kPi) angleRad += kPi;

    res.ellipse.center = Point2D{mx + scale * uc, my + scale * vc};
    res.ellipse.semiMajor = semiMajor;
    res.ellipse.semiMinor = semiMinor;
    res.ellipse.angleRad = angleRad;
    res.ellipse.valid = true;
    res.valid = true;

    double sumSqErr = 0.0;
    for (const Point2D& p : points) {
        double d = pointToEllipseDistance(p, res.ellipse);
        sumSqErr += d * d;
    }
    res.rmsError = std::sqrt(sumSqErr / n);

    return res;
}

} // namespace articulus
