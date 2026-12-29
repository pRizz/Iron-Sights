export type FSNode = { mode: number };
export type FSStream = { node: FSNode; flags: number; path: string };
export type FSStat = { mode: number; size: number; mtime: Date };

// Pinned Emscripten 6.0.13's classic FS, not WasmFS. Keep this boundary small.
export type GameFS = {
    mkdirTree(path: string): void;
    mount(type: unknown, options: object, path: string): void;
    symlink(target: string, path: string): void;
    syncfs(populate: boolean, finished: (maybeError?: unknown) => void): void;
    analyzePath(path: string): { exists: boolean };
    readFile(path: string): Uint8Array<ArrayBuffer>;
    writeFile(path: string, bytes: Uint8Array<ArrayBuffer> | string): void;
    readdir(path: string): string[];
    lstat(path: string): FSStat;
    isDir(mode: number): boolean;
    isFile(mode: number): boolean;
    getPath(node: FSNode): string;
    lookupPath(path: string, options: { follow: boolean }): { node: FSNode };
    utime(path: string, accessed: number, modified: number): void;
    close(stream: FSStream): void;
    rename(from: string, to: string): void;
    unlink(path: string): void;
};

export type GameModule = {
    // The audio output publishes its context here, under the name the page has
    // always read: the worklet's (port/web/audio_output.js) or, without one, SDL3's
    // own (port/web/audio_output.c). Touch gestures must resume it directly when
    // WebKit suppresses compatibility mouse events.
    SDL2?: { audioContext?: AudioContext };
    FS: GameFS;
    IDBFS: unknown;
    ENV: Record<string, string>;
    callMain(args: string[]): void;
    _portWebSetPaused(paused: number): void;
    _portWebControlsLive(): number;
    _portWebTouchContext(): number;
    _portWebTouchHasGadgets?(): number;
    _portWebTouchDoubleTapFire?(): number;
    _portWebTouchControlsOpacity?(): number;
    _portWebTouchPadInCharge?(): number;
    _portWebTouchWake?(): void;
    _portWebTouchHudCorner?(side: number, covered: number): void;
    _portWebTouchAmmoBox?(side: number, edge: number): number;
    _portWebCaptureMouse(): number;
    _portWebGetGfxTasks(): number;
    _portWebIconStageBusy(): number;
    _portWebReturnToRoom(): void;
    _portWebResizeFramebuffer?(width: number, height: number): number;
    _portWebSetSafeArea?(left: number, top: number, right: number, bottom: number): void;
    _portWebFileMenuMetric(metric: number): number;
    _portWebGetFrames(): number;
    _portWebPaceMetric?(which: number): number;
    _portWebToneMapping?(): number;
    _portWebGetPlayerHeading(): number;
    _portWebTouchEnable(enabled: number): void;
    _portWebTouchReset(): void;
    _portWebTouchMove(x: number, y: number): void;
    _portWebTouchStickSprint?(on: number): void;
    _portWebTouchLook(yaw: number, pitch: number): void;
    _portWebTouchButton(action: number, down: number): void;
    _portWebTouchStep?(steps: number): void;
    _portWebTouchUnbind?(): void;
    _portWebTextChar?(field: number, index: number): number;
    _portWebTextClear?(): void;
    _portWebTextAppend?(code: number): void;
    _portWebTextFinish?(ok: number): void;
};

export type GameOptions = {
    canvas: HTMLCanvasElement;
    noInitialRun: true;
    noExitRuntime: true;
    print(line: string): void;
    printErr(line: string): void;
    onPointerRelease(): void;
    onRoomRequested(): void;
    onSaveTransfer(exporting: boolean): void;
    /** Shows a web address for the game; one of open-link.ts's LINK_* values. */
    onOpenLink(address: string): number;
    onStartupProgress(label: string, completed: number, total: number): void;
    onAbort(reason: unknown): void;
    onExit(code: number): void;
    preRun?(module: GameModule): void;
    locateFile?(name: string): string;
    instantiateWasm?(
        imports: WebAssembly.Imports,
        ready: (instance: WebAssembly.Instance) => void,
    ): WebAssembly.Exports;
};
export type CreateGame = (options: GameOptions) => Promise<GameModule>;
