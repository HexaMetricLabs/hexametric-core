# Build and install

Run `cmake --preset NAME` followed by `cmake --build --preset NAME` from the repository root.

The presets are meant for the [dev container](../.devcontainer), where vcpkg lives in `/opt/vcpkg` and supplies Lua and GoogleTest. Qt comes from the system.

| Preset | Output |
|---|---|
| HostDebug | Linux x64 Debug: libraries, CLI, GUI and example |
| HostRelease | Linux x64 Release: libraries, CLI and GUI |
| UnitTestHostDebug | HostDebug plus the test suite |
| HostStatic | Linux x64 Release: static libraries only |
| WindowsDebug | Windows x64 Debug `.exe` (MinGW-w64 cross build): static libraries, CLI and example |
| WindowsRelease | Windows x64 Release `.exe`: static libraries and CLI |
| WindowsStatic | Windows x64 Release (MinGW-w64): static libraries only |

To install the static libraries, headers and CMake package files, run `cmake --install build/HostStatic` or `cmake --install build/WindowsStatic`. The files go to `install/` inside that build folder.

CI, the Debian packages and the Docker image don't use presets. They pass plain CMake options and build against the distribution's Lua instead of vcpkg.

Run `ctest --preset UnitTestHostDebug` after building that preset. Tests run on Linux only. The Windows builds don't include the GUI yet, because Qt isn't available for the cross compiler. Set `HEXAMETRIC_BUILD_CLI`, `HEXAMETRIC_BUILD_GUI`, `BUILD_SHARED_LIBS`, `BUILD_EXAMPLES`, `BUILD_DOCS` and `BUILD_TESTS` at configure time to select individual targets.

## External CMake application

```sh
cmake -S . -B build/release -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX="$PWD/build/install"
cmake --build build/release
cmake --install build/release
cmake -S tests/consumer -B build/consumer -DCMAKE_PREFIX_PATH="$PWD/build/install"
cmake --build build/consumer
LD_LIBRARY_PATH="$PWD/build/install/lib${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}" ctest --test-dir build/consumer --output-on-failure
```

An application can use `find_package(hexametric-core CONFIG REQUIRED)` and `target_link_libraries(my_app PRIVATE hexametric::hexametric-core)`. Lua development files must be available to its toolchain.

## Debian packages

```sh
cmake -S . -B build/release -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX=/usr -DHEXAMETRIC_BUILD_GUI=ON
cmake --build build/release
cpack --config build/release/CPackConfig.cmake -B build/packages
```

Install the core and CLI packages for headless use. Add the GUI package for Qt Quick or the development package for headers and CMake exports. The GitHub Actions workflow also builds the static SDK and attaches tested Linux artifacts on a matching version tag.
