/**
 * port_option_help.c - one short line per setting row, shown in the help box
 * under the frontend folder's options sheets (front.c portSheetDrawHelp) while
 * the [display] setting_help option is on.
 *
 * Keyed by the row's midas.ini key. Rows with no key of their own use an "@"
 * name (front.c portSheetHelpKey). A pad's padN_ key reads as pad1_. A row with
 * no entry shows no box. Keep each line short: one fragment, plain verbs.
 */
#include <string.h>
#include <str.h>
#include <ultra64.h>
#ifdef GE_TVOS
#include "port_remote.h"
#endif

struct PortOptHelp { const char *key; const char *text; };

static const struct PortOptHelp sHelp[] = {
    /* GENERAL SETTINGS */
    { "dual_ads",           "Two guns: ADS turns the view, the red reticle stays centred. Off: the reticle moves." },
    { "knife_ads",          "Butt Centered keeps the stock grip. Tip Centered flips to throw." },
    { "hip_arms",           "Rifles, SMGs and launchers keep their ADS hands and arms at the hip too." },
    { "ads_spread",         "How far bullets stray in ADS, as a share of the original. None: dead on. Not shotguns." },
    { "weapon_kick",        "Shots kick the gun, not your aim. Ludicrous 3x, Cartoon 5.5x. Original: after firing." },
    { "ads_recoil",         "How much the gun kicks in ADS, as a share of its hip kick. Looks only. Not shotguns." },
    { "ads_aim_assist",     "Raising the sights turns to a nearby enemy. Stronger levels keep following." },
    { "show_aim_assist_cone", "Draws ADS Aim Assist's reach: a ring for its cone, green when it would take someone, a dot on them." },
    { "reload_speed",       "Reloads from 1/8 speed to 10x faster; Instant refills with no reload at all." },
    { "ammo_capacity",      "Carry 1/4, 1/2, 2x or 5x the ammo of every gun and explosive, or no limit. Not in demos." },
    { "ammo_pickups",       "Ammo boxes and guns you pick up give none, 1/4, 1/2, 2x or 5x the ammo. Not in demos." },
    { "knockback",          "How far a hit pushes you. High settings can push you off ledges. Not in demos." },
    { "damage_cooldown",    "How long a hit protects you from the next. With None, every hit counts. Not in demos." },
    { "indestructible_props", "Shots and blasts cannot break crates and barrels, or all clutter. A crate keeps what is in it. Mission objects still break." },
    { "number_format",      "How ammo counts group digits. System follows your region; over 7,000 reads 7k+." },
    { "fog",                "The level's distance fog. Off clears the haze; the view distance stays the same." },
    { "tone_mapping",       "Regrades the 3D view for richer colour and highlights; HUD stays stock. Toggle: F3." },
    { "vibrance",           "With Tone Mapping: extra colour for the duller shades. 0% keeps the stock saturation." },
    { "tone_brightness",    "With Tone Mapping: brighter or darker overall. 100% is the stock brightness." },
    { "tone_contrast",      "With Tone Mapping: darker darks and brighter brights. 100% adds none." },
    { "tone_intensity",     "With Tone Mapping: how strong the film-style highlight curve is. 0% is none." },
    { "tone_clarity",       "With Tone Mapping: extra contrast around edges and detail, so surfaces stand out." },
    { "tone_sharpen",       "With Tone Mapping: crisper textures and edges, adapting to avoid halos." },
    { "tone_glow",          "With Tone Mapping: a soft glow around lamps, sky and other bright areas." },
    { "graphics_look",      "With Tone Mapping: presets of the sliders below. Changing one makes it Custom. Insert cycles." },
    { "tone_saturation",    "With Tone Mapping: overall colour. 0% is black and white, 100% the stock colour." },
    { "tone_temperature",   "With Tone Mapping: cooler (blue, below 0) or warmer (amber, above 0) light." },
    { "tone_split",         "With Tone Mapping: tints shadows and highlights in the two Split Colours." },
    { "tone_split_colours", "The shadow and highlight colours of Split Tone." },
    { "tone_fade",          "With Tone Mapping: lifts the blacks to a soft, faded grey, like old film." },
    { "tone_vignette",      "With Tone Mapping: darkens the corners of the view." },
    { "tone_grain",         "With Tone Mapping: a subtle moving film grain." },
    { "tone_auto_exposure", "With Tone Mapping: darkens bright scenes (snow) like your eyes adjusting. Dark ones stay dark." },
    { "tone_adapt_speed",   "With Tone Mapping: how fast Auto Exposure adjusts. 100% is about half a second." },
#ifdef GE_TVOS
    /* TV-006: the television changes mode for it, which tvOS allows with Match Dynamic Range on. On one left in
     * SDR the picture is blown out and the game cannot tell, so the line says what to set (owner, 2026-12-20).
     * The box cut a 167-character line after its 141st on the owner's television: keep this one well under. */
    { "hdr_output",         "Brighter highlights on an HDR television. Picture blown out? Turn on Match Dynamic Range or pick an HDR Format on the Apple TV." },
#elif defined(__APPLE__)
    /* MAC-007: no system switch on a Mac; the headroom is the screen's, and grows as an ordinary one is dimmed */
    { "hdr_output",         "Brighter highlights on an XDR display, or a dimmed one. First turned on, it starts at the next launch. Toggle: F2." },
#else
    { "hdr_output",         "Brighter highlights on an HDR display (Windows HDR on). Best with Tone Mapping. Toggle: F2." },
#endif
    { "hdr_peak",           "HDR Output: your display's brightest highlight. Match its rated peak." },
    { "hdr_paper_white",    "HDR Output: brightness of white (HUD, stock image). Windows' SDR default is 200." },
    { "hdr_brightness",     "HDR Output: how much of the screen's HDR range the whole picture takes. 0% keeps white at the screen's white, for highlights only." },
    { "baked_lighting",     "Ray-traced shadowing and bounce light baked into each level as it loads. Toggle: F4." },
    { "baked_lighting_strength", "How strongly Baked Lighting changes the level's own lighting. 100% is the bake." },
    { "graphics_viewmodel", "Tone Mapping and Baked Lighting also reach your gun, hands and arms. Toggle: F7." },
    { "leaning",            "Lean Left (Z) and Lean Right (C) peek around corners, as the stock aim-mode lean does." },
    { "lean_tilt",          "Tilts the view as you lean: Subtle 6 degrees, Strong 12. The stock lean has none." },
    { "allow_noclip",       "Noclip (N) flies you through walls where you look: Space up, Ctrl down, Shift faster." },
    { "noclip_view",        "While flying, every room draws; Far and Maximum also push fog and far clip out." },
    { "sprint",             "Hold Walk / Sprint or click the left stick for 1.5x speed. Off: Walk goes half speed." },
    { "ludicrous_sprint",   "With Sprint on, sprinting goes 5x speed instead of 1.5x." },
    { "sprint_fov",         "The view widens while you sprint: Normal 8%, Wider 16%, Crazy Wide 30%." },
    { "sprint_indicator",   "Faint chevrons at the bottom of the screen while you sprint." },
    { "touch_controls_opacity", "Touch: how strongly the on-screen controls show while playing. A control you touch shows at 80% or more." },
    { "touch_hide_with_controller", "Touch: a controller press hides the on-screen controls. Tap the screen to bring them back." },
    { "touch_double_tap_fire", "Touch: tap the look area, then touch again and hold to fire. Drag to aim as you shoot." },
    { "look_updown",        "Upright: push up to look up. Reverse inverts it." },
    { "auto_aim",           "Gun aims at enemies for you." },
    { "aim_control",        "Hold: aim while held. Toggle: press to aim, again to stop." },
    { "look_ahead",         "View tilts to follow slopes and stairs." },
    { "aim_lock",           "Crosshair stays centred." },
    { "scope_steady",       "No sway or drift while zoomed in." },
    { "head_roll",          "Camera tilt and breathing sway." },

    /* PORT OPTIONS */
    { "unlock_all",         "Unlocks all missions and cheats, still saves progress." },
    { "fix_shootthrough",   "Fixes shots passing through some walls." },
    { "distance_fading",    "Distant props and characters fade out." },
    { "true_enemy_rockets", "Enemy Rockets cheat stops guards keeping their old guns." },
    { "unlimited_explosions", "Up to 100 explosions at once." },
    { "watch_static",       "Shows the watch screen's static." },
    { "fast_pause",         "Watch opens and closes at full speed." },
    { "mouse_auto_aim",     "Lets Auto-Aim work with the mouse." },
    { "high_lod",           "Always draws the most detailed models." },
    { "random_blood",       "Randomize the colour of blood splats when the Paintball Cheat is on" },
    { "setting_help",       "Shows this help box." },
    { "crash_reporting",    "Sends technical crash reports to Sentry. OFF stops uploads." },
#if defined(GE_TVOS) || defined(__EMSCRIPTEN__)
    { "font_style",         "Original or Enhanced (community redraw). Our own font is hidden while we fix it." },
#else   /* FORK-148: HD Font (Video) draws from the player's own files first */
    { "font_style",         "Original or Enhanced (community redraw). Font files used by Video > HD Font come first." },
#endif
    { "text_antialiasing",  "Smooths small Enhanced text so strokes keep even widths." },
    { "shiny_weapons",      "Richer reflections on the Golden Gun, Gold PP7, Silver PP7 and Magnum." },
    { "gun_glint",          "Moving highlights on the metal of ordinary guns, PP7 to sniper rifle." },
    { "glass_reflections",  "Windows and broken glass shards reflect the room around you." },
    { "texture_pack",       "HD: intermissionfb's pack from HD Textures, and any pack put in Data/TexturePacks." },
    { "close_hd_matches",   "Adds HD art for 17 textures whose colours only roughly match the pack." },
    { "show_debug_pos",     "Shows your room, x/y/z position, heading H and pitch P across the top." },
    { "skip_intro",         "Goes from the legal screen straight to the file select. A press ends the legal screen early." },
    /* FORK-095 */
#if defined(__APPLE__) && !defined(GE_TVOS) /* a Mac's copy may have to move to update itself */
    { "mode",               "Automatic installs at launch; a copy that cannot update where it is moves to Applications first. Notify only tells. Off checks when asked." },
#else
    { "mode",               "Automatic installs a newer build at launch. Notify only tells you. Off checks only when asked." },
#endif

    /* HUD */
    { "sight_on_screen",    "Shows the aiming sight." },
    { "always_crosshair",   "Small target at the gun's aim point." },
    { "always_crosshair_size", "Size of the always-on crosshair. 100% is the original size." },
    { "always_crosshair_weight", "How thick the crosshair's lines are, always-on or ADS. Fine is the original." },
    { "ads_crosshair",      "Keeps the always-on crosshair at the aim point in ADS, to check the sights." },
    { "projectile_arc",     "Shows where grenades, rockets, tank shells, knives and mines will fly, land and explode." },
    { "arc_crosshair",      "Puts the always-on crosshair where a grenade, rocket, knife or mine will land: smaller far off, dashed when out of sight." },
    { "reticle_weight",     "How thick the red reticle's lines are. This cursor is that reticle." },
    { "reticle_inner_ends", "How the red reticle's four lines end at the centre. This cursor is that reticle." },
    { "reticle_outer_ends", "How the red reticle's four lines end outside the circle. This cursor is that reticle." },
    { "reticle_shading",    "Original lights the reticle's and crosshair's lines from above, as the original cursor is drawn. Off is one flat colour." },
    { "crosshair_color",    "Colour of both crosshairs." },
    { "ammo_on_screen",     "Shows your ammo count." },
    { "mission_timer",      "Shows elapsed mission time." },
    { "mission_status_mark", "A green check at the top right once the mission can be finished; a red cross if an objective has failed. Solo only." },
    { "kill_markers",       "The hit that kills shows a red marker and holds it longer. Needs Hit Markers." },
    { "hit_sounds",         "Hits sound as they do up close, at any range. Solo only." },
    { "tracer_strength",    "Bullet tracers wider, longer and glowing. 100% is the original." },
    { "shotgun_tracers",    "Shotguns draw tracers: a thin one per pellet, guards one per shot." },
    { "decorative_pellets", "Enemies really fire one shotgun shot; this adds 4 fake pellets. Needs Shotgun Tracers." },
    { "explosive_rounds",   "A small blast where bullets land. Visual: looks only. Explosive: splash damage, to you too." },
    { "explosive_rounds_guards", "Whose bullets explode with Explosive Rounds on: Everyone, guards too, or just Players." },
    { "snow_impacts",       "Your bullets kick up a puff of snow that drifts down, and leave a smaller hole. Looks only." },
    { "adaptive_triggers",  "DualSense: the trigger resists, and the shot waits for its break. Slows rapid fire. While on, it replaces Adaptive Triggers. Not with Steam Input or in a browser." },
    { "trigger_break",      "DualSense: where along the pull each gun's trigger breaks and fires." },
    { "trigger_rattle",     "DualSense: the trigger rattles with each shot of automatic fire." },
    { "reload_feel",        "A short pulse through the pad as a gun is reloaded or drawn; a DualSense's trigger ticks too." },
    { "reinforcements",     "Extra guards: clones, more once spotted; 2x to 10x send more and toughen bosses. Best times per level. From next mission." },
    { "headshots_only",     "Solo: only your head hits hurt guards; explosions still do. Own best times. From the next mission." },
    { "headshots_only_melee", "With Headshots Only on: Allowed lets punches and knife slashes still hurt guards." },
    { "enemy_boxes",        "Boxes every enemy, even behind walls: green in sight, red hidden. Bottom edge is health." },
    { "enemy_xray",         "Shows enemies as red ghosts through whatever covers them, in rooms in view." },
    { "dead_bodies_kept",   "Solo: this many dead guards stay where they fall; the oldest fades. Original keeps none. From the next mission." },
    { "dead_bodies_shootable", "Kept bodies take your shots: impact sound, puffs and blood, no damage. Off: shots pass through." },
    { "debrief_hit_map",    "Solo debrief maps each bullet hit. Select the hit counts for figures and per-part stats." },
    { "pause_pillars",      "Black side bars ease in while paused." },
    { "hud_wide",           "Wide moves ammo and messages to the screen edges." },
    { "health_wide",        "Wide moves the health and armor arcs to the screen edges." },
    { "hud_scale",          "High draws the HUD at half size." },
    { "show_fps",           "Shows frames per second." },
    { "armor_hud",          "Shows health and armor when you pick up armor." },

    /* MULTIPLAYER OPTIONS */
    { "mp_sight_on_screen", "Shows the aiming sight." },
    { "mp_no_auto_aim",     "Turns Auto-Aim off for every player." },
    { "mp_aim_lock",        "Crosshair stays centred." },
    { "mp_show_names",      "Shows each player's name." },
    { "mp_always_crosshair", "Small target at the gun's aim point." },
    { "mp_fix_shootthrough", "Fixes shots passing through some walls." },
    { "mp_spawn_weapon",    "Spawn holding the weapon set's first gun." },
    { "mp_random_spawns",   "Players spawn at random points." },
    { "mp_head_roll",       "Camera tilt and breathing sway." },
    { "mp_unlimited_explosions", "Up to 100 explosions at once." },
    { "mp_ltk_health",      "One-hit kills in any mode." },
    { "mp_no_armor",        "Removes body armor pickups." },
    { "mp_hud_wide",        "Wide moves each view's HUD to its edges." },
    { "mp_pillarbox",       "Plays the match in 4:3 with side bars." },
    { "mp_friendly_fire",   "Team-mates can hurt each other." },
    { "mp_invisibility",    "Every player is invisible." },
    { "mp_dk_mode",         "Big heads and long arms for every player." },
    { "mp_tiny_players",    "Every player is tiny." },
    { "mp_paintball",       "Shots leave paint splats." },
    { "mp_no_radar",        "Hides the radar." },
    { "mp_turbo_mode",      "Everyone moves much faster." },
    { "mp_unlimited_ammo",  "Guns never run out of ammo." },

    /* MOUSE AND KEYBOARD */
    { "mouse",              "Look around with the mouse." },
    { "smart_mouse_lock",   "Holds the pointer only during play." },
    { "mouse_sens_x",       "Mouse look speed, left and right." },
    { "mouse_sens_y",       "Mouse look speed, up and down." },
    { "mouse_sens_aim",     "Mouse crosshair speed while aiming." },
    { "mouse_accel",        "A faster swipe turns further than its distance alone." },
    { "p1_hybrid",          "Keyboard, mouse and player 1's pad all control player 1." },

    /* CONTROLLER */
    { "deadzone",           "Move stick travel ignored around the centre." },
    { "deadzone_look",      "Look stick travel ignored around the centre." },
    { "deadzone_outer",     "The Move stick counts as full this close to its edge, for a worn stick." },
    { "trigger_threshold",  "How far a trigger must be pulled to count as pressed." },
    { "stick_scale",        "Multiplies both sticks' sensitivity." },
    { "stick_scale_look",   "Look stick speed. Move stick unchanged." },
    { "stick_scale_ads",    "Look stick speed while aiming." },
    { "rumble",             "Controller vibration." },
    { "pad1_gadget_switch", "Press Z while holding B to switch gadget." },
    { "pad1_lr_classic",    "Hold L+R for half a second to toggle Classic Mode." },
    { "pad1_rumble_strength", "How hard this controller shakes." },
    { "pad1_led",           "The controller's light: your player colour, your health, one colour, or off." },
    { "pad1_led_color",     "The light's colour, with Player Light on Custom Color." },
    { "pad1_trigger_rumble", "Your shots shake the fire trigger." },
    { "pad1_adaptive_triggers", "Each gun has its own trigger feel. Used while Trigger Break (Iron Sights) is Off." },
    { "pad1_adaptive_strength", "How firm Adaptive Triggers' resistance is." },
    { "pad1_touchpad",      "A finger on the touchpad turns the view, or moves the menu pointer." },
    { "pad1_touch_sens",    "How far a swipe on the touchpad goes." },
    { "pad1_gyro",          "Tilt the controller to aim. Leave it still for a second to settle it." },
    { "pad1_gyro_sens_x",   "How far the view turns for a turn of the controller, left and right." },
    { "pad1_gyro_sens_y",   "How far the view turns for a tilt of the controller, up and down." },
    { "pad1_gyro_invert_y", "Tilting up looks down." },
    { "pad1_gyro_space",    "Turn (Yaw) turns like a wheel lying flat. Pad Local also steers by rolling the controller." },
    { "pad1_gyro_deadzone", "Movement slower than this is ignored, to steady the view." },

    /* GENERAL CONTROL OPTIONS */
    { "detonate_use_reload", "Use and reload together detonate remote mines." },
    { "shoot_next_prev",    "Hold next weapon and tap fire to go back one." },
    { "no_aim_crouch",      "Aiming and pushing down no longer crouches." },
    { "cutscene_actions",   "Fire and use work during a mission's intro and no longer skip it." },
    { "hidapi_steam",       "Reads a Steam Controller directly. Needs Steam Input off, and a restart." },
    { "background_input",   "Pads keep working in the background." },

    /* VIDEO: every row waits for Apply Changes */
#if defined(__APPLE__)
    /* MAC-002: on macOS Borderless is the system's fullscreen (gfx_sdl2.cpp) */
    { "fullscreen",         "Windowed, Borderless (the Mac's own fullscreen), or exclusive Fullscreen." },
#else
    { "fullscreen",         "Windowed, Borderless, or exclusive Fullscreen." },
#endif
    { "gpu_sync",           "Waits for the graphics card each frame: less input lag, at the cost of frame rate." },
    { "@resolution",        "Window or Fullscreen size." },
    /* FORK-148 (UPS-005 Task 4): what each choice does, by platform */
#if defined(GE_TVOS) || defined(__EMSCRIPTEN__)
    { "vsync",              "Off or On. Adaptive works as On here." },
#elif defined(_WIN32)
    { "vsync",              "Adaptive lets a late frame through (as On with HDR Output). VRR (G-Sync, FreeSync) needs Max FPS below the screen's rate." },
#else
    { "vsync",              "Adaptive lets a late frame through. VRR (G-Sync, FreeSync) needs Max FPS below the screen's rate." },
#endif
    { "hd_font",            "Text from your own font files in Data/Textures/Base/Font, over the Fonts setting." },
    { "widescreen",         "Wide widens the view; Stretch stretches; 4:3 adds side bars." },
    { "n64_aa",             "N64 look and pacing." },
    { "hfov_wide",          "Horizontal view angle." },
    { "weapon_fov",         "Keeps the gun at its normal size at any FOV." },
    { "low_res",            "3D render height." },
    { "filtering",          "Texture smoothing." },
    { "anisotropy",         "Sharper textures at glancing angles." },
    { "msaa",               "Smooths jagged edges. The intro logos always use at least 4x." },
    { "filter_2d",          "Smooths HUD and menu graphics." },
    { "maxfps",             "Frame rate cap." },
    { "@apply",             "Applies the changes on this page." },
    { "@about",             "Build version, commit, timestamp and source links." },
    { "@enhanced_fonts_get", "Downloads the files named above from GitHub and uses them, or cancels, or switches fonts." },
    { "@enhanced_fonts_remove", "Deletes the downloaded font files. Asks first." },
    { "@hd_textures_get",   "Downloads the pack named above from GitHub and uses it, or cancels, or switches." },
    { "@hd_textures_remove", "Deletes the downloaded HD texture files. Asks first." },
#if defined(__APPLE__) && !defined(GE_TVOS)
    { "@updates_action",    "Checks GitHub now, cancels, or installs and restarts. Move and Update moves this copy to Applications and updates it. Saves stay." },
#else
    { "@updates_action",    "Checks GitHub now, cancels, or installs the build found and restarts. Saves stay." },
#endif
    { "@whatsnew_open",     "Opens every change, with a link to each one's notes, on GitHub in your web browser." },
    /* FORK-136: Options > Achievements, in a build with RetroAchievements */
    { "achievement_popups", "Pop-ups for achievements. Unlocks Only leaves out the login summary and challenges." },
    { "achievement_marks",  "The marks for challenges under way, and the cards they open into." },
    { "achievement_sound",  "The chime as an achievement is earned. It rings with the pop-ups off too." },
    { "@ra_login",          "Type your RetroAchievements username, then your password. Only a login token is kept." },
    { "@ra_logout",         "Logs out and deletes the stored login. Asks first." },

    /* CLASSIC: what Classic Mode forces while it is on */
    { "classic_res",        "Classic Mode renders 3D at the N64's 240 lines." },
    { "classic_filter",     "Classic Mode uses N64-style 3-point texture filtering." },
    { "classic_aniso",      "Classic Mode sets anisotropy to 8x." },
    { "classic_pacing",     "Classic Mode runs at the N64's own frame pacing." },
    { "classic_msaa",       "Classic Mode sets MSAA to 2x." },
    { "classic_mipmaps",    "Classic Mode turns mipmaps on." },
    { "classic_filter2d",   "Classic Mode smooths HUD and menu graphics." },
    { "classic_pillars",    "Classic Mode shows a 4:3 picture with side bars." },
    { "classic_hitches",    "Classic Mode adds the N64's loading pauses." },
    { "classic_n64aa",      "Classic Mode blends edges like the N64's video chip." },
    { "classic_composite",  "Classic Mode adds a composite TV cable look." },

    /* AUDIO */
    { "music_volume",       "How loud the music plays." },
    { "sfx_volume",         "How loud sound effects play." },
    { "stereo_pan",         "Effects pan left and right by position." },
    { "mp_death_music",     "The jingle when a player dies in multiplayer." },
    { "mute_unfocused",     "Mutes the game in the background." },

    /* CONTROL, the player pages and the rebind list */
    { "@player",            "Set up this player's device, binds and controls." },
    { "@input_device",      "Press, then press a button on the device this player uses." },
    { "@rebind",            "Change this device's buttons and keys." },
    { "@page_mousekb",      "Mouse look, sensitivity and keyboard options." },
    { "@page_pad",          "Deadzones, trigger point, stick speed and rumble." },
    { "@page_ctlgeneral",   "Detonate, weapon cycling, crouch and background input." },
    { "@reset_binds",       "Puts every bind on this device back to default." },
    { "@bind_mode",         "Port uses PC controls; N64 drives it as an N64 pad." },
    { "@control_style",     "Rare's N64 control style for this pad." },
    { "@bind_config",       "Loads a saved button layout for this pad." },
    { "@manage_config",     "Saves the current layout, or deletes one you made." },
    { "@bind",              "Press, then a key or button to add. Del or hold to unbind." },

    /* the GAMEPLAY and AUDIO VISUAL pickers */
    { "@page_general",      "Look, aim and view options." },
    { "@page_hud",          "What the in-game HUD shows and where." },
    { "@page_portopts",     "The port's own gameplay switches." },
    { "@page_ironsights",   "Settings that Iron Sights adds to Project Midas." },
    { "@page_is_aim",       "Aim down sights, knife aiming, hip-fire arms, reload and sprint speed, sprint view, leaning, noclip, touch fire." },
    { "@page_is_feedback",  "Hit markers, hit sounds, damage direction, tracers and explosive rounds." },
    { "@page_is_hud",       "Crosshair size, weapon strip, sprint indicator, health and mission alerts, touch controls opacity and hiding." },
    { "@page_is_enemies",   "Reinforcements and Headshots Only, both also on the mission's difficulty page." },
    { "@page_is_challenges", "Ammo, knockback, damage cooldown and props that cannot be broken." },
    { "@page_is_system",    "Build info, updates, fonts, reflections, fog, crash reports and debug position." },
    { "@page_is_updates",   "Whether Iron Sights checks GitHub for new builds, at most twice a day." },
    { "@page_is_whatsnew",  "What changed in Iron Sights, newest first; changes since your last build lead." },
    { "@page_is_achievements", "RetroAchievements: your account, the achievement list, pop-ups and sound." },
    { "@page_is_ra_account", "Log in to RetroAchievements or out of it, and see how much of the game is earned." },
    { "@page_is_ra_list",   "The game's achievements by mission, with those earned and those under way." },
    { "@ra_site",           "Opens this game's page on retroachievements.org in your browser. Signed in there, it shows what you have earned." },
    { "@ra_group",          "This group's achievements: those to earn with what they ask, then the earned." },
    { "@ra_item",           "Opens this achievement's page on retroachievements.org in your browser." },
#ifdef __EMSCRIPTEN__ /* FORK-082: no HDR Output in the browser, which keeps F11 */
    { "@page_is_graphics",  "Tone mapping and baked lighting. F8 compares; Home/End, PgUp/PgDn tune sliders in play." },
#else
    { "@page_is_graphics",  "Tone mapping, HDR and baked lighting. F11 compares; Home/End, PgUp/PgDn tune sliders in play." },
#endif
    { "@page_is_fonts",     "Get or remove the community Enhanced fonts." },
    { "@page_is_hdtex",     "Get or remove intermissionfb's GoldenEye 007 HD textures." },
    { "@page_is_customtex", "How to add texture packs of your own, and how many textures were found." },
    { "@custom_textures_open", "Opens Data/TexturePacks in your file manager." },
    { "@page_video",        "Display mode, resolution and picture quality." },
    { "@page_audio",        "Volume and sound options." },
    { "@page_classic",      "Choose which settings Classic Mode overrides." },

    /* RESET SETTINGS (FORK-103). Binds, the window, crash reports, updates and
     * Controllers are never reset (port_settings_reset.c sResetNever). */
    { "@page_is_reset",     "Put every setting, or one page's, back to its default. Binds are kept." },
    { "@reset_page",        "Puts every setting on this page back to its default. Asks first." },
    { "@reset_all",         "Every setting on every page back to its default. Keeps binds, window, crash reports, updates." },
    { "@reset_general",     "General Settings back to their defaults, Rare's look and aim options too." },
    { "@reset_hud",         "The HUD page back to its defaults, Crosshair Colour too." },
    { "@reset_portopts",    "The Port Options page back to its defaults, Unlock All too." },
    { "@reset_mpopts",      "Multiplayer Options and its cheats back to their defaults." },
    { "@reset_ironsights",  "All seven Iron Sights pages back to their defaults." },
    { "@reset_is_aim",      "Aiming and Movement back to its defaults." },
    { "@reset_is_feedback", "Combat Feedback back to its defaults." },
    { "@reset_is_enemies",  "Enemies back to its defaults." },
    { "@reset_is_challenges", "Challenges back to its defaults." },
    { "@reset_is_hud",      "HUD Additions back to its defaults." },
    { "@reset_is_system",   "System back to its defaults: fonts, reflections, fog, texture pack. Crash reports stay." },
    { "@reset_is_graphics", "Graphics back to its defaults: the Vibrant Look and Tone Mapping." },
    { "@reset_is_achievements", "Achievements' pop-ups, marks and sound back to on. Your login stays." },
    { "@reset_video",       "Video back to its defaults, Classic Mode off. The window size stays." },
    { "@reset_classic",     "Which parts Classic Mode applies, back to all of them." },
    { "@reset_audio",       "Volumes and sound options back to their defaults." },
    { "@reset_mousekb",     "Mouse look, sensitivity and P1 Hybrid Input back to their defaults." },
    { "@reset_pad",         "Deadzones, trigger, stick speed and rumble, and every pad's own rows. Binds stay." },
    { "@reset_ctlgeneral",  "General Control Options back to their defaults." },
};

/** The help line for a row's key, or NULL (no box). padN_ keys read as pad1_. */
const char *portOptHelp(const char *key)
{
    char norm[48];
    size_t i;

    if (key == NULL)
    {
        return NULL;
    }
    strncpy(norm, key, sizeof(norm) - 1);
    norm[sizeof(norm) - 1] = '\0';
    if (strncmp(norm, "pad", 3) == 0 && norm[3] >= '1' && norm[3] <= '4' && norm[4] == '_')
    {
        norm[3] = '1';
    }
#ifdef GE_TVOS
    if (portRemoteHelpFor(norm) != NULL)
    {
        return portRemoteHelpFor(norm);   /* TV-003: no player has a keyboard */
    }
#endif
    for (i = 0; i < sizeof(sHelp) / sizeof(sHelp[0]); i++)
    {
        if (strcmp(sHelp[i].key, norm) == 0)
        {
            return sHelp[i].text;
        }
    }
    return NULL;
}
