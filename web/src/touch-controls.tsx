import {
    createEffect,
    createSignal,
    onCleanup,
    onMount,
    Show,
    untrack,
    For,
    type Accessor,
    type JSX,
} from 'solid-js';
import type { Engine } from './engine';
import type { Capture } from './capture';
import { stickOverdrag, stickVector, type TouchAction, type TouchInput } from './touch-input';
import { createTouchContacts, suppressTouchGestures } from './touch-contacts';
import { TouchMenu } from './touch-menu';
import { createTouchHints } from './touch-hints';
import { touchContext, type TouchContext } from './touch-context';
import { HelperText } from './helper-text';
import { TouchText } from './touch-text';
import { createTouchButtonGestures } from './touch-button-gestures';
import { createCornerClearance, isPortrait } from './touch-hud-clearance';
import { createDoubleTap, type TapPoint } from './touch-double-tap';
import { createTouchFade } from './touch-opacity';
import './touch.css';

type Props = {
    engine: Engine;
    capture: Capture;
    input: TouchInput;
    visible: Accessor<boolean>;
    canvas: () => HTMLCanvasElement;
};
const extra: [TouchAction, string][] = [
    ['previousWeapon', 'Weapon −'],
    ['nextWeapon', 'Weapon +'],
    ['previousGadget', 'Gadget −'],
    ['nextGadget', 'Gadget +'],
    ['zoomIn', 'Zoom +'],
    ['zoomOut', 'Zoom −'],
    ['detonate', 'Detonate'],
    ['sprint', 'Sprint'],
];

export function TouchControls(props: Props) {
    const [context, setContext] = createSignal<TouchContext>('navigation');
    const menu = () => context() !== 'game';
    const watch = () => context() === 'watch';
    const hud = () => context() === 'game' || watch();
    const [files, setFiles] = createSignal(false);
    const [hasGadgets, setHasGadgets] = createSignal(false);
    const [more, setMore] = createSignal(false);
    const [aiming, setAiming] = createSignal(false);
    const [stick, setStick] = createSignal({ x: 0, y: 0 });
    const [stickSprint, setStickSprint] = createSignal(false);
    const sprintStick = (on: boolean) => {
        if (on === stickSprint()) return;
        setStickSprint(on);
        props.input.stickSprint(on);
    };
    let maybeMove: number | undefined;
    // The look finger, with where and when it landed for Double-Tap Fire:
    // `wandered` is its farthest distance from there, `fired` whether it holds Fire.
    let maybeLook:
        | { id: number; x: number; y: number; start: TapPoint; wandered: number; fired: boolean }
        | undefined;
    const doubleTap = createDoubleTap();
    const doubleTapFire = () => !!props.engine.maybeGame()?._portWebTouchDoubleTapFire?.();
    const fade = createTouchFade(); // Touch Controls Opacity: resting and touched strength
    let maybeHeldLook: { id: number; x: number; y: number } | undefined;
    const buttonGestures = createTouchButtonGestures<{
        maybeAction?: TouchAction;
        activate: () => void;
    }>();
    const active = () =>
        props.visible() && props.input.enabled() && props.capture.state().kind !== 'paused';
    const editing = () => context() === 'edit';
    const listing = () => context() === 'list';
    // A bind capture or Input Device wait answers to keys and pads only, and a
    // pad-only screen has no cursor: a menu tap there would land on whatever row
    // the game last highlighted, so only their buttons show.
    const waiting = () => context() === 'capture' || context() === 'assign' || context() === 'pad';
    const hints = createTouchHints(() => {
        if (!active()) return 'inactive';
        const current = context();
        if (current === 'edit' || current === 'list') return current;
        if (current === 'capture' || current === 'assign') return current;
        if (current === 'hold' || current === 'pad' || current === 'text') return current;
        if (current !== 'navigation') return 'inactive';
        return files() ? 'files' : 'menu';
    });
    const hintText = () => {
        const current = context();
        if (current === 'edit') return 'Drag sideways or tap − + to change · Done keeps it';
        if (current === 'list') return 'Tap an entry to pick it · ▲ ▼ scroll · Cancel closes';
        if (current === 'capture') return 'Press a key or button to bind · Unbind clears the row';
        if (current === 'assign')
            return 'Press a button on a connected controller · Cancel stops waiting';
        if (current === 'hold')
            return 'Touch a bar and drag along it to set it · Tap tabs to go on';
        if (current === 'pad')
            return 'This screen takes a controller · Use the D-pad, A, B and Start';
        if (current === 'text') return 'Tap the letters, or Phone keyboard to type the name';
        return 'Drag to move cursor · Tap to select';
    };
    const contacts = createTouchContacts(
        (id, maybeEvent) => {
            const maybeTap = buttonGestures.maybeTakeTap(
                id,
                maybeEvent?.type === 'pointerup'
                    ? { x: maybeEvent.clientX, y: maybeEvent.clientY }
                    : undefined,
            );
            maybeTap?.activate();
            props.input.state.release(id);
            if (maybeMove === id) {
                maybeMove = undefined;
                setStick({ x: 0, y: 0 });
                sprintStick(false);
                props.input.move(0, 0);
            }
            if (maybeLook?.id === id) {
                // Only a real release can be the first tap; a cancel or lost capture is not.
                if (maybeEvent?.type === 'pointerup') {
                    const end = {
                        x: maybeEvent.clientX,
                        y: maybeEvent.clientY,
                        time: maybeEvent.timeStamp,
                    };
                    const wandered = Math.max(
                        maybeLook.wandered,
                        Math.hypot(end.x - maybeLook.start.x, end.y - maybeLook.start.y),
                    );
                    doubleTap.end(maybeLook.start, end, wandered, maybeLook.fired);
                } else doubleTap.clear();
                maybeLook = undefined;
            }
            if (maybeHeldLook?.id === id) maybeHeldLook = undefined;
        },
        (id, event, target) => {
            if (maybeMove === id) move(event, target);
            const delta = buttonGestures.move(id, event.clientX, event.clientY);
            if (delta.x !== 0 || delta.y !== 0) {
                const scale = 120 / Math.min(innerWidth, innerHeight);
                props.input.look(delta.x * scale, delta.y * scale);
            }
            const maybeDrag =
                maybeLook?.id === id
                    ? maybeLook
                    : maybeHeldLook?.id === id
                      ? maybeHeldLook
                      : undefined;
            if (!maybeDrag) return;
            if (maybeDrag === maybeLook)
                maybeLook.wandered = Math.max(
                    maybeLook.wandered,
                    Math.hypot(
                        event.clientX - maybeLook.start.x,
                        event.clientY - maybeLook.start.y,
                    ),
                );
            const scale = 120 / Math.min(innerWidth, innerHeight);
            props.input.look(
                (event.clientX - maybeDrag.x) * scale,
                (event.clientY - maybeDrag.y) * scale,
            );
            maybeDrag.x = event.clientX;
            maybeDrag.y = event.clientY;
        },
    );
    const clear = () => {
        contacts.clear();
        buttonGestures.clear();
        maybeMove = undefined;
        maybeLook = undefined;
        maybeHeldLook = undefined;
        doubleTap.clear();
        fade.clear();
        setAiming(false);
        setStick({ x: 0, y: 0 });
        setStickSprint(false);
        setMore(false);
        props.input.reset();
    };
    // Opening the watch or a menu mid-drag ends a stick sprint; it re-engages on
    // the next move back in gameplay.
    createEffect(() => {
        if (menu()) untrack(() => sprintStick(false));
    });
    createEffect(() => {
        if (!active()) clear();
    });
    createEffect(() => {
        props.input.layout();
        clear();
    });
    // The gameplay buttons over each bottom corner rise above the corner ammo;
    // they are measured again after anything that can move them.
    let maybeRoot: HTMLDivElement | undefined;
    const clearance = createCornerClearance();
    createEffect(() => {
        active();
        context();
        files();
        hasGadgets();
        more();
        props.input.layout();
        clearance.remeasure();
    });
    onMount(() => {
        const detachContacts = contacts.attach();
        let frame = 0;
        const monitor = () => {
            const available = !!props.engine.maybeGame()?._portWebTouchHasGadgets?.();
            if (available !== hasGadgets()) {
                if (!available) {
                    props.input.state.releaseAction('nextGadget');
                    buttonGestures.cancelWhere((intent) => intent.maybeAction === 'nextGadget');
                }
                setHasGadgets(available);
            }
            const nextFiles = !!props.engine.maybeGame()?._portWebFileMenuMetric?.(0);
            if (nextFiles !== files()) {
                clear();
                setFiles(nextFiles);
            }
            const next = touchContext(props.engine.maybeGame()?._portWebTouchContext?.());
            if (next !== context()) {
                clear();
                setContext(next);
            }
            const maybeGame = props.engine.maybeGame();
            fade.update(maybeRoot, maybeGame?._portWebTouchControlsOpacity?.());
            const covering = active() && hud();
            if (maybeGame)
                clearance.update(
                    maybeGame,
                    covering ? maybeRoot : undefined,
                    props.canvas(),
                    isPortrait(window.innerWidth, window.innerHeight),
                );
            frame = requestAnimationFrame(monitor);
        };
        frame = requestAnimationFrame(monitor);
        window.addEventListener('blur', clear);
        window.addEventListener('orientationchange', clear);
        window.addEventListener('pagehide', clear);
        // The overlay moves with the stage, and the canvas once more when the
        // framebuffer follows it (presentation.ts), after any window event.
        const boxes = new ResizeObserver(clearance.remeasure);
        if (maybeRoot) boxes.observe(maybeRoot);
        boxes.observe(props.canvas());
        const hidden = () => {
            if (document.hidden) clear();
        };
        document.addEventListener('visibilitychange', hidden);
        const detachFade = maybeRoot ? fade.attach(maybeRoot) : () => {};
        onCleanup(() => {
            detachContacts();
            cancelAnimationFrame(frame);
            window.removeEventListener('blur', clear);
            window.removeEventListener('orientationchange', clear);
            window.removeEventListener('pagehide', clear);
            boxes.disconnect();
            document.removeEventListener('visibilitychange', hidden);
            detachFade();
            clear();
        });
    });
    const begin = (event: PointerEvent) => {
        props.input.gesture();
        event.preventDefault();
        event.stopPropagation();
        contacts.begin(event);
    };
    const TapButton = (button: { label: string; activate: () => void; expanded?: boolean }) => (
        <button
            type="button"
            aria-expanded={button.expanded}
            onPointerDown={(event) => {
                begin(event);
                const origin = event.currentTarget;
                buttonGestures.begin(
                    event.pointerId,
                    {
                        activate: () => {
                            if (origin.isConnected && !menu()) button.activate();
                        },
                    },
                    event.clientX,
                    event.clientY,
                );
            }}
            onClick={(event) => {
                if (event.detail === 0) button.activate();
            }}
        >
            {button.label}
        </button>
    );
    const activateButton = (id: number, action: TouchAction) => {
        if (action === 'nextGadget' && !hasGadgets()) return;
        if (action === 'aim') {
            if (aiming()) props.input.state.release(-1);
            else props.input.state.press(-1, 'aim');
            setAiming(!aiming());
        } else props.input.state.press(id, action);
    };
    const Button = (button: {
        action: TouchAction;
        label: string;
        children?: JSX.Element;
        maybeController?: 'a' | 'b' | 'z' | 'r' | 'start';
        side?: 'left';
    }) => (
        <button
            type="button"
            data-touch-action={button.action}
            data-controller-button={button.maybeController}
            data-touch-side={button.side}
            aria-label={button.label}
            aria-pressed={button.action === 'aim' ? aiming() : undefined}
            onContextMenu={(event) => event.preventDefault()}
            onPointerDown={(event) => {
                begin(event);
                const hold = ['fire', 'sprint', 'zoomIn', 'zoomOut'].includes(button.action);
                if (!menu() && !hold) {
                    const id = event.pointerId;
                    const origin = event.currentTarget;
                    buttonGestures.begin(
                        id,
                        {
                            maybeAction: button.action,
                            activate: () => {
                                if (!origin.isConnected || menu()) return;
                                activateButton(id, button.action);
                                if (button.action !== 'aim') props.input.state.release(id);
                            },
                        },
                        event.clientX,
                        event.clientY,
                    );
                    return;
                }
                activateButton(event.pointerId, button.action);
                if (!menu() && hold && button.side !== 'left')
                    maybeHeldLook = { id: event.pointerId, x: event.clientX, y: event.clientY };
            }}
        >
            {button.children ?? button.label}
        </button>
    );
    // Slider and list steps, and Unbind, queue natively for the open screen,
    // so no hold state is needed.
    const QueueButton = (button: {
        label: string;
        text: string;
        activate: () => void;
        maybeSteps?: number;
        maybeRequest?: 'unbind';
    }) => (
        <button
            type="button"
            data-touch-step={button.maybeSteps}
            data-touch-request={button.maybeRequest}
            aria-label={button.label}
            onContextMenu={(event) => event.preventDefault()}
            onPointerDown={(event) => {
                begin(event);
                button.activate();
            }}
            onClick={(event) => {
                if (event.detail === 0) button.activate();
            }}
        >
            {button.text}
        </button>
    );
    const StepButton = (button: { steps: number; label: string; text: string }) => (
        <QueueButton
            label={button.label}
            text={button.text}
            maybeSteps={button.steps}
            activate={() => props.input.step(button.steps)}
        />
    );
    const move = (event: PointerEvent, target: HTMLElement) => {
        if (maybeMove !== event.pointerId) return;
        const box = target.getBoundingClientRect();
        const x = event.clientX - box.x - box.width / 2;
        const y = event.clientY - box.y - box.height / 2;
        const vector = stickVector(x, y, box.width * 0.4);
        setStick(vector);
        props.input.move(vector.x, vector.y);
        // Dragging well past the ring holds Sprint, as the Sprint button does.
        sprintStick(!menu() && stickOverdrag(x, y, box.width, stickSprint()));
    };
    return (
        <Show when={active()}>
            <TouchText engine={props.engine} open={() => context() === 'text'} />
            <div
                ref={(surface) => {
                    maybeRoot = surface;
                    onCleanup(suppressTouchGestures(surface));
                }}
                class="touch-controls"
                aria-label="Touch game controls"
                data-mode={menu() ? 'menu' : 'game'}
                data-context={context()}
                data-layout={props.input.layout()}
                data-file-screen={files() ? 'true' : undefined}
                onContextMenu={(event) => event.preventDefault()}
            >
                <Show when={hud() && props.input.layout() === 'modern'}>
                    <div class="touch-top">
                        <Button action="watch" label="Watch" />
                    </div>
                </Show>
                <Show
                    when={!menu()}
                    fallback={
                        <>
                            <Show when={!waiting() && `${context()}:${files()}`} keyed>
                                {(_contextKey) => (
                                    <TouchMenu
                                        canvas={props.canvas}
                                        input={props.input}
                                        adjust={editing()}
                                        hold={context() === 'hold'}
                                    />
                                )}
                            </Show>
                            <Show when={listing()}>
                                <div class="touch-value-step" role="group" aria-label="Scroll list">
                                    <StepButton steps={-3} label="Scroll up" text="▲" />
                                    <StepButton steps={3} label="Scroll down" text="▼" />
                                </div>
                                <div class="touch-menu-actions">
                                    <Button action="back" label="Cancel" />
                                </div>
                            </Show>
                            <Show when={context() === 'capture'}>
                                <div class="touch-menu-actions">
                                    <QueueButton
                                        label="Unbind"
                                        text="Unbind"
                                        maybeRequest="unbind"
                                        activate={() => props.input.unbind()}
                                    />
                                    <Button action="back" label="Cancel" />
                                </div>
                            </Show>
                            <Show when={context() === 'assign'}>
                                <div class="touch-menu-actions">
                                    <Button action="back" label="Cancel" />
                                </div>
                            </Show>
                            <Show when={context() === 'pad'}>
                                <div class="touch-dpad">
                                    <Button action="up" label="Up" />
                                    <Button action="left" label="Left" />
                                    <Button action="down" label="Down" />
                                    <Button action="right" label="Right" />
                                </div>
                                <div class="touch-menu-actions" data-pad-buttons="true">
                                    <Button action="accept" label="A" />
                                    <Button action="back" label="B" />
                                    <Button action="watch" label="Start" />
                                </div>
                            </Show>
                            <Show when={editing()}>
                                <div
                                    class="touch-value-step"
                                    role="group"
                                    aria-label="Change value"
                                >
                                    <StepButton steps={-1} label="Decrease" text="−" />
                                    <StepButton steps={1} label="Increase" text="+" />
                                </div>
                                <div class="touch-menu-actions">
                                    <Button action="accept" label="Done" />
                                    <Button action="back" label="Cancel" />
                                </div>
                            </Show>
                            <Show when={watch()}>
                                <div class="touch-dpad">
                                    <Button action="up" label="Up" />
                                    <Button action="left" label="Left" />
                                    <Button action="down" label="Down" />
                                    <Button action="right" label="Right" />
                                </div>
                                <Show when={props.input.layout() === 'modern' && !files()}>
                                    <div class="touch-menu-actions">
                                        <Button action="accept" label="Select" />
                                        <Button action="back" label="Back" />
                                    </div>
                                </Show>
                            </Show>
                        </>
                    }
                >
                    <div
                        class="touch-look"
                        aria-label="Drag to look"
                        onContextMenu={(event) => event.preventDefault()}
                        onPointerDown={(event) => {
                            begin(event);
                            if (maybeLook) return;
                            const start = {
                                x: event.clientX,
                                y: event.clientY,
                                time: event.timeStamp,
                            };
                            // Double-Tap Fire: the second touch holds Fire until it lifts,
                            // and keeps looking as it drags.
                            const fired = doubleTap.begin(start) && doubleTapFire();
                            if (fired) props.input.state.press(event.pointerId, 'fire');
                            maybeLook = {
                                id: event.pointerId,
                                x: start.x,
                                y: start.y,
                                start,
                                wandered: 0,
                                fired,
                            };
                        }}
                    ></div>
                    <div
                        class="touch-stick"
                        role="group"
                        aria-label="Move thumbstick"
                        data-sprinting={stickSprint() ? 'true' : undefined}
                        onPointerDown={(event) => {
                            begin(event);
                            if (maybeMove === undefined) {
                                maybeMove = event.pointerId;
                                move(event, event.currentTarget);
                            }
                        }}
                    >
                        <i
                            style={{
                                transform: `translate(${stick().x * 65}%, ${-stick().y * 65}%)`,
                            }}
                        />
                    </div>
                    <div
                        class="touch-left-actions"
                        data-gadgets={hasGadgets() ? 'true' : undefined}
                    >
                        <Show when={hasGadgets()}>
                            <div class="touch-gadget">
                                <Button action="nextGadget" label="Switch gadget">
                                    <svg
                                        viewBox="0 0 32 32"
                                        width="28"
                                        height="28"
                                        aria-hidden="true"
                                        fill="none"
                                        stroke="currentColor"
                                        stroke-width="2"
                                        stroke-linejoin="round"
                                    >
                                        <rect x="8" y="7" width="16" height="22" rx="3" />
                                        <path d="M12 7V3h8v4M12 12h8M12 17h3M19 17h1M12 23h8" />
                                    </svg>
                                </Button>
                            </div>
                        </Show>
                        <div class="touch-left-fire">
                            <Button action="fire" label="Left Z (fire)" side="left">
                                Z
                            </Button>
                        </div>
                    </div>
                    <Show when={props.input.layout() === 'modern'}>
                        <div class="touch-actions">
                            <Button action="aim" label="Aim" />
                            <Button action="fire" label="Fire" />
                            <Button action="reload" label="Reload" />
                            <Button action="use" label="Use" />
                            <Button action="crouch" label="Crouch" />
                            <TapButton
                                label="More"
                                expanded={more()}
                                activate={() => setMore(!more())}
                            />
                        </div>
                        <Show when={more()}>
                            <div class="touch-extra">
                                <For each={extra}>
                                    {([action, label]) => <Button action={action} label={label} />}
                                </For>
                            </div>
                        </Show>
                    </Show>
                </Show>
                <Show when={hud() && props.input.layout() === 'n64' && !files()}>
                    <div class="touch-n64" role="group" aria-label="N64 controller buttons">
                        <Show when={!menu()}>
                            <Button action="aim" label="N64 R (toggle aim)" maybeController="r">
                                R
                            </Button>
                        </Show>
                        <Button action="watch" label="N64 Start" maybeController="start">
                            Start
                        </Button>
                        <Button action="back" label="N64 B" maybeController="b">
                            B
                        </Button>
                        <Button action="accept" label="N64 A" maybeController="a">
                            A
                        </Button>
                        <Button action="fire" label="N64 Z" maybeController="z">
                            Z
                        </Button>
                    </div>
                </Show>
                <HelperText when={hints()} class="touch-menu-hint">
                    {hintText()}
                </HelperText>
            </div>
        </Show>
    );
}
