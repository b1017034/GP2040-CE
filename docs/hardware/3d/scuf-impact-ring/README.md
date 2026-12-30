# SCUF IMPACT stick ring — extra cap clearance

Parametric re-model of the stick ring so wide/tall thumbstick caps don't hit it.

Base geometry: "scuf impact lock ring" by meloman766 — Cults3D #1281602
(https://cults3d.com/en/3d-model/gadget/scuf-impact-lock-ring), CC BY. Dimensions were
read from its `scuf_v6.stl`; the bayonet tabs, lock-tool grooves and flange underside are
unchanged, only the stick-side bore and the top height vary.

Original: OD 30, top at z=5 (flange 2 mm above its seating face), inner cone ID 24 → 20.4,
two 90° bayonet tabs (R13, z 0.5–1.5), two lock-tool grooves (R11.5–13.5, floor z=3.1).

| Part | Change | Top ID | Dots (flange underside) |
|---|---|---|---|
| `IR0_orig` | none (reference) | 20.4 | 1 |
| `IR1_chamfer22` | 45° chamfer at the top inner edge (~0.6 mm deep) | 22.0 | 2 |
| `IR2_bore22` | inner wall straight at R11.0 from z=3 up | 22.0 | 3 |
| `IR3_bore22_h4.5` | IR2 + top lowered 0.5 mm (grooves 1.4 mm deep) | 22.0 | 4 |

- R11.0 leaves a 0.5 mm wall to the lock-tool grooves — the largest bore without breaking into them.
- Thin features carried over from the original: skirt bottom edge is a knife edge, groove floor is 0.1 mm. SLA only.
- `IR_set_4parts.*` — JLC3DP runner set (3 mm bar, 1.6 mm stubs on the flange OD at 270°; sand the nub).
  Ordered 2026-12-08 ×2 sets (left + right stick) in JLC Black Resin (SLA; tougher and 65 °C HDT vs Imagine Black's 46 °C),
  combined into the FN-spacer order. Thin-wall DFM warning accepted (same thin features as the original).
- `scripts/build_rings.py` — `freecadcmd.exe build_rings.py` regenerates everything.
