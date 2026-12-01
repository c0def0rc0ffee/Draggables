/**
 * <summary>
 * Hides Plasma's desktop icons on every screen by setting Folder View's filter
 * to show only names matching a pattern no file has.
 * </summary>
 * <remarks>
 * Probe step 2a. No file is moved, renamed or opened; Folder View simply shows
 * nothing. filterMode 1 means show files matching; the pattern is a name that
 * cannot occur on a desktop because it contains a slash. Both keys are declared
 * in Folder View's config scheme, so the write reaches the running desktop at
 * once (plasma-workspace shell/scripting/applet.cpp, writeConfig).
 * </remarks>
 */
var ds = desktops();
for (var j = 0; j < ds.length; ++j) {
    var d = ds[j];
    d.currentConfigGroup = ["General"];
    d.writeConfig("filterPattern", "draggables/hidden");
    d.writeConfig("filterMode", 1);
    d.reloadConfig();
}
print("filter set on " + ds.length + " desktops\n");
