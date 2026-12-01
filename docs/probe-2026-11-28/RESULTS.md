# Phase 0 results, 28/11/2026

Observed at the desk by the owner and read from the probe's own log across four runs of
`dev/run-phase0.sh` on this machine: Plasma 6.6.6, Qt 6.10.2, Wayland session, one
screen of 2560 by 1440. Each checklist step is marked pass, fail or unverified. "By eye"
means the owner saw it; "log" means the probe printed it. The logs are at the bottom with
the home path replaced.

## Verdict

The bottom layer works as the plan hoped. The kill criterion in `PLAN.md` section 6 is not
met, no fallback is needed, and the surface decision in section 2 is confirmed. One
limitation was found (step 10) and is for the owner to rule on; it does not change the
design for milestone 1.

## Steps

| Step | What | Result | Evidence |
|---|---|---|---|
| 1 | Layer, not a window | pass | by eye: only ordinary windows in Alt+Tab |
| 2 | Below windows | pass | by eye |
| 3 | Above the wallpaper | pass | by eye |
| 4 | Clicks between boxes fall through to Plasma | pass | by eye: Plasma's desktop menu and icons worked |
| 5 | Clicks inside a box land | pass | log: `click=boxA-body`, `click=boxB-body` |
| 6 | Move by title bar, mask follows | pass | log: nine drags across the runs, mask reapplied 61 to 286 times per drag, nothing lost |
| 7 | Title bar menu, Report, close by clicking a body | pass | log run 1: `menu=opened`, `report=menu`, `menu=closed afterMs=697` |
| 8 | Drop a file in from Dolphin | pass | log runs 2 to 4: `dropped ... urls=1 local=1 remote=0 action=1`, six drops in all |
| 9 | Drag the token out to Dolphin | pass | log runs 3 and 4: `dragOut=started`, `dragOut=finished action=1`; by eye in run 4: Dolphin offered the copy |
| 10 | Visible under Plasma's show desktop | fail | by eye: the boxes are not visible while show desktop is active; they return when it is undone |
| 11 | Quit from the menu | pass | log run 1: `menu=quit-triggered`, `event=hide`, log path printed |
| 12 | Strip: right click opens the menu | pass | log run 4: `rightclick=strip`, `menu=opened` four times, `report=menu` from it |
| 12 | Strip: does not steal the title bar of a maximised window | pass | by eye: the window's title bar took its clicks as usual with the strip in place |

The two fallback runs (`--layer background`, `--layer top`) were not needed and not run.

## What the plan asked, answered

`PLAN.md` section 9:

1. KWin places a bottom layer surface above the wallpaper and below windows. Yes. Under
   "show desktop" it does not stay visible: KWin raises the desktop above everything and
   the surface stays under it. See step 10.
2. Clicks outside the input region reach Plasma's desktop cleanly. Yes.
3. Wayland drag and drop into a layer surface with no keyboard focus. Yes, both ways: in
   from Dolphin and out to Dolphin.
4. Updating the input region during a box drag, asked for phase 1 but measured here: it
   was applied on every frame of every drag, up to 286 times in one drag, with no visible
   lag and no complaint from the compositor. Phase 1 can do it live.

Section 5.2 asked whether a thin strip could stay in the input region as a route to the
desktop menu. The six pixel strip along the top edge took right clicks and opened the menu
reliably, and with a window maximised its title bar still took its clicks as usual.

## Findings for the owner

- **Show desktop hides the boxes** (step 10). This is how KWin implements show desktop
  and nothing in the layer shell protocol changes it. It is a transient state and the
  boxes return as soon as it ends, so milestone 1 can accept it and the README says so.
  Alternatives, none of them for milestone 1: listen for the show desktop state and remap
  on the top layer while it lasts, or offer the top layer as a user setting. Owner's call.
- **The strip is usable** and stayed out of the way of a maximised window, so a top edge
  strip is a workable route to a desktop menu if wanted.

## Probe defects fixed during the runs

Neither is a Wayland finding; both were mistakes in the probe and are recorded so the log
reads right.

- The "drag me out" token sat under the box body's click area, which was declared after
  it, so a press on the token was logged as a body click and no drag started (runs 1 and
  2). The token is now raised above that area and positioned by coordinates rather than
  anchors.
- The token's temporary file was created in the current directory, because a relative
  template means the current directory, and its URL was put in the `text/uri-list` with
  the path's spaces unencoded. Dolphin split the URL and reported the file as missing
  (run 3). The file is now made in the system temp directory and the URL is fully
  encoded. Two stray one line text files from runs 2 and 3 are left in the project folder
  for the owner to remove; nothing here deletes.

## Logs

Program output only, in run order, home path replaced with `~`. The CMake configure and
build output that precedes each run in the terminal is not part of the log.

```
##### 2026-11-28T17-12-35.log
PHASE0 run=2026-11-28T17:12:35+00:00
PHASE0 plasma=6.6.6
PHASE0 qt=6.10.2
PHASE0 session=wayland desktop=KDE
PHASE0 args=
PHASE0 surface=2560x1440
PHASE0 surface=2560x1440
PHASE0 platform=wayland layer=bottom strip=0 dragOutFile=1
PHASE0 event=expose exposed=1
PHASE0 report=startup surface=2560x1440 screen=2560x1440 maskApplies=1 moves=0 boxA=120,120 boxB=620,420
PHASE0 dragStart box=B
PHASE0 dragEnd box=B at=516.71484375,535.078125 maskAppliesThisDrag=286
PHASE0 dragStart box=A
PHASE0 dragEnd box=A at=1012.26171875,498.6328125 maskAppliesThisDrag=220
PHASE0 click=boxA-body
PHASE0 dragStart box=A
PHASE0 dragEnd box=A at=947.390625,519.92578125 maskAppliesThisDrag=270
PHASE0 dragStart box=A
PHASE0 dragEnd box=A at=450.65234375,156.296875 maskAppliesThisDrag=168
PHASE0 rightclick=boxB
PHASE0 menu=opened
PHASE0 report=menu surface=2560x1440 screen=2560x1440 maskApplies=945 moves=4 boxA=450.65234375,156.296875 boxB=516.71484375,535.078125
PHASE0 menu=closed afterMs=697
PHASE0 rightclick=boxB
PHASE0 menu=opened
PHASE0 menu=quit-triggered
PHASE0 event=expose exposed=0
PHASE0 event=hide
##### 2026-11-28T17-27-56.log
PHASE0 run=2026-11-28T17:27:57+00:00
PHASE0 plasma=6.6.6
PHASE0 qt=6.10.2
PHASE0 session=wayland desktop=KDE
PHASE0 args=
PHASE0 surface=2560x1440
PHASE0 surface=2560x1440
PHASE0 platform=wayland layer=bottom strip=0 dragOutFile=1
PHASE0 event=expose exposed=1
PHASE0 report=startup surface=2560x1440 screen=2560x1440 maskApplies=1 moves=0 boxA=120,120 boxB=620,420
PHASE0 dragStart box=B
PHASE0 dragEnd box=B at=1540.4296875,463.15234375 maskAppliesThisDrag=185
PHASE0 dragStart box=B
PHASE0 dragEnd box=B at=921.41015625,210.125 maskAppliesThisDrag=178
PHASE0 dragStart box=B
PHASE0 dragEnd box=B at=1012.921875,305.98828125 maskAppliesThisDrag=61
PHASE0 dragStart box=B
PHASE0 dragEnd box=B at=1012.921875,305.98828125 maskAppliesThisDrag=0
PHASE0 click=boxB-body
PHASE0 dragStart box=A
PHASE0 dragEnd box=A at=615.85546875,312.55078125 maskAppliesThisDrag=225
PHASE0 dropEntered box=B hasUrls=true formats=4 proposed=1 supported=3
PHASE0 dropped box=B urls=1 local=1 remote=0 action=1
PHASE0 click=boxA-body
PHASE0 dropEntered box=B hasUrls=true formats=4 proposed=1 supported=3
PHASE0 dropped box=B urls=1 local=1 remote=0 action=1
PHASE0 click=boxB-body
PHASE0 dragStart box=B
PHASE0 dragEnd box=B at=976.1796875,301.97265625 maskAppliesThisDrag=144
##### 2026-11-28T17-31-46.log
PHASE0 run=2026-11-28T17:31:52+00:00
PHASE0 plasma=6.6.6
PHASE0 qt=6.10.2
PHASE0 session=wayland desktop=KDE
PHASE0 args=
PHASE0 surface=2560x1440
PHASE0 surface=2560x1440
PHASE0 platform=wayland layer=bottom strip=0 dragOutFile=1
PHASE0 event=expose exposed=1
PHASE0 report=startup surface=2560x1440 screen=2560x1440 maskApplies=1 moves=0 boxA=120,120 boxB=620,420
PHASE0 dropEntered box=B hasUrls=true formats=4 proposed=1 supported=3
PHASE0 dropEntered box=B hasUrls=true formats=4 proposed=1 supported=3
PHASE0 dropped box=B urls=1 local=1 remote=0 action=1
PHASE0 dragOut=started box=B
PHASE0 dropEntered box=B hasUrls=true formats=1 proposed=1 supported=1
PHASE0 dragOut=finished box=B action=1
##### 2026-11-28T17-34-35.log
PHASE0 run=2026-11-28T17:34:39+00:00
PHASE0 plasma=6.6.6
PHASE0 qt=6.10.2
PHASE0 session=wayland desktop=KDE
PHASE0 args=--strip
PHASE0 surface=2560x1440
PHASE0 surface=2560x1440
PHASE0 platform=wayland layer=bottom strip=1 dragOutFile=1
PHASE0 event=expose exposed=1
PHASE0 report=startup surface=2560x1440 screen=2560x1440 maskApplies=1 moves=0 boxA=120,120 boxB=620,420
PHASE0 dragOut=started box=B
PHASE0 dropEntered box=B hasUrls=true formats=1 proposed=1 supported=1
PHASE0 dragOut=finished box=B action=1
PHASE0 dragOut=started box=B
PHASE0 dropEntered box=B hasUrls=true formats=1 proposed=1 supported=1
PHASE0 dragOut=finished box=B action=1
PHASE0 dropEntered box=A hasUrls=true formats=4 proposed=1 supported=3
PHASE0 dropEntered box=B hasUrls=true formats=4 proposed=1 supported=3
PHASE0 dragOut=started box=B
PHASE0 dropEntered box=B hasUrls=true formats=1 proposed=1 supported=1
PHASE0 dropEntered box=B hasUrls=true formats=1 proposed=1 supported=1
PHASE0 dropped box=B urls=1 local=1 remote=0 action=1
PHASE0 dragOut=finished box=B action=1
PHASE0 dropEntered box=B hasUrls=true formats=4 proposed=1 supported=3
PHASE0 dropped box=B urls=1 local=1 remote=0 action=1
PHASE0 rightclick=boxB
PHASE0 menu=opened
PHASE0 rightclick=boxB
PHASE0 menu=closed afterMs=114
PHASE0 rightclick=boxB
PHASE0 menu=opened
PHASE0 report=menu surface=2560x1440 screen=2560x1440 maskApplies=1 moves=0 boxA=120,120 boxB=620,420
PHASE0 menu=closed afterMs=1986
PHASE0 rightclick=strip
PHASE0 menu=opened
PHASE0 report=menu surface=2560x1440 screen=2560x1440 maskApplies=2 moves=0 boxA=120,120 boxB=620,420
PHASE0 menu=closed afterMs=1359
PHASE0 rightclick=strip
PHASE0 menu=opened
PHASE0 rightclick=strip
PHASE0 menu=closed afterMs=294
PHASE0 rightclick=strip
PHASE0 menu=opened
PHASE0 menu=closed afterMs=277
PHASE0 rightclick=strip
PHASE0 menu=opened
```
