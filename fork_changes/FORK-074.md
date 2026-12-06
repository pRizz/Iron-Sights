# FORK-074 — Fog: turn the levels' distance fog off

**Status:** Implemented on 2026-11-10 at the owner's request, built for
Windows (isolated `build_win/hd-prototype` build) and play-tested by the
owner; committed and pushed to `main` on 2026-11-11. Linux, Steam Deck and
browser builds not run locally.

Inherited behaviour: `fogLoadCurrentEnvironment` (`bgfog.c`) loads a fogged
level's environment: the z range, the fog colour ramp, the sky fog, the
character / prop distance fade (`g_NearFogValuesP`) and the fog radius guards
see within (`g_ScaledFarFogIntensity`, `chraction.c`). Its `GE_NOFOG`
diagnostic already loaded a fogged level as fogless.

**Gameplay > Iron Sights > System > Fog** (`[display] fog`, default 1) turns
it off: with Fog off the load takes that fogless path (no fog colour, sky fog
or distance fade). The z range and `g_ScaledFarFogIntensity` are derived
before it, so how far you can see and how far guards see you stay the same;
on Dam the fog only starts at 99.5% of the far distance, so the view barely
lengthens (Noclip View Distance, FORK-072, is what does). Changing the setting
reloads the level's environment on the next `MoveBond` tick through the shared
`portFogReapply` (renamed from FORK-072's `portFogNoclipReapply`), whose
check in `portNoclipTick` now also compares the Fog setting with the state the
level was loaded with. Levels without fog are unaffected. Fog is visual only,
so demo playback follows the setting.

**Hooks:** `fogLoadCurrentEnvironment` records the state with `portFogApply`
and adds `|| !port_fog_on` to the `GE_NOFOG` test (inside
`#ifndef TARGET_N64`). The option registers in `joy_port.c`'s dispatch,
`port_options.c` (beside Glass Reflections, display category), the folder's
System rows (`front.c`) and the watch's (`port_watchpages.c`), with help in
`port_option_help.c` (which also names fog in the System page description),
`tools/midas_ini_help.txt`, the default midas.ini writer (`video.c`) and
README.md.

**Input:** an ordinary option row; every supported input already toggles it.

**Sources:** [header](../port/include/port_fog.h), [setting](../port/src/port_fog.c)
and the [ROM-free test](../scripts/port/test_fog.c) (included by
`test_noclip.c`).

**Checks:** see FORK-073; they were run together.
