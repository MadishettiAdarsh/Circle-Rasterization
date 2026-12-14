#ifndef MyCanvas_h
#define MyCanvas_h

#include "Canvas.h"
#include "CircleRasterizer.h"
#include "CoordinateMapper.h"
#include "GridModel.h"
#include <string>

//! Interactive canvas for Problem 1: Circle Rasterization on a 20x20 grid.
class MyCanvas : public Canvas
{
public:
    MyCanvas();
    virtual ~MyCanvas();

    void display() override;
    void onKeyboard(unsigned char key, int x, int y) override;
    void onMouseButton(int button, int state, int x, int y) override;
    void onMouseMotion(int x, int y) override;

    //! Runs deterministic rasterization scenarios for automated framebuffer capture.
    void setupDemoScene(const std::string& mode, const std::string& outputPpmPath);

private:
    void resetAll();
    void renderGridAndCircles();
    void renderOverlayText();

    GridModel _grid;
    CoordinateMapper _mapper;

    bool _isDragging;
    bool _hasPreview;
    GeometryUtils::Point2D _dragCenter;
    double _dragRadius;

    RasterizationResult _result;
    std::string _statusText;
    std::string _pendingCapturePath;
};

#endif // MyCanvas_h
