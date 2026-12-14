#ifndef GridModel_h
#define GridModel_h

#include "GeometryUtils.h"
#include <vector>

//! Manages a regular 2D grid of points in logical space [0, cols-1] x [0, rows-1]
//! along with per-point selection state (false = gray, true = blue).
class GridModel
{
public:
    static constexpr int kDefaultRows = 20;
    static constexpr int kDefaultCols = 20;

    explicit GridModel(int rows = kDefaultRows, int cols = kDefaultCols);

    int rows() const { return _rows; }
    int cols() const { return _cols; }
    int pointCount() const { return _rows * _cols; }

    //! Logical spacing between adjacent grid points (1.0 in logical grid coordinates).
    double gridSpacing() const { return 1.0; }

    //! Returns true if (row, col) is within grid bounds.
    bool isValidIndex(int row, int col) const;

    //! Returns the logical coordinate (x = col, y = row) for the given grid cell.
    GeometryUtils::Point2D logicalPosition(int row, int col) const;

    //! Returns whether the specified grid point is currently selected (blue).
    bool isSelected(int row, int col) const;

    //! Sets the selection state of a grid point.
    void setSelected(int row, int col, bool selected);

    //! Toggles the selection state of a grid point.
    void toggleSelected(int row, int col);

    //! Resets all grid points to unselected (gray).
    void resetAll();

    //! Returns the number of currently selected points.
    int selectedCount() const;

    //! Returns the logical coordinates of all currently selected points.
    std::vector<GeometryUtils::Point2D> getSelectedPoints() const;

    //! Returns the logical coordinates of all grid points.
    std::vector<GeometryUtils::Point2D> getAllPoints() const;

    //! Finds the nearest grid point to logicalPos if within maxLogicalDistance.
    //! \return True if a point was found within threshold; outRow and outCol receive its indices.
    bool findNearestPoint(const GeometryUtils::Point2D& logicalPos,
                          double maxLogicalDistance,
                          int& outRow,
                          int& outCol) const;

private:
    int indexOf(int row, int col) const { return row * _cols + col; }

    int _rows;
    int _cols;
    std::vector<bool> _selected;
};

#endif // GridModel_h
