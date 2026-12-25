# Build the HexaMetric core library

The HexaMetric core library is built using CMake, therefore two steps are needed:

## CMake Configuration

Run these commands from the repository root after sourcing `tools/envsetup.sh`.

### Debug configuration

```bash
cmake -S $HEXAMETRIC_SOURCE -B build/hexametric-core-Debug -G Ninja -DCMAKE_BUILD_TYPE=Debug
```

### Configure Build with all Tests

```bash
cmake -S $HEXAMETRIC_SOURCE -B build/hexametric-core-Debug -G Ninja -DBUILD_TESTS=ON -DCMAKE_BUILD_TYPE=Debug
```

### Configure Build with Doxygen Documentation

```bash
cmake -S $HEXAMETRIC_SOURCE -B build/hexametric-core-Debug -G Ninja -DBUILD_DOCS=ON -DCMAKE_BUILD_TYPE=Debug
```

## Build

Run from the repository root.

```bash
cmake --build build/hexametric-core-Debug --config Debug
```

## Install and consume the CMake package

Set the install prefix at configure time so the Release library can locate its Lua resources.

```bash
cmake -S "$HEXAMETRIC_SOURCE" -B build/hexametric-core-Release -G Ninja \
  -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX="$PWD/install"
cmake --build build/hexametric-core-Release
cmake --install build/hexametric-core-Release
```

In a separate CMake project, link the exported target:

```cmake
find_package(hexametric-core 0.2.0 CONFIG REQUIRED)
target_link_libraries(my_application PRIVATE hexametric::hexametric-core)
```

Pass the absolute install directory in `CMAKE_PREFIX_PATH` when configuring that project.

## Documentation

Open `docs/doxygen/html/index.html` in the build directory.
