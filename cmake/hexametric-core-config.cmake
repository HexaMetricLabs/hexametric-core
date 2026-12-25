include(CMakeFindDependencyMacro)
if(NOT TARGET lua::lua)
  find_dependency(Lua 5.4)
  if(NOT TARGET lua::lua)
    add_library(lua::lua INTERFACE IMPORTED)
    set_target_properties(lua::lua PROPERTIES
      INTERFACE_INCLUDE_DIRECTORIES "${LUA_INCLUDE_DIR}"
      INTERFACE_LINK_LIBRARIES "${LUA_LIBRARIES}"
    )
  endif()
endif()
include("${CMAKE_CURRENT_LIST_DIR}/hexametric-core-targets.cmake")
