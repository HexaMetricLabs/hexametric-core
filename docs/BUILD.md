# Build and install

Run `cmake --preset NAME` followed by `cmake --build --preset NAME` from the repository root.

| Preset | Output |
|---|---|
| dev | Debug shared libraries, CLI, example and tests |
| desktop | dev plus the Qt Quick GUI |
| vcpkg-dev | dev using the pinned Lua and GoogleTest ports |
| release | Release shared libraries and CLI |
| static | Release static libraries for embedding |

Run `ctest --preset dev`, `ctest --preset desktop` or `ctest --preset vcpkg-dev` after the corresponding build. Set `HEXAMETRIC_BUILD_CLI`, `HEXAMETRIC_BUILD_GUI`, `BUILD_SHARED_LIBS`, `BUILD_EXAMPLES`, `BUILD_DOCS` and `BUILD_TESTS` at configure time to select individual targets.

## External CMake application

```sh
cmake --preset release -DCMAKE_INSTALL_PREFIX="$PWD/build/install"
cmake --build --preset release
cmake --install build/release
cmake -S tests/consumer -B build/consumer -DCMAKE_PREFIX_PATH="$PWD/build/install"
cmake --build build/consumer
LD_LIBRARY_PATH="$PWD/build/install/lib${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}" ctest --test-dir build/consumer --output-on-failure
```

An application can use `find_package(hexametric-core CONFIG REQUIRED)` and `target_link_libraries(my_app PRIVATE hexametric::hexametric-core)`. Lua development files must be available to its toolchain.

## Debian packages

```sh
cmake --preset release -DCMAKE_INSTALL_PREFIX=/usr -DHEXAMETRIC_BUILD_GUI=ON
cmake --build --preset release
cpack --config build/release/CPackConfig.cmake -B build/packages
```

Install the core and CLI packages for headless use. Add the GUI package for Qt Quick or the development package for headers and CMake exports. The GitHub Actions workflow also builds the static SDK and attaches tested Linux artifacts on a matching version tag.
