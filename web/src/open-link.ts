// The game asks the page to show a web address: What's New's Full List on
// GitHub (FORK-117, port/src/port_whats_new_ui.c). A browser opens a tab only
// on the player's own press, and the game acts on a press a frame or more
// later, so a browser may refuse; a gamepad's button is no press to it at
// all. The page then offers the address as a link the player can press
// themself, and tells the game which of the two happened.

// The game's PORT_WHATS_NEW_SHOWN_* (port/include/port_whats_new.h).
export const LINK_OPENED = 1;
export const LINK_OFFERED = 2;
export const LINK_REFUSED = 3;

/** How long an offered link stays on the page. */
export const OFFERED_LINK_MS = 30000;

type Tab = { opener: unknown };

/** The address as a page on GitHub, the only site the game links to. */
export function maybeGitHubPage(address: string): URL | undefined {
    let page: URL;
    try {
        page = new URL(address);
    } catch {
        return undefined;
    }
    const plain = page.username === '' && page.password === '' && page.port === '';
    return page.protocol === 'https:' && page.hostname === 'github.com' && plain ? page : undefined;
}

/**
 * Opens the address in a new tab, or offers it when the browser will not.
 * `open` is window.open's: the tab, or null when it was refused.
 */
export function showLink(
    address: string,
    open: (href: string) => Tab | null | undefined,
    offer: (href: string) => void,
): number {
    const maybePage = maybeGitHubPage(address);
    if (!maybePage) return LINK_REFUSED;

    let maybeTab: Tab | null | undefined;
    try {
        maybeTab = open(maybePage.href);
    } catch {
        maybeTab = null;
    }
    if (!maybeTab) {
        offer(maybePage.href);
        return LINK_OFFERED;
    }
    try {
        // The new tab gets no handle on the game's page.
        maybeTab.opener = null;
    } catch {
        // A browser that already cut the tab off refuses the write.
    }
    return LINK_OPENED;
}
