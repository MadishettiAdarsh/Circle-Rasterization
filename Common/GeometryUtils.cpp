#include "GeometryUtils.h"
#include <algorithm>
#include <cmath>
#include <cstddef>

namespace GeometryUtils
{
    bool isFiniteValue(double value)
    {
        return std::isfinite(value);
    }

    bool isFinitePoint(const Point2D& p)
    {
        return std::isfinite(p.x) && std::isfinite(p.y);
    }

    double distanceSquared(const Point2D& a, const Point2D& b)
    {
        const double dx = b.x - a.x;
        const double dy = b.y - a.y;
        return dx * dx + dy * dy;
    }

    double distance(const Point2D& a, const Point2D& b)
    {
        return std::sqrt(distanceSquared(a, b));
    }

    std::vector<Point2D> removeDuplicatePoints(const std::vector<Point2D>& points, double tolerance)
    {
        std::vector<Point2D> uniquePoints;
        uniquePoints.reserve(points.size());
        const double tolSq = tolerance * tolerance;

        for (std::size_t i = 0; i < points.size(); ++i) {
            bool duplicate = false;
            for (std::size_t j = 0; j < uniquePoints.size(); ++j) {
                if (distanceSquared(points[i], uniquePoints[j]) <= tolSq) {
                    duplicate = true;
                    break;
                }
            }
            if (!duplicate) {
                uniquePoints.push_back(points[i]);
            }
        }
        return uniquePoints;
    }

    bool solveLinearSystem(std::vector<std::vector<double>>& matrix,
                           std::vector<double>& rhs,
                           std::vector<double>& solution,
                           double pivotTol)
    {
        const std::size_t n = matrix.size();
        if (n == 0 || rhs.size() != n) {
            return false;
        }
        for (std::size_t r = 0; r < n; ++r) {
            if (matrix[r].size() != n || !isFiniteValue(rhs[r])) {
                return false;
            }
            for (std::size_t c = 0; c < n; ++c) {
                if (!isFiniteValue(matrix[r][c])) {
                    return false;
                }
            }
        }

        // Compute overall matrix magnitude for scale-aware singularity detection.
        double matrixScale = 0.0;
        for (std::size_t r = 0; r < n; ++r) {
            for (std::size_t c = 0; c < n; ++c) {
                matrixScale = std::max(matrixScale, std::abs(matrix[r][c]));
            }
        }
        if (matrixScale <= kEpsilon) {
            return false;
        }

        // Forward elimination with partial pivoting.
        for (std::size_t col = 0; col < n; ++col) {
            std::size_t pivotRow = col;
            double maxAbs = std::abs(matrix[col][col]);
            for (std::size_t row = col + 1; row < n; ++row) {
                const double val = std::abs(matrix[row][col]);
                if (val > maxAbs) {
                    maxAbs = val;
                    pivotRow = row;
                }
            }

            if (maxAbs <= pivotTol * matrixScale) {
                return false;
            }

            if (pivotRow != col) {
                std::swap(matrix[pivotRow], matrix[col]);
                std::swap(rhs[pivotRow], rhs[col]);
            }

            const double pivot = matrix[col][col];
            for (std::size_t row = col + 1; row < n; ++row) {
                const double factor = matrix[row][col] / pivot;
                matrix[row][col] = 0.0;
                for (std::size_t k = col + 1; k < n; ++k) {
                    matrix[row][k] -= factor * matrix[col][k];
                }
                rhs[row] -= factor * rhs[col];
            }
        }

        // Back substitution.
        solution.assign(n, 0.0);
        for (int row = static_cast<int>(n) - 1; row >= 0; --row) {
            double sum = rhs[static_cast<std::size_t>(row)];
            for (std::size_t k = static_cast<std::size_t>(row) + 1; k < n; ++k) {
                sum -= matrix[static_cast<std::size_t>(row)][k] * solution[k];
            }
            const double diag = matrix[static_cast<std::size_t>(row)][static_cast<std::size_t>(row)];
            if (std::abs(diag) <= pivotTol * matrixScale) {
                return false;
            }
            solution[static_cast<std::size_t>(row)] = sum / diag;
            if (!isFiniteValue(solution[static_cast<std::size_t>(row)])) {
                return false;
            }
        }

        return true;
    }
}
