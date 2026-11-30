// The part of the window a touch player can see, for the game stage and the
// controls over it.
//
// On a phone or tablet the browser's layout is not always that. Chrome on an
// iPad (a WKWebView; measured on iPadOS 27.2 with Chrome 158, 2026-11-29) keeps
// the page laid out at its portrait size after a turn to landscape: the fixed
// box, innerWidth, 100dvw and visualViewport all stay 820 wide in a window 1180
// wide, over a layout 1042 tall with 682 of it visible. Two readings were right
// there: visualViewport's height, and outerWidth. So in touch play:
//  - the stage takes visualViewport's box, which is what is visible;
//  - what is visible cannot be wider than the page, so when the window
//    (outerWidth) is wider the page is widened to it, and visualViewport then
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

// The page's own extra width, and the trial that is finding out whether it helps.
export type Widener = {
    /** CSS pixels the page is held to; 0 for none. */
    width: number;
    /** A window width being tried, the visible width it started from and the width to go back to. */
    maybeTrial?: { hint: number; from: number; back: number };
    /** A window-to-visible ratio that widening did not help. */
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
    const maybeRejected = state.maybeRejected;
    if (maybeVisible === undefined) return { width: 0, maybeRejected };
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
    const ratio = outer / maybeVisible;
    const refused = maybeRejected !== undefined && Math.abs(ratio - maybeRejected) < 0.02;
    if (!wider || refused) return { width, maybeRejected };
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
    const { hint, from, back } = state.maybeTrial;
    return { width: back, maybeRejected: hint / from };
}

// A browser answers a wider page within a few frames; past this it will not.
const TRIAL_MS = 1000;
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
    let widener = NO_WIDENER;
    let expiry = 0;
    const playing = () =>
        stage.classList.contains('touch-mode') &&
        !maybeExperience?.classList.contains('controls-open');
    const publish = (maybeBox: ViewBox | undefined) => {
        for (const side of VIEW_SIDES) {
            const name = `--touch-view-${side}`;
            const value = maybeBox ? `${maybeBox[side]}px` : '';
            if (stage.style.getPropertyValue(name) === value) continue;
            if (value) stage.style.setProperty(name, value);
            else stage.style.removeProperty(name);
        }
    };
    const widen = (next: Widener) => {
        if (next.width !== widener.width) {
            if (next.width > 0) {
                spacer.style.width = `${next.width}px`;
                if (!spacer.isConnected) document.body.append(spacer);
            } else spacer.remove();
        }
        if (!next.maybeTrial) window.clearTimeout(expiry);
        else if (next.maybeTrial !== widener.maybeTrial) {
            window.clearTimeout(expiry);
            expiry = window.setTimeout(() => {
                widen(expireWidener(widener));
                update();
            }, TRIAL_MS);
        }
        widener = next;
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
        publish(maybeBox);
        widen(
            stepWidener(widener, {
                outer: coarse.matches ? window.outerWidth : 0,
                layout: document.documentElement.clientWidth,
                maybeVisible: maybeBox?.width,
            }),
        );
    };
    // Every signal re-reads everything; none is trusted to arrive, or to be last.
    const layout = new ResizeObserver(update);
    layout.observe(document.documentElement);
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
        window.clearTimeout(expiry);
        spacer.remove();
        publish(undefined);
    };
}
