# Dependencies

Use a C++17 compiler, CMake 3.21 or later, Ninja and Lua 5.4. The development presets also require GoogleTest. On Debian 12 or Ubuntu 24.04, run `sudo tools/installers/essentials.sh`.

For the Qt 5.15 desktop build and runtime:

```sh
sudo apt-get install qtbase5-dev qtdeclarative5-dev qml-module-qtquick2 qml-module-qtquick-window2 qml-module-qtquick-controls2
```

The `vcpkg-dev` preset obtains Lua and GoogleTest from the pinned manifest. Set `VCPKG_ROOT` to a bootstrapped vcpkg checkout with Git history available for the manifest baseline. Qt remains an optional system dependency. Cross-builds can use the toolchain and sysroot provided by their platform.
