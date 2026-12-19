add_library(analysis_viewer_ui STATIC
    AnalysisPanel.cpp AnalysisPanel.h
    AnalysisExporter.cpp AnalysisExporter.h
)
add_library(my_project::analysis_viewer_ui ALIAS analysis_viewer_ui)

set_target_properties(analysis_viewer_ui PROPERTIES
    AUTOMOC ON
)

target_include_directories(analysis_viewer_ui
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/../..>
)

target_link_libraries(analysis_viewer_ui
    PUBLIC
        my_project::pc_calculator
        Qt${QT_VERSION_MAJOR}::Widgets
        Qt${QT_VERSION_MAJOR}::Core
)

set_project_warnings(analysis_viewer_ui)
