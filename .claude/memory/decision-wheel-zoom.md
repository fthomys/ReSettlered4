---
name: decision-wheel-zoom
description: wheel zoom jumps between fixed levels; a gliding zoom was tried and rejected
metadata:
  type: project
---

`wheel_zoom` jumps to the next of six levels (50 to 200 %) per notch, around the pointer, on by default. A version that glided to each level over 150 ms (stepped from `IGfxEngine::RenderFrame`) was built and the owner had it removed.

**Why:** the owner tried the gliding zoom and found it did not work right (2026-12-12); they did not say what went wrong.

**How to apply:** keep the jumps. Before trying smooth zoom again, ask the owner what failed (stutter, wrong anchor, something else).
