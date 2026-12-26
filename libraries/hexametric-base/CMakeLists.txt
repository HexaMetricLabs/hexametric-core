cmake_minimum_required(VERSION 3.15)

project(hexametric-base)

configure_file(config/software_version.h.in
  ${CMAKE_CURRENT_BINARY_DIR}/include/hexametric/${PROJECT_NAME}/software_version.h)

add_library(${PROJECT_NAME}
  src/lua_handler.cc
)

add_library(hexametric::${PROJECT_NAME} ALIAS ${PROJECT_NAME})
target_compile_features(${PROJECT_NAME} PUBLIC cxx_std_17)

target_include_directories(${PROJECT_NAME} PUBLIC 
  $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
  $<BUILD_INTERFACE:${CMAKE_CURRENT_BINARY_DIR}/include>
  $<INSTALL_INTERFACE:include>
)

target_link_libraries(${PROJECT_NAME} 
  PUBLIC
    lua::lua
)

if(${BUILD_TESTS})
  add_subdirectory(tests)
endif()
