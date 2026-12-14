#ifndef Canvas_h
#define Canvas_h

#include <string>
#include <memory>
#include "glut.h"

//! Canvas represents a 2D window with built-in support for drawing points, circles, ellipses, and text,
//! as well as receiving and processing window refresh, window resize, mouse input, mouse motion,
//! and keyboard input events.
//! The canvas coordinate system origin is located in the upper left hand corner with the X axis
//! pointing right and the Y axis pointing down.
class Canvas
{
public:
    //! Default destructor.
    virtual ~Canvas();
    //! Create a canvas of a specific initial size displaying the given text string in the title bar.
    //! \param width    Initial canvas width in pixels.
    //! \param height   Initial canvas height in pixels.
    //! \param title    Canvas title string.
    void create(GLuint width, GLuint height, const std::string& title);
    //! Receive window resize events.
    //! \param width    New window width in pixels.
    //! \param height   New window height in pixels.
    void reshape(GLuint width, GLuint height);
    //! Receive a window refresh event and redraw the entire canvas.
    virtual void display() = 0;
    //! Receive and process keyboard input events.
    //! \param key      Keyboard character.
    //! \param x        Mouse X coordinate in pixels.
    //! \param y        Mouse Y coordinate in pixels.
    virtual void onKeyboard(unsigned char key, int x, int y) = 0;
    //! Receive and process mouse input events.
    //! \param button   Which mouse button the event is generated for,
    //!                 one of GLUT_LEFT_BUTTON, GLUT_MIDDLE_BUTTON, or GLUT_RIGHT_BUTTON.
    //! \param state    Mouse button state, one of GLUT_UP or GLUT_DOWN.
    //! \param x        Mouse X coordinate in pixels.
    //! \param y        Mouse Y coordinate in pixels.
    virtual void onMouseButton(int button, int state, int x, int y) = 0;
    //! Receive and process mouse drag (active motion) events while a mouse button is held down.
    //! \param x        Mouse X coordinate in pixels.
    //! \param y        Mouse Y coordinate in pixels.
    virtual void onMouseMotion(int x, int y) = 0;
    //! Access the singleton canvas instance.
    static Canvas& GetInstance();
protected:
    //! Default constructor, protected for singleton object.
    Canvas();
    //! Disable copy constructor for singleton object.
    Canvas(const Canvas&) = delete;
    //! Disable assignment operator for singleton object.
    Canvas& operator=(const Canvas&) = delete;
    //! Trigger a window refresh event to redraw the canvas.
    void refresh();
    //! Clear the canvas to the background color.
    void clear();
    //! Show the canvas on the screen.
    void swapBuffers();
    //! Draw a point on the canvas at the specified location using the given RGB color.
    void drawPoint(GLint cx, GLint cy, GLubyte red, GLubyte green, GLubyte blue);
    //! Draw a circle on the canvas at the specified location with the given radius and RGB color.
    void drawCircle(GLint cx, GLint cy, GLuint radius, GLubyte red, GLubyte green, GLubyte blue);
    //! Draw a sub-pixel accurate point with configurable diameter and RGB color.
    void drawPointF(GLfloat cx, GLfloat cy, GLfloat pointSize, GLubyte red, GLubyte green, GLubyte blue);
    //! Draw a smooth sub-pixel accurate circle with configurable line width and RGB color.
    void drawCircleF(GLfloat cx, GLfloat cy, GLfloat radius, GLfloat lineWidth,
                     GLubyte red, GLubyte green, GLubyte blue, int numSlices = 144);
    //! Draw a rotated ellipse using OpenGL line segments.
    //! \param cx           Center X coordinate in canvas pixels.
    //! \param cy           Center Y coordinate in canvas pixels.
    //! \param semiMajor    Semi-major axis length in pixels.
    //! \param semiMinor    Semi-minor axis length in pixels.
    //! \param angleRad     Rotation angle in radians (in canvas coordinate orientation).
    //! \param lineWidth    Stroke width in pixels.
    void drawEllipseF(GLfloat cx, GLfloat cy, GLfloat semiMajor, GLfloat semiMinor,
                      GLfloat angleRad, GLfloat lineWidth,
                      GLubyte red, GLubyte green, GLubyte blue, int numSlices = 180);
    //! Draw a line segment between two canvas pixel points.
    void drawLineF(GLfloat x1, GLfloat y1, GLfloat x2, GLfloat y2, GLfloat lineWidth,
                   GLubyte red, GLubyte green, GLubyte blue);
    //! Draw a small plus-shaped crosshair marker at the given pixel coordinate.
    void drawCrosshair(GLfloat cx, GLfloat cy, GLfloat halfSize, GLfloat lineWidth,
                       GLubyte red, GLubyte green, GLubyte blue);
    //! Draw bitmap text at the specified top-left-origin pixel coordinate.
    void drawText(GLint x, GLint y, const std::string& text,
                  GLubyte red, GLubyte green, GLubyte blue);
    //! Save the current back framebuffer contents as a binary PPM image file.
    bool saveFramebufferPPM(const std::string& filePath) const;
    //! Set the singleton canvas instance.
    static void SetInstance(Canvas* instance);
protected:
    GLuint _width;
    GLuint _height;
    static std::unique_ptr<Canvas> _instance;
};

#endif // Canvas_h
