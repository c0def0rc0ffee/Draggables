# Probe, 30/11/2026: hiding Plasma's desktop icons and panels

Milestone 4, phase 13 (`PLAN.md` section 13). Plasma 6.6.6, KWin 6.6.6, two screens, one
panel. Plasma's source was read on its public mirror, master branch, the same day.

## Can Plasma catch a double click on the desktop for us?

No. A desktop mouse action trigger is a button and its modifiers. The function that makes
the trigger string handles press, release and double click in one branch, so a double click
gives the same string as a single press, and the desktop containment never handles the
double click event at all: it reacts to press, release and the wheel only
(libplasma `containmentactions.cpp`, `eventToString`; `plasmaquick/plasmoid/containmentitem.cpp`).
A mouse action plugin is therefore not a route.

## Hiding the icons

Folder View's settings, all in its General group: `filterMode` (0 show all, 1 show
matching, 2 hide matching, default 0), `filterPattern` (default `*`), `filterMimeTypes`,
`url`. Writing a key that Folder View declares reaches the running desktop at once, and a
script's changes are applied when the script ends (plasma-workspace
`shell/scripting/applet.cpp`). A script can write a key but cannot remove one.

## Hiding panels

A panel's `hiding` takes `autohide`, `dodgewindows` or `windowsgobelow`; anything else
means always visible, and the change applies at once. No mode takes a panel off the screen:
hidden can only mean auto hide. Reading the mode back cannot tell windows go below from
always visible (both read as `none`), so a panel in windows go below mode cannot be put
back exactly from a script and must be left out or read from Plasma's own settings file.
Panels are found again by `id`, which `panelById` accepts (plasma-workspace
`shell/scripting/panel.cpp`, `scriptengine_v1.cpp`).

## State on this desktop before any change

Read with `read-state.js`, which changes nothing:

    panel id=3 screen=0 location=bottom hiding=autohide
    desktop id=1 screen=0 type=org.kde.plasma.folder filterMode=unset filterPatternSet=no
    desktop id=2 screen=1 type=org.kde.plasma.folder filterMode=unset filterPatternSet=no

## On this desktop

Run with the owner's yes, after dated copies of Plasma's layout file and shell settings
file were taken beside the originals. The whole sequence was run twice at the owner's
request; the owner watched both screens at each step.

| Step | Script | Seen | Read back |
|---|---|---|---|
| Hide the icons | `hide-icons.js` | Gone on both screens, wallpaper and boxes still there, both runs | filterMode 1, pattern set, both desktops |
| Show the icons | `show-icons.js` | All back, both runs; the owner saw them in the same places | filterMode 0, pattern `*` |
| Panel always visible | `panel-show.js` | Stayed up with the pointer away from the edge | hiding none |
| Panel back on auto hide | `panel-autohide.js` | Slid away and returned at the edge | hiding autohide, shell settings back to their value |

Compared with the dated copies afterwards, printing counts only, never file names:

- Shell settings: the panel's visibility mode is back to its original value.
- Layout, first screen's desktop: icon positions identical.
- Layout, second screen's desktop: the same nine icons have saved positions, but two are
  saved at different cells and the grid size header changed; the screen mapping gained
  one entry and the changed positions list grew. No file on the desktop changed during
  the probe. After the first run the positions of both screens matched the copy; the
  difference appeared during the second run. The cause is not known. It may be Folder View
  laying out the second screen again when it went empty and refilled.
- Both desktops: `filterMode` and `filterPattern` now present at their defaults, as
  expected, since a script cannot remove a key.

So: hiding and showing the icons and switching a panel work live from a script, but
hiding through the filter is not shown to leave every icon where it was. This was the
state after the second run; the third run below answers it.

## Saving and writing back the icon positions

Folder View keeps each desktop's icon positions as one text value, `positions`, in its
General group, which a script reads and writes whole. `positions.sh` saves every desktop's
value to a file readable by the owner only, writes saved values back, and compares, printing
only "same" or "differs" per desktop.

Third run, with the owner's yes: positions saved, icons hidden and shown, compared at once
and again after the owner had looked (both desktops the same each time), saved values
written back (Plasma accepted the write and wrote its layout file within a second),
compared once more (the same). The owner saw every icon in place.

The drift seen in the second run did not happen this time, so the write back is shown to
apply cleanly and to leave positions as they were, but not shown to correct a drift. Phase
14 saves before every hide and writes back after every show regardless, and compares, so
that a drift, if it comes, is both corrected and logged.

## Conclusion

Hiding Plasma's icons through Folder View's filter and switching panels through their
hiding mode both work live from a script on Plasma 6.6.6, on both screens, and both put
back. A double click on the bare desktop cannot be caught; route C (inside a box) was
chosen. Phase 14 can start.

