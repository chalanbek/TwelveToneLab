add_library(core_ui STATIC
    MainWindow.cpp      MainWindow.h          MainWindow.ui
    MainMenuBar.h       MainMenuBar.cpp       MainMenuBar.ui
    MainLeftBlock.h     MainLeftBlock.cpp     MainLeftBlock.ui
    DocumentWorkspace.h DocumentWorkspace.cpp DocumentWorkspace.ui
    HelpOverlay.h       HelpOverlay.cpp
    ZoomView.h          ZoomView.cpp
    InputOverlay.h      InputOverlay.cpp
    ConfirmOverlay.h    ConfirmOverlay.cpp
    SettingsOverlay.h   SettingsOverlay.cpp
    HomePage.h          HomePage.cpp
)

add_library(my_project::core_ui ALIAS core_ui)

set_target_properties(core_ui PROPERTIES
    AUTOMOC ON
    AUTOUIC ON
)

qt_add_resources(core_ui core_resources
    PREFIX "/"
    BASE ${CMAKE_SOURCE_DIR}
    FILES
        ${CMAKE_SOURCE_DIR}/data/help/helpMsg.md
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
        my_project::pdf_viewer_ui
        my_project::midi_viewer_ui
        my_project::analysis_viewer_ui
)

set_project_warnings(core_ui)
