# Tests for Shapes

include(GoogleTest)

## Cylinder test
add_executable(cylinder_test
  cylinder_test.cc
)

target_link_libraries(cylinder_test
  PUBLIC
    GTest::gtest
  PRIVATE
    ${PROJECT_NAME}
    hexametric::hexametric-base
    hexametric::third_party::units
)

gtest_add_tests(TARGET      cylinder_test
                TEST_SUFFIX .noArgs
                TEST_LIST   noArgsTests
)

## SquareBar test
# add_executable(
#   square_bar_test
#   square_bar_test.cc
# )

# target_link_libraries(
#   square_bar_test
#   GTest::gtest
#   ${PROJECT_NAME}
# )

# add_test(
#   NAME SquareBarTest
#   COMMAND square_bar_test
# )

# #SquareTubing test
# add_executable(
#   square_tubing_test
#   square_tubing_test.cc
# )

# target_link_libraries(
#   square_tubing_test
#   GTest::gtest
#   ${PROJECT_NAME}
# )

# add_test(
#   NAME SquareTubingTest
#   COMMAND square_tubing_test
# )
