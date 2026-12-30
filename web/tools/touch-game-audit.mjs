// Private real-ROM acceptance using only on-screen controls after file selection.
import assert from 'node:assert/strict';
import { expect } from '@playwright/test';
import { mkdir, writeFile } from 'node:fs/promises';
import { resolve } from 'node:path';
import { launchAuditBrowser } from './browser-choice.mjs';
import { installGameProbe } from './native-game-audit.mjs';
import { observeAudio, readAudio } from './audio-observer.mjs';
import { auditTouchCursor } from './touch-cursor-audit.mjs';
import { auditTouchWatch } from './touch-watch-audit.mjs';
import { auditFramePace } from './frame-pace-audit.mjs';
import {
    reportViewport,
    resizeUnreported,
    stickLayout,
    unstickLayout,
    viewportModels,
} from './stale-viewport.mjs';

const [rom, outputPath = '../build/web-touch/game', origin = 'http://127.0.0.1:4177/Iron-Sights/'] =
    process.argv.slice(2);
if (!rom) throw new Error('Usage: touch-game-audit.mjs private-rom private-output [origin]');
const output = resolve(outputPath);
await mkdir(output, { recursive: true });
const { browser, kind } = await launchAuditBrowser();
const startSize =
    process.env.MIDAS_TABLET === '1' ? { width: 1024, height: 768 } : { width: 844, height: 390 };
const context = await browser.newContext({
    viewport: startSize,
    deviceScaleFactor: Number(process.env.MIDAS_DPR || 2),
    isMobile: true,
    hasTouch: true,
});
await context.addInitScript(() => {
    delete HTMLCanvasElement.prototype.requestPointerLock;
    // Reproduce iOS transferring canvas focus to native on-screen buttons.
    // The page remains focused; this must not become a focus-loss pause.
    document.addEventListener(
        'pointerdown',
        (event) => {
            if (event.target.closest?.('.touch-controls'))
                document.querySelector('#canvas')?.dispatchEvent(new FocusEvent('blur'));
        },
        true,
    );
});
if (kind === 'webkit')
    await context.addInitScript(() => {
        // Desktop WebKit's mobile viewport driver does not expose iOS hardware points.
        Object.defineProperty(Navigator.prototype, 'maxTouchPoints', { get: () => 5 });
    });
await context.addInitScript(viewportModels);
const page = await context.newPage();
if (kind === 'chromium') {
    const focus = await context.newCDPSession(page);
    await focus.send('Emulation.setFocusEmulationEnabled', { enabled: false });
}
// MIDAS_FRAME_GATE=0 plays with the frame pacing's wait off (GE_WEB_FRAME_GATE=0),
// the control for its step below.
const frameGate = process.env.MIDAS_FRAME_GATE !== '0';
await installGameProbe(page, {
    readMemory: true,
    env: frameGate ? {} : { GE_WEB_FRAME_GATE: '0' },
});
await page.addInitScript(observeAudio);
const errors = [];
page.on('pageerror', (error) => errors.push(String(error)));
const tap = async (locator) => {
    await expect(locator).toBeVisible();
    await locator.scrollIntoViewIfNeeded();
    const box = await locator.boundingBox();
    await page.touchscreen.tap(box.x + box.width / 2, box.y + box.height / 2);
};
const action = (name) =>
    page.locator(
        `[data-touch-action="${name}"]${name === 'fire' ? ':not([data-touch-side=left])' : ''}`,
    );
const sample = () =>
    page.evaluate(() => ({
        position: [0, 1, 2].map((axis) => midasAuditGame._portWebGetPlayerPosition(axis)),
        heading: midasAuditGame._portWebGetPlayerHeading(),
        frames: midasAuditGame._portWebGetFrames(),
    }));
const resize = async (width, height) => {
    await page.setViewportSize({ width, height });
    if (kind === 'webkit') {
        // Desktop WebKit's mobile driver changes innerWidth without dispatching
        // the rotation resize event, and retains the old visualViewport size.
        await page.evaluate(() => window.dispatchEvent(new Event('resize')));
    }
    await page.waitForTimeout(400);
};
try {
    await page.goto(origin + '?controls');
    await expect(page.getByLabel('On-screen touch controls')).toBeChecked();
    await expect(page.getByLabel('Touch layout', { exact: true })).toHaveValue('n64');
    await page.locator('#rom-file').setInputFiles(resolve(rom));
    await expect(page.getByRole('button', { name: 'Play GoldenEye' })).toBeEnabled({
        timeout: 90000,
    });
    await tap(page.getByRole('button', { name: 'Play GoldenEye' }));
    // A fresh profile first plays a hidden Dam stage for the weapon icons
    // (FORK-019). Snapshot the settings once that stage is running: it must not
    // write midas.ini at all (FORK-067: it once saved a zeroed save's options).
    await page.waitForFunction(
        () =>
            globalThis.midasAuditGame?._portWebIconStageBusy() &&
            midasAuditGame._portWebGetStage() === 33,
        undefined,
        { timeout: 120000 },
    );
    const readSettings = () =>
        page.evaluate(() =>
            new TextDecoder().decode(midasAuditGame.FS.readFile('/user/midas.ini')),
        );
    const duringIcons = await readSettings();
    console.log('Waiting for native frames at full device pixel ratio');
    await page.waitForFunction(
        () => globalThis.midasAuditGame?._portWebGetGfxTasks() >= 240,
        undefined,
        { timeout: 120000 },
    );
    await expect(page.locator('.touch-controls')).toBeVisible();
    await expect(page.locator('.touch-controls')).toHaveAttribute('data-layout', 'n64');
    await page.evaluate(() => {
        globalThis.touchContextAudit = [];
        const overlay = document.querySelector('.touch-controls');
        const record = () =>
            touchContextAudit.push({
                context: overlay.dataset.context,
                buttons: overlay.querySelectorAll('button').length,
            });
        record();
        new MutationObserver(record).observe(overlay, {
            attributes: true,
            attributeFilter: ['data-context'],
        });
    });
    // The framebuffer fills the game stage at the full device pixel ratio, so the
    // picture covers the screen. A portrait stage gets its full width at 4:3, the
    // narrowest shape the renderer draws without stretching (presentation.ts).
    const filledStage = () =>
        page.evaluate(() => {
            const canvas = document.querySelector('#canvas');
            const stage = canvas.parentElement;
            const box = canvas.getBoundingClientRect();
            const stageBox = stage.getBoundingClientRect();
            const maybeOverlay = document.querySelector('.touch-controls');
            const overlayBox = (maybeOverlay ?? stage).getBoundingClientRect();
            const corner = (rect) => [rect.left, rect.top, rect.width, rect.height];
            const shown = [
                stage.clientWidth,
                Math.min(stage.clientHeight, (stage.clientWidth * 3) / 4),
            ];
            return {
                expected: shown.map((size) => Math.round(size * devicePixelRatio)),
                actual: [canvas.width, canvas.height],
                css: [canvas.clientWidth, canvas.clientHeight],
                stage: [stage.clientWidth, stage.clientHeight],
                // The stage against the window the browser laid out, and the
                // controls against the stage.
                window: [
                    0,
                    0,
                    document.documentElement.clientWidth,
                    document.documentElement.clientHeight,
                ],
                stageBox: corner(stageBox),
                overlayBox: corner(overlayBox),
                lifts: ['left', 'right'].map(
                    (side) =>
                        parseFloat(maybeOverlay?.style.getPropertyValue(`--touch-lift-${side}`)) ||
                        0,
                ),
                covered:
                    Math.abs(box.width - shown[0]) <= 1 && Math.abs(box.height - shown[1]) <= 1,
                dpr: devicePixelRatio,
                settings: new TextDecoder().decode(midasAuditGame.FS.readFile('/user/midas.ini')),
                drawable: [
                    canvas.getContext('webgl2').drawingBufferWidth,
                    canvas.getContext('webgl2').drawingBufferHeight,
                ],
            };
        });
    // maybeVisible is the visible window when the browser's layout is not it.
    const expectFilledStage = async (label, maybeVisible) => {
        // Wait for the stage to reach the window and the picture to reach the
        // stage; a picture that still fits the old stage is not an answer.
        await page
            .waitForFunction(
                (maybeSize) => {
                    const canvas = document.querySelector('#canvas');
                    const stage = canvas.parentElement;
                    const root = document.documentElement;
                    const wanted = maybeSize ?? {
                        width: root.clientWidth,
                        height: root.clientHeight,
                    };
                    const box = stage.getBoundingClientRect();
                    const height = Math.min(stage.clientHeight, (stage.clientWidth * 3) / 4);
                    return (
                        Math.abs(box.width - wanted.width) <= 1 &&
                        Math.abs(box.height - wanted.height) <= 1 &&
                        canvas.width === Math.round(stage.clientWidth * devicePixelRatio) &&
                        canvas.height === Math.round(height * devicePixelRatio)
                    );
                },
                maybeVisible,
                { timeout: 10000 },
            )
            .catch(() => {});
        const state = await filledStage();
        const near = (actual, expected) =>
            actual.every((value, index) => Math.abs(value - expected[index]) <= 1);
        const visible = maybeVisible
            ? [0, 0, maybeVisible.width, maybeVisible.height]
            : state.window;
        assert.ok(
            near(state.stageBox, visible),
            `${label}: stage ${state.stageBox} does not fill the window ${visible}`,
        );
        assert.ok(
            near(state.overlayBox, state.stageBox),
            `${label}: touch controls ${state.overlayBox} are off the stage ${state.stageBox}`,
        );
        assert.deepEqual(
            state.actual,
            state.expected,
            `${label}: framebuffer does not fill the stage`,
        );
        assert.deepEqual(
            state.drawable,
            state.actual,
            `${label}: SDL clamped or double-scaled the framebuffer`,
        );
        assert.ok(
            state.covered,
            `${label}: canvas ${state.css} does not cover stage ${state.stage}`,
        );
        return state;
    };
    const resolution = await expectFilledStage('Start');
    console.log('Retina framebuffer', resolution.actual, 'CSS presentation', resolution.css);
    assert.match(resolution.settings, /mouse_auto_aim=1/);
    // The icon stage must end before navigation and leave midas.ini as it was.
    await page.waitForFunction(() => !midasAuditGame._portWebIconStageBusy(), undefined, {
        timeout: 400000,
    });
    await page.waitForFunction(() => midasAuditGame._portWebGetStage() !== 33, undefined, {
        timeout: 120000,
    });
    const zeroedOptions = /^(auto_aim|sight_on_screen|look_ahead|ammo_on_screen)=0$/m;
    const afterIcons = await readSettings();
    assert.equal(afterIcons, duringIcons, 'The hidden icon stage wrote midas.ini');
    assert.doesNotMatch(afterIcons, zeroedOptions, 'The icon stage switched player options off');
    let filesChecked = false;
    for (let step = 0; step < 24; step++) {
        if (await page.evaluate(() => midasAuditGame._portWebGetStage() === 33)) break;
        await expect(page.locator('.touch-controls button')).toHaveCount(0);
        if (step < 10) await page.screenshot({ path: resolve(output, `navigation-${step}.png`) });
        if (await page.evaluate(() => midasAuditGame._portWebFileMenuMetric(0))) {
            if (!filesChecked) await auditTouchCursor(page, kind, origin);
            filesChecked = true;
            await expect(page.locator('.touch-n64')).toHaveCount(0);
            await expect(
                page.getByRole('button', { name: 'Import Save', exact: true }),
            ).toBeVisible();
            await page.screenshot({ path: resolve(output, 'files.png') });
            const box = await page.locator('#canvas').boundingBox();
            // The first campaign folder is centered within the 4:3 menu band.
            const menuWidth = Math.min(box.width, (box.height * 4) / 3);
            await page.touchscreen.tap(
                box.x + box.width / 2 - menuWidth * 0.25,
                box.y + box.height * 0.32,
            );
        } else {
            const box = await page.locator('#canvas').boundingBox();
            const menuWidth = Math.min(box.width, (box.height * 4) / 3);
            // Native 448x336 cursor coordinates: first mission tile. The same
            // upper-left point selects Agent and advances the briefing pages.
            await page.touchscreen.tap(
                box.x + box.width / 2 - menuWidth / 2 + (menuWidth * 73) / 448,
                box.y + (box.height * 62) / 336,
            );
        }
        await page.waitForTimeout(1800);
    }
    assert.equal(
        await page.evaluate(() => midasAuditGame._portWebGetStage()),
        33,
        'Cursor-only touch navigation did not reach Dam',
    );
    await page.waitForFunction(() => midasAuditGame._portWebControlsLive(), undefined, {
        timeout: 90000,
    });
    await expect(page.locator('.touch-controls')).toHaveAttribute('data-mode', 'game');
    await expect(page.locator('.touch-controls')).toHaveAttribute('data-context', 'game');
    // Entering the first folder seeds the global options from its save.
    assert.doesNotMatch(
        await readSettings(),
        zeroedOptions,
        'A new folder switched player options off',
    );
    const contexts = await page.evaluate(() => touchContextAudit);
    assert.ok(
        contexts.some((entry) => entry.context === 'cinematic'),
        'Intro context was not observed',
    );
    assert.ok(
        contexts
            .filter((entry) => ['navigation', 'cinematic'].includes(entry.context))
            .every((entry) => entry.buttons === 0),
        'HUD appeared before live mission input',
    );
    await expect(page.locator('.touch-n64')).toHaveCSS('animation-name', 'touch-hud-enter');
    await expect(page.locator('.touch-n64')).toHaveCSS('opacity', '1');
    await page.screenshot({ path: resolve(output, 'game-ready.png') });
    assert.ok(filesChecked, 'Files-screen touch navigation was not exercised');
    await expect(page.locator('.touch-n64')).toBeVisible();
    assert.equal(await page.evaluate(() => !!document.pointerLockElement), false);
    await expect(page.locator('.pause-overlay')).toHaveCount(0);
    await expect(page.locator('.mouse-capture-hint')).toHaveCount(0);
    // FORK-120: the game follows the page's frame rate, and says why it is slow.
    console.log('Frame pacing', JSON.stringify(await auditFramePace(page, output, frameGate)));
    const before = await sample();
    await tap(action('aim'));
    await expect(action('aim')).toHaveAttribute('aria-pressed', 'true');
    await page.waitForTimeout(350);
    if (kind === 'chromium') {
        const session = await context.newCDPSession(page);
        const points = new Map();
        const update = async (id, x, y, down) => {
            const existed = points.has(id);
            const ending = points.get(id);
            down ? points.set(id, { id, x, y }) : points.delete(id);
            await session.send('Input.dispatchTouchEvent', {
                type: down ? (existed ? 'touchMove' : 'touchStart') : 'touchEnd',
                touchPoints: down ? [...points.values()] : [ending],
            });
        };
        const stick = await page.locator('.touch-stick').boundingBox();
        const fire = await page
            .getByRole('button', { name: 'Left Z (fire)', exact: true })
            .boundingBox();
        const look = await action('aim').boundingBox();
        const sx = stick.x + stick.width / 2,
            sy = stick.y + stick.height / 2;
        await update(1, sx, sy - stick.height * 0.35, true);
        await update(2, look.x + look.width / 2, look.y + look.height / 2, true);
        await update(3, fire.x + 24, fire.y + 24, true);
        await page.waitForTimeout(1200);
        await update(2, look.x + look.width / 2 + 80, look.y + look.height / 2, true);
        await page.waitForTimeout(250);
        await update(3, 0, 0, false);
        await update(2, 0, 0, false);
        await update(1, 0, 0, false);
        await expect(action('aim')).toHaveAttribute('aria-pressed', 'true');
    } else {
        // The WebKit driver has no multi-contact touchscreen API; exercise real
        // DOM touch-pointer handlers without claiming native iOS input coverage.
        const box = await page.locator('.touch-stick').boundingBox();
        await page.mouse.move(box.x + box.width / 2, box.y + box.height / 2);
        await page.mouse.down();
        await page.mouse.move(box.x + box.width / 2, box.y + 12);
        await page.waitForTimeout(500);
        await page.mouse.up();
    }
    const moved = await sample();
    assert.ok(
        Math.hypot(...moved.position.map((value, i) => value - before.position[i])) > 25,
        'Thumbstick did not move Bond',
    );
    if (kind === 'chromium') {
        assert.ok(Math.abs(moved.heading - before.heading) > 2, 'Touch drag did not turn Bond');
    }
    await tap(action('aim'));
    await tap(action('watch'));
    await expect(page.locator('.touch-controls')).toHaveAttribute('data-mode', 'menu', {
        timeout: 10000,
    });
    await expect(page.locator('.touch-controls')).toHaveAttribute('data-context', 'watch');
    await expect(page.locator('.pause-overlay')).toHaveCount(0);
    await auditTouchWatch(page, context);
    await tap(action('down'));
    await tap(action('watch'));
    await expect(page.locator('.touch-controls')).toHaveAttribute('data-mode', 'game', {
        timeout: 10000,
    });
    await expect(page.locator('.touch-game-hint')).toHaveCount(0);
    await expect(page.locator('.touch-menu-hint')).toHaveCount(0);
    await expect(page.locator('.touch-look span')).toHaveCount(0);
    await expect(page.locator('.touch-stick span')).toHaveCount(0);
    const gadgetsAvailable = await page.evaluate(() => midasAuditGame._portWebTouchHasGadgets());
    await expect(page.getByRole('button', { name: 'Switch gadget', exact: true })).toHaveCount(
        gadgetsAvailable ? 1 : 0,
    );
    console.log(
        'Mission HUD: no helper instructions; gadget shortcut matches live availability',
        gadgetsAvailable,
    );
    await expect(
        page.locator('.touch-controls').getByRole('button', { name: /^(Pause|Options)$/ }),
    ).toHaveCount(0);
    // The overlay deliberately has no browser Pause/Options buttons. Window
    // focus loss must still suspend simulation and offer the normal Resume.
    await page.evaluate(() => window.dispatchEvent(new Event('blur')));
    await expect(page.locator('.pause-overlay')).toBeVisible();
    await expect(page.locator('.touch-controls')).toHaveCount(0);
    const paused = await sample();
    await page.waitForTimeout(700);
    assert.equal((await sample()).frames, paused.frames, 'Touch pause did not stop simulation');
    await tap(page.getByRole('button', { name: 'Resume game' }));
    await expect(page.locator('.touch-controls')).toBeVisible();
    await expect(page.locator('.touch-controls')).toBeVisible();
    const performanceStart = await page.evaluate(() => ({
        time: performance.now(),
        frames: midasAuditGame._portWebGetGfxTasks(),
    }));
    await page.waitForTimeout(1200);
    const performanceEnd = await page.evaluate(() => ({
        time: performance.now(),
        frames: midasAuditGame._portWebGetGfxTasks(),
    }));
    const renderedFps =
        ((performanceEnd.frames - performanceStart.frames) * 1000) /
        (performanceEnd.time - performanceStart.time);
    const audio = await page.evaluate(readAudio);
    const audioAvailable = await page.evaluate(
        () => !!(window.AudioContext || window.webkitAudioContext),
    );
    if (audioAvailable)
        assert.ok(
            audio.some((s) => s.state === 'running' && Math.max(s.peak, s.outputPeak) > 0.00001),
            'Touch gestures did not unlock game audio',
        );
    // Corner lifts once the controls have settled over the picture.
    const settledLifts = async () => {
        await page.waitForTimeout(1500);
        return (await filledStage()).lifts;
    };
    // The browser's bar showing and hiding changes the height alone. It also
    // measures the lifts afresh, so the comparisons below start from a rest.
    await resizeUnreported(page, { width: startSize.width, height: startSize.height - 56 });
    await expectFilledStage('Browser bar shown');
    await reportViewport(page);
    await resizeUnreported(page, startSize);
    await expectFilledStage('Browser bar hidden');
    await reportViewport(page);
    const startLifts = await settledLifts();
    await resize(390, 844);
    for (const element of [page.locator('.touch-stick'), action('fire'), action('watch')]) {
        const box = await element.boundingBox();
        assert.ok(
            box.x >= 0 && box.y >= 0 && box.x + box.width <= 391 && box.y + box.height <= 845,
            'Portrait control cropped',
        );
    }
    const portrait = await expectFilledStage('Portrait rotation');
    await page.screenshot({ path: resolve(output, 'portrait.png') });
    // Back the other way: the picture fills the window again and the controls
    // sit where they did before the rotation.
    await resize(startSize.width, startSize.height);
    const returned = await expectFilledStage('Rotation back');
    const returnedLifts = await settledLifts();
    assert.deepEqual(returnedLifts, startLifts, 'Rotating there and back moved the controls');
    await page.screenshot({ path: resolve(output, 'rotated-back.png') });
    // Rotations the page hears no event for are followed all the same.
    await resizeUnreported(page, { width: 390, height: 844 });
    const unreportedPortrait = await expectFilledStage('Unreported portrait rotation');
    await reportViewport(page);
    await resizeUnreported(page, startSize);
    const unreported = await expectFilledStage('Unreported rotation back');
    assert.deepEqual(
        await settledLifts(),
        startLifts,
        'An unreported rotation there and back moved the controls',
    );
    await reportViewport(page);
    await page.screenshot({ path: resolve(output, 'unreported-back.png') });
    await resize(1024, 768);
    const tablet = await expectFilledStage('Tablet resize');
    await page.screenshot({ path: resolve(output, 'tablet.png') });
    // Chrome on an iPad after a turn: the window is wider and less tall than
    // the layout the browser keeps. The picture follows what is visible.
    const turned = { width: 1400, height: 600 };
    await stickLayout(page, turned);
    const stuck = await expectFilledStage('Window wider than the layout', turned);
    await unstickLayout(page);
    const unstuck = await expectFilledStage('Layout following again');
    assert.deepEqual(errors, []);
    await writeFile(
        resolve(output, 'report.json'),
        JSON.stringify(
            {
                before,
                resolution,
                portrait: { actual: portrait.actual, css: portrait.css },
                returned: { actual: returned.actual, css: returned.css, lifts: returnedLifts },
                unreported: {
                    portrait: unreportedPortrait.actual,
                    back: unreported.actual,
                },
                startLifts,
                tablet: { actual: tablet.actual, css: tablet.css },
                stuck: { actual: stuck.actual, css: stuck.css, after: unstuck.actual },
                renderedFps,
                moved,
                audio,
                audioAvailable,
                errors,
                contexts,
                checks: 'cursor-only startup/menus to Dam, hidden HUD during intro, native input-ready fade, Z firing, thumbstick, Start watch, hidden Pause/Options, focus pause/resume, audio, portrait/tablet bounds, window-filling stage and stage-filling framebuffer after the browser bar and reported and unreported rotations both ways and a layout left narrower than the window, controls on the stage',
                driver:
                    kind === 'webkit'
                        ? 'desktop WebKit: simulated touch capability/resize; single pointer drag'
                        : 'Chromium: simultaneous touch contacts',
            },
            null,
            2,
        ),
    );
    console.log(
        'Touch game: cursor-only menus, hidden intro HUD, engine-ready fade, native actions, watch, audio and portrait/tablet bounds passed',
    );
} catch (error) {
    await writeFile(
        resolve(output, 'layout.json'),
        JSON.stringify(
            await page
                .evaluate(() => ({
                    inner: [innerWidth, innerHeight],
                    visual: [visualViewport?.width, visualViewport?.height],
                    stage: document.querySelector('.game-stage')?.getBoundingClientRect().toJSON(),
                    controls: [...document.querySelectorAll('.touch-controls button')].map((e) => ({
                        name: e.textContent,
                        box: e.getBoundingClientRect().toJSON(),
                    })),
                }))
                .catch(() => ({})),
        ),
    );
    await writeFile(
        resolve(output, 'native-log.txt'),
        await page
            .locator('pre')
            .textContent()
            .catch(() => ''),
    );
    await writeFile(
        resolve(output, 'audio.json'),
        JSON.stringify(
            await page
                .evaluate(() => ({
                    samples: globalThis.midasAudioObservers,
                    state: globalThis.midasAuditGame?.SDL2?.audioContext?.state,
                    metrics: [0, 1, 2, 3, 4, 5, 6, 7, 8, 9].map((i) =>
                        globalThis.midasAuditGame?._portWebGetAudioMetric(i),
                    ),
                }))
                .catch(() => ({})),
        ),
    );
    await page.screenshot({ path: resolve(output, 'failure.png') }).catch(() => {});
    await writeFile(resolve(output, 'failure.txt'), String(error));
    throw error;
} finally {
    await browser.close();
}
