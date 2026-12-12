"""A macOS audit's own pipeline cache: a stand-in bundle with an identifier of the audit's.

Apple's OpenGL draws through Metal, and macOS keeps the pipelines it has built in a cache per bundle
identifier: <DARWIN_USER_CACHE_DIR>/<identifier>/com.apple.metal (a program with no bundle shares
<DARWIN_USER_CACHE_DIR>/com.apple.metal with every other one). A game run from a bundle whose
Info.plist names an identifier never used before therefore starts as a new player's does, with no
pipeline built, and a second audit with the same identifier starts warm. late_load_audit.py
--bundle-id uses this; see scripts/port/late_loads.md, "Pipelines on macOS".

Only identifiers that start with 'example.' are taken, so that no audit can share, or forget, the
cache of the shipped game.
"""
import plistlib
import re
import shutil
import subprocess
from pathlib import Path

REPO = Path(__file__).resolve().parents[2]
BUNDLE_NAME = 'Audit.app'
ID_PATTERN = re.compile(r'example\.[A-Za-z0-9-]+(\.[A-Za-z0-9-]+)*')
# What the package carries for a first run (DEFAULT_FILES in macos_platform_cases.py): a bundled game
# copies them from Contents/Resources into its root on every start.
DEFAULT_FILES = (('tools/gamecontrollerdb.txt', 'gamecontrollerdb.txt'),
                 ('tools/gamecontrollerdefault.txt', 'gamecontrollerdefault.txt'),
                 ('tools/midas_ini_help.txt', 'midas_ini_help.txt'),
                 ('tools/shaders_base.txt', 'Data/shaders_base.txt'))


def check_id(bundle_id):
    """BUNDLE_ID, or ValueError when it is not one an audit may use."""
    if not ID_PATTERN.fullmatch(bundle_id):
        raise ValueError(f'{bundle_id!r} is not an audit\'s identifier: it starts with "example." and has only '
                         'letters, digits, hyphens and dots')
    return bundle_id


def info_plist(bundle_id, executable_name):
    """The stand-in's Info.plist. LSUIElement keeps it out of the Dock whatever the game does."""
    return plistlib.dumps({'CFBundleIdentifier': check_id(bundle_id), 'CFBundleExecutable': executable_name,
                           'CFBundleName': 'Iron Sights audit', 'CFBundlePackageType': 'APPL',
                           'CFBundleInfoDictionaryVersion': '6.0', 'LSUIElement': True})


def make_bundle(executable, folder, bundle_id):
    """FOLDER/Audit.app around a copy of EXECUTABLE, named BUNDLE_ID; returns the copy's path."""
    contents = folder/BUNDLE_NAME/'Contents'
    target = contents/'MacOS'/executable.name
    target.parent.mkdir(parents=True, exist_ok=True)
    shutil.copy2(executable, target)
    (contents/'Info.plist').write_bytes(info_plist(bundle_id, executable.name))
    for source, name in DEFAULT_FILES:
        resource = contents/'Resources'/name
        resource.parent.mkdir(parents=True, exist_ok=True)
        shutil.copy2(REPO/source, resource)
    return target


def user_cache_dir():
    """This user's cache folder, as macOS names it (not under HOME)."""
    return Path(subprocess.run(['getconf', 'DARWIN_USER_CACHE_DIR'], check=True, capture_output=True,
                               text=True).stdout.strip())


def cache_folder(bundle_id, cache_dir):
    """Where macOS keeps what it built for BUNDLE_ID: pipelines, and the shader compiler's modules."""
    return cache_dir/check_id(bundle_id)


def cache_bytes(folder):
    """The bytes of every file under FOLDER; 0 when it is missing."""
    return sum(path.stat().st_size for path in folder.rglob('*') if path.is_file()) if folder.is_dir() else 0


def forget(bundle_id, cache_dir):
    """Delete BUNDLE_ID's cache folder; True when there was one."""
    folder = cache_folder(bundle_id, cache_dir)
    if not folder.is_dir():
        return False
    shutil.rmtree(folder)
    return True
