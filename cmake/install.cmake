include(CMakePackageConfigHelpers)
write_basic_package_version_file(
  "${CMAKE_CURRENT_BINARY_DIR}/${PROJECT_NAME}-config-version.cmake"
  VERSION "${PROJECT_VERSION}"
  COMPATIBILITY SameMinorVersion
)
install(FILES
  "${CMAKE_CURRENT_SOURCE_DIR}/cmake/hexametric-core-config.cmake"
  "${CMAKE_CURRENT_SOURCE_DIR}/cmake/lua-target.cmake"
  "${CMAKE_CURRENT_BINARY_DIR}/${PROJECT_NAME}-config-version.cmake"
  DESTINATION share/cmake/${PROJECT_NAME} COMPONENT development
)

# Install the library targets and their corresponding headers
install(
  TARGETS
    hexametric-base
    ${PROJECT_NAME}
    units
  EXPORT ${PROJECT_NAME}-config
  INCLUDES DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}
  RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR} COMPONENT runtime
  ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR} COMPONENT development
  LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR} COMPONENT runtime
)

install(
  EXPORT ${PROJECT_NAME}-config
  DESTINATION share/cmake/${PROJECT_NAME} COMPONENT development
  NAMESPACE hexametric::
  FILE ${PROJECT_NAME}-targets.cmake
)

install(
  DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/libraries/hexametric-base/include/hexametric
  DESTINATION ${CMAKE_INSTALL_INCLUDEDIR} COMPONENT development
  FILES_MATCHING PATTERN "*.h*"
  PATTERN "CMakeLists.txt" EXCLUDE
)

install(
  DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/libraries/hexametric-base/include/hexametric
  DESTINATION ${CMAKE_INSTALL_INCLUDEDIR} COMPONENT development
  FILES_MATCHING PATTERN "*.h*"
  PATTERN "CMakeLists.txt" EXCLUDE
)

install(
  DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/libraries/${PROJECT_NAME}/include/hexametric
  DESTINATION ${CMAKE_INSTALL_INCLUDEDIR} COMPONENT development
  FILES_MATCHING PATTERN "*.h*"
  PATTERN "CMakeLists.txt" EXCLUDE
)

install(
  DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/libraries/${PROJECT_NAME}/include/hexametric
  DESTINATION ${CMAKE_INSTALL_INCLUDEDIR} COMPONENT development
  FILES_MATCHING PATTERN "*.h*"
  PATTERN "CMakeLists.txt" EXCLUDE
)

install(
  DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/libraries/third_party/units/include/hexametric
  DESTINATION ${CMAKE_INSTALL_INCLUDEDIR} COMPONENT development
  FILES_MATCHING PATTERN "*.h*"
  PATTERN "CMakeLists.txt" EXCLUDE
)

install(
  DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/libraries/${PROJECT_NAME}/resources
  DESTINATION ${CMAKE_INSTALL_DATADIR}/hexametric COMPONENT runtime
)

install(FILES LICENSE DESTINATION ${CMAKE_INSTALL_DATADIR}/doc/hexametric-core COMPONENT runtime)
