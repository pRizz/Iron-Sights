// Private real-ROM benchmark runner for the browser build (FORK-085). Plays the
// runs planned by scripts/port/bench/bench_web.py: each one reloads the page
// with its own environment, midas.ini and input route, waits for the game's
// GE_BENCH frame log, and saves it beside the plan. The numbers are worked out
// by `bench_web.py collect`; this tool only launches and collects.
// One browser profile: a first launch prepares the weapon icons, so no run
// waits on that stage. Never upload the output; it is timing data only.
// MIDAS_BENCH_PROFILE=1 (Chromium) also records a CPU profile of each run, from
// the moment the player has control to the end, as <run>.cpuprofile;
// scripts/port/bench/bench_profile_web.py reads it.
// Each run also leaves <run>.log, the game's own log with its `ge: late load:`
// lines, and, when its env has GE_SHOT, <run>.shots.json: the SHA-256 of each
// captured frame, for comparing a change's pictures with the old path's.
// MIDAS_BENCH_RUNTIME=<folder> plays that folder's ProjectMidas.mjs and .wasm
// in place of the served site's, so runtimes linked with different options
// are compared in one site without assembling it again.
// MIDAS_BENCH_YIELDS=1 records the game's functions on the stack each time it
// hands the browser its event loop, as <run>.yields.json (stack: times); the
// pause instrumentation's review reads them (scripts/port/web_asyncify.py).
import assert from 'node:assert/strict';
import { createHash } from 'node:crypto';
import { readFile, writeFile } from 'node:fs/promises';
import { resolve } from 'node:path';
import { expect } from '@playwright/test';
import { launchAuditBrowser } from './browser-choice.mjs';

const [rom, folder, origin = 'http://127.0.0.1:4191/Iron-Sights/'] = process.argv.slice(2);
if (!rom || !folder) throw new Error('Usage: bench-audit.mjs private-rom session-folder [origin]');
const output = resolve(folder);
const plan = JSON.parse(await readFile(resolve(output, 'plan.json'), 'utf8'));
const RUN_TIMEOUT_MS = 10 * 60_000;
const DONE = 'ge: bench: wrote';

// MIDAS_BENCH_YIELDS: at each new pause, the names of the game's functions on
// the stack, innermost first.
const recordYields = process.env.MIDAS_BENCH_YIELDS === '1';
const YIELD_ENTRY = 'handleSleep(startAsync) {';
const YIELD_RECORD = `
    if (Asyncify.state === Asyncify.State.Normal) {
      Error.stackTraceLimit = 400;
      const names = [];
      for (const line of new Error().stack.split('\\n')) {
        const found = /wasm/.test(line) && /at (?:.*\\.wasm\\.)?(.+?) \\(/.exec(line);
        if (found) names.push(found[1]);
      }
      const seen = (globalThis.benchAuditYields ??= {});
      const key = names.join(' < ');
      seen[key] = (seen[key] || 0) + 1;
    }`;
const saveYields = async (name) => {
    if (!recordYields) return;
    const seen = await page.evaluate(() => globalThis.benchAuditYields ?? {});
    await writeFile(resolve(output, name), JSON.stringify(seen, null, 2) + '\n');
};

// What the next game launch takes; the route below reads it at each page load.
let current = { env: {}, ini: null, files: {} };
const { browser, kind } = await launchAuditBrowser({
    angleBackend: process.env.MIDAS_ANGLE || undefined,
});
const page = await browser.newPage({ viewport: { width: 1280, height: 960 } });
const pageErrors = [];
page.on('pageerror', (error) => pageErrors.push(error.stack ?? String(error)));
let wasmDigest = '';
const runtimeFolder = process.env.MIDAS_BENCH_RUNTIME
    ? resolve(process.env.MIDAS_BENCH_RUNTIME)
    : null;
if (runtimeFolder) {
    // The launcher checks the download against the site's manifest: give it
    // the played runtime's size and hash.
    const wasm = await readFile(resolve(runtimeFolder, 'ProjectMidas.wasm'));
    await page.route('**/runtime-manifest.json', async (route) => {
        const response = await route.fetch();
        const manifest = await response.json();
        manifest.wasmBytes = wasm.length;
        manifest.wasmSHA256 = createHash('sha256').update(wasm).digest('hex');
        await route.fulfill({ response, body: JSON.stringify(manifest) });
    });
}
await page.route('**/runtime/*/ProjectMidas.wasm', async (route) => {
    const response = await route.fetch();
    const body = runtimeFolder
        ? await readFile(resolve(runtimeFolder, 'ProjectMidas.wasm'))
        : await response.body();
    wasmDigest ||= createHash('sha256').update(body).digest('hex');
    await route.fulfill({ response, body });
});
await page.route('**/runtime/*/ProjectMidas.mjs', async (route) => {
    const response = await route.fetch();
    let source = runtimeFolder
        ? await readFile(resolve(runtimeFolder, 'ProjectMidas.mjs'), 'utf8')
        : await response.text();
    assert.ok(source.includes('export default createMidas;'));
    if (recordYields) {
        assert.ok(source.includes(YIELD_ENTRY), 'The runtime has no pause entry to record');
        source = source.replace(YIELD_ENTRY, YIELD_ENTRY + YIELD_RECORD);
    }
    await route.fulfill({
        response,
        body: source.replace(
            'export default createMidas;',
            `export default async function(options) {
    globalThis.benchAuditLog = [];
    for (const key of ['print', 'printErr']) {
        const originalPrint = options[key];
        options[key] = function(line) { benchAuditLog.push(line); originalPrint(line); };
    }
    const previous = options.preRun;
    options.preRun = (module) => {
        previous?.(module);
        Object.assign(module.ENV, ${JSON.stringify(current.env)});
    };
    const game = await createMidas(options);
    globalThis.benchAuditGame = game;
    const original = game.callMain;
    game.callMain = function(args) {
        const ini = ${JSON.stringify(current.ini)};
        if (ini !== null) game.FS.writeFile('/user/midas.ini', ini);
        for (const [path, text] of Object.entries(${JSON.stringify(current.files)}))
            game.FS.writeFile(path, text);
        return original(args);
    };
    return game;
}`,
        ),
    });
});

// Clear the startup screen and any paused overlay so the game runs.
async function keepRunning(deadlineMs) {
    const end = Date.now() + deadlineMs;
    while (Date.now() < end) {
        const startup = await page.locator('section.startup-screen').count();
        for (const label of ['Resume startup', 'Resume game']) {
            const button = page.getByRole('button', { name: label });
            if (await button.isVisible().catch(() => false))
                await button.click({ timeout: 2000 }).catch(() => {});
        }
        const close = page.locator('.controls-close');
        if (await close.isVisible().catch(() => false))
            await close.click({ timeout: 2000 }).catch(() => {});
        if (!startup) return true;
        await page.waitForTimeout(500);
    }
    return false;
}

const gameLog = () => page.evaluate(() => globalThis.benchAuditLog ?? []);
const started = () =>
    page.waitForFunction(() => globalThis.benchAuditGame?._portWebGetGfxTasks() > 3, undefined, {
        timeout: 120_000,
    });

async function firstLaunch() {
    // MIDAS_BENCH_FIRST_ENV: a JSON object of GE_ variables for the first
    // launch, whose log (first-launch.log) holds a new browser profile's
    // cold shader preparation time.
    current = {
        env: JSON.parse(process.env.MIDAS_BENCH_FIRST_ENV ?? '{}'),
        ini: '[display]\nmaxfps=60\nmusic_volume=0\nsfx_volume=0\n',
        files: {},
    };
    await page.goto(origin + '?controls');
    await page.locator('#rom-file').setInputFiles(resolve(rom));
    const play = page.getByRole('button', { name: 'Play GoldenEye' });
    await expect(play).toBeEnabled({ timeout: 90_000 });
    await play.click();
    await started();
    // The launcher drops its startup screen after 90 s even if the icon stage
    // (paused with the page) has not finished; wait for the stage itself.
    const iconsEnd = Date.now() + 300_000;
    while (Date.now() < iconsEnd) {
        await keepRunning(5000);
        if (!(await page.evaluate(() => benchAuditGame._portWebIconStageBusy()))) break;
    }
    assert.ok(await keepRunning(60_000), 'The first launch never left its startup screen');
    assert.equal(await page.evaluate(() => benchAuditGame._portWebIconStageBusy()), 0);
    await page.waitForTimeout(3000); // the icon cache reaches IndexedDB
    await writeFile(resolve(output, 'first-launch.log'), (await gameLog()).join('\n') + '\n');
    await saveYields('first-launch.yields.json');
}

const profiling = process.env.MIDAS_BENCH_PROFILE === '1';
const cdp = profiling ? await page.context().newCDPSession(page) : null;
const frameCount = () => page.evaluate(() => benchAuditGame._portWebGetGfxTasks());

async function startProfile() {
    await page.waitForFunction(() => globalThis.benchAuditGame._portWebControlsLive(), undefined, {
        timeout: 120_000,
    });
    await cdp.send('Profiler.enable');
    await cdp.send('Profiler.setSamplingInterval', { interval: 250 });
    await cdp.send('Profiler.start');
    return frameCount();
}

async function stopProfile(run, firstFrame) {
    const lastFrame = await frameCount();
    const { profile } = await cdp.send('Profiler.stop');
    profile.midasFrames = lastFrame - firstFrame;
    await writeFile(
        resolve(output, run.log_name.replace(/\.csv$/, '.cpuprofile')),
        JSON.stringify(profile),
    );
}

async function measure(run) {
    current = { env: run.env, ini: run.ini, files: { [run.route_path]: run.route } };
    await page.goto(origin);
    await started();
    const firstFrame = profiling ? await startProfile() : 0;
    const end = Date.now() + RUN_TIMEOUT_MS;
    while (Date.now() < end) {
        await keepRunning(2000);
        if ((await gameLog()).some((line) => line.startsWith(DONE))) break;
        await page.waitForTimeout(1000);
    }
    if (profiling) await stopProfile(run, firstFrame);
    const log = await gameLog();
    assert.ok(
        log.some((line) => line.startsWith(DONE)),
        `${run.log_name}: no frame log after ${RUN_TIMEOUT_MS / 60_000} minutes`,
    );
    const frames = await page.evaluate(
        (path) => benchAuditGame.FS.readFile(path, { encoding: 'utf8' }),
        run.frame_log,
    );
    await writeFile(resolve(output, run.log_name), frames);
    // The game's own log, for its `ge: late load:` lines (FORK-130): what a
    // slow frame of the run was doing.
    await writeFile(resolve(output, run.log_name.replace(/\.csv$/, '.log')), log.join('\n') + '\n');
    await saveYields(run.log_name.replace(/\.csv$/, '.yields.json'));
    // GE_SHOT pictures, when the run's env asks for them: each one's SHA-256,
    // so a change's pictures can be compared with the old path's. The
    // pictures themselves are kept only with MIDAS_BENCH_KEEP_SHOTS=1, as
    // <run>.shot_N.bmp, for looking at a frame whose hash differs. They are
    // the game's pictures: they stay in the ignored build folder.
    const kept = {};
    const shots = await page.evaluate(async (keep) => {
        const fs = benchAuditGame.FS;
        const found = {};
        const pictures = {};
        for (const name of fs
            .readdir(fs.cwd())
            .filter((entry) => /^shot_\d+\.bmp$/.test(entry))
            .sort()) {
            const digest = await crypto.subtle.digest('SHA-256', fs.readFile(name));
            found[name] = Array.from(new Uint8Array(digest), (byte) =>
                byte.toString(16).padStart(2, '0'),
            ).join('');
            if (keep) {
                const bytes = fs.readFile(name);
                let text = '';
                for (let at = 0; at < bytes.length; at += 0x8000)
                    text += String.fromCharCode(...bytes.subarray(at, at + 0x8000));
                pictures[name] = btoa(text);
            }
            fs.unlink(name);
        }
        return { found, pictures };
    }, process.env.MIDAS_BENCH_KEEP_SHOTS === '1');
    Object.assign(kept, shots.pictures);
    for (const [name, text] of Object.entries(kept))
        await writeFile(
            resolve(output, run.log_name.replace(/\.csv$/, '.' + name)),
            Buffer.from(text, 'base64'),
        );
    if (Object.keys(shots.found).length)
        await writeFile(
            resolve(output, run.log_name.replace(/\.csv$/, '.shots.json')),
            JSON.stringify(shots.found, null, 2) + '\n',
        );
    return log;
}

async function hostFacts(log) {
    const facts = await page.evaluate(() => {
        const gl = document.createElement('canvas').getContext('webgl2');
        const debug = gl?.getExtension('WEBGL_debug_renderer_info');
        const canvas = document.querySelector('#canvas');
        return {
            renderer: debug ? gl.getParameter(debug.UNMASKED_RENDERER_WEBGL) : 'masked',
            canvas: canvas ? `${canvas.width}x${canvas.height}` : 'unknown',
            platform: navigator.platform,
            threads: navigator.hardwareConcurrency,
        };
    });
    const manifest = await fetch(new URL('runtime-manifest.json', origin))
        .then((response) => response.json())
        .catch(() => ({}));
    return {
        ...facts,
        browser: `${kind} ${browser.version()}`,
        headed: process.env.MIDAS_HEADED === '1',
        runtime: manifest.version ?? 'unknown',
        wasm_sha256: wasmDigest,
        build: log.find((line) => line.startsWith('ge: sys: build ')) ?? 'unknown',
    };
}

let failure;
let lastLog = [];
try {
    await firstLaunch();
    for (const [index, run] of plan.runs.entries()) {
        const begun = Date.now();
        lastLog = await measure(run);
        console.log(
            `${index + 1}/${plan.runs.length} ${run.log_name} ${((Date.now() - begun) / 1000).toFixed(0)} s`,
        );
    }
    await writeFile(
        resolve(output, 'host.json'),
        JSON.stringify(await hostFacts(lastLog), null, 2) + '\n',
    );
} catch (error) {
    failure = error;
    await page.screenshot({ path: resolve(output, 'failure.png') }).catch(() => {});
    await saveYields('failure.yields.json').catch(() => {});
    await writeFile(
        resolve(output, 'failure-log.txt'),
        (await gameLog().catch(() => lastLog)).join('\n') +
            pageErrors.map((error) => '\npage error: ' + error).join(''),
    );
} finally {
    await browser.close();
}
if (failure) throw failure;
assert.deepEqual(pageErrors, [], 'Page errors: ' + pageErrors.join('; '));
