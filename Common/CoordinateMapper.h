#ifndef CoordinateMapper_h
#define CoordinateMapper_h

#include "GeometryUtils.h"

//! Maps bidirectionally between logical 2D grid coordinates [0, cols-1] x [0, rows-1]
//! and window pixel coordinates (top-left origin, X right, Y down).
//! Preserves an isotropic (1:1 aspect ratio) centered square grid with margins on resize.
class CoordinateMapper
{
public:
    //! Constructs a mapper for a grid of (rows x cols) with specified canvas margins.
    CoordinateMapper(int rows = 20,
                     int cols = 20,
                     double marginHorizontal = 48.0,
                     double marginTop = 52.0,
                     double marginBottom = 64.0);

    //! Updates the canvas dimensions in pixels and recomputes centering & scale.
    void setCanvasSize(int width, int height);

    //! Returns the pixel spacing between adjacent grid points.
    double cellPixels() const { return _cellPixels; }

    //! Returns the canvas X/Y pixel coordinate of logical grid origin (0, 0).
    double originX() const { return _originX; }
    double originY() const { return _originY; }

    //! Converts a logical grid point (gx, gy) to canvas pixel coordinates.
    GeometryUtils::Point2D gridToCanvas(const GeometryUtils::Point2D& logicalPos) const;

    //! Converts a canvas pixel coordinate (px, py) to logical grid coordinates.
    GeometryUtils::Point2D canvasToGrid(const GeometryUtils::Point2D& pixelPos) const;

    //! Converts a radius in logical grid units to pixels.
    double gridRadiusToPixels(double logicalRadius) const;

    //! Converts a radius in pixels to logical grid units.
    double pixelRadiusToGrid(double pixelRadius) const;

private:
    void recomputeTransform();

    int _rows;
    int _cols;
    int _canvasWidth;
    int _canvasHeight;
    double _marginHorizontal;
    double _marginTop;
    double _marginBottom;
    double _cellPixels;
    double _originX;
    double _originY;
};

#endif // CoordinateMapper_h
