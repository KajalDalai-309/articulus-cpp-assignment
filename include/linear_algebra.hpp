#pragma once

#include <array>
#include <vector>

namespace articulus {
namespace linalg {

using Mat3 = std::array<std::array<double, 3>, 3>;
using Vec3 = std::array<double, 3>;

/**
 * Solves the 3x3 linear system A * x = b using Gaussian elimination with partial pivoting.
 * Returns false if A is singular within tolerance.
 */
bool solve3x3(Mat3 A, Vec3 b, Vec3& x, double eps = 1e-12);

/**
 * Computes the inverse of a 3x3 matrix. Returns false if singular.
 */
bool invert3x3(const Mat3& A, Mat3& invOut, double eps = 1e-12);

/**
 * Computes C = A * B for 3x3 matrices.
 */
Mat3 multiply3x3(const Mat3& A, const Mat3& B);

/**
 * Computes y = A * x for a 3x3 matrix and 3-vector.
 */
Vec3 multiplyMatVec3(const Mat3& A, const Vec3& x);

/**
 * Computes all real eigenvalues and corresponding unit eigenvectors of a 3x3 matrix.
 */
void realEigen3x3(const Mat3& M, std::vector<double>& eigenvalues, std::vector<Vec3>& eigenvectors);

} // namespace linalg
} // namespace articulus
