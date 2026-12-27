# Build and install

Run `cmake --preset NAME` followed by `cmake --build --preset NAME` from the repository root.

The presets are meant for the [dev container](../.devcontainer), where vcpkg lives in `/opt/vcpkg` and supplies GoogleTest. Qt comes from the system.

| Preset | Output |
|---|---|
| HostDebug | Linux x64 Debug: libraries, CLI, GUI and example |
| HostRelease | Linux x64 Release: CLI and GUI, used for the Debian package |
| UnitTestHostDebug | HostDebug plus the test suite |
| HostStatic | Linux x64 Release: static libraries only |
| WindowsDebug | Windows x64 Debug `.exe` (MinGW-w64 cross build): static libraries, CLI, GUI and example |
| WindowsRelease | Windows x64 Release `.exe`: static libraries, CLI and GUI |
| WindowsStatic | Windows x64 Release (MinGW-w64): static libraries only |

To install the static libraries, headers and CMake package files, run `cmake --install build/HostStatic` or `cmake --install build/WindowsStatic`. The files go to `install/` inside that build folder.

CI doesn't use presets. It passes plain CMake options and uses the distribution's GoogleTest instead of vcpkg.

Run `ctest --preset UnitTestHostDebug` after building that preset. The test suite runs on Linux only. CI also starts the Windows CLI and GUI once on a Windows machine. Set `HEXAMETRIC_BUILD_CLI`, `HEXAMETRIC_BUILD_GUI`, `BUILD_SHARED_LIBS`, `BUILD_EXAMPLES`, `BUILD_DOCS` and `BUILD_TESTS` at configure time to select individual targets.

## Debian package

```sh
cmake --preset HostRelease
cmake --build --preset HostRelease
cpack --config build/HostRelease/CPackConfig.cmake -B build/packages
```

This creates one package, `hexametric`, with the CLI, the GUI and a menu entry with an icon. The HexaMetric libraries are linked into the applications. Qt comes from the distribution.

`HostRelease` is configured for `/usr`, so use the package to install it instead of `cmake --install`.

The GitHub Actions workflow builds and tests the same package, plus an archive with the static libraries. It also builds the Windows applications and static libraries as `.zip` files. When a tag such as `v1.0.0` matches the project version, all of them are published as a GitHub release.

## Windows application

```sh
cmake --preset WindowsRelease
cmake --build --preset WindowsRelease
cmake --install build/WindowsRelease --component app --strip
```

This puts the CLI, the GUI and the Qt files they need in `build/WindowsRelease/install`. Copy the whole folder to a Windows machine and start `bin/hexametric-gui.exe`. The `.exe` in the build folder doesn't start on its own, because Qt isn't next to it.

Qt for Windows comes from the Fedora packages. The dev container gets it from [windows-qt.sh](../tools/installers/windows-qt.sh).

## Microsoft Store package

The `msix` job in CI creates the package from the Windows build. Upload the `.msix` of the `store-package` artifact to Partner Center. It is unsigned, because the Store signs it. The version is the project version with `.0` at the end, and every new submission needs a higher one.

To try it on your own machine, use the `store-package-test` artifact. It has the same package, signed with a temporary certificate. In PowerShell as administrator:

```powershell
Import-Certificate test.cer -CertStoreLocation Cert:\LocalMachine\TrustedPeople
Add-AppxPackage HexaMetric-test.msix
```

Remove the certificate from `Cert:\LocalMachine\TrustedPeople` when you are done.

To create the package locally, run this on Windows with the Windows SDK. `app` is the installed Windows application:

```powershell
powershell -ExecutionPolicy Bypass -File tools\packaging\msix.ps1 -AppDir app -OutputDir store
```

The manifest and the logos are in [windows](../executables/hexametric-gui/windows). The package has only the GUI, not the CLI.

## Snap Store package

The `snap` job in CI creates the snap and starts it. [snapcraft.yaml](../snap/snapcraft.yaml) takes the version from the project. The snap has the GUI, as `hexametric`, and the CLI, as `hexametric.cli`.

To try the `snap` artifact on your own machine:

```sh
sudo snap install --dangerous hexametric_*.snap
sudo snap install mesa-2404
sudo snap connect hexametric:gpu-2404 mesa-2404
```

To publish it, register the name once and upload the same file:

```sh
sudo snap install snapcraft --classic
snapcraft login
snapcraft register hexametric
snapcraft upload --release=stable hexametric_*.snap
```

Run `snapcraft` in the repository to create the snap locally. It needs LXD.

## External CMake application

```sh
cmake --preset HostStatic
cmake --build --preset HostStatic
cmake --install build/HostStatic
cmake -S tests/consumer -B build/consumer -DCMAKE_PREFIX_PATH="$PWD/build/HostStatic/install"
cmake --build build/consumer
ctest --test-dir build/consumer --output-on-failure
```

An application can use `find_package(hexametric-core CONFIG REQUIRED)` and `target_link_libraries(my_app PRIVATE hexametric::hexametric-core)`.
