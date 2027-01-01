/* Mission records (FORK-098) on the dossier.
 *
 * The record card: pointing at a best time on a mission's difficulty page
 * and confirming opens the run behind it in the debrief's own layout and
 * labels (time to the hundredth and the date it was set, the modifiers it
 * ran with, accuracy, weapon of choice, shots, kills and hits), then the
 * difficulty's counts over every run. A time set before the records existed
 * has no run to show; the card says so and still gives the counts. A time
 * of a Relentless level (FORK-115) opens that level's run and counts.
 *
 * The debrief note: after a recorded run, NEW RECORD and the time gained,
 * or how far the run was from the best, right-aligned on the STATISTICS
 * heading's line. */
#include <stdio.h>
#include <string.h>
#include <ultra64.h>
#include <bondconstants.h>
#include <fr.h>
#include "game/front.h"
#include "game/gun.h"
#include "game/language.h"
#include "game/textrelated.h"
#include "assets/obseg/text/LtitleE.h"
#include "port_headshots_menu.h"
#include "port_headshots_only.h"
#include "port_mission_record_card.h"
#include "port_mission_stats.h"
#include "port_mission_times.h"
#include "port_reinforcement_records.h"
#include "port_reinforcements.h"

extern char *get_ptr_difficulty_name(s32 difficulty);   /* front.c */

#define PAPER_INK 0x000000FFu
#define EMPHASIS_RED 0xA00000FFu   /* the dossier's emphasis red, as the cheat badges */
#define MARK_RED 0xB40000FFu       /* the checkmark's red */
#define MARK_RADIUS 4.4f           /* the debrief badge's mark */
#define PAPER_RIGHT 386            /* the dossier paper ends at x 388 */
#define LEFT_X 0x37
#define VALUE_X 0x82
#define WEAPON_X 0xBE
#define HITS_LABEL_X 0xB4
#define HITS_VALUE_X 0x12C
#define NOTE_SCALE 0.8f

static s32 cardOpen;
static s32 cardFolder, cardMission, cardDifficulty, cardRecord;
/* FORK-115: the level whose time was opened, Original for the stock and
 * Headshots Only records */
static s32 cardLevel;

void portMissionRecordCardOpen(s32 folder, s32 mission, s32 difficulty, s32 record)
{
    cardOpen = TRUE;
    cardFolder = folder;
    cardMission = mission;
    cardDifficulty = difficulty;
    cardRecord = record;
    cardLevel = portMissionTimesLevel();
}

void portMissionRecordCardClose(void)
{
    cardOpen = FALSE;
}

s32 portMissionRecordCardIsOpen(void)
{
    return cardOpen;
}

static const char *titleText(s32 slot)
{
    return (const char *)langGet(getStringID(LTITLE, slot));
}

/* Copies text without its trailing newline (the game's strings end in one). */
static void copyLine(char *out, s32 size, const char *text)
{
    s32 n;
    snprintf(out, size, "%s", text != NULL ? text : "");
    n = (s32)strlen(out);
    while (n > 0 && (out[n - 1] == '\n' || out[n - 1] == '\r')) out[--n] = '\0';
}

static s32 inkWidth(const char *text, f32 scale)
{
    s32 height = 0, width = 0;
    portTextScale(scale);
    textMeasure(&height, &width, (char *)text, ptrFontZurichBoldChars, ptrFontZurichBold, 0);
    portTextScale(1.0f);
    return width;
}

static Gfx *ink(Gfx *dl, const char *text, s32 x, s32 y, f32 scale, u32 color)
{
    char line[160];
    snprintf(line, sizeof(line), "%s\n", text);
    portTextScale(scale);
    dl = microcode_constructor(dl);
    dl = frontPrintText(dl, &x, &y, (s8 *)line, ptrFontZurichBoldChars, ptrFontZurichBold, color,
        viGetX(), viGetY(), 0, 0);
    portTextScale(1.0f);
    return dl;
}

/* As the debrief's Mission Timer form: MM:SS:hh. */
static void formatFrames(char *out, s32 size, s32 frames)
{
    const s32 seconds = frames / 60;
    snprintf(out, size, "%02d:%02d:%02d", seconds / 60, seconds % 60, ((frames % 60) * 100) / 60);
}

static s32 percentOf(s32 part, s32 whole)
{
    if (whole <= 0) whole = 1;
    return (s32)(((part * 100.0f) / whole) + 0.5f);
}

static void modifiersText(const PortMissionRun *run, s32 record, char *out, s32 size)
{
    out[0] = '\0';
    /* the Headshots Only card's mark already says so */
    if (run->headshotsOnly && record != PORT_MISSION_RECORD_HEADSHOTS) snprintf(out, size, "Headshots Only");
    /* the level's name when the run was made: an old More run still says More */
    if (portReinforcementsRecordName(run->reinforcements) != NULL) {
        const s32 n = (s32)strlen(out);
        snprintf(out + n, size - n, "%s%s reinforcements", n ? ", " : "",
            portReinforcementsRecordName(run->reinforcements));
    }
}

static Gfx *cardHeading(Gfx *dl, s32 lineHeight)
{
    char name[48], heading[80];
    s32 i, width;
    copyLine(name, sizeof(name), get_ptr_difficulty_name(cardDifficulty));
    for (i = 0; name[i]; i++) if (name[i] >= 'a' && name[i] <= 'z') name[i] -= 'a' - 'A';
    snprintf(heading, sizeof(heading), "%s RECORD:", name);
    dl = ink(dl, heading, LEFT_X, 0x8F, 1.0f, PAPER_INK);
    if (cardRecord != PORT_MISSION_RECORD_HEADSHOTS) return dl;
    /* the Headshots Only column's mark and name, as the debrief's badge */
    width = inkWidth(heading, 1.0f);
    dl = portHeadshotsMarkDraw(dl, (f32)(LEFT_X + width + 13), (f32)(0x8F + 6), MARK_RADIUS, MARK_RED);
    (void)lineHeight;
    return ink(dl, "HEADSHOTS ONLY", LEFT_X + width + 24, 0x8F, 1.0f, EMPHASIS_RED);
}

static Gfx *labelled(Gfx *dl, s32 slot, s32 x, s32 y)
{
    char label[48];
    copyLine(label, sizeof(label), titleText(slot));
    return ink(dl, label, x, y, 1.0f, PAPER_INK);
}

static Gfx *hitsRow(Gfx *dl, s32 slot, s32 y, s32 count, s32 allHits)
{
    char value[32];
    dl = labelled(dl, slot, HITS_LABEL_X, y);
    snprintf(value, sizeof(value), "%d (%d%%)", count, percentOf(count, allHits));
    return ink(dl, value, HITS_VALUE_X, y, 1.0f, PAPER_INK);
}

/* Health and Armor in the two rows under Kill total, beside Limb hits and
 * Others. */
static Gfx *vitalsRows(Gfx *dl, s32 health, s32 armor, s32 y2)
{
    char value[16];
    dl = ink(dl, PORT_MISSION_HEALTH_LABEL, LEFT_X, y2 * 2 + 0xF4, 1.0f, PAPER_INK);
    snprintf(value, sizeof(value), "%d%%", portMissionStatsVitalPercent(health));
    dl = ink(dl, value, VALUE_X, y2 * 2 + 0xF4, 1.0f, PAPER_INK);
    dl = ink(dl, PORT_MISSION_ARMOR_LABEL, LEFT_X, y2 * 3 + 0xF4, 1.0f, PAPER_INK);
    snprintf(value, sizeof(value), "%d%%", portMissionStatsVitalPercent(armor));
    return ink(dl, value, VALUE_X, y2 * 3 + 0xF4, 1.0f, PAPER_INK);
}

Gfx *portMissionRecordDebriefVitalsDraw(Gfx *dl, s32 lineHeight)
{
    s32 health = 0, armor = 0;
    if (!ptrFontZurichBoldChars || !ptrFontZurichBold || !portMissionStatsDebriefVitals(&health, &armor)) return dl;
    return vitalsRows(dl, health, armor, lineHeight);
}

#define ACCURACY_Y 0xCC
#define LINE_AFTER_ACCURACY 16   /* past the widest Accuracy value */
#define LINE_VALUE_GAP 6
#define LINE_PAIR_GAP 14

Gfx *portMissionRecordDebriefVitalsLine(Gfx *dl, s32 *rightX)
{
    const char *const labels[2] = { PORT_MISSION_HEALTH_LABEL, PORT_MISSION_ARMOR_LABEL };
    char values[2][16];
    s32 units[2] = { 0, 0 }, widths[4], i, x, start, total;
    f32 scale = 1.0f;
    if (!ptrFontZurichBoldChars || !ptrFontZurichBold || !portMissionStatsDebriefVitals(&units[0], &units[1])) return dl;
    for (i = 0; i < 2; i++) snprintf(values[i], sizeof(values[i]), "%d%%", portMissionStatsVitalPercent(units[i]));
    start = VALUE_X + inkWidth("100.0%", 1.0f) + LINE_AFTER_ACCURACY;
    /* full size when both fit on the paper, else the notes' size */
    for (;;) {
        for (i = 0; i < 2; i++) {
            widths[i * 2] = inkWidth(labels[i], scale);
            widths[i * 2 + 1] = inkWidth(values[i], scale);
        }
        total = widths[0] + widths[1] + widths[2] + widths[3] + LINE_VALUE_GAP * 2 + LINE_PAIR_GAP;
        if (start + total <= PAPER_RIGHT || scale < 1.0f) break;
        scale = NOTE_SCALE;
    }
    x = start;
    for (i = 0; i < 2; i++) {
        const s32 y = ACCURACY_Y + (scale < 1.0f ? 2 : 0);
        dl = ink(dl, labels[i], x, y, scale, PAPER_INK);
        x += widths[i * 2] + LINE_VALUE_GAP;
        dl = ink(dl, values[i], x, y, scale, PAPER_INK);
        x += widths[i * 2 + 1] + LINE_PAIR_GAP;
    }
    *rightX = start + total;
    return dl;
}

static Gfx *cardRun(Gfx *dl, const PortMissionRun *run, s32 y2)
{
    char text[96], weapon[64];
    const s32 allHits = run->head + run->body + run->limb + run->other;
    s32 width;

    dl = labelled(dl, TITLE_STR_105_TIME, LEFT_X, 0xA7);
    formatFrames(text, sizeof(text), run->frames);
    dl = ink(dl, text, VALUE_X, 0xA7, 1.0f, PAPER_INK);
    if (run->date > 0) {
        width = inkWidth(text, 1.0f);
        snprintf(text, sizeof(text), "(%04d-%02d-%02d)", run->date / 10000, (run->date / 100) % 100, run->date % 100);
        dl = ink(dl, text, VALUE_X + width + 20, 0xA7, 1.0f, PAPER_INK);
    }

    modifiersText(run, cardRecord, text, sizeof(text));
    if (text[0]) {
        const f32 scale = VALUE_X + inkWidth(text, 1.0f) > PAPER_RIGHT ? NOTE_SCALE : 1.0f;
        dl = ink(dl, "Modifiers:", LEFT_X, y2 + 0xA9, 1.0f, PAPER_INK);
        dl = ink(dl, text, VALUE_X, y2 + 0xA9 + (scale < 1.0f ? 2 : 0), scale, PAPER_INK);
    }

    dl = labelled(dl, TITLE_STR_106_ACCURACY, LEFT_X, 0xCC);
    snprintf(text, sizeof(text), "%.1f%%", run->shots > 0 ? (run->hits * 100.0f) / run->shots : 0.0f);
    dl = ink(dl, text, VALUE_X, 0xCC, 1.0f, PAPER_INK);

    dl = labelled(dl, TITLE_STR_107_WEAPONOFCHOICE, LEFT_X, 0xDC);
    copyLine(weapon, sizeof(weapon), (const char *)get_ptr_long_watch_text_for_item(run->weaponRight));
    if (run->weaponRight > 0 && run->weaponLeft == run->weaponRight) {
        const s32 n = (s32)strlen(weapon);
        snprintf(weapon + n, sizeof(weapon) - n, " x 2");
    }
    dl = ink(dl, weapon, WEAPON_X, 0xDC, 1.0f, PAPER_INK);

    dl = labelled(dl, TITLE_STR_108_SHOTTOTAL, LEFT_X, 0xF4);
    snprintf(text, sizeof(text), "%d", run->shots);
    dl = ink(dl, text, VALUE_X, 0xF4, 1.0f, PAPER_INK);
    dl = labelled(dl, TITLE_STR_113_KILLTOTAL, LEFT_X, y2 + 0xF4);
    snprintf(text, sizeof(text), "%d", run->kills);
    dl = ink(dl, text, VALUE_X, y2 + 0xF4, 1.0f, PAPER_INK);
    /* a record from before these were kept has none to show */
    if (portMissionStatsRunHasVitals(run)) dl = vitalsRows(dl, run->health, run->armor, y2);

    dl = hitsRow(dl, TITLE_STR_109_HEADHITS, 0xF4, run->head, allHits);
    dl = hitsRow(dl, TITLE_STR_110_BODYHITS, y2 + 0xF4, run->body, allHits);
    dl = hitsRow(dl, TITLE_STR_111_LIMBHITS, y2 * 2 + 0xF4, run->limb, allHits);
    return hitsRow(dl, TITLE_STR_112_OTHER, y2 * 3 + 0xF4, run->other, allHits);
}

/* A best time with no run behind it: set before the records were kept. */
static Gfx *cardTimeOnly(Gfx *dl, s32 seconds, s32 untimed)
{
    char text[32];
    dl = labelled(dl, TITLE_STR_105_TIME, LEFT_X, 0xA7);
    snprintf(text, sizeof(text), "%02d:%02d%s", seconds / 60, seconds % 60, untimed ? "+" : "");
    dl = ink(dl, text, VALUE_X, 0xA7, 1.0f, PAPER_INK);
    dl = ink(dl, "No run details: this best time was set", LEFT_X, 0xCC, NOTE_SCALE, PAPER_INK);
    return ink(dl, "before this build kept mission records.", LEFT_X, 0xCC + 12, NOTE_SCALE, PAPER_INK);
}

/* The counts behind the card: the level's own for a Relentless time. */
static const PortMissionCounts *cardModeCounts(s32 mode)
{
    if (cardLevel != PORT_REINFORCEMENTS_ORIGINAL)
        return portReinforcementRecordsCounts(cardFolder, cardMission, cardDifficulty, cardLevel, mode);
    return portMissionStatsCounts(cardFolder, cardMission, cardDifficulty, mode);
}

static Gfx *cardCounts(Gfx *dl, s32 y)
{
    PortMissionCounts sum;
    const PortMissionCounts *hs = cardModeCounts(PORT_MISSION_MODE_HEADSHOTS);
    char text[128];
    sum = *hs;
    if (cardRecord != PORT_MISSION_RECORD_HEADSHOTS) {
        /* the stock best counts every run */
        const PortMissionCounts *normal = cardModeCounts(PORT_MISSION_MODE_NORMAL);
        sum.attempts += normal->attempts;
        sum.completions += normal->completions;
        sum.deaths += normal->deaths;
        sum.kills += normal->kills;
    }
    if (sum.attempts <= 0) return dl;
    snprintf(text, sizeof(text), "Runs: %d    Completed: %d    Died: %d    Kills over all runs: %d",
        sum.attempts, sum.completions, sum.deaths, sum.kills);
    return ink(dl, text, LEFT_X, y, NOTE_SCALE, PAPER_INK);
}

Gfx *portMissionRecordCardDraw(Gfx *dl)
{
    s32 y2 = 0, x2 = 0;
    if (!cardOpen || !ptrFontZurichBoldChars || !ptrFontZurichBold) return dl;
    /* the debrief's line pitch: its STATISTICS heading's height */
    textMeasure(&y2, &x2, (char *)titleText(TITLE_STR_104_STATS), ptrFontZurichBoldChars, ptrFontZurichBold, 0);
    dl = cardHeading(dl, y2);
    if (cardLevel != PORT_REINFORCEMENTS_ORIGINAL) {
        /* a level's time is always its run (FORK-115) */
        dl = cardRun(dl, portReinforcementRecordsRecord(cardFolder, cardMission, cardDifficulty, cardLevel, cardRecord), y2);
    } else if (portMissionStatsRecordBacksShown(cardFolder, cardMission, cardDifficulty, cardRecord)) {
        dl = cardRun(dl, portMissionStatsRecord(cardFolder, cardMission, cardDifficulty, cardRecord), y2);
    } else {
        const s32 seconds = cardRecord == PORT_MISSION_RECORD_HEADSHOTS
            ? portHeadshotsRecordGet(cardFolder, cardMission, cardDifficulty)
            : portMissionStatsShownSeconds(cardFolder, cardMission, cardDifficulty);
        /* UPS-002: headshots.ini keeps the stock cap; the save's mark follows the save in use */
        if (cardRecord == PORT_MISSION_RECORD_HEADSHOTS) {
            dl = cardTimeOnly(dl, seconds, seconds >= PORT_MISSION_STATS_UNTIMED);
        } else {
            dl = cardTimeOnly(dl, portMissionStatsPrintSeconds(seconds), portMissionStatsIsUntimed(seconds));
        }
    }
    return cardCounts(dl, y2 * 4 + 0xF4 + 4);
}

/* +M:SS:hh, or +M:SS when the best was whole seconds. */
static void formatDelta(char *out, s32 size, s32 frames, s32 whole)
{
    const char sign = frames < 0 ? '-' : '+';
    const s32 magnitude = frames < 0 ? -frames : frames;
    const s32 seconds = magnitude / 60;
    if (whole) snprintf(out, size, "%c%d:%02d", sign, seconds / 60, seconds % 60);
    else snprintf(out, size, "%c%d:%02d:%02d", sign, seconds / 60, seconds % 60, ((magnitude % 60) * 100) / 60);
}

/* The note's text: with the time when wide is set. */
static void noteText(const PortMissionDebriefNote *note, s32 wide, char *out, s32 size)
{
    char delta[24];
    delta[0] = ' ';
    if (note->hadPrevious) formatDelta(delta, sizeof(delta), note->deltaFrames, note->deltaWhole);
    if (note->newBest) snprintf(out, size, note->hadPrevious && wide ? "NEW RECORD %s" : "NEW RECORD", delta);
    else snprintf(out, size, wide ? "%s OFF BEST" : "%s", delta);
}

Gfx *portMissionRecordDebriefDraw(Gfx *dl, s32 headingRightX, s32 y)
{
    static const f32 scales[] = { NOTE_SCALE, 0.7f, 0.6f };
    const PortMissionDebriefNote *note = portMissionStatsDebriefNote();
    char text[64];
    s32 left = headingRightX, wide, i;
    if (!note->valid || !ptrFontZurichBoldChars || !ptrFontZurichBold) return dl;
    /* clear of the Headshots Only badge (port_headshots_menu.c: its text
     * starts 24 past the heading) */
    if (portHeadshotsOnlyStageOn()) left += 24 + inkWidth("HEADSHOTS ONLY", 1.0f);
    left += 8;
    /* the whole note at the largest size that fits, then the short one */
    for (wide = 1; wide >= 0; wide--) {
        noteText(note, wide, text, sizeof(text));
        for (i = 0; i < (s32)(sizeof(scales) / sizeof(scales[0])); i++) {
            const s32 width = inkWidth(text, scales[i]);
            if (PAPER_RIGHT - width >= left || (!wide && i == 2)) {
                return ink(dl, text, PAPER_RIGHT - width, y + (s32)((1.0f - scales[i]) * 10.0f), scales[i],
                    note->newBest ? EMPHASIS_RED : PAPER_INK);
            }
        }
    }
    return dl;
}
