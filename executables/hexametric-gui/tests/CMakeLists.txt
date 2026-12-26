# Tests for the GUI backend

include(GoogleTest)

add_executable(backend_test
  ../include/hexametric/hexametric-gui/backend.h
  ../src/backend.cc
  ../src/mesh.cc
  backend_test.cc
)

target_include_directories(backend_test PRIVATE ../include)

target_link_libraries(backend_test
  PRIVATE
    GTest::gtest
    GTest::gtest_main
    hexametric::hexametric-core
    Qt5::Core
    Qt5::Gui
    Qt5::Widgets
)

gtest_add_tests(TARGET      backend_test
                TEST_SUFFIX .noArgs
                TEST_LIST   noArgsTests
)
