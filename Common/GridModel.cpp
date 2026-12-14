#include "GridModel.h"
#include <cmath>
#include <cstddef>
#include <limits>

GridModel::GridModel(int rows, int cols)
    : _rows(rows > 0 ? rows : kDefaultRows)
    , _cols(cols > 0 ? cols : kDefaultCols)
    , _selected(static_cast<std::size_t>(_rows) * static_cast<std::size_t>(_cols), false)
{
}

bool GridModel::isValidIndex(int row, int col) const
{
    return row >= 0 && row < _rows && col >= 0 && col < _cols;
}

GeometryUtils::Point2D GridModel::logicalPosition(int row, int col) const
{
    return GeometryUtils::Point2D(static_cast<double>(col), static_cast<double>(row));
}

bool GridModel::isSelected(int row, int col) const
{
    if (!isValidIndex(row, col)) {
        return false;
    }
    return _selected[static_cast<std::size_t>(indexOf(row, col))];
}

void GridModel::setSelected(int row, int col, bool selected)
{
    if (!isValidIndex(row, col)) {
        return;
    }
    _selected[static_cast<std::size_t>(indexOf(row, col))] = selected;
}

void GridModel::toggleSelected(int row, int col)
{
    if (!isValidIndex(row, col)) {
        return;
    }
    const std::size_t idx = static_cast<std::size_t>(indexOf(row, col));
    _selected[idx] = !_selected[idx];
}

void GridModel::resetAll()
{
    std::fill(_selected.begin(), _selected.end(), false);
}

int GridModel::selectedCount() const
{
    int count = 0;
    for (std::size_t i = 0; i < _selected.size(); ++i) {
        if (_selected[i]) {
            ++count;
        }
    }
    return count;
}

std::vector<GeometryUtils::Point2D> GridModel::getSelectedPoints() const
{
    std::vector<GeometryUtils::Point2D> points;
    for (int r = 0; r < _rows; ++r) {
        for (int c = 0; c < _cols; ++c) {
            if (_selected[static_cast<std::size_t>(indexOf(r, c))]) {
                points.push_back(logicalPosition(r, c));
            }
        }
    }
    return points;
}

std::vector<GeometryUtils::Point2D> GridModel::getAllPoints() const
{
    std::vector<GeometryUtils::Point2D> points;
    points.reserve(static_cast<std::size_t>(pointCount()));
    for (int r = 0; r < _rows; ++r) {
        for (int c = 0; c < _cols; ++c) {
            points.push_back(logicalPosition(r, c));
        }
    }
    return points;
}

bool GridModel::findNearestPoint(const GeometryUtils::Point2D& logicalPos,
                                 double maxLogicalDistance,
                                 int& outRow,
                                 int& outCol) const
{
    if (!GeometryUtils::isFinitePoint(logicalPos) || maxLogicalDistance < 0.0) {
        return false;
    }

    const int approxCol = static_cast<int>(std::lround(logicalPos.x));
    const int approxRow = static_cast<int>(std::lround(logicalPos.y));
    if (!isValidIndex(approxRow, approxCol)) {
        return false;
    }

    const GeometryUtils::Point2D gridPt = logicalPosition(approxRow, approxCol);
    const double distSq = GeometryUtils::distanceSquared(logicalPos, gridPt);
    if (distSq <= maxLogicalDistance * maxLogicalDistance) {
        outRow = approxRow;
        outCol = approxCol;
        return true;
    }
    return false;
}
