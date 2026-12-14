#ifndef CircleFitter_h
#define CircleFitter_h

#include "GeometryUtils.h"
#include <string>
#include <vector>

//! Result of algebraic least-squares circle fitting.
struct CircleFitResult
{
    bool success = false;
    GeometryUtils::Circle2D circle;
    double rmsRadialError = 0.0;
    std::string errorMessage;
};

//! Performs algebraic least-squares circle fitting:
//!   (x - a)^2 + (y - b)^2 = r^2  <=>  x^2 + y^2 + A*x + B*y + C = 0
//! Constructs the 3x3 normal-equation system in centroid-centered coordinates
//! and solves it using Gaussian elimination with partial pivoting.
//! Completely decoupled from OpenGL rendering.
class CircleFitter
{
public:
    //! Fits a circle to the supplied 2D points using algebraic least squares.
    //! Handles invalid inputs safely (0/1/2 points, duplicates, collinear/nearly collinear
    //! points, singular normal matrix, non-positive radius squared, NaN/Inf).
    static CircleFitResult fit(const std::vector<GeometryUtils::Point2D>& points);
};

#endif // CircleFitter_h
