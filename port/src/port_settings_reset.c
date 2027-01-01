/**
 * port_settings_reset.c - Reset Settings (FORK-103): every setting, or one
 * menu page's, back to its default. See port_settings_reset.h.
 *
 * The section lists below name what each page shows in both menus; keep them
 * in step with front.c's port_sheet_rows_* and port_watchpages.c's tables.
 * scripts/port/settings_reset.py fails when a page shows a key its section
 * leaves out, or a section names a key another page shows.
 *
 * No SDL here: this builds in every configuration, and the option bridges are
 * weak no-ops headless, so a reset there does nothing.
 */
#include <stdio.h>
#include <string.h>
#include <str.h>      /* strncmp: the tree's string.h does not declare it */
#include <ultra64.h>
#include "port_settings_reset.h"

/* port_options.c */
extern s32 portOptCount(void);
extern s32 portOptFind(const char *key);
extern const char *portOptKey(s32 i);
extern s32 portOptDefault(s32 i, s32 *out);
extern s32 portOptSetValueQuiet(s32 i, s32 v);
extern void portOptSave(void);
/* video.c, weak in libultra_shim.c */
extern s32 portVideoIniSetKey(const char *key, const char *value);
/* input_pc.c, weak in libultra_shim.c: device dev's own padN_<name> key */
extern s32 portInputDeviceIniKey(s32 dev, const char *name, char *buf, s32 len);

/* NEVER RESET, even by Reset All. crash_reporting and [updates] mode are the
 * player's consent to sending reports and to asking GitHub; pads is how many N64
 * pads the game reports, and putting it back can drop players. (crash_reporting
 * is also read before the defaults are captured, so its "default" would be the
 * player's own choice.) Binds, layouts, the window size and position and every
 * ini-only key are not in the option table at all. */
static const char *const sResetNever[] = { "crash_reporting", "mode", "pads" };

/* Crosshair Colour is a string key with its own row kind (front.c
 * portXhairApply), so it is named here and reset by text. */
#define RESET_XHAIR "crosshair_color"

static const char *const sResetGeneral[] = {
    "look_updown", "auto_aim", "aim_control", "look_ahead", "aim_lock", "scope_steady", "head_roll",
};
static const char *const sResetHud[] = {
    "sight_on_screen", "always_crosshair", RESET_XHAIR, "ammo_on_screen", "mission_timer", "pause_pillars",
    "hud_wide", "health_wide", "hud_scale", "show_fps", "armor_hud",
};
static const char *const sResetPortOpts[] = {
    "unlock_all", "setting_help",
};
static const char *const sResetTweaks[] = {
    "unlimited_explosions", "more_bullet_holes", "pickup_any_pitch", "more_guard_heads", "cheat_hints",
    "mp_char_hires", "skip_intro", "difficulty_presets", "outro_hold", "distance_fading", "high_lod",
    "watch_static", "fast_pause", "mouse_auto_aim", "random_blood",
};
static const char *const sResetFixes[] = {
    "fix_shootthrough", "true_enemy_rockets", "fix_xenia_time", "fix_cradle_trevelyan", "fix_body_height",
};
static const char *const sResetMpOpts[] = {
    "mp_no_auto_aim", "mp_aim_lock", "mp_fix_shootthrough", "mp_spawn_weapon", "mp_random_spawns", "mp_head_roll",
    "mp_unlimited_explosions", "mp_ltk_health", "mp_no_armor", "mp_friendly_fire", "mpcheat_highlight",
    "mpcheat_fix_body_height", "mp_sight_on_screen", "mp_always_crosshair", "mp_show_names", "mp_overhead_names",
    "mp_radar_height", "mp_hud_wide", "mp_pillarbox", "mp_player_windows", "mp_3p_wide_top",
};
static const char *const sResetIsAim[] = {
    "aim_mode", "dual_ads", "knife_ads", "hip_arms", "ads_spread", "weapon_kick", "ads_recoil",
    "stick_scale_look", "stick_scale_ads", "ads_aim_assist",
    "show_aim_assist_cone", "reload_speed", "leaning", "lean_tilt", "allow_noclip", "noclip_view",
    "sprint", "ludicrous_sprint", "sprint_fov", "touch_double_tap_fire",
};
static const char *const sResetIsFeedback[] = {
    "hit_markers", "kill_markers", "hit_sounds", "damage_indicators", "debrief_hit_map", "tracer_strength",
    "shotgun_tracers", "decorative_pellets", "explosive_rounds", "explosive_rounds_guards",
    "snow_impacts",
    "adaptive_triggers", "trigger_break", "trigger_rattle", /* FORK-127 */
    "reload_feel",
};
static const char *const sResetIsChallenges[] = {
    "ammo_capacity", "ammo_pickups", "knockback", "damage_cooldown", "indestructible_props",
};
static const char *const sResetIsEnemies[] = {
    "reinforcements", "headshots_only", "headshots_only_melee", "enemy_boxes", "enemy_xray",
    "dead_bodies_kept", "dead_bodies_shootable",
};
static const char *const sResetIsHud[] = {
    "always_crosshair_size", "always_crosshair_weight", "ads_crosshair", "projectile_arc", "arc_crosshair",
    "reticle_weight", "reticle_inner_ends", "reticle_outer_ends", "reticle_shading", "sprint_indicator",
    "weapon_hud", "weapon_hud_icons", "always_health", "number_format", "objective_notifications",
    "mission_status_mark",
    "mission_hints", "touch_controls_opacity", "touch_hide_with_controller",
};
static const char *const sResetIsSystem[] = {
    "font_style", "text_antialiasing", "shiny_weapons", "gun_glint", "glass_reflections", "fog",
    "texture_pack", "close_hd_matches", "show_debug_pos",
};
static const char *const sResetIsGraphics[] = {
    "graphics_look", "tone_mapping", "tone_brightness", "tone_contrast", "tone_intensity", "vibrance",
    "tone_clarity", "tone_sharpen", "tone_glow", "tone_saturation", "tone_temperature", "tone_split",
    "tone_split_colours", "tone_fade", "tone_vignette", "tone_grain", "tone_auto_exposure", "tone_adapt_speed",
    "hdr_output", "hdr_peak", "hdr_paper_white", "hdr_brightness", "baked_lighting", "baked_lighting_strength",
    "graphics_viewmodel",
};
/* FORK-136: a build without RetroAchievements has none of these, and no row for the section */
static const char *const sResetIsAchievements[] = {
    "achievement_popups", "achievement_marks", "achievement_sound",
};
/* mipmaps is on no page (it is one of Classic Mode's parts), so Video owns it */
static const char *const sResetVideo[] = {
    "fullscreen", "vsync", "n64_aa", "hfov_wide", "weapon_fov", "low_res", "filtering",
    "anisotropy", "msaa", "filter_2d", "maxfps", "mipmaps",
};
static const char *const sResetHd[] = { "hd_font" };
static const char *const sResetRenderer[] = { "widescreen", "gpu_sync" };
static const char *const sResetClassic[] = {
    "classic_res", "classic_filter", "classic_aniso", "classic_pacing", "classic_msaa", "classic_mipmaps",
    "classic_filter2d", "classic_pillars", "classic_hitches", "classic_mono", "classic_n64aa",
    "classic_composite",
};
static const char *const sResetAudio[] = {
    "music_volume", "sfx_volume", "stereo_pan", "mute_unfocused", "mp_death_music",
};
static const char *const sResetMouseKb[] = {
    "mouse", "smart_mouse_lock", "mouse_sens_x", "mouse_sens_y", "mouse_sens_aim", "mouse_accel", "p1_hybrid",
    "look_updown",
};
/* pad1_ keys stand for the device's own padN_ key */
static const char *const sResetPad[] = {
    "deadzone", "deadzone_look", "deadzone_outer", "trigger_threshold", "stick_scale", "pad1_gadget_switch",
    "pad1_lr_classic", "smart_mouse_lock",
};
static const char *const sResetHaptics[] = {
    "rumble", "pad1_rumble_strength", "pad1_trigger_rumble", "pad1_adaptive_triggers", "pad1_adaptive_strength",
    "pad1_led", "pad1_led_color", "pad1_touchpad", "pad1_touch_sens",
};
static const char *const sResetGyro[] = {
    "pad1_gyro", "pad1_gyro_sens_x", "pad1_gyro_sens_y", "pad1_gyro_invert_y", "pad1_gyro_space",
    "pad1_gyro_deadzone",
};
static const char *const sResetCtlGeneral[] = {
    "detonate_use_reload", "mine_switch_on_trigger", "shoot_next_prev", "no_aim_crouch", "cutscene_actions",
    "background_input", "hidapi_steam",
};

struct PortResetDef {
    const char *name;
    const char *help;
    const char *const *keys;   /* NULL: ALL and IRONSIGHTS, which gather others */
    s32 count;
    s32 pages[2];              /* the pages under this one, whose settings its reset puts back too; 0: none */
};
#define RESET_KEYS(t) t, (s32) (sizeof(t) / sizeof(t[0]))
#define RESET_PAGES(a, b) { a, b }

static const struct PortResetDef sSections[PORT_RESET_COUNT] = {
    [PORT_RESET_ALL]         = { "All Settings\n",             "@reset_all",         NULL, 0 },
    [PORT_RESET_GENERAL]     = { "General Settings\n",         "@reset_general",     RESET_KEYS(sResetGeneral) },
    [PORT_RESET_HUD]         = { "HUD\n",                      "@reset_hud",         RESET_KEYS(sResetHud) },
    [PORT_RESET_PORTOPTS]    = { "Port Options\n",             "@reset_portopts",    RESET_KEYS(sResetPortOpts), RESET_PAGES(PORT_RESET_TWEAKS, PORT_RESET_FIXES) },
    [PORT_RESET_TWEAKS]      = { "Tweaks\n",                   "@reset_tweaks",      RESET_KEYS(sResetTweaks) },
    [PORT_RESET_FIXES]       = { "Fixes\n",                    "@reset_fixes",       RESET_KEYS(sResetFixes) },
    [PORT_RESET_MPOPTS]      = { "Multiplayer Options\n",      "@reset_mpopts",      RESET_KEYS(sResetMpOpts) },
    [PORT_RESET_IRONSIGHTS]  = { "Iron Sights\n",              "@reset_ironsights",  NULL, 0 },
    [PORT_RESET_IS_AIM]      = { "Aiming and Movement\n",      "@reset_is_aim",      RESET_KEYS(sResetIsAim) },
    [PORT_RESET_IS_FEEDBACK] = { "Combat Feedback\n",          "@reset_is_feedback", RESET_KEYS(sResetIsFeedback) },
    [PORT_RESET_IS_ENEMIES]  = { "Enemies\n",                  "@reset_is_enemies",  RESET_KEYS(sResetIsEnemies) },
    [PORT_RESET_IS_CHALLENGES] = { "Challenges\n",             "@reset_is_challenges", RESET_KEYS(sResetIsChallenges) },
    [PORT_RESET_IS_HUD]      = { "HUD Additions\n",            "@reset_is_hud",      RESET_KEYS(sResetIsHud) },
    [PORT_RESET_IS_SYSTEM]   = { "System\n",                   "@reset_is_system",   RESET_KEYS(sResetIsSystem) },
    [PORT_RESET_IS_GRAPHICS] = { "Graphics\n",                 "@reset_is_graphics", RESET_KEYS(sResetIsGraphics) },
    [PORT_RESET_IS_ACHIEVEMENTS] = { "Achievements\n",         "@reset_is_achievements", RESET_KEYS(sResetIsAchievements) },
    [PORT_RESET_VIDEO]       = { "Video\n",                    "@reset_video",       RESET_KEYS(sResetVideo), RESET_PAGES(PORT_RESET_HD, PORT_RESET_RENDERER) },
    [PORT_RESET_HD]          = { "HD\n",                       "@reset_hd",          RESET_KEYS(sResetHd) },
    [PORT_RESET_RENDERER]    = { "Renderer\n",                 "@reset_renderer",    RESET_KEYS(sResetRenderer) },
    [PORT_RESET_CLASSIC]     = { "Classic\n",                  "@reset_classic",     RESET_KEYS(sResetClassic) },
    [PORT_RESET_AUDIO]       = { "Audio\n",                    "@reset_audio",       RESET_KEYS(sResetAudio) },
    [PORT_RESET_MOUSEKB]     = { "Mouse and Keyboard\n",       "@reset_mousekb",     RESET_KEYS(sResetMouseKb) },
    [PORT_RESET_PAD]         = { "Controller\n",               "@reset_pad",         RESET_KEYS(sResetPad), RESET_PAGES(PORT_RESET_HAPTICS, PORT_RESET_GYRO) },
    [PORT_RESET_HAPTICS]     = { "Haptics and Lights\n",       "@reset_haptics",     RESET_KEYS(sResetHaptics) },
    [PORT_RESET_GYRO]        = { "Gyro Aiming\n",              "@reset_gyro",        RESET_KEYS(sResetGyro) },
    [PORT_RESET_CTLGENERAL]  = { "General Control Options\n",  "@reset_ctlgeneral",  RESET_KEYS(sResetCtlGeneral) },
};

static s32 sectionValid(s32 section)
{
    return section >= 0 && section < PORT_RESET_COUNT;
}

const char *portSettingsResetName(s32 section)
{
    return sectionValid(section) ? sSections[section].name : "?\n";
}

const char *portSettingsResetHelpKey(s32 section)
{
    return sectionValid(section) ? sSections[section].help : NULL;
}

s32 portSettingsResetConfirmations(s32 section)
{
    return (section == PORT_RESET_ALL) ? 2 : 1;
}

s32 portSettingsResetHere(s32 section)
{
#ifndef GE_RETROACHIEVEMENTS
    if (section == PORT_RESET_IS_ACHIEVEMENTS)
    {   /* FORK-136 */
        return 0;
    }
#endif
#if defined(GE_TVOS) || defined(__EMSCRIPTEN__)
    if (section == PORT_RESET_HD)
    {   /* FORK-148 */
        return 0;
    }
#endif
    return sectionValid(section);
}

s32 portSettingsResetNever(const char *key)
{
    size_t i;

    for (i = 0; key != NULL && i < sizeof(sResetNever) / sizeof(sResetNever[0]); i++)
    {
        if (strcmp(key, sResetNever[i]) == 0)
        {
            return 1;
        }
    }
    return 0;
}

/* ---- gathering the rows ---------------------------------------------------- */

#define RESET_ROWS_MAX 512

struct ResetList {
    s32 opt[RESET_ROWS_MAX];
    s32 n;
    s32 xhair;
};

static void listAddOpt(struct ResetList *l, s32 opt)
{
    s32 i;

    if (opt < 0 || portSettingsResetNever(portOptKey(opt)))
    {
        return;   /* not in this build (a browser-only row), or never reset */
    }
    for (i = 0; i < l->n; i++)
    {
        if (l->opt[i] == opt)
        {
            return;   /* a key two pages share (look_updown, smart_mouse_lock) */
        }
    }
    if (l->n < RESET_ROWS_MAX)
    {
        l->opt[l->n++] = opt;
    }
}

/* A pad1_ key is the asking device's own padN_ key, or every pad's. */
static void listAddKey(struct ResetList *l, const char *key, s32 dev)
{
    char buf[48];
    s32 pad;

    if (strcmp(key, RESET_XHAIR) == 0)
    {
        l->xhair = 1;
        return;
    }
    if (strncmp(key, "pad1_", 5) != 0)
    {
        listAddOpt(l, portOptFind(key));
        return;
    }
    if (dev != PORT_RESET_EVERY_PAD)
    {
        if (dev > 0 && portInputDeviceIniKey(dev, key + 5, buf, (s32) sizeof(buf)))
        {
            listAddOpt(l, portOptFind(buf));
        }
        return;   /* the keyboard (device 0) has no pad keys */
    }
    for (pad = 1; pad <= 4; pad++)
    {
        snprintf(buf, sizeof(buf), "pad%d_%s", (int) pad, key + 5);
        listAddOpt(l, portOptFind(buf));
    }
}

static void listAddSection(struct ResetList *l, s32 section, s32 dev)
{
    s32 i;

    for (i = 0; i < sSections[section].count; i++)
    {
        listAddKey(l, sSections[section].keys[i], dev);
    }
    for (i = 0; i < 2; i++)
    {
        if (sSections[section].pages[i] != PORT_RESET_ALL)
        {
            listAddSection(l, sSections[section].pages[i], dev);
        }
    }
}

static void listGather(struct ResetList *l, s32 section, s32 dev)
{
    s32 i;

    l->n = 0;
    l->xhair = 0;
    if (section == PORT_RESET_ALL)
    {   /* the whole table, pages or not, every pad */
        for (i = 0; i < portOptCount(); i++)
        {
            listAddOpt(l, i);
        }
        l->xhair = 1;
        return;
    }
    if (section == PORT_RESET_IRONSIGHTS)
    {
        /* its seven subsections; Achievements (FORK-136) is not one of them */
        for (i = PORT_RESET_IS_AIM; i <= PORT_RESET_IS_GRAPHICS; i++)
        {
            listAddSection(l, i, dev);
        }
        return;
    }
    listAddSection(l, section, dev);
}

/* ---- the reset --------------------------------------------------------------- */

static void resetOpt(s32 opt)
{
    s32 v;

    if (portOptDefault(opt, &v))
    {
        portOptSetValueQuiet(opt, v);
    }
}

void portSettingsReset(s32 section, s32 dev)
{
    static struct ResetList list;   /* 2 KB: kept off the menu tick's stack */
    const s32 classic = portOptFind("n64_aa");
    s32 i;

    if (!sectionValid(section))
    {
        return;
    }
    listGather(&list, section, dev);
    /* Classic Mode first and raw (not portClassicSetLive), so the values it
     * remembers cannot come back over the defaults set after it */
    for (i = 0; i < list.n; i++)
    {
        if (list.opt[i] == classic)
        {
            resetOpt(classic);
        }
    }
    for (i = 0; i < list.n; i++)
    {
        if (list.opt[i] != classic)
        {
            resetOpt(list.opt[i]);
        }
    }
    if (list.xhair)
    {
        portVideoIniSetKey(RESET_XHAIR, "default");
    }
    portOptSave();
}
