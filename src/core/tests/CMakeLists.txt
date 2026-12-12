add_executable(core_tests
    test_command_line_options.cpp
    test_logging.cpp
)

target_link_libraries(core_tests
    PRIVATE
        my_project::core
        GTest::gtest_main
        Qt${QT_VERSION_MAJOR}::Core
        Qt${QT_VERSION_MAJOR}::Widgets
)

set_project_warnings(core_tests)

include(GoogleTest)
gtest_discover_tests(core_tests PROPERTIES TIMEOUT 30)