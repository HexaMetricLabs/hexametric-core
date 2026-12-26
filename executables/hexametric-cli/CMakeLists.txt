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

  # 30^3 / 6 mm^3 and (40 * 20 - pi * 5^2) * 100 mm^3 of aluminium
  set(FILES ${CMAKE_CURRENT_SOURCE_DIR}/tests)
  set(ALUMINIUM --material aluminium --grade 6061)
  add_cli_test(stl "Size +30 x 30 x 30 mm\n.*Mass +0\\.01215 kg" --file ${FILES}/tetrahedron.stl ${ALUMINIUM})
  add_cli_test(dxf "Mass +0\\.194794 kg" --file ${FILES}/plate.dxf --length 100 ${ALUMINIUM})
  # The drawing stores mm, so the unit is only used for the length
  add_cli_test(dxf_unit "Mass +0\\.194794 kg" --file ${FILES}/plate.dxf --unit cm --length 10 ${ALUMINIUM})
  add_cli_test(dxf_target_mass "Length +513\\.362 mm" --file ${FILES}/plate.dxf --target-mass 1 ${ALUMINIUM})
  add_cli_test(stl_target_mass "doesn't work with STL" --file ${FILES}/tetrahedron.stl --target-mass 1 ${ALUMINIUM})
  add_cli_test(missing_file "Can't open none.stl" --file none.stl ${ALUMINIUM})

  # (40 * 20 - pi * 5^2) * 1 mm^3 of 18k gold are 11.1826 g, 75 % of it is pure
  set(GOLD_PLATE --file ${FILES}/plate.dxf --thickness 1 --material gold --grade 18k-yellow)
  add_cli_test(gold "Pure metal +8\\.38697 g\nCost +838\\.70\n" ${GOLD_PLATE} --price-per-g 100)
  add_cli_test(troy_ounce "Cost +1078\\.59\n" ${GOLD_PLATE} --price-per-ozt 4000)
  add_cli_test(steel_cost "Mass +15\\.7 kg.*Cost +23\\.55\n" --shape square-bar --side 100 --length 200
    --material steel --grade a36 --price-per-kg 1.5)
  add_cli_test(two_prices "only one price" ${GOLD_PLATE} --price-per-g 1 --price-per-kg 1)

  add_cli_test(list_aliases "    pe-hd \\(HDPE\\)\n" --list)
  add_cli_test(alias "Material +Aluminium 6061\n" --shape square-bar --side 1 --length 1
    --material aluminum --grade A96061)
  # Steel 4140 is only listed as an alloy steel, but still works
  add_cli_test(moved_grade "Material +Alloy steel 4140\n" --shape square-bar --side 1 --length 1
    --material steel --grade 4140)

  # 20 mm cube: 8 cm^3 with 24 cm^2 * 1 mm of shell and 20 % of the rest
  set(CUBE --shape square-bar --side 20 --length 20)
  add_cli_test(density "Material +Custom\nMass +0\\.008 kg" ${CUBE} --density 1000)
  add_cli_test(density_or_material "either --density or" ${CUBE} --density 1000 --material steel)
  add_cli_test(invalid_density "Density must be above 0" ${CUBE} --density 0)
  set(PLA --material plastic --grade pla)
  add_cli_test(printed "Mass +0\\.00992 kg.*Printed mass +0\\.0043648 kg\nCost +0\\.11\n"
    ${CUBE} ${PLA} --infill 20 --shell 1 --price-per-kg 25)
  add_cli_test(printed_default_shell "Printed mass +0\\.004[0-9]+ kg" --unit cm --shape square-bar
    --side 2 --length 2 ${PLA} --infill 20)
  add_cli_test(invalid_infill "Infill must be between 0 and 100 %" ${CUBE} ${PLA} --infill 101)
  add_cli_test(infill_of_steel "--infill only works with plastics" ${CUBE} --material steel --grade a36
    --infill 20)
  add_cli_test(infill_of_density "--infill only works with plastics" ${CUBE} --density 1000 --infill 20)
  add_cli_test(shell_only "--shell needs --infill" ${CUBE} ${PLA} --shell 1)

  # PASS_REGULAR_EXPRESSION ignores the exit code, so check it separately
  add_test(NAME cli.fails_on_error COMMAND ${PROJECT_NAME} --shape blob)
  set_tests_properties(cli.fails_on_error PROPERTIES WILL_FAIL TRUE)
endif()
