import { expect, test } from 'bun:test';
import { createCapture } from './capture';
import type { Engine } from './engine';

function captureFixture(touch = false, pointerLock = true, browserRequests = '') {
    const saved = new Map<string, PropertyDescriptor | undefined>();
    const replace = (name: string, value: unknown) => {
        saved.set(name, Object.getOwnPropertyDescriptor(globalThis, name));
        Object.defineProperty(globalThis, name, { configurable: true, value, writable: true });
    };
    const page = Object.assign(new EventTarget(), {
        hidden: false,
        hasFocus: () => true,
        pointerLockElement: null as EventTarget | null,
        exitPointerLock: () => lock(false),
    });
    const window = new EventTarget();
    const requests: unknown[] = [];
    const canvas = Object.assign(new EventTarget(), {
        focus: () => {},
        requestPointerLock: (options?: PointerLockOptions) => {
            requests.push(options);
            if (
                browserRequests === 'denied' ||
                (browserRequests === 'unsupported' && options?.unadjustedMovement)
            ) {
                page.dispatchEvent(new Event('pointerlockerror'));
                return Promise.reject(
                    new DOMException(
                        'capture failed',
                        browserRequests === 'denied' ? 'NotAllowedError' : 'NotSupportedError',
                    ),
                );
            }
            lock(true);
            return Promise.resolve();
        },
    });
    function lock(value: boolean) {
        page.pointerLockElement = value ? canvas : null;
        page.dispatchEvent(new Event('pointerlockchange'));
    }
    const frames = new Map<number, FrameRequestCallback>();
    let next = 0;
    let live = false;
    let deferCapture = false;
    let maybePace: { frames: number; waitedMs: number; toneMapping: boolean } | undefined;
    let release = () => {};
    const pauses: number[] = [];
    class ElementStub extends EventTarget {
        constructor(private files: boolean) {
            super();
        }
        closest(selector: string) {
            return this.files && selector === '.file-save-actions' ? this : null;
        }
    }
    replace('Element', ElementStub);
    replace('document', page);
    replace('window', window);
    replace(
        'ResizeObserver',
        class {
            observe() {}
            disconnect() {}
        },
    );
    replace('requestAnimationFrame', (callback: FrameRequestCallback) => {
        frames.set(++next, callback);
        return next;
    });
    replace('cancelAnimationFrame', (id: number) => frames.delete(id));
    const engine = {
        status: () => ({ kind: 'ready' }),
        onPointerRelease: (callback: () => void) => {
            release = callback;
        },
        maybeGame: () => ({
            _portWebSetPaused: (value: number) => pauses.push(value),
            _portWebControlsLive: () => Number(live),
            _portWebGetGfxTasks: () => maybePace?.frames ?? 100,
            ...(maybePace && {
                _portWebPaceMetric: (which: number) => (which === 3 ? maybePace!.waitedMs : 0),
                _portWebToneMapping: () => Number(maybePace!.toneMapping),
            }),
            _portWebCaptureMouse: () => {
                if (browserRequests) {
                    void canvas.requestPointerLock();
                    return 0;
                }
                if (!deferCapture) lock(true);
                return 0;
            },
        }),
    } as unknown as Engine;
    if (!pointerLock) delete (canvas as Partial<typeof canvas>).requestPointerLock;
    const capture = createCapture(
        engine,
        () => true,
        () => touch,
    );
    const detach = capture.attach(canvas as unknown as HTMLCanvasElement);
    return {
        capture,
        requests,
        pauses,
        window,
        canvas,
        target: (files: boolean) => new ElementStub(files),
        lock,
        release: () => release(),
        deferCapture: () => {
            deferCapture = true;
        },
        rejectCapture: () => page.dispatchEvent(new Event('pointerlockerror')),
        live: (value: boolean) => {
            live = value;
        },
        pace: (value: typeof maybePace) => {
            maybePace = value;
        },
        step: (now = performance.now()) => {
            const pending = [...frames.values()];
            frames.clear();
            for (const callback of pending) callback(now);
        },
        dispose: () => {
            detach();
            for (const [name, descriptor] of saved) {
                if (descriptor) Object.defineProperty(globalThis, name, descriptor);
                else Reflect.deleteProperty(globalThis, name);
            }
        },
    };
}

test('cutscene-to-control arrival keeps simulation live while waiting for a capture gesture', () => {
    const fixture = captureFixture();
    try {
        fixture.step();
        fixture.live(true);
        fixture.step();
        fixture.step();
        expect(fixture.capture.state().kind).toBe('mouse-free');
        expect(fixture.pauses).toEqual([]);
    } finally {
        fixture.dispose();
    }
});

test('active play exposes one temporary hitch notice after a long frame', () => {
    const fixture = captureFixture(true, false);
    try {
        fixture.live(true);
        fixture.step(0);
        fixture.step(5000);
        fixture.step(5016);
        fixture.step(6016);
        expect(fixture.capture.hitchNotice()).toBe(true);
        fixture.step(8016);
        expect(fixture.capture.hitchNotice()).toBe(true);
    } finally {
        fixture.dispose();
    }
});

// Seconds of play at 25 frames a second, half of each spent waiting for the page.
function playSlowly(fixture: ReturnType<typeof captureFixture>, from: number, seconds: number) {
    for (let now = from; now <= from + seconds * 1000; now += 250) {
        fixture.pace({ frames: now / 40, waitedMs: now / 2, toneMapping: true });
        fixture.step(now);
    }
}

test('touch play that waits for the page shows the slow-picture notice once', () => {
    const fixture = captureFixture(true, false);
    try {
        fixture.live(true);
        playSlowly(fixture, 0, 4);
        expect(fixture.capture.slowPictureNotice()).toBe(false);
        playSlowly(fixture, 4250, 2);
        expect(fixture.capture.slowPictureNotice()).toBe(true);
        fixture.capture.pause('manual');
        expect(fixture.capture.slowPictureNotice()).toBe(false);
    } finally {
        fixture.dispose();
    }
});

test('mouse play and a runtime without the counters show no slow-picture notice', () => {
    const mouse = captureFixture();
    try {
        mouse.live(true);
        mouse.lock(true);
        playSlowly(mouse, 0, 10);
        expect(mouse.capture.state().kind).toBe('playing');
        expect(mouse.capture.slowPictureNotice()).toBe(false);
    } finally {
        mouse.dispose();
    }
    const old = captureFixture(true, false);
    try {
        old.live(true);
        for (let now = 0; now <= 10000; now += 250) old.step(now);
        expect(old.capture.slowPictureNotice()).toBe(false);
    } finally {
        old.dispose();
    }
});

test('touch resumes without Pointer Lock and keeps real focus pause', async () => {
    const fixture = captureFixture(true, false);
    try {
        fixture.live(true);
        await fixture.capture.resume();
        fixture.step();
        expect(fixture.capture.state()).toEqual({ kind: 'playing' });
        fixture.window.dispatchEvent(new Event('blur'));
        expect(fixture.capture.state()).toEqual({ kind: 'paused', reason: 'focus' });
        await fixture.capture.resume();
        expect(fixture.capture.state()).toEqual({ kind: 'playing' });
        fixture.live(false);
        fixture.step();
        expect(fixture.capture.state()).toEqual({ kind: 'menu' });
    } finally {
        fixture.dispose();
    }
});

test('an intentional watch release and return do not become focus-loss pauses', () => {
    const fixture = captureFixture();
    try {
        fixture.live(true);
        fixture.lock(true);
        fixture.step();
        fixture.live(false);
        fixture.release();
        fixture.step();
        expect(fixture.capture.state().kind).toBe('menu');
        fixture.live(true);
        fixture.step();
        expect(fixture.capture.state().kind).toBe('mouse-free');
        expect(fixture.pauses).toEqual([]);
    } finally {
        fixture.dispose();
    }
});

test('unexpected mouse release still pauses and an explicit gesture recovers capture', async () => {
    const fixture = captureFixture();
    try {
        fixture.live(true);
        fixture.lock(true);
        fixture.step();
        fixture.lock(false);
        expect(fixture.capture.state()).toEqual({ kind: 'paused', reason: 'mouse' });
        await fixture.capture.resume();
        expect(fixture.capture.state().kind).toBe('playing');
        expect(fixture.pauses).toEqual([1, 0]);
    } finally {
        fixture.dispose();
    }
});

test('real window focus loss still pauses the game', () => {
    const fixture = captureFixture();
    try {
        fixture.live(true);
        fixture.step();
        fixture.window.dispatchEvent(new Event('blur'));
        expect(fixture.capture.state()).toEqual({ kind: 'paused', reason: 'focus' });
        expect(fixture.pauses).toEqual([1]);
    } finally {
        fixture.dispose();
    }
});

test('capture rejection cannot overwrite a real focus pause that arrived while capture was pending', async () => {
    const fixture = captureFixture();
    try {
        fixture.live(true);
        fixture.step();
        fixture.deferCapture();
        const pending = fixture.capture.resume();
        fixture.window.dispatchEvent(new Event('blur'));
        fixture.rejectCapture();
        await pending;
        expect(fixture.capture.state()).toEqual({ kind: 'paused', reason: 'focus' });
    } finally {
        fixture.dispose();
    }
});

test('raw-mode pointerlockerror does not abort a successful compatibility retry', async () => {
    const fixture = captureFixture(false, true, 'unsupported');
    try {
        fixture.live(true);
        await fixture.capture.resume();
        expect(fixture.requests).toEqual([{ unadjustedMovement: true }, undefined]);
        expect(fixture.capture.state().kind).toBe('playing');
        expect(fixture.capture.notice()).toBe('');
    } finally {
        fixture.dispose();
    }
});

test('terminal promise rejection still reports capture failure', async () => {
    const fixture = captureFixture(false, true, 'denied');
    try {
        fixture.live(true);
        await fixture.capture.resume();
        expect(fixture.requests).toEqual([{ unadjustedMovement: true }]);
        expect(fixture.capture.state().kind).toBe('mouse-free');
        expect(fixture.capture.notice()).toContain('capture was refused');
    } finally {
        fixture.dispose();
    }
});

test('Enter remains a native Start gesture instead of requesting mouse capture', () => {
    const fixture = captureFixture();
    try {
        fixture.live(true);
        fixture.step();
        fixture.canvas.dispatchEvent(Object.assign(new Event('keydown'), { key: 'Enter' }));
        expect(fixture.capture.state().kind).toBe('mouse-free');
        expect(fixture.pauses).toEqual([]);
    } finally {
        fixture.dispose();
    }
});

test('touch controls can take canvas focus without pausing; page focus loss still pauses', async () => {
    const fixture = captureFixture(true, false);
    try {
        fixture.live(true);
        await fixture.capture.resume();
        fixture.canvas.dispatchEvent(new Event('blur'));
        expect(fixture.capture.state().kind).toBe('playing');
        fixture.window.dispatchEvent(new Event('blur'));
        expect(fixture.capture.state()).toEqual({ kind: 'paused', reason: 'focus' });
    } finally {
        fixture.dispose();
    }
});

test('Files action focus stays in the native menu while unrelated canvas blur still pauses', async () => {
    // Arrange: native menus do not need Pointer Lock.
    const fixture = captureFixture();
    try {
        await fixture.capture.resume();
        // Act: focus a browser target belonging to the native Files menu.
        fixture.canvas.dispatchEvent(
            Object.assign(new Event('blur'), { relatedTarget: fixture.target(true) }),
        );
        // Assert: only the scoped menu target is exempt from focus pause.
        expect(fixture.capture.state().kind).toBe('menu');
        fixture.canvas.dispatchEvent(
            Object.assign(new Event('blur'), { relatedTarget: fixture.target(false) }),
        );
        expect(fixture.capture.state()).toEqual({ kind: 'paused', reason: 'focus' });
    } finally {
        fixture.dispose();
    }
});
