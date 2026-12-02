# Warlords II Deluxe DOS

The C99 library reconstructs 47 routines across Deluxe 2.2, 2.2.3, 2.2.4, the 2.2.4 fast-PC build, the 2.2.5 limited-play demo and 2.2.6. The [name map](name-map.tsv) records 282 edition-specific entries with the original file offset, length, SHA-256, segmented address, naming evidence and verification method. Segmented addresses use Ghidra load segment 1000h.

## Movement and gameplay

The library implements all 29 indexed entries of the movement overlay. All six original release images use the same relative entry offsets. The DOS direction routine is reached from `setShortDist`, and the movement-step routine is reached from route lookup, costing, port-city detection and camera tracking. The entry points and control flow match the donated Warlords III movement module. Shared names are marked as source equivalents. Deluxe retains its own cost and map rules. [Movement implementation](movement.c) Â· [Types and interfaces](movement.h) Â· [Pinned Warlords III source](https://github.com/GeneralAtrox/warlords-3-darklords-rising-source/blob/3752fc74c82e56526333277f5e3837ada87b5bf2/src/versions/0.10b/War3/newmv.cpp)

| Group | Behavior verified against DOS |
| --- | --- |
| `lordsDirection`, `lordsCurmv0`, `lordsDistance` | Eight compass directions, same-tile value 255, simultaneous coordinate writes, fixed map bounds and 16-bit return wrap after the floating-point distance calculation. |
| `inPortCity`, `setShortDist` | City-corner correction and a directional walk around the city to detect a sea exit. The single-step fast path distinguishes land, sea, flying, mountains and impassable destinations. |
| `terrainInfo`, `terrainCost`, `generateCosting` | Packed terrain flags, group-specific cost, route truncation at borders/terminators, optional cost output and movement budget. Deluxe carries an embark/disembark flag forward, charging 128 for subsequent steps. |
| `clearStorePaths`, `clearStore`, `checkStore`, `checkThisStore`, `onStorePath`, `setStorePath` | Twenty route slots, 214 bytes each. The game distinguishes scratch slot zero from long-distance slots 1â€“19. The verifier compares every cache byte, guard bytes, route suffixes, ties and cache-hit results. |
| `setMoveData`, `setupRandomMoveCost` | Bind the selected army position and ordered destination to the caller's path pointer. Load `TERRINFO.DAT` from the terrain directory, skip 32 lines and conditionally adjust four costs from the next four entries. The tests check path-buffer identity, all file calls, the generated filename and the entire cost table. |
| `setTerrain`, `setLegal`, `resetLegal`, `resetCity` | Build the packed movement terrain from row-major map data, apply visibility and destination exceptions, temporarily permit enemy/neutral cities and restore their costs. The terrain-class switch uses ten original CS-relative table entries included in the recorded body hash. |
| `doScan`, `trySweep1` through `trySweep4` | Expand weighted paths in four traversal orders. A reverse axis starts one below its high bound. The signed phase counter selects the fourth sweep after rollover. Tests check every terrain, route-cache and weight byte, clipped bounds, port costs, flags and counter values. |
| `generatePath` | Trace from the destination toward the source in eight-direction preference order, then reverse up to 198 steps. A partial route rewrites the source coordinate. Deluxe random-map diagonals require the sea flag and a tile class other than 1. |
| `andTrackIt` | The display centres before the direction is read. The Original instructions and C agree on every position, including the last tile and a failed step. |
| `testMovement`, `scanThisArmyLoc` | The pathfinder validates the destination, clears 200 direction bytes, checks the cache, handles adjacent moves, and attempts up to two searches. Success writes the route when appropriate. The AI caller sets its radius, assigns both endpoints to the army tile and sets bonus bit 0x10. Tests compare all visible movement-frame bytes, path outputs and scan events. |
| `setMoveMemory`, `lockMapSystem`, `unlockMapSystem` | Allocation and cache initialisation on first use, existing-frame return, and the empty unlock routine. The host provides the movement frame in place of the original EMS allocation. |

The pathfinder uses the reconstructed terrain legality, wavefront, route trace and city cleanup by default. Integrated tests start with raw two-byte map tiles, flags, class costs and city records, call `setTerrain` and `testMovement`, then compare the original and native frames, paths, flags and return values. The host supplies the current player state, terrain-cost refresh and EMS-backed movement frame. The tests model the refresh service on both sides and run the original player-control predicate. Separate dispatcher tests can override internal calls to force both passes and observe call order. [Terrain and legality implementation](legality.c) · [Search implementation](search.c) A full game executable remains outstanding. Tile and path buffers follow the original addressable input domains. The native step rejects keys above 8. Normal camera paths have a 255 terminator.

## Selected armies on the main map

Six further routines connect route directions to the map, the 22-byte army records, and remaining movement at sea. Preview generation preserves the direction order, the last coordinate and the next preview index. Moving a group updates each selected army, clears the two occupancy bits at the old tile when empty, and advances the route. The arrival handler sets the destination owner and occupancy. Entering or leaving water can change army flag `0x1000` and consume the remaining movement points. The last-point query checks the selected square for eligible ruins and neighbouring squares for roads, cities and enemy armies.

The tests compare the complete records, map flags, route, selected army pointers and display callback order. Display and AI notification services are supplied by the host. The original cross-version source parallel for `getRuinAt` checks the same forward list and first matching position. The other five names describe verified Deluxe behavior. The DOS tile-cleanup loop scans all records backwards to retain the lowest matching index. The C version searches forwards and returns at the first match; both preserve the occupied tile and return exactly the same army pointer. [Army implementation](army.c) · [Original-instruction verifier](verify_armies.py) · [Warlords III ruin lookup](https://github.com/GeneralAtrox/warlords-3-darklords-rising-source/blob/3752fc74c82e56526333277f5e3837ada87b5bf2/src/versions/0.10b/War3/ds.cpp#L400) · [Warlords III movement reference](https://github.com/GeneralAtrox/warlords-3-darklords-rising-source/blob/3752fc74c82e56526333277f5e3837ada87b5bf2/src/versions/0.10b/War3/move.cpp)

## Installed scenario comparison

The scenario verifier read all 61 maps in the local GOG Deluxe installation. It loads the first 17,472 two-byte cells of each MAP, the RD flags, and the SCN terrain classes and 65-byte city records. For each release, three searches per scenario use the original executable’s initial movement costs and a fixed port penalty of 12. They test an ordinary ground group, a flying group and the random-map ground rules. The source and DOS matched every terrain byte, weight, route, endpoint, cache entry and return value on all 1,098 searches. Each release returned a route in 108 of 183 cases. The SHA-256 of the 183 local input files in the verifier’s sorted scenario order, using MAP, RD and SCN within each, is `bcea04a55eaf4a1e80fb72354839f12c69d42b5fb611e1533519d2b368d931ff`. [Scenario verifier](verify_scenarios.py)

## SAGE file and palette services

The original debug records in W2GEO.EXE give seven recovered names, including `xFileCRC32`, `xHandleCRC32`, `xDataCRC32`, `xFadeToColor`, `xFadeToBlack`, `xFadePortionToBlack` and `xFadePortionToColor`. Each maps to a unique complete body in the companion and game executable. Two additional helper names describe verified behavior. `xorChecksumWords` XORs complete little-endian words and discards trailing bytes in each read. `clearPaletteAttributes` clears the full 256-byte table after a fade, even when only part of the palette changes. [SAGE and geometry code](deluxe.c)

### Proven optimization

A zero tint makes each output component exactly zero for every possible input intensity. The source clears the output span in one operation and preserves the palette read and submission, their order, parameters, and the subsequent attribute reset. Both zero-length and nonempty spans were compared with the original code. The DOS pathfinder also stores the local debug key as âˆ’1 immediately before comparing it with 13. The resulting unreachable camera call is omitted from the dispatcher. The camera routine itself is available and tested. Each of the four sweeps intersects the active rectangle with the scan limit once before traversal. Original out-of-range cells only continued the loop. Reverse directions still exclude the original high endpoint before clipping. Full-frame comparisons include each edge, corner and interior case.

## Repeating the checks

The native and 16-bit DOS CTest builds use synthetic fixtures. To run the comparisons that execute original instructions, supply the local Warlords 2 research directory with its six executables, original symbol donor, unpacked analysis images and function indexes. Python requires Unicorn 2.1.4. From the repository root with a native Release build:

```powershell
$module = 'src/modern/warlords2-deluxe'
$probe = 'build/native/src/modern/warlords2-deluxe/Release/warlords2_deluxe_probe.dll'
$research = 'C:/Projects/Warlords 3 Darklords Rising Source/ResearchFiles/Warlords 2'
python "$module/verify_originals.py" $probe --research $research
python "$module/verify_gameplay.py" $probe --research $research
python "$module/verify_search.py" $probe --research $research
python "$module/verify_legality.py" $probe --research $research
python "$module/verify_setup.py" $probe --research $research
python "$module/verify_armies.py" $probe --research $research
python "$module/verify_scenarios.py" $probe --research $research --install 'C:/Games/GOG Galaxy/Games/Warlords 2'
```

Each verifier checks the original/flattened image identities and each mapped routine's bytes. Unicorn executes the original movement and SAGE instructions including the Borland math helpers. File, display and EMS services receive controlled inputs with observed parameters. The 1,365 baseline, 3,655 gameplay, 264 search, 128 terrain/legality 70 setup and 295 army comparisons give 5,777 synthetic cases per edition and 34,662 across the six editions. [Baseline verifier](verify_originals.py) Â· [Gameplay verifier](verify_gameplay.py) Â· [Asset-free gameplay checks](test_movement.c)
