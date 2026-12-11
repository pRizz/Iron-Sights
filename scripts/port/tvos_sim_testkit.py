"""A stand-in tvOS simulator for the harnesses' ROM-free tests (TV-001 Task 3).

FakeSimulator puts a fake `xcrun` first on PATH and sets IRONSIGHTS_TVOS_SIMULATOR, so a harness
starts its child through tvos_sim as it would in the simulator. The fake records `simctl install`,
`launch`, `terminate`, `uninstall` and `get_app_container` (TV-005 Task 2; no app is ever found
installed), a launch printing FAKE_LAUNCH_OUTPUT and exiting FAKE_LAUNCH_EXIT, an install exiting
FAKE_INSTALL_EXIT; it runs `xcrun simctl spawn UDID CHILD` as simctl does in the
measurements (scripts/port/apple_tv_tv_001.md): it runs CHILD
in a device data folder of its own, with only the SIMCTL_CHILD_ variables (unprefixed) and a PATH,
passes an exit status through, and for a signal n prints simctl's line and exits 128 + n. Each spawn
is recorded: its arguments, its working folder and the child's environment. tvos_sim's build platform
check is answered as the tvOS simulator's, since a stand-in executable is a shell script.
"""
import json
import os
from pathlib import Path
import sys
import tempfile
from unittest import mock

import tvos_sim

UDID = 'FAKE-SIMULATOR-UDID'
FAKE_XCRUN = '''\
import json, os, subprocess, sys
APP_VERBS = ('install', 'launch', 'terminate', 'uninstall', 'get_app_container')
arguments = sys.argv[1:]
if arguments[:1] == ['simctl'] and len(arguments) > 2 and arguments[1] in APP_VERBS:
    with open(os.environ['FAKE_XCRUN_LOG'], 'a') as log:
        log.write(json.dumps({'argv': arguments, 'cwd': os.getcwd(), 'env': {
            key[len('SIMCTL_CHILD_'):]: value for key, value in os.environ.items()
            if key.startswith('SIMCTL_CHILD_')}}) + '\\n')
    if arguments[1] == 'launch':
        sys.stdout.write(os.environ.get('FAKE_LAUNCH_OUTPUT', ''))
        sys.exit(int(os.environ.get('FAKE_LAUNCH_EXIT', '0')))
    if arguments[1] == 'install':
        sys.exit(int(os.environ.get('FAKE_INSTALL_EXIT', '0')))
    sys.exit(2 if arguments[1] == 'get_app_container' else 0)
if arguments[:2] != ['simctl', 'spawn'] or len(arguments) < 4:
    print(f'fake xcrun: unexpected arguments {arguments}', file=sys.stderr)
    sys.exit(99)
child_env = {key[len('SIMCTL_CHILD_'):]: value for key, value in os.environ.items()
             if key.startswith('SIMCTL_CHILD_')}
with open(os.environ['FAKE_XCRUN_LOG'], 'a') as log:
    log.write(json.dumps({'argv': arguments, 'cwd': os.getcwd(), 'env': child_env}) + '\\n')
child_env.setdefault('PATH', '/usr/bin:/bin')
code = subprocess.run(arguments[3:], cwd=os.environ['FAKE_DEVICE_DATA'], env=child_env).returncode
if code < 0:
    print(f'Child process terminated with signal {-code}: fake', file=sys.stderr, flush=True)
    sys.exit(128 - code)
sys.exit(code)
'''


class FakeSimulator:
    """A context manager: while it is open, tvos_sim's helpers start children in the fake."""

    def __init__(self):
        self._folder = tempfile.TemporaryDirectory(prefix='midas-fake-simulator-')
        folder = Path(self._folder.name)
        self.log = folder/'spawns.jsonl'
        self.device_data = folder/'data'
        self.device_data.mkdir()
        xcrun = folder/'bin'/'xcrun'
        xcrun.parent.mkdir()
        xcrun.write_text(f'#!{sys.executable}\n{FAKE_XCRUN}')
        xcrun.chmod(0o755)
        self._patches = [
            mock.patch.dict(os.environ, {
                'PATH': f'{xcrun.parent}{os.pathsep}{os.environ.get("PATH", "")}',
                tvos_sim.VARIABLE: UDID,
                'FAKE_XCRUN_LOG': str(self.log),
                'FAKE_DEVICE_DATA': str(self.device_data),
            }),
            mock.patch.object(tvos_sim, 'build_platform', return_value=tvos_sim.SIMULATOR_PLATFORM),
        ]

    def spawns(self) -> list[dict]:
        """Every spawn so far, oldest first: {'argv': [...], 'cwd': ..., 'env': {...}}."""
        if not self.log.exists():
            return []
        return [json.loads(line) for line in self.log.read_text().splitlines()]

    def __enter__(self) -> 'FakeSimulator':
        for patch in self._patches:
            patch.start()
        return self

    def __exit__(self, *exc) -> None:
        for patch in reversed(self._patches):
            patch.stop()
        self._folder.cleanup()
