project(hexametric-cli VERSION ${HEXAMETRIC_CORE_VERSION} LANGUAGES CXX)

configure_file(config/software_version.h.in
  ${CMAKE_CURRENT_BINARY_DIR}/include/hexametric/${PROJECT_NAME}/software_version.h)

add_executable(${PROJECT_NAME}
  hexametric-cli.cc
)

target_include_directories(${PROJECT_NAME} PRIVATE 
  $<BUILD_INTERFACE:${CMAKE_CURRENT_BINARY_DIR}/include>
)

target_link_libraries(${PROJECT_NAME}
  PRIVATE
    hexametric::hexametric-core
)

install(TARGETS ${PROJECT_NAME} RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR} COMPONENT app)

if(BUILD_TESTS)
  set(PART --shape pipe --outer-diameter 50 --wall 3 --material aluminium --grade 6061)
  # Runs the CLI and compares its output with a regular expression
  function(add_cli_test name expected)
    add_test(NAME cli.${name} COMMAND ${PROJECT_NAME} ${ARGN})
    set_tests_properties(cli.${name} PROPERTIES PASS_REGULAR_EXPRESSION "${expected}")
  endfunction()

  add_cli_test(help "Usage:" --help)
  add_cli_test(list "square-tube +--side --wall --length\n" --list)
  add_cli_test(mass "Mass +1\\.196 kg\nVolume +442\\.965 cm" ${PART} --length 1000)
  add_cli_test(inches "Mass +0\\.499" --unit in --shape SquareBar --side=1 --length 11.28
    --material ALUMINIUM --grade 6061)
  add_cli_test(target_mass "Length +1672\\.23 mm" ${PART} --target-mass 2)
  add_cli_test(unknown_grade "Unknown grade for steel: nonsense"
    --shape square-bar --side 1 --length 1 --material steel --grade nonsense)
  add_cli_test(missing_option "Missing option: --length" ${PART})
  add_cli_test(extra_option "Unknown option for this shape: --side" ${PART} --length 1 --side 2)
  add_cli_test(not_a_number "--length is not a number: 1,5" ${PART} --length 1,5)
  add_cli_test(negative "Length must be above 0" ${PART} --length -1)

  # PASS_REGULAR_EXPRESSION ignores the exit code, so check it separately
  add_test(NAME cli.fails_on_error COMMAND ${PROJECT_NAME} --shape blob)
  set_tests_properties(cli.fails_on_error PROPERTIES WILL_FAIL TRUE)
endif()
