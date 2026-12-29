"""Turn GE_PROFILE sample files into tables of where the processor time went.

    python scripts/port/bench/bench.py run --keep --repeats 1 --env GE_PROFILE=profile.txt ...
    python scripts/port/bench/bench_profile.py --run fork=build_win/bench-run-<time>/default-dam-walk-fork-1 \\
        --run stock=build_win/bench-run-<time>/default-dam-walk-stock-1 --exe fork=build_win/IronSights.exe \\
        --exe stock=build_win/bench-stock/build/ProjectMidas.exe

Each --run is a kept run folder (profile.txt and frames.csv). The game samples
itself (port/src/port_profile.c); this script names the functions with the
project container's `nm`, keeps the samples of the measured tick window, and
prints processor milliseconds per frame by function: self time and inclusive
time per thread, and with two runs, the functions whose inclusive time differs
most. See scripts/port/benchmarks.md.

--slow FRACTION adds, for each run, where the time went in its slowest frames
(0.01: the slowest 1%, by the run's frames.csv) against all of them. A sample
is charged to a frame by the game tick it was taken in, and the render thread
draws a tick behind the game, so each slow frame's tick is taken with the
ticks --slow-pad either side of it (default 1).

A 64-bit exe (WIN64-003) loads where ASLR puts it: each address in the exe is
moved from its module's M line to the exe's preferred image base, read from
its PE header, before it is named, and its symbols come from the x86_64 `nm`.
A 32-bit exe loads at its preferred base, so its addresses do not move.
"""
import argparse
import bisect
import collections
import ntpath
import subprocess
import sys
from pathlib import Path

import bench_metrics

REPO = Path(__file__).resolve().parents[3]
CONTAINER_ROOT = '/home/dev/project'
FORMAT = '# ge-profile 1'
TITLE_STAGE = bench_metrics.TITLE_STAGE
THREAD_FLOOR = 0.02  # threads below this share of a processor are left out
# An unpaced run's game thread spins in the pump while the renderer catches up,
# polling input and events tens of thousands of times a second. That is the
# benchmark waiting, not the cost of a frame, so it is totalled and set aside.
# The 32-bit compiler prefixes C names with an underscore; the x86_64 one does not.
PUMPS = ('_portPumpEvents', 'portPumpEvents')
# The PE machine field's values, and the container's nm that reads each.
NM_BY_MACHINE = {0x14C: 'i686-w64-mingw32-nm', 0x8664: 'x86_64-w64-mingw32-nm'}

Sample = collections.namedtuple('Sample', 'thread stage tick wake micros addresses')


def parse_profile(text):
    """Return (modules, samples); modules are (base, size, path)."""
    lines = text.splitlines()
    if not lines or not lines[0].startswith(FORMAT):
        raise ValueError('not a ge-profile 1 sample file')
    modules, samples = [], []
    for line in lines[1:]:
        kind, _, rest = line.partition(' ')
        if kind == 'M':
            base, size, path = rest.split(' ', 2)
            modules.append((int(base, 16), int(size, 16), path))
        elif kind == 'S':
            fields = rest.split()
            samples.append(Sample(int(fields[0]), int(fields[1]), int(fields[2]), int(fields[3]),
                                  int(fields[4]), tuple(int(word, 16) for word in fields[5:])))
    return modules, samples


def parse_symbols(nm_text):
    """Sorted (address, name) of the functions in `nm -n --defined-only` output."""
    symbols = []
    for line in nm_text.splitlines():
        fields = line.split(None, 2)
        if len(fields) == 3 and fields[1] in 'tT':
            symbols.append((int(fields[0], 16), fields[2]))
    symbols.sort()
    return symbols


def pe_header(data):
    """The PE machine and preferred image base of an executable's bytes DATA."""
    pe = int.from_bytes(data[0x3C:0x40], 'little')
    if data[pe:pe+4] != b'PE\0\0':
        raise ValueError('not a PE executable')
    machine = int.from_bytes(data[pe+4:pe+6], 'little')
    optional = pe+24
    magic = int.from_bytes(data[optional:optional+2], 'little')
    if magic == 0x20B:  # PE32+: an 8-byte ImageBase at offset 24
        return machine, int.from_bytes(data[optional+24:optional+32], 'little')
    return machine, int.from_bytes(data[optional+28:optional+32], 'little')


class Namer:
    """Names an address: a function of the game, or the module it lies in. With PREFERRED_BASE, the
    exe's image base, an address in the exe is first moved from where its M line says the exe loaded."""

    def __init__(self, modules, symbols, executable_name, preferred_base=None):
        self.modules = sorted(modules)
        self.starts = [address for address, _ in symbols]
        self.names = [name for _, name in symbols]
        self.executable = executable_name.lower()
        self.preferred_base = preferred_base

    def loaded_base(self, module_name):
        for base, _, path in self.modules:
            if ntpath.basename(path).lower() == module_name.lower():
                return base
        return None

    def module_of(self, address):
        for base, size, path in self.modules:
            if base <= address < base+size:
                return ntpath.basename(path)
        return None

    def name(self, address):
        maybe_module = self.module_of(address)
        if maybe_module is None:
            return None
        if maybe_module.lower() != self.executable:
            return f'[{maybe_module}]'
        if self.preferred_base is not None:
            address += self.preferred_base-self.loaded_base(maybe_module)
        index = bisect.bisect_right(self.starts, address)-1
        return self.names[index] if index >= 0 else f'[{maybe_module}]'


def named_stack(sample, namer):
    """The sample's frames, innermost first, dropping addresses in no module
    (a walk that ran off a frame-pointer-less function) and repeats."""
    stack = []
    for address in sample.addresses:
        maybe_name = namer.name(address)
        if maybe_name is not None and (not stack or stack[-1] != maybe_name):
            stack.append(maybe_name)
    return stack or ['[unknown]']


def window_samples(samples, first_tick, last_tick):
    return [sample for sample in samples
            if sample.stage != TITLE_STAGE and first_tick <= sample.tick < last_tick]


def thread_name(stack):
    """A thread is named by its outermost function of the game."""
    for name in reversed(stack):
        if not name.startswith('['):
            return name
    return stack[-1]


def aggregate(samples, namer, first_tick, last_tick, maybe_ticks=None):
    """Per-thread processor time in the tick window, in milliseconds per frame.

    A thread's samples over the sampler's wake-ups is its share of a processor;
    that share of the window's wall time, over the frames, is its cost a frame.
    With MAYBE_TICKS only the samples taken in those ticks of the window count,
    over that many frames: the cost a frame of a chosen set of frames.
    """
    window = window_samples(samples, first_tick, last_tick)
    if not window:
        raise ValueError('no samples in the measured window')
    wakes = max(sample.wake for sample in window)-min(sample.wake for sample in window)+1
    wall_ms = (max(sample.micros for sample in window)-min(sample.micros for sample in window))/1000
    frames = last_tick-first_tick
    period_ms = wall_ms/wakes  # between two wake-ups of the sampler
    if maybe_ticks is not None:
        ticks = {tick for tick in maybe_ticks if first_tick <= tick < last_tick}
        window = [sample for sample in window if sample.tick in ticks]
        if not window:
            return []
        # The wake-ups that fell in these ticks: those in which any thread was sampled there.
        wakes, frames = len({sample.wake for sample in window}), len(ticks)
    ms_per_sample = period_ms/frames
    threads = {}
    for sample in window:
        thread = threads.setdefault(sample.thread, {'samples': 0, 'pump': 0, 'self': collections.Counter(),
                                                    'inclusive': collections.Counter(),
                                                    'roots': collections.Counter(),
                                                    'stacks': collections.Counter()})
        stack = named_stack(sample, namer)
        thread['samples'] += 1
        thread['roots'][thread_name(stack)] += 1
        if any(pump in stack for pump in PUMPS):
            thread['pump'] += 1
            continue
        thread['self'][stack[0]] += 1
        thread['inclusive'].update(set(stack))
        thread['stacks'][';'.join(reversed(stack))] += 1
    result = []
    for thread in threads.values():
        share = thread['samples']/wakes
        if share < THREAD_FLOOR:
            continue
        result.append({
            'root': thread['roots'].most_common(1)[0][0], 'share': share,
            'ms': (thread['samples']-thread['pump'])*ms_per_sample, 'pump_ms': thread['pump']*ms_per_sample,
            'self': {name: count*ms_per_sample for name, count in thread['self'].items()},
            'inclusive': {name: count*ms_per_sample for name, count in thread['inclusive'].items()},
            'stacks': thread['stacks'],
        })
    result.sort(key=lambda thread: -thread['ms'])
    return result


def top(table, count):
    return sorted(table.items(), key=lambda item: -item[1])[:count]


def render_run(label, threads, count):
    lines = [f'## {label}', '']
    for thread in threads:
        waiting = f", plus {thread['pump_ms']:.2f} ms waiting in the pump" if thread['pump_ms'] else ''
        lines += [f"### Thread under `{thread['root']}`: {thread['ms']:.2f} ms a frame{waiting}", '',
                  '| Self ms | Function | | Inclusive ms | Function |', '|---:|---|---|---:|---|']
        for (self_name, self_ms), (all_name, all_ms) in zip(top(thread['self'], count),
                                                            top(thread['inclusive'], count)):
            lines.append(f'| {self_ms:.3f} | `{self_name}` | | {all_ms:.3f} | `{all_name}` |')
        lines.append('')
    return lines


def inclusive_totals(threads):
    totals = collections.Counter()
    for thread in threads:
        totals.update(thread['inclusive'])
    return totals


def render_difference(base_label, base, other_label, other, count):
    """Functions whose inclusive time differs most between two runs."""
    names = set(base) | set(other)
    rows = sorted(((other.get(name, 0.0)-base.get(name, 0.0), name) for name in names),
                  key=lambda row: -abs(row[0]))[:count]
    lines = [f'## Largest differences, {other_label} against {base_label} (inclusive ms a frame, all threads)', '',
             f'| Difference | {base_label} | {other_label} | Function |', '|---:|---:|---:|---|']
    for difference, name in rows:
        lines.append(f'| {difference:+.3f} | {base.get(name, 0.0):.3f} | {other.get(name, 0.0):.3f} | `{name}` |')
    return lines+['']


def slow_ticks(frames_text, first_tick, last_tick, fraction, pad):
    """The window's slowest FRACTION of frames, from a run's frame log.

    Returns (slow frames slowest first, the window's median interval in ms, the ticks to
    charge to them: each slow frame's tick and the PAD ticks either side).
    """
    _, frames = bench_metrics.parse_log(frames_text)
    window = bench_metrics.select_window(frames, first_tick, last_tick)
    if not window:
        raise ValueError('the frame log holds no frames of the measured window')
    slow = bench_metrics.slowest_frames(window, fraction)
    median_ms = bench_metrics.percentile(sorted(frame.interval for frame in window), 0.5)/1000
    ticks = {frame.tick+offset for frame in slow for offset in range(-pad, pad+1)}
    return slow, median_ms, ticks


def render_slow(label, all_totals, slow_threads, slow, median_ms, ticks, fraction, pad, count):
    """Functions that cost most more in a run's slowest frames than in all of them."""
    slow_totals = inclusive_totals(slow_threads)
    samples = sum(sum(thread['stacks'].values()) for thread in slow_threads)
    stretches = bench_metrics.tick_ranges(frame.tick for frame in slow)
    shown = ', '.join(str(first) if first == last else f'{first}-{last}' for first, last in stretches[:12])
    more = f' and {len(stretches)-12} more' if len(stretches) > 12 else ''
    lines = [f'## Slowest {fraction:.1%} of frames, {label} (inclusive ms a frame, all threads)', '',
             f'{len(slow)} frames of {slow[-1].interval/1000:.2f} to {slow[0].interval/1000:.2f} ms, against a '
             f'median frame of {median_ms:.2f} ms; at ticks {shown}{more}. Charged by game tick: each slow '
             f"frame's tick and {pad} either side, {len(ticks)} ticks and {samples} samples outside the pump, "
             'so the neighbours dilute a lone slow frame. Read a row with few samples behind it as a hint.',
             '', '| Difference | All frames | Slow frames | Function |', '|---:|---:|---:|---|']
    names = set(all_totals) | set(slow_totals)
    rows = sorted(((slow_totals.get(name, 0.0)-all_totals.get(name, 0.0), name) for name in names),
                  key=lambda row: -row[0])[:count]
    for difference, name in rows:
        lines.append(f'| {difference:+.3f} | {all_totals.get(name, 0.0):.3f} | '
                     f'{slow_totals.get(name, 0.0):.3f} | `{name}` |')
    return lines+['']


def read_symbols(executable):
    """Function symbols of a game executable, from the project container's nm for its machine, and
    its preferred image base."""
    machine, preferred_base = pe_header(executable.read_bytes()[:4096])
    if machine not in NM_BY_MACHINE:
        raise SystemExit(f'bench: {executable} is neither an i686 nor an x86_64 PE executable')
    relative = executable.resolve().relative_to(REPO).as_posix()
    mount = f'{REPO.as_posix()}:{CONTAINER_ROOT}'
    listing = subprocess.run(['docker', 'run', '--rm', '-v', mount, '-w', CONTAINER_ROOT, 'goldeneye-ups',
                              NM_BY_MACHINE[machine], '-n', '--defined-only', relative],
                             check=True, capture_output=True, text=True).stdout
    return without_underscore(parse_symbols(listing), machine), preferred_base


def without_underscore(symbols, machine):
    """SYMBOLS with the i686 compiler's leading underscore taken off C and C++ names, so a 32-bit
    and a 64-bit run name a function alike and compare row by row."""
    if machine != 0x14C:
        return symbols
    return [(address, name[1:] if name.startswith('_') else name) for address, name in symbols]


def labelled(items, what):
    pairs = {}
    for item in items or []:
        label, separator, path = item.partition('=')
        if not separator:
            raise SystemExit(f'bench: {what} wants label=path, got {item!r}')
        pairs[label] = (REPO/path).resolve()
    return pairs


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument('--run', action='append', required=True, metavar='LABEL=FOLDER',
                        help='a kept run folder holding profile.txt (repeatable; the first is the base)')
    parser.add_argument('--exe', action='append', required=True, metavar='LABEL=PATH',
                        help='the executable each run used, for its symbols')
    parser.add_argument('--first-tick', type=int, default=300)
    parser.add_argument('--last-tick', type=int, default=3900)
    parser.add_argument('--top', type=int, default=25, help='rows per table')
    parser.add_argument('--slow', type=float, metavar='FRACTION',
                        help="also attribute each run's slowest frames, e.g. 0.01 for the slowest 1%%")
    parser.add_argument('--slow-pad', type=int, default=1,
                        help='ticks either side of a slow frame charged to it (default 1)')
    parser.add_argument('--out', help='write the Markdown here instead of printing it')
    parser.add_argument('--folded', help='also write folded stacks (flame graph input) with this prefix')
    options = parser.parse_args()
    runs, executables = labelled(options.run, '--run'), labelled(options.exe, '--exe')
    lines, totals = ['# Profile', '', f'Ticks {options.first_tick} to {options.last_tick}; processor '
                     'milliseconds per frame from samples. Self is time in the function itself; inclusive '
                     'adds everything it called. Names in brackets are modules without symbols. Time the game thread '
                     'spends in the pump is set aside: unpaced, it spins there waiting for the renderer.', ''], {}
    for label, folder in runs.items():
        if label not in executables:
            raise SystemExit(f'bench: no --exe for {label}')
        modules, samples = parse_profile((folder/'profile.txt').read_text(encoding='utf-8', errors='replace'))
        symbols, preferred_base = read_symbols(executables[label])
        namer = Namer(modules, symbols, executables[label].name, preferred_base)
        threads = aggregate(samples, namer, options.first_tick, options.last_tick)
        totals[label] = inclusive_totals(threads)
        lines += render_run(label, threads, options.top)
        if options.slow:
            slow, median_ms, ticks = slow_ticks((folder/'frames.csv').read_text(encoding='utf-8'),
                                                options.first_tick, options.last_tick, options.slow,
                                                options.slow_pad)
            slow_threads = aggregate(samples, namer, options.first_tick, options.last_tick, ticks)
            lines += render_slow(label, totals[label], slow_threads, slow, median_ms, ticks, options.slow,
                                 options.slow_pad, options.top)
        if options.folded:
            folded = collections.Counter()
            for thread in threads:
                folded.update(thread['stacks'])
            Path(f'{options.folded}-{label}.txt').write_text(
                ''.join(f'{stack} {count}\n' for stack, count in folded.most_common()), encoding='utf-8')
    labels = list(runs)
    for other in labels[1:]:
        lines += render_difference(labels[0], totals[labels[0]], other, totals[other], options.top*2)
    text = '\n'.join(lines)
    if options.out:
        Path(options.out).write_text(text+'\n', encoding='utf-8', newline='\n')
        print('bench: wrote', options.out)
    else:
        print(text)
    return 0


if __name__ == '__main__':
    sys.exit(main())
