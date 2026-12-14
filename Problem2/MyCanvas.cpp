#include "MyCanvas.h"
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <sstream>

namespace
{
    constexpr GLfloat kPointDiameterPx = 10.0f;
    constexpr GLfloat kCircleWidthPx = 3.0f;
    constexpr GLfloat kEllipseWidthPx = 2.6f;
    constexpr double kClickToleranceGridUnits = 0.38;
}

MyCanvas::MyCanvas()
    : _grid(GridModel::kDefaultRows, GridModel::kDefaultCols)
    , _mapper(GridModel::kDefaultRows, GridModel::kDefaultCols)
    , _showCircle(false)
    , _showEllipse(false)
    , _statusText("Click grid points to select/deselect. Press G: Fit Circle | E: Fit Ellipse | C: Clear")
    , _statusIsError(false)
{
}

MyCanvas::~MyCanvas()
{
}

void MyCanvas::resetAll()
{
    _grid.resetAll();
    _showCircle = false;
    _showEllipse = false;
    _circleResult = CircleFitResult();
    _ellipseResult = EllipseFitResult();
    _statusIsError = false;
    _statusText = "Grid cleared. Click points to select, then press G (Circle) or E (Ellipse).";
}

void MyCanvas::runCircleFit()
{
    const std::vector<GeometryUtils::Point2D> selected = _grid.getSelectedPoints();
    _circleResult = CircleFitter::fit(selected);

    if (!_circleResult.success) {
        _showCircle = false;
        _statusIsError = true;
        _statusText = "Error: " + _circleResult.errorMessage;
        std::cout << "[Problem 2 - Circle Fit Error] " << _circleResult.errorMessage << std::endl;
        return;
    }

    _showCircle = true;
    _statusIsError = false;
    std::ostringstream oss;
    oss.precision(2);
    oss << std::fixed
        << "Best-Fit Circle | Center: (" << _circleResult.circle.center.x << ", "
        << _circleResult.circle.center.y << ")  R: " << _circleResult.circle.radius
        << "  RMS Err: " << _circleResult.rmsRadialError;
    _statusText = oss.str();
    std::cout << "[Problem 2] " << _statusText << std::endl;
}

void MyCanvas::runEllipseFit()
{
    const std::vector<GeometryUtils::Point2D> selected = _grid.getSelectedPoints();
    _ellipseResult = EllipseFitter::fit(selected);

    if (!_ellipseResult.success) {
        _showEllipse = false;
        _statusIsError = true;
        _statusText = "Error: " + _ellipseResult.errorMessage;
        std::cout << "[Problem 2 - Ellipse Fit Error] " << _ellipseResult.errorMessage << std::endl;
        return;
    }

    _showEllipse = true;
    _statusIsError = false;
    const double angleDeg = _ellipseResult.ellipse.angleRad * 180.0 / GeometryUtils::kPi;
    std::ostringstream oss;
    oss.precision(2);
    oss << std::fixed
        << "Best-Fit Ellipse | Center: (" << _ellipseResult.ellipse.center.x << ", "
        << _ellipseResult.ellipse.center.y << ")  a: " << _ellipseResult.ellipse.semiMajor
        << "  b: " << _ellipseResult.ellipse.semiMinor
        << "  Angle: " << angleDeg << " deg";
    _statusText = oss.str();
    std::cout << "[Extra Credit] " << _statusText << std::endl;
}

void MyCanvas::renderGridAndFits()
{
    _mapper.setCanvasSize(static_cast<int>(_width), static_cast<int>(_height));

    // 1. Draw unselected gray grid points.
    for (int r = 0; r < _grid.rows(); ++r) {
        for (int c = 0; c < _grid.cols(); ++c) {
            if (!_grid.isSelected(r, c)) {
                const GeometryUtils::Point2D px = _mapper.gridToCanvas(_grid.logicalPosition(r, c));
                drawPointF(static_cast<GLfloat>(px.x), static_cast<GLfloat>(px.y),
                           kPointDiameterPx, 175, 175, 175);
            }
        }
    }

    // 2. Draw fitted circle (Problem 2) in thick blue.
    if (_showCircle && _circleResult.success) {
        const GeometryUtils::Point2D centerPx = _mapper.gridToCanvas(_circleResult.circle.center);
        const GLfloat radiusPx = static_cast<GLfloat>(_mapper.gridRadiusToPixels(_circleResult.circle.radius));
        drawCircleF(static_cast<GLfloat>(centerPx.x), static_cast<GLfloat>(centerPx.y),
                    radiusPx, kCircleWidthPx, 0, 0, 195);
        drawCrosshair(static_cast<GLfloat>(centerPx.x), static_cast<GLfloat>(centerPx.y),
                      5.0f, 1.5f, 0, 0, 195);
    }

    // 3. Draw fitted ellipse (Extra Credit) in crisp emerald green using OpenGL line segments.
    if (_showEllipse && _ellipseResult.success) {
        const GeometryUtils::Point2D centerPx = _mapper.gridToCanvas(_ellipseResult.ellipse.center);
        const GLfloat majorPx = static_cast<GLfloat>(_mapper.gridRadiusToPixels(_ellipseResult.ellipse.semiMajor));
        const GLfloat minorPx = static_cast<GLfloat>(_mapper.gridRadiusToPixels(_ellipseResult.ellipse.semiMinor));
        drawEllipseF(static_cast<GLfloat>(centerPx.x), static_cast<GLfloat>(centerPx.y),
                     majorPx, minorPx, static_cast<GLfloat>(_ellipseResult.ellipse.angleRad),
                     kEllipseWidthPx, 0, 145, 70);
        drawCrosshair(static_cast<GLfloat>(centerPx.x), static_cast<GLfloat>(centerPx.y),
                      5.0f, 1.5f, 0, 145, 70);
    }

    // 4. Keep selected blue points clearly visible on top of fitted curves.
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
             "Problem 2: Least-Squares Fitting  |  Click: Toggle Point  |  G: Circle  |  E: Ellipse  |  C: Clear  |  ESC: Exit",
             40, 40, 40);
    if (!_statusText.empty()) {
        const GLubyte r = _statusIsError ? 200 : 50;
        const GLubyte g = _statusIsError ? 20 : 50;
        const GLubyte b = _statusIsError ? 20 : 50;
        drawText(16, static_cast<GLint>(_height) - 18, _statusText, r, g, b);
    }
}

void MyCanvas::display()
{
    clear();
    renderGridAndFits();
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
    if (button != GLUT_LEFT_BUTTON || state != GLUT_DOWN) {
        return;
    }

    _mapper.setCanvasSize(static_cast<int>(_width), static_cast<int>(_height));
    const GeometryUtils::Point2D logicalPt = _mapper.canvasToGrid(
        GeometryUtils::Point2D(static_cast<double>(x), static_cast<double>(y)));

    int row = -1;
    int col = -1;
    if (_grid.findNearestPoint(logicalPt, kClickToleranceGridUnits, row, col)) {
        _grid.toggleSelected(row, col);
        _statusIsError = false;
        std::ostringstream oss;
        oss << "Selected points: " << _grid.selectedCount()
            << "  |  Press G for Best-Fit Circle, E for Best-Fit Ellipse, C to Clear.";
        _statusText = oss.str();
        refresh();
    }
}

void MyCanvas::onMouseMotion(int /*x*/, int /*y*/)
{
    // Problem 2 uses discrete click-to-toggle rather than drag interaction.
}

void MyCanvas::onKeyboard(unsigned char key, int /*x*/, int /*y*/)
{
    switch (key) {
    case 'g':
    case 'G':
        _showEllipse = false;
        runCircleFit();
        refresh();
        break;
    case 'e':
    case 'E':
        _showCircle = false;
        runEllipseFit();
        refresh();
        break;
    case 'b':
    case 'B':
        // Optional comparison mode: fit and show both circle and ellipse simultaneously.
        runCircleFit();
        if (_circleResult.success) {
            runEllipseFit();
        }
        refresh();
        break;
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
    resetAll();
    if (mode == "selected" || mode == "circle") {
        // Points sampled roughly around circle center (9.5, 9.5), radius ~5.6.
        const int coords[][2] = {
            {4, 8}, {4, 11}, {5, 6}, {5, 13}, {7, 4}, {12, 4},
            {14, 6}, {15, 9}, {14, 12}, {12, 14}, {8, 15}, {6, 13}
        };
        for (std::size_t i = 0; i < sizeof(coords) / sizeof(coords[0]); ++i) {
            _grid.setSelected(coords[i][0], coords[i][1], true);
        }
        if (mode == "circle") {
            runCircleFit();
        } else {
            _statusText = "Selected points: 12  |  Press G for Best-Fit Circle, E for Best-Fit Ellipse, C to Clear.";
        }
    } else if (mode == "ellipse") {
        // Points sampled around a rotated ellipse on the 20x20 grid:
        // center (9.5, 9.5), a=7.0, b=3.8, angle = 30 deg.
        _grid.resetAll();
        const double cx = 9.5;
        const double cy = 9.5;
        const double a = 7.0;
        const double b = 3.8;
        const double theta = 30.0 * GeometryUtils::kPi / 180.0;
        for (int k = 0; k < 14; ++k) {
            const double t = (2.0 * GeometryUtils::kPi * k) / 14.0;
            const double lx = a * std::cos(t);
            const double ly = b * std::sin(t);
            const int c = static_cast<int>(std::lround(cx + lx * std::cos(theta) - ly * std::sin(theta)));
            const int r = static_cast<int>(std::lround(cy + lx * std::sin(theta) + ly * std::cos(theta)));
            _grid.setSelected(r, c, true);
        }
        runEllipseFit();
    }
    _pendingCapturePath = outputPpmPath;
}
