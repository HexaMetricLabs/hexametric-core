# HexaMetric

HexaMetric calculates physical properties from a part's geometry and material. The C++ library, command-line application and Qt Quick desktop application share one CMake build. Other applications can use the installed `hexametric::hexametric-core` target.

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
build/dev/executables/hexametric-cli/hexametric-cli
```

For the desktop application, install Qt as described in [Setup](docs/SETUP.md) and add `-DHEXAMETRIC_BUILD_GUI=ON`. To run the CLI using only Docker:

```sh
docker build -t hexametric-cli .
docker run --rm hexametric-cli
```

- [Presets, packaging and external consumers](docs/BUILD.md)
- [Runtime data and environment](docs/ENVIRONMENT.md)
- [Tests](docs/TESTS.md)
