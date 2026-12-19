// When the startup screen comes down, decided from the game's counters as read
// once an animation frame. It stays up until the game has drawn its first frames.
// A first start without an icon cache then plays the hidden icon stage (FORK-019);
// the game reports 'Starting GoldenEye' as that stage ends, and the screen shows
// that step until the title has drawn as many frames, as any other start does.

/** Frames the game draws under the start step before the screen comes down. */
export const START_FRAMES = 3;
/** The game ends its icon stage within a minute; never wait much longer. */
export const ICON_STAGE_LIMIT_MS = 90_000;

export type StartReading = { gfxTasks: number; iconStageBusy: boolean; now: number };

export type StartWait =
    | { step: 'boot' }
    | { step: 'icons'; deadline: number }
    | { step: 'title'; drawn: number }
    | { step: 'done' };

export const START_WAIT: StartWait = { step: 'boot' };
const DONE: StartWait = { step: 'done' };

export function advanceStartWait(wait: StartWait, reading: StartReading): StartWait {
    if (wait.step === 'boot') {
        if (reading.gfxTasks < START_FRAMES) return wait;
        if (!reading.iconStageBusy) return DONE;
        return { step: 'icons', deadline: reading.now + ICON_STAGE_LIMIT_MS };
    }
    if (wait.step === 'icons') {
        if (!reading.iconStageBusy)
            return { step: 'title', drawn: reading.gfxTasks + START_FRAMES };
        return reading.now < wait.deadline ? wait : DONE;
    }
    if (wait.step === 'title') return reading.gfxTasks < wait.drawn ? wait : DONE;
    return wait;
}
