// Two ways a phone or tablet differs from a desktop resize, for the audits.
// Install with addInitScript.
//
// `auditSilentResize`: while set, the page hears no resize, orientation or
// viewport scroll event (desktop WebKit's mobile driver sends none on a turn).
//
// `auditStuckLayout`: the state measured in Chrome on an iPad (iPadOS 27.2,
// Chrome 158) after a turn. The browser keeps the page laid out at the old
// size, which here is the emulated viewport, while the window really is
// `{ width, height }`. As measured there: outerWidth and outerHeight report
// the real window; visualViewport reports the real visible height, but no more
// width than the page itself is wide; and it fires `resize` when that changes.
// `outer` overrides the reported window width, for a browser whose outerWidth
// is not the visible width.
export function viewportModels() {
    const viewport = window.visualViewport;
    let silent = false;
    Object.defineProperty(globalThis, 'auditSilentResize', {
        get: () => silent,
        set: (on) => {
            silent = !!on;
        },
    });
    const swallow = (event) => {
        if (silent && !event.auditModel) event.stopImmediatePropagation();
    };
    for (const target of [window, viewport])
        for (const type of ['resize', 'orientationchange', 'scroll'])
            target?.addEventListener(type, swallow, true);
    if (!viewport) return;
    let maybeStuck;
    const modelled = {
        width: () => Math.min(maybeStuck.width, document.scrollingElement?.scrollWidth ?? 0),
        height: () => maybeStuck.height,
        scale: () => 1,
        offsetLeft: () => 0,
        offsetTop: () => 0,
    };
    for (const [name, value] of Object.entries(modelled)) {
        const read = Object.getOwnPropertyDescriptor(VisualViewport.prototype, name).get;
        Object.defineProperty(viewport, name, {
            get: () => (maybeStuck ? value() : read.call(viewport)),
        });
    }
    for (const [name, side] of [
        ['outerWidth', 'width'],
        ['outerHeight', 'height'],
    ]) {
        const read = Object.getOwnPropertyDescriptor(window, name).get;
        Object.defineProperty(window, name, {
            get: () =>
                maybeStuck
                    ? (side === 'width' && maybeStuck.outer) || maybeStuck[side]
                    : read.call(window),
        });
    }
    // The real visualViewport fires resize when its size changes; so does this one.
    let reported = '';
    const watch = () => {
        if (!maybeStuck) return;
        const now = `${viewport.width}x${viewport.height}`;
        if (now !== reported) {
            reported = now;
            const event = new Event('resize');
            event.auditModel = true;
            viewport.dispatchEvent(event);
        }
        requestAnimationFrame(watch);
    };
    Object.defineProperty(globalThis, 'auditStuckLayout', {
        get: () => maybeStuck,
        set: (real) => {
            const running = !!maybeStuck;
            maybeStuck = real || undefined;
            reported = '';
            if (maybeStuck && !running) requestAnimationFrame(watch);
            if (!maybeStuck) {
                const event = new Event('resize');
                event.auditModel = true;
                viewport.dispatchEvent(event);
            }
        },
    });
}

// Resize the page as a turn, or a browser bar, that fires no event.
export async function resizeUnreported(page, size) {
    await page.evaluate(() => {
        globalThis.auditSilentResize = true;
    });
    await page.setViewportSize(size);
}

export async function reportViewport(page) {
    await page.evaluate(() => {
        globalThis.auditSilentResize = false;
    });
}

// The window really is `real` while the browser's layout stays as it is.
export async function stickLayout(page, real) {
    await page.evaluate((size) => {
        globalThis.auditStuckLayout = size;
    }, real);
}

export async function unstickLayout(page) {
    await page.evaluate(() => {
        globalThis.auditStuckLayout = undefined;
    });
}
