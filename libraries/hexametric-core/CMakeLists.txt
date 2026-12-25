cmake_minimum_required(VERSION 3.15)

project(hexametric-core)

if(CMAKE_BUILD_TYPE STREQUAL "Debug")
  set(HEXAMETRIC_RESOURCES_PATH "${HEXAMETRIC_HOME}/resources/")
elseif(CMAKE_BUILD_TYPE STREQUAL "Release")
  set(HEXAMETRIC_RESOURCES_PATH "${CMAKE_INSTALL_PREFIX}/${CMAKE_INSTALL_INCLUDEDIR}/hexametric/resources/")
endif()

configure_file(config/resources.h.in
  ${CMAKE_CURRENT_BINARY_DIR}/include/hexametric/${PROJECT_NAME}/resources.h)

file(
  COPY resources
  DESTINATION ${HEXAMETRIC_HOME}
)

add_library(${PROJECT_NAME} SHARED
  src/interface/object_interface.cc
  src/materials/alloy_coppers.cc
  src/materials/alloy_steels.cc
  src/materials/aluminium.cc
  src/materials/brass.cc
  src/materials/material.cc
  src/shapes/cylinder.cc
  src/shapes/shape.cc
)

add_library(hexametric::${PROJECT_NAME} ALIAS ${PROJECT_NAME})

target_include_directories(${PROJECT_NAME} PUBLIC 
  $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
  $<BUILD_INTERFACE:${CMAKE_CURRENT_BINARY_DIR}/include>
  $<INSTALL_INTERFACE:include>
)

target_link_libraries(${PROJECT_NAME} 
  PUBLIC
    hexametric::hexametric-base
    hexametric::third_party::units
)

if(${BUILD_TESTS})
  add_subdirectory(tests)
endif()
