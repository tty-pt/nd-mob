## [1.1.1] - 2026-12-02

### Changed
- Updated README with full 9/9 platform install matrix and published updated software docs.

## [1.1.0] - 2026-12-02

### Added
- **Cross-Platform 9/9 Packaging (`Makefile`, `.github/workflows/ci.yml`)**:
  - Added Windows MinGW64 link flags (`-lstele`, `-Wl,--export-all-symbols`) and enabled Arch Linux (`pacman`), Windows (`winget` + Scoop), Android (`android-lib`), and iOS (`ios-lib` + SwiftPM XCFramework) packaging alongside `deb`, `apk`, `rpm`, `brew`, and `openbsd`.
- **Skyrim-Grade Procedural Anatomy, 2-Bone Slope IK & Garments (`include/nd/mob_anatomy.h`, `include/nd/mob_ik.h`, `include/nd/mob_dna.h`, `include/nd/mob_head3d.h`, `include/nd/mob_mesh3d.h`, `include/nd/mob_anim.h`)**:
  - Added anatomical muscle and limb cross-section profiles (`mob_anatomy.h`) and 2-bone analytical terrain-slope inverse kinematics (`mob_ik.h`) (`1e2a544`).
  - Sculpted Nordic facial planes, orbital sockets, supraorbital brows, hooded eyelids, tucked ears, and open-faced headgear with concentric face cage (`ebc3d75`, `1e2a544`, `fadf776`, `e41e50f`).
  - Added fitted arming doublet / dark gambeson underlayers, non-subdivided hard-surface forged plate armor (`plate_sd`) with 6 smooth breastplate spline rings, domed 3-lame pauldrons, flush couters, leather baldrick straps + clasp, open V-neck tunic/plastron, hip-flared robes + capelet, flush belts, parted non-wrapping hair locks + layered lower beard locks, and clip-free contrapposto / tucked-shield / outward longsword 3/4 held prop stances (`1e2a544`, `fadf776`, `e41e50f`, `33302b5`).
- **2048×2048 Procedural PBR Atlas & Parallel Single-Tile Baking (`include/nd/mob_atlas.h`)**:
  - Upgraded the procedural 4×4 PBR atlas to 2048×2048 (`512 px` tiles with `8 px` padding) baking albedo + alpha and tangent-space normal/roughness/AO maps, with directional micro-streak combed pelts, darkened forged iron/trim-armor PBR, and clean face/eye/cloth tiles (`ebc3d75`, `1e2a544`, `fadf776`, `e41e50f`).
  - Exposed single-tile baking and bit-exact per-tile mipchain generation (`mob_atlas_generate_tile()`, `mob_atlas_generate_tile_strided()`, `mob_atlas_generate_tile_mips()`, `MOB_ATLAS_TILE_MIP_LEVELS = 10`) for parallel async atlas population (`f5ac1af`).
- **Quadrupeds, Carnivores & Avian Flight Refinements (`include/nd/mob_mesh3d.h`, `include/nd/mob_anim.h`, `include/nd/mob_atlas.h`)**:
  - Added dedicated carnivore skeleton and mesh builders (`Wolf`, `Fox`, `Bear`, `Cat`, `Panther`) with anatomical limbs, boxy muzzles, rounded bear rump/warm muzzle, cursorial wolf legs with pale lower legs and straight drooping brush tail (`e41e50f`, `33302b5`, `941c822`).
  - Rebuilt ungulate proportions (`Horse` trimmed brisket/angulated forelegs; `Cow` Holstein spot patterns, warm pink-taupe muzzle pad, dairy udder, and sturdier cannons) (`e41e50f`, `33302b5`).
  - Smoothed avian flight wing dihedral, tucked flight legs aerodynamically, and added species-authentic arched/hooked beaks (`33302b5`).

### Fixed
- **45 wu/m Species Calibration & Wolf Leg Anatomy (`include/nd/mob_dna.h`, `include/nd/mob_mesh3d.h`)**:
  - Calibrated 45 wu/m species scales, added panther DNA, and removed the legacy wolf leg hack (`941c822`).

### Changed
- **Portable `libstele/mk` Build Modernization (`Makefile`, `Doxyfile`, `.github/workflows/ci.yml`)**:
  - Migrated to `include ttypt/include.mk` via Make search paths, dropped legacy `../mk` fallback, adopted `CFLAGS-LIB`/`CFLAGS-BIN`, and aligned `Doxyfile` and CI dependencies with `libstele` (`9df02c1`, `8b5ed2e`, `b1bb529`, `442602b`, `5eca654`).
- Refactored `stllog` logging comments, removed `add-prefix` paths, and cleaned dependencies (`11f68ba`).

## [1.0.3]

- **Declarative DSV Table (`data/mobs.dsv`)**:
  - Exported 14 monster and NPC definitions into declarative `data/mobs.dsv` table.
  - Refactored `src/libnd-mob.c` to load spawn templates dynamically via `nd_table_load()`.
- **Documentation**:
  - Standardized README with man-src, art, and modder guide.

## [1.0.2]

- **The sibling `-I` lines are gone.** `CFLAGS += -I$(shell cd .. && pwd)/…`
  pointed at the axil-nd/nd sibling checkouts and only existed for a dev
  build: in CI those directories do not exist and every header comes from the
  installed packages named in `.github/workflows/ci.yml`. The build now
  resolves `<nd/…>` the way a packager sees it.
- **macOS: link with `-undefined dynamic_lookup`.** macOS `ld` rejects
  undefined symbols in a shared library, but `WARN` needs `stllog` — an
  engine-provided function pointer resolved at `dlopen` time (Linux allows
  this by default). `-undefined dynamic_lookup` is the Darwin equivalent, set
  as `LDFLAGS-libnd-mob-Darwin` so no other platform is affected.

## [1.0.0]

- **nd-mob is now an installable library rather than a build artifact of
  the engine.** It builds and installs exactly one file,
  `lib/libnd-mob.so`, following the same layout as `axil-tty` and
  `axil-auth`, and the same layout `nd-core` was converted to first.
  Previously `make` produced a `mob.so` named by the engine's `mods.load`
  and installed nothing. There is no `lib/nd-mob.so` symlink: `mods.load`
  names this module `libnd-mob`, the installed filename, and
  `module_load_path()` only appends `.so`. It installs no header because it
  exports no API — the one symbol it defines (`on_spawn`) is discovered by
  the engine, not called by another module.

- **The link line is libxylem alone.** `LDLIBS := -lxylem`; the engine is not
  linked. `NEEDED` is `libxylem.so` and `libc.so.6`.

- **There was no `mod_open` with a distinct body** — `xy_install` is the old
  `mod_install` verbatim. No tables are opened here; the module reads
  nd-fight's skeletons, nd-plant's tiles and nd-race's races.

- **Dropped the `nd-mod.mk` dependency.** `nd-mod.mk` has now been deleted.
