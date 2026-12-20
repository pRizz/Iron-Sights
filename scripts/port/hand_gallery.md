# Hand, arm and weapon review gallery

The gallery is a tool for looking at a change to the first-person hands, arms,
wardrobe or weapon icons: it renders the same 146 pictures before and after
the change, on the machine in use, and shows the ones that differ. It gates
nothing and none of its pictures are in Git (owner decision, 2026-12-20; see
"What it replaced").

The 108-view matrix covers PP7, AK47/KF7 and Klobb, regular, fully settled ADS
and regular with Hip-Fire Arms (FORK-075) on, six wardrobes (blue, boiler,
jungle, snow, tuxedo, Connery), and original versus fork models. The hip-arms
stock cells, and the PP7 (which has native hands), show what their regular cells
do: only the KF7 and Klobb fork cells gain arms. The original 72 regular/ADS
cases run first in their old order, then the 36 hip-arms cases. Keep that
order: the shiny guns' level reflection (FORK-058) drifts by a few colour steps
with game time, so a reordered timeline once split a PP7 case's two samples
across a change and failed the repeat check. The same drift is why a few
hip-arms stock cells differ from their regular cells by up to 6 steps on the
gun metal. All 38 native generated icons are included: weapons (with the watch
laser), the tank's strip image, the unarmed card's rifle butt and, grouped
separately, the six wardrobe-specific chopping arms. These images are
references, not automatic judgments of anatomy.

**Stock is a model control, not an upstream executable capture.** It disables
our added rifle hands and native arm replacement, using original weapon models
under the same fork camera and ADS pose. Upstream has no equivalent ADS mode.
For wardrobes not represented on a stock weapon, identical stock cells are
expected. The fork's ordinary settings and gameplay remain unchanged.

## When to run it

Run `review` for a change to the code that draws hands, arms, wardrobe or
weapon icons, or any change meant to alter those pictures:

- `port/src/port_arm_mesh.c`, `port_native_arms.c`, `port_native_arm_memo.inl`,
  `port_native_skin.inl`, `port_grip_mesh.c`, `port_grip_memo.c`,
  `port_wardrobe.c`, `ads_hands.c`, `ads_arm_light.inl`, `port_knife_ads.c`,
  `port_graphics.c`, `port_shiny.c`
- `src/game/gunfire.c`, `model.c` and `bondview2.c`, where they place or draw
  the first-person gun
- the weapon icon files, `port/src/port_weapon_images.c` and
  `port_hud_weapons.c`
- the fixture itself, `joyPortHandGallery` in `port/src/joy_port.c`

A new file that draws hands, arms or wardrobe joins this list. Other rendering
changes (`port/fast3d/`, shaders, text, the HUD, HDR) need no gallery: it shows
three guns on a plain scene with the HUD off and cannot see them. On
2026-12-20 ten changed renderer files altered none of its pictures.

## Before and after

Requirements: Python 3.10+, Git, CMake, your own ROM (`GE_ROM` names it, else
`baserom.u.z64` in the repository root) and a configured video build:
`build_win` on Windows (built in the `goldeneye` container), `build/mac/video`
on a Mac, `build_pc_video` on Linux. No Python packages are needed.

```sh
python scripts/port/hand_gallery.py review              # the last commit against the working tree
python scripts/port/hand_gallery.py review --ref main   # another commit against the working tree
```

`review` rebuilds the checkout's video build, builds `--ref` (default `HEAD`)
in a tree of its own, renders a gallery from each and compares them:

- The before build is the benchmark suite's `stock.py --ref` on Windows
  (`build_win/bench-gallery-before`, 32-bit or 64-bit as the game is). On a
  Mac or Linux the commit is exported to `build/hand-gallery/before-build` and
  configured with the generator, build type and `GE_` options of the
  checkout's own tree.
- It prints `Changed cells: N of 146` and each changed file, and writes
  `build/hand-gallery/after/changes.html`: every changed cell, before beside
  after. `build/hand-gallery/before/index.html` and `after/index.html` are the
  whole galleries, with filters, a larger image inspector, stock/fork keyboard
  switching and a pixel inspection toggle.
- `--expect-none` exits 1 when any cell changed, for a change that must not
  alter a picture.
- `--executable EXE` captures an already built game as the after side and
  rebuilds nothing. Use it when the main game is running: build current
  sources into a separate CMake binary directory first. The default build
  refuses, on Windows, to rebuild a player executable that is running.

On the Mac this was written on, `review` against the last commit took 37
seconds, most of it the two 13-second renders.

Look at every changed cell. One the change was not meant to alter is a
regression. Put the number of changed cells, and which, in the change's
`FORK_CHANGES.md` entry.

A review across a commit that changes the matrix itself (a new case, a new
icon) fails, because the two galleries no longer cover the same cells; look
at the after gallery alone for that change.

## The other commands

```sh
python scripts/port/hand_gallery.py generate [--executable EXE] [--out DIR]
python scripts/port/hand_gallery.py compare BEFORE AFTER [--expect-none]
python scripts/port/hand_gallery.py install-hook
```

`generate` renders one gallery (default `build/hand-gallery/current`) and
replaces only an earlier gallery or an empty folder. `compare` compares two
gallery folders and writes `AFTER/changes.html`. It refuses two galleries
from different renderers: a Mac's pictures and an NVIDIA laptop's differ in
every cell (measured 2026-12-20: 0.3 to 0.7 % of a view's pixels, nearly all
by 1 or 2 steps of 255; up to 7.7 % of an icon's), so a count across machines
would say nothing about the change. `install-hook` points this clone at the
repository's `.githooks` and records the Python interpreter the hooks use (the
setting is still named `midas.galleryPython`). It refuses to replace another
hooks directory or an existing custom pre-commit hook. The hooks no longer
call this tool. `pre-commit`, the command the gate's hook ended with, is
kept and checks nothing: a clone's worktrees share one checkout's hook file
(`core.hooksPath`), so a hook from before the retirement can still run
against this tool, and it must pass.

## How a gallery is captured

Every view has a fixed camera, neutral background, seed, FOV, wardrobe, gun,
lighting and settled pose. Mission-start hints are disabled in this isolated
fixture, alongside the other HUD overlays. Watch clock hands are frozen for
review only. Two successive samples must have identical pixels; the entire
matrix is then captured by a second game process and compared again. Native
icon generation performs its existing repeated-sample check. The tool writes
a gallery only after these checks pass. It does not silently accept unstable
renders.

The icon run and both render passes are separate game processes running side
by side, each in its own folder with its own copy of the executable and DLLs,
its own settings and icon cache; campaign saves, profiles and normal settings
are left alone. The passes run unpaced (`GE_NOSLEEP`, `maxfps=0`);
`GE_FIXEDTICK` counts every frame as exactly one field without waiting on the
clock, so a capture's game time follows the frames drawn and each case's
settle time passes as fast as the GPU renders it. All three processes are
silent: they run with SDL's dummy audio driver (`SDL_AUDIODRIVER=dummy`),
which never opens the sound device, and with music and effects at 0 in the
fixture's settings.

The window stays off the screen on Windows (the process's start-up flags)
and on a Mac (`GE_WINDOW_HIDDEN=1`, with `SDL_MAC_BACKGROUND_APP=1` so no Dock
icon shows). On Linux it is shown, as before; a hidden window there has not
been tried.

`manifest.json` records the recipe, ROM hash, GPU/GL identity and file/pixel
hashes. No timestamps or machine-specific absolute paths appear in a gallery.
PNG encoding is canonical. Capture logs and raw captures are written under
`build/hand-gallery/work-*` and deleted when a gallery is finished; a failed
run keeps its folder, without its copy of the executable, for the logs.

`scripts/port/lp64_equiv_pictures.py` borrows this capture mode for the
32-bit against 64-bit picture comparison; it reads the fixture's settings and
variables from the tool and never calls `generate`.

## What it replaced

Until 2026-12-20 the 146 pictures were committed under `review/hand-gallery`
and gated commits: the pre-commit hook and CI compared a fingerprint of every
rendering input with the gallery's manifest, in a strict tier (hand and arm
code and all of `port/fast3d/`) that had to be regenerated before reaching
`main` and a deferred tier a clone could leave pending
(`midas.galleryDefer`). A machine that could not reproduce the committed
pictures, such as a Mac, kept its strict-tier work on a branch until the
Windows laptop regenerated the gallery.

The owner retired that on 2026-12-20. Of the 290 commits on `main` that
refreshed the gallery, 13 changed a picture, all deliberate hand, arm, icon
or gun-metal work, the last on 2026-12-04; nothing in the inventory, the
guides or the commit messages records an unintended change it caught. The
tool's manifest is schema 3, without the fingerprints; a schema 2 gallery is
refused and must be generated again.

## Version-control scope

Nothing the tool renders goes into Git: galleries, raw BMPs, caches and
copied executables all stay under the ignored `build/hand-gallery`. Delete
that folder before pushing, with a task's other temporary files. When
changing hands or arms, also follow [the arm contracts](arm_rendering.md) and
update `FORK_CHANGES.md`.
