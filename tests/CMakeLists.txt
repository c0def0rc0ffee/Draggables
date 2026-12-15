# <summary>
# Unit tests for the core library, run by ctest. A red suite never packages
# (PLAN.md section 7).
# </summary>
# <remarks>
# Each tst_*.cpp is one Qt Test executable linking draggables-core only, so
# the tests run on a build host with no display; tst_traymenu and
# tst_trayclicks link draggables-tray instead and run on the offscreen
# platform. tst_foldermodel writes under a temporary folder and waits on a file system watcher, so it is the slow one, still seconds.
# tst_fileops moves and copies real files, all inside a temporary folder, and
# tst_boxsettings reads and writes settings files there too.
# tst_plasmadesktop drives PlasmaDesktop through a fake script runner, never
# the real desktop, and tst_hideoptions covers the hiding keys of the settings
# file (PLAN.md section 13, phase 14); both were written from the headers alone,
# apart from tests marked in their remarks as added after review.
# tst_spec_updaterules and tst_updaterules cover the updater's rules, text in
# and text out with no network, and tst_updatekeys the two settings keys
# beside them (PLAN.md section 17, phase 23).
# </remarks>
find_package(Qt6 6.8 REQUIRED COMPONENTS Test)

foreach(test tst_icongrid tst_boxlist tst_boxgeometry tst_appearance tst_foldermodel tst_fileops tst_boxsettings tst_plasmadesktop tst_hideoptions tst_borders tst_titleheight
        tst_spec_updaterules tst_updaterules tst_updatekeys)
    qt_add_executable(${test} ${test}.cpp)
    target_link_libraries(${test} PRIVATE draggables-core Qt6::Test)
    add_test(NAME ${test} COMMAND ${test})
endforeach()

# The tray menu needs a widgets application; the offscreen platform lets it run
# with no display, like the rest.
qt_add_executable(tst_traymenu tst_traymenu.cpp)
target_link_libraries(tst_traymenu PRIVATE draggables-tray Qt6::Test)
add_test(NAME tst_traymenu COMMAND tst_traymenu)
set_tests_properties(tst_traymenu PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

# The tray click timing, on the same library and platform (PLAN.md section 14.2a).
qt_add_executable(tst_trayclicks tst_trayclicks.cpp)
target_link_libraries(tst_trayclicks PRIVATE draggables-tray Qt6::Test)
add_test(NAME tst_trayclicks COMMAND tst_trayclicks)
set_tests_properties(tst_trayclicks PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

# The input region, which needs Qt Quick for the window it is set on. InputMask
# belongs to the program, not to a library, so its source is compiled in here.
qt_add_executable(tst_inputmask tst_inputmask.cpp "${CMAKE_SOURCE_DIR}/src/InputMask.cpp" "${CMAKE_SOURCE_DIR}/src/InputMask.h")
target_include_directories(tst_inputmask PRIVATE "${CMAKE_SOURCE_DIR}/src")
target_link_libraries(tst_inputmask PRIVATE Qt6::Quick Qt6::Test)
add_test(NAME tst_inputmask COMMAND tst_inputmask)
set_tests_properties(tst_inputmask PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

# The release build's own search of the program for a home path.
add_test(NAME tst_leakgate COMMAND bash "${CMAKE_CURRENT_SOURCE_DIR}/tst_leakgate.sh" "${CMAKE_SOURCE_DIR}/build-zip.sh")
