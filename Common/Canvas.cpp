#include "Canvas.h"
#include <cmath>
#include <fstream>
#include <vector>

std::unique_ptr<Canvas> Canvas::_instance;

Canvas::Canvas()
    : _width(0)
    , _height(0)
{
}

Canvas::~Canvas()
{
}

void Canvas::clear()
{
    glClear(GL_COLOR_BUFFER_BIT);
}

void Canvas::swapBuffers()
{
    glutSwapBuffers();
}

void Canvas::drawPoint(GLint cx, GLint cy, GLubyte red, GLubyte green, GLubyte blue)
{
    cy = static_cast<GLint>(_height) - cy;
    glColor3ub(red, green, blue);
    glBegin(GL_POINTS);
    glVertex2f(static_cast<GLfloat>(cx) + 0.5f, static_cast<GLfloat>(cy) + 0.5f);
    glEnd();
}

void Canvas::drawCircle(GLint cx, GLint cy, GLuint radius, GLubyte red, GLubyte green, GLubyte blue)
{
    static const int numSlices = 72;
    static const GLfloat deltaAngle = 2.0f * std::atan2(0.0f, -1.0f) / static_cast<GLfloat>(numSlices);
    cy = static_cast<GLint>(_height) - cy;
    glColor3ub(red, green, blue);
    glBegin(GL_LINE_LOOP);
    GLfloat angle = 0.0f;
    for (int i = 0; i < numSlices; ++i, angle += deltaAngle) {
        glVertex2f(static_cast<GLfloat>(cx) + 0.5f + static_cast<GLfloat>(radius) * std::cos(angle),
                   static_cast<GLfloat>(cy) + 0.5f + static_cast<GLfloat>(radius) * std::sin(angle));
    }
    glEnd();
}

void Canvas::drawPointF(GLfloat cx, GLfloat cy, GLfloat pointSize, GLubyte red, GLubyte green, GLubyte blue)
{
    const GLfloat glY = static_cast<GLfloat>(_height) - cy;
    glPointSize(pointSize);
    glColor3ub(red, green, blue);
    glBegin(GL_POINTS);
    glVertex2f(cx + 0.5f, glY + 0.5f);
    glEnd();
}

void Canvas::drawCircleF(GLfloat cx, GLfloat cy, GLfloat radius, GLfloat lineWidth,
                         GLubyte red, GLubyte green, GLubyte blue, int numSlices)
{
    if (radius <= 0.0f || numSlices < 8) {
        return;
    }
    const GLfloat twoPi = 2.0f * std::atan2(0.0f, -1.0f);
    const GLfloat deltaAngle = twoPi / static_cast<GLfloat>(numSlices);
    const GLfloat glY = static_cast<GLfloat>(_height) - cy;

    glLineWidth(lineWidth);
    glColor3ub(red, green, blue);
    glBegin(GL_LINE_LOOP);
    for (int i = 0; i < numSlices; ++i) {
        const GLfloat angle = static_cast<GLfloat>(i) * deltaAngle;
        glVertex2f(cx + 0.5f + radius * std::cos(angle),
                   glY + 0.5f + radius * std::sin(angle));
    }
    glEnd();
}

void Canvas::drawEllipseF(GLfloat cx, GLfloat cy, GLfloat semiMajor, GLfloat semiMinor,
                          GLfloat angleRad, GLfloat lineWidth,
                          GLubyte red, GLubyte green, GLubyte blue, int numSlices)
{
    if (semiMajor <= 0.0f || semiMinor <= 0.0f || numSlices < 12) {
        return;
    }
    const GLfloat twoPi = 2.0f * std::atan2(0.0f, -1.0f);
    const GLfloat deltaAngle = twoPi / static_cast<GLfloat>(numSlices);
    const GLfloat cosTheta = std::cos(angleRad);
    const GLfloat sinTheta = std::sin(angleRad);

    glLineWidth(lineWidth);
    glColor3ub(red, green, blue);
    glBegin(GL_LINE_LOOP);
    for (int i = 0; i < numSlices; ++i) {
        const GLfloat t = static_cast<GLfloat>(i) * deltaAngle;
        const GLfloat lx = semiMajor * std::cos(t);
        const GLfloat ly = semiMinor * std::sin(t);

        // Rotate in canvas top-left coordinate space, then flip Y for OpenGL bottom-left space.
        const GLfloat px = cx + (lx * cosTheta - ly * sinTheta);
        const GLfloat py = cy + (lx * sinTheta + ly * cosTheta);
        const GLfloat glY = static_cast<GLfloat>(_height) - py;
        glVertex2f(px + 0.5f, glY + 0.5f);
    }
    glEnd();
}

void Canvas::drawLineF(GLfloat x1, GLfloat y1, GLfloat x2, GLfloat y2, GLfloat lineWidth,
                       GLubyte red, GLubyte green, GLubyte blue)
{
    const GLfloat glY1 = static_cast<GLfloat>(_height) - y1;
    const GLfloat glY2 = static_cast<GLfloat>(_height) - y2;
    glLineWidth(lineWidth);
    glColor3ub(red, green, blue);
    glBegin(GL_LINES);
    glVertex2f(x1 + 0.5f, glY1 + 0.5f);
    glVertex2f(x2 + 0.5f, glY2 + 0.5f);
    glEnd();
}

void Canvas::drawCrosshair(GLfloat cx, GLfloat cy, GLfloat halfSize, GLfloat lineWidth,
                           GLubyte red, GLubyte green, GLubyte blue)
{
    drawLineF(cx - halfSize, cy, cx + halfSize, cy, lineWidth, red, green, blue);
    drawLineF(cx, cy - halfSize, cx, cy + halfSize, lineWidth, red, green, blue);
}

void Canvas::drawText(GLint x, GLint y, const std::string& text,
                      GLubyte red, GLubyte green, GLubyte blue)
{
    const GLint glY = static_cast<GLint>(_height) - y;
    glColor3ub(red, green, blue);
    glRasterPos2i(x, glY);
    for (std::size_t i = 0; i < text.size(); ++i) {
        glutBitmapCharacter(GLUT_BITMAP_HELVETICA_12, text[i]);
    }
}

bool Canvas::saveFramebufferPPM(const std::string& filePath) const
{
    if (_width == 0 || _height == 0) {
        return false;
    }
    std::vector<GLubyte> pixels(static_cast<std::size_t>(_width) * static_cast<std::size_t>(_height) * 3u);
    glPixelStorei(GL_PACK_ALIGNMENT, 1);
    glReadBuffer(GL_BACK);
    glReadPixels(0, 0, static_cast<GLsizei>(_width), static_cast<GLsizei>(_height),
                 GL_RGB, GL_UNSIGNED_BYTE, pixels.data());

    std::ofstream out(filePath.c_str(), std::ios::binary);
    if (!out.is_open()) {
        return false;
    }
    out << "P6\n" << _width << " " << _height << "\n255\n";
    // Flip vertically from OpenGL bottom-left origin to top-left image origin.
    const std::size_t rowBytes = static_cast<std::size_t>(_width) * 3u;
    for (GLuint row = 0; row < _height; ++row) {
        const GLuint srcRow = _height - 1 - row;
        out.write(reinterpret_cast<const char*>(pixels.data() + static_cast<std::size_t>(srcRow) * rowBytes),
                  static_cast<std::streamsize>(rowBytes));
    }
    return out.good();
}

void Canvas::refresh()
{
    glutPostRedisplay();
}

void Canvas::reshape(GLuint width, GLuint height)
{
    _width = (width > 0) ? width : 1;
    _height = (height > 0) ? height : 1;
    glViewport(0, 0, static_cast<GLsizei>(_width), static_cast<GLsizei>(_height));
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluOrtho2D(0, _width, 0, _height);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
}

Canvas& Canvas::GetInstance()
{
    return *_instance.get();
}

void Canvas::SetInstance(Canvas* instance)
{
    _instance.reset(instance);
}

void DisplayFunc()
{
    Canvas::GetInstance().display();
}

void ReshapeFunc(int width, int height)
{
    Canvas::GetInstance().reshape(static_cast<GLuint>(width), static_cast<GLuint>(height));
}

void MouseFunc(int button, int state, int x, int y)
{
    Canvas::GetInstance().onMouseButton(button, state, x, y);
}

void MotionFunc(int x, int y)
{
    Canvas::GetInstance().onMouseMotion(x, y);
}

void KeyboardFunc(unsigned char key, int x, int y)
{
    Canvas::GetInstance().onKeyboard(key, x, y);
}

void Canvas::create(GLuint width, GLuint height, const std::string& title)
{
    static const GLfloat pointSize = 10.0f;
    static const GLfloat lineWidth = 1.3f;
    static const GLfloat backColor[4] = { 1.0f, 1.0f, 1.0f, 1.0f };
    _width = (width > 0) ? width : 1;
    _height = (height > 0) ? height : 1;
    glutInitWindowSize(static_cast<int>(_width), static_cast<int>(_height));
    glutInitDisplayMode(GLUT_RGBA | GLUT_DOUBLE);
    glutCreateWindow(title.c_str());
    glDisable(GL_LIGHTING);
    glDisable(GL_DEPTH_TEST);
    glClearColor(backColor[0], backColor[1], backColor[2], backColor[3]);
    glEnable(GL_POINT_SMOOTH);
    glPointSize(pointSize);
    glEnable(GL_LINE_SMOOTH);
    glLineWidth(lineWidth);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glutDisplayFunc(DisplayFunc);
    glutReshapeFunc(ReshapeFunc);
    glutKeyboardFunc(KeyboardFunc);
    glutMouseFunc(MouseFunc);
    glutMotionFunc(MotionFunc);
    Canvas::SetInstance(this);
}
