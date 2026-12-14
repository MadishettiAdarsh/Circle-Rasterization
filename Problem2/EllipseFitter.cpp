#include "EllipseFitter.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <sstream>

namespace
{
    //! Computes the 3 real eigenvalues of a 3x3 matrix using its characteristic cubic.
    std::array<double, 3> solveCubicEigenvalues3x3(const double M[3][3])
    {
        // Characteristic polynomial: lambda^3 - c2*lambda^2 + c1*lambda - c0 = 0
        const double c2 = M[0][0] + M[1][1] + M[2][2];
        const double c1 =
            (M[0][0] * M[1][1] - M[0][1] * M[1][0]) +
            (M[0][0] * M[2][2] - M[0][2] * M[2][0]) +
            (M[1][1] * M[2][2] - M[1][2] * M[2][1]);
        const double c0 =
            M[0][0] * (M[1][1] * M[2][2] - M[1][2] * M[2][1]) -
            M[0][1] * (M[1][0] * M[2][2] - M[1][2] * M[2][0]) +
            M[0][2] * (M[1][0] * M[2][1] - M[1][1] * M[2][0]);

        // Depress cubic via lambda = t + c2 / 3: t^3 + p*t + qDep = 0
        const double shift = c2 / 3.0;
        const double p = c1 - (c2 * c2) / 3.0;
        const double qDep = -2.0 * shift * shift * shift + c1 * shift - c0;

        if (std::abs(p) < 1e-15 && std::abs(qDep) < 1e-15) {
            return { shift, shift, shift };
        }

        const double disc = (qDep * qDep) / 4.0 + (p * p * p) / 27.0;
        if (disc <= 1e-12 && p < 0.0) {
            // Three real roots via Vieta's trigonometric substitution.
            const double r = 2.0 * std::sqrt(-p / 3.0);
            double cosArg = (3.0 * qDep) / (p * r);
            cosArg = std::max(-1.0, std::min(1.0, cosArg));
            const double phi = std::acos(cosArg) / 3.0;
            const double twoPiOver3 = 2.0 * GeometryUtils::kPi / 3.0;
            return {
                shift + r * std::cos(phi),
                shift + r * std::cos(phi - twoPiOver3),
                shift + r * std::cos(phi + twoPiOver3)
            };
        }

        // Single real root fallback (Cardano) if numerical rounding pushed disc > 0.
        const double sqrtDisc = std::sqrt(std::max(0.0, disc));
        const double u = std::cbrt(-0.5 * qDep + sqrtDisc);
        const double v = std::cbrt(-0.5 * qDep - sqrtDisc);
        const double root = shift + u + v;
        return { root, root, root };
    }

    //! Computes unit nullspace vector of 3x3 matrix K = M - lambda*I using row cross products.
    bool nullVector3x3(const double M[3][3], double lambda, double outVec[3])
    {
        double rows[3][3];
        for (int r = 0; r < 3; ++r) {
            for (int c = 0; c < 3; ++c) {
                rows[r][c] = M[r][c] - (r == c ? lambda : 0.0);
            }
        }

        auto cross = [](const double a[3], const double b[3], double out[3]) {
            out[0] = a[1] * b[2] - a[2] * b[1];
            out[1] = a[2] * b[0] - a[0] * b[2];
            out[2] = a[0] * b[1] - a[1] * b[0];
        };

        double candidates[3][3];
        cross(rows[0], rows[1], candidates[0]);
        cross(rows[0], rows[2], candidates[1]);
        cross(rows[1], rows[2], candidates[2]);

        double bestNormSq = -1.0;
        int bestIdx = -1;
        for (int i = 0; i < 3; ++i) {
            const double n2 = candidates[i][0] * candidates[i][0]
                            + candidates[i][1] * candidates[i][1]
                            + candidates[i][2] * candidates[i][2];
            if (n2 > bestNormSq) {
                bestNormSq = n2;
                bestIdx = i;
            }
        }

        if (bestIdx < 0 || bestNormSq <= 1e-24) {
            return false;
        }

        const double norm = std::sqrt(bestNormSq);
        outVec[0] = candidates[bestIdx][0] / norm;
        outVec[1] = candidates[bestIdx][1] / norm;
        outVec[2] = candidates[bestIdx][2] / norm;
        return true;
    }
}

EllipseFitResult EllipseFitter::fit(const std::vector<GeometryUtils::Point2D>& points)
{
    EllipseFitResult result;

    if (points.empty()) {
        result.errorMessage = "No points selected. Select at least 5 non-collinear points for an ellipse.";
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

    if (uniquePoints.size() < 5) {
        std::ostringstream oss;
        oss << "Only " << uniquePoints.size()
            << " distinct point(s) selected; at least 5 non-collinear points are required to fit an ellipse.";
        result.errorMessage = oss.str();
        return result;
    }

    const std::size_t n = uniquePoints.size();

    // Normalize coordinates by centroid and RMS scale for numerical stability.
    double meanX = 0.0;
    double meanY = 0.0;
    for (std::size_t i = 0; i < n; ++i) {
        meanX += uniquePoints[i].x;
        meanY += uniquePoints[i].y;
    }
    meanX /= static_cast<double>(n);
    meanY /= static_cast<double>(n);

    double sumUU = 0.0;
    double sumVV = 0.0;
    double sumUV = 0.0;
    for (std::size_t i = 0; i < n; ++i) {
        const double dx = uniquePoints[i].x - meanX;
        const double dy = uniquePoints[i].y - meanY;
        sumUU += dx * dx;
        sumVV += dy * dy;
        sumUV += dx * dy;
    }

    const double trace = sumUU + sumVV;
    const double covDet = sumUU * sumVV - sumUV * sumUV;
    if (trace <= 1e-12 || covDet <= 1e-8 * trace * trace) {
        result.errorMessage = "Selected points are collinear or nearly collinear; cannot fit an ellipse.";
        return result;
    }

    const double scale = std::sqrt(trace / static_cast<double>(n));

    // Accumulate Halir & Flusser scatter matrices S1 (3x3), S2 (3x3), S3 (3x3).
    double S1[3][3] = {};
    double S2[3][3] = {};
    double S3[3][3] = {};

    for (std::size_t i = 0; i < n; ++i) {
        const double u = (uniquePoints[i].x - meanX) / scale;
        const double v = (uniquePoints[i].y - meanY) / scale;

        const double d1[3] = { u * u, u * v, v * v };
        const double d2[3] = { u, v, 1.0 };

        for (int r = 0; r < 3; ++r) {
            for (int c = 0; c < 3; ++c) {
                S1[r][c] += d1[r] * d1[c];
                S2[r][c] += d1[r] * d2[c];
                S3[r][c] += d2[r] * d2[c];
            }
        }
    }

    // Compute T = -S3^(-1) * S2^T column-by-column via Gaussian elimination.
    double T[3][3] = {};
    for (int col = 0; col < 3; ++col) {
        std::vector<std::vector<double>> mat = {
            { S3[0][0], S3[0][1], S3[0][2] },
            { S3[1][0], S3[1][1], S3[1][2] },
            { S3[2][0], S3[2][1], S3[2][2] }
        };
        std::vector<double> rhs = { -S2[col][0], -S2[col][1], -S2[col][2] };
        std::vector<double> sol;
        if (!GeometryUtils::solveLinearSystem(mat, rhs, sol, 1e-11)) {
            result.errorMessage = "Degenerate point configuration: cannot invert linear scatter matrix.";
            return result;
        }
        T[0][col] = sol[0];
        T[1][col] = sol[1];
        T[2][col] = sol[2];
    }

    // Reduced scatter matrix S = S1 + S2 * T.
    double S[3][3] = {};
    for (int r = 0; r < 3; ++r) {
        for (int c = 0; c < 3; ++c) {
            double val = S1[r][c];
            for (int k = 0; k < 3; ++k) {
                val += S2[r][k] * T[k][c];
            }
            S[r][c] = val;
        }
    }

    // Reduced matrix M = C1^(-1) * S, where C1^(-1) = [0 0 0.5; 0 -1 0; 0.5 0 0].
    double M[3][3] = {};
    for (int c = 0; c < 3; ++c) {
        M[0][c] = 0.5 * S[2][c];
        M[1][c] = -S[1][c];
        M[2][c] = 0.5 * S[0][c];
    }

    const std::array<double, 3> eigenvalues = solveCubicEigenvalues3x3(M);

    // Pick the eigenvector a1 = [A, B, C] satisfying the ellipse condition 4*A*C - B^2 > 0.
    double bestA1[3] = { 0.0, 0.0, 0.0 };
    double bestCond = 0.0;
    for (int k = 0; k < 3; ++k) {
        double vec[3] = {};
        if (nullVector3x3(M, eigenvalues[k], vec)) {
            const double cond = 4.0 * vec[0] * vec[2] - vec[1] * vec[1];
            if (cond > bestCond) {
                bestCond = cond;
                bestA1[0] = vec[0];
                bestA1[1] = vec[1];
                bestA1[2] = vec[2];
            }
        }
    }

    if (bestCond <= 1e-10) {
        result.errorMessage = "Point configuration does not admit a valid bounded ellipse.";
        return result;
    }

    // Recover linear coefficients a2 = T * a1 = [D, E, F].
    double A = bestA1[0];
    double B = bestA1[1];
    double C = bestA1[2];
    double D = T[0][0] * A + T[0][1] * B + T[0][2] * C;
    double E = T[1][0] * A + T[1][1] * B + T[1][2] * C;
    double F = T[2][0] * A + T[2][1] * B + T[2][2] * C;

    // Ensure positive definite quadratic form (A > 0 and C > 0).
    if (A < 0.0) {
        A = -A; B = -B; C = -C; D = -D; E = -E; F = -F;
    }

    const double delta = B * B - 4.0 * A * C; // Must be < 0.
    if (delta >= -1e-12) {
        result.errorMessage = "Conic discriminant is non-elliptic.";
        return result;
    }

    const double uc = (2.0 * C * D - B * E) / delta;
    const double vc = (2.0 * A * E - B * D) / delta;
    const double fc = A * uc * uc + B * uc * vc + C * vc * vc + D * uc + E * vc + F;
    const double kVal = -fc;

    if (!GeometryUtils::isFiniteValue(kVal) || kVal <= 1e-12) {
        result.errorMessage = "Degenerate conic: ellipse has zero or imaginary semi-axes.";
        return result;
    }

    double theta = 0.0;
    if (std::abs(B) > 1e-12 || std::abs(A - C) > 1e-12) {
        theta = 0.5 * std::atan2(B, A - C);
    }

    const double cosT = std::cos(theta);
    const double sinT = std::sin(theta);
    const double aPrime = A * cosT * cosT + B * cosT * sinT + C * sinT * sinT;
    const double cPrime = A * sinT * sinT - B * cosT * sinT + C * cosT * cosT;

    if (aPrime <= 1e-12 || cPrime <= 1e-12) {
        result.errorMessage = "Ellipse axes are degenerate or unbounded.";
        return result;
    }

    double semiAxis1 = scale * std::sqrt(kVal / aPrime);
    double semiAxis2 = scale * std::sqrt(kVal / cPrime);

    // Ensure semiMajor >= semiMinor by swapping and rotating by pi/2 if needed.
    if (semiAxis1 < semiAxis2) {
        std::swap(semiAxis1, semiAxis2);
        theta += 0.5 * GeometryUtils::kPi;
    }

    // Normalize rotation angle to [-pi/2, pi/2).
    while (theta >= 0.5 * GeometryUtils::kPi) {
        theta -= GeometryUtils::kPi;
    }
    while (theta < -0.5 * GeometryUtils::kPi) {
        theta += GeometryUtils::kPi;
    }

    const GeometryUtils::Point2D center(meanX + scale * uc, meanY + scale * vc);
    if (!GeometryUtils::isFinitePoint(center) ||
        !GeometryUtils::isFiniteValue(semiAxis1) ||
        !GeometryUtils::isFiniteValue(semiAxis2) ||
        !GeometryUtils::isFiniteValue(theta) ||
        semiAxis1 <= 0.0 ||
        semiAxis2 <= 0.0) {
        result.errorMessage = "Computed ellipse parameters are non-finite or invalid.";
        return result;
    }

    result.success = true;
    result.ellipse = GeometryUtils::Ellipse2D(center, semiAxis1, semiAxis2, theta, true);
    return result;
}
