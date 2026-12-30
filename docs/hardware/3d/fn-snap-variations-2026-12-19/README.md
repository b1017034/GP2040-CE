# FN snap-pin set (SCUF IMPACT shell)

The set last ordered from JLC3DP (2026-12-19, 1 pc each).

| Ordered file | Contents |
|---|---|
| `order/A1_pins_claw1_9.stl` – `A3_pins_claw3_9.stl` | snap pins, claw 1 (soft) / 2 / 3 (hard); D5.2/5.8/6.4 × L5/7/10 |
| `order/B_GNS_10.stl` | GNS sliders G1–G3 × Z2.5/2.85/3.2, and the guide |
| `order/C_FB_5.stl` | FB heads Z3.5/3.8/4.1, the base, and a GNS guide |
| `IR0_set_6parts.step` | 6 stick rings (ordered as STL; only the STEP is kept here) |

- `source/` — STEP files the scripts load.
- Scripts (CadQuery, run from this folder): `design.py` parts, `runner.py` runner sets, `check.py` fit check, `set6.py` rings.
  Create `var/out`, `var/jlc` and `ring/out` first.

`source/IR0_orig.step` is re-modelled from "scuf impact lock ring" by meloman766
(https://cults3d.com/en/3d-model/gadget/scuf-impact-lock-ring), CC BY.
