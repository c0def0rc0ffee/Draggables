# <summary>
# Builds draggables-phase0, the throwaway proof for PLAN.md phase 0.
# </summary>
# <remarks>
# The QML is compiled into the binary and InputMask is registered as a QML
# element from C++, so the proof is one file to run. The layer shell QML
# module is loaded from the system at run time and is not linked, which is
# why CMake warns that the plugin "will not be linked".
# </remarks>
qt_add_executable(draggables-phase0 main.cpp)

qt_add_qml_module(draggables-phase0
    URI DraggablesPhase0
    VERSION 1.0
    SOURCES InputMask.cpp InputMask.h
    QML_FILES Phase0.qml
)

target_link_libraries(draggables-phase0 PRIVATE Qt6::Core Qt6::Gui Qt6::Qml Qt6::Quick Qt6::QuickControls2)
