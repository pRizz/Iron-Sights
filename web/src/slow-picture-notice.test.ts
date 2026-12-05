import { expect, test } from 'bun:test';
import { createSlowPictureNotice, type PaceReading } from './slow-picture-notice';

// Plays `seconds` of one-second windows at a frame rate and a share of the
// time spent waiting for the page, sampling each animation frame.
function player(onSlow: () => void) {
    const sample = createSlowPictureNotice(onSlow);
    const reading: PaceReading = { frames: 0, waitedMs: 0, toneMapping: true };
    let now = 0;
    let reads = 0;
    const read = () => {
        reads++;
        return { ...reading };
    };
    return {
        reading,
        reads: () => reads,
        play(seconds: number, framesPerSecond: number, waitShare: number, active = true) {
            for (let step = 0; step < seconds * 60; step++) {
                now += 1000 / 60;
                reading.frames += framesPerSecond / 60;
                reading.waitedMs += (waitShare * 1000) / 60;
                sample(now, active, read);
            }
        },
        skip(milliseconds: number) {
            now += milliseconds;
        },
    };
}

test('five slow seconds waiting for the page warn once', () => {
    let warnings = 0;
    const game = player(() => warnings++);
    game.play(4.5, 25, 0.5);
    expect(warnings).toBe(0);
    game.play(1, 25, 0.5);
    expect(warnings).toBe(1);
    game.play(30, 25, 0.5);
    expect(warnings).toBe(1);
});

test('a full frame rate does not warn, whatever it waits', () => {
    let warnings = 0;
    const game = player(() => warnings++);
    game.play(30, 60, 0.4);
    expect(warnings).toBe(0);
});

test('a game slow by its own work does not warn', () => {
    let warnings = 0;
    const game = player(() => warnings++);
    game.play(30, 25, 0.05);
    expect(warnings).toBe(0);
});

test('Tone Mapping off does not warn, and turning it on starts the count', () => {
    let warnings = 0;
    const game = player(() => warnings++);
    game.reading.toneMapping = false;
    game.play(30, 25, 0.5);
    expect(warnings).toBe(0);
    game.reading.toneMapping = true;
    game.play(4, 25, 0.5);
    expect(warnings).toBe(0);
    game.play(3, 25, 0.5);
    expect(warnings).toBe(1);
});

test('a good second or a pause starts the count again', () => {
    let warnings = 0;
    const game = player(() => warnings++);
    game.play(4.5, 25, 0.5);
    game.play(1.5, 60, 0.1);
    game.play(4.5, 25, 0.5);
    expect(warnings).toBe(0);
    game.play(1, 25, 0.5, false);
    game.play(4.5, 25, 0.5);
    expect(warnings).toBe(0);
    game.play(2, 25, 0.5);
    expect(warnings).toBe(1);
});

test('a stall of seconds is not a slow second', () => {
    let warnings = 0;
    const game = player(() => warnings++);
    game.play(4.5, 25, 0.5);
    game.skip(4000);
    game.play(4.5, 25, 0.5);
    expect(warnings).toBe(0);
});

test('the game is read about once a second, and not at all once warned', () => {
    let warnings = 0;
    const game = player(() => warnings++);
    game.play(10, 60, 0);
    expect(game.reads()).toBeGreaterThanOrEqual(9);
    expect(game.reads()).toBeLessThanOrEqual(11);
    game.play(8, 25, 0.5);
    expect(warnings).toBe(1);
    const reads = game.reads();
    game.play(10, 25, 0.5);
    expect(game.reads()).toBe(reads);
});

test('a runtime without the counters never warns', () => {
    let warnings = 0;
    const sample = createSlowPictureNotice(() => warnings++);
    for (let now = 0; now < 30000; now += 16) sample(now, true, () => undefined);
    expect(warnings).toBe(0);
});
