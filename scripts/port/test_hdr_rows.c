/* Which builds show the HDR rows (FORK-082; MAC-007, TV-006): compiled, never
 * run, by scripts/port/test_macos_host.sh, once as each Apple build compiles
 * port_graphics_render.h, with what that build must show. A row a build
 * cannot honour must not be in its menus, and one it can must be. HDR Output
 * starts on wherever its row is (owner decisions, 2026-12-19 and 2026-12-20). */
#include "port_graphics_render.h"

_Static_assert(PORT_HDR_OUTPUT_AVAILABLE == EXPECT_OUTPUT, "HDR Output's row");
_Static_assert(PORT_HDR_NITS_AVAILABLE == EXPECT_NITS, "HDR Peak Brightness and HDR Paper White, Windows' rows");
_Static_assert(PORT_HDR_BRIGHTNESS_AVAILABLE == EXPECT_BRIGHTNESS, "HDR Brightness' row");
_Static_assert(PORT_HDR_OUTPUT_DEFAULT == EXPECT_DEFAULT, "HDR Output in a new install");
