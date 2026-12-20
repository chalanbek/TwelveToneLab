add_executable(pc_calculator_tests
    test_forte_table.cpp
    test_pc_pitches.cpp
    test_pc_set_class.cpp
    test_pc_set.cpp
    test_pc_context.cpp
    test_pc_matrix.cpp
    test_pc_analysis.cpp
    test_pc_project.cpp
    test_pc_matrix_block.cpp
    pc_calculator_test_defines.h
)

target_link_libraries(pc_calculator_tests
    PRIVATE
        my_project::pc_calculator
        GTest::gtest_main
)

# set_project_warnings(pc_calculator_tests)

include(GoogleTest)
gtest_discover_tests(pc_calculator_tests PROPERTIES TIMEOUT 30)
