add_library(midi_viewer_ui STATIC
    MidiPanel.cpp MidiPanel.h
    TimeEdit.cpp  TimeEdit.h
    PianoRollView.cpp PianoRollView.h
    MidiPlayer.cpp    MidiPlayer.h
)
add_library(my_project::midi_viewer_ui ALIAS midi_viewer_ui)

set_target_properties(midi_viewer_ui PROPERTIES
    AUTOMOC ON
)

target_include_directories(midi_viewer_ui
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/../..>
)

target_link_libraries(midi_viewer_ui
    PUBLIC
        my_project::midi_viewer
        Qt${QT_VERSION_MAJOR}::Widgets
        Qt${QT_VERSION_MAJOR}::Core
        Qt${QT_VERSION_MAJOR}::Multimedia
)

set_project_warnings(midi_viewer_ui)
