/**
 * <summary>
 * Puts Folder View's filter back to Plasma's defaults: show all files, pattern "*".
 * </summary>
 * <remarks>
 * Probe step 2b. This restores the meaning of the state read before the probe
 * (filterMode and filterPattern absent, so their defaults 0 and "*"), not its
 * exact bytes: the scripting interface can write a key but not remove one, so
 * the two keys stay in the layout file holding their default values.
 * </remarks>
 */
var ds = desktops();
for (var j = 0; j < ds.length; ++j) {
    var d = ds[j];
    d.currentConfigGroup = ["General"];
    d.writeConfig("filterMode", 0);
    d.writeConfig("filterPattern", "*");
    d.reloadConfig();
}
print("filter cleared on " + ds.length + " desktops\n");
