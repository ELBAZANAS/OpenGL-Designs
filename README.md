# OpenGL Design Gallery

**32 interactive C++ programs for Windows** · [Build and run](#build-and-run) · [Motion studies](#motion-studies) · [Geometry](#geometry)

[![Saturn and its rings in the Solar System Explorer](docs/images/solar-system-explorer.png)](designs/space/solar-system-explorer/main.cpp)

I made these studies to see how a few lines of math change what appears on screen. A rotation changes the direction a rocket points. A change of camera turns a bouncing ball’s curved path into a vertical line. In two classrooms, lighting and materials give the same kind of space two different moods.

Select a picture to see the full screenshot or a title to open the C++ source.

## Two classrooms

| [![Classic Classroom](docs/images/classic-classroom.png)](docs/images/classic-classroom.png)<br>**[Classic Classroom](designs/environments/classic-classroom/main.cpp)** | [![Modern Classroom](docs/images/modern-classroom.png)](docs/images/modern-classroom.png)<br>**[Modern Classroom](designs/environments/modern-classroom/main.cpp)** |
| :--- | :--- |

Walk between the desks with **W A S D**. Press **L** to see how the light changes, **G** for a guided tour, or **E** to interact with nearby objects. The rooms share a [rendering engine](designs/environments/engine), but each builds its own furniture, walls and details.

## Space and surfaces

| [![Solar System Explorer](docs/images/solar-system-explorer.png)](docs/images/solar-system-explorer.png)<br>**[Solar System Explorer](designs/space/solar-system-explorer/main.cpp)** | [![Rocket Orientation](docs/images/rocket-orientation.png)](docs/images/rocket-orientation.png)<br>**[Rocket Orientation](designs/space/rocket-orientation/main.cpp)** |
| :--- | :--- |

In **Solar System Explorer**, use **0–8** to change focus, **O** for orbit paths and **L** for labels. In **Rocket Orientation**, compare two rockets on the same route. One points toward Earth while the other turns to follow its flight path.

### [Function Surface Explorer](designs/surfaces/function-surface-explorer/main.cpp)

[![A color-mapped sine wave on a three-dimensional grid](docs/images/function-surface-explorer.png)](docs/images/function-surface-explorer.png)

Press **N** to change the function, **K** for contour lines, and **X** to sweep a section across the surface. Try switching off the mesh with **M** to see how much shape the colors alone convey.

## Motion studies

These short loops come from the original recordings. Open a still below for a closer look at the controls.

| A moving frame of reference | Four bars in motion |
| --- | --- |
| ![A ball bouncing on a moving box](docs/motion/moving-platform-bounce.webp) | ![Four linked bars opening into a line](docs/motion/four-bar-unfolding.webp) |
| Press **B** to ride with the box. Watch what happens to the arc. | All three hinges turn together as the four bars unfold. |
| ![A ball tracing a helix](docs/motion/helix-ride.webp) | ![A ball reflecting off the cushions of a pool table](docs/motion/billiard-reflections.webp) |
| The ball circles the center while moving vertically at a steady rate. | Press **S** to shoot and **T** to trace the reflections. |

| [![Single Ramp](docs/images/single-ramp.png)](docs/images/single-ramp.png)<br>**[Single Ramp](designs/motion/single-ramp/main.cpp)** | [![Double Ramp](docs/images/double-ramp.png)](docs/images/double-ramp.png)<br>**[Double Ramp](designs/motion/double-ramp/main.cpp)** | [![Moving Platform Bounce](docs/images/moving-platform-bounce.png)](docs/images/moving-platform-bounce.png)<br>**[Moving Platform Bounce](designs/motion/moving-platform-bounce/main.cpp)** |
| :--- | :--- | :--- |
|[![Helix Ride](docs/images/helix-ride.png)](docs/images/helix-ride.png)<br>**[Helix Ride](designs/motion/helix-ride/main.cpp)**|[![Four-Bar Unfolding](docs/images/four-bar-unfolding.png)](docs/images/four-bar-unfolding.png)<br>**[Four-Bar Unfolding](designs/motion/four-bar-unfolding/main.cpp)**|[![Planet and Twin Moons](docs/images/planet-and-twin-moons.png)](docs/images/planet-and-twin-moons.png)<br>**[Planet and Twin Moons](designs/motion/planet-and-twin-moons/main.cpp)**|
|[![Billiard Reflections](docs/images/billiard-reflections.png)](docs/images/billiard-reflections.png)<br>**[Billiard Reflections](designs/motion/billiard-reflections/main.cpp)**|||

The two ramp studies show how slope affects acceleration. In the double ramp, the ball keeps its speed at the join. In **Planet and Twin Moons**, follow the two smaller orbits as their center moves. Press **R** to restart a motion study or **M** to slow it down.

## Geometry

The first two drawings plot points along curves. The bands and cone extend the idea into three dimensions. Try **V** for vertices, **W** for wireframe and **Space** to pause or resume.

| [![Sine Curve](docs/images/sine-curve.png)](docs/images/sine-curve.png)<br>**[Sine Curve](designs/geometry/sine-curve/main.cpp)** | [![Parametric Ellipse](docs/images/parametric-ellipse.png)](docs/images/parametric-ellipse.png)<br>**[Parametric Ellipse](designs/geometry/parametric-ellipse/main.cpp)** | [![Letter A](docs/images/letter-a.png)](docs/images/letter-a.png)<br>**[Letter A](designs/geometry/letter-a/main.cpp)** |
| :--- | :--- | :--- |
|[![Figure Eight](docs/images/figure-eight.png)](docs/images/figure-eight.png)<br>**[Figure Eight](designs/geometry/figure-eight/main.cpp)**|[![Hexagonal Band](docs/images/hexagonal-band.png)](docs/images/hexagonal-band.png)<br>**[Hexagonal Band](designs/geometry/hexagonal-band/main.cpp)**|[![Circular Band](docs/images/circular-band.png)](docs/images/circular-band.png)<br>**[Circular Band](designs/geometry/circular-band/main.cpp)**|
|[![Open Cone](docs/images/open-cone.png)](docs/images/open-cone.png)<br>**[Open Cone](designs/geometry/open-cone/main.cpp)**|[![Curved Slide](docs/images/curved-slide.png)](docs/images/curved-slide.png)<br>**[Curved Slide](designs/geometry/curved-slide/main.cpp)**|[![Crescent](docs/images/crescent.png)](docs/images/crescent.png)<br>**[Crescent](designs/geometry/crescent/main.cpp)**|
|[![Half Disc](docs/images/half-disc.png)](docs/images/half-disc.png)<br>**[Half Disc](designs/geometry/half-disc/main.cpp)**|[![Double Arc](docs/images/double-arc.png)](docs/images/double-arc.png)<br>**[Double Arc](designs/geometry/double-arc/main.cpp)**||

## Drawing primitives

These nine small programs isolate outlines, filled polygons and color interpolation. Compare the solid squares with the gradient square, then look at how the three rings are constructed.

| [![Spectrum Octagon](docs/images/spectrum-octagon.png)](docs/images/spectrum-octagon.png)<br>**[Spectrum Octagon](designs/primitives/spectrum-octagon/main.cpp)** | [![Three Rings](docs/images/three-rings.png)](docs/images/three-rings.png)<br>**[Three Rings](designs/primitives/three-rings/main.cpp)** | [![Concave Quadrilateral](docs/images/concave-quadrilateral.png)](docs/images/concave-quadrilateral.png)<br>**[Concave Quadrilateral](designs/primitives/concave-quadrilateral/main.cpp)** |
| :--- | :--- | :--- |
|[![Black Square](docs/images/black-square.png)](docs/images/black-square.png)<br>**[Black Square](designs/primitives/black-square/main.cpp)**|[![Right Triangle](docs/images/right-triangle.png)](docs/images/right-triangle.png)<br>**[Right Triangle](designs/primitives/right-triangle/main.cpp)**|[![Clipped Square](docs/images/clipped-square.png)](docs/images/clipped-square.png)<br>**[Clipped Square](designs/primitives/clipped-square/main.cpp)**|
|[![Red Square](docs/images/red-square.png)](docs/images/red-square.png)<br>**[Red Square](designs/primitives/red-square/main.cpp)**|[![Gradient Square](docs/images/gradient-square.png)](docs/images/gradient-square.png)<br>**[Gradient Square](designs/primitives/gradient-square/main.cpp)**|[![Parallel Lines](docs/images/parallel-lines.png)](docs/images/parallel-lines.png)<br>**[Parallel Lines](designs/primitives/parallel-lines/main.cpp)**|

## Build and run

Use Windows x64, a graphics driver with OpenGL 3.3 support, Git, CMake 3.20 or newer, and Visual Studio with the Desktop development with C++ workload and Windows SDK. The programs use GDI+ for text and images.

Open PowerShell at the repository root. The first command downloads the graphics libraries into the local `external` folder. It skips dependencies already present.

```powershell
.\Get-Dependencies.ps1
cmake -S . -B build -A x64
cmake --build build --config Release --parallel
.\build\bin\Release\solar-system-explorer.exe
```

To build just one study, use its folder name as the target.

```powershell
cmake --build build --config Release --target classic-classroom
.\build\bin\Release\classic-classroom.exe
```

Each design has its own `main.cpp`. Shared drawing and camera helpers live in [common](common). The screenshots and motion previews are optional. The programs run locally without an account. Screenshots you take are saved in the working directory. The repository contains source and previews. Original full-length recordings and compiled executables stay local.

## Credits and license

Original code, images and recordings © 2026 [ELBAZANAS](https://github.com/ELBAZANAS). You may use, modify and share them for noncommercial purposes with credit. Keep the [license](LICENSE), link to [this gallery](https://github.com/ELBAZANAS/OpenGL-Designs) and identify your changes. Commercial use requires written permission.

The [dependency script](Get-Dependencies.ps1) retrieves [GLFW 3.4](https://github.com/glfw/glfw/tree/3.4) and its GLAD loader header, [FreeGLUT 3.6.0](https://github.com/freeglut/freeglut/tree/v3.6.0) and [GLM 1.0.1](https://github.com/g-truc/glm/tree/1.0.1). Their original licenses apply.
