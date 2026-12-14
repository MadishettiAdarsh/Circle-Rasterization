#ifndef MyCanvas_h
#define MyCanvas_h

#include "Canvas.h"
#include "CircleFitter.h"
#include "CoordinateMapper.h"
#include "EllipseFitter.h"
#include "GridModel.h"
#include <string>

//! Interactive canvas for Problem 2 (Best-Fit Circle) and Extra Credit (Best-Fit Ellipse).
class MyCanvas : public Canvas
{
public:
    MyCanvas();
    virtual ~MyCanvas();

    void display() override;
    void onKeyboard(unsigned char key, int x, int y) override;
    void onMouseButton(int button, int state, int x, int y) override;
    void onMouseMotion(int x, int y) override;

    //! Sets up deterministic scenarios for automated framebuffer screenshot capture.
    void setupDemoScene(const std::string& mode, const std::string& outputPpmPath);

private:
    void resetAll();
    void runCircleFit();
    void runEllipseFit();
    void renderGridAndFits();
    void renderOverlayText();

    GridModel _grid;
    CoordinateMapper _mapper;

    bool _showCircle;
    bool _showEllipse;
    CircleFitResult _circleResult;
    EllipseFitResult _ellipseResult;
    std::string _statusText;
    bool _statusIsError;
    std::string _pendingCapturePath;
};

#endif // MyCanvas_h
