# <summary>
# Builds the Draggables program and the core library the tests share.
# </summary>
# <remarks>
# draggables-core holds BoxList, IconGrid, FolderModel, FileOps, BoxSettings, PlasmaDesktop and UpdateRules
# (the updater's rules, text in and text out, PLAN.md section 17): Qt Core,
# Gui and D-Bus (PlasmaDesktop's runner talks to plasmashell; the tests replace it), no Quick, so the unit tests link it and run without a display. The program adds InputMask and the
# QML, compiled into the binary as the module "Draggables". The QML files
# live under qml/ for tidiness and are aliased to the module root, because
# only files at the root become QML types. The layer shell QML module is
# loaded from the system at run time, not linked, which is why CMake warns
# that the plugin "will not be linked"; the warning is expected.
# draggables-tray holds TrayMenu alone, on Qt Widgets, so its test needs no
# tray; the program adds TrayEntry, which links KDE's status notifier library
# (PLAN.md section 13, phase 15).
# </remarks>
add_library(draggables-core STATIC
    BoxList.cpp BoxList.h
    BoxSettings.cpp BoxSettings.h
    FileOps.cpp FileOps.h
    FolderModel.cpp FolderModel.h
    IconGrid.cpp IconGrid.h
    PlasmaDesktop.cpp PlasmaDesktop.h
    UpdateRules.cpp UpdateRules.h
)
target_include_directories(draggables-core PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")
find_package(Qt6 6.8 REQUIRED COMPONENTS DBus)
target_link_libraries(draggables-core PUBLIC Qt6::Core Qt6::Gui Qt6::DBus)

# The tray menu on its own, Qt Widgets only, so tests/tst_traymenu can build it
# and trigger its items with no tray and no session bus (PLAN.md section 13, phase 15).
# TrayClicks, which tells a double click on the entry from a single one, sits
# here for the same reason (PLAN.md section 14.2a).
add_library(draggables-tray STATIC TrayMenu.cpp TrayMenu.h TrayClicks.cpp TrayClicks.h)
target_include_directories(draggables-tray PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(draggables-tray PUBLIC Qt6::Widgets)

# Updater (PLAN.md section 17, phase 24) is the one user of Qt Network; its
# TLS support is a plugin in the same system package. It is part of the
# program, not of a library: its rules are in draggables-core and tested there.
qt_add_executable(draggables main.cpp TrayEntry.cpp TrayEntry.h Updater.cpp Updater.h)

set_source_files_properties(qml/Main.qml PROPERTIES QT_RESOURCE_ALIAS Main.qml)
set_source_files_properties(qml/Box.qml PROPERTIES QT_RESOURCE_ALIAS Box.qml)
set_source_files_properties(qml/FileIcon.qml PROPERTIES QT_RESOURCE_ALIAS FileIcon.qml)
set_source_files_properties(qml/FileMenu.qml PROPERTIES QT_RESOURCE_ALIAS FileMenu.qml)
set_source_files_properties(qml/BoxMenu.qml PROPERTIES QT_RESOURCE_ALIAS BoxMenu.qml)
set_source_files_properties(qml/DesktopMenu.qml PROPERTIES QT_RESOURCE_ALIAS DesktopMenu.qml)
set_source_files_properties(qml/SettingsWindow.qml PROPERTIES QT_RESOURCE_ALIAS SettingsWindow.qml)

qt_add_qml_module(draggables
    URI Draggables
    VERSION 1.0
    SOURCES InputMask.cpp InputMask.h
    QML_FILES qml/Main.qml qml/Box.qml qml/FileIcon.qml qml/FileMenu.qml qml/BoxMenu.qml qml/DesktopMenu.qml qml/SettingsWindow.qml
)

target_compile_definitions(draggables PRIVATE DRAGGABLES_VERSION_STRING="${PROJECT_VERSION}")
target_link_libraries(draggables PRIVATE draggables-core draggables-tray Qt6::Gui Qt6::Network Qt6::Qml Qt6::Quick Qt6::QuickControls2
    Qt6::Widgets KF6::StatusNotifierItem)

# The launcher entry, with the installed program's path and the version
# stamped in. The template's comment header is for people reading the source
# and is stripped, as install.sh strips it, so the installed entry does not
# carry a note about a substitution that has already happened.
set(DRAGGABLES_EXEC "${CMAKE_INSTALL_FULL_BINDIR}/draggables")
set(_entry_template "${CMAKE_SOURCE_DIR}/data/draggables.desktop.in")
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${_entry_template}")
file(READ "${_entry_template}" _entry)
string(REGEX REPLACE "#[^\n]*\n" "" _entry "${_entry}")
string(CONFIGURE "${_entry}" _entry @ONLY)
file(WRITE "${CMAKE_BINARY_DIR}/data/draggables.desktop" "${_entry}")

install(TARGETS draggables RUNTIME DESTINATION "${CMAKE_INSTALL_BINDIR}")
install(FILES "${CMAKE_BINARY_DIR}/data/draggables.desktop" DESTINATION "${CMAKE_INSTALL_DATADIR}/applications")
# The application icon, as the one scalable file, where the desktop looks for
# application icons. The launcher entry names it "draggables".
install(FILES "${CMAKE_SOURCE_DIR}/data/icons/draggables.svg" DESTINATION "${CMAKE_INSTALL_DATADIR}/icons/hicolor/scalable/apps")
