# FORK-097 — Browser CI: Playwright install during the SDK build

**Status:** on `main` (2026-11-28; owner decision the same day). In the
`build` job of `.github/workflows/web-pages.yml`, `bunx playwright install
--with-deps chromium` runs in the background during "Build pinned SDK game
and filesystem fixture without a ROM", logging to
`$RUNNER_TEMP/playwright-install.log`; the step waits for it, prints its log
and fails if it failed. It used to run at the end of "Assemble and verify
the public artifact". No audit or command was removed or changed. This is
fork tooling with no upstream counterpart.

**Why:** over ten successful runs the job took 5.8 to 8.6 minutes (median
6.8). The SDK build step took 142 s (122 to 181): on run 46196247839 the
image pull 19 s, the compile 75 s and the callback-types audit 28 s. The
assemble step took 26 s (19 to 41), mostly the Playwright install. The
browser tests took 224 s (172 to 290), one after another on SwiftShader:
`room-audit` 127 s, `startup-ui` 44 s, `touch` 20 s, `launcher-ui` 5.5 s
and the last three about 2 s.

**Tried and reverted:** 163414d also ran `test:room` in the background
beside the other six audits. On its run (46199723326) the six took 185 s
instead of about 73 s (`startup-ui` 145 s instead of 44, near its 60 s
waits), the step 279 s against the 224 s median, and the job 8.2 minutes:
SwiftShader renders on the CPU, and two browsers on the runner's four cores
slow each other by more than the overlap saves. Even allowing for that
runner being about 1.3 times slow (its ROM-free tests took 9.7 s against
7.5 s), there was no saving and a timeout risk, so the step runs the seven
audits in order again, as before.

**Considered and not done:** ccache inside the pinned emsdk container (a
toolchain change), separate browser-test jobs (each pays about a minute of
setup and an artifact download) and caching the emsdk image (restoring it
costs about what pulling does).

**Validation:** the run block passes `bash -n`. On run 46199723326 the
install overlap moved about 23 s out of the assemble step (3 s instead of
26), but the build step took 183 s: the image pull 31 s instead of 16 to 19
(sharing the network with the download) and the compile 100 s instead of
75 to 79, on a runner about 1.3 times slow. On the second run (f9ba4da,
run 46200631588, the audits in order again) the build step took 140 s
against its 142 s median before (the pull 32 s, slower again beside the
download; the compile 73 s, as before) and the assemble step 2 s instead of
26, so the overlap saves about 24 s a run. That job took 5.6 minutes and
the push to deployed site 6.0 minutes, with the browser tests at 176 s, near
their fastest before (172 s); one fast run, so most of the gap to the 6.8
minute median is the runner, not this change.
