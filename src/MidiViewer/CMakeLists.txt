add_library(midi_viewer STATIC
    MidiData.h
    MidiReader.cpp    MidiReader.h
    MidiSelection.cpp MidiSelection.h
    MidiTime.cpp      MidiTime.h
)

add_library(my_project::midi_viewer ALIAS midi_viewer)

target_include_directories(midi_viewer
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/..>
)

add_subdirectory(ui)

target_link_libraries(midi_viewer
    PUBLIC
        my_project::pc_calculator
)

set_project_warnings(midi_viewer)
