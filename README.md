# HexaMetric

HexaMetric calculates physical properties from a part's geometry and material. The C++ library, command-line application and Qt Quick desktop application share one CMake build. Other applications can use the installed `hexametric::hexametric-core` target.

## Build

From the checkout on Debian 12 or Ubuntu 24.04:

```sh
sudo tools/installers/essentials.sh
cmake --preset dev
cmake --build --preset dev
ctest --preset dev
build/dev/executables/hexametric-cli/hexametric-cli
```

For the desktop application, install Qt as described in [Setup](docs/SETUP.md) and use the `desktop` preset. To run the CLI using only Docker:

```sh
docker build -t hexametric-cli .
docker run --rm hexametric-cli
```

- [Presets, packaging and external consumers](docs/BUILD.md)
- [Runtime data and environment](docs/ENVIRONMENT.md)
- [Tests](docs/TESTS.md)
