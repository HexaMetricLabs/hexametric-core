# Runtime data

Debug builds copy the material Lua files into `~/.hexametric/resources`. Release builds default to the configured data directory, normally `<prefix>/share/hexametric/resources`. Set `HEXAMETRIC_RESOURCE_DIR` before starting the application to use another directory containing the `materials/` subdirectory, including a relocated SDK.

`VCPKG_ROOT` selects the vcpkg checkout for the optional `vcpkg-dev` preset. The native presets use the platform's CMake packages.
