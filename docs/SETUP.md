# Dependencies

Use a C++17 compiler, CMake 3.21 or later, Ninja and Lua 5.4. The tests also require GoogleTest. On Debian 12 or Ubuntu 24.04, run `sudo tools/installers/essentials.sh`.

For the Qt 5.15 desktop build and runtime:

```sh
sudo apt-get install qtbase5-dev qtdeclarative5-dev qml-module-qtquick2 qml-module-qtquick-window2 qml-module-qtquick-controls2
```

The easiest setup is the dev container in `.devcontainer/`, which installs all of this plus vcpkg and MinGW-w64. The presets take Lua and GoogleTest from the pinned `vcpkg.json` manifest. Outside the container, the presets need a bootstrapped vcpkg checkout with full Git history in `/opt/vcpkg`.
