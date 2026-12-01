#!/usr/bin/env bash
# <summary>
# Saves Folder View's icon positions for every desktop, or writes saved ones back.
#   positions.sh save    <file>   write the positions to <file>, readable by the owner only
#   positions.sh restore <file>   write the positions in <file> back to each desktop
#   positions.sh compare <file>   say, per desktop, whether the current positions equal <file>
# </summary>
# <remarks>
# Probe step 3. The file names the files on the desktop, so it is created with a
# private mask and its contents are never printed; compare prints only "same" or
# "differs". restore builds one script that writes each saved value back with
# writeConfig and reloadConfig, the same calls hide-icons.js uses, and passes it to
# Plasma's own scripting interface. It writes only the positions key.
# </remarks>
set -euo pipefail
here="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
# <summary>Runs one script in plasmashell through its D-Bus evaluateScript method.</summary>
# <param name="$1">The script text.</param>
# <returns>What the script printed, on standard output; qdbus6's status.</returns>
run() { qdbus6 org.kde.plasmashell /PlasmaShell org.kde.PlasmaShell.evaluateScript "$1"; }
mode="${1:?save, restore or compare}"; file="${2:?a file path}"
case "$mode" in
    save)
        umask 077
        run "$(cat "$here/save-positions.js")" | grep -v '^$' > "$file"
        echo "saved $(wc -l < "$file") desktops"
        ;;
    restore)
        script="$(python3 -I -c '
import json, sys
out = []
for line in open(sys.argv[1], encoding="utf-8"):
    line = line.strip()
    if not line: continue
    o = json.loads(line)
    out.append("var d = desktopById(%d); d.currentConfigGroup = [\"General\"]; d.writeConfig(\"positions\", %s); d.reloadConfig();" % (o["id"], json.dumps(o["positions"])))
out.append("print(\"positions written\\n\");")
print("\n".join(out))
' "$file")"
        run "$script"
        ;;
    compare)
        now="$(mktemp)"; trap 'rm -f "$now"' EXIT
        run "$(cat "$here/save-positions.js")" | grep -v '^$' > "$now"
        python3 -I -c '
import json, sys
a = {json.loads(l)["id"]: json.loads(l)["positions"] for l in open(sys.argv[1]) if l.strip()}
b = {json.loads(l)["id"]: json.loads(l)["positions"] for l in open(sys.argv[2]) if l.strip()}
for k in sorted(set(a) | set(b)):
    print("desktop id=%s %s" % (k, "same" if a.get(k) == b.get(k) else "differs"))
' "$file" "$now"
        ;;
    *) echo "unknown mode: $mode" >&2; exit 1 ;;
esac
