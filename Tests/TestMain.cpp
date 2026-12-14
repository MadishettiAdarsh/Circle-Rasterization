#include "CircleFitter.h"
#include "CircleRasterizer.h"
#include "CoordinateMapper.h"
#include "EllipseFitter.h"
#include "GeometryUtils.h"
#include "GridModel.h"

#include <cmath>
#include <iostream>
#include <limits>
#include <set>
#include <string>
#include <vector>

namespace
{
    int gPassed = 0;
    int gFailed = 0;

    void check(bool condition, const std::string& testName, const std::string& detail = "")
    {
        if (condition) {
            ++gPassed;
            std::cout << "[PASS] " << testName << "\n";
        } else {
            ++gFailed;
            std::cout << "[FAIL] " << testName;
            if (!detail.empty()) {
                std::cout << " -- " << detail;
            }
            std::cout << "\n";
        }
    }

    bool nearVal(double a, double b, double tol = 1e-6)
    {
        return std::abs(a - b) <= tol;
    }

    void testGridModel()
    {
        GridModel grid(20, 20);
        check(grid.rows() == 20 && grid.cols() == 20, "GridModel dimensions 20x20");
        check(grid.pointCount() == 400, "GridModel has 400 points");
        check(grid.selectedCount() == 0, "GridModel initially has 0 selected points");

        grid.toggleSelected(5, 7);
        check(grid.isSelected(5, 7) && grid.selectedCount() == 1, "GridModel toggle gray -> blue");
        grid.toggleSelected(5, 7);
        check(!grid.isSelected(5, 7) && grid.selectedCount() == 0, "GridModel toggle blue -> gray");

        int row = -1;
        int col = -1;
        check(grid.findNearestPoint(GeometryUtils::Point2D(7.15, 5.10), 0.38, row, col) &&
              row == 5 && col == 7,
              "GridModel findNearestPoint accepts nearby click");
        check(!grid.findNearestPoint(GeometryUtils::Point2D(7.48, 5.48), 0.38, row, col),
              "GridModel findNearestPoint ignores midpoint click too far from points");
        check(!grid.findNearestPoint(GeometryUtils::Point2D(-1.0, 5.0), 0.38, row, col),
              "GridModel findNearestPoint ignores out-of-grid click");

        grid.setSelected(0, 0, true);
        grid.setSelected(19, 19, true);
        grid.resetAll();
        check(grid.selectedCount() == 0, "GridModel resetAll restores all 400 points to gray");
    }

    void testCoordinateMapper()
    {
        CoordinateMapper mapper(20, 20);
        const int sizes[][2] = { {620, 660}, {1000, 500}, {400, 800} };
        bool allRoundTrip = true;
        bool allMarginsRespected = true;

        for (int i = 0; i < 3; ++i) {
            mapper.setCanvasSize(sizes[i][0], sizes[i][1]);
            const GeometryUtils::Point2D logical(12.37, 6.84);
            const GeometryUtils::Point2D pixel = mapper.gridToCanvas(logical);
            const GeometryUtils::Point2D back = mapper.canvasToGrid(pixel);

            if (!nearVal(logical.x, back.x, 1e-9) || !nearVal(logical.y, back.y, 1e-9)) {
                allRoundTrip = false;
            }

            const GeometryUtils::Point2D topLeft = mapper.gridToCanvas(GeometryUtils::Point2D(0.0, 0.0));
            const GeometryUtils::Point2D botRight = mapper.gridToCanvas(GeometryUtils::Point2D(19.0, 19.0));
            if (topLeft.x < 10.0 || topLeft.y < 10.0 ||
                botRight.x > sizes[i][0] - 10.0 || botRight.y > sizes[i][1] - 10.0) {
                allMarginsRespected = false;
            }
        }

        check(allRoundTrip, "CoordinateMapper round-trip precision across window resizes");
        check(allMarginsRespected, "CoordinateMapper maintains margins across window resizes");
    }

    void testCircleRasterizer()
    {
        GridModel grid(20, 20);
        const GeometryUtils::Point2D center(12.45, 8.75);
        const double radius = 6.35;
        const RasterizationResult res = CircleRasterizer::rasterize(grid, center, radius);

        check(res.validCircle && res.hasSelectedPoints, "CircleRasterizer valid normal circle");
        check(res.selectedIndices.size() >= 32, "CircleRasterizer selects reasonable circumference set");
        check(res.innerRadius <= radius && res.outerRadius >= radius,
              "CircleRasterizer inner <= radius <= outer");

        // Verify no large angular gaps around the 360-degree circumference (24 sectors of 15 deg).
        std::set<int> coveredSectors;
        bool allWithinTolerance = true;
        for (std::size_t i = 0; i < res.selectedIndices.size(); ++i) {
            const int r = res.selectedIndices[i].first;
            const int c = res.selectedIndices[i].second;
            const GeometryUtils::Point2D pt = grid.logicalPosition(r, c);
            const double d = GeometryUtils::distance(center, pt);
            if (std::abs(d - radius) > 0.5 + 1e-9) {
                allWithinTolerance = false;
            }
            double angle = std::atan2(pt.y - center.y, pt.x - center.x);
            if (angle < 0.0) {
                angle += 2.0 * GeometryUtils::kPi;
            }
            const int sector = static_cast<int>(angle / (2.0 * GeometryUtils::kPi / 24.0)) % 24;
            coveredSectors.insert(sector);
        }
        check(allWithinTolerance, "CircleRasterizer all selected points within 0.5 * h tolerance");
        check(coveredSectors.size() == 24, "CircleRasterizer covers all 24 angular sectors without gaps");

        // Small sub-cell circle fallback.
        const RasterizationResult smallRes =
            CircleRasterizer::rasterize(grid, GeometryUtils::Point2D(10.5, 10.5), 0.2);
        check(smallRes.validCircle && smallRes.hasSelectedPoints && smallRes.selectedIndices.size() == 4,
              "CircleRasterizer sub-cell circle highlights 4 nearest cell corners");

        // Starting another circle resets the previous selection.
        const RasterizationResult zeroRes =
            CircleRasterizer::rasterize(grid, GeometryUtils::Point2D(10.0, 10.0), 0.0);
        check(!zeroRes.validCircle && grid.selectedCount() == 0,
              "CircleRasterizer zero radius clears previous selection safely");

        // Out-of-bounds large circle.
        const RasterizationResult hugeRes =
            CircleRasterizer::rasterize(grid, GeometryUtils::Point2D(10.0, 10.0), 50.0);
        check(hugeRes.validCircle && !hugeRes.hasSelectedPoints && grid.selectedCount() == 0,
              "CircleRasterizer huge off-grid circle handles empty selection without crash");

        // NaN input.
        const double nanVal = std::numeric_limits<double>::quiet_NaN();
        const RasterizationResult nanRes =
            CircleRasterizer::rasterize(grid, GeometryUtils::Point2D(nanVal, 5.0), 4.0);
        check(!nanRes.validCircle, "CircleRasterizer rejects NaN center safely");
    }

    void testCircleFitter()
    {
        // Exact circle recovery: center (11.2, 7.6), radius 5.4.
        std::vector<GeometryUtils::Point2D> exactPts;
        const double trueCx = 11.2;
        const double trueCy = 7.6;
        const double trueR = 5.4;
        for (int i = 0; i < 8; ++i) {
            const double ang = 2.0 * GeometryUtils::kPi * i / 8.0;
            exactPts.push_back(GeometryUtils::Point2D(
                trueCx + trueR * std::cos(ang),
                trueCy + trueR * std::sin(ang)));
        }
        const CircleFitResult exactFit = CircleFitter::fit(exactPts);
        check(exactFit.success &&
              nearVal(exactFit.circle.center.x, trueCx, 1e-8) &&
              nearVal(exactFit.circle.center.y, trueCy, 1e-8) &&
              nearVal(exactFit.circle.radius, trueR, 1e-8) &&
              exactFit.rmsRadialError < 1e-8,
              "CircleFitter exact circle recovery");

        // Exactly 3 non-collinear points: (0,0), (6,0), (0,8) -> circumcircle center (3,4), r = 5.
        const CircleFitResult triFit = CircleFitter::fit({
            {0.0, 0.0}, {6.0, 0.0}, {0.0, 8.0}
        });
        check(triFit.success &&
              nearVal(triFit.circle.center.x, 3.0, 1e-8) &&
              nearVal(triFit.circle.center.y, 4.0, 1e-8) &&
              nearVal(triFit.circle.radius, 5.0, 1e-8),
              "CircleFitter 3-point circumcircle accuracy");

        // Invalid inputs.
        check(!CircleFitter::fit({}).success, "CircleFitter rejects 0 points");
        check(!CircleFitter::fit({ {5.0, 5.0} }).success, "CircleFitter rejects 1 point");
        check(!CircleFitter::fit({ {1.0, 2.0}, {4.0, 6.0} }).success, "CircleFitter rejects 2 points");
        check(!CircleFitter::fit({ {1.0, 1.0}, {1.0, 1.0}, {3.0, 3.0}, {3.0, 3.0} }).success,
              "CircleFitter rejects repeated points with < 3 distinct");
        check(!CircleFitter::fit({ {0.0, 0.0}, {5.0, 5.0}, {10.0, 10.0} }).success,
              "CircleFitter rejects 3 collinear points");
        check(!CircleFitter::fit({ {0.0, 0.0}, {10.0, 1e-7}, {20.0, 0.0} }).success,
              "CircleFitter rejects nearly collinear points");

        const double infVal = std::numeric_limits<double>::infinity();
        const double nanVal = std::numeric_limits<double>::quiet_NaN();
        check(!CircleFitter::fit({ {0.0, 0.0}, {1.0, infVal}, {2.0, 3.0} }).success,
              "CircleFitter rejects Infinity input");
        check(!CircleFitter::fit({ {0.0, 0.0}, {1.0, nanVal}, {2.0, 3.0} }).success,
              "CircleFitter rejects NaN input");
    }

    void testEllipseFitter()
    {
        // Exact rotated ellipse: center (10.3, 8.9), a=6.5, b=3.2, angle = 32 deg.
        const double cx = 10.3;
        const double cy = 8.9;
        const double a = 6.5;
        const double b = 3.2;
        const double theta = 32.0 * GeometryUtils::kPi / 180.0;

        std::vector<GeometryUtils::Point2D> pts;
        for (int i = 0; i < 12; ++i) {
            const double t = 2.0 * GeometryUtils::kPi * i / 12.0;
            const double lx = a * std::cos(t);
            const double ly = b * std::sin(t);
            pts.push_back(GeometryUtils::Point2D(
                cx + lx * std::cos(theta) - ly * std::sin(theta),
                cy + lx * std::sin(theta) + ly * std::cos(theta)));
        }

        const EllipseFitResult fitRes = EllipseFitter::fit(pts);
        check(fitRes.success &&
              nearVal(fitRes.ellipse.center.x, cx, 1e-6) &&
              nearVal(fitRes.ellipse.center.y, cy, 1e-6) &&
              nearVal(fitRes.ellipse.semiMajor, a, 1e-6) &&
              nearVal(fitRes.ellipse.semiMinor, b, 1e-6) &&
              nearVal(fitRes.ellipse.angleRad, theta, 1e-6),
              "EllipseFitter exact rotated ellipse recovery");

        // Circular input should produce semiMajor == semiMinor == radius.
        std::vector<GeometryUtils::Point2D> circlePts;
        for (int i = 0; i < 8; ++i) {
            const double t = 2.0 * GeometryUtils::kPi * i / 8.0;
            circlePts.push_back(GeometryUtils::Point2D(9.5 + 4.5 * std::cos(t), 9.5 + 4.5 * std::sin(t)));
        }
        const EllipseFitResult circleEllipse = EllipseFitter::fit(circlePts);
        check(circleEllipse.success &&
              nearVal(circleEllipse.ellipse.center.x, 9.5, 1e-6) &&
              nearVal(circleEllipse.ellipse.center.y, 9.5, 1e-6) &&
              nearVal(circleEllipse.ellipse.semiMajor, 4.5, 1e-6) &&
              nearVal(circleEllipse.ellipse.semiMinor, 4.5, 1e-6),
              "EllipseFitter handles circular point sets accurately");

        // Invalid ellipse inputs.
        check(!EllipseFitter::fit({ {0,0}, {1,0}, {2,1}, {1,2} }).success,
              "EllipseFitter rejects fewer than 5 points");
        check(!EllipseFitter::fit({ {0,0}, {2,2}, {4,4}, {6,6}, {8,8} }).success,
              "EllipseFitter rejects 5 collinear points");
    }
}

int main()
{
    testGridModel();
    testCoordinateMapper();
    testCircleRasterizer();
    testCircleFitter();
    testEllipseFitter();

    std::cout << "\nSummary: " << gPassed << " passed, " << gFailed << " failed.\n";
    return (gFailed == 0) ? 0 : 1;
}
