# One Debian package with the applications. The libraries are linked statically.
set(CPACK_GENERATOR "DEB")
set(CPACK_PACKAGE_NAME "hexametric")
set(CPACK_PACKAGE_VERSION "${PROJECT_VERSION}")
set(CPACK_PACKAGE_CONTACT "HexaMetricLabs <contact@supersonicbee.com>")
set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "Geometry and material calculations")
set(CPACK_PACKAGING_INSTALL_PREFIX "/usr")
set(CPACK_STRIP_FILES ON)

# Leave out the development component (static libraries and headers)
set(CPACK_COMPONENTS_ALL app)
set(CPACK_COMPONENTS_GROUPING ALL_COMPONENTS_IN_ONE)
set(CPACK_DEB_COMPONENT_INSTALL ON)

set(CPACK_DEBIAN_FILE_NAME DEB-DEFAULT)
set(CPACK_DEBIAN_PACKAGE_SECTION "science")
set(CPACK_DEBIAN_PACKAGE_SHLIBDEPS ON)
if(HEXAMETRIC_BUILD_GUI)
  # QML modules are loaded at run time, so shlibdeps can't find them
  set(CPACK_DEBIAN_PACKAGE_DEPENDS
    "qml-module-qtquick2, qml-module-qtquick-window2, qml-module-qtquick-controls2")
endif()

# This package replaces the former split packages
set(CPACK_DEBIAN_PACKAGE_CONFLICTS "hexametric-core, hexametric-cli, hexametric-gui, hexametric-dev")
set(CPACK_DEBIAN_PACKAGE_REPLACES "${CPACK_DEBIAN_PACKAGE_CONFLICTS}")
include(CPack)
