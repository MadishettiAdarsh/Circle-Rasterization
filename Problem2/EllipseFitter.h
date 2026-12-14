#ifndef EllipseFitter_h
#define EllipseFitter_h

#include "GeometryUtils.h"
#include <string>
#include <vector>

//! Result of direct algebraic least-squares ellipse fitting.
struct EllipseFitResult
{
    bool success = false;
    GeometryUtils::Ellipse2D ellipse;
    std::string errorMessage;
};

//! Performs Direct Least-Squares Fitting of Ellipses (Halir & Flusser / Fitzgibbon et al.)
//! by solving the constrained conic problem A*x^2 + B*x*y + C*y^2 + D*x + E*y + F = 0
//! subject to 4*A*C - B^2 > 0, then decomposing the quadratic form into center,
//! semi-major axis, semi-minor axis, and rotation angle.
//! Completely decoupled from OpenGL rendering.
class EllipseFitter
{
public:
    //! Fits an ellipse to the supplied 2D points.
    //! Requires at least 5 distinct non-collinear points.
    static EllipseFitResult fit(const std::vector<GeometryUtils::Point2D>& points);
};

#endif // EllipseFitter_h
