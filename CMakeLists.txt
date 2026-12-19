cmake_minimum_required(VERSION 3.14)
cmake_policy(SET CMP0115 NEW)

set(ProjectName TwelveToneLab)
project(${ProjectName} LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)

set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_SOURCE_DIR}/bin")
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY "${CMAKE_SOURCE_DIR}/lib")
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY "${CMAKE_SOURCE_DIR}/lib")

find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS Core Widgets)
find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Core Widgets Pdf Multimedia)

option(BUILD_TESTS     "Build unit tests"     ON)
option(ENABLE_WARNINGS "Enable strict warnings" ON)

include(cmake/CompilerWarnings.cmake)

add_subdirectory(src/PcCalculator)
add_subdirectory(src/core)
add_subdirectory(src/PdfViewer)
add_subdirectory(src/MidiViewer)
add_subdirectory(src/AnalysisViewer)

qt_add_executable(${ProjectName}
    src/main.cpp
    src/main.h
)

target_compile_options(${ProjectName} PRIVATE -Wall -Wextra -Wpedantic -Wconversion -O3)

target_link_libraries(${ProjectName}
    PRIVATE
        my_project::core
        my_project::pc_calculator
        Qt${QT_VERSION_MAJOR}::Core
        Qt${QT_VERSION_MAJOR}::Widgets
        Qt${QT_VERSION_MAJOR}::Pdf
)

set_project_warnings(${ProjectName})

include(GNUInstallDirs)
install(TARGETS ${ProjectName}
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)

if(BUILD_TESTS)
    include(cmake/Dependencies.cmake)
    enable_testing()
    add_subdirectory(src/PcCalculator/tests)
    add_subdirectory(src/MidiViewer/tests)
    # add_subdirectory(src/core/tests)
endif()