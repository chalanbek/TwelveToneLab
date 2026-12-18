add_library(analysis_viewer INTERFACE)
add_library(my_project::analysis_viewer ALIAS analysis_viewer)

target_include_directories(analysis_viewer
    INTERFACE
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/..>
)

add_subdirectory(ui)

target_link_libraries(analysis_viewer
    INTERFACE
        my_project::analysis_viewer_ui
)
