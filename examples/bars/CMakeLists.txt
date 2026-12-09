qt_add_executable(spectrum-bars main.cpp)
qt_add_qml_module(spectrum-bars
    URI SpectrumBars
    QML_FILES Main.qml)
target_link_libraries(spectrum-bars PRIVATE Qt6::Gui Qt6::Quick Qt6::QuickShapes)
target_compile_definitions(spectrum-bars PRIVATE PW_SPECTRUM_QML_DIR="${QT_QML_OUTPUT_DIRECTORY}")
target_compile_options(spectrum-bars PRIVATE ${PW_SPECTRUM_WARNINGS})
add_dependencies(spectrum-bars pwspectrum_qmlplugin)
