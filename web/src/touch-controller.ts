import { createSignal } from 'solid-js';

// Hide Touch With Controller (FORK-125; [display] touch_hide_with_controller):
// while player 1's controller pressed last (port/web/touch.c decides), the
// overlay keeps only its bare surface and hint, and the first touch there
// brings the controls back without doing anything else.
type ControllerGame = {
    _portWebTouchPadInCharge?(): number;
    _portWebTouchWake?(): void;
};

export function createControllerLead(maybeGame: () => ControllerGame | undefined) {
    const [leads, setLeads] = createSignal(false);
    return {
        leads,
        /** Once a frame: follow the game's answer. */
        poll() {
            const next = !!maybeGame()?._portWebTouchPadInCharge?.();
            if (next !== leads()) setLeads(next);
        },
        /** The overlay surface's pointerdown: only a hidden overlay wakes. */
        wake(event: Pick<PointerEvent, 'preventDefault'>, gesture: () => void) {
            if (!leads()) return;
            gesture();
            event.preventDefault();
            maybeGame()?._portWebTouchWake?.();
            setLeads(false);
        },
        label: () => (leads() ? 'Touch to show the touch controls' : 'Touch game controls'),
    };
}
