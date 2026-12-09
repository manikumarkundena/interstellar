# Interstellar 3 — Gravity Laboratory

Native C11, desktop OpenGL, GLU, FreeGLUT and GLSL. Three modes: approximate black-hole ray bending, polygonal orbital laboratory, and a real 3D gravity-well mesh.

## Build (Ubuntu / WSL)
```sh
sudo apt install gcc freeglut3-dev libglu1-mesa-dev
make
./interstellar
```
Run from the repository directory (scene.glsl is loaded at startup).

Controls: 1/2/3 select mode; drag rotates camera; wheel zooms; +/- mass; [/] speed; Space pause; R reset; W wireframe (mesh modes); Z depth test; Esc exit. Sidebar mode buttons and mass slider also work.

The orbital mode uses tessellated spheres, display lists, line loops, transformations and fixed-function lighting. The curvature mode uses triangle strips and grid lines, with a moving marker. The well is a pedagogical height field, not a literal embedding of general relativity. Orbits are analytic and sizes/distances exaggerated. Black-hole ray bending is illustrative, not exact relativity.

Native compilation and graphical performance have not yet been verified on the target machine.
