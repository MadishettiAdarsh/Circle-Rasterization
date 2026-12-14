# Articulus Surgical – C++ Software Engineer Assignment

## Project Overview

This repository contains the complete, modular C++ / OpenGL / GLUT implementation of the **Articulus Surgical C++ Software Engineer Assignment**, built on top of the supplied Visual Studio starter framework (`Canvas` and `MyCanvas`):

1. **Problem 1 – Circle Rasterization (`Assignment/Problem1_CircleRasterization.exe`)**:
   - Displays a centered `20 × 20` grid (`400` evenly spaced gray points) on a white OpenGL canvas.
   - Left mouse button down establishes the exact (unsnapped) circle center; dragging updates the radius `r = sqrt((x2 - x1)^2 + (y2 - y1)^2)` with a live preview circle; releasing the mouse button rasterizes the circumference onto the grid.
   - Highlights the selected circumference points in **blue**, draws the original user circle in **thick blue**, and draws the **inner** and **outer** bounding circles (using the minimum and maximum distances of selected points from the original center) in **thin red**.
   - Starting a new drag immediately clears the previous result and restores the original gray grid.

2. **Problem 2 – Least-Squares Best-Fit Circle & Extra Credit Best-Fit Ellipse (`Problem2/Problem2_BestFit.exe`)**:
   - Displays the same centered `20 × 20` grid of `400` gray points.
   - Clicking near a grid point toggles its state between gray and blue; clicks outside the point hit tolerance are ignored.
   - Pressing **`G`** computes the **Algebraic Least-Squares Best-Fit Circle** via a `3 × 3` normal-equation system solved with Gaussian elimination with partial pivoting, keeping the selected blue points visible.
   - Pressing **`E`** (Optional Extra Credit) computes the **Direct Least-Squares Best-Fit Ellipse** (center, semi-major axis, semi-minor axis, and rotation angle) and renders it with OpenGL line segments.
   - Pressing **`B`** displays both the fitted circle and fitted ellipse simultaneously for comparison.
   - Pressing **`C`** clears all selected points and fitted curves back to the initial gray grid.
   - Pressing **`ESC`** exits the application.

---

## Technologies & Dependencies

- **Language:** C++11 (`std=c++11`, `/W4` / `-Wall -Wextra` clean)
- **Graphics & Windowing:** OpenGL + GLU + GLUT 3.7 (using the supplied `glut.h`, `glut32.lib`, `glut32.dll` — 32-bit `Win32` / `mingw32`)
- **IDE / Compilers Supported:**
  - Microsoft Visual Studio 2013+ (`Assignment.sln` with `Assignment.vcxproj` and `Problem2.vcxproj`, `Win32` Debug & Release)
  - MinGW GCC (`mingw32` 32-bit `g++`, tested with GCC 6.3.0 via `build_mingw.bat`)
- **Standard Library Only:** No third-party math or linear algebra libraries are used; all geometry, Gaussian elimination, and conic decomposition code is original.

---

## Build Instructions

### Option A: MinGW-w64 / MinGW (`g++` 32-bit, included `build_mingw.bat`)

From the `Articulus_Assignment_Submission` directory in Command Prompt or PowerShell:

```bat
build_mingw.bat
```

This builds:
- `Assignment\Problem1_CircleRasterization.exe`
- `Problem2\Problem2_BestFit.exe`
- `Tests\RunTests.exe`

### Option B: Microsoft Visual Studio (2013 or newer)

1. Open `Assignment.sln` in Visual Studio.
2. Select platform **`Win32`** (required to match the supplied 32-bit `glut32.lib` and `glut32.dll`) and configuration **`Debug`** or **`Release`**.
3. Build Solution (`Ctrl+Shift+B`). Both `Assignment` (Problem 1) and `Problem2` (Problem 2 + Extra Credit) will compile and link against `glut32.lib`.

---

## Run Instructions

Ensure `glut32.dll` is in the same directory as the executable (already included in both `Assignment\` and `Problem2\`).

- **Run Problem 1 (Circle Rasterization):**
  ```bat
  Assignment\Problem1_CircleRasterization.exe
  ```
- **Run Problem 2 (Best-Fit Circle & Best-Fit Ellipse):**
  ```bat
  Problem2\Problem2_BestFit.exe
  ```
- **Run Automated Unit & Edge-Case Test Suite:**
  ```bat
  Tests\RunTests.exe
  ```

---

## Controls

### Problem 1 (`Problem1_CircleRasterization.exe`)
| Input | Action |
|---|---|
| **Left Mouse Down** | Reset previous result and set exact (unsnapped) circle center |
| **Left Mouse Drag** | Continuously update radius and render live circle preview |
| **Left Mouse Release** | Finalize circle, rasterize circumference, and draw original + inner/outer circles |
| **`C` / `c`** | Clear grid back to all gray points |
| **`ESC`** | Exit application |

### Problem 2 (`Problem2_BestFit.exe`)
| Input | Action |
|---|---|
| **Left Mouse Click** | Toggle nearest grid point between gray and blue (ignores clicks too far from points) |
| **`G` / `g`** | Compute and display Best-Fit Circle (Least Squares) |
| **`E` / `e`** | Compute and display Best-Fit Ellipse (Extra Credit) |
| **`B` / `b`** | Compute and display both Circle and Ellipse for comparison |
| **`C` / `c`** | Reset all points to gray and clear fitted curves |
| **`ESC`** | Exit application |

---

## Folder Structure

```text
Articulus_Assignment_Submission/
├── Assignment.sln                         # Updated Visual Studio solution (Problem 1 & Problem 2)
├── build_mingw.bat                        # MinGW 32-bit build script for apps and unit tests
├── README.md                              # Project documentation (this file)
├── Algorithm_Explanation.md               # Mathematical & algorithmic derivations
├── Testing_Report.md                      # Build, automated test, and visual verification report
├── Common/                                # Shared framework, mapping, grid, and math utilities
│   ├── Canvas.h / Canvas.cpp              # Extended GLUT Canvas (+ glutMotionFunc, styled primitives)
│   ├── CoordinateMapper.h / .cpp          # Bidirectional logical grid <-> canvas pixel mapping
│   ├── GeometryUtils.h / .cpp             # Point/Circle/Ellipse types, distance, Gaussian elimination
│   ├── GridModel.h / .cpp                 # 20x20 (400-point) grid model & hit-testing
│   └── glut.h                             # Supplied GLUT header
├── Assignment/                            # Problem 1: Circle Rasterization
│   ├── Assignment.vcxproj / .filters      # Updated VS project (original GUID preserved)
│   ├── CircleRasterizer.h / .cpp          # Radial-error circumference selection & bounds
│   ├── MyCanvas.h / MyCanvas.cpp          # Problem 1 UI & mouse drag interaction
│   ├── main.cpp                           # Problem 1 entry point
│   ├── glut.h, glut32.lib, glut32.dll     # Supplied GLUT dependencies
│   └── Problem1_CircleRasterization.exe   # Built 32-bit executable
├── Problem2/                              # Problem 2: Best-Fit Circle & Extra Credit Ellipse
│   ├── Problem2.vcxproj / .filters        # VS project for Problem 2
│   ├── CircleFitter.h / .cpp              # Algebraic least-squares circle fitter
│   ├── EllipseFitter.h / .cpp             # Direct least-squares ellipse fitter (Extra Credit)
│   ├── MyCanvas.h / MyCanvas.cpp          # Problem 2 UI & keyboard/mouse interaction
│   ├── main.cpp                           # Problem 2 entry point
│   ├── glut.h, glut32.lib, glut32.dll     # Supplied GLUT dependencies
│   └── Problem2_BestFit.exe               # Built 32-bit executable
├── Tests/
│   ├── TestMain.cpp                       # 34 automated unit & edge-case tests
│   └── RunTests.exe                       # Built test runner
├── Screenshots/                           # OpenGL framebuffer captures from running executables
│   ├── 01_initial_grid.png
│   ├── 02_problem1_circle_rasterization.png
│   ├── 03_problem2_selected_points.png
│   ├── 04_problem2_best_fit_circle.png
│   └── 05_extra_credit_best_fit_ellipse.png
└── Original_Starter/                      # Untouched backup of the original assignment archive & starter files
```
"# Circle-Rasterization" 
