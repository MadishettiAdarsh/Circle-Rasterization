#include "MyCanvas.h"
#include <cstdlib>
#include <iostream>
#include <sstream>

namespace
{
    constexpr GLfloat kPointDiameterPx = 10.0f;
    constexpr GLfloat kOriginalCircleWidthPx = 3.5f;
    constexpr GLfloat kBoundCircleWidthPx = 1.2f;
    constexpr GLfloat kPreviewCircleWidthPx = 2.0f;
}

MyCanvas::MyCanvas()
    : _grid(GridModel::kDefaultRows, GridModel::kDefaultCols)
    , _mapper(GridModel::kDefaultRows, GridModel::kDefaultCols)
    , _isDragging(false)
    , _hasPreview(false)
    , _dragCenter(0.0, 0.0)
    , _dragRadius(0.0)
    , _statusText("Left-click and drag anywhere on the grid to rasterize a circle.")
{
}

MyCanvas::~MyCanvas()
{
}

void MyCanvas::resetAll()
{
    _grid.resetAll();
    _isDragging = false;
    _hasPreview = false;
    _dragRadius = 0.0;
    _result = RasterizationResult();
    _statusText = "Grid reset. Left-click and drag to rasterize a new circle.";
}

void MyCanvas::renderGridAndCircles()
{
    _mapper.setCanvasSize(static_cast<int>(_width), static_cast<int>(_height));

    // 1. Draw all unselected (gray) grid points first.
    for (int r = 0; r < _grid.rows(); ++r) {
        for (int c = 0; c < _grid.cols(); ++c) {
            if (!_grid.isSelected(r, c)) {
                const GeometryUtils::Point2D px = _mapper.gridToCanvas(_grid.logicalPosition(r, c));
                drawPointF(static_cast<GLfloat>(px.x), static_cast<GLfloat>(px.y),
                           kPointDiameterPx, 175, 175, 175);
            }
        }
    }

    // 2. Draw live preview circle during drag.
    if (_isDragging && _hasPreview) {
        const GeometryUtils::Point2D centerPx = _mapper.gridToCanvas(_dragCenter);
        drawCrosshair(static_cast<GLfloat>(centerPx.x), static_cast<GLfloat>(centerPx.y),
                      5.0f, 1.5f, 0, 80, 200);
        if (_dragRadius > 1e-4) {
            const GLfloat radiusPx = static_cast<GLfloat>(_mapper.gridRadiusToPixels(_dragRadius));
            drawCircleF(static_cast<GLfloat>(centerPx.x), static_cast<GLfloat>(centerPx.y),
                        radiusPx, kPreviewCircleWidthPx, 0, 70, 210);
        }
    }
    // 3. Draw finalized rasterization circles: thick blue original, thin red inner & outer.
    else if (_result.validCircle) {
        const GeometryUtils::Point2D centerPx = _mapper.gridToCanvas(_result.originalCircle.center);
        const GLfloat origRadiusPx = static_cast<GLfloat>(
            _mapper.gridRadiusToPixels(_result.originalCircle.radius));

        // Original user circle in thick blue.
        drawCircleF(static_cast<GLfloat>(centerPx.x), static_cast<GLfloat>(centerPx.y),
                    origRadiusPx, kOriginalCircleWidthPx, 0, 0, 185);

        // Inner and outer bounding circles in thin red using the exact same center.
        if (_result.hasSelectedPoints) {
            const GLfloat innerPx = static_cast<GLfloat>(_mapper.gridRadiusToPixels(_result.innerRadius));
            const GLfloat outerPx = static_cast<GLfloat>(_mapper.gridRadiusToPixels(_result.outerRadius));
            if (innerPx > 0.0f) {
                drawCircleF(static_cast<GLfloat>(centerPx.x), static_cast<GLfloat>(centerPx.y),
                            innerPx, kBoundCircleWidthPx, 230, 0, 0);
            }
            if (outerPx > 0.0f) {
                drawCircleF(static_cast<GLfloat>(centerPx.x), static_cast<GLfloat>(centerPx.y),
                            outerPx, kBoundCircleWidthPx, 230, 0, 0);
            }
        }
    }

    // 4. Draw selected (blue) grid points on top so they remain crisp over the circles.
    for (int r = 0; r < _grid.rows(); ++r) {
        for (int c = 0; c < _grid.cols(); ++c) {
            if (_grid.isSelected(r, c)) {
                const GeometryUtils::Point2D px = _mapper.gridToCanvas(_grid.logicalPosition(r, c));
                drawPointF(static_cast<GLfloat>(px.x), static_cast<GLfloat>(px.y),
                           kPointDiameterPx, 0, 0, 255);
            }
        }
    }
}

void MyCanvas::renderOverlayText()
{
    drawText(16, 22,
             "Problem 1: Circle Rasterization  |  Drag Left Mouse: Circle  |  C: Clear  |  ESC: Exit",
             40, 40, 40);
    if (!_statusText.empty()) {
        drawText(16, static_cast<GLint>(_height) - 18, _statusText, 60, 60, 60);
    }
}

void MyCanvas::display()
{
    clear();
    renderGridAndCircles();
    renderOverlayText();

    if (!_pendingCapturePath.empty()) {
        saveFramebufferPPM(_pendingCapturePath);
        _pendingCapturePath.clear();
        swapBuffers();
        std::exit(0);
    }

    swapBuffers();
}

void MyCanvas::onMouseButton(int button, int state, int x, int y)
{
    if (button != GLUT_LEFT_BUTTON) {
        return;
    }

    _mapper.setCanvasSize(static_cast<int>(_width), static_cast<int>(_height));
    const GeometryUtils::Point2D logicalPt = _mapper.canvasToGrid(
        GeometryUtils::Point2D(static_cast<double>(x), static_cast<double>(y)));

    if (state == GLUT_DOWN) {
        // Starting a new circle clears any previous result immediately.
        _grid.resetAll();
        _result = RasterizationResult();
        _isDragging = true;
        _hasPreview = true;
        _dragCenter = logicalPt;
        _dragRadius = 0.0;

        std::ostringstream oss;
        oss.precision(2);
        oss << std::fixed << "Center set at (" << _dragCenter.x << ", " << _dragCenter.y
            << ") - drag to set radius...";
        _statusText = oss.str();
        refresh();
    } else if (state == GLUT_UP && _isDragging) {
        _isDragging = false;
        _hasPreview = false;
        _dragRadius = GeometryUtils::distance(_dragCenter, logicalPt);

        _result = CircleRasterizer::rasterize(_grid, _dragCenter, _dragRadius);
        _statusText = _result.statusMessage;
        std::cout << "[Problem 1] " << _statusText << std::endl;
        refresh();
    }
}

void MyCanvas::onMouseMotion(int x, int y)
{
    if (!_isDragging) {
        return;
    }

    _mapper.setCanvasSize(static_cast<int>(_width), static_cast<int>(_height));
    const GeometryUtils::Point2D logicalPt = _mapper.canvasToGrid(
        GeometryUtils::Point2D(static_cast<double>(x), static_cast<double>(y)));
    _dragRadius = GeometryUtils::distance(_dragCenter, logicalPt);

    std::ostringstream oss;
    oss.precision(2);
    oss << std::fixed << "Preview Center: (" << _dragCenter.x << ", " << _dragCenter.y
        << ")  Radius: " << _dragRadius;
    _statusText = oss.str();
    refresh();
}

void MyCanvas::onKeyboard(unsigned char key, int /*x*/, int /*y*/)
{
    switch (key) {
    case 'c':
    case 'C':
        resetAll();
        refresh();
        break;
    case 27: // ESC
        std::exit(0);
        break;
    default:
        break;
    }
}

void MyCanvas::setupDemoScene(const std::string& mode, const std::string& outputPpmPath)
{
    if (mode == "rasterized") {
        const GeometryUtils::Point2D center(12.45, 8.75);
        const double radius = 6.35;
        _result = CircleRasterizer::rasterize(_grid, center, radius);
        _statusText = _result.statusMessage;
    } else {
        resetAll();
        _statusText = "Left-click and drag anywhere on the grid to rasterize a circle.";
    }
    _pendingCapturePath = outputPpmPath;
}
