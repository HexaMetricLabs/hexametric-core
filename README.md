# HexaMetric

HexaMetric calculates the mass and other properties of a part from its geometry and material. The C++ library, command-line application and Qt Quick desktop application share one CMake build. Other applications can use the installed `hexametric::hexametric-core` target.

## Command line

```sh
hexametric-cli --shape pipe --outer-diameter 50 --wall 3 --length 1000 --material aluminium --grade 6061
hexametric-cli --file part.stl --material steel --grade a36
hexametric-cli --file section.dxf --length 1000 --material steel --grade a36
hexametric-cli --list
```

`--list` shows all shapes, their dimensions and all materials. Use `--target-mass` instead of `--length` to get the length for a mass in kg.

STL models must be closed. They don't store their unit, so set it with `--unit` if it isn't mm. A DXF drawing is the cross-section of the part, made of lines, arcs, circles, ellipses or polylines. Closed outlines inside of another one are holes. Splines and blocks aren't supported.

## Library

```cpp
const auto shape = shapes::CreateShape("Pipe", {50_mm, 3_mm, 1000_mm});
const auto& material = materials::FindMaterial("Aluminium", "6061");
const auto mass = interface::Object(*shape, material).GetMass();
```

See [the full example](examples/example_1.cc).

Material values are typical values, and each one names its source in [material.cc](libraries/hexametric-core/src/materials/material.cc). Check them before you rely on a result. To add a material, add a row there. To add a shape, add an entry in [shape_types.cc](libraries/hexametric-core/src/shapes/shape_types.cc). The CLI and the GUI pick both up.

## Dev container

Open the repository in VS Code and choose **Reopen in Container**. The container has every Linux dependency, Qt 5, vcpkg and the MinGW-w64 cross compiler for Windows binaries.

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
