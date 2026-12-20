// Shared start for the private real-ROM audits that open the page with
// `?controls`, press Play and then close the controls. Never bundled in the site.
//
// Every audit run has a new browser profile, so the game first plays its hidden
// icon stage (FORK-019) behind the startup screen. Closing the controls during
// that stage pauses it: the page shows "Startup paused" with Resume startup, and
// the startup screen covers Resume game. The stage also reports Dam (stage 33)
// with live controls, which is what several audits wait for.
import { expect } from '@playwright/test';

const STARTUP_TIMEOUT_MS = 120_000;
/** Frames the audits let the title draw before they send it input. */
export const TITLE_FRAMES = 240;

/** True while the game's hidden icon stage plays (it reports Dam with live controls). */
export function iconStageBusy(page, game = 'midasAuditGame') {
    return page.evaluate((name) => !!globalThis[name]?._portWebIconStageBusy(), game);
}

/**
 * Closes the controls and leaves the game running past its icon stage, with
 * `titleFrames` drawn since that stage ended. Call it once the game draws.
 * `game` is the name of the global the audit's probe stores the game under.
 * An audit whose game passes the title by itself gives `titleFrames: 0`.
 */
export async function closeControlsAndResume(
    page,
    { game = 'midasAuditGame', titleFrames = TITLE_FRAMES } = {},
) {
    const sawIconStage = await iconStageBusy(page, game);
    if (await page.locator('.controls-close').count())
        await page.locator('.controls-close').click();
    const startup = page.locator('.startup-screen');
    if (await startup.count()) {
        const resumeStartup = page.getByRole('button', { name: 'Resume startup' });
        if (await resumeStartup.isVisible()) await resumeStartup.click();
        await expect(startup).toHaveCount(0, { timeout: STARTUP_TIMEOUT_MS });
    }
    const resumeGame = page.getByRole('button', { name: 'Resume game' });
    if (await resumeGame.isVisible()) await resumeGame.click();
    await page.waitForFunction((name) => !globalThis[name]._portWebIconStageBusy(), game, {
        timeout: STARTUP_TIMEOUT_MS,
    });
    if (!sawIconStage || !titleFrames) return;
    // The frames the caller counted were the icon stage's; count the title's.
    const drawn = await page.evaluate((name) => globalThis[name]._portWebGetGfxTasks(), game);
    await page.waitForFunction(
        ({ name, frames }) => globalThis[name]._portWebGetGfxTasks() >= frames,
        { name: game, frames: drawn + titleFrames },
        { timeout: STARTUP_TIMEOUT_MS },
    );
}
