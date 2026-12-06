// Frame pacing step of the real-ROM touch audit (FORK-120): the game submits
// no more frames than the page shows, and touch play with Tone Mapping on is
// told when that is slow. The page's rendering updates are held to a rate, as
// a browser holds them while its GPU is behind; nothing about the game changes.
import assert from 'node:assert/strict';
import { expect } from '@playwright/test';
import { resolve } from 'node:path';

const HELD_HZ = 15;

// Routes every animation-frame callback of the page through one loop that
// lets them run at most `hz` times a second (0 = each frame).
function installFrameHold() {
    const native = window.requestAnimationFrame;
    const nativeCancel = window.cancelAnimationFrame;
    const first = 1e9; // ids below this are the browser's own
    const waiting = new Map();
    let next = first;
    let shown = -Infinity;
    let loop = 0;
    const hold = { hz: 0, release: () => {} };
    const frame = (now) => {
        if (!hold.hz || now - shown >= 1000 / hold.hz - 2) {
            shown = now;
            const run = [...waiting.values()];
            waiting.clear();
            for (const callback of run) callback(now);
        }
        loop = native.call(window, frame);
    };
    window.requestAnimationFrame = (callback) => {
        waiting.set(next, callback);
        return next++;
    };
    window.cancelAnimationFrame = (id) => {
        if (id >= first) waiting.delete(id);
        else nativeCancel.call(window, id);
    };
    loop = native.call(window, frame);
    hold.release = () => {
        nativeCancel.call(window, loop);
        window.requestAnimationFrame = native;
        window.cancelAnimationFrame = nativeCancel;
        for (const callback of waiting.values()) native.call(window, callback);
        waiting.clear();
    };
    globalThis.midasAuditFrameHold = hold;
}

export async function auditFramePace(page, output, gate = true) {
    const read = () =>
        page.evaluate(() => ({
            at: performance.now(),
            frames: midasAuditGame._portWebGetGfxTasks(),
            shown: midasAuditGame._portWebPaceMetric(0),
            waits: midasAuditGame._portWebPaceMetric(1),
            timeouts: midasAuditGame._portWebPaceMetric(2),
            waitedMs: midasAuditGame._portWebPaceMetric(3),
        }));
    // Each counter a second over `ms` of play.
    const rates = async (ms) => {
        const start = await read();
        await page.waitForTimeout(ms);
        const end = await read();
        const seconds = (end.at - start.at) / 1000;
        return Object.fromEntries(
            Object.keys(end)
                .filter((key) => key !== 'at')
                .map((key) => [key, Math.round(((end[key] - start[key]) / seconds) * 10) / 10]),
        );
    };
    const hold = (hz) =>
        page.evaluate((value) => {
            midasAuditFrameHold.hz = value;
        }, hz);
    const toneMapping = () => page.evaluate(() => midasAuditGame._portWebToneMapping());
    const notice = page.locator('.play-notices p', { hasText: 'Tone Mapping' });
    // F3 is the Tone Mapping hotkey. The game reads keys once a frame, so the
    // key is held for longer than a held frame.
    const pressToneMapping = async (expected) => {
        await page.keyboard.down('F3');
        await page.waitForTimeout(250);
        await page.keyboard.up('F3');
        await expect.poll(toneMapping).toBe(expected);
    };

    await page.evaluate(installFrameHold);
    try {
        const free = await rates(3000);
        assert.ok(
            free.frames >= HELD_HZ * 2,
            `Free play draws ${free.frames} frames a second, too few to show pacing`,
        );
        // Touch starts with Tone Mapping off: the held page slows the game and
        // nothing is said.
        assert.equal(await toneMapping(), 0, 'Touch play started with Tone Mapping on');
        await hold(HELD_HZ);
        await page.waitForTimeout(500);
        if (!gate) {
            // The control: with the wait off the game runs on its timer alone,
            // ahead of the page, as it did before FORK-120.
            const ahead = await rates(4000);
            assert.ok(
                ahead.frames >= HELD_HZ * 2 && ahead.waits === 0,
                `With the wait off the game submitted ${ahead.frames} frames a second`,
            );
            return { free, ahead };
        }
        const held = await rates(7000);
        assert.ok(
            held.frames >= HELD_HZ - 4 && held.frames <= HELD_HZ + 2,
            `The game submitted ${held.frames} frames a second while the page showed ${held.shown}`,
        );
        assert.ok(held.waits > 0, 'No pump waited for the page');
        assert.ok(held.timeouts <= 1, `${held.timeouts} waits a second ended at the timeout`);
        await expect(notice).toHaveCount(0);

        // With Tone Mapping on, the same play is told.
        await pressToneMapping(1);
        await expect(notice).toBeVisible({ timeout: 12000 });
        await expect(page.locator('.play-notices p')).toHaveCount(1);
        await page.screenshot({ path: resolve(output, 'slow-picture-notice.png') });
        await pressToneMapping(0);

        await hold(0);
        await page.waitForTimeout(500);
        const after = await rates(2000);
        assert.ok(
            after.frames >= HELD_HZ * 2,
            `The game stayed at ${after.frames} frames a second after the page recovered`,
        );
        return { free, held, after };
    } finally {
        await page.evaluate(() => midasAuditFrameHold.release());
    }
}
