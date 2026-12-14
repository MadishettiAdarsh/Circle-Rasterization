#ifndef GeometryUtils_h
#define GeometryUtils_h

#include <vector>

namespace GeometryUtils
{
    //! Mathematical constant Pi.
    constexpr double kPi = 3.14159265358979323846;

    //! General floating-point tolerance for geometric comparisons.
    constexpr double kEpsilon = 1e-9;

    //! Represents a 2D point in either logical grid space or pixel space.
    struct Point2D
    {
        double x;
        double y;

        Point2D() : x(0.0), y(0.0) {}
        Point2D(double px, double py) : x(px), y(py) {}
    };

    //! Represents a 2D circle with center, radius, and validity flag.
    struct Circle2D
    {
        Point2D center;
        double radius;
        bool valid;

        Circle2D() : center(), radius(0.0), valid(false) {}
        Circle2D(const Point2D& c, double r, bool isValid = true)
            : center(c), radius(r), valid(isValid) {}
    };

    //! Represents a 2D rotated ellipse with center, semi-axes, rotation angle (radians), and validity flag.
    struct Ellipse2D
    {
        Point2D center;
        double semiMajor;
        double semiMinor;
        double angleRad;
        bool valid;

        Ellipse2D()
            : center(), semiMajor(0.0), semiMinor(0.0), angleRad(0.0), valid(false) {}
        Ellipse2D(const Point2D& c, double a, double b, double theta, bool isValid = true)
            : center(c), semiMajor(a), semiMinor(b), angleRad(theta), valid(isValid) {}
    };

    //! Returns true if the value is neither NaN nor Inf.
    bool isFiniteValue(double value);

    //! Returns true if both coordinates of a point are finite.
    bool isFinitePoint(const Point2D& p);

    //! Computes the squared Euclidean distance between two points.
    double distanceSquared(const Point2D& a, const Point2D& b);

    //! Computes the Euclidean distance between two points.
    double distance(const Point2D& a, const Point2D& b);

    //! Filters out duplicate points within the specified coordinate tolerance.
    //! \param points     Input list of points.
    //! \param tolerance  Euclidean distance threshold below which points are considered identical.
    //! \return           Deduplicated list preserving first occurrences.
    std::vector<Point2D> removeDuplicatePoints(const std::vector<Point2D>& points, double tolerance = 1e-7);

    //! Solves an N x N dense linear system A * x = b using Gaussian elimination with partial pivoting.
    //! \param matrix     N x N coefficient matrix (modified in place).
    //! \param rhs        N-element right-hand side vector (modified in place).
    //! \param solution   Output N-element solution vector.
    //! \param pivotTol   Relative singularity tolerance for pivot checks.
    //! \return           True if the system is non-singular and solved with finite results.
    bool solveLinearSystem(std::vector<std::vector<double>>& matrix,
                           std::vector<double>& rhs,
                           std::vector<double>& solution,
                           double pivotTol = 1e-11);
}

#endif // GeometryUtils_h
