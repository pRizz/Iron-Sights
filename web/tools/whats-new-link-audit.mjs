// Private real-ROM check of What's New's Full List on GitHub in a browser
// (FORK-117): a click on the game's button opens the list in a new tab, and
// when the browser refuses the tab the page offers the address as a link.
import assert from 'node:assert/strict';
import { mkdir, readFile, writeFile } from 'node:fs/promises';
import { resolve } from 'node:path';
import { expect } from '@playwright/test';
import { launchAuditBrowser } from './browser-choice.mjs';

const [
    rom,
    folder = '../build/whats-new-link/browser',
    origin = 'http://127.0.0.1:4179/Iron-Sights/',
] = process.argv.slice(2);
if (!rom) throw new Error('Usage: whats-new-link-audit.mjs private-rom private-output [origin]');
const output = resolve(folder);
await mkdir(output, { recursive: true });
// The button on the sheet's last page, in the menu's own 440x330 coordinates.
const BUTTON = { x: 137, y: 279 };
const FULL_LIST = /^https:\/\/github\.com\/[\w.-]+\/[\w.-]+\/blob\/HEAD\/WHATS_NEW\.md$/;
// Observe symbols from this local build; never write native state to steer input.
const map = await readFile(
    new URL('../../build/web/video/ProjectMidas.map', import.meta.url),
    'utf8',
);
const cursorAddresses = ['cursor_h_pos', 'cursor_v_pos'].map((name) => {
    const maybeMatch = map.match(
        new RegExp(`^\\s*([0-9a-f]+)\\s+[0-9a-f]+\\s+4\\s+${name}\\s*$`, 'm'),
    );
    assert.ok(maybeMatch, 'Missing cursor symbol: ' + name);
    return Number.parseInt(maybeMatch[1], 16);
});
const { browser } = await launchAuditBrowser();
const context = await browser.newContext({ viewport: { width: 1280, height: 900 } });
// The audit never reaches GitHub: the new tab gets a page of its own.
const visited = [];
await context.route('https://github.com/**', async (route) => {
    visited.push(route.request().url());
    await route.fulfill({ contentType: 'text/html', body: '<title>stand-in</title>' });
});
const page = await context.newPage();
const errors = [];
page.on('pageerror', (error) => errors.push(String(error)));
await page.route('**/runtime/*/ProjectMidas.mjs', async (route) => {
    const response = await route.fetch();
    let source = await response.text();
    assert.ok(source.includes('export default createMidas;'));
    assert.ok(source.includes('var ENV = {};'));
    assert.ok(source.includes('Module["ENV"] = ENV;'));
    source = source.replace(
        'Module["ENV"] = ENV;',
        'Module["ENV"] = ENV; Module["auditCursor"] = () => [' +
            cursorAddresses.map((address) => `HEAPF32[${address / 4}]`).join(',') +
            '];',
    );
    source = source.replace(
        'var ENV = {};',
        "var ENV = { GE_MENU: 'zwhatsnew,900', GE_SHEETPAGE: '5' };",
    );
    await route.fulfill({
        response,
        body: source.replace(
            'export default createMidas;',
            `
export default async function(options) {
    globalThis.linkAuditLog = [];
    for (const key of ['print', 'printErr']) {
        const originalPrint = options[key];
        options[key] = function(line) { linkAuditLog.push(line); originalPrint(line); };
    }
    globalThis.linkAuditAnswers = [];
    const openLink = options.onOpenLink;
    options.onOpenLink = function(address) {
        const answer = openLink(address);
        linkAuditAnswers.push([address, answer]);
        return answer;
    };
    const game = await createMidas(options);
    globalThis.linkAuditGame = game;
    return game;
}`,
        ),
    });
});
const answers = () => page.evaluate(() => globalThis.linkAuditAnswers);
try {
    await page.goto(origin + '?controls');
    await page.locator('#rom-file').setInputFiles(resolve(rom));
    await expect(page.getByRole('button', { name: 'Play GoldenEye' })).toBeEnabled({
        timeout: 90000,
    });
    await page.getByRole('button', { name: 'Play GoldenEye' }).click();
    await page.waitForFunction(
        () => globalThis.linkAuditLog?.some((line) => line.includes('GE_MENU harness:')),
        undefined,
        { timeout: 120000 },
    );
    const readyTasks = await page.evaluate(() => linkAuditGame._portWebGetGfxTasks());
    await page.waitForFunction(
        (tasks) => linkAuditGame._portWebGetGfxTasks() > tasks + 120,
        readyTasks,
        { timeout: 30000 },
    );
    await page.keyboard.press('F2');
    if (await page.getByRole('button', { name: 'Resume game' }).isVisible())
        await page.getByRole('button', { name: 'Resume game' }).click();
    await page.waitForTimeout(500);
    const bounds = await page.locator('#canvas').boundingBox();
    assert.ok(bounds);
    // Native 440x330 menu coordinates map directly through the centred 4:3 band.
    const band = Math.min(bounds.width, (bounds.height * 4) / 3);
    const pointer = {
        x: bounds.x + (bounds.width - band) / 2 + (BUTTON.x * band) / 440,
        y: bounds.y + (BUTTON.y * bounds.height) / 330,
    };
    await page.mouse.move(pointer.x, pointer.y);
    await page.waitForTimeout(200);
    const cursor = await page.evaluate(() => linkAuditGame.auditCursor());
    assert.ok(
        Math.abs(cursor[0] - BUTTON.x) < 1.6 && Math.abs(cursor[1] - BUTTON.y) < 1.6,
        'The cursor is not on the button: ' + cursor,
    );
    await page.screenshot({ path: resolve(output, 'before.png') });

    // A real click: the browser's own rule decides whether the tab comes.
    const tab = context.waitForEvent('page', { timeout: 15000 });
    await page.mouse.down();
    await page.waitForTimeout(100);
    await page.mouse.up();
    const opened = await tab;
    await opened.waitForLoadState();
    assert.match(opened.url(), FULL_LIST);
    assert.equal(await opened.evaluate(() => window.opener), null, 'The tab can reach the game');
    await opened.close();
    await page.bringToFront();
    await expect.poll(answers, { timeout: 5000 }).toHaveLength(1);
    assert.match((await answers())[0][0], FULL_LIST);
    assert.equal((await answers())[0][1], 1, 'The game was not told the tab opened');
    assert.equal(await page.locator('.link-notice').count(), 0);
    if (await page.getByRole('button', { name: 'Resume game' }).isVisible())
        await page.getByRole('button', { name: 'Resume game' }).click();
    await page.waitForTimeout(800);
    await page.screenshot({ path: resolve(output, 'opened.png') });

    // A browser that refuses the tab: the page offers the address instead.
    await page.evaluate(() => {
        window.open = () => null;
    });
    await page.mouse.move(pointer.x, pointer.y);
    await page.waitForTimeout(200);
    await page.mouse.down();
    await page.waitForTimeout(100);
    await page.mouse.up();
    await expect.poll(answers, { timeout: 5000 }).toHaveLength(2);
    assert.equal((await answers())[1][1], 2, 'The game was not told a link is offered');
    const link = page.locator('.link-notice a');
    await expect(link).toBeVisible();
    assert.match(await link.getAttribute('href'), FULL_LIST);
    assert.equal(await link.getAttribute('target'), '_blank');
    assert.match(await link.getAttribute('rel'), /noopener/);
    await page.waitForTimeout(800);
    await page.screenshot({ path: resolve(output, 'offered.png') });
    // The link is a real one: pressing it opens the tab and takes the notice away.
    const offeredTab = context.waitForEvent('page', { timeout: 15000 });
    await link.click();
    const offered = await offeredTab;
    await offered.waitForLoadState();
    assert.match(offered.url(), FULL_LIST);
    await offered.close();
    await page.bringToFront();
    await expect(page.locator('.link-notice')).toHaveCount(0);

    assert.deepEqual(errors, []);
    const report = { answers: await answers(), visited, errors };
    await writeFile(resolve(output, 'report.json'), JSON.stringify(report, null, 2));
    console.log(
        "What's New link: a click opened the list in a tab; a refused tab left a working link.",
    );
} catch (error) {
    await page.screenshot({ path: resolve(output, 'failure.png') });
    await writeFile(
        resolve(output, 'failure.json'),
        JSON.stringify(
            await page.evaluate(() => ({
                log: globalThis.linkAuditLog,
                answers: globalThis.linkAuditAnswers,
            })),
            null,
            2,
        ),
    );
    throw error;
} finally {
    await browser.close();
}
