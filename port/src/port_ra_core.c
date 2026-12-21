/* RetroAchievements: the rules that need no game, file or network
 * (port_ra_core.h, FORK-136). */
#include "port_ra_core.h"

#include <stdio.h>
#include <string.h>

/* The game's own <string.h> gives strchr and strlen unsigned char
 * arguments, so this file, which the game and the harness both compile, has
 * its own. */
static int raHas(const char *text, char c)
{
    for (; *text != '\0'; text++) {
        if (*text == c) {
            return 1;
        }
    }
    return 0;
}

static size_t raLen(const char *text)
{
    size_t n = 0;

    while (text[n] != '\0') {
        n++;
    }
    return n;
}

/* 1 when every character of text is printable ASCII and none is in
 * refused, and its length is 1 to max - 1. */
static int raTextValid(const char *text, size_t max, const char *refused)
{
    size_t i;

    if (text == NULL || text[0] == '\0') {
        return 0;
    }
    for (i = 0; text[i] != '\0'; i++) {
        const unsigned char c = (unsigned char) text[i];

        if (i + 1 >= max || c <= 0x20 || c >= 0x7f || raHas(refused, (char) c)) {
            return 0;
        }
    }
    return 1;
}

int portRaUsernameValid(const char *name)
{
    return raTextValid(name, PORT_RA_USERNAME_MAX, "=#");
}

int portRaTokenValid(const char *token)
{
    return raTextValid(token, PORT_RA_TOKEN_MAX, "=#");
}

int portRaUserAgent(char *out, size_t size, int build_number, const char *maybe_commit, const char *os,
                    const char *maybe_clause)
{
    char version[48];
    int n;
    size_t i;

    if (out == NULL || size == 0) {
        return 0;
    }
    out[0] = '\0';
    /* the parentheses are the operating system's alone, and a name with one
     * of its own would end them early */
    if (build_number < 0 || os == NULL || os[0] == '\0' || raHas(os, '(') || raHas(os, ')') || raHas(os, '/')) {
        return 0;
    }
    if (maybe_commit != NULL && maybe_commit[0] != '\0') {
        n = snprintf(version, sizeof(version), "%d-g%s", build_number, maybe_commit);
    } else {
        n = snprintf(version, sizeof(version), "%d", build_number);
    }
    if (n < 0 || (size_t) n >= sizeof(version) || raHas(version, ' ') || raHas(version, '/')) {
        return 0;
    }
    if (maybe_clause != NULL && maybe_clause[0] != '\0') {
        n = snprintf(out, size, "IronSights/%s (%s) %s", version, os, maybe_clause);
    } else {
        n = snprintf(out, size, "IronSights/%s (%s)", version, os);
    }
    if (n < 0 || (size_t) n >= size) {
        out[0] = '\0';
        return 0;
    }
    for (i = 0; out[i] != '\0'; i++) {
        const unsigned char c = (unsigned char) out[i];

        if (c < 0x20 || c >= 0x7f) {
            out[0] = '\0';
            return 0;
        }
    }
    return 1;
}

/* Copies the value of a "key=value" line into out when the line is key's;
 * trailing blanks and the line end are dropped. */
static void raLineValue(const char *line, size_t len, const char *key, char *out, size_t size)
{
    const size_t keylen = raLen(key);
    size_t n;

    if (len <= keylen || memcmp(line, key, keylen) != 0 || line[keylen] != '=') {
        return;
    }
    line += keylen + 1;
    n = len - keylen - 1;
    while (n > 0 && (line[n - 1] == ' ' || line[n - 1] == '\t' || line[n - 1] == '\r')) {
        n--;
    }
    if (n >= size) {
        out[0] = '\0'; /* too long to be one of ours */
        return;
    }
    memcpy(out, line, n);
    out[n] = '\0';
}

int portRaLoginParse(const char *text, PortRaLogin *out)
{
    const char *line = text;

    if (out == NULL) {
        return 0;
    }
    memset(out, 0, sizeof(*out));
    if (text == NULL) {
        return 0;
    }
    while (*line != '\0') {
        const char *end = NULL;
        size_t len = 0;

        while (line[len] != '\0' && line[len] != '\n') {
            len++;
        }
        if (line[len] == '\n') {
            end = line + len;
        }

        if (len > 0 && line[0] != '#') {
            raLineValue(line, len, "username", out->username, sizeof(out->username));
            raLineValue(line, len, "token", out->token, sizeof(out->token));
        }
        if (end == NULL) {
            break;
        }
        line = end + 1;
    }
    if (!portRaUsernameValid(out->username) || !portRaTokenValid(out->token)) {
        memset(out, 0, sizeof(*out));
        return 0;
    }
    return 1;
}

size_t portRaLoginFormat(const PortRaLogin *login, char *out, size_t size)
{
    int n;

    if (login == NULL || out == NULL || size == 0) {
        return 0;
    }
    out[0] = '\0';
    if (!portRaUsernameValid(login->username) || !portRaTokenValid(login->token)) {
        return 0;
    }
    n = snprintf(out, size,
                 "# RetroAchievements login for Iron Sights.\n"
                 "# The token signs this game in as you: keep this file private.\n"
                 "# Delete the file, or use Log Out, to sign out.\n"
                 "username=%s\n"
                 "token=%s\n",
                 login->username, login->token);
    if (n < 0 || (size_t) n >= size) {
        out[0] = '\0';
        return 0;
    }
    return (size_t) n;
}

int portRaRunIsPlayers(const char *(*get)(const char *name))
{
    /* Each of these marks a run that something other than a player drives:
     * a frame-limited audit or capture, a benchmark, a soak, recorded or
     * generated input, or a comparison harness. */
    static const char *const automated[] = {
        "GE_FRAMES",    "GE_WINDOW_HIDDEN", "GE_BENCH",     "GE_SOAK",     "GE_INPUTPLAY", "GE_INPUTREC",
        "GE_AUTOSTART", "GE_AUTOFIRE",      "GE_AUTOLOOK",  "GE_AUTOSTICK", "GE_AUTOBTN",  "GE_SHOT",
        "GE_DEMO",      "GE_PLAY",          "GE_LOCKSTEP",  "GE_SIMTRACE",  "GE_DRIVE",    "GE_MPDRIVE",
        "GE_NOINPUT",   "GE_NOUPDATE",
    };
    size_t i;

    if (get == NULL) {
        return 0;
    }
    for (i = 0; i < sizeof(automated) / sizeof(automated[0]); i++) {
        if (get(automated[i]) != NULL) {
            return 0;
        }
    }
    return 1;
}

unsigned int portRaN64Address(unsigned int ra_address, unsigned int bytes)
{
    const unsigned int base = 0x80000000u;

    switch (bytes) {
    case 1:
        return base | (ra_address ^ 3u);
    case 2:
        return base | (ra_address ^ 2u);
    case 4:
        return base | ra_address;
    default:
        return base | (ra_address & ~3u);
    }
}
