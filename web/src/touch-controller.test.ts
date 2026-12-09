import { describe, expect, test } from 'bun:test';
import { createRoot } from 'solid-js';
import { createControllerLead } from './touch-controller';
import { touchHintText } from './touch-hints';

function fixture() {
    const game = { inCharge: 0, wakes: 0 };
    const maybeGame = {
        _portWebTouchPadInCharge: () => game.inCharge,
        _portWebTouchWake: () => {
            game.inCharge = 0;
            game.wakes++;
        },
    };
    const lead = createRoot(() => createControllerLead(() => maybeGame));
    const event = { prevented: 0, preventDefault: () => event.prevented++ };
    let gestures = 0;
    const gesture = () => gestures++;
    return { game, lead, event, gesture, gestures: () => gestures };
}

describe('Hide Touch With Controller', () => {
    test('follows the game once a frame', () => {
        const { game, lead } = fixture();
        lead.poll();
        expect(lead.leads()).toBe(false);
        game.inCharge = 1;
        expect(lead.leads()).toBe(false);
        lead.poll();
        expect(lead.leads()).toBe(true);
        expect(lead.label()).toBe('Touch to show the touch controls');
    });

    test('a touch on the hidden overlay wakes it and tells the game', () => {
        const { game, lead, event, gesture, gestures } = fixture();
        game.inCharge = 1;
        lead.poll();
        lead.wake(event, gesture);
        expect(lead.leads()).toBe(false);
        expect(game.wakes).toBe(1);
        expect(event.prevented).toBe(1);
        expect(gestures()).toBe(1);
        expect(lead.label()).toBe('Touch game controls');
    });

    test('a touch on showing controls is left to them', () => {
        const { game, lead, event, gesture, gestures } = fixture();
        lead.wake(event, gesture);
        expect(game.wakes).toBe(0);
        expect(event.prevented).toBe(0);
        expect(gestures()).toBe(0);
    });

    test('no game yet means the controls show', () => {
        const lead = createRoot(() => createControllerLead(() => undefined));
        lead.poll();
        expect(lead.leads()).toBe(false);
    });

    test('the hint says how to get the controls back', () => {
        expect(touchHintText('controller')).toBe(
            'Controller in use · Tap the screen for touch controls',
        );
        expect(touchHintText('menu')).toBe('Drag to move cursor · Tap to select');
        expect(touchHintText('inactive')).toBe('Drag to move cursor · Tap to select');
        expect(touchHintText('edit')).toBe('Drag sideways or tap − + to change · Done keeps it');
    });
});
