# Direction from the owner

Newest first. Each entry records what was decided and where it came from.

## 2026-12-04: drive Warlords II to a game a person can play, Classic first

Review of the paused Codex work found the checking method sound but the order wrong: no title screen,
main menu, sound or save writer in either edition, a full match not playable, and most recent effort
spent matching computer turns bit for bit on single scenarios.

- **Finish line.** Launch the Windows program for Classic, see the original opening and title screen,
  pick a scenario and players on the game's own screens, play a complete match against computer
  opponents to victory or defeat with the original sound and music, saving and loading on the way,
  without a crash. Deluxe follows on the same code.
- **Order.** Boot, opening, title, scenario and player setup; then a whole turn loop with computer
  players on any scenario; then sound and music; then save and load from the game's own screens.
- **Front end first.** Turn-by-turn exact-replay work on single scenarios stops until the opening,
  title and setup screens work completely with keyboard and mouse.
- **One fix, both editions.** Before adding more Deluxe code, plan how Classic and Deluxe share the
  functions that are identical in the originals (`research/classic-deluxe-matches.tsv`), and move
  to it step by step without changing behaviour.
- **The original stays the answer key,** but no more per-function test programs or one-off Python
  verifier and tracing scripts in the repository. One comparison per playable change, then a short
  checklist for the owner to try.
- **400-line limit.** Split source files over 400 lines as they are touched, without changing behaviour.
- **Standalone.** Not part of Phangrade, its launcher or its pipeline.
- **Publishing.** Commit locally; ask before the first push. The repository is public with no licence
  and the owner has not yet said whether it stays so.
- **Original files** come from the owner's own installation and are never committed.
