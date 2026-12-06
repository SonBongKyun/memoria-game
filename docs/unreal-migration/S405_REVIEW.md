# S405 — Gemini's G8-G13 in Chapters 18-19 (Opus, 2026-12-06)

Branch `claude/s366-upgrade`, on top of `84bd70fe`. Team task **T-28** on `TEAM-BOARD.md` (the pictures half of the art round), using Gemini's T-29 final pass (`961f54cf` on `gemini/memoria-review`: G1-G13 all SAFE, G13 as `v2`).

## The pictures
Files are in `assets/cg/generated/r10/`, imported as `/Game/Memoria/Presentation/Dialogue/T_cg_*`. With these six, `ArtworkCoverage` counts 101 sources.

| Picture | Scene | 화 | Where in the scene |
|---|---|---|---|
| `cg_ch18_cart_second_mile` (G8) | `ms_east_cart` | 33 | opens it |
| `cg_ch18_kairos_panel` (G10) | `ms_east_panel` | 34 | opens it |
| `cg_ch18_yard_scar` (G9) | `ms_east_yard` | 35 | from "The man looked up:" until "Arrel drew his thumb out" |
| `cg_ch19_nera_seals` (G12) | `ms_storm_nera` | 36 | opens it |
| `cg_ch19_hands_over_book` (G11) | `ms_storm_burn` | 37 | from "The two hands locked." until "The grass by the road began" |
| `cg_ch19_veil_rubbing` (G13 `v2`) | `ms_storm_rubbing` | 39 | opens it |

- **Pictures inside a scene.**
  - The yard and the storm pictures show a moment the scene reaches late: the scarred man's look at Arrel's hand, and the two hands locking over the book.
  - Opening on them would show the moment before the text gets there. So each comes in on its own row and goes back to black when that moment passes.
  - `MemoriaManuscript`'s picture table now holds, for each scene, the picture and optionally the first words of the row it comes in on and of the row it leaves on.
  - The other seventeen still open their scene, as at S403.
- **G9: the scar was on the wrong side.**
  - Gemini judged G9 SAFE, but the man's scar runs from his *right* eyebrow. 35화 says "왼쪽 눈썹에서".
  - Mirroring the whole picture would put Arrel's hand on the wrong side, since he must cross his right arm to the hilt.
  - So only the man's head is mirrored, about 124 × 132 px, with a soft oval edge.
  - At full size the seam can't be seen, and the scar now runs from his left eyebrow.
  - The inbox file (`art-inbox/cg/cg_ch18_yard_scar_v1.png`) is unchanged.
- **Checked by eye against the text, besides Gemini's review:**
  - **G8:** the driver's hood stays up, as the text has it ("후드가 어깨까지 내려와 등을 덮었다").
  - **G10:** the panel's marks are pale, not purple.
  - **G11:** the book does not glow, and Arrel's sword stays sheathed.
  - **G12:** one lamp; green wax; a second seal on the tray.
  - **G13 v2:** his eyes are closed and his right hand is empty, with the scar by his left eye. The drawer's false floor is lifted, and the form has one empty seal box.

## Tests
- `MemoriaVisual.ArtworkCoverage`:
  - 101 sources;
  - every scene picture comes in exactly once in its built scene and resolves to an imported texture.
- The chapter tests (S385, S389, S393, S396, S398, S401) already allowed a scene's Round 10 picture on its first row. They now allow it on the row it comes in on.
- Focused (S405Focus2): 9/9, the S398 visual with its one known console-variable warning. Captures in `Saved/Validation/S405Focus2/Captures`: `S398CantSay`, `S398SilenceUnderBreath`, `S398LooksUp` (the yard picture), `S398NotRemember` (black again), `S401Identification`, `S401HandsLocked`, `S401YourFace` (black again), `S401Locked`.
- Wide regression (S405Wide1): 108/108 (106 + 2 known warnings).

## Not yet
- The T-set ground textures (Grok T-30: T2-T5 SAFE, T1 and T6 RISKY) are the next part of T-28.
- Round 10b, Arrel's portrait redraws: nothing is in `art-inbox/portraits/` yet.
