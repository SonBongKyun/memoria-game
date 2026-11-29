# S403 — Round 10 pictures, the cart's camera, the scarred man (Opus, 2026-11-29)

Branch `claude/s366-upgrade`, on top of `793688b5`. Team task **T-28** on `TEAM-BOARD.md`, plus the Round 9 lanes.

## Integrated
- **Gemini T-26** (`450a5e40`, `5191bd5c` → `b853fe04`, `0401f922`):
  - the Chapter 18 review: PASS, 0 critical, 0 major;
  - the porting brief for 40-43화.
- **Gemini T-29, pass 1** (`f5dd08ae` → `d4906328`): the art review for G1-G7, all SAFE.
  - G8-G13 wait on Gemini's image quota.
  - The review of Grok's K-set and T-set is still to come.
- **Grok T-27** (`8967ab12` → `8ea88184`), and its saved assets, which the lane left uncommitted and are copied here:
  - the cart darker: wood `(0.11, 0.078, 0.046)`, a dark bay horse, a dull hood (`M_CartWood`, `M_CartHorse`, `M_CartHood`);
  - a horse of tubes rather than crates;
  - the three seats spread so all three read;
  - the `scarred_man` field look (`M_ScarredMan`).
  - Test `Memoria.S402.CartLooks`.
- **Grok T-30:** the K-set pictures and the T-set textures, from `art-inbox/`.

## What changed
- **Pictures:**
  - Thirteen scenes that played on black now open over a picture drawn for them (`MemoriaManuscript::ScenePicture`). It is set on the scene's first row; the rows after it keep what they had. The files are in `assets/cg/generated/r10/`, imported as `T_cg_*`.

    | Scene | Picture | From |
    |---|---|---|
    | `ms_ridge_night` | `cg_ch14_roofless_night` | Gemini G1 |
    | `ms_ridge_third` | `cg_ch14_tobias_dawn` | Gemini G2 |
    | `ms_wells_pasture` | `cg_ch15_dry_wells_pasture` | Grok K1 |
    | `ms_wells_dry` | `cg_ch15_two_books` | Gemini G3 |
    | `ms_arcane_booth` | `cg_ch16_third_booth` | Gemini G4 |
    | `ms_leave_relay` | `cg_ch17_candle_room` | Gemini G5 |
    | `ms_leave_hanna` | `cg_ch17_hanna_board` | Gemini G6 |
    | `ms_leave_lullaby` | `cg_ch17_lullaby` | Gemini G7 |
    | `ms_leave_gate` | `cg_ch17_south_gate` | Grok K2 |
    | `ms_east_rest` | `cg_ch18_fourth_mile_bend` | Grok K3 |
    | `ms_east_post` | `cg_ch18_unlit_post` | Grok K4 |
    | `ms_storm_wind` | `cg_ch19_purple_storm` | Grok K5 |
    | `ms_storm_trees` | `cg_ch19_thin_trees` | Grok K6 |
  - **Opus checked the K-set itself** against `ART-PROMPTS-R10`'s canon list, since Gemini's verdict is still to come:
    - no glowing books, no lit lamps by day (the post's lamp hangs dark), no drawn swords, no blond Elia, no staff;
    - G4's sword is a black scabbard, not a blade.
    - Style: Grok's K-set is more painterly-realistic than Gemini's anime figures. As backgrounds for places it holds.
  - `MemoriaVisual.ArtworkCoverage` counts 95 sources.
- **The cart's camera** (Gemini T-26 Minor-A):
  - while riding, Arrel's pawn keeps its world rotation, so the field camera hanging off it stays facing north while the cart turns;
  - on getting down, the pawn is set upright again.
- **The yard:** the man in the grey coat stands as `scarred_man` (T-27), not a plain `traveler`.
- **Tests:** the chapter tests that asserted black (S385, S389, S393, S396, S398, S401) now also allow a scene's Round 10 picture on its first row, and nothing else.

## Not yet
- **G8-G13** (the cart at the second mile, the yard with the scar, Kairos at the panel, the hands over the book, Nera, Veil): Gemini makes them after its quota resets, then they go in the same way.
- **The textures (T-set):** they are in `art-inbox/textures/`, but are not on the ground yet. The chapter ground's `Soil` and `Paved` slots need an import pass.
- **3D assets from Fab:** waiting on an Epic sign-in. The free Quixel Megascans picks are:
  - trees: European Black Alder, Megaplants Silver Birch, European Hornbeam;
  - boulders: Forest Boulder, Mossy Forest Boulder;
  - the cart: Historic Medieval Farm Cart Wood Worn;
  - Arcane: Historic Medieval Castle Arch Stone Old 03, Modular Gate Pillars.
- **Minor-B** (the cart's length against the yard's rail) is left for the Fab cart, which is shorter.

## Tests
- Results: see the commit message.
