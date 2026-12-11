/* Rumble Lab (FORK-129): the lab core. ROM-free; run by test_rumble_lab.sh
 * as a lab build (GE_RUMBLE_LAB), so portReloadFeelFigures is the lab's. */
#include <stdio.h>
#include <string.h>

#include "../../port/src/port_trigger_feel.c"
#include "../../tools/rumble_lab/rumble_lab_core.c"

static int sFailures;

#define EXPECT(cond)                                                         \
    do                                                                       \
    {                                                                        \
        if (!(cond))                                                         \
        {                                                                    \
            printf("FAIL %s:%d: %s\n", __func__, __LINE__, #cond);           \
            sFailures++;                                                     \
        }                                                                    \
    } while (0)

#define RATE 48000u
#define CLICK_US 10000000ull

/* A chunk of `ms` milliseconds of silence with one loud sample at `loudMs`
 * (or none when negative). */
static void feed(uint64_t mixUs, int32_t ms, int32_t loudMs, uint32_t queued)
{
    static int16_t buf[2 * RATE];
    const uint32_t frames = (uint32_t) ms * RATE / 1000u;
    memset(buf, 0, sizeof buf);
    if (loudMs >= 0) buf[2 * ((uint32_t) loudMs * RATE / 1000u)] = 20000;
    portRumbleLabAudio(buf, frames, RATE, mixUs, queued);
}

static int32_t loudestMs(const PortRumbleLabStrip *strip)
{
    int32_t best = -1000, level = 0;
    for (int32_t i = 0; i < PORT_RUMBLE_LAB_STRIP_MS; i++)
    {
        if (strip->peak[i] > level)
        {
            level = strip->peak[i];
            best = i - PORT_RUMBLE_LAB_STRIP_BEFORE_MS;
        }
    }
    return best;
}

/* The game's mixer: 368 frames at 22,050 Hz a field, one field every
 * 1/60 s; a loud sample at `loudFrame` (or none when negative). */
#define GAME_RATE 22050u
#define GAME_CHUNK 368u
static void feedGame(uint64_t mixUs, int32_t loudFrame, uint32_t queued)
{
    static int16_t buf[2 * GAME_CHUNK];
    memset(buf, 0, sizeof buf);
    if (loudFrame >= 0) buf[2 * loudFrame] = 20000;
    portRumbleLabAudio(buf, GAME_CHUNK, GAME_RATE, mixUs, queued);
}

static void test_defaults_are_shipped(void)
{
    // Arrange
    portRumbleLabReset();

    // Act
    const PortReloadFeelFigures *f = portReloadFeelFigures();

    // Assert
    EXPECT(memcmp(f, &g_PortReloadFeelShipped, sizeof *f) == 0);
    EXPECT(portRumbleLabGet(PORT_RUMBLE_LAB_FIRST_MS) == 160);
}

static void test_set_clamps(void)
{
    // Arrange
    portRumbleLabReset();

    // Act
    portRumbleLabSet(PORT_RUMBLE_LAB_FIRST_MS, -5);
    portRumbleLabSet(PORT_RUMBLE_LAB_SECOND_MS, 5000);
    portRumbleLabSet(PORT_RUMBLE_LAB_FIRST_LEN, 0);
    portRumbleLabSet(PORT_RUMBLE_LAB_SECOND_LEN, 900);
    portRumbleLabSet(PORT_RUMBLE_LAB_THUD_LOW, 70000);
    portRumbleLabSet(PORT_RUMBLE_LAB_TICK_STRENGTH, 0);
    portRumbleLabSet(PORT_RUMBLE_LAB_TICK_HZ, 99);
    portRumbleLabSet(PORT_RUMBLE_LAB_TICK_ON, 7);

    // Assert
    EXPECT(portRumbleLabGet(PORT_RUMBLE_LAB_FIRST_MS) == 0);
    EXPECT(portRumbleLabGet(PORT_RUMBLE_LAB_SECOND_MS) == 1000);
    EXPECT(portRumbleLabGet(PORT_RUMBLE_LAB_FIRST_LEN) == 10);
    EXPECT(portRumbleLabGet(PORT_RUMBLE_LAB_SECOND_LEN) == 500);
    EXPECT(portRumbleLabGet(PORT_RUMBLE_LAB_THUD_LOW) == 65535);
    EXPECT(portRumbleLabGet(PORT_RUMBLE_LAB_TICK_STRENGTH) == 1);
    EXPECT(portRumbleLabGet(PORT_RUMBLE_LAB_TICK_HZ) == 40);
    EXPECT(portRumbleLabGet(PORT_RUMBLE_LAB_TICK_ON) == 1);
    EXPECT(portReloadFeelFigures()->secondMs == 1000);
}

static void test_format_line(void)
{
    // Arrange
    char line[256];
    portRumbleLabReset();

    // Act
    portRumbleLabFormat(line, sizeof line);

    // Assert
    EXPECT(strcmp(line, "reload_feel first_ms=160 first_len=80 second_ms=520 "
                        "second_len=80 thud_low=36864 thud_high=12288 "
                        "tick_strength=8 tick_hz=30 thud=1 tick=1") == 0);
}

static void test_chunk_lands_in_order(void)
{
    // Arrange
    PortRumbleLabStrip strip;
    portRumbleLabReset();
    portRumbleLabClick(CLICK_US);

    // Act
    feed(CLICK_US, 16, 10, 0);

    // Assert
    EXPECT(portRumbleLabStrip(&strip, 0) == 1);
    EXPECT(loudestMs(&strip) == 10);
}

static void test_burst_continues_stream(void)
{
    // Arrange: two chunks mixed at the same instant.
    PortRumbleLabStrip strip;
    portRumbleLabReset();
    portRumbleLabClick(CLICK_US);
    feed(CLICK_US, 16, -1, 0);

    // Act
    feed(CLICK_US, 16, 4, 0);

    // Assert: the second chunk follows the first.
    portRumbleLabStrip(&strip, 0);
    EXPECT(loudestMs(&strip) == 20);
}

static void test_gap_restarts_stream(void)
{
    // Arrange
    PortRumbleLabStrip strip;
    portRumbleLabReset();
    portRumbleLabClick(CLICK_US);
    feed(CLICK_US, 16, -1, 0);

    // Act: the next chunk is mixed 100 ms after the first ended.
    feed(CLICK_US + 116000u, 16, 2, 0);

    // Assert
    portRumbleLabStrip(&strip, 0);
    EXPECT(loudestMs(&strip) == 118);
}

static void test_queue_shift(void)
{
    // Arrange: 480 frames at 48 kHz still to play when the click's
    // sound is mixed.
    PortRumbleLabStrip plain, shifted;
    portRumbleLabReset();
    portRumbleLabClick(CLICK_US);
    feed(CLICK_US, 16, 3, 480);

    // Act
    portRumbleLabStrip(&plain, 0);
    portRumbleLabStrip(&shifted, 1);

    // Assert
    EXPECT(loudestMs(&plain) == 3);
    EXPECT(loudestMs(&shifted) == 13);
    EXPECT(shifted.queueMsAtClick == 10);
}

static void test_steady_chunks_after_a_burst_land_at_their_mix_time(void)
{
    // Arrange: a burst fills the queue, then one chunk a field.
    PortRumbleLabStrip strip;
    portRumbleLabReset();
    for (int i = 0; i < 6; i++) feedGame(CLICK_US - 1000000u, -1, 0);
    uint64_t at = CLICK_US - 1000000u;
    while (at + 16667u < CLICK_US) { at += 16667u; feedGame(at, -1, 6u * GAME_CHUNK); }
    portRumbleLabClick(CLICK_US);

    // Act: the click's sound is mixed 5 ms after the click.
    feedGame(CLICK_US + 5000u, 0, 6u * GAME_CHUNK);

    // Assert
    portRumbleLabStrip(&strip, 0);
    EXPECT(loudestMs(&strip) == 5);
}

static void test_strip_keeps_the_sound_after_later_audio(void)
{
    // Arrange
    PortRumbleLabStrip strip;
    portRumbleLabReset();
    portRumbleLabClick(CLICK_US);
    feedGame(CLICK_US + 10000u, 0, 0);

    // Act: three more seconds of play.
    for (uint64_t at = CLICK_US + 26667u; at < CLICK_US + 3000000u; at += 16667u) feedGame(at, -1, 0);

    // Assert
    portRumbleLabStrip(&strip, 0);
    EXPECT(loudestMs(&strip) == 10);
}

static void test_strip_keeps_the_sound_before_the_click(void)
{
    // Arrange: sound 20 ms before the click.
    PortRumbleLabStrip strip;
    portRumbleLabReset();
    feedGame(CLICK_US - 20000u, 0, 0);

    // Act
    portRumbleLabClick(CLICK_US);

    // Assert
    portRumbleLabStrip(&strip, 0);
    EXPECT(loudestMs(&strip) == -20);
}

static void test_pulse_end_sets_its_length(void)
{
    // Arrange
    PortRumbleLabStrip strip;
    portRumbleLabReset();
    portRumbleLabClick(CLICK_US);
    portRumbleLabPulse(1, 1, CLICK_US + 177000u, 80);

    // Act: the tick stopped at the first poll after its window.
    portRumbleLabPulseEnd(1, CLICK_US + 263000u);

    // Assert
    portRumbleLabStrip(&strip, 0);
    EXPECT(strip.pulses[0].lenMs == 86);
}

static void test_pulses_relative_to_click(void)
{
    // Arrange
    PortRumbleLabStrip strip;
    portRumbleLabReset();
    portRumbleLabClick(CLICK_US);

    // Act
    portRumbleLabPickup(CLICK_US + 17000u);
    portRumbleLabPulse(0, 1, CLICK_US + 177000u, 80);
    portRumbleLabPulse(1, 2, CLICK_US + 537000u, 60);

    // Assert
    portRumbleLabStrip(&strip, 0);
    EXPECT(strip.pickupMs == 17);
    EXPECT(strip.pulseCount == 2);
    EXPECT(strip.pulses[0].row == 0 && strip.pulses[0].pulse == 1);
    EXPECT(strip.pulses[0].startMs == 177 && strip.pulses[0].lenMs == 80);
    EXPECT(strip.pulses[1].row == 1 && strip.pulses[1].startMs == 537);
}

static void test_pickup_keeps_first(void)
{
    // Arrange: the thud and the tick each take the same click.
    PortRumbleLabStrip strip;
    portRumbleLabReset();
    portRumbleLabClick(CLICK_US);

    // Act
    portRumbleLabPickup(CLICK_US + 17000u);
    portRumbleLabPickup(CLICK_US + 33000u);

    // Assert
    portRumbleLabStrip(&strip, 0);
    EXPECT(strip.pickupMs == 17);
}

static void test_new_click_restarts_strip(void)
{
    // Arrange
    PortRumbleLabStrip strip;
    portRumbleLabReset();
    portRumbleLabClick(CLICK_US);
    portRumbleLabPickup(CLICK_US + 17000u);
    portRumbleLabPulse(0, 1, CLICK_US + 177000u, 80);

    // Act
    portRumbleLabClick(CLICK_US + 300000u);

    // Assert
    portRumbleLabStrip(&strip, 0);
    EXPECT(strip.pulseCount == 0);
    EXPECT(strip.pickupMs == PORT_RUMBLE_LAB_NO_PICKUP);
}

static void test_no_strip_before_click(void)
{
    // Arrange
    PortRumbleLabStrip strip;
    portRumbleLabReset();

    // Act / Assert
    EXPECT(portRumbleLabStrip(&strip, 0) == 0);
}

int main(void)
{
    test_defaults_are_shipped();
    test_set_clamps();
    test_format_line();
    test_chunk_lands_in_order();
    test_burst_continues_stream();
    test_gap_restarts_stream();
    test_queue_shift();
    test_steady_chunks_after_a_burst_land_at_their_mix_time();
    test_strip_keeps_the_sound_after_later_audio();
    test_strip_keeps_the_sound_before_the_click();
    test_pulse_end_sets_its_length();
    test_pulses_relative_to_click();
    test_pickup_keeps_first();
    test_new_click_restarts_strip();
    test_no_strip_before_click();
    if (sFailures != 0)
    {
        printf("test_rumble_lab: %d failure(s)\n", sFailures);
        return 1;
    }
    return 0;
}
