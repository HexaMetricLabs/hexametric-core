# Runtime data

Debug builds copy the material Lua files into `~/.hexametric/resources`. Release builds default to the configured data directory, normally `<prefix>/share/hexametric/resources`. Set `HEXAMETRIC_RESOURCE_DIR` before starting the application to use another directory containing the `materials/` subdirectory, including a relocated SDK.

All CMake presets use the vcpkg checkout in `/opt/vcpkg`, which the dev container provides. Builds without a preset use the platform's CMake packages.
