/**
 * <summary>
 * Prints, one line per desktop, a JSON object holding the desktop's id and Folder
 * View's saved icon positions exactly as Plasma stores them.
 * </summary>
 * <remarks>
 * Probe step 3a. The output names the files on the desktop, so it is sent to a
 * private file by positions.sh and never shown. Folder View keeps the positions
 * as one text value in its General group; reading it changes nothing.
 * </remarks>
 */
var ds = desktops();
for (var j = 0; j < ds.length; ++j) {
    var d = ds[j];
    d.currentConfigGroup = ["General"];
    print(JSON.stringify({ id: d.id, positions: d.readConfig("positions", "") }) + "\n");
}
