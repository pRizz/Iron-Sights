/* Look Sensitivity and ADS Sensitivity (FORK-126): the multiplier each
 * stick's axis takes. ROM-free; run by test_stick_scale.sh. */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

#include "port_stick_scale.h"

static int sFailures;

static void expectScale(const char *what, float got, float want)
{
    if (fabsf(got - want) > 1e-6f)
    {
        printf("FAIL %s: got %g, want %g\n", what, (double) got, (double) want);
        sFailures++;
    }
}

static void testMoveStickIgnoresLookAndAds(void)
{
    // Arrange
    const float stick = 1.5f, look = 0.4f, ads = 0.5f;

    // Act
    const float aiming = portStickScaleFor(stick, look, ads, 0, 1);
    const float hip = portStickScaleFor(stick, look, ads, 0, 0);

    // Assert
    expectScale("Move stick while aiming", aiming, 1.5f);
    expectScale("Move stick at the hip", hip, 1.5f);
}

static void testLookStickTakesLookSensitivity(void)
{
    // Arrange
    const float stick = 1.5f, look = 0.4f, ads = 0.5f;

    // Act
    const float got = portStickScaleFor(stick, look, ads, 1, 0);

    // Assert
    expectScale("Look stick at the hip", got, 0.6f);
}

static void testAimingStacksAdsSensitivity(void)
{
    // Arrange
    const float stick = 1.5f, look = 0.4f, ads = 0.5f;

    // Act
    const float got = portStickScaleFor(stick, look, ads, 1, 1);

    // Assert
    expectScale("Look stick while aiming", got, 0.3f);
}

static void testDefaultsLeaveStickScaleAlone(void)
{
    // Arrange
    const float stick = 0.7f;

    // Act
    const float hip = portStickScaleFor(stick, 1.0f, 1.0f, 1, 0);
    const float aiming = portStickScaleFor(stick, 1.0f, 1.0f, 1, 1);

    // Assert
    expectScale("defaults at the hip", hip, 0.7f);
    expectScale("defaults while aiming", aiming, 0.7f);
}

static void testNonPositiveValuesReadAsOne(void)
{
    // Arrange
    const float stick = 1.0f;

    // Act
    const float zero = portStickScaleFor(stick, 0.0f, 0.0f, 1, 1);
    const float negative = portStickScaleFor(stick, -2.0f, -1.0f, 1, 1);

    // Assert
    expectScale("zero Look and ADS", zero, 1.0f);
    expectScale("negative Look and ADS", negative, 1.0f);
}

int main(void)
{
    testMoveStickIgnoresLookAndAds();
    testLookStickTakesLookSensitivity();
    testAimingStacksAdsSensitivity();
    testDefaultsLeaveStickScaleAlone();
    testNonPositiveValuesReadAsOne();
    return (sFailures == 0) ? EXIT_SUCCESS : EXIT_FAILURE;
}
