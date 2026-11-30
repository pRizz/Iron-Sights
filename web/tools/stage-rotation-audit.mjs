// ROM-free: the game stage covers what the player can see after every turn of
// a phone or tablet. A turn is not a desktop resize. The page may hear no
// event, and Chrome on an iPad keeps the page laid out at the old size while
// the window changes (tools/stale-viewport.mjs models both).
import assert from 'node:assert/strict';
import { expect } from '@playwright/test';
import { launchAuditBrowser } from './browser-choice.mjs';
import {
    reportViewport,
    resizeUnreported,
    stickLayout,
    unstickLayout,
    viewportModels,
} from './stale-viewport.mjs';

const origin = process.argv[2] || 'http://127.0.0.1:4176';
const { browser, kind } = await launchAuditBrowser();
const errors = [];

const measure = (page) =>
    page.evaluate(() => {
        const stage = document.querySelector('.game-stage');
        const canvas = document.querySelector('#canvas');
        const box = (element) => {
            const rect = element.getBoundingClientRect();
            return [rect.left, rect.top, rect.width, rect.height];
        };
        return {
            stage: box(stage),
            canvas: box(canvas),
            buffer: [canvas.width, canvas.height],
            view: ['width', 'height'].map((side) =>
                parseFloat(getComputedStyle(stage).getPropertyValue(`--touch-view-${side}`)),
            ),
            // The screens over the window that are showing: the room, the
            // startup screen, an open dialog.
            screens: ['.room-layer', '.startup-screen']
                .map((selector) => document.querySelector(selector))
                .filter((element) => element && element.getClientRects().length > 0)
                .map((element) => [element.className.split(' ')[0], ...box(element)]),
            dialog: [...document.querySelectorAll('dialog[open]')].map(box)[0],
            touch: stage.classList.contains('touch-mode'),
            pageWidth: document.scrollingElement.scrollWidth,
            widener: document.querySelector('.view-widener')?.getBoundingClientRect().width ?? 0,
        };
    });

const near = (actual, expected) =>
    actual.length === expected.length &&
    actual.every((value, index) => Math.abs(value - expected[index]) <= 1);

// The stage covers the visible window, the controls' size variables match it,
// and the canvas is shown whole and centred in it.
async function expectFilled(page, size, label) {
    const expected = [0, 0, size.width, size.height];
    // Wait for the stage, then report whatever it settled on.
    await page
        .waitForFunction(
            ([width, height]) => {
                const rect = document.querySelector('.game-stage').getBoundingClientRect();
                return Math.abs(rect.width - width) <= 1 && Math.abs(rect.height - height) <= 1;
            },
            [size.width, size.height],
            { timeout: 5000 },
        )
        .catch(() => {});
    // Two frames: the canvas is fitted on the frame after the stage changes.
    await page.evaluate(
        () => new Promise((done) => requestAnimationFrame(() => requestAnimationFrame(done))),
    );
    const state = await measure(page);
    assert.ok(
        near(state.stage, expected),
        `${label}: the game stage is ${state.stage}, not the ${size.width}x${size.height} window`,
    );
    // The box is published only where it is not the browser's own.
    if (state.view.every(Number.isFinite))
        assert.ok(
            near(state.view, [size.width, size.height]),
            `${label}: the touch controls are sized for ${state.view}, not the stage`,
        );
    for (const [name, ...screen] of state.screens)
        assert.ok(
            near(screen, expected),
            `${label}: .${name} is ${screen}, not the ${size.width}x${size.height} window`,
        );
    const [left, top, width, height] = state.canvas;
    const aspect = state.buffer[0] / state.buffer[1];
    assert.ok(
        Math.abs(width / height - aspect) < 0.01,
        `${label}: the canvas ${width}x${height} is stretched from ${state.buffer}`,
    );
    assert.ok(
        width <= size.width + 1 &&
            height <= size.height + 1 &&
            Math.max(width / size.width, height / size.height) > 0.995,
        `${label}: the canvas ${width}x${height} is not fitted to the stage`,
    );
    assert.ok(
        Math.abs(left + width / 2 - size.width / 2) <= 1 &&
            Math.abs(top + height / 2 - size.height / 2) <= 1,
        `${label}: the canvas is off centre at ${left},${top}`,
    );
    return state;
}

async function open(options) {
    const context = await browser.newContext(options);
    await context.addInitScript(viewportModels);
    const page = await context.newPage();
    page.on('pageerror', (error) => errors.push(String(error)));
    await page.goto(origin);
    await expect(page.locator('.game-stage')).toBeAttached();
    // The room, or the standard launcher where the room cannot draw; the
    // immersive stage under test is the one behind the room.
    await expect(page.locator('.experience')).not.toHaveClass(/controls-open/);
    return { context, page };
}

const touchDevice = (viewport) => ({
    viewport,
    deviceScaleFactor: 2,
    hasTouch: true,
    ...(kind === 'firefox' ? {} : { isMobile: true }),
});
const portrait = { width: 390, height: 844 };
const landscape = { width: 844, height: 390 };
try {
    const phone = await open(touchDevice(portrait));
    const first = await expectFilled(phone.page, portrait, 'Phone start');
    if (kind !== 'firefox') assert.ok(first.touch, 'The phone context did not enable touch');
    // Both directions, twice, as the browser reports a desktop resize.
    for (const size of [landscape, portrait, landscape]) {
        await phone.page.setViewportSize(size);
        await expectFilled(phone.page, size, `Rotation to ${size.width}x${size.height}`);
    }
    // Where the browser lays the page out for its window, the page adds
    // nothing of its own: no published box, which would trail the window by a
    // frame, and no extra width.
    const untouched = await measure(phone.page);
    assert.ok(
        !untouched.view.some(Number.isFinite) && untouched.widener === 0,
        `A window the browser laid out got a box ${untouched.view} or ${untouched.widener} of extra width`,
    );
    // The same turns when the page hears no event.
    for (const size of [portrait, landscape, portrait]) {
        await resizeUnreported(phone.page, size);
        await expectFilled(phone.page, size, `Unreported rotation to ${size.width}x${size.height}`);
        await reportViewport(phone.page);
    }
    // The address bar hiding and showing changes only the height.
    for (const size of [{ width: 390, height: 780 }, portrait]) {
        await resizeUnreported(phone.page, size);
        await expectFilled(phone.page, size, `Browser bar at ${size.width}x${size.height}`);
        await reportViewport(phone.page);
    }
    // A rotation while the page is fullscreen (Alt+Enter; phones without the
    // Fullscreen API, an iPhone among them, skip this).
    const fullscreen = await phone.page.evaluate(async () => {
        if (!document.fullscreenEnabled) return false;
        await document
            .querySelector('.experience')
            .requestFullscreen()
            .catch(() => {});
        return !!document.fullscreenElement;
    });
    let fullscreenTurns = fullscreen;
    if (fullscreen) {
        const shown = () =>
            phone.page.evaluate(() => ({
                width: document.documentElement.clientWidth,
                height: document.documentElement.clientHeight,
            }));
        await expectFilled(phone.page, await shown(), 'Fullscreen');
        for (const size of [landscape, portrait]) {
            try {
                await resizeUnreported(phone.page, size);
            } catch (error) {
                // Playwright's own Chromium refuses to resize a fullscreen
                // window, so there the turn itself cannot be emulated.
                if (!/fullscreen window/.test(String(error))) throw error;
                fullscreenTurns = false;
                await reportViewport(phone.page);
                break;
            }
            await expectFilled(
                phone.page,
                await shown(),
                `Fullscreen rotation to ${size.width}x${size.height}`,
            );
            await reportViewport(phone.page);
        }
        await phone.page.evaluate(() => document.exitFullscreen().catch(() => {}));
    }
    await phone.context.close();

    // Chrome on an iPad: the layout stays at the size the page loaded with.
    let stuck = false;
    if (kind !== 'firefox') {
        const upright = { width: 820, height: 1042 };
        const tablet = await open(touchDevice(upright));
        await expectFilled(tablet.page, upright, 'Tablet start');
        // Turned to landscape: 1180 wide with 682 visible, laid out 820 by 1042.
        await stickLayout(tablet.page, { width: 1180, height: 682 });
        const turned = await expectFilled(
            tablet.page,
            { width: 1180, height: 682 },
            'Landscape over a portrait layout',
        );
        assert.ok(
            Math.abs(turned.pageWidth - 1180) <= 1,
            `The page is ${turned.pageWidth} wide, so no more than that can be visible`,
        );
        // A dialog opened there is whole and centred in what is visible.
        await expect(tablet.page.locator('.room-canvas')).toHaveAttribute(
            'data-room-state',
            'ready',
            { timeout: 60_000 },
        );
        await tablet.page.getByRole('button', { name: 'Insert GoldenEye cartridge' }).focus();
        await tablet.page.keyboard.press('Enter');
        await expect(tablet.page.locator('.rom-dialog')).toBeVisible();
        const [left, top, width, height] = (await measure(tablet.page)).dialog;
        assert.ok(
            left >= 0 && top >= 0 && left + width <= 1180 && top + height <= 682,
            `The dialog at ${left},${top} ${width}x${height} is outside the 1180x682 window`,
        );
        assert.ok(
            Math.abs(left + width / 2 - 590) <= 1 && Math.abs(top + height / 2 - 341) <= 1,
            `The dialog at ${left},${top} ${width}x${height} is off centre in the window`,
        );
        await tablet.page.keyboard.press('Escape');
        await expect(tablet.page.locator('.rom-dialog')).toBeHidden();
        // Its toolbar collapsing shows more height.
        await stickLayout(tablet.page, { width: 1180, height: 768 });
        await expectFilled(tablet.page, { width: 1180, height: 768 }, 'Toolbar collapsed');
        // Upright again: the page must not stay wider than the window.
        await stickLayout(tablet.page, upright);
        const back = await expectFilled(tablet.page, upright, 'Upright again');
        assert.ok(back.pageWidth <= 821, `Upright, the page stayed ${back.pageWidth} wide`);
        // A window width that is not the visible width is tried and dropped.
        const short = { width: 820, height: 600 };
        await stickLayout(tablet.page, { ...short, outer: 1640 });
        // Tried for some frames, then dropped: the page is its own width again.
        await tablet.page.waitForFunction(
            () => document.querySelector('.view-widener')?.isConnected,
            undefined,
            { timeout: 10_000 },
        );
        await tablet.page.waitForFunction(
            () => !document.querySelector('.view-widener')?.isConnected,
            undefined,
            { timeout: 60_000 },
        );
        const refused = await expectFilled(tablet.page, short, 'Unhelpful window width');
        assert.ok(
            refused.pageWidth <= 821 && refused.widener <= 821,
            `A window width that showed nothing more left the page ${refused.pageWidth} wide`,
        );
        await unstickLayout(tablet.page);
        await expectFilled(tablet.page, upright, 'Tablet layout following again');
        // The other way: loaded in landscape, turned upright.
        const wide = { width: 1180, height: 682 };
        await tablet.page.setViewportSize(wide);
        await expectFilled(tablet.page, wide, 'Tablet landscape');
        await stickLayout(tablet.page, upright);
        await expectFilled(tablet.page, upright, 'Upright over a landscape layout');
        await unstickLayout(tablet.page);
        await expectFilled(tablet.page, wide, 'Tablet landscape again');
        await tablet.context.close();
        stuck = true;
    }

    // A desktop window keeps the browser's own box.
    const desktop = await open({ viewport: { width: 1280, height: 720 } });
    const mouse = await expectFilled(desktop.page, { width: 1280, height: 720 }, 'Desktop start');
    assert.equal(mouse.touch, false, 'The desktop context enabled touch');
    await desktop.page.setViewportSize({ width: 900, height: 1000 });
    await expectFilled(desktop.page, { width: 900, height: 1000 }, 'Desktop resize');
    await desktop.context.close();
    assert.deepEqual(errors, []);
    console.log(
        `Stage rotation, with the room over it: reported and unreported rotations, browser bar${fullscreen ? (fullscreenTurns ? ', fullscreen turns' : ', fullscreen (this browser cannot resize a fullscreen window, so no turn in it)') : ''}${stuck ? ', a layout left at the old size' : ''} and desktop resize passed`,
    );
} finally {
    await browser.close();
}
