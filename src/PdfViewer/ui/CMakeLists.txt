add_library(pdf_viewer_ui STATIC
    PdfPageView.cpp PdfPageView.h
    PdfPanel.cpp    PdfPanel.h
    PdfToolBar.cpp  PdfToolBar.h
    PdfAnnotation.cpp PdfAnnotation.h
    PdfExporter.cpp PdfExporter.h
)
add_library(my_project::pdf_viewer_ui ALIAS pdf_viewer_ui)

set_target_properties(pdf_viewer_ui PROPERTIES
    AUTOMOC ON
)

target_include_directories(pdf_viewer_ui
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/../..>
)

target_link_libraries(pdf_viewer_ui
    PUBLIC
        Qt6::Widgets
        Qt6::Core
        Qt6::Pdf
)

set_project_warnings(pdf_viewer_ui)
