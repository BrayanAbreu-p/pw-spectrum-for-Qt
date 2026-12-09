add_library(pwspectrum
    ../include/pwspectrum/Analyzer.h Analyzer.cpp
    ../include/pwspectrum/AnalyzerSettings.h AnalyzerSettings.cpp
    ../include/pwspectrum/BeatDetector.h BeatDetector.cpp
    ../include/pwspectrum/BeatReading.h
    ../include/pwspectrum/BeatSettings.h BeatSettings.cpp
    ../include/pwspectrum/CaptureOptions.h
    Fft.h Fft.cpp
    ../include/pwspectrum/LevelMeter.h LevelMeter.cpp
    ../include/pwspectrum/MeterReading.h
    ../include/pwspectrum/MeterSettings.h MeterSettings.cpp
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

include(CMakePackageConfigHelpers)

install(TARGETS pwspectrum
    EXPORT PwSpectrumTargets
    ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
install(DIRECTORY ${PROJECT_SOURCE_DIR}/include/pwspectrum DESTINATION ${CMAKE_INSTALL_INCLUDEDIR})
set_target_properties(pwspectrum PROPERTIES EXPORT_NAME PwSpectrum)

set(PW_SPECTRUM_CMAKE_DIR ${CMAKE_INSTALL_LIBDIR}/cmake/PwSpectrum)
install(EXPORT PwSpectrumTargets NAMESPACE PwSpectrum:: DESTINATION ${PW_SPECTRUM_CMAKE_DIR})
configure_package_config_file(${PROJECT_SOURCE_DIR}/cmake/PwSpectrumConfig.cmake.in
    ${CMAKE_CURRENT_BINARY_DIR}/PwSpectrumConfig.cmake
    INSTALL_DESTINATION ${PW_SPECTRUM_CMAKE_DIR})
write_basic_package_version_file(${CMAKE_CURRENT_BINARY_DIR}/PwSpectrumConfigVersion.cmake
    COMPATIBILITY SameMinorVersion)
install(FILES
    ${CMAKE_CURRENT_BINARY_DIR}/PwSpectrumConfig.cmake
    ${CMAKE_CURRENT_BINARY_DIR}/PwSpectrumConfigVersion.cmake
    DESTINATION ${PW_SPECTRUM_CMAKE_DIR})
