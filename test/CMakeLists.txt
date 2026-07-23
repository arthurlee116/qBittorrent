find_package(Qt6 REQUIRED COMPONENTS Test)

enable_testing(true)
add_custom_target(check COMMAND ${CMAKE_CTEST_COMMAND} --output-on-failure)

include_directories("../src")

set(testFiles
    testalgorithm.cpp
    testbittorrentpeeraddress.cpp
    testbittorrenttrackerentry.cpp
    testconceptsexplicitlyconvertibleto.cpp
    testconceptsstringable.cpp
    testglobal.cpp
    testorderedset.cpp
    testpath.cpp
    testutilsbytearray.cpp
    testutilscompare.cpp
    testutilsdatetime.cpp
    testutilsgzip.cpp
    testutilshashvalue.cpp
    testutilsio.cpp
    testutilsmisc.cpp
    testutilsnet.cpp
    testutilsnumber.cpp
    testutilsstring.cpp
    testutilsversion.cpp
)

if (GUI)
    list(APPEND testFiles testoptionsdialogui.cpp)
    qt_wrap_ui(testOptionsDialogUIHeaders "../src/gui/optionsdialog.ui")
endif()

foreach(testFile ${testFiles})
    get_filename_component(testFilename "${testFile}" NAME_WLE)

    add_executable("${testFilename}" "${testFile}")
    target_link_libraries("${testFilename}" PRIVATE Qt::Test qbt_base)
    add_test(NAME "${testFilename}" COMMAND "${testFilename}")

    add_dependencies(check "${testFilename}")
endforeach()

if (GUI)
    target_sources(testoptionsdialogui PRIVATE ${testOptionsDialogUIHeaders})
    target_include_directories(testoptionsdialogui PRIVATE ${CMAKE_CURRENT_BINARY_DIR})
    target_link_libraries(testoptionsdialogui PRIVATE qbt_gui)
    if (WEBUI)
        target_link_libraries(testoptionsdialogui PRIVATE qbt_webui)
    endif()
    set_tests_properties(testoptionsdialogui PROPERTIES
        ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
    )
endif()
