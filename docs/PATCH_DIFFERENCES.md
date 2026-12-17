# Warlords II: Differences Between Patches and Editions

This document records the binary-verified differences across all nine DOS releases indexed in [research/editions.tsv](../research/editions.tsv): **Warlords II Classic** (`1.02`, `1.02a`, `1.11`) and **Warlords II Deluxe** (`2.2`, `2.2.3`, `2.2.4`, `2.2.4-fast-pc`, `2.2.5-demo`, `2.2.6`), together with the official SSG patch notes and Capstone masked-matcher results ([tools/match_classic_editions.py](../tools/match_classic_editions.py)).

---

## 1. Cross-Edition Binary Similarity Summary

Measured by Capstone masked instruction matching (zero contradictions against all existing anchors):

| Family | Anchor | Target Edition | Indexed (Target) | Local Body Matches | Strict Recursive Matches |
|---|---|---|---:|---:|---:|
| Classic | `1.02` (1,593) | `1.02a` | 1,600 | 1,374 | 751 |
| Classic | `1.02` (1,593) | `1.11` | 1,641 | 1,221 | 724 |
| Deluxe | `2.2.4` (2,498) | `2.2` | 2,434 | 2,334 | 1,280 |
| Deluxe | `2.2.4` (2,498) | `2.2.3` | 2,442 | 2,411 | 1,465 |
| Deluxe | `2.2.4` (2,498) | `2.2.4-fast-pc` | 2,440 | 2,426 | 1,573 |
| Deluxe | `2.2.4` (2,498) | `2.2.5-demo` | 2,433 | 2,300 | 1,388 |
| Deluxe | `2.2.4` (2,498) | `2.2.6` | 2,444 | 2,333 | 1,399 |

---

## 2. Warlords II Classic Patches (`1.02` → `1.02a` → `1.11`)

### `1.02` → `1.02a`
- Minor maintenance release (`1,593` → `1,600` indexed functions; `1,374` identical instruction bodies, `751` strict recursive matches).
- Gameplay rules, tutorial turn order (human regains control on round 3 with seeds 22/23), and option word count (`10` option words) match `1.02`.

### `1.02` / `1.02a` → `1.11`
Classic `1.11` (`1,641` indexed functions) introduces **16 binary-confirmed gameplay, AI, economy, and option changes** (plus compiler/layout shifts):

| # | `1.02` Entry | `1.11` Entry | Area | Behavior Change in `1.11` | Disassembly Evidence |
|---:|---|---|---|---|---|
| 1 | `1555:0373` | `1592:0370` | Path scan | Initialize remaining passes to **3** instead of **1** | `mov word ptr [bp-0x16], 1` → `3` |
| 2 | `4976:0d7a` | `4ad2:0d97` | Temple quest | Increase quest selection range from **10** to **11** | `mov word ptr [bp-0x12], 0xa` → `0xb` |
| 3 | `4976:1c02` | `4ad2:1e42` | Quest reward | **32-bit** intermediate & **30,000** (`0x7530`) treasury ceiling | `cmp dword ptr [bp-4], 0x7530` |
| 4 | `563e:1864` | `57cb:1884` | Computer raze | Check razing option (`es:[0x114]`) & raise value threshold **400 → 900** | `cmp word ptr [bp-4], 0x190` → `0x384` |
| 5 | `563e:199c` | `57cb:19ea` | Computer sack | `may_loot` checks personality, region, dice & value `>= 900` (`0x384`) | `cmp byte ptr es:[bx+0x15ac], 0xf`; `lcall 7217:02bf` |
| 6 | `563e:1a2a` | `57cb:1af5` | Computer pillage | `may_loot` checks personality, region, dice & value `>= 300` (`0x12c`) | `cmp byte ptr es:[bx+0x15ac], 0xf`; `lcall 7217:02bf` |
| 7 | `5ad0:0b4d` | `5c85:0ad9` | Stranded armies | Allow **>= 2** extra movement points instead of **== 2** | `je 0xbbe` → `jge 0xb4a` |
| 8 | `5e97:0080` | `6073:0080` | Current-side award | **32-bit** intermediate & **30,000** treasury ceiling | `cmp dword ptr [bp-0x1a], 0x7530` |
| 9 | `6087:1637` | `628c:18c7` | Computer site search | Increase conditional search distance bonus **3 → 10** | `add ax, 3` → `add ax, 0xa` |
| 10 | `623c:1a4d` | `6470:1a4f` | Computer production | Tighten army strength tests at strategy sizes 9 and 5 (**11 → 8**) | `cmp word ptr es:[bx+2], 0xb` → `8` |
| 11 | `63fa:035e` | `662e:036e` | City sack | **32-bit** intermediate & **30,000** treasury ceiling | `cmp dword ptr [bp-4], 0x7530` |
| 12 | `63fa:046b` | `662e:04b8` | City pillage | **32-bit** intermediate & **30,000** treasury ceiling | `cmp dword ptr [bp-4], 0x7530` |
| 13 | `6536:0b1a` | `6773:0b81` | Sage gem | **32-bit** intermediate & **30,000** treasury ceiling | `cmp dword ptr [bp-4], 0x7530` |
| 14 | `67cc:0a6b` | `6a39:0a6b` | Battle outcome | **32-bit** intermediate & **30,000** treasury ceiling | `cmp dword ptr [bp-6], 0x7530` |
| 15 | `7bab:223b` | `7ee0:237b` | Game options | Read **11** option words instead of **10** (adds razing option) | `cmp si, 0xa` → `cmp si, 0xb` |
| 16 | `8cc6:0827` | `9085:085d` | Turn income | **32-bit** intermediate & **30,000** treasury ceiling | `cmp dword ptr [bp-4], 0x7530` |

*Additional Classic sound patch (`WL2AWE32`):* SSG shipped an optional AWE32 MIDI driver (`FIX.BAT` / `UNFIX.BAT`) that overwrote the Sound Canvas driver slot because `WARLORD2.EXE` had no dedicated AWE32 entry.

---

## 3. Classic (`WARLORD2.EXE`) vs. Deluxe (`W2.EXE`)

Classic (`1.02`, 1,593 functions) and Deluxe (`2.2.4`, 2,498 functions) share game-rule lineage, **not** binary code (only 78 DOS/CRT/MIDPAK/DIGPAK plumbing stubs are byte-identical in `research/classic-deluxe-matches.tsv`). Major architectural differences:

- **Graphics & UI Engine:** Classic uses custom 4-plane 16-color VGA/EGA planar blitting (`1e68`, `216d`, `24d0`); Deluxe moves to **256-color SVGA via Fastgraph V3.03B** (`_fg_*` drivers across 61 segments `2b56..3110`) and the **SAGE 3/4** UI/dialog/resource toolkit (`RESOURCE.FGI`, `.TEX`, `SAGE3.ERR`) that later evolved into Warlords III's `Sage4.1`.
- **Memory & Overlays:** Both use Borland VROOMM (`FBOV`) overlays, with Deluxe adding an EMS 4.0 16 KB page-frame allocator (`F000:0000`, `_xAllocBlock`/`_xFreeBlock`).
- **Gameplay & Content:** Deluxe adds full **Diplomacy** (peace/war/alliances, gifts, bribes), **Custom Army/City/Shield/Terrain Sets** (`ARMY/`, `CITY/`, `SHIELD/`, `TERRAIN/`), **PBEM / Network play** (`CONN.EXE`, `email/`, `netsaves/`), **PKZIP-compressed saves**, **FLIC (`VICTORY.FLI`) movies**, digitized speech effects, and the standalone Scenario Builder (`WARSCEN.EXE`) + Classic scenario converter (`CONVERT.EXE`).

---

## 4. Warlords II Deluxe Patches (`2.2` → `2.2.6`)

Compiled from SSG's official `READ.ME` version history, `.RTPatch` logs, and binary comparisons against `2.2.4`:

| Version | Official SSG Changes & Binary Findings |
|---|---|
| **`2.2` (`2.2.0`)** | Initial Deluxe retail release (`2,434` indexed functions; `2,334` local body matches with `2.2.4`). Fixed strategic map overwriting combat screen in hidden-map games and Victory display failing to appear. |
| **`2.2.2`** | Added `CONVERT.EXE` (Classic → Deluxe scenario converter) and `-4` / `-8` command-line memory options. Fixed major memory leak where digitized speech effects allocated memory without freeing it (leading to out-of-memory crashes). |
| **`2.2.3`** | `2,442` indexed functions (`2,411` local body matches / `1,465` strict with `2.2.4`). Fixed `-v` (VESA) option not being passed to the startup sequence or `CONNECT` program. |
| **`2.2.4` (GOG anchor)** | `2,498` indexed functions. `.RTPatch` update (15 file patches: 8 modified including `W2.EXE`, `W2.FGI`, `CONN.EXE`, `WAR2.BAT`, `WAR2NS.BAT`; 7 added including `CONVERT.EXE` + `CONVERT*.PCX`/`CONVERT.FGI`). Fixed remaining `CONNECT` networking bug. |
| **`2.2.4-fast-pc`** | **2-byte community/fast-CPU patch** (`f7 f1` `div cx` → `90 90` `nop; nop`) in Borland/Fastgraph timing calibration (`W2.EXE` file offset `0x21926`, and matching 2-byte patches in `CONVERT.EXE`, `INSTALL.EXE`, `W2DS.EXE`, `W2GEO.EXE`, `W2TERR.EXE`, `WARSCEN.EXE`) to prevent `Runtime error 200` divide-by-zero on fast CPUs. Every other instruction in `W2.EXE` matches `2.2.4` (`2,426` local matches). |
| **`2.2.5-demo`** | `2,433` indexed functions (`2,300` local body matches with `2.2.4`). Official `2.2.5` changes: added `-nv` (disable VESA) and `-ncd` (ignore CD) switches, removed `/Y` from `INSPROB.BAT`, fixed army upkeep display at turn start, and fixed `CONVERT.EXE` ground items & movement-path graphics. |
| **`2.2.6` (Retail)** | `2,444` indexed functions (`2,333` local body matches / `1,399` strict with `2.2.4`). Shifts `DGROUP` by `+0x90` relative to `2.2.4` (`abs:4ba8` → `abs:4a4b`, `abs:3dc1` → `abs:3c64`, `abs:397d` → `abs:3820`), handled automatically via `segref:`/`ref:` in [research/check-specs-deluxe.tsv](../research/check-specs-deluxe.tsv). |

---

## 5. Verification Coverage Across All Nine Editions (`2026-12-17`)

- **Classic `1.11` rule proofs:** All **16/16** `1.11` behavioral differences listed in Section 2 match DOS `1.11` at 200 randomized cases each in [research/check-specs.tsv](../research/check-specs.tsv).
- **Compiled coverage ([research/coverage.tsv](../research/coverage.tsv)):** **8,712** compiled entries across **19,517** indexed function entries (`81,794` original call records) — `1,073` in Classic `1.02`, `522` in `1.02a`, `515` in `1.11`, `1,793` in Deluxe `2.2.4`, and `878–1,052` strict recursive propagated entries in each of the five sibling Deluxe releases (`2.2`, `2.2.3`, `2.2.4-fast-pc`, `2.2.5-demo`, `2.2.6`).
