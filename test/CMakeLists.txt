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

foreach(testFile ${testFiles})
    get_filename_component(testFilename "${testFile}" NAME_WLE)

    add_executable("${testFilename}" "${testFile}")
    target_link_libraries("${testFilename}" PRIVATE Qt::Test qbt_base)
    add_test(NAME "${testFilename}" COMMAND "${testFilename}")

    add_dependencies(check "${testFilename}")
endforeach()

if (GUI AND (CMAKE_SYSTEM_NAME STREQUAL "Darwin"))
    add_executable(testtorrentcreatordialog testtorrentcreatordialog.cpp)
    target_link_libraries(testtorrentcreatordialog PRIVATE Qt::Test qbt_common_cfg qbt_gui)
    if (WEBUI)
        target_link_libraries(testtorrentcreatordialog PRIVATE qbt_webui)
    endif()
    add_test(NAME testtorrentcreatordialog COMMAND testtorrentcreatordialog)
    add_dependencies(check testtorrentcreatordialog)
endif()
