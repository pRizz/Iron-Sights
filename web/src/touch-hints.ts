import { createEffect, createMemo, createSignal, onCleanup, type Accessor } from 'solid-js';

export type TouchHintContext =
    | 'inactive'
    | 'menu'
    | 'files'
    | 'edit'
    | 'list'
    | 'capture'
    | 'assign'
    | 'hold'
    | 'pad'
    | 'text'
    | 'controller';

/** The overlay hint's words. Gameplay and menus share the cursor hint, which a
 * fading hint keeps while it goes. */
export function touchHintText(context: TouchHintContext): string {
    switch (context) {
        case 'edit':
            return 'Drag sideways or tap − + to change · Done keeps it';
        case 'list':
            return 'Tap an entry to pick it · ▲ ▼ scroll · Cancel closes';
        case 'capture':
            return 'Press a key or button to bind · Unbind clears the row';
        case 'assign':
            return 'Press a button on a connected controller · Cancel stops waiting';
        case 'hold':
            return 'Touch a bar and drag along it to set it · Tap tabs to go on';
        case 'pad':
            return 'This screen takes a controller · Use the D-pad, A, B and Start';
        case 'text':
            return 'Tap the letters, or Phone keyboard to type the name';
        case 'controller': // Hide Touch With Controller (FORK-125)
            return 'Controller in use · Tap the screen for touch controls';
        default:
            return 'Drag to move cursor · Tap to select';
    }
}

export function createTouchHints(context: Accessor<TouchHintContext>): Accessor<boolean> {
    const [visible, setVisible] = createSignal(false);
    const currentContext = createMemo(context);
    createEffect(() => {
        const current = currentContext();
        setVisible(current !== 'inactive');
        if (current === 'inactive') return;
        const timer = setTimeout(() => setVisible(false), 5000);
        onCleanup(() => clearTimeout(timer));
    });
    return visible;
}
