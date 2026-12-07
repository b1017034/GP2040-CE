# Controller FN-button spacers (SCUF IMPACT shell)

Extended FN-button parts so the button can be pressed with the SCUF IMPACT shell closed.

- `FB_*` — FireBird A* (BZL) board: sliding head with a nub through the jack opening.
  Types 1–3 (dots on part): nub D4.4 / D4.4 lowered 0.6 mm / D3.6; lengths 3, 5, 7, 10 mm.
  Uses the original base (`fb-a-star-spacer` STEP) fixed with 2× M2 self-tapping screws.
- `GNS_*` — HML/GNS board (MT2 side-push switch): guide + slider.
  Slider types 1–4: gap/rod Z = 0.30/2.5, 0.15/2.5, 0.50/2.5, 0.30/3.2; lengths 6, 9, 12, 15 mm.
- `parts/` — single-part STEP files.
- Top-level STL/STEP — JLC3DP runner sets (≤10 parts per file, 3 mm runner, 1.6 mm stubs).
  Ordered 2026-12-08 in Imagine Black (SLA).
- `scripts/build_jlc_runners.py` — FreeCAD script that built the runner sets (paths point to the old Downloads location).
