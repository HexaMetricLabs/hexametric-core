cmake_minimum_required(VERSION 3.15)

project(hexametric-core)

add_library(${PROJECT_NAME}
  src/interface/object_interface.cc
  src/materials/material.cc
  src/shapes/dxf_section.cc
  src/shapes/extruded_shape.cc
  src/shapes/shape_types.cc
  src/shapes/stl_shape.cc
)

add_library(hexametric::${PROJECT_NAME} ALIAS ${PROJECT_NAME})
target_compile_features(${PROJECT_NAME} PUBLIC cxx_std_17)

target_include_directories(${PROJECT_NAME} PUBLIC
  $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
  $<INSTALL_INTERFACE:include>
)

target_link_libraries(${PROJECT_NAME}
  PUBLIC
    hexametric::hexametric-base
    hexametric::third_party::units
)

if(BUILD_TESTS)
  add_subdirectory(tests)
endif()
