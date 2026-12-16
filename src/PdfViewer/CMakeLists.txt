add_library(pdf_viewer INTERFACE)
add_library(my_project::pdf_viewer ALIAS pdf_viewer)

target_include_directories(pdf_viewer
    INTERFACE
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/..>
)

add_subdirectory(ui)

target_link_libraries(pdf_viewer
    INTERFACE
        my_project::pdf_viewer_ui
)
