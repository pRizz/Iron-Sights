#!/usr/bin/env python3
"""Fail when upstream's settings code and the fork's both answer one midas.ini key.

A key read from midas.ini, or set in a menu, is offered to video.c first, then
to the input code, then to the fork's modules through joy_port.c. The first to
know it takes it, so a key that two of them know leaves the later one unread:
upstream 1.1.0's skip_intro and hdr_paper_white did that to FORK-121 and
FORK-082 on the merge branch, and nothing failed (FORK-148).

The keys are read from the source: video.c's table and comparisons, the input
files' comparisons, and the option keys named in the files that define the
handlers joy_port.c calls. Code under #ifdef GE_GPU is left out, since the
fork builds without that renderer.
"""
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
COMPARED = re.compile(r'str(?:case)?cmp\(\s*key,\s*"([a-z0-9_]+)"')
TABLE_KEY = re.compile(r'^    \{ "([a-z0-9_]+)",\s+&s_Cfg', re.M)
OPTION_ROW = re.compile(r'^\s*(?:TOGGLET?|ENUM[RP]|INTR|TENTHS|HUNDREDTHS|PCT)\s*\(\s*"([a-z0-9_]+)"', re.M)
HANDLER = re.compile(r'\b(port\w+Option(?:Set|Get))\(key')
VIDEO = ('videoSetDisplayOption', 'portVideoOptionGet', 'portVideoOptionSet')
INPUT = ('portInputSetOption', 'portInputOptionGet', 'portInputOptionSet')
FORK = ('portJoyPortSetOption', 'portJoyPortOptionGet', 'portJoyPortOptionSet')


def without_gpu(source):
    """The source as a build without GE_GPU compiles it, as far as keys go."""
    inside = 0
    kept = []
    for line in source.splitlines():
        if inside:
            if re.match(r'\s*#\s*if', line):
                inside += 1
            elif re.match(r'\s*#\s*endif', line):
                inside -= 1
            elif inside == 1 and re.match(r'\s*#\s*else', line):
                inside = 0
                kept.append('#if 1')
            continue
        if re.match(r'\s*#\s*ifdef\s+GE_GPU\b', line):
            inside = 1
            continue
        kept.append(line)
    return '\n'.join(kept)


def body(source, name):
    """The text of one function's definition, or '' when the file has none."""
    found = re.search(r'^[a-z][^\n;]*\b' + name + r'\([^;{]*\)\s*\{', source, re.M)
    if not found:
        return ''
    depth, end = 1, found.end()
    while depth and end < len(source):
        depth += {'{': 1, '}': -1}.get(source[end], 0)
        end += 1
    return source[found.start():end]


def compared(source, names):
    return {key for name in names for key in COMPARED.findall(body(source, name))}


def owners(files):
    """{'video': keys, 'input': keys, 'fork': {key: file}} from {file name: source}."""
    files = {name: without_gpu(text) for name, text in files.items()}
    video = set(TABLE_KEY.findall(files['video.c'])) | compared(files['video.c'], VIDEO)
    given = set().union(*(compared(text, INPUT) for name, text in files.items() if name.startswith('input_')))
    options = set(OPTION_ROW.findall(files['port_options.c']))
    chain = '\n'.join(body(files['joy_port.c'], name) for name in FORK)
    handlers = set(HANDLER.findall(chain)) - set(VIDEO + INPUT)
    fork = {key: 'joy_port.c' for key in COMPARED.findall(chain)}
    for name, text in files.items():
        if any(body(text, handler) for handler in handlers):
            fork.update({key: name for key in re.findall(r'"([a-z0-9_]+)"', text) if key in options})
    return {'video': video, 'input': given, 'fork': fork}


def shared_keys(found):
    first = {**{key: 'the input code' for key in found['input']}, **{key: 'video.c' for key in found['video']}}
    return [f'{key}: {first[key]} answers it before {name}, which never sees it'
            for key, name in sorted(found['fork'].items()) if key in first]


def main():
    files = {path.name: path.read_text(encoding='utf-8', errors='replace')
             for path in sorted((ROOT / 'port/src').glob('*.c'))}
    found = owners(files)
    if not (found['video'] and found['input'] and found['fork']):
        print('option owners: no keys were read; the handlers have been renamed', file=sys.stderr)
        return 1
    errors = shared_keys(found)
    for error in errors:
        print('option owners: ' + error, file=sys.stderr)
    if not errors:
        print(f"Option owners: none of the fork's {len(found['fork'])} keys is answered by upstream's code first.")
    return 1 if errors else 0


if __name__ == '__main__':
    sys.exit(main())
