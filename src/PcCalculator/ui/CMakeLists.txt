add_library(pc_calculator_ui STATIC
    PCCalcWidget.cpp  PCCalcWidget.h  PCCalcWidget.ui
    PCClockWidget.cpp PCClockWidget.h
    ResultsPanel.cpp  ResultsPanel.h
)
add_library(my_project::pc_calculator_ui ALIAS pc_calculator_ui)
 
set_target_properties(pc_calculator_ui PROPERTIES
    AUTOMOC ON
    AUTOUIC ON
)

target_include_directories(pc_calculator_ui
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/../..>
)

target_link_libraries(pc_calculator_ui
    PUBLIC
        my_project::pc_calculator
        Qt${QT_VERSION_MAJOR}::Widgets
        Qt${QT_VERSION_MAJOR}::Core
)

set_project_warnings(pc_calculator_ui)