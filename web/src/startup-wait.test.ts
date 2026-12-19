import { expect, test } from 'bun:test';
import {
    advanceStartWait,
    ICON_STAGE_LIMIT_MS,
    START_FRAMES,
    START_WAIT,
    type StartReading,
    type StartWait,
} from './startup-wait';

const reading = (gfxTasks: number, iconStageBusy = false, now = 0): StartReading => ({
    gfxTasks,
    iconStageBusy,
    now,
});

const after = (readings: StartReading[]): StartWait =>
    readings.reduce(advanceStartWait, START_WAIT);

test('a start without the icon stage ends once the game has drawn its first frames', () => {
    // Arrange
    const early = reading(START_FRAMES - 1);
    const drawn = reading(START_FRAMES);

    // Act
    const waiting = after([reading(0), early]);
    const ended = after([reading(0), early, drawn]);

    // Assert
    expect(waiting).toEqual({ step: 'boot' });
    expect(ended).toEqual({ step: 'done' });
});

test('the icon stage holds the startup for as long as the game is busy with it', () => {
    // Arrange
    const busy = [reading(START_FRAMES, true, 1000), reading(200, true, 9000)];

    // Act
    const wait = after(busy);

    // Assert
    expect(wait).toEqual({ step: 'icons', deadline: 1000 + ICON_STAGE_LIMIT_MS });
});

test('the start step shows after the icon stage until the title has drawn its frames', () => {
    // Arrange
    const stage = [reading(START_FRAMES, true), reading(411, true)];
    const over = reading(411);

    // Act
    const sameFrame = after([...stage, over]);
    const twoFrames = after([...stage, over, reading(411 + START_FRAMES - 1)]);
    const drawn = after([...stage, over, reading(411 + START_FRAMES)]);

    // Assert
    expect(sameFrame).toEqual({ step: 'title', drawn: 411 + START_FRAMES });
    expect(twoFrames).toEqual({ step: 'title', drawn: 411 + START_FRAMES });
    expect(drawn).toEqual({ step: 'done' });
});

test('a stage that never ends stops holding the startup at its limit', () => {
    // Arrange
    const begun = reading(START_FRAMES, true, 1000);
    const late = reading(START_FRAMES, true, 1000 + ICON_STAGE_LIMIT_MS);

    // Act
    const wait = after([begun, late]);

    // Assert
    expect(wait).toEqual({ step: 'done' });
});

test('a finished wait stays finished', () => {
    // Arrange
    const ended = after([reading(START_FRAMES)]);

    // Act
    const later = advanceStartWait(ended, reading(0, true));

    // Assert
    expect(later).toEqual({ step: 'done' });
});
