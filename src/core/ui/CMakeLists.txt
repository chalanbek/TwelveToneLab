add_library(core_ui STATIC
    MainWindow.cpp      MainWindow.h          MainWindow.ui
    MainMenuBar.h       MainMenuBar.cpp       MainMenuBar.ui
    MainLeftBlock.h     MainLeftBlock.cpp     MainLeftBlock.ui
    DocumentWorkspace.h DocumentWorkspace.cpp DocumentWorkspace.ui
)

add_library(my_project::core_ui ALIAS core_ui)

set_target_properties(core_ui PROPERTIES
    AUTOMOC ON
    AUTOUIC ON
)

target_include_directories(core_ui
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/../..>
)

target_link_libraries(core_ui
    PUBLIC
        my_project::core
        Qt${QT_VERSION_MAJOR}::Widgets
        Qt${QT_VERSION_MAJOR}::Core
    PRIVATE
        my_project::pc_calculator
)

set_project_warnings(core_ui)
