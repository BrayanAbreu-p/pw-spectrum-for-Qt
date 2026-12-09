cmake_minimum_required(VERSION 3.21)

project(PwSpectrum
    VERSION 0.1.0
    DESCRIPTION "PipeWire audio spectrum for Qt and QML"
    HOMEPAGE_URL "https://github.com/BrayanAbreu-p/pw-spectrum-for-Qt"
    LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(PW_SPECTRUM_BUILD_QML "Build the PwSpectrum QML module (needs Qt 6.5 or newer)" ON)
option(PW_SPECTRUM_BUILD_EXAMPLES "Build the examples" ${PROJECT_IS_TOP_LEVEL})
option(PW_SPECTRUM_BUILD_TESTS "Build the tests" ${PROJECT_IS_TOP_LEVEL})

include(GNUInstallDirs)

find_package(PkgConfig REQUIRED)
pkg_check_modules(PIPEWIRE REQUIRED IMPORTED_TARGET libpipewire-0.3>=0.3.64)

set(PW_SPECTRUM_WARNINGS -Wall -Wextra -Wpedantic -Wconversion -Wshadow)

add_subdirectory(src)

if(PW_SPECTRUM_BUILD_QML)
    find_package(Qt6 6.5 REQUIRED COMPONENTS Qml)
    qt_standard_project_setup(REQUIRES 6.5)
    set(QT_QML_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/qml)
    add_subdirectory(qml)
endif()

if(PW_SPECTRUM_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()

if(PW_SPECTRUM_BUILD_EXAMPLES AND PW_SPECTRUM_BUILD_QML)
    add_subdirectory(examples)
endif()
