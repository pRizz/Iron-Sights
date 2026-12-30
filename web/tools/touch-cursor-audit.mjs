// The game's own menu cursor under a dragging finger, read from the matching local
// Wasm's memory. Reaching a mission by taps proves nothing about it: each tap also
// presses A, and the row the menu starts on leads to Dam by itself (FORK-028).
import assert from 'node:assert/strict';
import { createHash } from 'node:crypto';
import { readFile } from 'node:fs/promises';

const runtime = new URL('../../build/web/video/', import.meta.url);

// The page must have been opened with installGameProbe's readMemory.
export async function auditTouchCursor(page, kind, origin) {
    const wasm = await readFile(new URL('ProjectMidas.wasm', runtime));
    const manifest = await (await fetch(new URL('runtime-manifest.json', origin))).json();
    assert.equal(
        manifest.wasmSHA256,
        createHash('sha256').update(wasm).digest('hex'),
        'The cursor check needs the local build/web/video that this site was made from',
    );
    const map = await readFile(new URL('ProjectMidas.map', runtime), 'utf8');
    const addresses = ['cursor_h_pos', 'cursor_v_pos'].map((name) => {
        const maybeMatch = map.match(new RegExp(`^\\s*([0-9a-f]+)\\s+\\S+\\s+4\\s+${name}$`, 'm'));
        assert.ok(maybeMatch, `Missing local menu symbol: ${name}`);
        return parseInt(maybeMatch[1], 16);
    });
    const cursor = () =>
        page.evaluate(
            (list) =>
                list.map(
                    (at) => new Float32Array(new Uint32Array([midasAuditReadU32(at)]).buffer)[0],
                ),
            addresses,
        );
    const box = await page.locator('#canvas').boundingBox();
    const band = Math.min(box.width, (box.height * 4) / 3);
    const place = ([x, y]) => ({
        x: box.x + (box.width - band) / 2 + (x * band) / 440,
        y: box.y + (y * box.height) / 330,
    });
    // WebKit's driver has no moving finger; its held mouse on the overlay is the same drag.
    const maybeSession = kind === 'chromium' ? await page.context().newCDPSession(page) : undefined;
    const touch = async (type, point) => {
        if (maybeSession) {
            const touchPoints = type === 'touchEnd' ? [] : [{ id: 1, ...point }];
            await maybeSession.send('Input.dispatchTouchEvent', { type, touchPoints });
            return;
        }
        if (type === 'touchEnd') return await page.mouse.up();
        await page.mouse.move(point.x, point.y);
        if (type === 'touchStart') await page.mouse.down();
    };
    const path = [
        [90, 60],
        [180, 110],
        [330, 240],
        [140, 200],
    ];
    const samples = [];
    for (const [index, wanted] of path.entries()) {
        await touch(index === 0 ? 'touchStart' : 'touchMove', place(wanted));
        await page.waitForTimeout(250);
        samples.push({ wanted, cursor: await cursor() });
    }
    await touch('touchEnd');
    await maybeSession?.detach();
    for (const { wanted, cursor: seen } of samples)
        assert.ok(
            Math.hypot(seen[0] - wanted[0], seen[1] - wanted[1]) < 3,
            `The menu cursor does not follow the finger: ${JSON.stringify(samples)}`,
        );
    console.log('Menu cursor follows a dragging finger', JSON.stringify(samples));
}
