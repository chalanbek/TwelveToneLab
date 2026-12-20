add_library(core STATIC
    CommandLineOptions.cpp CommandLineOptions.h
    logging.cpp            logging.h
    CommandHistory.cpp     CommandHistory.h
    RecentFiles.cpp        RecentFiles.h
    ProjectFile.cpp        ProjectFile.h
    AppSettings.h
    defines.h
)

add_library(my_project::core ALIAS core)

set_target_properties(core PROPERTIES
    AUTOMOC ON
    AUTOUIC ON
)

target_include_directories(core
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/..>
)

add_subdirectory(ui)

target_link_libraries(core
    PUBLIC
        Qt${QT_VERSION_MAJOR}::Widgets
        Qt${QT_VERSION_MAJOR}::Core
    PRIVATE
        my_project::core_ui
        my_project::pc_calculator
)

set_project_warnings(core)
