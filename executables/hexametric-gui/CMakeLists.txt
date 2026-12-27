project(hexametric-gui VERSION ${HEXAMETRIC_CORE_VERSION} LANGUAGES CXX)

find_package(Qt5 5.15.8 CONFIG REQUIRED COMPONENTS Core Gui Network Qml Quick Widgets)
if(NOT WIN32)
  # Part of Qt Base. Reads the color scheme of the desktop
  find_package(Qt5 5.15.8 CONFIG REQUIRED COMPONENTS DBus)
endif()
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

configure_file(config/software_version.h.in
  ${CMAKE_CURRENT_BINARY_DIR}/include/hexametric/${PROJECT_NAME}/software_version.h)

# Add path of QML module defined by this project to QML import paths.
set(QML_DIRS "${CMAKE_CURRENT_SOURCE_DIR}/qml" CACHE INTERNAL "QML import directories")

add_executable(${PROJECT_NAME} WIN32
  include/hexametric/hexametric-gui/backend.h
  include/hexametric/hexametric-gui/part_item.h
  include/hexametric/hexametric-gui/system_theme.h
  include/hexametric/hexametric-gui/window_frame.h
  src/backend.cc
  src/main.cc
  src/mesh.cc
  src/part_item.cc
  src/system_theme.cc
  src/window_frame.cc
  qml/HexaMetric/Style/hexametric_style.qrc
  qml/hexametric/hexametric-gui/hexametric_hexametric-gui.qrc
)

target_include_directories(${PROJECT_NAME} PRIVATE 
  $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
  $<BUILD_INTERFACE:${CMAKE_CURRENT_BINARY_DIR}/include>
)

target_link_libraries(${PROJECT_NAME}
  PRIVATE
    hexametric::hexametric-core
    Qt5::Core
    Qt5::Gui
    Qt5::Network
    Qt5::Qml
    Qt5::Quick
    Qt5::Widgets
)

if(WIN32)
  target_sources(${PROJECT_NAME} PRIVATE windows/hexametric.rc)
  target_link_libraries(${PROJECT_NAME} PRIVATE comctl32 dwmapi)
else()
  target_link_libraries(${PROJECT_NAME} PRIVATE Qt5::DBus)
endif()

install(FILES qml/HexaMetric/Style/fonts/LICENSE-Roboto.txt
  DESTINATION ${CMAKE_INSTALL_DATADIR}/doc/hexametric/licenses COMPONENT app)
install(TARGETS ${PROJECT_NAME} RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR} COMPONENT app)
if(WIN32)
  # Windows has no Qt packages, so install Qt next to the application, where it looks for plugins and QML modules
  get_filename_component(QT_ROOT "${Qt5_DIR}/../../.." ABSOLUTE)
  install(DIRECTORY ${QT_ROOT}/bin/ DESTINATION ${CMAKE_INSTALL_BINDIR} COMPONENT app
    FILES_MATCHING PATTERN "*.dll")
  install(FILES ${QT_ROOT}/lib/qt5/plugins/platforms/qwindows.dll
    DESTINATION ${CMAKE_INSTALL_BINDIR}/platforms COMPONENT app)
  foreach(module QtQml QtQuick.2 QtQuick/Controls.2 QtQuick/Templates.2 QtQuick/Window.2)
    install(DIRECTORY ${QT_ROOT}/lib/qt5/qml/${module}/
      DESTINATION ${CMAKE_INSTALL_BINDIR}/${module} COMPONENT app
      PATTERN "*.prl" EXCLUDE)
  endforeach()
  install(DIRECTORY ${QT_ROOT}/share/licenses/
    DESTINATION ${CMAKE_INSTALL_DATADIR}/doc/hexametric/licenses COMPONENT app)
else()
  install(FILES desktop/hexametric.desktop
    DESTINATION ${CMAKE_INSTALL_DATADIR}/applications COMPONENT app)
  install(FILES desktop/hexametric.svg
    DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/scalable/apps COMPONENT app)
endif()

if(BUILD_TESTS)
  add_subdirectory(tests)
endif()
