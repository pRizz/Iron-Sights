// Private real-ROM check: player 1 opens Co-Op's pause watch by touch, steps
// through its pages, equips a weapon, and leaves it with Start and with B.
import assert from 'node:assert/strict';
import { mkdir, writeFile } from 'node:fs/promises';
import { resolve } from 'node:path';
import { expect } from '@playwright/test';
import { launchAuditBrowser } from './browser-choice.mjs';

const [
    rom,
    folder = '../build/web-touch/coopwatch',
    origin = 'http://127.0.0.1:4177/Iron-Sights/',
] = process.argv.slice(2);
if (!rom) throw new Error('Usage: touch-coopwatch-audit.mjs private-rom private-output [origin]');
const output = resolve(folder);
await mkdir(output, { recursive: true });
const { browser } = await launchAuditBrowser();
const context = await browser.newContext({
    viewport: { width: 844, height: 390 },
    isMobile: true,
    hasTouch: true,
});
await context.addInitScript(() => {
    delete HTMLCanvasElement.prototype.requestPointerLock;
    // Two still controllers: the second player needs one of their own, and the
    // first may be given to player 1 beside touch.
    const pads = [0, 1].map((index) => ({
        index,
        id: `Audit controller ${index} (STANDARD GAMEPAD Vendor: 045e Product: 028e)`,
        mapping: 'standard',
        connected: true,
        axes: [0, 0, 0, 0],
        buttons: Array.from({ length: 17 }, () => ({ pressed: false, touched: false, value: 0 })),
        timestamp: 1,
    }));
    Navigator.prototype.getGamepads = () => pads;
    addEventListener('load', () => {
        for (const gamepad of pads) {
            const event = new Event('gamepadconnected');
            Object.defineProperty(event, 'gamepad', { value: gamepad });
            dispatchEvent(event);
        }
    });
});
const page = await context.newPage();
const errors = [];
page.on('pageerror', (error) => errors.push(String(error)));
// A two-player Co-Op mission from the harness's own switches. A first run uses
// one launch to prepare the weapon icons, so the mission is launched again.
const env = {
    GE_STAGE: 'dam',
    GE_STAGE_AFTER: '90',
    GE_STAGE_AGAIN: '1',
    GE_COOP: '2',
    GE_SKIPINTRO: '1',
    GE_CHEATS: 'invuln',
};
await page.route('**/runtime/*/ProjectMidas.mjs', async (route) => {
    const response = await route.fetch();
    const source = await response.text();
    assert.ok(source.includes('var ENV = {};'));
    await route.fulfill({
        response,
        body: source.replace('var ENV = {};', `var ENV = ${JSON.stringify(env)};`).replace(
            'export default createMidas;',
            `
export default function(options) {
    globalThis.coopAuditLog = [];
    for (const key of ['print', 'printErr']) {
        const original = options[key];
        options[key] = function(line) { coopAuditLog.push(line); original(line); };
    }
    return createMidas(options);
}`,
        ),
    });
});
const overlay = page.locator('.touch-controls');
const inContext = (name, timeout = 10000) =>
    expect(overlay).toHaveAttribute('data-context', name, { timeout });

const shot = async (name) => {
    await page.locator('#canvas').screenshot({ path: resolve(output, name + '.png') });
};
const press = async (action) => {
    await page.locator(`[data-touch-action=${action}]`).tap();
    await page.waitForTimeout(900);
};
try {
    await page.goto(origin + '?controls');
    await page.locator('#rom-file').setInputFiles(resolve(rom));
    const play = page.getByRole('button', { name: 'Play GoldenEye' });
    await expect(play).toBeEnabled({ timeout: 90000 });
    await play.tap();
    await page.waitForFunction(
        () =>
            coopAuditLog.filter((line) => line.includes('GE_COOP: 2 players')).length === 2 &&
            coopAuditLog.some((line) => line.includes('icons: the stage is over')),
        undefined,
        { timeout: 120000 },
    );
    await page.waitForTimeout(25000); // the opening, which every player watches
    await inContext('game', 60000);
    await shot('play');
    await writeFile(
        resolve(output, 'log.txt'),
        (await page.evaluate(() => coopAuditLog)).join('\n'),
    );
    await press('watch');
    await inContext('watch');
    await shot('objectives');
    await press('right');
    await shot('inventory');
    await press('down');
    await press('accept'); // equips the weapon under the bar
    await shot('equipped');
    await press('watch');
    await inContext('game');
    await shot('closed');
    // B leaves it too, from the first page.
    await press('watch');
    await inContext('watch');
    await press('back');
    await inContext('game');
    assert.deepEqual(errors, []);
    console.log(
        'Touch Co-Op watch: opened, stepped through and closed by touch. Look at the pictures.',
    );
} catch (error) {
    await shot('failure');
    const log = await page.evaluate(() => globalThis.coopAuditLog ?? []);
    const where = await overlay.getAttribute('data-context');
    await writeFile(resolve(output, 'failure.txt'), [where, String(error), ...log].join('\n'));
    throw error;
} finally {
    await browser.close();
}
