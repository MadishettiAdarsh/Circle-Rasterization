#include "CoordinateMapper.h"
#include <algorithm>

CoordinateMapper::CoordinateMapper(int rows,
                                   int cols,
                                   double marginHorizontal,
                                   double marginTop,
                                   double marginBottom)
    : _rows(rows > 1 ? rows : 2)
    , _cols(cols > 1 ? cols : 2)
    , _canvasWidth(600)
    , _canvasHeight(640)
    , _marginHorizontal(marginHorizontal)
    , _marginTop(marginTop)
    , _marginBottom(marginBottom)
    , _cellPixels(1.0)
    , _originX(marginHorizontal)
    , _originY(marginTop)
{
    recomputeTransform();
}

void CoordinateMapper::setCanvasSize(int width, int height)
{
    _canvasWidth = (width > 1) ? width : 1;
    _canvasHeight = (height > 1) ? height : 1;
    recomputeTransform();
}

void CoordinateMapper::recomputeTransform()
{
    const double availWidth = std::max(1.0, static_cast<double>(_canvasWidth) - 2.0 * _marginHorizontal);
    const double availHeight = std::max(1.0, static_cast<double>(_canvasHeight) - _marginTop - _marginBottom);

    const double spanCols = static_cast<double>(_cols - 1);
    const double spanRows = static_cast<double>(_rows - 1);

    // Uniform scale keeps circles circular and preserves isotropic spacing.
    _cellPixels = std::min(availWidth / spanCols, availHeight / spanRows);
    if (_cellPixels < 1.0) {
        _cellPixels = 1.0;
    }

    const double gridPixelWidth = spanCols * _cellPixels;
    const double gridPixelHeight = spanRows * _cellPixels;

    _originX = _marginHorizontal + 0.5 * (availWidth - gridPixelWidth);
    _originY = _marginTop + 0.5 * (availHeight - gridPixelHeight);
}

GeometryUtils::Point2D CoordinateMapper::gridToCanvas(const GeometryUtils::Point2D& logicalPos) const
{
    return GeometryUtils::Point2D(
        _originX + logicalPos.x * _cellPixels,
        _originY + logicalPos.y * _cellPixels
    );
}

GeometryUtils::Point2D CoordinateMapper::canvasToGrid(const GeometryUtils::Point2D& pixelPos) const
{
    return GeometryUtils::Point2D(
        (pixelPos.x - _originX) / _cellPixels,
        (pixelPos.y - _originY) / _cellPixels
    );
}

double CoordinateMapper::gridRadiusToPixels(double logicalRadius) const
{
    return logicalRadius * _cellPixels;
}

double CoordinateMapper::pixelRadiusToGrid(double pixelRadius) const
{
    return pixelRadius / _cellPixels;
}
