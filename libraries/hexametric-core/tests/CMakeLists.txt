include(GoogleTest)

foreach(name dxf_section material object shape_types stl_shape)
  add_executable(${name}_test ${name}_test.cc)
  target_link_libraries(${name}_test
    PRIVATE
      GTest::gtest
      GTest::gtest_main
      hexametric::hexametric-core
  )
  gtest_add_tests(TARGET ${name}_test TEST_SUFFIX .noArgs)
endforeach()
