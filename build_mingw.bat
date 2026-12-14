@echo off
setlocal
cd /d "%~dp0"

echo Building Problem 1 (Circle Rasterization)...
g++ -std=c++11 -O2 -Wall -Wextra -D_STDCALL_SUPPORTED -DGLUT_DISABLE_ATEXIT_HACK -DGLUT_NO_LIB_PRAGMA ^
    -ICommon -IAssignment ^
    Common\GeometryUtils.cpp Common\CoordinateMapper.cpp Common\GridModel.cpp Common\Canvas.cpp ^
    Assignment\CircleRasterizer.cpp Assignment\MyCanvas.cpp Assignment\main.cpp ^
    Assignment\glut32.lib -lopengl32 -lglu32 -o Assignment\Problem1_CircleRasterization.exe
if errorlevel 1 exit /b 1

echo Building Problem 2 (Best-Fit Circle and Best-Fit Ellipse)...
g++ -std=c++11 -O2 -Wall -Wextra -D_STDCALL_SUPPORTED -DGLUT_DISABLE_ATEXIT_HACK -DGLUT_NO_LIB_PRAGMA ^
    -ICommon -IProblem2 ^
    Common\GeometryUtils.cpp Common\CoordinateMapper.cpp Common\GridModel.cpp Common\Canvas.cpp ^
    Problem2\CircleFitter.cpp Problem2\EllipseFitter.cpp Problem2\MyCanvas.cpp Problem2\main.cpp ^
    Problem2\glut32.lib -lopengl32 -lglu32 -o Problem2\Problem2_BestFit.exe
if errorlevel 1 exit /b 1

echo Building Automated Test Suite...
g++ -std=c++11 -O2 -Wall -Wextra ^
    -ICommon -IAssignment -IProblem2 ^
    Common\GeometryUtils.cpp Common\CoordinateMapper.cpp Common\GridModel.cpp ^
    Assignment\CircleRasterizer.cpp Problem2\CircleFitter.cpp Problem2\EllipseFitter.cpp ^
    Tests\TestMain.cpp -o Tests\RunTests.exe
if errorlevel 1 exit /b 1

echo All targets built successfully!
