add_library(pwspectrum
    ../include/pwspectrum/Analyzer.h Analyzer.cpp
    ../include/pwspectrum/AnalyzerSettings.h AnalyzerSettings.cpp
    ../include/pwspectrum/CaptureOptions.h
    ../include/pwspectrum/PipeWireCapture.h PipeWireCapture.cpp
    ../include/pwspectrum/Spectrum.h)
add_library(PwSpectrum::PwSpectrum ALIAS pwspectrum)
target_include_directories(pwspectrum PUBLIC
    $<BUILD_INTERFACE:${PROJECT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>)
target_link_libraries(pwspectrum PRIVATE PkgConfig::PIPEWIRE)
target_compile_features(pwspectrum PUBLIC cxx_std_20)
target_compile_options(pwspectrum PRIVATE ${PW_SPECTRUM_WARNINGS})
set_target_properties(pwspectrum PROPERTIES
    POSITION_INDEPENDENT_CODE ON
    VERSION ${PROJECT_VERSION}
    SOVERSION ${PROJECT_VERSION_MAJOR})
