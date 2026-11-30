// The part of the window a touch player can see, for the game stage and the
// controls over it.
//
// On a phone or tablet the browser's layout is not always that. Chrome on an
// iPad (a WKWebView; measured on iPadOS 27.2 with Chrome 158, 2026-11-29) keeps
// the page laid out at its portrait size after a turn to landscape: the fixed
// box, innerWidth, 100dvw and visualViewport all stay 820 wide in a window 1180
// wide, over a layout 1042 tall with 682 of it visible. Two readings were right
// there: visualViewport's height, and outerWidth. So in touch play:
//  - where visualViewport's box is not the browser's own fixed box, the stage
//    takes it, and so do the room, the startup screen, dialogs and hints (it
//    is published on the page's root for all of them). Where the two agree
//    nothing is published and layout places every screen itself, at once;
//  - what is visible cannot be wider than the page, so when the layout is one
//    made for another window (taller than this whole window) and the window
//    (outerWidth) is wider, the page is widened to it, and visualViewport then
//    says how much of that width is really on screen.

export type VisualReading = {
    left: number;
    top: number;
    width: number;
    height: number;
    scale: number;
};
export type ViewBox = { left: number; top: number; width: number; height: number };

// The visible box in layout coordinates, or nothing when only the browser's
// layout can say: no visualViewport, or a pinch zoom, which must not resize
// the game.
export function visibleBox(maybeVisual: VisualReading | undefined): ViewBox | undefined {
    if (!maybeVisual) return undefined;
    const { left, top, width, height, scale } = maybeVisual;
    if (![left, top, width, height, scale].every(Number.isFinite)) return undefined;
    if (Math.abs(scale - 1) > 0.01 || width < 1 || height < 1) return undefined;
    return { left, top, width, height };
}

// Whether the browser's own fixed box is already the visible one. A published
// box follows the window a frame late, so it is published only when needed.
export function fillsLayout(box: ViewBox, layout: { width: number; height: number }): boolean {
    const near = (a: number, b: number) => Math.abs(a - b) <= 0.5;
    return (
        near(box.left, 0) &&
        near(box.top, 0) &&
        near(box.width, layout.width) &&
        near(box.height, layout.height)
    );
}

// A layout taller than the whole window was made for another window: the
// browser did not lay the page out again after a turn (1042 in a window 820
// tall on the iPad). Only then is the window's width worth trying.
export function layoutIsForeign(layoutHeight: number, windowHeight: number): boolean {
    return Number.isFinite(windowHeight) && windowHeight > 0 && layoutHeight > windowHeight + 1;
}

// The page's own extra width, and the trial that is finding out whether it helps.
export type Widener = {
    /** CSS pixels the page is held to; 0 for none. */
    width: number;
    /** A window width being tried, the visible width it started from and the width to go back to. */
    maybeTrial?: { hint: number; from: number; back: number };
    /** A window width that widening did not help, until the window is another width. */
    maybeRejected?: number;
};
export const NO_WIDENER: Widener = { width: 0 };

export type WidthReading = {
    /** The window's width (outerWidth), or 0 when it is not to be used. */
    outer: number;
    /** The width the browser laid the page out at. */
    layout: number;
    /** The visible width, or nothing when it is unknown. */
    maybeVisible: number | undefined;
};

// One reading later: keep, trim, try or settle the page's extra width.
export function stepWidener(state: Widener, reading: WidthReading): Widener {
    const { outer, layout, maybeVisible } = reading;
    // A refusal lasts while the window keeps that width; the next turn tries again.
    const maybeRejected = state.maybeRejected === outer ? outer : undefined;
    // No reading (a zoom): hold nothing. A zoom that began under a trial is the
    // browser shrinking a page it found too wide, so that width is refused.
    if (maybeVisible === undefined)
        return { width: 0, maybeRejected: state.maybeTrial?.hint ?? maybeRejected };
    // The trial ends when more became visible; it expires otherwise.
    if (state.maybeTrial && maybeVisible <= state.maybeTrial.from + 1) return state;
    // Never wider than what is visible, or the page would pan sideways, and
    // not at all once the browser's own layout is that wide.
    const held = Math.min(state.maybeTrial ? maybeVisible : state.width, maybeVisible);
    const width = held > layout + 1 ? held : 0;
    if (state.maybeTrial) return { width, maybeRejected };
    // A window wider than both what is visible and the layout: the browser
    // did not lay the page out again for it.
    const wider = Number.isFinite(outer) && outer > maybeVisible + 1 && outer > layout + 1;
    if (!wider || maybeRejected !== undefined) return { width, maybeRejected };
    return {
        width: outer,
        maybeTrial: { hint: outer, from: maybeVisible, back: width },
        maybeRejected,
    };
}

// A trial that showed nothing more: the window width was not the visible one
// (a zoomed desktop window, a browser that reports it in other units).
export function expireWidener(state: Widener): Widener {
    if (!state.maybeTrial) return state;
    const { hint, back } = state.maybeTrial;
    return { width: back, maybeRejected: hint };
}

// A browser answers a wider page within a few frames (three, 47 ms, on the
// iPad). A trial is given up after both this long and this many frames: time
// alone would let a game stall end it, and frames alone last a minute where a
// frame takes a second.
const TRIAL_MS = 1000;
const TRIAL_FRAMES = 12;
const VIEW_SIDES = ['left', 'top', 'width', 'height'] as const;

export function observeTouchViewport(stage: HTMLElement): () => void {
    const maybeViewport = window.visualViewport ?? undefined;
    const maybeExperience = stage.closest('.experience') ?? undefined;
    const coarse = matchMedia('(pointer: coarse)');
    // In the page's flow, outside every clipped box, so it widens the document.
    const spacer = document.createElement('div');
    spacer.className = 'view-widener';
    spacer.setAttribute('aria-hidden', 'true');
    spacer.style.cssText =
        'position:absolute;left:0;top:0;height:1px;visibility:hidden;pointer-events:none';
    // The browser's own fixed box, which every screen falls back to.
    const probe = document.createElement('div');
    probe.setAttribute('aria-hidden', 'true');
    probe.style.cssText = 'position:fixed;inset:0;visibility:hidden;pointer-events:none';
    document.body.append(probe);
    let widener = NO_WIDENER;
    let trialFrame = 0;
    let trialFramesLeft = 0;
    let trialBegan = 0;
    const countTrial = () => {
        trialFrame = 0;
        if (!widener.maybeTrial) return;
        if (--trialFramesLeft > 0 || performance.now() - trialBegan < TRIAL_MS) {
            trialFrame = requestAnimationFrame(countTrial);
            return;
        }
        widen(expireWidener(widener));
        update();
    };
    const playing = () =>
        stage.classList.contains('touch-mode') &&
        !maybeExperience?.classList.contains('controls-open');
    // On the page's root, so every screen over the window inherits the box.
    const holder = maybeExperience instanceof HTMLElement ? maybeExperience : stage;
    const publish = (maybeBox: ViewBox | undefined) => {
        for (const side of VIEW_SIDES) {
            const name = `--touch-view-${side}`;
            const value = maybeBox ? `${maybeBox[side]}px` : '';
            if (holder.style.getPropertyValue(name) === value) continue;
            if (value) holder.style.setProperty(name, value);
            else holder.style.removeProperty(name);
        }
    };
    const widen = (next: Widener) => {
        if (next.width !== widener.width) {
            if (next.width > 0) {
                spacer.style.width = `${next.width}px`;
                if (!spacer.isConnected) document.body.append(spacer);
            } else spacer.remove();
        }
        const begun = next.maybeTrial && next.maybeTrial !== widener.maybeTrial;
        widener = next;
        if (!next.maybeTrial || begun) cancelAnimationFrame(trialFrame);
        if (begun) {
            trialFramesLeft = TRIAL_FRAMES;
            trialBegan = performance.now();
            trialFrame = requestAnimationFrame(countTrial);
        }
    };
    const update = () => {
        const maybeBox = playing()
            ? visibleBox(
                  maybeViewport && {
                      left: maybeViewport.offsetLeft,
                      top: maybeViewport.offsetTop,
                      width: maybeViewport.width,
                      height: maybeViewport.height,
                      scale: maybeViewport.scale,
                  },
              )
            : undefined;
        const fixed = probe.getBoundingClientRect();
        publish(maybeBox && !fillsLayout(maybeBox, fixed) ? maybeBox : undefined);
        const root = document.documentElement;
        const foreign = layoutIsForeign(root.clientHeight, window.outerHeight);
        widen(
            stepWidener(widener, {
                outer: coarse.matches && foreign ? window.outerWidth : 0,
                layout: root.clientWidth,
                maybeVisible: maybeBox?.width,
            }),
        );
    };
    // Every signal re-reads everything; none is trusted to arrive, or to be last.
    const layout = new ResizeObserver(update);
    layout.observe(document.documentElement);
    layout.observe(probe);
    const modes = new MutationObserver(update);
    modes.observe(stage, { attributes: true, attributeFilter: ['class'] });
    if (maybeExperience)
        modes.observe(maybeExperience, { attributes: true, attributeFilter: ['class'] });
    const windowEvents = ['resize', 'orientationchange', 'pageshow'] as const;
    const viewportEvents = ['resize', 'scroll'] as const;
    for (const type of windowEvents) window.addEventListener(type, update);
    for (const type of viewportEvents) maybeViewport?.addEventListener(type, update);
    document.addEventListener('fullscreenchange', update);
    coarse.addEventListener('change', update);
    update();
    return () => {
        layout.disconnect();
        modes.disconnect();
        for (const type of windowEvents) window.removeEventListener(type, update);
        for (const type of viewportEvents) maybeViewport?.removeEventListener(type, update);
        document.removeEventListener('fullscreenchange', update);
        coarse.removeEventListener('change', update);
        cancelAnimationFrame(trialFrame);
        spacer.remove();
        probe.remove();
        publish(undefined);
    };
}
