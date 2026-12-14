#include "linear_algebra.hpp"

#include <algorithm>
#include <cmath>

namespace articulus {
namespace linalg {

namespace {

constexpr double kPi = 3.14159265358979323846;

Vec3 cross3(const Vec3& a, const Vec3& b) {
    return {
        a[1] * b[2] - a[2] * b[1],
        a[2] * b[0] - a[0] * b[2],
        a[0] * b[1] - a[1] * b[0]
    };
}

double dot3(const Vec3& a, const Vec3& b) {
    return a[0] * b[0] + a[1] * b[1] + a[2] * b[2];
}

double normSq3(const Vec3& v) {
    return dot3(v, v);
}

Vec3 normalize3(const Vec3& v) {
    double n = std::sqrt(normSq3(v));
    if (n <= 1e-18) {
        return {0.0, 0.0, 0.0};
    }
    return {v[0] / n, v[1] / n, v[2] / n};
}

double det3(const Mat3& M) {
    return M[0][0] * (M[1][1] * M[2][2] - M[1][2] * M[2][1])
         - M[0][1] * (M[1][0] * M[2][2] - M[1][2] * M[2][0])
         + M[0][2] * (M[1][0] * M[2][1] - M[1][1] * M[2][0]);
}

void appendUniqueRoot(std::vector<double>& roots, double r, double tol = 1e-9) {
    for (double existing : roots) {
        if (std::abs(existing - r) < tol) {
            return;
        }
    }
    roots.push_back(r);
}

Vec3 findNullVector(const Mat3& K) {
    Vec3 r0 = K[0];
    Vec3 r1 = K[1];
    Vec3 r2 = K[2];

    Vec3 c01 = cross3(r0, r1);
    Vec3 c02 = cross3(r0, r2);
    Vec3 c12 = cross3(r1, r2);

    double n01 = normSq3(c01);
    double n02 = normSq3(c02);
    double n12 = normSq3(c12);

    if (n01 >= n02 && n01 >= n12 && n01 > 1e-24) {
        return normalize3(c01);
    }
    if (n02 >= n01 && n02 >= n12 && n02 > 1e-24) {
        return normalize3(c02);
    }
    if (n12 > 1e-24) {
        return normalize3(c12);
    }

    // Rank <= 1 fallback: pick the largest row and construct a vector orthogonal to it.
    Vec3 bestRow = r0;
    double bestRowNorm = normSq3(r0);
    if (normSq3(r1) > bestRowNorm) {
        bestRow = r1;
        bestRowNorm = normSq3(r1);
    }
    if (normSq3(r2) > bestRowNorm) {
        bestRow = r2;
        bestRowNorm = normSq3(r2);
    }
    if (bestRowNorm <= 1e-24) {
        return {1.0, 0.0, 0.0};
    }

    Vec3 trial = (std::abs(bestRow[0]) < 0.9 * std::sqrt(bestRowNorm))
                     ? Vec3{1.0, 0.0, 0.0}
                     : Vec3{0.0, 1.0, 0.0};
    return normalize3(cross3(bestRow, trial));
}

} // namespace

bool solve3x3(Mat3 A, Vec3 b, Vec3& x, double eps) {
    for (int col = 0; col < 3; ++col) {
        int pivotRow = col;
        double maxVal = std::abs(A[col][col]);
        for (int row = col + 1; row < 3; ++row) {
            double val = std::abs(A[row][col]);
            if (val > maxVal) {
                maxVal = val;
                pivotRow = row;
            }
        }
        if (maxVal < eps) {
            return false;
        }
        if (pivotRow != col) {
            std::swap(A[col], A[pivotRow]);
            std::swap(b[col], b[pivotRow]);
        }

        double pivot = A[col][col];
        for (int row = col + 1; row < 3; ++row) {
            double factor = A[row][col] / pivot;
            for (int k = col; k < 3; ++k) {
                A[row][k] -= factor * A[col][k];
            }
            b[row] -= factor * b[col];
        }
    }

    for (int i = 2; i >= 0; --i) {
        double sum = b[i];
        for (int j = i + 1; j < 3; ++j) {
            sum -= A[i][j] * x[j];
        }
        if (std::abs(A[i][i]) < eps) {
            return false;
        }
        x[i] = sum / A[i][i];
    }
    return true;
}

bool invert3x3(const Mat3& A, Mat3& invOut, double eps) {
    double d = det3(A);
    if (std::abs(d) < eps) {
        return false;
    }
    double invDet = 1.0 / d;

    invOut[0][0] = (A[1][1] * A[2][2] - A[1][2] * A[2][1]) * invDet;
    invOut[0][1] = (A[0][2] * A[2][1] - A[0][1] * A[2][2]) * invDet;
    invOut[0][2] = (A[0][1] * A[1][2] - A[0][2] * A[1][1]) * invDet;

    invOut[1][0] = (A[1][2] * A[2][0] - A[1][0] * A[2][2]) * invDet;
    invOut[1][1] = (A[0][0] * A[2][2] - A[0][2] * A[2][0]) * invDet;
    invOut[1][2] = (A[0][2] * A[1][0] - A[0][0] * A[1][2]) * invDet;

    invOut[2][0] = (A[1][0] * A[2][1] - A[1][1] * A[2][0]) * invDet;
    invOut[2][1] = (A[0][1] * A[2][0] - A[0][0] * A[2][1]) * invDet;
    invOut[2][2] = (A[0][0] * A[1][1] - A[0][1] * A[1][0]) * invDet;

    return true;
}

Mat3 multiply3x3(const Mat3& A, const Mat3& B) {
    Mat3 C{};
    for (int i = 0; i < 3; ++i) {
        for (int j = 0; j < 3; ++j) {
            double s = 0.0;
            for (int k = 0; k < 3; ++k) {
                s += A[i][k] * B[k][j];
            }
            C[i][j] = s;
        }
    }
    return C;
}

Vec3 multiplyMatVec3(const Mat3& A, const Vec3& x) {
    Vec3 y{};
    for (int i = 0; i < 3; ++i) {
        y[i] = A[i][0] * x[0] + A[i][1] * x[1] + A[i][2] * x[2];
    }
    return y;
}

void realEigen3x3(const Mat3& M, std::vector<double>& eigenvalues, std::vector<Vec3>& eigenvectors) {
    eigenvalues.clear();
    eigenvectors.clear();

    // Scale matrix for numerical stability.
    double maxAbs = 0.0;
    for (int i = 0; i < 3; ++i) {
        for (int j = 0; j < 3; ++j) {
            maxAbs = std::max(maxAbs, std::abs(M[i][j]));
        }
    }
    if (maxAbs < 1e-18) {
        eigenvalues = {0.0, 0.0, 0.0};
        eigenvectors = {{1.0, 0.0, 0.0}, {0.0, 1.0, 0.0}, {0.0, 0.0, 1.0}};
        return;
    }

    Mat3 S{};
    for (int i = 0; i < 3; ++i) {
        for (int j = 0; j < 3; ++j) {
            S[i][j] = M[i][j] / maxAbs;
        }
    }

    // Characteristic polynomial: lambda^3 + a*lambda^2 + b*lambda + c = 0
    double a = -(S[0][0] + S[1][1] + S[2][2]);
    double b = (S[0][0] * S[1][1] - S[0][1] * S[1][0])
             + (S[0][0] * S[2][2] - S[0][2] * S[2][0])
             + (S[1][1] * S[2][2] - S[1][2] * S[2][1]);
    double c = -det3(S);

    double p = b - (a * a) / 3.0;
    double q = (2.0 * a * a * a) / 27.0 - (a * b) / 3.0 + c;
    double disc = (q * q) / 4.0 + (p * p * p) / 27.0;

    std::vector<double> scaledRoots;
    if (disc <= 1e-12) {
        if (std::abs(p) < 1e-14 && std::abs(q) < 1e-14) {
            appendUniqueRoot(scaledRoots, -a / 3.0);
        } else {
            double r = std::sqrt(std::max(0.0, -p / 3.0));
            double denom = 2.0 * r * r * r;
            double arg = (denom > 1e-18) ? (-q / denom) : 0.0;
            arg = std::max(-1.0, std::min(1.0, arg));
            double phi = std::acos(arg);
            for (int k = 0; k < 3; ++k) {
                double t = 2.0 * r * std::cos((phi + 2.0 * kPi * k) / 3.0);
                appendUniqueRoot(scaledRoots, t - a / 3.0);
            }
        }
    } else {
        double sqrtDisc = std::sqrt(disc);
        double u = std::cbrt(-q / 2.0 + sqrtDisc);
        double v = std::cbrt(-q / 2.0 - sqrtDisc);
        appendUniqueRoot(scaledRoots, (u + v) - a / 3.0);
    }

    for (double sr : scaledRoots) {
        // Polish root with bounded Newton steps when derivative is well-conditioned.
        double x = sr;
        for (int iter = 0; iter < 4; ++iter) {
            double fx = ((x + a) * x + b) * x + c;
            double dfx = (3.0 * x + 2.0 * a) * x + b;
            if (std::abs(dfx) < 1e-12) {
                break;
            }
            double next = x - fx / dfx;
            double fnext = ((next + a) * next + b) * next + c;
            if (std::abs(fnext) <= std::abs(fx)) {
                x = next;
            } else {
                break;
            }
        }

        Mat3 K = S;
        K[0][0] -= x;
        K[1][1] -= x;
        K[2][2] -= x;

        eigenvalues.push_back(x * maxAbs);
        eigenvectors.push_back(findNullVector(K));
    }
}

} // namespace linalg
} // namespace articulus
