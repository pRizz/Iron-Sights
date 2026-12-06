# FORK-076 — Silent audit runs

**Status:** Implemented on 2026-11-11 at the owner's request, after background
ADS audits played the game's sound while they were working.

Before this change, the hand gallery (FORK-022) already ran its game processes
on SDL's `dummy` audio driver, but the PowerShell audits did not: each launched
an isolated game copy that played music and effects through the real sound
device. All twelve `scripts/port/audit_*.ps1` launchers now add
`SDL_AUDIODRIVER='dummy'` to the environment table they already set before
`Start-Process` and restore afterwards. `audio_pc.c` opens that driver first
and it plays nothing. Each audit's game copy is silent. The caller's shell and
the user's own game keep their audio settings.

`GE_AUDIO_CAPTURE` records the mixed output before it reaches the device, so
`audit_hit_sound.ps1` still measures real audio.

**Sources:** the `$auditEnv` / `$testEnv` table in each of
`scripts/port/audit_{ads,fonts,hit_sound,hitmap,hud,mission_cheats,mission_hints,noclip,projectile_arc,sights,state_effects,states}.ps1`.

**Checks:**
- A KF7 `audit_ads.ps1 -Item 8 -Stage runway` run logged its device opening on
  driver `dummy` and verified its capture.
- `audit_hit_sound.ps1` with its default distances logged the `dummy` device
  and recorded a nonzero capture, and its level checks passed.
- A run limited to `-Metres '5,20'` failed the 10% check. It omits the 1 m
  point-blank reference the check compares against.
