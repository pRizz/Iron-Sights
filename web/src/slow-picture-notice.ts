// Tells a touch player once that the picture is slow because the device's GPU
// cannot keep up with Tone Mapping (FORK-120). The game's own counters decide:
// the frames it submitted, and the time its pump spent waiting for the page to
// show one (port/web/frame_pace.c). A game that is slow by its own work waits
// for nothing and is not this notice's subject.
export type PaceReading = {
    frames: number; // frames the game has submitted so far
    waitedMs: number; // milliseconds its pump has waited for the page so far
    toneMapping: boolean;
};

export const SLOW_PICTURE_FRAMES_PER_SECOND = 40;
export const SLOW_PICTURE_WAIT_SHARE = 0.25;
export const SLOW_PICTURE_SECONDS = 5;

export function createSlowPictureNotice(onSlow: () => void) {
    let maybeStart: (PaceReading & { at: number }) | undefined;
    let slowSeconds = 0;
    let warned = false;

    return (now: number, active: boolean, read: () => PaceReading | undefined): void => {
        if (warned) return;
        if (!active) {
            maybeStart = undefined;
            slowSeconds = 0;
            return;
        }
        if (maybeStart !== undefined && now - maybeStart.at < 1000) return;

        const maybeReading = read();
        const start = maybeStart;
        maybeStart = maybeReading && { ...maybeReading, at: now };
        if (!maybeReading || !start) {
            slowSeconds = 0;
            return;
        }

        const elapsed = now - start.at;
        const framesPerSecond = ((maybeReading.frames - start.frames) * 1000) / elapsed;
        const waitShare = (maybeReading.waitedMs - start.waitedMs) / elapsed;
        const slow =
            maybeReading.toneMapping &&
            start.toneMapping &&
            // A gap of seconds is a stall or a suspended tab, not a slow picture.
            elapsed < 2000 &&
            framesPerSecond < SLOW_PICTURE_FRAMES_PER_SECOND &&
            waitShare >= SLOW_PICTURE_WAIT_SHARE;
        slowSeconds = slow ? slowSeconds + 1 : 0;
        if (slowSeconds < SLOW_PICTURE_SECONDS) return;
        warned = true;
        onSlow();
    };
}
