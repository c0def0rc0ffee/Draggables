# Phase 0 checklist, 28/11/2026

What the person at the desk observes while `dev/run-phase0.sh` is running. Each line is
answered pass, fail or unverified in `RESULTS.md` beside this file, with the log copied in
and the home path replaced.

Start it with:

```bash
dev/run-phase0.sh
```

Two translucent boxes appear, blue at top left and orange lower down. Then:

1. **Layer, not a window.** Open the task manager on the panel or press Alt+Tab. The proof
   must not be listed. If it is, the surface is an ordinary window and nothing else below
   counts.
2. **Below windows.** Open any window and move it over a box. The window must cover the
   box. Minimise it: the box must be visible again.
3. **Above the wallpaper.** The boxes are visible over the wallpaper at all. If Plasma's
   desktop icons or widgets sit under a box, note whether they show through.
4. **Clicks fall through.** Right click on empty desktop between the boxes. Plasma's own
   desktop menu must open. Left click a Plasma desktop icon or widget away from the boxes:
   it must respond as usual.
5. **Clicks land.** Left click inside a box body: the log prints `click=boxA-body` or B.
6. **Move.** Drag a box by its title bar. The log prints `dragStart` and `dragEnd` with
   `maskAppliesThisDrag`. Then repeat step 4 in the area the box has left and on the area
   it now covers (the menu must not open there).
7. **Menu.** Right click a title bar. A two item menu opens inside the surface. Click
   Report: the log prints `report=menu`. Open it again and click on a box body to close
   it: the log prints `menu=closed`.
8. **Drop in.** Drag a file from Dolphin into a box body. The box says "release to drop"
   while over it and "got 1 item(s)" after. The log prints `dropEntered` and `dropped`
   with `local=1`. Nothing is moved or copied by the proof: the file stays where it was.
9. **Drag out.** Drag the "drag me out" token from a box into a Dolphin window or onto a
   text editor. The log prints `dragOut=started` and `dragOut=finished`. Dolphin should
   offer to copy a small text file; a text editor shows its one line. Decline or delete
   the copy afterwards, it is a temporary file.
10. **Show desktop.** Use Plasma's show desktop (Meta+D, or the panel widget) with a
    window open. Say whether the boxes are visible on the revealed desktop. Then undo it.
    Note any `event=` lines that appeared.
11. **Quit.** Right click a title bar and choose Quit. The log prints `menu=quit-triggered`
    and the run ends with the path of the log.

Then once more with the strip, to answer whether a reserved strip gets in Plasma's way:

```bash
dev/run-phase0.sh --strip
```

12. A faint blue line sits along the top edge. Right click it: the menu must open and its
    items must be clickable. Move the pointer along the top edge of the screen with a
    maximised window open: does the strip take clicks meant for that window's title bar?
    Does Plasma's own top edge behaviour (if any) still work? Quit from the menu.

Fallbacks, only if step 1 or 2 fails, each run and noted the same way:

```bash
dev/run-phase0.sh --layer background
```

```bash
dev/run-phase0.sh --layer top
```
