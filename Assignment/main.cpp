#include "MyCanvas.h"
#include <string>

int main(int argc, char** argv)
{
    glutInit(&argc, argv);

    MyCanvas* canvas = new MyCanvas();
    canvas->create(620, 660, "Articulus Assignment - Problem 1: Circle Rasterization");

    if (argc >= 4 && std::string(argv[1]) == "--capture") {
        canvas->setupDemoScene(argv[2], argv[3]);
    }

    glutMainLoop();
    return 0;
}
