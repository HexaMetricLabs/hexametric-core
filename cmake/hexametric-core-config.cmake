include(CMakeFindDependencyMacro)
find_dependency(Lua 5.4)
include("${CMAKE_CURRENT_LIST_DIR}/lua-target.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/hexametric-core-targets.cmake")
