# Reload Feel Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** A short pulse through the pad, and a tick in a DualSense's fire
trigger, when the game plays its reload/draw click.

**Architecture:** A one-line hook beside the game's `GUN_RIFLECOCK_SFX`
notes a click for the current player in the FORK-127 notes
(`port_trigger_feel.c`). The next input poll takes it: the player's own pad
gets a rumble thud, and the slot the player fires from gets a short
Vibration trigger effect through FORK-127's send-on-change path.

**Tech Stack:** C, SDL 2 (rumble, `SDL_GameControllerSendEffect`), Apple's
GameController framework on Apple TV (through FORK-127's path).

**Spec:** `scripts/port/reload_feel_design.md`

## Global Constraints

- Setting key `reload_feel` in `[input]`, default 1, row "Reload Feel" on
  Iron Sights > Combat Feedback after Automatic Rattle, in both menus and
  `sResetIsFeedback`.
- The thud needs Rumble on and never cuts the game's own rumble; the tick
  needs Adaptive Triggers on (nothing written to a DualSense's triggers
  with it Off).
- Pulse length about 80 ms (tuned in Task 4).
- AGENTS.md: new code in fork files, hooks only in upstream files, inside
  `#ifndef TARGET_N64`; 64-bit gate; a new FORK entry and a What's New line.

## Review Focus

1. A pause, the watch or a cutscene starting during the reload: no tick
   (the tick needs `inPlay`, as every effect does). Test in Task 1:
   `test_tick_needs_play`.
2. Split screen: the click reaches only the clicking player's pad and fire
   slot. Test in Task 1: `test_click_taken_once_per_player`.
3. The game's own rumble running (a hit) when the click comes: no thud, so
   its rumble is not cut short. Checked in Task 4 by hand.
4. Adaptive Triggers Off or Reload Feel Off: no tick. Test in Task 1:
   `test_tick_off_when_feature_off`; Task 2 sets `tick` only with Reload
   Feel on.
5. A click while no pad takes it (keyboard): no stale pulse later in the
   mission beyond one; notes cleared at each stage load
   (`portTrigNotesReset`). Test in Task 1: `test_notes_reset_clears_clicks`.

---

### Task 1: The tick effect and the click notes

**Files:**
- Modify: `port/include/port_trigger_feel.h`, `port/src/port_trigger_feel.c`
- Create: `scripts/port/test_trigger_feel_reload.c` (included by
  `scripts/port/test_trigger_feel.c`, like the other parts)

**Interfaces:**
- Produces: `PortTrigFx portTrigTickFx(const PortTrigSettings *s)`;
  `PortTrigInput.tick` (int32_t, 1 while the tick plays);
  `void portTrigNoteClick(int32_t player)`;
  `int32_t portTrigTakeTriggerClick(int32_t player)`;
  `int32_t portTrigTakePadClick(int32_t player)` (each returns 1 once per
  click, then 0).

- [ ] **Step 1: Write the failing tests** in `test_trigger_feel_reload.c`:
  - `test_tick_fx_is_a_sharp_whole_pull_vibration`: Standard gives mode
    VIBRATION, start 0, end 9, strength 8, frequency 30.
  - `test_tick_off_when_feature_off`: level 0 gives OFF.
  - `test_tick_replaces_slack_then_returns`: pad slack (canFire 0, Off
    sent); `tick = 1` gives the tick effect with `send == 1`; `tick = 0`
    gives OFF with `send == 1`.
  - `test_tick_needs_play`: `inPlay = 0, tick = 1` gives OFF.
  - `test_click_taken_once_per_player`: after `portTrigNoteClick(1)`,
    `portTrigTakeTriggerClick(1) == 1` then `0`; `portTrigTakePadClick(1)
    == 1`; `portTrigTakeTriggerClick(0) == 0`.
  - `test_notes_reset_clears_clicks`: click, `portTrigNotesReset()`, both
    takes give 0.
- [ ] **Step 2:** `bash scripts/port/test_trigger_feel.sh`. Expected: fails
  to compile (functions missing).
- [ ] **Step 3: Implement.** `trigWantedFx` returns `portTrigTickFx(s)` when
  `in->tick` (after the play / DualSense / fire-axis check, before the
  rattle). Strength 8 scales with level as the others do. Clicks are two
  flags in `TrigPlayerNote`, cleared by `portTrigNotesReset`; out-of-range
  players are ignored.
- [ ] **Step 4:** run the harness. Expected: `PASS (64-bit)`.
- [ ] **Step 5: Commit** (`Changelog: none`).

### Task 2: The hook and the delivery

**Files:**
- Modify: `port/src/port_trigger_gun.c` / `.h` (`void portTrigGunClick(void)`,
  notes the click for `get_cur_playernum()`); `src/game/gunfire.c` (one
  line, `portTrigGunClick();` inside `#ifndef TARGET_N64`, immediately
  before the `GUN_RIFLECOCK_SFX` `sndPlaySfx` in `gunTickHandState`);
  `port/src/port_trigger_sdl.c` / `.h`; `port/src/input_pc.c`.

**Interfaces:**
- Consumes: Task 1's functions.
- Produces: `portTrigSdlFrame(slot, ctrl, threshold, rumbleFree)`;
  `g_PortReloadFeel` (int32_t, default 1) in `port_trigger_sdl.c`.

- [ ] **Step 1:** In `portTrigSdlFrame`: when `player >= 0`, take the
  trigger click for that player and start a tick (`tickUntil = SDL_GetTicks()
  + RELOAD_TICK_MS`, 80) only if `g_PortReloadFeel`; `in.tick = now <
  tickUntil`. Take the pad click for player `slot`; with `g_PortReloadFeel
  && rumbleFree && ctrl` send `SDL_GameControllerRumble(ctrl, 0x9000,
  0x3000, RELOAD_THUD_MS)` (80). Forget clears `tickUntil`.
- [ ] **Step 2:** In `input_pc.c`, record when the game's rumble burst ends
  (`portInputRumble`: now + 500 on start, 0 on stop) and pass `rumbleFree`
  = Rumble on, the pad has rumble, not raphnet, not player 1's
  keyboard-and-mouse case, and no game burst running.
- [ ] **Step 3:** Build `build/mac/video`, `build/mac/headless`,
  `build/tvos/video-device`. Expected: no new warnings. Run the harness.
- [ ] **Step 4: Commit** (`Changelog: none`; gunfire.c is a strict gallery
  input, already pending on this branch).

### Task 3: The setting, inventory and What's New

**Files:** `port/src/port_options.c` (TOGGLE `reload_feel` "Reload Feel"
after `trigger_rattle`), `src/game/front.c`, `port/src/port_watchpages.c`,
`port/src/port_settings_reset.c`, `port/src/port_option_help.c`
("Any pad: a short pulse as a gun is reloaded or drawn; a DualSense's
trigger ticks too."), `port/src/video.c` (`reload_feel=1`),
`tools/midas_ini_help.txt`, `scripts/port/lp64_equiv_profile.py` (ALL_ON
1), `port/src/port_trigger_sdl.c` (`portTrigSdlOptionGet/Set`), a new
`fork_changes/FORK-NNN.md` from `fork_inventory.py new "Reload Feel"`,
`WHATS_NEW.md`.

- [ ] **Step 1:** Add the row and its plumbing as FORK-127's Task 5 did.
- [ ] **Step 2:** Run `settings_placement.py`, `settings_reset.py`,
  `test_lp64_equiv_cases.py`, `test_lp64_equiv.py`, `test_ads.sh`,
  `fork_inventory.py`, `whats_new.py`. Expected: all pass.
- [ ] **Step 3:** Write the FORK entry (behaviour, why, setting, sources,
  validation) and `whats_new.py add "Added Reload Feel: the controller
  pulses as a gun is reloaded or drawn, and a DualSense's trigger ticks
  (Iron Sights > Combat Feedback) (FORK-NNN)"`.
- [ ] **Step 4: Commit.**

### Task 4: Tune on the owner's pad

- [ ] **Step 1:** On the Mac and the Apple TV, with the owner: reload and
  draw at Reload Speed's settings; the thud and tick land with the click;
  adjust strength, frequency and length as asked, updating Task 1's test.
- [ ] **Step 2:** Check a hit's rumble is not cut by a reload, and nothing
  with Reload Feel Off.
- [ ] **Step 3:** Record the results in the FORK entry; commit.
