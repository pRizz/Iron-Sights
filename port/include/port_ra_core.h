#ifndef PORT_RA_CORE_H
#define PORT_RA_CORE_H

/* RetroAchievements: the rules that need no game, file or network (FORK-136,
 * scripts/port/retro_achievements_plan.md). port_ra_client.c is the shell
 * around them. Plain C types only, so the ROM-free harness
 * (scripts/port/test_ra_client.sh) compiles this file by itself. */

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

/* RetroAchievements' own limits are shorter; these bound the login file. */
#define PORT_RA_USERNAME_MAX 64
#define PORT_RA_TOKEN_MAX 128
#define PORT_RA_USER_AGENT_MAX 160

/* What the login file holds: the username and the token the server gave for
 * it. Never the password. */
typedef struct PortRaLogin {
    char username[PORT_RA_USERNAME_MAX];
    char token[PORT_RA_TOKEN_MAX];
} PortRaLogin;

/* The User-Agent every request carries, in RetroAchievements' form for a
 * port, "IronSights/934-g9016d9a6f (Windows) rcheevos/12.5": the client's
 * name, the build number (which only grows) with the commit, the operating
 * system alone in the parentheses, then rcheevos' own clause.
 * maybe_commit and maybe_clause may be NULL or empty. Returns 1 when it fits
 * and holds no character a header may not (0 leaves out ""). */
int portRaUserAgent(char *out, size_t size, int build_number, const char *maybe_commit, const char *os,
                    const char *maybe_clause);

/* 1 when name can be a username in the login file and on a request: 1 to 63
 * printable ASCII characters, none of them a space, '=', '#' or a control. */
int portRaUsernameValid(const char *name);
/* The same for a token: 1 to 127 characters. */
int portRaTokenValid(const char *token);

/* Reads the login file's text ("username=..." and "token=..." lines; '#'
 * starts a comment; other keys are ignored). Returns 1 and fills out only
 * when both are present and valid; out is cleared otherwise. */
int portRaLoginParse(const char *text, PortRaLogin *out);
/* Writes the login file's text. Returns its length, or 0 when login is not
 * valid or does not fit. */
size_t portRaLoginFormat(const PortRaLogin *login, char *out, size_t size);

/* Whether a run is someone playing: 0 when the environment marks a harness,
 * benchmark, audit or recorded-input run, which must never reach
 * RetroAchievements. get is getenv, or a test's stand-in. */
int portRaRunIsPlayers(const char *(*get)(const char *name));

/* The N64 address of what a read of bytes bytes at RetroAchievements'
 * address reads. RetroAchievements sees the console's RAM from 0, as
 * little-endian 32-bit words of the big-endian original: a 32-bit read is at
 * the same offset, a 16-bit one at the offset with bit 1 flipped, an 8-bit
 * one with bits 0 and 1 flipped. Any other size is given the address of its
 * first byte's word. */
unsigned int portRaN64Address(unsigned int ra_address, unsigned int bytes);

#ifdef __cplusplus
}
#endif

#endif
