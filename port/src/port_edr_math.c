/* HDR Brightness' sums (FORK-082): how a screen's headroom above white is
 * shared between the whole picture and the highlights above it. Asks the
 * system nothing, so the Mac (MAC-007) and the Apple TV (TV-006) share it;
 * port/include/port_macos.h has the contracts and
 * scripts/port/test_macos_host.sh (test_macos_edr.c) the tests. CMake
 * compiles this file only for a macOS or tvOS video build, with -Wall
 * -Wextra -Werror. Until TV-006 these were in port_macos_edr.c, word for
 * word. */
#include "port_macos.h"

double portMacEdrPeak(double current)
{
    /* written so that a NaN, which compares false, also gives 1 */
    return (current > 1.0) ? current : 1.0;
}

double portMacEdrPictureScale(double current, int percent)
{
    const double headroom = portMacEdrPeak(current);

    /* the ends without pow, so 0% is exactly the picture from before */
    if (percent <= 0)
    {
        return 1.0;
    }
    if (percent >= 100)
    {
        return headroom;
    }
    /* the builtin: <math.h> in the game's build is the N64 one, which declares no pow here */
    return __builtin_pow(headroom, percent / 100.0);
}

double portMacEdrGradePeak(double current, int percent)
{
    return portMacEdrPeak(current) / portMacEdrPictureScale(current, percent);
}
