# <summary>
# Top level build for Draggables. The version comes from the VERSION file, which
# is the single source of truth; nothing else may state it.
# </summary>
# <remarks>
# Never configure inside the project folder: the folder is synced between
# machines and a build tree embeds absolute paths. The dev scripts build under
# the user's cache directory. An in source configure is refused below.
# The program is in src/ and its unit tests in tests/; the phase 0 proof
# under dev/ is kept as evidence and built only on request.
# </remarks>
cmake_minimum_required(VERSION 3.21)

file(STRINGS "${CMAKE_CURRENT_SOURCE_DIR}/VERSION" DRAGGABLES_VERSION LIMIT_COUNT 1)
string(STRIP "${DRAGGABLES_VERSION}" DRAGGABLES_VERSION)

# The release build stamps the version it is about to become, because the
# VERSION file is only moved on once the whole build has succeeded. Nothing
# else may set this.
set(DRAGGABLES_VERSION_OVERRIDE "" CACHE STRING "Version to stamp in place of the VERSION file. Set by the release build only.")
if(DRAGGABLES_VERSION_OVERRIDE)
    set(DRAGGABLES_VERSION "${DRAGGABLES_VERSION_OVERRIDE}")
endif()

project(Draggables VERSION ${DRAGGABLES_VERSION} LANGUAGES CXX)

if(CMAKE_BINARY_DIR STREQUAL CMAKE_SOURCE_DIR OR CMAKE_BINARY_DIR MATCHES "^${CMAKE_SOURCE_DIR}/")
    message(FATAL_ERROR "Build outside the project folder. Use the scripts in dev/.")
endif()

# Keep the source and build folders out of the compiled program. Without
# this, file names in assertions and debug records carry the builder's home
# path into the binary, and the binary ships.
add_compile_options(
    "-ffile-prefix-map=${CMAKE_SOURCE_DIR}=."
    "-ffile-prefix-map=${CMAKE_BINARY_DIR}=build"
)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

include(GNUInstallDirs)
find_package(Qt6 6.8 REQUIRED COMPONENTS Core Gui Network Qml Quick QuickControls2 Widgets)
# The tray entry (PLAN.md section 13, phase 15): KDE's status notifier library,
# installed by dev/install-build-deps.sh.
find_package(KF6StatusNotifierItem REQUIRED)
qt_standard_project_setup(REQUIRES 6.8)

enable_testing()

add_subdirectory(src)

option(DRAGGABLES_BUILD_TESTS "Build the unit tests" ON)
if(DRAGGABLES_BUILD_TESTS)
    add_subdirectory(tests)
endif()

# The phase 0 proof (PLAN.md section 6). Off by default: it is evidence, not
# part of the product, and is never packaged.
option(DRAGGABLES_BUILD_PHASE0 "Build the phase 0 proof program" OFF)
if(DRAGGABLES_BUILD_PHASE0)
    add_subdirectory(dev/phase0)
endif()
