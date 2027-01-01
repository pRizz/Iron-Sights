// Private real-ROM check: the multiplayer setup pages of upstream 1.1.0 answer
// touch alone - Random Arenas opens, its rows toggle and are saved, its tab
// leads back; the Music and Cheats pages toggle a row; and the character
// picker's head row is reached and turned with the on-screen D-pad.
import assert from 'node:assert/strict';
import { mkdir, writeFile } from 'node:fs/promises';
import { resolve } from 'node:path';
import { expect } from '@playwright/test';
import { launchAuditBrowser } from './browser-choice.mjs';

const [
    rom,
    folder = '../build/web-touch/mpsetup',
    origin = 'http://127.0.0.1:4177/Iron-Sights/',
] = process.argv.slice(2);
if (!rom) throw new Error('Usage: touch-mpsetup-audit.mjs private-rom [private-output] [origin]');
const output = resolve(folder);
await mkdir(output, { recursive: true });
const SAVED_ARENAS = '/user/Data/Saves/random_arenas.txt';
const TEMPLE = 38; // LEVELID_TEMPLE
const errors = [];
const { browser } = await launchAuditBrowser();

async function boot(menu) {
    const context = await browser.newContext({
        viewport: { width: 844, height: 390 },
        isMobile: true,
        hasTouch: true,
    });
    await context.addInitScript(() => {
        delete HTMLCanvasElement.prototype.requestPointerLock;
    });
    const page = await context.newPage();
    page.on('pageerror', (error) => errors.push(`${menu}: ${error}`));
    await page.route('**/runtime/*/ProjectMidas.mjs', async (route) => {
        const response = await route.fetch();
        const source = await response.text();
        for (const marker of ['export default createMidas;', 'var ENV = {};'])
            assert.ok(source.includes(marker), marker);
        await route.fulfill({
            response,
            body: source
                .replace('var ENV = {};', `var ENV = { GE_MENU: '${menu}' };`)
                .replace(
                    'export default createMidas;',
                    `
export default async function(options) {
    globalThis.setupAuditLog = [];
    for (const key of ['print', 'printErr']) {
        const original = options[key];
        options[key] = function(line) { setupAuditLog.push(line); original(line); };
    }
    const game = await createMidas(options);
    globalThis.setupAuditGame = game;
    return game;
}`,
                ),
        });
    });
    await page.goto(origin + '?controls');
    await page.locator('#rom-file').setInputFiles(resolve(rom));
    const play = page.getByRole('button', { name: 'Play GoldenEye' });
    await expect(play).toBeEnabled({ timeout: 90000 });
    await play.tap();
    await page.waitForFunction(
        () => globalThis.setupAuditLog?.some((line) => line.includes('GE_MENU harness:')),
        undefined,
        { timeout: 120000 },
    );
    await page.waitForTimeout(4000);
    const bounds = await page.locator('#canvas').boundingBox();
    assert.ok(bounds);
    const band = Math.min(bounds.width, (bounds.height * 4) / 3);
    // Taps the menu at a native 440x330 position; a real finger rests a while.
    const tap = async (x, y) => {
        const at = {
            pointerId: 76,
            pointerType: 'touch',
            bubbles: true,
            cancelable: true,
            clientX: bounds.x + (bounds.width - band) / 2 + (x * band) / 440,
            clientY: bounds.y + (y * bounds.height) / 330,
        };
        await page
            .locator('.touch-menu-surface')
            .evaluate((element, init) => element.dispatchEvent(new PointerEvent('pointerdown', init)), at);
        await page.waitForTimeout(120);
        await page.evaluate(
            (init) => document.dispatchEvent(new PointerEvent('pointerup', init)),
            at,
        );
        await page.waitForTimeout(900);
    };
    const shot = (name) => page.screenshot({ path: resolve(output, `${name}.png`) });
    return { context, page, tap, shot };
}

const different = (a, b) => !a.equals(b);

try {
    const arenas = await boot('xstage4');
    await arenas.tap(69, 64); // the ? frame
    await arenas.shot('arenas-open');
    await arenas.tap(77, 57); // Select All: every arena out
    await arenas.tap(241, 57); // Temple: in again
    await arenas.shot('arenas-temple');
    await arenas.tap(400, 266); // Previous
    await arenas.shot('arenas-back');
    const saved = await arenas.page.evaluate(
        (path) => setupAuditGame.FS.readFile(path, { encoding: 'utf8' }),
        SAVED_ARENAS,
    );
    await writeFile(resolve(output, 'random_arenas.txt'), saved);
    assert.equal(saved.match(/^off=/gm)?.length, 12, saved);
    assert.ok(!saved.includes(`off=${TEMPLE}\n`), saved);
    await arenas.context.close();

    for (const [menu, x, y] of [
        ['soundtrack', 60, 98],
        ['cheats', 60, 137],
    ]) {
        const sheet = await boot(menu);
        await sheet.tap(x, y);
        const on = await sheet.shot(`${menu}-one`);
        await sheet.tap(x, y);
        const off = await sheet.shot(`${menu}-two`);
        assert.ok(different(on, off), `${menu}: a tap on the row changed nothing`);
        await sheet.context.close();
    }

    const heads = await boot('xheads');
    await expect(heads.page.locator('.touch-controls')).toHaveAttribute('data-context', /^(assign|pad)$/);
    await heads.shot('heads-before');
    const press = async (action) => {
        await heads.page.locator(`[data-touch-action=${action}]`).first().tap();
        await heads.page.waitForTimeout(900);
    };
    await writeFile(
        resolve(output, 'heads-controls.txt'),
        (
            await heads.page
                .locator('[data-touch-action]')
                .evaluateAll((all) => all.map((element) => element.dataset.touchAction))
        ).join('\n'),
    );
    const before = await heads.page.locator('#canvas').screenshot();
    await press('up');
    await press('right');
    const after = await heads.page.locator('#canvas').screenshot({
        path: resolve(output, 'heads-after.png'),
    });
    assert.ok(different(before, after), 'the head row did not answer the D-pad');
    await heads.context.close();
    assert.deepEqual(errors, []);
    console.log('Touch multiplayer setup: arenas, music, cheats and heads answer touch. Look at the pictures.');
} finally {
    await browser.close();
}
