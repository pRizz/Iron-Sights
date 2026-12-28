"""One copy of an executable for many concurrent runs, each placed in its own folder by a hard link
(on macOS a clone).

The play tool (lp64_play_run.py) and the mission smoke (audit_buffers.py) start each case from a
copy of the executable in the case's own temporary folder, from several threads at once (the game
reads midas.ini from, and writes files beside, its executable). Copying there per case raced: while
one thread held its copy open for writing, another thread forked to start its case, and the forked
child kept a duplicate of that descriptor until its own exec (close-on-exec closes it only then).
The first thread's exec of its finished copy then failed with ETXTBSY ("Text file busy"), seen in
LP64-005 Task 10's step 8 and in CI on 4a9b541.

SharedExecutable copies the executable once, before any case starts, and links that closed copy into
each case's folder: placing it opens no file for writing, so no fork can inherit a writer.

On macOS (and so in the tvOS simulator) each case gets an APFS clone of the copy instead
(clonefile(2)), made whole by the kernel, so no descriptor is open for writing either. A hard link there let two concurrent cases share a root folder: the game takes its root
from the realpath of its executable, and macOS's realpath may give any of a hard-linked file's
names, so a case read another case's files (TV-002 Task 6: Data/shaders.txt, in about 1 run in 25).

On Windows the game needs its SDL library beside it (WIN64-002; SDL3.dll since the merge of upstream
1.1.0, SDL2.dll for a build from before it): each of RUNTIME_LIBRARIES that sits beside
the executable is copied with it and linked beside each placed copy.
"""
import ctypes
import os
from pathlib import Path
import shutil
import sys
import tempfile

# The libraries a Windows build loads from its own folder (lp64_boot.py copies the same one).
RUNTIME_LIBRARIES = ('SDL3.dll', 'SDL2.dll')


def place_file(source: Path, target: Path) -> None:
    """TARGET as SOURCE's hard link, or on macOS its clone (the module's docstring has why). Raises
    OSError when neither can be made."""
    if sys.platform != 'darwin':
        os.link(source, target)
        return
    libc = ctypes.CDLL(None, use_errno=True)
    if libc.clonefile(os.fsencode(source), os.fsencode(target), 0) != 0:
        number = ctypes.get_errno()
        raise OSError(number, os.strerror(number), str(source), None, str(target))


class SharedExecutable:
    """A context manager holding one closed copy of EXECUTABLE in a private temporary folder; place()
    hard-links (on macOS clones) it into a case's folder under the executable's own name."""

    def __init__(self, executable: Path):
        self.executable = executable
        self._folder = tempfile.TemporaryDirectory(prefix='midas-run-copy-')
        self.copy = Path(self._folder.name)/executable.name
        self.libraries = [executable.parent/name for name in RUNTIME_LIBRARIES
                          if (executable.parent/name).is_file()]
        try:
            shutil.copy2(executable, self.copy)
            for library in self.libraries:
                shutil.copy2(library, Path(self._folder.name)/library.name)
        except BaseException:
            self._folder.cleanup()
            raise

    def place(self, folder: Path) -> Path:
        """Links the copy into FOLDER and gives the link's path. Raises OSError naming both paths
        when the link cannot be made (FOLDER on another file system than the temporary folder):
        copying instead would bring the race back."""
        child = folder/self.executable.name
        try:
            place_file(self.copy, child)
            for library in self.libraries:
                place_file(self.copy.parent/library.name, folder/library.name)
        except OSError as error:
            raise OSError(error.errno, f'cannot link the executable copy {self.copy} into {folder}: '
                                       f'{error.strerror}; a per-case copy would race with concurrent '
                                       'starts (Text file busy)') from error
        return child

    def close(self) -> None:
        self._folder.cleanup()

    def __enter__(self) -> 'SharedExecutable':
        return self

    def __exit__(self, *exc) -> None:
        self.close()
