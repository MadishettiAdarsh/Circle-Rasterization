#include "CircleFitter.h"
#include <cmath>
#include <cstddef>
#include <sstream>

CircleFitResult CircleFitter::fit(const std::vector<GeometryUtils::Point2D>& points)
{
    CircleFitResult result;

    if (points.empty()) {
        result.errorMessage = "No points selected. Select at least 3 non-collinear points.";
        return result;
    }

    for (std::size_t i = 0; i < points.size(); ++i) {
        if (!GeometryUtils::isFinitePoint(points[i])) {
            result.errorMessage = "Invalid input: point list contains NaN or Infinity.";
            return result;
        }
    }

    const std::vector<GeometryUtils::Point2D> uniquePoints =
        GeometryUtils::removeDuplicatePoints(points, 1e-7);

    if (uniquePoints.size() < 3) {
        std::ostringstream oss;
        oss << "Only " << uniquePoints.size()
            << " distinct point(s) selected; at least 3 non-collinear points are required.";
        result.errorMessage = oss.str();
        return result;
    }

    const std::size_t n = uniquePoints.size();

    // Compute centroid to improve numerical conditioning of the 3x3 normal matrix.
    double meanX = 0.0;
    double meanY = 0.0;
    for (std::size_t i = 0; i < n; ++i) {
        meanX += uniquePoints[i].x;
        meanY += uniquePoints[i].y;
    }
    meanX /= static_cast<double>(n);
    meanY /= static_cast<double>(n);

    // Accumulate normal-equation sums in centered coordinates (u = x - meanX, v = y - meanY).
    double sumU = 0.0;
    double sumV = 0.0;
    double sumUU = 0.0;
    double sumVV = 0.0;
    double sumUV = 0.0;
    double sumU_R2 = 0.0;
    double sumV_R2 = 0.0;
    double sumR2 = 0.0;

    for (std::size_t i = 0; i < n; ++i) {
        const double u = uniquePoints[i].x - meanX;
        const double v = uniquePoints[i].y - meanY;
        const double r2 = u * u + v * v;

        sumU += u;
        sumV += v;
        sumUU += u * u;
        sumVV += v * v;
        sumUV += u * v;
        sumU_R2 += u * r2;
        sumV_R2 += v * r2;
        sumR2 += r2;
    }

    // Check for collinear or nearly collinear points via 2x2 covariance determinant.
    const double trace = sumUU + sumVV;
    const double covDet = sumUU * sumVV - sumUV * sumUV;
    constexpr double kCollinearRatioTol = 1e-8;
    if (trace <= 1e-12 || covDet <= kCollinearRatioTol * trace * trace) {
        result.errorMessage = "Selected points are collinear or nearly collinear; cannot fit a circle.";
        return result;
    }

    // Build 3x3 normal equations for u^2 + v^2 + A*u + B*v + C = 0:
    // [ sumUU  sumUV  sumU ] [ A ]   [ -sum(u*(u^2+v^2)) ]
    // [ sumUV  sumVV  sumV ] [ B ] = [ -sum(v*(u^2+v^2)) ]
    // [ sumU   sumV   N    ] [ C ]   [ -sum(u^2+v^2)     ]
    std::vector<std::vector<double>> normalMatrix = {
        { sumUU, sumUV, sumU },
        { sumUV, sumVV, sumV },
        { sumU,  sumV,  static_cast<double>(n) }
    };
    std::vector<double> rhs = { -sumU_R2, -sumV_R2, -sumR2 };
    std::vector<double> coeff;

    if (!GeometryUtils::solveLinearSystem(normalMatrix, rhs, coeff, 1e-11)) {
        result.errorMessage = "Singular or ill-conditioned normal-equation matrix.";
        return result;
    }

    const double A = coeff[0];
    const double B = coeff[1];
    const double C = coeff[2];

    const double aLocal = -0.5 * A;
    const double bLocal = -0.5 * B;
    const double radiusSq = 0.25 * (A * A + B * B) - C;

    if (!GeometryUtils::isFiniteValue(radiusSq) || radiusSq <= 1e-12) {
        result.errorMessage = "Invalid circle fit: computed radius squared is non-positive or non-finite.";
        return result;
    }

    const double radius = std::sqrt(radiusSq);
    const double centerX = aLocal + meanX;
    const double centerY = bLocal + meanY;

    if (!GeometryUtils::isFiniteValue(centerX) ||
        !GeometryUtils::isFiniteValue(centerY) ||
        !GeometryUtils::isFiniteValue(radius) ||
        radius <= 0.0) {
        result.errorMessage = "Computed circle parameters are non-finite or invalid.";
        return result;
    }

    // Evaluate RMS radial residual across all input points.
    const GeometryUtils::Point2D center(centerX, centerY);
    double sumSqErr = 0.0;
    for (std::size_t i = 0; i < points.size(); ++i) {
        const double err = GeometryUtils::distance(points[i], center) - radius;
        sumSqErr += err * err;
    }

    result.success = true;
    result.circle = GeometryUtils::Circle2D(center, radius, true);
    result.rmsRadialError = std::sqrt(sumSqErr / static_cast<double>(points.size()));
    return result;
}
