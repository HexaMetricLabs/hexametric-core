#!/usr/bin/env bash
# Collects Qt 5 for MinGW-w64 from the Fedora packages. Runs in the windows-qt stage of Dockerfile.devcontainer.
# usage: windows-qt.sh OUTPUT_DIR
set -euo pipefail
shopt -s nullglob

output=$1
target=/usr/x86_64-w64-mingw32
root=$target/sys-root/mingw

dnf -y install --setopt=install_weak_deps=False \
  mingw64-binutils mingw64-qt5-qtbase mingw64-qt5-qtdeclarative mingw64-qt5-qtquickcontrols2

mkdir -p "$output$root"/{bin,include,lib/cmake,share/licenses,share/qt5/mkspecs} "$output$target/bin/qt5"
cp -a $root/include/qt5 "$output$root/include/"
cp -a $root/lib/{qt5,libQt5*,libqt5main.a} "$output$root/lib/"
cp -a $root/lib/cmake/Qt5* "$output$root/lib/cmake/"
cp -a $root/share/qt5/mkspecs/mingw-w64-g++ "$output$root/share/qt5/mkspecs/"

# Qt and every DLL that it needs. DLLs that aren't in $root belong to Windows
queue=("$root"/lib/qt5/plugins/platforms/qwindows.dll "$root"/bin/Qt5{Core,Gui,Network,Qml,Quick,QuickControls2,Widgets}.dll)
mapfile -t -O "${#queue[@]}" queue < <(find $root/lib/qt5/qml/{QtQml,QtQuick.2} \
  $root/lib/qt5/qml/QtQuick/{Controls.2,Templates.2,Window.2} -name '*.dll')
declare -A seen
while ((${#queue[@]})); do
  file=${queue[0]}
  queue=("${queue[@]:1}")
  [[ -f $file && -z ${seen[$file]:-} ]] || continue
  seen[$file]=1
  [[ $file == "$root"/bin/* ]] && cp "$file" "$output$root/bin/"
  package=$(rpm -qf --qf '%{NAME}' "$file")
  [[ -d /usr/share/licenses/$package ]] && cp -a "/usr/share/licenses/$package" "$output$root/share/licenses/"
  for dll in $(x86_64-w64-mingw32-objdump -p "$file" | awk '/DLL Name:/ {print $3}'); do
    queue+=("$root/bin/$dll")
  done
done

# The build tools of Fedora don't run on Ubuntu. Its own Qt 5.15 tools create the same code
for tool in moc qmake rcc uic; do
  ln -s "/usr/lib/qt5/bin/$tool" "$output$target/bin/qt5/$tool"
done
