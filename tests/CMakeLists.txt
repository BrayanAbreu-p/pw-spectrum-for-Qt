find_package(Qt6 6.5 REQUIRED COMPONENTS Test)

function(pw_spectrum_add_test name)
    add_executable(${name} ${name}.cpp)
    target_link_libraries(${name} PRIVATE Qt6::Test ${ARGN})
    target_compile_options(${name} PRIVATE ${PW_SPECTRUM_WARNINGS})
    set_target_properties(${name} PROPERTIES AUTOMOC ON)
    add_test(NAME ${name} COMMAND ${name})
    set_tests_properties(${name} PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
endfunction()

pw_spectrum_add_test(tst_analyzersettings PwSpectrum::PwSpectrum)
pw_spectrum_add_test(tst_analyzer PwSpectrum::PwSpectrum)
