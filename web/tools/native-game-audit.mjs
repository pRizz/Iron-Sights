// Private audit access to existing exported counters. Never bundled in the site.
import assert from 'node:assert/strict';

// `env` adds variables to the game's environment before it starts.
export async function installGameProbe(page, { readMemory = false, env = {} } = {}) {
    await page.route('**/runtime/*/ProjectMidas.mjs', async (route) => {
        const response = await route.fetch();
        let source = await response.text();
        if (readMemory) {
            const marker = 'function getMemoryBuffer() {';
            assert.ok(source.includes(marker), 'Runtime memory reader marker was not found');
            source = source.replace(
                marker,
                `${marker}
    globalThis.midasAuditReadU32 = (address) => new Uint32Array(wasmMemory.buffer)[address >>> 2];`,
            );
        }
        await route.fulfill({
            response,
            body: source.replace(
                'export default createMidas;',
                `
export default async function(options) {
    const previous = options.preRun;
    options.preRun = (module) => {
        previous?.(module);
        Object.assign(module.ENV, ${JSON.stringify(env)});
    };
    const game = await createMidas(options);
    globalThis.midasAuditGame = game;
    return game;
}`,
            ),
        });
    });
}

// The hidden icon stage of a first start (FORK-019) also reports Dam, stage 33,
// with live controls; it is not the mission these wait for.
const inDam = () =>
    globalThis.midasAuditGame._portWebGetStage() === 33 &&
    !globalThis.midasAuditGame._portWebIconStageBusy();

export async function navigateToDam(page) {
    for (let step = 0; step < 14; step++) {
        if (await page.evaluate(inDam)) break;
        if (await page.getByRole('button', { name: 'Resume game' }).isVisible())
            await page.getByRole('button', { name: 'Resume game' }).click();
        await page.keyboard.press('Enter', { delay: 120 });
        await page.waitForTimeout(1800);
    }
    assert.ok(await page.evaluate(inDam), 'Normal menus did not reach Dam');
}

export async function captureGameplay(page) {
    if (await page.getByRole('button', { name: 'Resume game' }).isVisible())
        await page.getByRole('button', { name: 'Resume game' }).click();
    await page.waitForFunction(
        () =>
            globalThis.midasAuditGame._portWebControlsLive() &&
            !globalThis.midasAuditGame._portWebIconStageBusy(),
        undefined,
        { timeout: 90_000 },
    );
    if (!(await page.evaluate(() => !!document.pointerLockElement)))
        await page.locator('#canvas').click();
    await page.waitForFunction(() => !!document.pointerLockElement);
}
