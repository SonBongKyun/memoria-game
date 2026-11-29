# S404 — Fab's scanned pieces in Chapters 16-19 (Opus, 2026-11-29)

Branch `claude/s366-upgrade`, on top of `40864a50`. Team task **T-28** on `TEAM-BOARD.md` (the 3D side of the art round).

## The licence, first
- The pieces are free Quixel Megascans assets from Fab, under Fab's Standard Licence (the user's Epic account accepted Fab's EULA on 2026-11-29).
- The licence lets the game use them. It does not let anyone pass them on as they are, and **`memoria-game` is a public repository**.
- So nothing of them is committed:
  - `Unreal/ArtSource/Fab/` (the FBX and maps as Fab gives them) is gitignored;
  - `Unreal/Memoria/Content/Fab/` (the imports) is gitignored.
- What is committed is the code that imports them and the code that places them.
- Without the pieces, every chapter keeps its primitives, exactly as at S403. On a machine without them, the build and every test behave as before.
- If the repository is made private later, the imports could be committed instead.

## The pieces
All are free, FBX from fab.com's Download button. Sizes are as imported (cm).

| Name under `/Game/Fab` | Fab listing | Quality | Size |
|---|---|---|---|
| `ForestBoulder` | Forest Boulder | Medium (2K) | 124 × 91 × 88 |
| `MossyBoulder` | Mossy Forest Boulder | Medium (2K) | 199 × 198 × 130 |
| `FarmCart` | Historic Medieval Farm Cart Wood Worn | High (4K, imported at 2K) | 123 × 220 × 89 |
| `CastleArch` | Historic Medieval Castle Arch Stone Old 03 | Medium (2K) | 328 × 84 × 318 |
| `GatePillar` | Modular Gate Pillars | Medium (2K) | 63 × 61 × 200 |

**To get them on another machine:**
1. Download each piece from fab.com as FBX (the quality above) and unzip it into `Unreal/ArtSource/Fab/<folder>/`. The folders are `forest_boulder`, `mossy_boulder`, `farm_cart`, `castle_arch` and `gate_pillars`.
2. Run `UnrealEditor-Cmd.exe <uproject> -run=MemoriaFabProps -unattended -nop4 -NullRHI -stdout`.

## What changed
- **`UMemoriaFabPropsCommandlet`** (`-run=MemoriaFabProps`, in MemoriaTests):
  - Each piece becomes one static mesh, with its parts combined and its slots all set to one material.
  - The material is lit: the scanned colour times a `Tint` parameter, plus the scan's normal, roughness and occlusion.
  - Textures are capped at 2K.
  - It is additive; `-Force` re-imports.
- **`AMemoriaChapterPresentation::Fab` / `FabPiece`:**
  - `Fab` gives the piece's material, tinted to sit in the chapter's light, or null when the piece is missing.
  - `FabPiece` stands the piece on the ground (the bottom centre of its bounds, since the scans' pivots are off their footprints) and returns false when it is missing, so the caller keeps its primitive.
- **Chapter 19, the storm road:**
  - the big boulders: the mossy scan for about half, the granite scan for the rest (were spheres);
  - the small stones: a small granite scan (were the rubble cluster).
- **Chapter 18, the east road's yard:** the three carts are the scanned farm cart (were boxes and a cylinder). The one by the shed keeps its half-drawn tarpaulin, laid over the bed.
- **Chapters 16-17, Arcane's south gate:** the scanned limestone arch at 1.3×, with a gate pillar either side outside it (were two box piers and a lintel).

## The dead tree (second pass)
- **The leafy trees can't come in:**
  - Every leafy Megascans or Megaplants tree on Fab comes only in the Unreal Engine format.
  - The European Black Alder pack is in the user's library, but it supports UE up to 5.6. The launcher would not offer this 5.8 project, even with "show all projects", and only UE 5.8 is installed.
  - Fab's only Megascans tree with an FBX download is **Dead Tree**. It is bleached, 6.2 m tall, and the Medium FBX is 14.9 MB. It imports as `DeadTree` (215 × 277 × 621).
- **Where it is used:**
  - **From Chapter 14 on**, the environment kit's `DeadTree` prop is the scan, as tall as the kit's would stand, tinted like the kit's material and a little darker. It stands in the ridge's stumps and the far trees. Chapters 1-13 keep the kit's tree.
  - **Chapter 19's thin trees** are the scan at the old height. Three small leaf clusters stay high on each one, since the text gives them "a few leaves on the upper branches" (38화).
- **Captures** (`Saved/Validation/S404Look2`):
  - `S401Trees` and `S401Shell`: the branched trees by the road.
  - `S385Stumps`: the dead trees past the north rim.

## Not yet
- **Leafy trees.** For the alder pack, UE 5.6 would have to be installed (tens of GB), the pack added to a 5.6 project, and its content copied over. The user chose the dead tree instead. Chapter 18's trees in leaf and its far trees keep their primitives.
- **The arch's occlusion.** The scans' material does not open round Arrel the way `M_FocusSurface` does. In the captures (`S396HannaLeaving`, `S396Complete`) Arrel stays in sight under and past the arch, so this is left as it is.
- **The storm road's mounds** are still the pale squashed spheres they were at S403. They were not part of this change.

## Seen in the game
Captures are in `Saved/Validation/S404Look1`:
- `S401Shell`: the granite boulders by the stopped shell, where the spheres were.
- `S398Yard`: the scanned carts by the rail, one with its tarpaulin.
- `S396Complete`: the arch and its two pillars at the south gate, Arrel walking through.
- **Minor-B** (Grok's `AMemoriaCart` against the yard rail) is untouched. The Fab cart is a hand cart with no seats, so it does not replace the cart the party rides.

## Tests
- Results: see the commit message.
