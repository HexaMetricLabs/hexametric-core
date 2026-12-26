project(hexametric-gui VERSION ${HEXAMETRIC_CORE_VERSION} LANGUAGES CXX)

find_package(Qt5 5.15.8 CONFIG REQUIRED COMPONENTS Core Gui Network Qml Quick Widgets)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

configure_file(config/software_version.h.in
  ${CMAKE_CURRENT_BINARY_DIR}/include/hexametric/${PROJECT_NAME}/software_version.h)

# Add path of QML module defined by this project to QML import paths.
set(QML_DIRS "${CMAKE_CURRENT_SOURCE_DIR}/qml" CACHE INTERNAL "QML import directories")

add_executable(${PROJECT_NAME}
  include/hexametric/hexametric-gui/backend.h
  include/hexametric/hexametric-gui/part_item.h
  src/backend.cc
  src/main.cc
  src/mesh.cc
  src/part_item.cc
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

install(TARGETS ${PROJECT_NAME} RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR} COMPONENT app)
install(FILES desktop/hexametric.desktop
  DESTINATION ${CMAKE_INSTALL_DATADIR}/applications COMPONENT app)
install(FILES desktop/hexametric.svg
  DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/scalable/apps COMPONENT app)

if(BUILD_TESTS)
  add_subdirectory(tests)
endif()
