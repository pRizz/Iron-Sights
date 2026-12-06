import { expect, test } from 'bun:test';
import {
    expireWidener,
    fillsLayout,
    layoutIsForeign,
    NO_WIDENER,
    stepWidener,
    visibleBox,
    type Widener,
} from './touch-viewport';

const visual = (width: number, height: number, scale = 1, top = 0) => ({
    left: 0,
    top,
    width,
    height,
    scale,
});

test('the stage is what visualViewport shows, where it is shown', () => {
    expect(visibleBox(visual(820, 682, 1, 290))).toEqual({
        left: 0,
        top: 290,
        width: 820,
        height: 682,
    });
});

test('a pinch zoom, a missing or a broken reading leaves the stage to the layout', () => {
    expect(visibleBox(undefined)).toBeUndefined();
    expect(visibleBox(visual(410, 341, 2))).toBeUndefined();
    expect(visibleBox(visual(0, 682))).toBeUndefined();
    expect(visibleBox(visual(Number.NaN, 682))).toBeUndefined();
});

test("a box that is the layout's own is not published", () => {
    const layout = { width: 390, height: 844 };
    expect(fillsLayout({ left: 0, top: 0, width: 390, height: 844 }, layout)).toBe(true);
    // The iPad after a turn, a keyboard, a scrolled visual viewport.
    expect(
        fillsLayout({ left: 0, top: 0, width: 1180, height: 682 }, { width: 1180, height: 1042 }),
    ).toBe(false);
    expect(fillsLayout({ left: 0, top: 0, width: 390, height: 500 }, layout)).toBe(false);
    expect(fillsLayout({ left: 0, top: 290, width: 390, height: 844 }, layout)).toBe(false);
});

test("only a layout taller than the whole window is another window's", () => {
    expect(layoutIsForeign(1042, 820)).toBe(true);
    // A window with its bars, a window narrower than the browser allows, no reading.
    expect(layoutIsForeign(1042, 1180)).toBe(false);
    expect(layoutIsForeign(844, 844)).toBe(false);
    expect(layoutIsForeign(844, 0)).toBe(false);
    expect(layoutIsForeign(844, Number.NaN)).toBe(false);
});

test('a window wider than what is visible is tried, and kept at what became visible', () => {
    // Chrome on an iPad after a turn to landscape: 820 visible in a 1180 window.
    const trial = stepWidener(NO_WIDENER, { outer: 1180, layout: 820, maybeVisible: 820 });
    expect(trial).toEqual({
        width: 1180,
        maybeTrial: { hint: 1180, from: 820, back: 0 },
        maybeRejected: undefined,
    });
    // Nothing has changed yet: keep waiting.
    expect(stepWidener(trial, { outer: 1180, layout: 820, maybeVisible: 820 })).toBe(trial);
    const settled = stepWidener(trial, { outer: 1180, layout: 820, maybeVisible: 1180 });
    expect(settled).toEqual({ width: 1180, maybeRejected: undefined });
    // Settled: the window is no wider than what is visible.
    expect(stepWidener(settled, { outer: 1180, layout: 820, maybeVisible: 1180 })).toEqual(settled);
});

test('the page is never held wider than what is visible', () => {
    const landscape: Widener = { width: 1180 };
    expect(stepWidener(landscape, { outer: 1000, layout: 820, maybeVisible: 1000 })).toEqual({
        width: 1000,
        maybeRejected: undefined,
    });
});

test('a layout that is wide enough needs no extra width', () => {
    // Upright again on the iPad, where the layout is still the portrait one.
    const landscape: Widener = { width: 1180 };
    expect(stepWidener(landscape, { outer: 820, layout: 820, maybeVisible: 820 })).toEqual(
        NO_WIDENER,
    );
    // A turn the browser follows: the window is read before the layout catches up.
    const early = stepWidener(NO_WIDENER, { outer: 844, layout: 390, maybeVisible: 390 });
    expect(early.maybeTrial).toBeDefined();
    expect(stepWidener(early, { outer: 844, layout: 844, maybeVisible: 844 })).toEqual(NO_WIDENER);
    // And a window no wider than the layout is never tried.
    expect(stepWidener(NO_WIDENER, { outer: 844, layout: 844, maybeVisible: 390 })).toEqual(
        NO_WIDENER,
    );
});

test('a window width that shows nothing more is given up and not tried again', () => {
    // A desktop window zoomed to 200%, or a browser reporting device pixels.
    const trial = stepWidener(NO_WIDENER, { outer: 1280, layout: 640, maybeVisible: 640 });
    const expired = expireWidener(trial);
    expect(expired).toEqual({ width: 0, maybeRejected: 1280 });
    expect(stepWidener(expired, { outer: 1280, layout: 640, maybeVisible: 640 })).toEqual(expired);
    // Another window width is another try, so one bad trial cannot last past a turn.
    expect(
        stepWidener(expired, { outer: 1600, layout: 800, maybeVisible: 800 }).maybeTrial,
    ).toBeDefined();
    expect(stepWidener(expired, { outer: 640, layout: 640, maybeVisible: 640 })).toEqual(
        NO_WIDENER,
    );
});

test('a trial that gained part of the width keeps that part when the rest fails', () => {
    const partly = stepWidener(
        stepWidener(NO_WIDENER, { outer: 1180, layout: 820, maybeVisible: 820 }),
        {
            outer: 1180,
            layout: 820,
            maybeVisible: 1000,
        },
    );
    expect(partly.width).toBe(1000);
    const again = stepWidener(partly, { outer: 1180, layout: 820, maybeVisible: 1000 });
    expect(again.maybeTrial).toEqual({ hint: 1180, from: 1000, back: 1000 });
    expect(expireWidener(again)).toEqual({ width: 1000, maybeRejected: 1180 });
});

test('a zoom that begins under a trial refuses that width', () => {
    const trial = stepWidener(NO_WIDENER, { outer: 1180, layout: 820, maybeVisible: 820 });
    expect(stepWidener(trial, { outer: 1180, layout: 820, maybeVisible: undefined })).toEqual({
        width: 0,
        maybeRejected: 1180,
    });
});

test('no window width, no visible width or a narrower window widens nothing', () => {
    expect(stepWidener(NO_WIDENER, { outer: 0, layout: 820, maybeVisible: 820 })).toEqual(
        NO_WIDENER,
    );
    expect(stepWidener(NO_WIDENER, { outer: 820, layout: 820, maybeVisible: 820 })).toEqual(
        NO_WIDENER,
    );
    expect(
        stepWidener({ width: 1180 }, { outer: 1180, layout: 820, maybeVisible: undefined }),
    ).toEqual(NO_WIDENER);
    expect(expireWidener(NO_WIDENER)).toBe(NO_WIDENER);
});
