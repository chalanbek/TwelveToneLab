add_library(pc_calculator STATIC
    ForteTable.cpp ForteTable.h
    PCPitches.cpp PCPitches.h
    PCSetClass.cpp PCSetClass.h
    PCSetClass.cpp PCSetClass.h
    PCSet.cpp PCSet.h
    PCContext.cpp PCContext.h
    PCMatrix.cpp PCMatrix.h
    PCResult.cpp PCResult.h
    PCAction.cpp PCAction.h
    PCMatrixAction.cpp PCMatrixAction.h
    PCProject.cpp PCProject.h
    PCSnapshot.h
    PCDefines.h
    PdfState.h
    MidiState.h
    AnalysisState.h
)

add_library(my_project::pc_calculator ALIAS pc_calculator)

set_target_properties(pc_calculator PROPERTIES
    AUTOMOC ON
    AUTOUIC ON
)

target_include_directories(pc_calculator
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/..>
)

add_subdirectory(ui)

target_link_libraries(pc_calculator
    PRIVATE
        my_project::pc_calculator_ui
)

set_project_warnings(pc_calculator)
