qt_add_qml_module(pwspectrum_qmlplugin
    URI PwSpectrum
    VERSION 1.0
    PLUGIN_TARGET pwspectrum_qmlplugin
    SOURCES QmlAudioSpectrum.h QmlAudioSpectrum.cpp)
target_link_libraries(pwspectrum_qmlplugin PRIVATE PwSpectrum::PwSpectrum Qt6::Qml)
target_compile_options(pwspectrum_qmlplugin PRIVATE ${PW_SPECTRUM_WARNINGS})
