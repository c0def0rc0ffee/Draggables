/**
 * <summary>
 * Prints every panel's id, screen, edge and hiding mode, and every desktop's id,
 * screen, layout and file filter mode. Reads only.
 * </summary>
 * <remarks>
 * Run through Plasma's own scripting interface:
 *   qdbus6 org.kde.plasmashell /PlasmaShell org.kde.PlasmaShell.evaluateScript "$(cat read-state.js)"
 * It prints whether a filter pattern is set, never the pattern itself, so the
 * output carries nothing about the files on the desktop. Setting the current
 * config group does not mark the containment changed, so nothing is written.
 * </remarks>
 */
var ps = panels();
for (var i = 0; i < ps.length; ++i) {
    var p = ps[i];
    print("panel id=" + p.id + " screen=" + p.screen + " location=" + p.location + " hiding=" + p.hiding + "\n");
}
var ds = desktops();
for (var j = 0; j < ds.length; ++j) {
    var d = ds[j];
    d.currentConfigGroup = ["General"];
    print("desktop id=" + d.id + " screen=" + d.screen + " type=" + d.type
        + " filterMode=" + d.readConfig("filterMode", "unset")
        + " filterPatternSet=" + (d.readConfig("filterPattern", "") !== "" ? "yes" : "no") + "\n");
}
