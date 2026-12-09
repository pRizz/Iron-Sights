// Hide Touch With Controller (FORK-125): while player 1's controller pressed
// last, the overlay hides every control and keeps its bare surface over
// the canvas; the first touch there brings the controls back and does nothing
// else. Real overlay handlers and CSS; fake native boundary only.
import assert from 'node:assert/strict';
import { expect } from '@playwright/test';

export async function auditTouchController(page) {
    const root = page.locator('.touch-controls');
    const fire = page.locator('[data-touch-action=fire]:not([data-touch-side=left])');
    const hint = page.locator('.touch-menu-hint:not(.helper-text-fading)');
    const snapshot = () => page.evaluate(() => touchFixture.snapshot());
    const touch = (target, type, id) =>
        target.dispatchEvent(type, {
            pointerId: id,
            pointerType: 'touch',
            bubbles: true,
            cancelable: true,
        });

    // A finger holding Fire when the controller takes over lets go of it.
    await touch(fire, 'pointerdown', 971);
    assert.ok((await snapshot()).held.includes(0), 'Fire did not hold before the handover');
    await page.evaluate(() => touchFixture.controller(true));
    await expect(root).toHaveAttribute('data-controller', 'true');
    await expect(page.locator('.touch-controls button:visible')).toHaveCount(0);
    await expect(page.locator('.touch-stick:visible, .touch-look:visible')).toHaveCount(0);
    await expect(hint).toContainText('Tap the screen for touch controls');
    const hidden = await snapshot();
    assert.deepEqual(hidden.held, [], 'A held touch control outlived the handover');
    assert.deepEqual(hidden.corners, [false, false], 'The ammo stayed raised for hidden controls');
    await touch(page.locator('body'), 'pointerup', 971);
    assert.equal(
        await page.evaluate(
            () => !!document.elementFromPoint(400, 200)?.matches('.touch-controls'),
        ),
        true,
        'A touch on the hidden overlay reached the canvas',
    );

    // The waking tap shows the controls and presses nothing.
    const presses = hidden.presses.length;
    await page.touchscreen.tap(400, 200);
    await expect(root).not.toHaveAttribute('data-controller', 'true');
    await expect(fire).toBeVisible();
    const woken = await snapshot();
    assert.equal(woken.wakes, 1, 'The tap did not tell the game the controls are back');
    assert.equal(woken.presses.length, presses, 'The waking tap pressed a control');

    // Menus hide the same way.
    await page.evaluate(() => {
        touchFixture.menu(true);
        touchFixture.controller(true);
    });
    await expect(page.locator('.touch-controls button:visible')).toHaveCount(0);
    await page.touchscreen.tap(400, 200);
    await expect(page.locator('.touch-controls button').first()).toBeVisible();
    assert.equal((await snapshot()).wakes, 2, 'A menu tap did not wake the controls');
    await page.evaluate(() => touchFixture.menu(false));
    await expect(fire).toBeVisible();
}
