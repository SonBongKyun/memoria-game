# S406 — Grok's ground textures in Chapters 14-19 (Opus, 2026-12-06)

Branch `claude/s366-upgrade`, on top of `8f9a60d6`. Team task **T-28** on `TEAM-BOARD.md` (the textures half of the art round).

## What changed
| Texture | From | Used as | Chapters |
|---|---|---|---|
| `T_PastureSoil` (`Unreal/ArtSource/ChapterGround/pasture_soil.png`) | Grok T-30 T2 `tex_dry_grass_soil_v1` (SAFE) | ground `Soil` | 14 ridge farmhouse, 15 dry wells, 18 east road, 19 storm road (were `T_BeltSoil`) |
| `T_ArcanePaved` (`arcane_paved.png`) | Grok T-30 T3 `tex_grey_cobbles_v1` (SAFE) | ground `Paved` | 16-17 Arcane (was `T_SeamPaved`) |

- **Darkened before import.** One ground `Tint` lights both the soil and the paving, and Grok's textures are far lighter than the painted ones they sit beside. The dry soil's mean was 0.24 linear luminance, against 0.045 for the Belt soil and 0.13 for the clearing road. So each was scaled in linear light to a set mean, keeping its hue:
  - the soil to 0.085 (×0.33): lighter than the Belt soil, still darker than the road, so the road stays readable;
  - the cobbles to 0.075 (×0.35), near the Seam paving's level.
- The script is a plain linear-light gain: `lin * target / mean(lum)`, then back to sRGB.
- `-run=MemoriaChapterGroundAssets` imports them like the other ground textures. It is additive, and `M_ChapterGround` is unchanged.

## Seen in the game
Captures are in `Saved/Validation/S406Look1`. Before is `S405Wide1`, same shot names.
- `S385Fields`, `S389Pasture`, `S398Yard`, `S401Shell`:
  - the ground is pale dry dirt with a fine grit, where it was dark patchy earth;
  - the trodden road still shows lighter.
- `S393GateStreet`, `S396Complete`:
  - Arcane's streets are grey cobbles with dark joints, where they were the Seam's warm brown paving;
  - this fits 25화's grey stone streets.

## Not used
- **T1 `tex_road_ruts` (RISKY):** the two ruts are ruler-straight and read as cut grooves when they repeat. The roads keep `T_ClearingPaved`.
- **T6 `tex_fieldstone_wall` (RISKY):** it has a cross seam at the tile centre.
- **T4 planks and T5 bark:** these aren't ground. They would go on the kit's timber and trees, which share the architecture atlas. Left for a later pass.

## Tests
- The six chapter visuals (S385, S389, S393, S396, S398, S401) pass (S406Look1).
- Wide regression (S406Wide1): 108/108 (106 + 2 known warnings).
