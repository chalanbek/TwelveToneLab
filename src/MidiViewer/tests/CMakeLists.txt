add_executable(midi_viewer_tests
    test_midi_reader.cpp
    test_midi_selection.cpp
    test_midi_synth.cpp
    test_midi_time.cpp
)

target_link_libraries(midi_viewer_tests
    PRIVATE
        my_project::midi_viewer
        GTest::gtest_main
)

include(GoogleTest)
gtest_discover_tests(midi_viewer_tests PROPERTIES TIMEOUT 30)
