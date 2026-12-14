#ifndef CircleRasterizer_h
#define CircleRasterizer_h

#include "GeometryUtils.h"
#include "GridModel.h"
#include <string>
#include <utility>
#include <vector>

//! Result of rasterizing a continuous circle onto a discrete 2D grid.
struct RasterizationResult
{
    bool validCircle = false;
    bool hasSelectedPoints = false;
    GeometryUtils::Circle2D originalCircle;
    double innerRadius = 0.0;
    double outerRadius = 0.0;
    std::vector<std::pair<int, int>> selectedIndices;
    std::string statusMessage;
};

//! Performs mathematical circle rasterization onto a GridModel using radial distance error.
//! Completely decoupled from OpenGL rendering.
class CircleRasterizer
{
public:
    //! Rasterizes a circle with logical center and logical radius onto the given grid.
    //! Updates the grid selection state (highlighting selected circumference points).
    //!
    //! Selection strategy:
    //! For a uniform grid of spacing h = 1.0, any horizontal or vertical grid line
    //! intersecting the circle at (x*, y*) has a nearest lattice point within 0.5 * h
    //! along that line, which by triangle inequality satisfies |distance - radius| <= 0.5 * h.
    //! Points satisfying error <= 0.5 * h form a continuous, gap-free band around the
    //! circumference. For sub-cell circles (radius < 0.75 * h) that miss all grid lines,
    //! the nearest enclosing lattice corner(s) minimizing radial error are selected.
    static RasterizationResult rasterize(GridModel& grid,
                                         const GeometryUtils::Point2D& center,
                                         double radius);
};

#endif // CircleRasterizer_h
