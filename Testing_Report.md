# Testing Report

## 1. Environment & Build Verification

- **Operating System:** Windows (64-bit host, 32-bit `Win32` / `mingw32` target binaries)
- **Compiler Tested:** MinGW GCC `g++.exe (MinGW.org GCC-6.3.0-1) 6.3.0`, flags `-std=c++11 -O2 -Wall -Wextra`
- **Linked Libraries:** Supplied `glut32.lib` + `glut32.dll`, `-lopengl32`, `-lglu32`
- **Visual Studio Projects:** `Assignment.sln`, `Assignment/Assignment.vcxproj`, and `Problem2/Problem2.vcxproj` are updated for Visual Studio 2013 (`v120`, `Win32` Debug & Release) with all new `.h`/`.cpp` files registered.
  - *Note:* Microsoft Visual Studio / `cl.exe` is not installed on this test machine, so `.sln` compilation via MSBuild was not executed directly here; full C++11 compilation, `-Wall -Wextra` warning checks, linking against the exact supplied `glut32.lib`, and runtime execution against `glut32.dll` were verified with MinGW 32-bit `g++`.

### Build Results (`build_mingw.bat`)
- `Assignment\Problem1_CircleRasterization.exe`: **Built cleanly (exit code 0)**, zero warnings in project source files.
- `Problem2\Problem2_BestFit.exe`: **Built cleanly (exit code 0)**, zero warnings in project source files.
- `Tests\RunTests.exe`: **Built cleanly (exit code 0)**, zero warnings.

---

## 2. Automated Unit & Edge-Case Test Results (`Tests/RunTests.exe`)

All **34 / 34** automated tests executed after the final edit passed (`0 failed`):

| Category | Test Case | Result |
|---|---|---|
| `GridModel` | Dimensions are `20 × 20` | PASS |
| `GridModel` | Total point count equals `400` | PASS |
| `GridModel` | Initial selection count is `0` (all gray) | PASS |
| `GridModel` | Toggle gray -> blue and blue -> gray | PASS |
| `GridModel` | `findNearestPoint` accepts nearby click within `0.38` units | PASS |
| `GridModel` | `findNearestPoint` ignores midpoint click too far from points | PASS |
| `GridModel` | `findNearestPoint` ignores out-of-grid click | PASS |
| `GridModel` | `resetAll` restores all `400` points to gray | PASS |
| `CoordinateMapper` | Bidirectional `gridToCanvas` <-> `canvasToGrid` precision (`< 1e-9`) across `620×660`, `1000×500`, `400×800` | PASS |
| `CoordinateMapper` | Margins maintained across all tested window aspect ratios | PASS |
| `CircleRasterizer` | Normal off-grid circle `(12.45, 8.75), R = 6.35` rasterized | PASS |
| `CircleRasterizer` | Circumference point set size (`40` points, not filled interior) | PASS |
| `CircleRasterizer` | Inner radius `<= R <=` outer radius | PASS |
| `CircleRasterizer` | Every selected point satisfies `|d - R| <= 0.5 * h` | PASS |
| `CircleRasterizer` | Full `360°` angular coverage across all `24` (`15°`) sectors with zero gaps | PASS |
| `CircleRasterizer` | Small sub-cell circle `(10.5, 10.5), R = 0.2` selects `4` nearest corners | PASS |
| `CircleRasterizer` | Zero radius (`R = 0.0`) clears previous selection safely | PASS |
| `CircleRasterizer` | Large off-grid circle (`R = 50.0`) handles empty selection safely | PASS |
| `CircleRasterizer` | Non-finite (`NaN`) center rejected safely | PASS |
| `CircleFitter` | Recovers exact circle `(11.2, 7.6), R = 5.4` within `1e-8` | PASS |
| `CircleFitter` | Exact 3-point circumcircle `(0,0), (6,0), (0,8) -> (3,4), R = 5` | PASS |
| `CircleFitter` | Rejects `0` points safely | PASS |
| `CircleFitter` | Rejects `1` point safely | PASS |
| `CircleFitter` | Rejects `2` points safely | PASS |
| `CircleFitter` | Rejects repeated points with `< 3` distinct points | PASS |
| `CircleFitter` | Rejects `3` collinear points | PASS |
| `CircleFitter` | Rejects nearly collinear points (`(0,0), (10,1e-7), (20,0)`) | PASS |
| `CircleFitter` | Rejects `Infinity` coordinates | PASS |
| `CircleFitter` | Rejects `NaN` coordinates | PASS |
| `EllipseFitter` | Recovers exact rotated ellipse `(10.3, 8.9), a = 6.5, b = 3.2, theta = 32°` within `1e-6` | PASS |
| `EllipseFitter` | Handles circular point sets (`a ≈ b ≈ 4.5`) accurately | PASS |
| `EllipseFitter` | Rejects `< 5` distinct points | PASS |
| `EllipseFitter` | Rejects `5` collinear points | PASS |

---

## 3. OpenGL Framebuffer & Visual Verification

Both compiled executables (`Problem1_CircleRasterization.exe` and `Problem2_BestFit.exe`) were executed against `glut32.dll` and real OpenGL framebuffer screenshots were captured and visually inspected:

1. [`Screenshots/01_initial_grid.png`](Screenshots/01_initial_grid.png): Verified centered `20 × 20` gray grid (`400` points) on a white background with control prompt.
2. [`Screenshots/02_problem1_circle_rasterization.png`](Screenshots/02_problem1_circle_rasterization.png): Verified Problem 1 rasterization for unsnapped center `(12.45, 8.75)`, radius `6.35` -> `40` blue points, thick blue original circle, thin red inner circle (`5.87`) and outer circle (`6.83`).
3. [`Screenshots/03_problem2_selected_points.png`](Screenshots/03_problem2_selected_points.png): Verified Problem 2 `12` selected blue points on the `20 × 20` grid.
4. [`Screenshots/04_problem2_best_fit_circle.png`](Screenshots/04_problem2_best_fit_circle.png): Verified Problem 2 least-squares fitted circle (`Center: (9.16, 9.39), R: 5.60, RMS Err: 0.22`) rendered in blue while keeping all `12` selected blue points visible.
5. [`Screenshots/05_extra_credit_best_fit_ellipse.png`](Screenshots/05_extra_credit_best_fit_ellipse.png): Verified Extra Credit rotated best-fit ellipse (`Center: (9.50, 9.50), a: 7.29, b: 3.67, Angle: 24.64 deg`) rendered with OpenGL line segments.
