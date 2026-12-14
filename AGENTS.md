# Warlords II: start here

A standalone C99 reconstruction of Warlords II (Classic 1.02 / 1.02a / 1.11 and Deluxe 2.2–2.2.6) as a
playable Windows game. Shares its decompilation ruleset with Warlords I (`D:\warlords-1-source`).

## Read before any work

1. `D:\warlords-1-source\docs\DECOMPILE_RULES.md`: the shared Warlords I and II ruleset. Finish line,
   zero-duplication gate, Warlords III as an answer key, integration gate, proof gates.
2. [docs/USER_FEEDBACK.md](docs/USER_FEEDBACK.md): the owner's decisions. They win over everything else.
3. [docs/ROADMAP.md](docs/ROADMAP.md): Classic-first order, Deluxe sharing plan and the decompilation bar.
4. [docs/FRONTEND.md](docs/FRONTEND.md), [docs/STARTSCREEN.md](docs/STARTSCREEN.md),
   [docs/NEWGAME.md](docs/NEWGAME.md): Classic front-end specifications.
5. `LOCATIONS.md` (local only, git-ignored): where the game files, tools, builds and clones live on each
   machine. Read it before saying anything is missing.

## Hard stops

Stop and ask the owner, or the reviewer (Carbon) where noted, instead of going on, when:

- **The duplication gate has not been run** (DECOMPILE_RULES section 2). No function is touched before
  its tables, branches, worktrees, `possibly_in_c` and cross-edition matches are checked.
- **Uncommitted work on `main` is not reconciled.** Split and land the Classic checker/FE-pilot work and
  park paused Deluxe gameplay edits on `claude/rescue-deluxe-round7` before opening any new wave.
- **Front-end order would break.** Classic front-end first; paused Deluxe single-scenario replay work stays
  off `main` until Classic's front end passes.
- **A new per-function C test executable or one-off Python verifier** would be added. Use a spec row in
  `research/check-specs.tsv` (or `check-specs-deluxe.tsv`) and `tools/check_function.py` submodules instead.
- **A function would be written a second time**, or dead-linked in `pilot_*.c` without live integration.
  No new block-only wave while the active group's unintegrated backlog exceeds one wave.
- **Warlords III code would be copied** without checking every branch against the DOS instructions.
  The DOS binary wins every disagreement.
- **A proof is ungated**: fewer than 200 cases, below the coverage/junk-fill/mutation gates, or warnings at
  `/W4`. Report it as ungated; do not call it proven.
- **A push, a licence, or a committed original game file.** Commit locally only; ask before pushing.
- **A source file would pass 400 lines.** Split it, behaviour unchanged.
- **A rule change, an architecture change or a new wave plan.** Carbon reviews it first.

## Ground rules

- Work on `main` in the clone `LOCATIONS.md` names for this machine; scratch goes in `.work\<task>`.
- Keep Classic and Deluxe sharing `src/modern/common` and edition-switched game rules; never duplicate fixes.
- Builds and checks run where `LOCATIONS.md` says, every command bounded by a timeout.
- Never kill a process by name; stop only a PID you started, with its tree.
