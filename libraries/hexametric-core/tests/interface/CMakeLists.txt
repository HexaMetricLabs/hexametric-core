# Test for ObjectInterface

include(GoogleTest)

add_executable(object_interface_test
  object_interface_test.cc
)

target_link_libraries(object_interface_test
  PUBLIC
    GTest::gtest
  PRIVATE
    hexametric::hexametric-base
    hexametric::${PROJECT_NAME}
    hexametric::third_party::units
)

gtest_add_tests(TARGET      object_interface_test
                TEST_SUFFIX .noArgs
                TEST_LIST   noArgsTests
)
