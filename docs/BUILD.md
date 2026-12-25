# Build the HexaMetric CLI

The HexaMetric CLI is built using CMake, therefore two steps are needed:

## Core dependency

With a sibling checkout of `conan-hexametric-core`, create the package in the same Conan profile used by the application. The recipe requires the published core tag `hexametric-v0.2.0`.

```bash
conan create ../conan-hexametric-core/all --version 0.2.0 --user hexametric --channel stable --build missing -s build_type=Debug
```

## CMake Configuration

Run these commands from the repository root after sourcing `tools/envsetup.sh`.

### Debug configuration

```bash
cmake -S $HEXAMETRIC_CLI_SOURCE -B build/hexametric-cli-Debug -G Ninja -DCMAKE_BUILD_TYPE=Debug
```

### Configure Build with Doxygen Documentation

```bash
cmake -S $HEXAMETRIC_CLI_SOURCE -B build/hexametric-cli-Debug -G Ninja -DCMAKE_BUILD_TYPE=Debug -DBUILD_DOCS=ON
```

## Build

Run from the repository root.

```bash
cmake --build build/hexametric-cli-Debug --config Debug
```

## Documentation

Open `docs/doxygen/html/index.html` in the build directory.
