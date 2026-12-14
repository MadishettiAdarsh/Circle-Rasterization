#include "CircleRasterizer.h"
#include <algorithm>
#include <cmath>
#include <limits>
#include <sstream>

RasterizationResult CircleRasterizer::rasterize(GridModel& grid,
                                                const GeometryUtils::Point2D& center,
                                                double radius)
{
    RasterizationResult result;
    grid.resetAll();

    if (!GeometryUtils::isFinitePoint(center) || !GeometryUtils::isFiniteValue(radius)) {
        result.statusMessage = "Invalid non-finite circle parameters.";
        return result;
    }

    constexpr double kMinRadius = 1e-4;
    if (radius <= kMinRadius) {
        result.statusMessage = "Zero radius: click and drag to define a circle.";
        return result;
    }

    result.validCircle = true;
    result.originalCircle = GeometryUtils::Circle2D(center, radius, true);

    const double h = grid.gridSpacing();
    const double tolerance = 0.5 * h + 1e-9;

    double minError = std::numeric_limits<double>::max();
    bool hasClosestPoint = false;

    struct Candidate
    {
        int row;
        int col;
        double dist;
        double error;
    };
    std::vector<Candidate> candidates;
    candidates.reserve(static_cast<std::size_t>(grid.pointCount()));

    for (int r = 0; r < grid.rows(); ++r) {
        for (int c = 0; c < grid.cols(); ++c) {
            const GeometryUtils::Point2D pt = grid.logicalPosition(r, c);
            const double dist = GeometryUtils::distance(center, pt);
            const double error = std::abs(dist - radius);

            if (error < minError) {
                minError = error;
                hasClosestPoint = true;
            }
            if (error <= tolerance) {
                candidates.push_back({ r, c, dist, error });
            }
        }
    }

    // Fallback for tiny sub-cell circles that lie strictly inside a single grid square
    // and therefore cross no horizontal or vertical grid lines.
    if (candidates.empty() && radius < 0.75 * h && hasClosestPoint && minError <= h) {
        constexpr double kTieEps = 1e-6;
        for (int r = 0; r < grid.rows(); ++r) {
            for (int c = 0; c < grid.cols(); ++c) {
                const GeometryUtils::Point2D pt = grid.logicalPosition(r, c);
                const double dist = GeometryUtils::distance(center, pt);
                const double error = std::abs(dist - radius);
                if (std::abs(error - minError) <= kTieEps) {
                    candidates.push_back({ r, c, dist, error });
                }
            }
        }
    }

    if (candidates.empty()) {
        result.hasSelectedPoints = false;
        result.statusMessage = "Circle circumference does not intersect the 20x20 grid.";
        return result;
    }

    double minDist = std::numeric_limits<double>::max();
    double maxDist = 0.0;

    for (std::size_t i = 0; i < candidates.size(); ++i) {
        const Candidate& cand = candidates[i];
        grid.setSelected(cand.row, cand.col, true);
        result.selectedIndices.push_back(std::make_pair(cand.row, cand.col));
        minDist = std::min(minDist, cand.dist);
        maxDist = std::max(maxDist, cand.dist);
    }

    result.hasSelectedPoints = true;
    result.innerRadius = minDist;
    result.outerRadius = maxDist;

    std::ostringstream oss;
    oss.precision(2);
    oss << std::fixed
        << "Center: (" << center.x << ", " << center.y << ")  "
        << "R: " << radius << "  "
        << "Points: " << result.selectedIndices.size() << "  "
        << "Inner R: " << result.innerRadius << "  "
        << "Outer R: " << result.outerRadius;
    result.statusMessage = oss.str();

    return result;
}
