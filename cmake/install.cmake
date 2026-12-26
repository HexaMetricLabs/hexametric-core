# Development files: static libraries, headers and the CMake package
include(CMakePackageConfigHelpers)
set(HEXAMETRIC_CMAKE_DIR share/cmake/${PROJECT_NAME})

install(TARGETS hexametric-base ${PROJECT_NAME} units
  EXPORT ${PROJECT_NAME}-config
  INCLUDES DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}
  RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR} COMPONENT development
  ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR} COMPONENT development
  LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR} COMPONENT development
)

install(EXPORT ${PROJECT_NAME}-config
  DESTINATION ${HEXAMETRIC_CMAKE_DIR} COMPONENT development
  NAMESPACE hexametric::
  FILE ${PROJECT_NAME}-targets.cmake
)

write_basic_package_version_file(
  "${CMAKE_CURRENT_BINARY_DIR}/${PROJECT_NAME}-config-version.cmake"
  VERSION "${PROJECT_VERSION}"
  COMPATIBILITY SameMinorVersion
)
install(FILES
  cmake/hexametric-core-config.cmake
  cmake/lua-target.cmake
  "${CMAKE_CURRENT_BINARY_DIR}/${PROJECT_NAME}-config-version.cmake"
  DESTINATION ${HEXAMETRIC_CMAKE_DIR} COMPONENT development
)

# Headers, including the ones generated in the build folder
install(DIRECTORY
  libraries/hexametric-base/include/
  libraries/${PROJECT_NAME}/include/
  libraries/third_party/units/include/
  "${CMAKE_CURRENT_BINARY_DIR}/libraries/hexametric-base/include/"
  "${CMAKE_CURRENT_BINARY_DIR}/libraries/${PROJECT_NAME}/include/"
  DESTINATION ${CMAKE_INSTALL_INCLUDEDIR} COMPONENT development
  FILES_MATCHING PATTERN "*.h*"
)

# Needed by the applications at run time
install(DIRECTORY libraries/${PROJECT_NAME}/resources
  DESTINATION ${CMAKE_INSTALL_DATADIR}/hexametric COMPONENT app
)
install(FILES LICENSE
  DESTINATION ${CMAKE_INSTALL_DATADIR}/doc/hexametric COMPONENT app
)
