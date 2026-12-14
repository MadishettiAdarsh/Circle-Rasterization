# Algorithm Explanation

This document details the mathematical foundations, coordinate transformations, algorithms, and edge-case handling implemented across `Common/`, `Assignment/` (Problem 1), and `Problem2/` (Problem 2 + Extra Credit).

---

## 1. Grid Generation (`GridModel`)

- `GridModel` models a uniform `20 × 20` lattice (`400` total points) in logical grid coordinates:
  $$(x_{r,c}, y_{r,c}) = (c, r), \quad c \in \{0, 1, \dots, 19\}, \; r \in \{0, 1, \dots, 19\}$$
- The logical spacing between adjacent horizontal or vertical neighbors is $h = 1.0$.
- Each point stores a boolean selection state (`false` = gray, `true` = blue), initialized to `false` for all 400 points.
- For Problem 2 click selection, `GridModel::findNearestPoint` rounds the continuous logical click position `(gx, gy)` to the nearest integer indices `(round(gy), round(gx))`, checks index bounds, and accepts the toggle only if the Euclidean distance to that point is within `0.38` logical units. Clicks in empty space between grid points or outside the grid are safely ignored.

---

## 2. Coordinate Mapping (`CoordinateMapper`)

To maintain strict separation between **logical grid space** (`[0, 19] × [0, 19]`) and **canvas pixel space** (`[0, width] × [0, height]`):

1. Given canvas dimensions `(W, H)` and margins (`marginH = 48 px`, `marginTop = 52 px`, `marginBottom = 64 px`), the available drawing rectangle is:
   $$W_{\text{avail}} = \max(1, W - 2 \cdot \text{marginH}), \quad H_{\text{avail}} = \max(1, H - \text{marginTop} - \text{marginBottom})$$
2. An **isotropic scale** (uniform pixels per grid unit) preserves circular geometry regardless of window aspect ratio:
   $$s = \min\left(\frac{W_{\text{avail}}}{19}, \; \frac{H_{\text{avail}}}{19}\right)$$
3. The grid origin `(originX, originY)` centers the `19s × 19s` grid inside the available area:
   $$\text{originX} = \text{marginH} + \frac{W_{\text{avail}} - 19s}{2}, \quad \text{originY} = \text{marginTop} + \frac{H_{\text{avail}} - 19s}{2}$$
4. Bidirectional mappings are exact inverses:
   $$\text{gridToCanvas}(g_x, g_y) = (\text{originX} + s \cdot g_x, \; \text{originY} + s \cdot g_y)$$
   $$\text{canvasToGrid}(p_x, p_y) = \left(\frac{p_x - \text{originX}}{s}, \; \frac{p_y - \text{originY}}{s}\right)$$

Because all geometric state (drag center, radius, selected points, fitted circle, fitted ellipse) is stored in logical grid units, resizing the window recomputes `CoordinateMapper` and re-renders everything centered and undistorted.

---

## 3. Circle Rasterization (`CircleRasterizer` – Problem 1)

### Continuous Dragging & Unsnapped Center
- On `GLUT_DOWN`, the pixel coordinate is mapped via `canvasToGrid` to a floating-point logical center $(c_x, c_y)$ **without snapping** to integer grid indices.
- During `onMouseMotion`, the radius is updated continuously using:
  $$r = \sqrt{(x_2 - x_1)^2 + (y_2 - y_1)^2}$$

### Nearest-Circumference Selection Criterion
For each grid point $p_{r,c} = (c, r)$, we compute:
$$d_{r,c} = \sqrt{(c - c_x)^2 + (r - c_y)^2}, \qquad \text{error}_{r,c} = |d_{r,c} - r|$$

We select all grid points satisfying:
$$|d_{r,c} - r| \le \frac{h}{2} = 0.5$$

**Mathematical Justification (Gap-Free Coverage):**
Consider any horizontal grid line $y = r$ that intersects the circle at $(x^*, r)$. The nearest grid point on that line is $c^* = \operatorname{round}(x^*)$, which satisfies $|c^* - x^*| \le 0.5$. Since the circle point $(x^*, r)$ has distance $R$ from the center, by the triangle inequality:
$$\left|d(p_{r, c^*}, C) - R\right| = \left|d((c^*, r), C) - d((x^*, r), C)\right| \le \|(c^*, r) - (x^*, r)\| = |c^* - x^*| \le 0.5$$
By symmetry, the exact same bound holds at every vertical grid-line intersection $x = c$. Consequently, the band $|d - R| \le 0.5$ is guaranteed to capture the nearest lattice point at every horizontal and vertical grid crossing around all $360^\circ$, preventing angular gaps while selecting only the thin 1-to-2-point circumference band rather than the circle interior.

### Boundary & Degenerate Cases
- **Sub-cell circles ($0 < r < 0.75 h$):** If a tiny circle fits strictly inside a single `1 × 1` grid cell without crossing any grid line, the `0.5` band may be empty; the rasterizer falls back to selecting the grid corner(s) minimizing $\text{error}_{r,c}$ (within $10^{-6}$ ties, selecting all 4 corners symmetrically when centered at a cell midpoint).
- **Zero radius ($r \le 10^{-4}$):** Rejected cleanly without drawing invalid circles; the grid remains gray.
- **Off-grid / huge circles:** If no point lies within $0.5$ of the circumference for $r \ge 0.75 h$, the empty selection is handled safely without drawing bounding circles.

---

## 4. Inner and Outer Circle Calculation (`CircleRasterizer` – Problem 1)

Given the non-empty set $S$ of selected circumference grid points and the original unsnapped center $C$:
$$r_{\text{inner}} = \min_{p \in S} \|p - C\|_2, \qquad r_{\text{outer}} = \max_{p \in S} \|p - C\|_2$$

Both bounding circles are rendered in thin red centered at the exact same $C$ as the thick blue original circle. Every selected blue point lies within the closed annulus $[r_{\text{inner}}, r_{\text{outer}}]$, with the innermost and outermost selected points lying directly on the inner and outer red circles.

---

## 5. Algebraic Least-Squares Circle Fitting (`CircleFitter` – Problem 2)

Starting from the circle equation:
$$(x - a)^2 + (y - b)^2 = r^2 \iff x^2 + y^2 + Ax + By + C = 0$$
where $A = -2a$, $B = -2b$, and $C = a^2 + b^2 - r^2$.

### Centroid Conditioning
To improve the numerical conditioning of the normal matrix when points are clustered away from the origin, we shift coordinates by the sample mean $(\bar{x}, \bar{y})$:
$$u_i = x_i - \bar{x}, \quad v_i = y_i - \bar{y}$$

### $3 \times 3$ Normal-Equation System
Minimizing the algebraic residual sum of squares $\sum_{i=1}^N (u_i^2 + v_i^2 + A' u_i + B' v_i + C')^2$ yields the $3 \times 3$ normal system:
$$
\begin{bmatrix}
\sum u_i^2 & \sum u_i v_i & \sum u_i \\
\sum u_i v_i & \sum v_i^2 & \sum v_i \\
\sum u_i & \sum v_i & N
\end{bmatrix}
\begin{bmatrix} A' \\ B' \\ C' \end{bmatrix}
=
\begin{bmatrix}
-\sum u_i (u_i^2 + v_i^2) \\
-\sum v_i (u_i^2 + v_i^2) \\
-\sum (u_i^2 + v_i^2)
\end{bmatrix}
$$

After solving for $(A', B', C')$:
$$a = \bar{x} - \frac{A'}{2}, \qquad b = \bar{y} - \frac{B'}{2}, \qquad r = \sqrt{\frac{A'^2 + B'^2}{4} - C'}$$

---

## 6. Gaussian Elimination with Partial Pivoting (`GeometryUtils::solveLinearSystem`)

Both `CircleFitter` and `EllipseFitter` share `GeometryUtils::solveLinearSystem`:
1. **Validation & Scaling:** Verifies all matrix and RHS entries are finite and computes `matrixScale = max_{r,c} |M[r][c]|`.
2. **Partial Pivoting:** At each column `k`, selects the row `p >= k` maximizing `|M[p][k]|` and swaps rows `k` and `p` in both `M` and `rhs`.
3. **Singularity Guard:** Rejects the system if `|M[k][k]| <= pivotTol * matrixScale` (`pivotTol = 1e-11`).
4. **Elimination & Back Substitution:** Eliminates entries below the pivot, then solves upper-triangular rows from bottom to top, verifying every solution component is finite.

---

## 7. Invalid Input Handling (`CircleFitter` & `EllipseFitter`)

Both fitters validate inputs before and after solving:
- **NaN / Infinity:** Checked on every input point (`std::isfinite`) and every computed output parameter.
- **Repeated Points:** Deduplicated within `1e-7` Euclidean tolerance before checking minimum point counts.
- **Insufficient Points:** Rejects `0`, `1`, or `2` distinct points for circle fitting (and `< 5` for ellipse fitting) with clear diagnostic messages.
- **Collinear & Nearly Collinear Points:** Evaluates the $2 \times 2$ covariance determinant $\Delta_{\text{cov}} = S_{uu} S_{vv} - S_{uv}^2$ against the squared trace $(S_{uu} + S_{vv})^2$; if $\Delta_{\text{cov}} \le 10^{-8} (S_{uu} + S_{vv})^2$, points are flagged as collinear or nearly collinear.
- **Singular Matrix / Negative Radius Squared:** Handled via scale-aware pivot checks in Gaussian elimination and explicit check `radiusSq > 1e-12` before taking `std::sqrt(radiusSq)`.

---

## 8. Best-Fit Ellipse (Optional Extra Credit – `EllipseFitter`)

`EllipseFitter` implements **Direct Least-Squares Fitting of Ellipses** (Halíř & Flusser, 1998 formulation of Fitzgibbon et al.):
1. Normalizes points by centroid and RMS scale to $(u_i, v_i)$.
2. Builds the quadratic and linear scatter matrices $S_1 = D_1^T D_1$, $S_2 = D_1^T D_2$, $S_3 = D_2^T D_2$, computes $T = -S_3^{-1} S_2^T$ via `GeometryUtils::solveLinearSystem`, and forms the $3 \times 3$ reduced matrix $M = C_1^{-1}(S_1 + S_2 T)$ enforcing the ellipse constraint $4AC - B^2 > 0$.
3. Extracts the 3 real eigenvalues of $M$ via the depressed cubic trigonometric solver and computes each nullspace vector via row cross products, selecting the eigenvector satisfying $4AC - B^2 > 0$.
4. Recovers $(A, B, C, D, E, F)$ and decomposes the quadratic form into center $(c_x, c_y)$, rotation angle $\theta = \frac{1}{2}\operatorname{atan2}(B, A - C)$, and semi-major / semi-minor axes $(a, b)$ with $a \ge b$, then renders the rotated ellipse using OpenGL `GL_LINE_LOOP` segments in `Canvas::drawEllipseF`.
