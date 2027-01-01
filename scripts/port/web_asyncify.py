#!/usr/bin/env python3
"""Check that the browser build's pauses are reached by direct calls only (FORK-130).

The browser build hands the page its event loop by pausing the game where it
stands (Emscripten's Asyncify). Every function on the stack at a pause must
be instrumented for it. The build tells the linker that a call through a
function pointer never pauses (`-sASYNCIFY_IGNORE_INDIRECT=1`,
cmake/emscripten.cmake), so only the functions that reach a pause by direct
calls are instrumented, and the display-list interpreter and most of the game
run uninstrumented. That holds only while no pause really happens under a
pointer call: one that did would not be saved, and the game would resume in
the wrong place.

This reads the linked runtime's disassembly (`wasm-dis`) and fails when a
function that is called through a pointer (it is in the function table) can
reach a pause by direct calls and is not in the reviewed list,
scripts/port/web_asyncify_reviewed.txt, with the places it can wait and the
reason none of them pauses, or when those places have changed since the
review. A pause that must happen under such a function needs the call made
direct instead, as gfx_run's call of the swap is (port/fast3d/gfx_pc.cpp).

A function in scripts/port/web_asyncify_removed.txt is one the link is told
never pauses (`-sASYNCIFY_REMOVE`, which cmake/emscripten.cmake takes from
the same file), so it is no way to a pause here either: SDL's delay, whose
pause is switched off for the whole run (UPS-004, FORK-148). The check fails
when a function of that list is not in the runtime or calls no pause itself.

    python scripts/port/web_asyncify.py check RUNTIME.wat [GLUE.mjs]
    python scripts/port/web_asyncify.py stacks RUNTIME.wat RUN.yields.json...

`check` is run by scripts/port/web_build.py on every browser build. `stacks`
reads what `MIDAS_BENCH_YIELDS=1` makes the browser bench runner record, the
game's functions on the stack at each pause, and fails when a function on one
called the next through a pointer.
"""
import collections
import json
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
REVIEWED = ROOT/'scripts/port/web_asyncify_reviewed.txt'
REMOVED = ROOT/'scripts/port/web_asyncify_removed.txt'
NAME = r'\$"(?:[^"\\]|\\.)*"|\$[^\s()]+'
FUNC = re.compile(r'^ \(func (' + NAME + r')')
CALL = re.compile(r'\((?:return_)?call (' + NAME + r')')
IMPORT = re.compile(r'^ \(import "env" "([^"]+)" \(func (' + NAME + r')')
ELEM_NAME = re.compile(NAME)
# Imports that pause when the glue file is not given: Emscripten's own.
PAUSING = re.compile(r'emscripten_sleep|emscripten_wget.*|emscripten_idb_.*|emscripten_scan_registers|'
                     r'emscripten_fiber_swap|__asyncjs__.*\Z')
GLUE_ASYNC = re.compile(r'^_(\w+)\.isAsync = true;', re.M)


def plain(token):
    """A function's name as a stack trace prints it: no `$`, no quotes."""
    token = token[1:]
    return token[1:-1].replace('\\"', '"') if token.startswith('"') else token


class Runtime:
    """The call graph of a disassembled runtime."""

    def __init__(self, lines, glue='', removed=()):
        self.removed = set(removed)  # the link is told these never pause
        self.calls = collections.defaultdict(set)
        self.imports = {}
        self.table = set()
        current = None
        for line in lines:
            if line.startswith(' (func '):
                current = plain(FUNC.match(line).group(1))
                self.calls[current]
            elif line.startswith(' (import '):
                found = IMPORT.match(line)
                if found:
                    self.imports[plain(found.group(2))] = found.group(1)
            elif line.startswith(' (elem '):
                # after the segment's own name: past its offset, or past `func`
                names = line.partition(')')[2] if '(i32.const' in line else line.partition(' func ')[2]
                self.table.update(plain(token) for token in ELEM_NAME.findall(names))
                current = None
            elif current is not None and 'call ' in line:
                self.calls[current].update(plain(found.group(1)) for found in CALL.finditer(line))
        named = set(GLUE_ASYNC.findall(glue))
        self.pauses = {name for name, imported in self.imports.items()
                       if imported in named or PAUSING.match(imported)}
        self.callers = collections.defaultdict(set)
        for function, callees in self.calls.items():
            for callee in callees:
                self.callers[callee].add(function)
        self.reaching = self._up(self.pauses) - self.pauses

    def _up(self, seeds):
        seen, todo = set(seeds), list(seeds)
        while todo:
            for caller in self.callers.get(todo.pop(), ()):
                if caller not in seen and caller not in self.removed:
                    seen.add(caller)
                    todo.append(caller)
        return seen

    def pointer_called(self):
        """Functions in the table that reach a pause by direct calls."""
        return sorted(self.reaching & self.table)

    def chain(self, function):
        """The shortest run of direct calls from a function down to a pause."""
        previous, todo = {function: None}, collections.deque([function])
        while todo:
            at = todo.popleft()
            if at in self.pauses:
                found = []
                while at is not None:
                    found.append(at)
                    at = previous[at]
                return found[::-1]
            for callee in sorted(self.calls.get(at, ())):
                if callee not in previous and (callee in self.reaching or callee in self.pauses):
                    previous[callee] = at
                    todo.append(callee)
        return []

    def waits(self, function):
        """Where the game can wait under a function, as `caller > wait`
        strings: `wait` is a function that pauses or calls one that does (a
        message receive, a delay), and `caller` a function under this one
        that calls it. What a pause runs while the game waits is not under
        it."""
        last = set()
        for pause in self.pauses:
            for gate in self.callers.get(pause, set()) - self.removed:
                last |= (self.callers.get(gate, set()) | {gate}) - self.removed
        found, under, todo = set(), {function}, [function]
        if function in last:
            found.add(function)
        while todo:
            at = todo.pop()
            if at in last:
                continue
            for callee in self.calls.get(at, ()):
                if callee in last:
                    found.add(f'{at} > {callee}')
                elif callee not in under and callee in self.reaching:
                    under.add(callee)
                    todo.append(callee)
        return sorted(found)


def reviewed(path=REVIEWED):
    """name -> (waits, reason) from the reviewed list; a line is
    `function | its waits, as check prints them | why none of them pauses`."""
    found = {}
    if not path.is_file():
        return found
    for number, line in enumerate(path.read_bytes().decode('utf-8').splitlines(), 1):
        if not line.strip() or line.startswith('#'):
            continue
        parts = [part.strip() for part in line.split(' | ')]
        if len(parts) != 3 or not all(parts):
            raise SystemExit(f'{path.name}:{number}: a line is `function | its waits | why none of them pauses`')
        found[parts[0]] = (parts[1], parts[2])
    return found


def removed(path=REMOVED):
    """name -> reason from the list of functions the link is told never
    pause; a line is `function | why it never pauses`, with no semicolon,
    since CMake reads the file as a list too."""
    found = {}
    if not path.is_file():
        return found
    for number, line in enumerate(path.read_bytes().decode('utf-8').splitlines(), 1):
        if not line.strip() or line.startswith('#'):
            continue
        parts = [part.strip() for part in line.split(' | ')]
        if len(parts) != 2 or not all(parts) or ';' in line or not re.fullmatch(r'\w+', parts[0]):
            raise SystemExit(f'{path.name}:{number}: a line is `function | why it never pauses`, '
                             'the function a plain C name and no semicolon in the line')
        found[parts[0]] = parts[1]
    return found


def check_problems(runtime, accepted):
    """What is wrong, a line each: [] when every pointer-called function that
    can reach a pause is reviewed, with the waits it was reviewed with."""
    if not runtime.pauses:
        return ['the runtime imports nothing that pauses: is this the browser build?']
    wrong = []
    for function in sorted(runtime.removed):
        if function not in runtime.calls:
            wrong.append(f'{function} is in {REMOVED.name} and is not a function of this runtime: take its line out')
        elif not runtime.calls[function] & runtime.pauses:
            wrong.append(f'{function} is in {REMOVED.name} and calls no pause itself: take its line out')
    for function in runtime.pointer_called():
        waits = '; '.join(runtime.waits(function))
        if function not in accepted:
            wrong.append(f'{function} is called through a pointer and can reach a pause ('
                         + ' > '.join(runtime.chain(function)) + f'). Its waits: {waits}')
        elif accepted[function][0] != waits:
            wrong.append(f'{function} was reviewed with other waits than it has now. Reviewed: '
                         f'{accepted[function][0]}. Now: {waits}')
    return wrong


def stack_problems(runtime, stacks):
    """Recorded stacks (innermost first, ` < ` between) with a call that is not direct."""
    wrong = []
    for stack in stacks:
        names = stack.split(' < ')
        if not runtime.calls.get(names[0], set()) & runtime.pauses:
            wrong.append(f'{names[0]} does not call a pause itself, in: {stack}')
        for callee, caller in zip(names, names[1:]):
            if caller not in runtime.calls:
                wrong.append(f'{caller} is not a function of this runtime, in: {stack}')
            elif callee not in runtime.calls[caller]:
                wrong.append(f'{caller} reached {callee} through a pointer, in: {stack}')
    return wrong


def load(path, glue=None, never=()):
    text = Path(glue).read_bytes().decode('utf-8', errors='replace') if glue else ''
    with open(path, encoding='utf-8', errors='replace') as lines:
        return Runtime(lines, text, never)


def main(argv):
    if len(argv) >= 2 and argv[0] == 'check':
        runtime = load(argv[1], argv[2] if len(argv) > 2 else None, removed())
        accepted = reviewed()
        wrong = check_problems(runtime, accepted)
        pointer = runtime.pointer_called()
        print(f'web asyncify: {len(runtime.calls)} functions, {len(runtime.reaching)} reach a pause by direct '
              f'calls, {len(pointer)} of those are called through a pointer, '
              f'{sum(1 for name in pointer if name in accepted)} reviewed; '
              f'{len(runtime.removed)} told to the link as never pausing')
        for line in wrong:
            print('web asyncify: ' + line, file=sys.stderr)
        if wrong:
            print('web asyncify: make the call direct, or give the function its line in '
                  'scripts/port/web_asyncify_reviewed.txt: `function | its waits | why none of them pauses`',
                  file=sys.stderr)
        return 1 if wrong else 0
    if len(argv) >= 3 and argv[0] == 'stacks':
        runtime = load(argv[1])
        stacks = collections.Counter()
        for path in argv[2:]:
            stacks.update(json.loads(Path(path).read_bytes().decode('utf-8')))
        wrong = stack_problems(runtime, stacks)
        on_stacks = sorted({name for stack in stacks for name in stack.split(' < ')})
        print(f'web asyncify: {sum(stacks.values())} pauses, {len(stacks)} different stacks, '
              f'{len(on_stacks)} functions on them: {", ".join(on_stacks)}')
        for stack, times in stacks.most_common():
            print(f'  {times:7d}  {stack}')
        for line in wrong:
            print('web asyncify: ' + line, file=sys.stderr)
        return 1 if wrong else 0
    print(__doc__, file=sys.stderr)
    return 2


if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
