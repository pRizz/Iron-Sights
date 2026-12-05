# FORK-023 — Bright Builds standards adoption and Bun checks

**Status:** Installed locally.

Adopted the managed Bright Builds Rules corpus from
`bright-builds-llc/bright-builds-rules`, requested ref `main`, resolved commit
`a1acfa84acf49d4fd6fbc0b00ad7dfa97e1e2c36`. This adds standards and verification
guidance absent from the inherited upstream baseline, without changing gameplay
or the comparison ref. The managed sidecar, contribution block, PR template,
local standards pages, Bun checker, README badges and read-only GitHub checks
workflow retain upstream ownership/markers and an audit trail. Upstream MIT
copyright and permission text are retained separately.

The existing AGENTS and CONTRIBUTING content is preserved outside managed
blocks. The inherited project PR template was backed up before replacement and
preserved as `scripts/port/project_pr_checklist.md`; local guidance requires it
alongside the managed template and fork inventory. `readme.md` is renamed to
`README.md` for case-sensitive managed updates, with inventory links corrected.
Managed badges include the owner-specific OpenLinks badge; local overrides keep
the game/fork identity primary and avoid unrelated in-game branding changes or
mandatory global skill installation. No optional Codex skill was installed.

The existing pre-commit hook now runs the managed Bun checker before staged
gallery verification; its Python configuration, freshness checks, review stop
and partial-staging protection remain. The starter checker runs in its own
GitHub workflow on pushes/PRs/manual dispatch, without adding a package manifest,
lockfile or application dependency. Bun is a development tool only. On the
audited Windows machine its existing npm-managed global installation was
upgraded from 1.1.16 to stable 1.4.4 and verified in PowerShell and Git Bash.

The initial checker reported 195 pre-existing file-length findings. The
user-owned TSV records 96 exact-file exceptions and six generated/vendor
directories, with reasons. New source files outside those directories remain
checked; this is a documented adoption baseline, not a whole-game refactor or
claim of complete standards compliance. The managed checker is unchanged.
The overrides preserve native interfaces and the scoped verification workflow.

The owner's concurrent-play rule now requires checking running executable paths
and using separate build/runtime directories when development could collide
with a live Windows player. The main executable and player data must remain
untouched; task-owned audit processes/copies are separate. Gallery generation
accepts `--executable` for an already built isolated binary and refuses its
default Windows player build while that binary is running. The unmodified puff
vendor directory had a narrowly scoped file-length exception, removed with it
in FORK-033. Sources include
AGENTS.md, the gallery script/guide and the user-owned checker baseline; HD
prototype delivery and its later removal are FORK-033.

Unattended rules updates are explicitly disabled: future updates must preserve
the fork inventory and review requirements. The manual status/update guide
records the pinned formatter stack, isolated Windows formatter environment,
managed-file ownership and local exception policy. Local installer backups are
ignored; the project checklist remains versioned. Rules/docs-only work does not
require a game rebuild or render regeneration.

**Sources:** [local guidance](../AGENTS.md), [managed sidecar](../AGENTS.bright-builds.md),
[standards index](../standards/index.md), [overrides](../standards-overrides.md),
[adoption audit](../bright-builds-rules.audit.md),
[checker](../scripts/bright-builds-check.ts),
[checks workflow](../.github/workflows/bright-builds-checks.yml),
[hook](../.githooks/pre-commit), [baseline](../.bright-builds-rules-checks.tsv),
[project checklist](../scripts/port/project_pr_checklist.md),
[maintenance guide](../scripts/port/bright_builds_rules.md),
[upstream license](../tools/BRIGHT_BUILDS_RULES_LICENSE.txt).
**Validation:** Installer status reports `installed` without managed drift,
auto-update disabled and checks CI enabled. The combined pre-commit hook passed:
Bun checked 704 source files with 101 reasoned exceptions and zero findings;
staged gallery freshness/integrity also passed. Existing project guidance,
README content, checklist and root license preservation were checked. New
user-owned rules docs passed the pinned GFM/frontmatter Markdown check; shell
syntax validation passed. No game rebuild or render regeneration was needed.

The owner's 2026-10-25 delivery preference is now recorded in the repo-local
AGENTS/CONTRIBUTING guidance and `standards-overrides.md`: validated authorized
work is committed and pushed directly to `main`, without creating a feature
branch or PR by default. Explicit user requests and external requirements remain
exceptions; PR templates/checklists apply only when a PR is needed. This changes
the fork workflow, preserves normal checks/protections and leaves managed upstream
files intact. The in-progress web refinement is moved to direct-main delivery;
its existing PR is closed without using a PR merge.

The rules change passed the scoped Markdown check and pre-commit standards/
gallery checks and was pushed directly to main as `69842af`, together with the
verified room refinements in `ed459f2`. PR #2 was closed rather than merged.
