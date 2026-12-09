qt_add_qml_module(pwspectrum_qmlplugin
    URI PwSpectrum
    VERSION 1.0
    PLUGIN_TARGET pwspectrum_qmlplugin
    SOURCES QmlAudioSpectrum.h QmlAudioSpectrum.cpp)
target_link_libraries(pwspectrum_qmlplugin PRIVATE PwSpectrum::PwSpectrum Qt6::Qml)
target_compile_options(pwspectrum_qmlplugin PRIVATE ${PW_SPECTRUM_WARNINGS})

set(PW_SPECTRUM_QML_INSTALL_DIR "${CMAKE_INSTALL_LIBDIR}/qt6/qml" CACHE STRING "Where the PwSpectrum QML module is installed")
install(TARGETS pwspectrum_qmlplugin LIBRARY DESTINATION ${PW_SPECTRUM_QML_INSTALL_DIR}/PwSpectrum)
qt_query_qml_module(pwspectrum_qmlplugin QMLDIR module_qmldir TYPEINFO module_typeinfo)
if(CMAKE_VERSION VERSION_GREATER_EQUAL 4.5)
    set(module_build_depends BUILD_DEPENDS pwspectrum_qmlplugin)
endif()
install(FILES ${module_qmldir} ${module_typeinfo}
    DESTINATION ${PW_SPECTRUM_QML_INSTALL_DIR}/PwSpectrum
    ${module_build_depends})
