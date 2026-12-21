/* RetroAchievements: the reads this build could not answer, and the file
 * `ra report` writes (FORK-136, RA-002; port/src/port_ra_report.c). */
#ifndef PORT_RA_REPORT_H
#define PORT_RA_REPORT_H

#include <stdint.h>

struct rc_client_t;

/* A read of num_bytes at RetroAchievements' address got no answer. */
void portRaReportNote(uint32_t address, uint32_t num_bytes);

/* A game is being loaded: forget the last one's reads. */
void portRaReportReset(void);

/* Writes portRaReportPath()'s file for the game client has loaded and says
 * so in the console. The file stays on the player's machine. */
void portRaReportWrite(struct rc_client_t *client, const char *user_agent, const char *rom_hash);

#endif
