# HexaMetric

HexaMetric calculates the mass and other properties of a part from its geometry and material. The C++ library, command-line application and Qt Quick desktop application share one CMake build. Other applications can use the installed `hexametric::hexametric-core` target.

## Command line

```sh
hexametric-cli --shape pipe --outer-diameter 50 --wall 3 --length 1000 --material aluminium --grade 6061
hexametric-cli --file part.stl --material steel --grade a36
hexametric-cli --file outline.dxf --thickness 1 --material gold --grade 18k-yellow --price-per-g 100
hexametric-cli --file part.stl --material plastic --grade pla --infill 20 --price-per-kg 25
hexametric-cli --shape sheet --width 100 --thickness 2 --length 100 --density 1300
hexametric-cli --list
```

`--list` shows all shapes, their dimensions and all materials. A grade can also be given by its UNS or EN number or its common name, such as `S30400`, `1.4301` or `HDPE`. If a material is missing, use `--density` in kg/m³ instead. Use `--target-mass` instead of `--length` to get the length for a mass in kg.

STL models must be closed. They don't store their unit, so set it with `--unit` if it isn't mm. A DXF drawing is the outline of the part, which is extruded by `--thickness`. It can be made of lines, arcs, circles, ellipses or polylines. Closed outlines inside of another one are holes. Splines and blocks aren't supported.

`--infill` estimates the mass of a 3D printed part, in percent. It only works with plastics. The walls, top and bottom are solid and as thick as `--shell`, 1.2 mm by default. Supports are not included, and small parts come out slightly too heavy.

Set a price with `--price-per-g`, `--price-per-kg` or `--price-per-ozt` (troy ounce) to get the cost. Gold, silver, platinum and palladium take the price of the pure metal, and only the pure part is counted: 75 % for 18k gold. The price is not looked up online, and the cost doesn't include work or waste.

## Desktop application

The GUI has the same features. It starts empty: select a shape, or an STL or DXF file, enter the dimensions, and select a material and grade. The part shows as soon as its geometry is complete, and the results as soon as all inputs are.

Drag the part to rotate it, scroll to zoom and drag with the right button to move it. The 3D view needs OpenGL 2 or OpenGL ES 2. Units, prices, the theme and the window layout are remembered, but not the last calculation.

| Shortcut | Action |
|---|---|
| Ctrl+N | New calculation |
| Ctrl+O | Import an STL or DXF file |
| Ctrl+M | Select a material |
| Ctrl+Shift+C | Copy the results |
| Ctrl+E | Export the results as text or CSV |
| Ctrl+, | Settings, such as the dark or light theme |
| Ctrl+0 | Fit the part into the view |
| Ctrl+1 to Ctrl+7 | Isometric, front, top, right, back, left and bottom view |
| Ctrl+G | Show or hide the grid |
| F1 | All shortcuts |

Colors, sizes and controls are in the QML module [HexaMetric.Style](executables/hexametric-gui/qml/HexaMetric/Style). Take them from `Theme` instead of writing them into a component. The module includes the [Roboto](https://github.com/google/roboto) font, which has the Apache 2.0 license.

## Library

```cpp
const auto shape = shapes::CreateShape("Pipe", {50_mm, 3_mm, 1000_mm});
const auto& material = materials::FindMaterial("Aluminium", "6061");
const auto mass = interface::Object(*shape, material).GetMass();
```

See [the full example](examples/example_1.cc).

Material values are typical values, and each one names its source in [material.cc](libraries/hexametric-core/src/materials/material.cc). Check them before you rely on a result. To add a material, add a row there. Plastics are named by ISO 1043, stainless steels use the values of EN 10088. To add a shape, add an entry in [shape_types.cc](libraries/hexametric-core/src/shapes/shape_types.cc). The CLI and the GUI pick both up.

## Dev container

Open the repository in VS Code and choose **Reopen in Container**. The container has every Linux dependency, Qt 5 for Linux and Windows, vcpkg and the MinGW-w64 cross compiler for Windows binaries.

```sh
cmake --preset UnitTestHostDebug && cmake --build --preset UnitTestHostDebug && ctest --preset UnitTestHostDebug
cmake --preset WindowsRelease && cmake --build --preset WindowsRelease
```

The first line builds and tests on Linux. The second builds the Windows `.exe` files, which are not tested in the container. See [Build](docs/BUILD.md) for all presets.

## Build without the container

From the checkout on Debian 12 or Ubuntu 24.04:

```sh
sudo tools/installers/essentials.sh
cmake -S . -B build/dev -G Ninja -DCMAKE_BUILD_TYPE=Debug -DBUILD_TESTS=ON
cmake --build build/dev
ctest --test-dir build/dev --output-on-failure
build/dev/executables/hexametric-cli/hexametric-cli --help
```

For the desktop application, install Qt as described in [Setup](docs/SETUP.md) and add `-DHEXAMETRIC_BUILD_GUI=ON`.

- [Presets, packaging and external consumers](docs/BUILD.md)
- [Tests](docs/TESTS.md)
