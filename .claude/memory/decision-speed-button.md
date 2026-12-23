---
name: decision-speed-button
description: Android's game speed control (issue 19) is one overlay button like ReSettlered II's HUD, only in a running map, Android only
metadata:
  type: project
---

Game speed and F12's minute jump on Android are one button over the map's
top right corner, drawn like ReSettlered II's `runtime/hud.c` (half
transparent, the launcher's kit): a tap steps 1x, 1.5x, 2x, holding it
presses F12. It shows only while a map runs, never in the main menu. A
patch only on Android, on by default (owner, 2026-12-23).

**Why:** a phone has no number pad or F12; the owner wanted the overlay
the way ReSettlered II does it, not a gesture or two buttons.

**How to apply:** keep it one button pressing the game's own keys; the
desktop gets no button. Related: [[decision-android-touch]].
