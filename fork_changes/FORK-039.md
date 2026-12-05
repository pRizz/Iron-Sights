# FORK-039 — Archived upstream PR #104 gameplay capture harness

**Status:** Removed from fork `main`; no game behavior or default changes.

The PR-specific Windows capture runner and instructions introduced in
`e4a1e07` and refined in `d433559` were removed from the maintained fork after
the upstream ambient-light test. The former
`scripts/port/audit_upstream_pr104.ps1` and `scripts/port/pr104_gameplay.md`
are preserved in a local `PR-104-ambient-light` archive outside Git, together
with ignored videos, telemetry, logs and a checksum manifest. The separate PR
worktree remains available. Upstream 1.0.2b has no equivalent audit runner;
fork `main` no longer carries this contribution-only tooling.

**Validation:** Before removal, the isolated PR head `05a8d83` build recorded
180-second manual Dam and Facility runs with 178 process samples each. Both
exited cleanly without a crash log, and the user reported no lighting or
geometry issue. The archive retained 15 run folders and 199 evidence files;
the tooling files and the two completed gameplay videos have SHA-256 checksums.
