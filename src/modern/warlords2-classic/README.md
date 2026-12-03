# Warlords II Classic movement

The C library reconstructs the resident pathfinder, AI area scan, terrain costing and route cache used in DOS Classic 1.02, 1.02a and 1.11. Given Classic scenario tiles, overlays, cost tables and city records, it constructs the movement map, finds an army's route and calculates how much of it the army can travel. [Movement API](movement.h) · [Search rules](search.h) · [Path-cache API](path_cache.h) · [Function name map](name-map.tsv)

| Operation | Reconstructed behavior |
| --- | --- |
| `w2c_clearStore`, `w2c_clearStorePaths` | Clear one 214-byte entry or all 20 entries when movement memory is available. |
| `w2c_lordsCurmv0`, `w2c_onStorePath` | Walk the original nine-entry direction tables. Values 0–7 step clockwise from north, 8 leaves the point in place, and 255 ends a stored route. A stored terminator is tested before checking the tile, which matters at the destination. |
| `w2c_checkThisStore`, `w2c_checkStore` | Match destination, status and bonus, copy the remaining path bytes and refresh the entry count to two. A full lookup tries slots 1–19 in order. A single-slot lookup tries slot zero. |
| `w2c_setStorePath` | Write slot zero, take the first unused slot, or replace the first shortest route when the proposed distance is strictly greater. Occupied entries preceding an empty slot are still measured. |

The caller owns the cache and move buffers. The original used DOS memory handles and far pointers. The API takes the move’s 200 path bytes inline and preserves the DOS cache record layout. Caller-provided coordinates and slot numbers should describe a valid Classic game state. The movement-step API rejects direction indices outside 0–8. The original indexed adjacent memory for invalid inputs. Its upper-edge checks use equality with 112 and 156. The native code retains those exact comparisons.

Classic calls the map-distance service indirectly. Its initializer registers `lordsDistance`, the default implementation for both the movement dispatcher and cache. When measuring an occupied slot, the cache passes the stored destination first, followed by the stored origin. The movement library omits the `andTrackIt` debug display.

## Terrain pictures and colours

Classic stores four EGA bit planes in each packed picture. The decoder is shared with retail Warlords I down to the original instructions, apart from two relative calls to refill its input. With a local Classic installation the comparison loads every `.PCK`, compares all four planes, and draws the 192 tiles from both scenery sheets. It also compares the terrain layer for a nine-by-nine area in each of the six shipped scenarios. Classic's interactive board still uses text controls. [Picture and tile source](map_picture.c) · [Original executable comparisons](tests/map_picture_dos.py)

One difference between releases is visible when a tile overlaps itself. Classic 1.02 copies the first four bytes of each row in one operation. Classic 1.02a and 1.11 copy two words in sequence, so the second read can see data just overwritten by the first. The original tile copier and its EGA output ports are exercised for all three releases. The palette comparison checks the three original palette selections and every valid component percentage against the colours sent to the BIOS.

To rerun the comparison, supply the native comparison library, the directory containing the archived Classic research executables and analyses, and a local Classic installation. An optional fourth argument runs the 16-bit build's picture decoder and compares every plane digest as well.

```powershell
python src/modern/warlords2-classic/tests/map_picture_dos.py `
  build/classic-native/src/modern/warlords2-classic/Release/warlords2_classic_compare.dll `
  "C:/Projects/Warlords 3 Darklords Rising Source/ResearchFiles/Warlords 2" "C:/Games/Warlords II Classic" `
  --dos-probe build/dos16/src/modern/warlords2-classic/warlords2_classic_picture_test.exe
```

## Building and redrawing the Classic map

The Classic display library now reconstructs the game's nine-by-nine board from terrain, visibility, army and item records, the selected stack and its projected route. The main redraw routine scrolls the saved picture, decides which squares changed, issues the original ordered drawing requests, and remembers the result for the next redraw. The Warlords III source identifies the equivalent terrain, army, item and movement-path stages. The Classic function names are descriptive. The Classic player executable still uses text controls. [Classic display source](map_display.c) · [Classic function evidence](name-map.tsv) · [Warlords III display source](https://github.com/GeneralAtrox/warlords-3-darklords-rising-source/blob/3752fc74c82e56526333277f5e3837ada87b5bf2/src/versions/0.10b/War3/mapdisp.cpp)

For each of the three original DOS executables, the comparison checks 108 views across six shipped scenarios, 48 combinations of drawing layers, 98 cache and scrolling cases, and every occupied location in a WC97 tournament save. The 62 saved-game views include selected and unselected stacks, projected routes and repeated redraws. It compares both 678-byte board records and the order, picture identifiers, source rectangles and destination positions submitted to graphics services. Those services are captured at their call boundaries. The separate picture test executes the original terrain blitter and compares pixels. [Original board comparison](tests/map_display_dos.py) · [Windows and DOS board test](tests/map_display_test.c) · [Terrain pixel comparison](tests/map_picture_dos.py)

```powershell
$research = "C:/Projects/Warlords 3 Darklords Rising Source/ResearchFiles/Warlords 2"
python src/modern/warlords2-classic/tests/map_display_dos.py `
  build/classic-native/src/modern/warlords2-classic/Release/warlords2_classic_compare.dll `
  $research "C:/Games/Warlords II Classic" --save "$research/references/tournament/A14T20S4.SAV"
```

## Evidence

The seven original cache and step function names are inferred from matching Warlords III source. The name map records the segmented Ghidra address at load segment 0x1000, original file offset, SHA-256 of the function body, Warlords III source location and behavior checked for each edition. The lookup label is from the published 1.02 export or the local 1.02a/1.11 function index. Some local labels already carry the donated source spelling. [Movement cache source](https://github.com/GeneralAtrox/warlords-3-darklords-rising-source/blob/3752fc74c82e56526333277f5e3837ada87b5bf2/src/versions/0.10b/War3/newmv.cpp) · [Movement structures](https://github.com/GeneralAtrox/warlords-3-darklords-rising-source/blob/3752fc74c82e56526333277f5e3837ada87b5bf2/src/versions/0.10b/War3/newmv.h) · [Movement step source](https://github.com/GeneralAtrox/warlords-3-darklords-rising-source/blob/3752fc74c82e56526333277f5e3837ada87b5bf2/src/versions/0.10b/War3/Aiutil.cpp)

The ordinary CTest uses synthetic paths. For the separate executable comparison, build the native shared target and run the following from the repository root. The example uses a Windows x64 Release build, Python with Unicorn 2.x, and the local research collection.

```powershell
cmake -S . -B build/classic-native
cmake --build build/classic-native --config Release --target warlords2_classic_compare
python src/modern/warlords2-classic/tests/compare_dos.py `
  build/classic-native/src/modern/warlords2-classic/Release/warlords2_classic_compare.dll `
  "C:/Projects/Warlords 3 Darklords Rising Source/ResearchFiles/Warlords 2/references/local-builds"
```

The comparison checks the input digest, executes each original entry in a 16-bit CPU emulator, and calls the compiled library on the same inputs. It supplies the DOS memory lock/unlock services and a deterministic callback through the original map-distance dispatch vector. All cache decisions and step arithmetic execute from the selected game binary. Each edition passed 262 cases covering the entire cache and path buffers, guard bytes, return values and callback arguments. [Executable comparison](tests/compare_dos.py) · [Asset-free CTest](tests/path_cache_test.c)

## Gameplay callers

`scanThisArmyLoc` builds a movement request with a common origin and destination, stores the AI scan radius and requests an area search. Its callee `testMovement` checks destination bounds, initializes movement memory, tries both cache modes, and handles adjacent tiles without a wavefront search. The slow path seeds the **destination** weight with −1, calls up to two wavefront passes, traces a successful route and caches it at the distance threshold of 15. DOS 1.11 passes distance to grid preparation. The native context exposes it to the preparation callback for every release. Classic's post-trace debug display reads an uninitialized stack word. The context models it explicitly as `debug_key`; zero selects ordinary gameplay.

`generateCosting` follows up to 100 movement steps and returns the number affordable within a movement-point budget. Its terrain-cost callee carries a port-stop flag between steps. After a stop, later steps cost 128. Each optional output byte holds the cumulative cost capped at 255. The no-output path stops at the first unaffordable step. Every step costs 0–128 and the 100-step limit caps the total at 12,800, inside signed 16-bit range. Further steps cannot become affordable. The loop reads only the caller's path and terrain and updates local variables; when a caller requests costs it still fills and verifies the entire output.

The gameplay comparison executes all seven new functions inside each archived executable, including real cache and adjacent-step calls inside the dispatcher. It compares returned values, all path and cache bytes, all map weights, and the ordered grid/scan/trace callbacks. The terrain tests include every terrain byte across movement modes, bonuses and both port-stop states. For a native Release build:

```powershell
python src/modern/warlords2-classic/tests/gameplay_dos.py `
  build/classic-native/src/modern/warlords2-classic/Release/warlords2_classic_compare.dll `
  "C:/Projects/Warlords 3 Darklords Rising Source/ResearchFiles/Warlords 2"
```

The first seven gameplay callers passed 8,329 cases per edition. Grid creation, wavefront scanning, tracing and display can be supplied independently through the movement context. [Original-instruction checks](tests/gameplay_dos.py) · [Portable movement test](tests/movement_test.c)

## Selected-army orders

`setSelectedArmyDestination` converts clicks on either map into tile coordinates and updates the destination of every selected army. Clicking the lead army's tile clears its orders. For another visible tile, `setMoveData` prepares a request from the lead army and group movement flags. A successful search projects each route step for display, counts the affordable steps using the single-army or group budget and signals a redraw. An unreachable destination remains in the army records and produces the original rejection sound event. Mouse position, view-dependent visibility, sound and drawing are supplied by the caller. The path and cost calculations run in the library. [Army-order API](army_orders.h) · [Related Warlords III movement code](https://github.com/GeneralAtrox/warlords-3-darklords-rising-source/blob/3752fc74c82e56526333277f5e3837ada87b5bf2/src/versions/0.10b/War3/move.cpp#L98)

Twenty-one comparisons per edition exercise the original resident click handler, including multi-army orders, both map scales, short and long routes, cancellations and invisible tiles. The harness compares all eight army records, all 200 path-preview points and the returned endpoint, cursor, movement budget, cache, grid weights and ordered UI calls. The original caller creates a local cost array whose contents never leave the function. The C caller asks for the same affordable-step count without that array, using the verified nonnegative-cost exit described above. [Army-order comparison](tests/army_orders_dos.py)

```powershell
python src/modern/warlords2-classic/tests/army_orders_dos.py `
  build/classic-native/src/modern/warlords2-classic/Release/warlords2_classic_compare.dll `
  "C:/Projects/Warlords 3 Darklords Rising Source/ResearchFiles/Warlords 2"
```

## Connected route search

### Executing an army move

`moveStack` takes the lead army's order through route search, movement and bookkeeping. It checks friendly stack capacity, hostile armies, enemy cities and the movement budget. The selected group advances square by square to its last legal stopping place. The code updates each member's position and remaining movement points, changes occupancy on the map and handles embarkation and disembarkation. On contact it records the encounter square and returns a result to the caller. Timing, fog reveal, AI observation, sound and drawing use host services. [Army execution API](army_movement.h) · [Implementation](army_movement.c)

The execution comparison runs the original DOS command, pathfinding, occupancy lookup, step placement and movement expenditure. Thirty-three cases per edition cover grouped and solo movement, a 100-step route, full friendly stacks, hostile contact, an impassable route, naval transitions, animation timing, player-level sound rules and partially spent movement points. It compares every army record and map tile, the encounter square, pointers to the armies found at the tile, the route preview, cache and return code. When an army ends a route with one point, 1.02 and 1.02a return the exhausted result. Classic 1.11 can leave it active beside a road, city or enemy army, or on an eligible site. The local site lookup executes the file's original Borland overlay code with its three segment relocations applied. [Original army execution checks](tests/army_movement_dos.py)

```powershell
python src/modern/warlords2-classic/tests/army_movement_dos.py `
  build/classic-native/src/modern/warlords2-classic/Release/warlords2_classic_compare.dll `
  "C:/Projects/Warlords 3 Darklords Rising Source/ResearchFiles/Warlords 2"
```

### Searching the movement grid

With a search context, the dispatcher runs `setLegal`, `doScan` and `generatePath` directly. Grid preparation marks all 17,472 tiles from movement attributes, unit type and map visibility. The scan works backwards from the destination. It first searches within six tiles of the rectangle containing both endpoints. A second pass can expand that margin to 50. Once the search reaches the origin, Classic 1.11 allows up to two extra sweeps. The early editions finish the current sweep. AI area scans stop at a caller-supplied radius.

The original Classic 1.02 and 1.02a tracer derives its first preferred direction from two registers left by its callers. The search leaves the last neighbor's adjusted terrain cost in CX and the dispatcher holds its success value, one, in DI. After the first iteration, the tracer uses the last candidate examined in the previous iteration. Classic 1.11 instead uses the army's current tile. On an open plain from (5,5) to (12,7), the early games take four southeast, one east and two northeast steps. Classic 1.11 takes two southeast and five east. Both paths cost seven points. [Classic route implementation](search.c) · [Warlords III tracer](https://github.com/GeneralAtrox/warlords-3-darklords-rising-source/blob/3752fc74c82e56526333277f5e3837ada87b5bf2/src/versions/0.10b/War3/newmv.cpp#L929)

When the destination is a city, `resetLegal` opens its four tiles for route planning and restores their movement flags afterwards. `inPortCity` aligns a city tile with its northwest corner and checks up to twelve steps around the perimeter. The early games keep the index of one destination city. Classic 1.11 makes a separate `resetCity` call and also opens neutral cities for a computer-controlled land group. Warlords III supplies the function names and a related 12-step perimeter walk. The Classic binaries establish which water classes qualify, which cities open and how ownership affects restoration. [Warlords III city routines](https://github.com/GeneralAtrox/warlords-3-darklords-rising-source/blob/3752fc74c82e56526333277f5e3837ada87b5bf2/src/versions/0.10b/War3/newmv.cpp#L768)

The whole-route comparison starts at the DOS dispatcher's original entry, executes the original preparation, city marking, scan, trace and cache functions, and compares every tile weight, terrain byte, path byte, cache entry and returned endpoint with native C. The fixtures use supplied terrain, visibility, tile classes and city records, a controlled map-distance callback, DOS memory services, a time read and a current-player query. Each edition passed 20 scenarios exercising 23 wavefront calls and 17 traces. These cover detours requiring a second pass, an impassable wall, water, hidden and random maps, two opposite corners, an AI area search, and owned, enemy, neutral and coastal cities. [Whole-route comparison](tests/search_dos.py)

```powershell
python src/modern/warlords2-classic/tests/search_dos.py `
  build/classic-native/src/modern/warlords2-classic/Release/warlords2_classic_compare.dll `
  "C:/Projects/Warlords 3 Darklords Rising Source/ResearchFiles/Warlords 2"
```

## Original Classic scenario maps

`setTerrain` converts the row-major, 16-bit `.MAP` tiles and 8-bit `.RD` flags into a column-major movement grid. The original executables read tile classes at `.SCN` offset `0x710`, the city count at `0x157b` and the 65-byte city records at `0x157d`. A changed player or a forced refresh rebuilds every tile. For an unchanged player, an unforced call preserves the existing grid. Player 14 selects the random-map movement-cost table. The turn loop invokes this routine immediately after refreshing map ownership, at `8065:2194` in 1.02, `805e:2194` in 1.02a and `840c:21af` in 1.11. [Warlords III terrain builder](https://github.com/GeneralAtrox/warlords-3-darklords-rising-source/blob/3752fc74c82e56526333277f5e3837ada87b5bf2/src/versions/0.10b/War3/newmv.cpp#L821)

The scenario comparison opens seven local Classic maps and runs each original executable and the compiled library with identical terrain and city data. Both sides calculate their own distances. For each edition it checks all 17,472 terrain bytes after each of 252 grid operations, then compares all weights, route bytes, endpoints and cache records for 63 sea, land and flying group searches. The early editions returned a route in 45 cases and 1.11 returned one in 42. The three changes affect player-14 land searches into the first city on TUTORIA, ERYTHEA and SORCERY. Native C reproduced every outcome. The SHA-256 of the 21 local scenario files in the test's declared order was `230f06059b0acde3f904dcaa2965eba3212b9e66813f39abf8b392d274894e77`. [Scenario comparison and input order](tests/scenario_dos.py)

The distance comparison follows the target written by the DOS initializer. It executes the game's hardware-coprocessor interrupt handler, square-root routine and float-to-integer conversion. The recovered C function agreed for all 17,472 separations on a 112 × 156 map and three extra signed-coordinate cases in each release. It reproduces the DOS 16-bit coordinate subtraction and truncates Euclidean distance. [Original distance comparison](tests/distance_dos.py) · [Warlords III distance routine](https://github.com/GeneralAtrox/warlords-3-darklords-rising-source/blob/3752fc74c82e56526333277f5e3837ada87b5bf2/src/versions/0.10b/War3/newmv.cpp#L1308)

```powershell
python src/modern/warlords2-classic/tests/scenario_dos.py `
  build/classic-native/src/modern/warlords2-classic/Release/warlords2_classic_compare.dll `
  "C:/Projects/Warlords 3 Darklords Rising Source/ResearchFiles/Warlords 2" `
  "C:/Games/Warlords II Classic"
python src/modern/warlords2-classic/tests/distance_dos.py `
  build/classic-native/src/modern/warlords2-classic/Release/warlords2_classic_compare.dll `
  "C:/Projects/Warlords 3 Darklords Rising Source/ResearchFiles/Warlords 2"
```

## Advancing a game turn

The Classic turn loop advances from a computer side to a human side, rebuilding tile ownership and movement costs before each side acts. It skips inactive sides, increments the round on wrap, and restores the play order. In a random-order game it swaps two sides twenty times, using the game's forty die results. The diplomacy check compares each other side's current and proposed relations and records pending changes. The host still supplies the all-cities-seen check, elimination, AI decisions, input, drawing, sound and history. [Turn code](turn.c) · [Turn services](turn.h)

`warlords2_classic_turn_test` runs on Windows and 16-bit DOS without assets. It advances from computer side 2 to human side 5, updates the sites each player knows about, disembarks an army inside a city, and selects a replacement home city for side 5. One input order then moves an army from (10,10) to (14,10), updates the square's owner and reduces the army's movement points from eight to four. [Executable turn fixture](tests/turn_test.c)

The DOS comparison loads the turn routines using the executable's FBOV relocation and entry tables. Each release matched for seventeen turn cases, including immediate exit, human and computer dispatch, fixed and shuffled round transitions, and a lost or destroyed capitol, and a new unit recruited during human and computer turns. The comparison checks side, round, order, diplomacy, every tile, the movement grid, army records, player home coordinates, city counts and the sequence of external system calls. [DOS turn comparison](tests/turn_dos.py)

```powershell
ctest --test-dir build/classic-native -C Release -R warlords2_classic_turn --output-on-failure
python src/modern/warlords2-classic/tests/turn_dos.py `
  build/classic-native/src/modern/warlords2-classic/Release/warlords2_classic_compare.dll `
  "C:/Projects/Warlords 3 Darklords Rising Source/ResearchFiles/Warlords 2"
```

### Site and city upkeep

The turn loop sets each site's tile ID before it rebuilds movement terrain. The DOS site record supplies its type, whether it was chosen as a rich site, and the bitmask of players who have discovered it. With hidden sites enabled the game draws each change as it goes. Army upkeep clears the embarkation flag for the current side's armies on any of the four squares of a city. [Upkeep source](side_upkeep.c)

`repositionCapitol` restores the player's original capitol coordinates when available. If another player holds the capitol or its terrain no longer represents a city, Classic looks up the nearest owned city from the player's previous home. One active side bypasses the city count and returns directly to its capitol coordinates. The DOS instructions establish these rules. Warlords III supplies names for the capitol and city lookups. Its nearest-city search uses a different distance calculation. In Classic 1.11 the local research index splits `repositionCapitol` at `6a39:11e1` and `6a39:12a3`. The original instructions fall through the first split and jump to the common epilogue at the second. The comparison loads the complete 371-byte span as one routine. [Warlords III city lookups](https://github.com/GeneralAtrox/warlords-3-darklords-rising-source/blob/3752fc74c82e56526333277f5e3837ada87b5bf2/src/versions/0.10b/War3/ds.cpp#L432) · [Warlords III capitol](https://github.com/GeneralAtrox/warlords-3-darklords-rising-source/blob/3752fc74c82e56526333277f5e3837ada87b5bf2/src/versions/0.10b/War3/ds.cpp#L1059) · [Edition evidence](name-map.tsv)

Each executable matched 156 city lookup cases covering the four-square footprint, overlapping cities, equal distances, ownership filters and hidden-map corner checks. A separate comparison loads the seven original Classic scenario maps and checks city counts, player home coordinates and every map word after site and city upkeep for all eight sides. The user supplies the scenario files locally. [City lookup fixtures](tests/turn_dos.py) · [Original scenario comparison](tests/side_upkeep_dos.py)

```powershell
python src/modern/warlords2-classic/tests/side_upkeep_dos.py `
  build/classic-native/src/modern/warlords2-classic/Release/warlords2_classic_compare.dll `
  "C:/Projects/Warlords 3 Darklords Rising Source/ResearchFiles/Warlords 2" `
  "C:/Games/Warlords II Classic"
```




## Neutral city production

At round rollover Classic advances the queues of enabled neutral cities on intact city terrain. When a queue finishes, its unit is allocated in the first free army slot, placed on the city tile and given zero movement points. A city with fewer than four defenders can choose another unit. Classic scores its four slots using time, strength, movement and army traits. After round five the outgoing player's treasury can prevent the new order. Warlords III supplies the name `doNeutralProduction` and a comparable countdown. The DOS instructions establish the Classic ranking, treasury and garrison rules. [Classic production code](production.c) � [Warlords III production](https://github.com/GeneralAtrox/warlords-3-darklords-rising-source/blob/3752fc74c82e56526333277f5e3837ada87b5bf2/src/versions/0.10b/War3/prod.cpp#L827)

Each of the three DOS executables matched 105 production rounds drawn from seven local scenario maps. The fixtures used each map's city slots and player treasuries with five starting states, including the shipped queues and controlled in-progress queues. The active cases produced 118 armies per release. After each round the comparison checked all 1,000 army records, every tile, each city record and all player treasuries. Another 23 cases covered the seven ranking modes, vectored armies, the round-five affordability threshold, the actual round caller and exhaustion of the army pool. The DOS garrison code writes zero to address `0000:0007` after a failed allocation. C preserves the resulting game-state changes and guards that null write. [Original executable comparison](tests/production_dos.py) � [Asset-free round test](tests/production_test.c)

The local 1.02a index splits the city-slot lookup and omits the final far-return instruction from its army producer. The comparison loads both complete bodies and records their full hashes. [Edition evidence](name-map.tsv)

```powershell
python src/modern/warlords2-classic/tests/production_dos.py `
  build/classic-native/src/modern/warlords2-classic/Release/warlords2_classic_compare.dll `
  "C:/Projects/Warlords 3 Darklords Rising Source/ResearchFiles/Warlords 2" `
  "C:/Games/Warlords II Classic"
```


## Player income and upkeep

At human turn start Classic counts cities and calculates income and troop upkeep before army preparation. It calculates the figures again when crediting gold. Computer players receive gold after hero preparation if they own a city. The original computer handler skips that phase for landless sides. The C turn loop calls the financial routines at those positions. Diplomacy, hero preparation, AI decisions and presentation still have host entry points. [Turn order](turn.c) � [Economy routines](economy.c)

Owned cities contribute their recorded revenue. Each income item carried by a hero adds its signed bonus once per owned city. Classic considers all 22 scenario item slots and preserves the inventory list and item names from the last hero inspected. Army expenses include player-owned units on the map. An embarked unit with recorded upkeep below five pays four. Warlords III preserves the `recalcIncome` name and the relationship between cities and held income items. [Warlords III income](https://github.com/GeneralAtrox/warlords-3-darklords-rising-source/blob/3752fc74c82e56526333277f5e3837ada87b5bf2/src/versions/0.10b/War3/ds.cpp#L121) � [Warlords III treasury application](https://github.com/GeneralAtrox/warlords-3-darklords-rising-source/blob/3752fc74c82e56526333277f5e3837ada87b5bf2/src/versions/0.10b/War3/turn.cpp#L1120)

Classic 1.02 and 1.02a add net income to a signed 16-bit balance and set a negative result to zero. Classic 1.11 widens the addition and clamps gold between zero and 30,000. Starting with 32,765 gold and positive income in the TUTORIA fixture left zero in the early releases and 30,000 in 1.11. For each executable, 280 checks covered all eight players on seven original scenario maps with shipped and controlled financial states. They compared all city counts, income, upkeep, treasuries and the inventory scratch records. The turn-loop comparison separately runs the original human and computer startup bodies through their financial calls and compares balances at each surrounding phase. Only the income caller's mode of the DOS item browser is implemented in C. [Treasury comparisons](tests/economy_dos.py) � [Original turn handler comparisons](tests/turn_dos.py) � [Version and name evidence](name-map.tsv)

```powershell
python src/modern/warlords2-classic/tests/economy_dos.py `
  build/classic-native/src/modern/warlords2-classic/Release/warlords2_classic_compare.dll `
  "C:/Projects/Warlords 3 Darklords Rising Source/ResearchFiles/Warlords 2" `
  "C:/Games/Warlords II Classic"
```

## Player-owned cities and recruitment

Classic processes delayed transfers before advancing the player's city queues. A city recruits on its first available corner or sends its unit to another city or the player's planted standard. A dispatched unit advances from status 101 to 102 on the next side turn, then attempts to arrive on the following turn. If ownership, terrain or capacity prevents arrival, the unit returns to its origin. If it cannot arrive there, its army slot is released. On the human player's first round the original opens the home production screen. Later rounds follow the normal report path. Computer sides run production after treasury credit and before army preparation. The host supplies the report display, first-round production choice and hero offer. [Recruitment](recruitment.c) � [Turn dispatch](turn.c) � [Warlords III production reporting and transfers](https://github.com/GeneralAtrox/warlords-3-darklords-rising-source/blob/3752fc74c82e56526333277f5e3837ada87b5bf2/src/versions/0.10b/War3/prod.cpp#L459)

For each executable, 280 side-production cycles across seven original scenarios produced 71 arrivals, 77 dispatches and 140 locally recruited units. The comparisons check all 1,000 army records, all city records, every tile, the treasuries and each report's event, unit, source, destination and army pointer. Ten human-start cases cover the first-round gate, hero offers, victory, surrender, tutorial and resumed stages. Five crowded-city cases check the optional twenty-attempt placement limit with controlled die results. Full turn tests reach recruitment through the original human and computer handlers. The original report uses four 100-byte columns, 100 far pointers and a count. The C caller supplies report capacity and can query the total separately. On army exhaustion C records a null army and unit ID 255. DOS reads the report's unit type through its null pointer. [Executable comparisons](tests/recruitment_dos.py) � [Version and name evidence](name-map.tsv)

```powershell
python src/modern/warlords2-classic/tests/recruitment_dos.py `
  build/classic-native/src/modern/warlords2-classic/Release/warlords2_classic_compare.dll `
  "C:/Projects/Warlords 3 Darklords Rising Source/ResearchFiles/Warlords 2" `
  "C:/Games/Warlords II Classic"
```


## Start a Classic scenario

`W2START` opens a local Classic scenario, assigns the player capitals, sets up each city's production choices and starting defenders, and runs the opening human turn. Supply a scenario path without an extension, the matching 62-byte-record army definition file and the edition. Omit the final slot number to view the available orders. Specify a slot from 1 to 4 to queue that unit during the original first-round home-city choice. The program reads the original files and keeps the live turn state in memory.

```powershell
cmake -S . -B build/classic-native
cmake --build build/classic-native --config Release --target warlords2_classic_start
$game = "C:/Games/Warlords II Classic"
& build/classic-native/src/modern/warlords2-classic/Release/W2START.exe `
  "$game/TUTORIA/TUTORIA" "$game/TERRAIN0/ARMYTYPE.DAT" 1.02a 1
```

With the local tutorial data this opens Origin, shows 434 gold and offers Light Inf. Selecting slot 1 queues that unit for one turn. The 16-bit DOS build takes the same arguments. The default run stops after the opening production choice. The interactive mode continues through subsequent turns. New games generate sites from the original scenario and its item pool. Saved games retain the stored sites. Quest and hero-offer decisions, combat resolution, full computer strategy and the graphical interface remain outside the console. The adapter reads `.SCN`, `.MAP`, `.RD`, an available `.ITM` item pool and either local army definition file. [Scenario adapter](scenario_start.c) � [Startup routines](startup.c)

Classic replaces unit type 5 in the scenario's production choices, refreshes each slot from the army database, sorts by the absolute signed database value at byte 30, then rolls for local variations in strength, movement, cost and training time. The first active home city becomes the starting point for distributing additional cities when that option is enabled. Defenders are produced in reverse city-table order. Classic 1.11 rolls for one to four defenders in a distributed game, where the two early releases create one per city. The 1.02 research index supplies labels including `setup_capitals`, `setup_city_production` and `setup_garrisons`. Warlords III provides a comparable capital-assignment phase. Its scenario data format differs. [Original entry evidence](name-map.tsv) � [Warlords III city initialization](https://github.com/GeneralAtrox/warlords-3-darklords-rising-source/blob/3752fc74c82e56526333277f5e3837ada87b5bf2/src/versions/0.10b/War3/load.cpp#L1303)

Each original executable ran 21 startup and opening-turn comparisons across the seven maps, two army-definition files and three settings for starting cities and neutral defenders. Classic 1.02 and 1.02a each produced 1,158 defenders. Classic 1.11 produced 1,797. The tests matched the city options, defence, owners, every army and map tile, all six traits for each of the 29 unit types, every die request, the treasuries and the selected opening order. The independent Windows and DOS builds also matched their console output for all 21 map/edition combinations. These counts refer to separate comparisons. The DOS harness supplies identical die results, the locked army-file data and a single home-screen selection. The original routines handle the rest of the city setup and order. [Original executable comparison](tests/startup_dos.py) � [DOS console comparison](tests/scenario_start.py) � [Asset-free startup test](tests/startup_test.c)

```powershell
python src/modern/warlords2-classic/tests/startup_dos.py `
  build/classic-native/src/modern/warlords2-classic/Release/warlords2_classic_compare.dll `
  "C:/Projects/Warlords 3 Darklords Rising Source/ResearchFiles/Warlords 2" `
  "C:/Games/Warlords II Classic"
```


### Move armies and play further turns

Add `--play` to list armies and cities, move one of the current side�s armies, queue a production slot, or end the turn. The original human end-turn sequence clears the selection, advances the side order, and runs the next turn. Movement points refresh before control passes to a human or computer side, including the two-point carryover, ship allowance, hero item bonuses and the overflow fix present in 1.02a and 1.11. The same C works in DOS and Windows. Original Borland `rand` and the Classic dice routine accept a reproducible 16-bit seed, defaulting to 1. The comparison checked 4,608 outputs and exact generator states per release. [Game commands](scenario_start.c) � [Turn and movement rules](play.c) � [Original RNG comparison](tests/random_dos.py)

```powershell
& build/classic-native/src/modern/warlords2-classic/Release/W2START.exe `
  "$game/TUTORIA/TUTORIA" "$game/TERRAIN0/ARMYTYPE.DAT" 1.11 1 --seed 22 --play
```

For this tutorial session, `armies` shows Light Infantry as army 3. Enter `move 3 58 64` and then `end`. The unit moves from Origin to (58,64). On round two the original movement refresh gives it 14 points and the queued recruit appears at Origin. The console passes through computer-side economy and production. Computer strategy, battles and other user-interface actions still have host entry points.

Use `--resume` with a Classic save path in place of the scenario prefix to continue its stored human turn. The adapter reads the original 84-byte-header DOS layout and preserves the current side�s existing treasury. It keeps the session in memory. The locally supplied `A14T20S4.SAV` tournament file has 44 cities, 225 army slots and 128 live armies. Round 20 opens on side 4 with 2,694 gold. All three executables accepted that state in the comparison harness. Each matched five moves and nine human end-turns through round 22, including every army record, city queue, map word, treasury and diplomacy score. The save data alone does not identify which 1.0x executable wrote it. [Original turn and save comparisons](tests/play_dos.py) � [Cross-platform command sessions](tests/scenario_start.py)

```powershell
& build/classic-native/src/modern/warlords2-classic/Release/W2START.exe `
  "C:/Games/Warlords II Classic/SAVE/A14T20S4.SAV" "$game/TERRAIN0/ARMYTYPE.DAT" 1.02a --resume
```


### Site and treasure setup

Before assigning capitals, Classic marks three tenths of the sites as rich. Temples keep their type. The game reads names and powers from the scenario�s fixed-width `.ITM` file, chooses fourteen distinct items, and reserves some slots for stronger powers. Each placed item and site record point to each other. The remaining sites receive contents and guards based on richness and distance from an active capital. With hidden sites enabled, rich sites start undiscovered. If the item file is absent, the original keeps the scenario�s existing item records. [Setup rules](sites.c)

Classic 1.11 builds its guardian lists from the chosen army database. Earlier releases use fixed lists. The 1.11 item placement code can abandon a placement after repeated attempts. Each executable matched 21 seeded worlds built from the seven original maps, 161 placed items, 180 rich sites and the exact DOS random-generator state. The comparisons cover all 22 item records, the complete map and all site types, contents, guards and discovery flags. They then use the generated world and the continuing random state for the starting cities, defenders and first human production order. The test supplies local file reads at the DOS file service boundary. The executable itself parses the item rows, draws the items and assigns them. The complete new-game comparison below runs the intervening AI and visibility phases. Warlords III has corresponding ruin and site setup functions with a different scenario layout. [Warlords III ruin initialization](https://github.com/GeneralAtrox/warlords-3-darklords-rising-source/blob/3752fc74c82e56526333277f5e3837ada87b5bf2/src/versions/0.10b/War3/load.cpp#L1080) � [Warlords III site initialization](https://github.com/GeneralAtrox/warlords-3-darklords-rising-source/blob/3752fc74c82e56526333277f5e3837ada87b5bf2/src/versions/0.10b/War3/load.cpp#L1185) � [Original executable comparison](tests/sites_dos.py) � [Asset-free site test](tests/sites_test.c)

```powershell
python src/modern/warlords2-classic/tests/sites_dos.py `
  build/classic-native/src/modern/warlords2-classic/Release/warlords2_classic_compare.dll `
  "C:/Projects/Warlords 3 Darklords Rising Source/ResearchFiles/Warlords 2" `
  "C:/Games/Warlords II Classic"
```

### New-game state from scenario files

The scenario loader clears the work fields of all 100 city records and copies each current owner into its AI region. The shipped maps store zeros in most of these work fields. Starting the AI with those on-disk values would leave neutral cities assigned to region zero and change later random rolls.

After assigning capitals, Classic calculates up to six travel links for each city. It runs the movement search from that city with a radius of 45 and retries at 60 if it finds no neighbours. A candidate city's approach cost is the least cost on its twelve-square perimeter. Classic selects six neighbours from up to fifty candidates, favouring directions with fewer existing links. The AI then uses geometric distance to claim unassigned regions in side order. When everyone plays as a human, it rolls to exclude one side from expansion. After garrison creation, every side rolls 1d8 for its political score. The human advantage option adds 400 to human sides. [World initialization](new_world.c) · [Per-release names and addresses](name-map.tsv)

The fog layer stores one explored bit for each side on each of the 17,472 tiles. An owned city reveals a six-by-six area. Human turns load the side's view, fill small gaps, and save newly seen tiles when the player ends the turn. The shared world opens once all active sides have seen every intact city. Classic also preserves a previous-view bit for a single human. Warlords III uses the same name for its initial exploration routine. [Warlords III `initSeen`](https://github.com/GeneralAtrox/warlords-3-darklords-rising-source/blob/3752fc74c82e56526333277f5e3837ada87b5bf2/src/versions/0.10b/War3/ds.cpp#L762)

The original-executable comparison starts with the shipped SCN, MAP, RD, ITM and army data. It executes the DOS scenario loader, side order and full new-game dispatcher, then opens the first human production order without resetting the resulting world. It compares every byte of the 12,001-byte scenario state, 1,000 army slots, the tile and exploration maps, city routes and costs, random state and first production order. The tests include the stock sides, hidden-map setups, a controlled single-human game and an opening with shuffled side order. The harness supplies file I/O, memory handles, presentation and player input. The console uses the selected army database directly. It omits DOS resource discovery for optional army graphics, signpost-file copying and the graphics, music and menu systems. Subsequent AI army orders, combat and quests remain partial. [Scenario comparison](tests/new_world_dos.py) · [Portable world tests](tests/new_world_test.c) · [Round-20 save replay](tests/play_dos.py)

```powershell
python src/modern/warlords2-classic/tests/new_world_dos.py `
  build/classic-native/src/modern/warlords2-classic/Release/warlords2_classic_compare.dll `
  "C:/Projects/Warlords 3 Darklords Rising Source/ResearchFiles/Warlords 2" `
  "C:/Games/Warlords II Classic"
```

### Computer players in the Classic Tutorial

The setup menu initializes all eight players' strategy records before selecting the first side and building the world. It changes inactive slots to computer-controlled and uses the active computer's 103-byte personality card. These operations consume the same random sequence later used for starting garrisons and sites. The console locates `CARDS` beside `TERRAIN0` in a local installation. With `UNITS.DAT` in the current directory, it looks in the current directory's `CARDS` folder. The supplied Tutorial uses `K000.CRD`. All-human scenarios require no card files. [Setup and personalities](computer.c) · [Scenario adapter](scenario_start.c)

Classic 1.02 and 1.02a take two unit preferences and 29 unit grades from the card. Classic 1.11 initializes those preferences to −1, preserves the scenario's grades, and allows the card to clear a strategy flag previously enabled by difficulty. After buying a flying unit, 1.02a and 1.11 sort the city's production choices. The 1.02 purchase retains the slot order. [Production decisions](computer_production.c) · [Edition evidence](name-map.tsv)

Computer players claim nearby regions and evaluate cities using terrain, ownership, exploration, available flying units and routes to neutral cities. The recovered production phase checks running queues and treasury, can buy production, selects the next unit by city role and routes deliveries from up to four suppliers per active plan. The Warlords III donor separates similar army selection and purchasing decisions. The Classic implementation follows each DOS executable's own role table and unit scores. [Classic implementation](computer_production.c) · [Warlords III army production](https://github.com/GeneralAtrox/warlords-3-darklords-rising-source/blob/3752fc74c82e56526333277f5e3837ada87b5bf2/src/versions/0.10b/War3/Aiprod.cpp#L34)

The executable comparison reads all 27 stock cards in each edition. With Tutorial seed 22, it goes through the original setup menu, world creation and first human production choice. Skullcrag selects unit 2 and recruits it on the following turn. Controlled cases cover 15 city roles, the flying-unit purchase, four suppliers, vector destinations and a deficit that stops production. [Original comparison](tests/computer_dos.py) · [Portable regression](tests/computer_test.c)

### Computer army orders

In the stock Tutorial, side 7 sends light infantry from Skullcrag to attack the neutral city of Dragonwood. The original DOS code considers linked neutral cities, reserves defenders, ranks the remaining units by movement and chooses a target using travel cost, other incoming armies and a die roll. The selected army receives a city order and follows the regular movement code. Warlords III has corresponding neutral-city and army-movement routines. Each Classic release supplies the actual constants, field meanings and call order used here. [Classic army orders](computer_armies.c) · [Warlords III neutral-city selection](https://github.com/GeneralAtrox/warlords-3-darklords-rising-source/blob/3752fc74c82e56526333277f5e3837ada87b5bf2/src/versions/0.10b/War3/Aineut.cpp#L65) · [Warlords III army orders](https://github.com/GeneralAtrox/warlords-3-darklords-rising-source/blob/3752fc74c82e56526333277f5e3837ada87b5bf2/src/versions/0.10b/War3/Aimove.cpp#L71)

| Classic release | First attack with seed 22 | What changes |
| --- | --- | --- |
| 1.02 and 1.02a | Round 2 | The computer's personality keeps one defender at home. Army 5 can leave when the next unit arrives. |
| 1.11 | Round 3 | The same personality setting keeps two defenders. The computer waits for another recruit. It also looks up the city at the encountered square when starting the battle. |

In all three originals, army 5 starts at (51,50), reaches (41,54) with three movement points and calls the combat routine with (40,55) and city-attack mode 1. The comparison executes all original tactical phases reached on these turns. It checks the 8,544 bytes of AI state, all 1,000 army records, every tile, city queues, treasuries and the random generator before combat. Seventy-five additional garrison cases per edition compare the ranked and consumed rosters with heroes, specialty units, flight requirements and minimum movement. The harness supplies file I/O, memory locks, presentation, human input and previously isolated side-preparation services. [Original executable checks](tests/computer_dos.py) · [16-bit and native command replay](tests/scenario_start.py) · [Function names, addresses and hashes](name-map.tsv)

This path covers ordinary garrisons and solo expeditions against passive neutrals. On hidden maps, the computer considers the neutral cities it can reach and can send extra garrison units to scout. It remembers the latest expedition for a city and assigns that target to another eligible unit when no new candidate qualifies. The regular movement phase can then keep or reconsider that order. After a capture the same expedition can continue from the newly held city. A discovered objective keeps a city on the normal production path even when three incoming orders prevent another expedition. If every candidate remains undiscovered, the city can send scouts and switch to flying production. On hidden maps an unreserved garrison checks for newly visible enemy armies before releasing each unit. In long-held cities, 1.02 and 1.02a can trim a garrison when gold and income are low and nearby threats are absent. The 1.11 review compares income and upkeep, keeps a larger reserve near enemy armies and scores eligible troops before disbanding them. Original comparisons check troop releases and retained armies in all three releases. Hero orders, contested garrisons, multi-army expeditions and broader diplomacy remain partial. The save adapter restores opponent histories for human play. Resuming computer turns also requires their strategy records and region graph.

The campaign replay matches seventeen complete Sorcery and Dragon rounds in each edition. In Sorcery round ten the 1.02 and 1.02a computer scouts resolve a field encounter under fog near Orb Citadel. In 1.11 Green College queues Wolfriders after three troops are assigned to the same neutral city. The same turn reaches the stricter 1.11 production strength requirements for assault suppliers, which are also checked separately at their original boundaries. Side 0 is under human control. It compares the computer turns and each return to the human player, including army records, city production, diplomacy, losses, strategy, random state, the last neutral expedition, and the persistent exploration mask for all sides. The computer loads its exploration and fills enclosed fog gaps before issuing orders. The original replay also runs the scouting selection routine through its shared return and keeps the effects of movement and capture on visibility. In 1.02 and 1.02a, Dragon round sixteen and Sorcery round seventeen reach garrison reviews at scout-producing cities. A city can detach ranked flying units while keeping two troops in reserve. The `--garrison-scouts` comparison checks the retained roster, the dispatch threshold and scouting orders in each original. [Original campaign comparisons](tests/campaign_dos.py)

```powershell
python src/modern/warlords2-classic/tests/computer_dos.py `
  build/classic-native/src/modern/warlords2-classic/Release/warlords2_classic_compare.dll `
  "C:/Projects/Warlords 3 Darklords Rising Source/ResearchFiles/Warlords 2" `
  "C:/Games/Warlords II Classic"
```

### Neutral city battles

Start the Tutorial with `--play --seed 22` or `--play --seed 23`. Enter `end` twice in 1.02 or 1.02a, or three times in 1.11. Both seeds send army 5 from Skullcrag to Dragonwood. The game resolves the battle, the computer finishes its orders, and the human player can issue another command.

| Seed | Attacking army 5 | Defending army 4 | Dragonwood | Human turn resumes |
| --- | --- | --- | --- | --- |
| 22 | Defeated | Survives | Neutral | Round 3 in 1.02 and 1.02a, round 4 in 1.11 |
| 23 | Survives with 3 movement points | Defeated | Captured by side 7, with army 5 garrisoned at (39,55) | Same rounds |

The army table supplies strength adjustments for the terrain, the strongest stack bonus and any enemy penalty. Each group fights in scenario grade order. The defender rolls first, then the attacker. If exactly one side hits, its opponent takes one wound. A fresh unit can sustain one wound and dies on the next. Surviving fighters carry wounds into the next duel. The comparison executes the original two die modes, empty rosters, tutorial hero protection, and battles with up to eight attackers and 32 defenders. Warlords III's `runFight` supports the interpretation of the result list. The constants, roll order and update rules in this port come from the three Classic executables. [Classic combat](combat.c) · [Warlords III fight code](https://github.com/GeneralAtrox/warlords-3-darklords-rising-source/blob/3752fc74c82e56526333277f5e3837ada87b5bf2/src/versions/0.10b/War3/Fight.cpp#L272)

The original-executable replay checks all 1,000 army records, all cities and map tiles, both sides' treasuries, the eight computer records, casualty statistics and random state after every turn through both outcomes. The harness supplies the established file, presentation, fixed memory-handle and human-input services, while the original executables resolve each battle and transfer ownership. `tests/computer_dos.py` separately checks the position and movement allowance on entry. These Tutorial cases use ordinary armies against a visible neutral city. [Original battle comparison](tests/combat_dos.py) · [Portable regression](tests/combat_test.c) · [Scenario sessions](tests/scenario_start.py)

There are two edition differences in battle setup. In 1.02a and 1.11, army-table effect 4 grants an attacking stack one additional strength unless a defender cancels the fort bonus. In 1.11 the setup also compacts the selected army slots before deciding whether the attacker is a group. The comparison varies both units' effects from 0 through 4 in three formations and checks 24 terrain inputs and 72 independent duels per edition. [Formation and die comparisons](tests/combat_dos.py)

The 1.11 computer city-attack wrapper begins at `1b54:02c8`. Its caller at `1b54:0187` enters it directly. The disassembly index splits its interior into additional entries and omits its starting address. The 546-byte span at file offset `0xd808` ends in a far return, with SHA-256 `b4402f5cf637dc9da076670ee61561b11feb6818c536d1feeb84201821dac536`. The wrapper is documented here separately from the indexed entries. [Per-release names and checks](name-map.tsv)

```powershell
python src/modern/warlords2-classic/tests/combat_dos.py `
  build/classic-native/src/modern/warlords2-classic/Release/warlords2_classic_compare.dll `
  "C:/Projects/Warlords 3 Darklords Rising Source/ResearchFiles/Warlords 2" `
  "C:/Games/Warlords II Classic"
```

### Human attacks and city conquest

Start the stock Tutorial with `--play --seed 22`. At the first human command enter `move 3 50 69`. The light infantry marches from Origin, reaches (51,68) with three movement points, and spends two to attack Zekond. It wins with one point left and the game asks how to treat the city. Seed 1 follows the same destination but the defenders defeat the infantry. The surviving neutral city and the casualty remain recorded through the next human turn.

| Decision | Zekond after the decision | Immediate treasury, seed 22 |
| --- | --- | ---: |
| Occupy | The human side keeps all three production options. | 434 |
| Pillage | The human side removes the last production option. | 684 |
| Sack | The human side keeps only the first production option. | 709 |
| Raze | The four city squares become ruins and the AI region becomes neutral. | 434 |

Classic 1.11 can disable razing in the scenario options and caps the treasury at 30,000 when applying pillage and sack proceeds. The two earlier releases allow razing in this menu and credit the full signed-word payment. The original prices come from the army database. Warlords III has separate pillage and sack valuations as well. [Classic capture decisions](city_conquest.c) · [Warlords III victory screen and valuations](https://github.com/GeneralAtrox/warlords-3-darklords-rising-source/blob/3752fc74c82e56526333277f5e3837ada87b5bf2/src/versions/0.10b/War3/Victory.cpp#L389)

The comparison enters the human attack routine in each original, checks the funds offered in the capture menu, supplies the player's decision and runs the original turn through the next human handoff. It compares every army slot, city, map tile, treasury, combat statistic, diplomacy score, computer record, viewport and random state after the attack, after the decision and after the intervening computer turn. A surviving selected unit also exposed two order flags that both human and computer turn preparation clear. The tests include a near-full treasury and the disabled 1.11 raze control. The console uses text commands in place of the graphics and city-production dialogs. [Human battle comparison](tests/human_combat_dos.py) · [Native and DOS sessions](tests/scenario_start.py) · [Per-release function evidence](name-map.tsv)

```powershell
python src/modern/warlords2-classic/tests/human_combat_dos.py `
  build/classic-native/src/modern/warlords2-classic/Release/warlords2_classic_compare.dll `
  "C:/Projects/Warlords 3 Darklords Rising Source/ResearchFiles/Warlords 2" `
  "C:/Games/Warlords II Classic"
```


## Human field battles

The WC97 Round A tournament save opens on side 4 in round 20. End three turns and side 2 gains control in round 21. Army 8 starts at (100,78). Ordering it to (101,78) attacks five side 4 units on hills. Seed 1 costs the attacker its army and the defenders two units. With seed 42 the attacker survives, takes the square and eliminates all five defenders. The next end-turn hands control to side 4 in both cases. These orders use the units and positions already in the save. The seed sets the local game clock equivalent for reproducibility. The save's originating executable is unidentified.

| Release | Human attack | Battle setup | Defender statistics | Save strategy reader |
| --- | --- | --- | --- | --- |
| 1.02 | `67cc:0000` | `6a89:008b` | `5db9:09d7` | `623c:0dff` |
| 1.02a | `678f:0000` | `6a4c:008b` | `5d7b:09d7` | `61ff:0dff` |
| 1.11 | `6a39:0000` | `6cfb:008b` | `5fa1:09d7` | `6470:0dff` |

A field battle gathers defenders from the contested square in descending army-slot order. Both rosters are sorted by their own side's marching grades. Each player records losses against the side that lost the armies. In a field engagement, the defender's strategy record also counts casualties, engagements and defeats against the attacker. Ordinary and specialty units occupy separate casualty columns. The original save reader restores eight 1,068-byte player blocks, then a 1,200-byte region graph. The human-only adapter reads the saved opponent-history words that field battles update. [Land combat and aftermath](combat.c) · [Save reader and console](scenario_start.c) · [Per-release names and byte signatures](name-map.tsv)

The comparison executes the actual DOS save-reader, attack, combat and handoff instructions in each release. It compares all 1,000 army slots, city records, map tiles, exploration and road overlays, treasuries, casualty counters, eight strategy records, diplomacy, viewport and RNG. Each release also matched 125 controlled formations spanning land and water with every pairing of the five stack effects. The later releases recognize fortification ability 4 on open land. The 1.02 executable ignores it. Warlords III's fight source provides a comparison for rosters and wounds. The Classic executable establishes the statistics layout and terrain rules. [Original field comparisons](tests/field_combat_dos.py) · [Portable combat checks](tests/combat_test.c) · [Warlords III fight source](https://github.com/GeneralAtrox/warlords-3-darklords-rising-source/blob/3752fc74c82e56526333277f5e3837ada87b5bf2/src/versions/0.10b/War3/Fight.cpp#L272)

The connected path covers visible, unfortified land, human attackers and player-owned regular or specialty units. Hero and item effects, active quests, ships, fortified squares and hostile city conquests remain outside the verified path. The comparison supplies file reads from the local save and skips presentation calls. Original combat and turn decisions run from the executable.

```powershell
$research = "C:/Projects/Warlords 3 Darklords Rising Source/ResearchFiles/Warlords 2"
$game = "C:/Games/Warlords II Classic"
$save = "$research/references/tournament/A14T20S4.SAV"
python src/modern/warlords2-classic/tests/field_combat_dos.py `
  build/classic-native/src/modern/warlords2-classic/Release/warlords2_classic_compare.dll `
  $research $game $save

"end","end","end","move 8 101 78","end","quit" | `
  & build/classic-native/src/modern/warlords2-classic/Release/W2START.exe `
    $save "$game/TERRAIN0/ARMYTYPE.DAT" 1.02 --resume --seed 42
```

## Computer field battles

Embarked armies fight at transport strength four on water. The casualty ledger counts the lost ship separately from the unit that was aboard. Human attacks move the party into the contested square and board eligible land troops before computing the formation. Computer attacks use the formation prepared at contact and then move the party into the square. The round-twelve Sorcery encounter at (59,70) in 1.11 now resolves and the computer finishes its turn. The original comparisons cover both water terrain classes, embarkation on contact, ship losses and the Sorcery battle's captured input state. [Original computer comparisons](tests/computer_field_dos.py) · [Original human comparisons](tests/field_combat_dos.py)

In the shipped Tutorial, order human infantry 3 toward (41,54) and end the turn. Repeat the move and end-turn commands. This places the unit in the path of army 5, the computer's expedition from Skullcrag to Dragonwood. On seed 1, the computer wins the field battle and enters its original destination at (40,55) in the same order. Its second victory captures Dragonwood. On seed 22, the human defenders hold and the expedition ends. Versions 1.02 and 1.02a hand control back to the player in round 4. Version 1.11 sends the expedition one round later and hands back round 5.

The resident movement wrapper dispatches field contact to `1a8b:0476`, `1a96:0482` or `1b54:04ea`, respectively. The handler calls the same computer battle controller used for the siege, counts surviving selections, and recalculates the group's movement mode if anyone survived. Its caller continues to the original destination on a positive count. The console reports each battle as it happens, including both contacts during a single turn. Warlords III has a corresponding check for surviving attackers before continuing movement. [Classic computer orders](computer_armies.c) · [Classic combat](combat.c) · [Warlords III computer combat](https://github.com/GeneralAtrox/warlords-3-darklords-rising-source/blob/3752fc74c82e56526333277f5e3837ada87b5bf2/src/versions/0.10b/War3/Aimove.cpp#L172)

The six comparisons run the original startup, human movement, computer orders and combat. They check the army pool, map, casualties, all eight strategy records and random state immediately after each field or city battle. They also compare economy, cities, diplomacy, viewport and next player at each turn boundary. The tests intercept presentation and DOS services. Regular armies on visible, unfortified land are covered. [Original expedition comparisons](tests/computer_field_dos.py) · [Windows and DOS sessions](tests/scenario_start.py) · [Per-edition names](name-map.tsv)

```powershell
python src/modern/warlords2-classic/tests/computer_field_dos.py `
  build/classic-native/src/modern/warlords2-classic/Release/warlords2_classic_compare.dll `
  "C:/Projects/Warlords 3 Darklords Rising Source/ResearchFiles/Warlords 2" `
  "C:/Games/Warlords II Classic"
```

## Directional orders for army groups

`step ARMY DIRECTION` selects an army and the living friendly units on that square with the same nonzero group number. The eight directions are N, NE, E, SE, S, SW, W and NW. The command takes one step, fights on hostile contact and clears the survivors' planned destinations. A group that spends its available movement is marked done and deselected. `move ARMY X Y` retains its single-army behavior. The console currently starts a group order on land.

The WC97 Round A save carries group number 1 in byte 17 of armies 8, 10 and 35. From round 20, end three turns, then enter `step 8 E`. The Elephants and two Spiders leave Sydney together to attack the five units at (101,78). Seed 1 leaves one attacker alive. Seed 2 eliminates all three attackers and two defenders. Seed 42 leaves the Elephants and one Spider alive. Those two can continue moving together until the Spider has no movement left. [Directional orders](play.c) · [Original group comparison](tests/field_combat_dos.py) · [Console sessions](tests/scenario_start.py)

The recovered keyboard entry takes a direction at `BP+6`, which its decompiler prototype omitted. Its calls reveal the coordinates, human movement dispatcher, combat results 3 and 5, and final destination cleanup. The comparison executes the keyboard routine and the original group selector. It checks the actual roster order, individual casualties, each army's movement and flags, complete map and economy state, RNG, and the next human turn in 1.02, 1.02a and 1.11. For seed 42 it also runs the survivors until the game deselects the exhausted group. Warlords III's movement source corroborates the shared group-movement terminology. [Original signatures and per-release addresses](name-map.tsv) · [Warlords III movement](https://github.com/GeneralAtrox/warlords-3-darklords-rising-source/blob/3752fc74c82e56526333277f5e3837ada87b5bf2/src/versions/0.10b/War3/move.cpp#L206)

```powershell
$research = "C:/Projects/Warlords 3 Darklords Rising Source/ResearchFiles/Warlords 2"
python src/modern/warlords2-classic/tests/field_combat_dos.py `
  build/classic-native/src/modern/warlords2-classic/Release/warlords2_classic_compare.dll `
  $research "C:/Games/Warlords II Classic" "$research/references/tournament/A14T20S4.SAV" --group
```

## Hero movement, equipment and standards

On the Windows board, click a stack with a hero and open **Hero**. Each hero on that tile has a menu showing carried items as **Drop** commands and ground items as **Take** commands. A hero carrying their own side's standard can choose **Plant standard**. A producing city can then use that tile as its delivery destination. [Windows hero replay](tests/board_window.py)

The console accepts `inventory HERO`, `drop HERO ITEM`, `take HERO ITEM` and `plant HERO`. Inventory lists the hero's possessions first, followed by items on that square. Planting the current side's standard marks its square. Picking it up clears that marker. A land drop leaves an item on the square. A deep-water drop removes it from play. The console uses the original packed save's item names. [Hero commands](hero_inventory.c) · [Inventory selection](economy.c)

Resume the WC97 Round A save with seed 42 and enter `end` three times to reach side 2 in round 21. Hero 5 and seven companions are at Garmisch-P (91,86). Enter `step 5 W`, then `plant 5`. The Orange Standard appears on the ground and its command bonus leaves the hero. Dropping items 9, 18 and 8 leaves a battle bonus of 2, a command bonus of 3 and no flight item. Picking up those three items and standard 2 restores bonuses of 4 and 6 and one flight item. The party can march west again and end its turn. [Save replay](tests/hero_inventory_dos.py)

From the same turn's starting position, `move 5 88 81` sends the hero alone to Langer's Lair and leaves the companions at Garmisch-P. Keeping the Cool Runnings sled leaves 19 of 28 movement points on arrival. Entering `drop 5 9` before that order leaves 7 points. This site has already been explored in the save. Searching a fresh site and resolving hero combat remain outside this replay. [Native and DOS sessions](tests/scenario_start.py)

The comparison executes the inventory, movement and turn routines from Classic 1.02, 1.02a and 1.11. Each edition runs the party march and both solo journeys. It compares all 22 item records, ordered inventory slot numbers and names, army positions, terrain overlays, economy, player records, random state and the handoff to side 4. A separate deep-water case temporarily changes one terrain class and restores it before the recorded march. The reconstruction covers the two inventory modes these commands call. Warlords III's hero-list source confirms the terminology for taking and dropping an item. The addresses, record writes and behavior come from the Classic executables. [Per-edition function evidence](name-map.tsv) · [Warlords III hero inventory](https://github.com/GeneralAtrox/warlords-3-darklords-rising-source/blob/3752fc74c82e56526333277f5e3837ada87b5bf2/src/versions/0.10b/War3/Herolst.cpp#L646)

The DOS inventory dialog's drop and take handlers are at `6c1b:0d1e` and `6c1b:0e70` in 1.02, `6be6:0d1e` and `6be6:0e70` in 1.02a, and `6ea1:0d1e` and `6ea1:0e70` in 1.11. They call the item routines at handler offsets `+0x2b` before refreshing the displayed inventory. Warlords III's PDB identifies the analogous menu callback as `herolstEvent` at RVA `00040f20`, with separate `ccDropItem` and `ccTakeItem` calls. [Original Classic callers](../../../research/callers.tsv) · [Warlords III event handler](https://github.com/GeneralAtrox/warlords-3-darklords-rising-source/blob/3752fc74c82e56526333277f5e3837ada87b5bf2/src/versions/0.10b/War3/Herolst.cpp#L119)

```powershell
$research = "C:/Projects/Warlords 3 Darklords Rising Source/ResearchFiles/Warlords 2"
python src/modern/warlords2-classic/tests/hero_inventory_dos.py `
  build/classic-native/src/modern/warlords2-classic/Release/warlords2_classic_compare.dll `
  $research "C:/Games/Warlords II Classic" "$research/references/tournament/A14T20S4.SAV"
```

## Assigning and moving army groups

Use `select ARMY` to select an army and its group. The terminal reports the leader that the original selection routine chose. Enter `route X Y` to assign a destination to every selected member, or give the group's current square to cancel its route. Enter `moveall` to execute the standing orders. `skip` rests the group for the remainder of its turn and selects the next available army. The skipped group keeps its route for the next turn.

The move-all command first attempts the already selected group's route. It then visits the remaining available armies in order of distance from the last selection. Its search ends once it has visited each available army. The interactive `next` command can continue cycling. A failed path search leaves the destination assigned in all three original releases. In a hidden-map game a square inside the viewport can be partly visible along the boundary of explored land. The terminal checks the same world-coordinate visibility before assigning a route.

| Position in the unmodified WC97 round-20 save | Observed in Classic 1.02, 1.02a and 1.11 |
| --- | --- |
| Resume as side 4 and type `moveall`. | Six armies have standing destinations. Group leaders 115, 122, 62 and 95 execute them in that order. Selecting army 47 first moves its three-dwarf group with leader 122 before the others. |
| Enter `select 47`, `skip`, then `moveall`. | The three dwarves stay at 46,49 while the other groups move. Side 4's next turn clears the skip flag. A second `moveall` takes the dwarves to their saved destination at 47,49. |
| Enter `select 47`, `route 46 49`, `route 60 49`, then `moveall`. End four turns and enter `moveall` again. | The first route cancels the saved destination. The new route takes the dwarves to 59,49 in round 20, then to 60,49 in round 21. A destination of 68,49 is unreachable in this position and remains assigned after both attempts. |

The original-executable comparison runs the mouse-to-map conversion, visibility decision, route finder, group movement and side handoffs. It supplies the input coordinates and omits the original display and sound calls. It checks the route preview, every army record, the map and the order in which the original movement handler runs. It also compares the eight-neighbour fog patterns against all 256 entries of each edition's original visibility lookup. The 1.11 skip command's relative call really targets the group-done handler at `8fc5:0906`. [Executable comparisons](tests/assigned_orders_dos.py) · [Names and edition evidence](name-map.tsv) · [Corrected relative call](near-calls.tsv)

The three newly mapped routine names are descriptive. Both the original computer march controller and the human move-all command call the same nearest-unvisited-army routine, already mapped as `w2c_nextComputerArmy`. The donated Warlords III source calls its corresponding skip action `msgCommandQuitGroup` and refers to moving all the armies together in `move.cpp`. The Classic executable instructions establish the flags, traversal and return behavior used here. [Warlords III group selection](https://github.com/GeneralAtrox/warlords-3-darklords-rising-source/blob/3752fc74c82e56526333277f5e3837ada87b5bf2/src/versions/0.10b/War3/select.cpp#L105) · [Warlords III movement code](https://github.com/GeneralAtrox/warlords-3-darklords-rising-source/blob/3752fc74c82e56526333277f5e3837ada87b5bf2/src/versions/0.10b/War3/move.cpp#L348)

```powershell
$research = "C:/Projects/Warlords 3 Darklords Rising Source/ResearchFiles/Warlords 2"
python src/modern/warlords2-classic/tests/assigned_orders_dos.py `
  build/classic-native/src/modern/warlords2-classic/Release/warlords2_classic_compare.dll `
  $research "C:/Games/Warlords II Classic" "$research/references/tournament/A14T20S4.SAV"
```

## The hero's battle south of Garmisch-P

In the WC97 save, end three turns to reach side 2, then enter `step 5 S`. The hero and seven companions attack seven side-4 units at (91,87). Seed 42 costs the party one unit. Seed 4 costs four units and awards army 26 a medal. Both victories give the surviving hero one experience point. [Battle and aftermath](combat.c) · [Original replay](tests/hero_combat_dos.py)

The same square can be attacked with the hero alone by entering `move 5 91 87`. With seed 1 the equipped hero defeats all seven defenders. Drop items 2, 4, 6, 8, 18 and 19 at Garmisch-P before giving that same order, and the hero falls after defeating two. With seed 2, a fully equipped hero falls after defeating four. The death clears the hero's active slot, puts all nine possessions on the battle square, updates hero and standard loss counters for both sides, and records the hero's name in the side's two-event history. [Command sessions](tests/scenario_start.py)

The comparison runs these five orders against each of the three original executables. At the resolver entry it checks the army index, type, order and final strength of every fighter. After each battle and again at the next human turn it checks the army pool, character experience and active flags, item records, losses, side history, map, economy, opponents and random state. The DOS presentation calls for the medal dialog are skipped while the original medal chance, recipient roll, rank and strength changes run. This part covers an attacking hero on visible, unfortified land. Hero sieges and the mountain escort order still require separate comparisons. The Warlords III source uses related terms for group item powers and medals. [Classic function evidence](name-map.tsv) · [Warlords III combat](https://github.com/GeneralAtrox/warlords-3-darklords-rising-source/blob/3752fc74c82e56526333277f5e3837ada87b5bf2/src/versions/0.10b/War3/Fight.cpp#L942)

```powershell
$research = "C:/Projects/Warlords 3 Darklords Rising Source/ResearchFiles/Warlords 2"
python src/modern/warlords2-classic/tests/hero_combat_dos.py `
  build/classic-native/src/modern/warlords2-classic/Release/warlords2_classic_compare.dll `
  $research "C:/Games/Warlords II Classic" "$research/references/tournament/A14T20S4.SAV"
```

## Side 4's counterattack

From side 2's round-21 turn in the WC97 save, move hero 5 one square west of Garmisch-P and enter `end`. On side 4's turn, `step 25 NW` gathers the seven units at (91,87). Army 125 leads them into the hero's square at (90,86).

| Side 2's order | Seed | Result |
| --- | --- | --- |
| `step 5 W` | 1 | The defending party loses three companions and defeats all seven attackers. |
| `move 5 90 86` | 1 | The hero defends alone and defeats all seven. |
| `move 5 90 86` | 2 | Three attackers fall before the hero dies. The nine carried items drop on the contested square. |

Each sequence runs through side 6's turn boundary. The defender's opponent record tracks the hero death separately from total losses. The fallen hero was carrying the attacker's standard as well as their own. All three programs cancel the attacking side's city orders directed to that standard. In a controlled variant, the test supplies two such orders and a third order directed to a city. Only the two standard orders are cancelled. It checks the donor list against the original routine for every city in the tournament scenario. [Counterattack replay](tests/defending_hero_dos.py) · [City vector lookup](production.c) · [Warlords III vectoring terminology](https://github.com/GeneralAtrox/warlords-3-darklords-rising-source/blob/3752fc74c82e56526333277f5e3837ada87b5bf2/src/versions/0.10b/War3/Aivector.cpp#L51)

All three DOS editions consult the attacking roster at the surviving defender's ordinal when deciding whether to call the hero experience routine. They also preserve roster entries past the current attacking count. The eight-unit defending party puts its hero in the eighth slot, while the seven attackers overwrite only slots one through seven. The stock save gives the surviving hero no experience for this defense. Replaying with a previous hero type in the eighth attacking slot awards one point. The test sets this one byte explicitly and compares everything through the next side, independently of the three unmodified save sequences. [Battle aftermath](combat.c) · [Original function evidence](name-map.tsv)

```powershell
$research = "C:/Projects/Warlords 3 Darklords Rising Source/ResearchFiles/Warlords 2"
python src/modern/warlords2-classic/tests/defending_hero_dos.py `
  build/classic-native/src/modern/warlords2-classic/Release/warlords2_classic_compare.dll `
  $research "C:/Games/Warlords II Classic" "$research/references/tournament/A14T20S4.SAV"
```

## Sieges of player-owned cities

Resume the WC97 save with seed 17 and enter `end` four times to reach side 4 in round 21. Enter `step 56 W` to attack Sydney. Army 180 leads five units against side 2's three defenders. One attacker falls and the survivors take the city. Occupying or razing Sydney leaves 3,101 gold. Pillaging leaves 3,601 and sacking leaves 3,751. Seed 1 loses all five attackers and the defender keeps the city.

Garmisch-P gives the two players an alternative sequence. With seed 1, end three turns, enter `step 5 W` to move the party out of the city, then `end`. Side 4's `step 25 N` attacks the two remaining garrison troops. One attacker falls. Pillaging Garmisch-P leaves side 4 with 3,601 gold. These sieges use the original city region, full defensive bonus, incoming production orders and opponent statistics. [Command sessions](tests/scenario_start.py) · [Siege code](combat.c)

Eight replays per edition compare the original response to each order, all four choices at Sydney, city records and all four map squares, every army, both treasuries, opponent records and the handoff to side 6. Two cases vary the starting rules or treasury. A relationship with low bits equal to one blocks the attack on Sydney. With side 2 holding 4,000 gold in its two cities, capture removes 2,000 and transfers 1,000 to the attacker. A treasury that starts at 29,999 therefore finishes at 30,999 in 1.02 and 1.02a, and 30,000 in 1.11. The same controlled case gives both players an incoming unit and sets an active city production order. The capture releases the former owner's incoming unit, preserves the attacker's and cancels the city order to Sydney. [Original siege replays](tests/player_city_dos.py) · [Per-edition evidence](name-map.tsv)

```powershell
$research = "C:/Projects/Warlords 3 Darklords Rising Source/ResearchFiles/Warlords 2"
python src/modern/warlords2-classic/tests/player_city_dos.py `
  build/classic-native/src/modern/warlords2-classic/Release/warlords2_classic_compare.dll `
  $research "C:/Games/Warlords II Classic" "$research/references/tournament/A14T20S4.SAV"
```

## Heroes and city battle histories

In the WC97 Round A save, end three turns to play side 2 in round 21. With seed 1, `move 5 105 94` sends Roger from Garmisch-P to C. d'Ampezzo. He defeats five defenders, gains two experience points and takes 34 gold. At Garmisch-P, ending the turn with the hero and garrison still in place defeats side 4's seven-unit attack (`step 25 N`), at a cost of four defenders. Moving six units out first (`move ID 90 86` for IDs 5, 11, 26, 27, 32 and 84) leaves four defenders. Side 4 takes the city with three losses and records a victory under its side number.

Seoul shows what happens when a named hero assaults a reinforced city. From the same save, end four turns to reach side 4. Move armies 147 and 43 to (84,69), then end three turns to reach side 2 in round 22. Enter `move 5 84 69`. Roger approaches the four-square city from the south and engages at (84,70). Seed 1 kills eight defenders, awards two experience, transfers 39 gold and records the city ID and Roger's name. Seed 2 kills four defenders before Roger falls. The original writes his death with the city ID and leaves all nine carried items at (84,70). Both sequences continue through side 4's turn.

All three DOS editions call the same two-slot history writer for a city victory when the defender count is at least four and the combined starting rosters contain at least eight units. The replay checks its six 16-bit argument words and name, every army, all item locations, packed hero history and advancement, both players' gold, the city, and the subsequent turn. Two separate replays change only the priorities in a full history record. The victory replaces priority 7 when the two slots hold 2 and 7, and preserves both slots when they hold 1 and 4. Warlords III also records named city victories, with a different defender threshold. Classic's thresholds and event layout come from each Classic executable. [Original executable replays](tests/hero_siege_dos.py) · [Function and address evidence](name-map.tsv) · [Warlords III battle history](https://github.com/GeneralAtrox/warlords-3-darklords-rising-source/blob/3752fc74c82e56526333277f5e3837ada87b5bf2/src/versions/0.10b/War3/Fight.cpp#L926)

```powershell
$research = "C:/Projects/Warlords 3 Darklords Rising Source/ResearchFiles/Warlords 2"
python src/modern/warlords2-classic/tests/hero_siege_dos.py `
  build/classic-native/src/modern/warlords2-classic/Release/warlords2_classic_compare.dll `
  $research "C:/Games/Warlords II Classic" "$research/references/tournament/A14T20S4.SAV"
```

## Defend orders, fortified positions and occupied sites

Use `defend ARMY` to give the existing group at that army's square the defend order. Defending clears the active flag, assigns the special defend group ID, and selects the next available army. The `next` command cycles active groups. It prefers unvisited groups closest to the previous selection, giving groups on the same square lowest priority. On the WC97 Round A save, side 2 has no active army at the start of round 21. On side 4, 116 consecutive selections complete the first pass and start the next one. All three original executables give the same candidates and update the same army flags. [Selection and defend implementation](play.c) · [Warlords III defend-group terminology](https://github.com/GeneralAtrox/warlords-3-darklords-rising-source/blob/3752fc74c82e56526333277f5e3837ada87b5bf2/src/versions/0.10b/War3/select.cpp#L126)

At the start of the defending side's next turn, an army with at least its base movement points can fortify its square. The originals accept terrain classes 1, 4, 5, 7, 8 and 9, or a square with an active road connection in the low five overlay bits. Possession of a fortified square adds one point of defensive strength. An occupied ruin or temple normally adds two. Opposing abilities can cancel these bonuses, and each army's final strength remains capped.

| Repeatable WC97 position | Result in Classic 1.02, 1.02a and 1.11 |
| --- | --- |
| Resume, end four turns, enter `defend 25`, then end seven turns. On side 2 in round 23, enter `move 5 91 87`. | Seven defenders fortify the hill south of Garmisch-P. With seed 1, Roger eliminates the seven and the fortification clears. With seed 2, he falls after killing four and the fortification remains. |
| Resume, end three turns, move Roger with `move 5 88 81`, end, then enter `move 125 88 81`. | Roger holds Langer's Lair with seed 1. Seed 24 defeats him, and leaves his nine carried items at the ruin. |

The executable checks follow both battles through handoff. They compare original roster order and strength, army records, map bits, items and history. Each edition also executes 432 combinations of terrain, road bits, order, movement and ownership. In 1.11, the disassembly lists three of the defend/next calls with addresses in other segments. The call map uses the targets decoded from the original signed relative operands and observed in the replay. [Verified near-call offsets](near-calls.tsv)

Two controlled tutorial cases compare the first and repeated messages' flags for a selected hero on a ruin or next to an enemy city. When no army can be selected, 1.11 guards its tutorial logic. The earlier editions can inspect DOS low memory in that situation, and the portable version omits hints that depend on those reads. The command-line presentation prints the selection and combat outcomes. [Original executable comparisons](tests/fortified_site_dos.py) · [Function addresses, hashes and evidence](name-map.tsv)

```powershell
$research = "C:/Projects/Warlords 3 Darklords Rising Source/ResearchFiles/Warlords 2"
python src/modern/warlords2-classic/tests/fortified_site_dos.py `
  build/classic-native/src/modern/warlords2-classic/Release/warlords2_classic_compare.dll `
  $research "C:/Games/Warlords II Classic" "$research/references/tournament/A14T20S4.SAV"
```

## Army selection at sea

In the WC97 round-20 save, end three turns to reach Roger's side. Enter `select 5`, `route 92 93`, then `moveall`. Roger's flight item carries his seven ground armies over deep water. The party reaches 92,93 with 17 movement points left for Roger in Classic 1.02, 1.02a and 1.11.

* Keep the item and enter `step 5 N`. All eight reach 92,92. They survive the start of their next turn.
* Enter `drop 5 9` while over deep water. The item sinks. Selecting Roger's group again sinks the seven ground armies and clears the selection. Roger survives and can be selected again.
* Drop the item and end four turns without reselecting. The next human turn automatically checks the whole map. The same seven ground armies sink before production and player input.

A separate route exposes an edition difference. From the same starting square, order 91,94 instead. The two 1.02 editions reach it immediately. The 1.11 executable stops before the first step. The terminal and original-executable comparison reproduce both outcomes.

Controlled checks replace two ground armies with a boat and a natural flyer. Both survive the loss of the flight item. The original also protects the hero, skips sinking on shallow water (terrain class 3) and checks an ordinary land square if its map word carries flag `0x8000`. Its whole-map scan visits pool slots from the end down to slot 1. Its single-square scan includes slot 0. These boundaries are tested separately on copies of the tournament state.

The names `w2c_sinkUnsupportedArmies` and `w2c_armyGroupCanFly` describe the original DOS behavior. The same sinking routine is called by group selection and human turn startup in each edition. The comparison exercises both real DOS callers, verifies army releases and map ownership, and checks 32 combinations of group membership, boats and flight items per edition. It supplies mouse coordinates and omits sound, drawing and the message dialog. Warlords III uses similar terms for flyers, heroes who can ride and embarked armies. [Versioned function names and hashes](name-map.tsv) · [Original sea-selection comparisons](tests/sea_selection_dos.py) · [Warlords III group flight code](https://github.com/GeneralAtrox/warlords-3-darklords-rising-source/blob/3752fc74c82e56526333277f5e3837ada87b5bf2/src/versions/0.10b/War3/select.cpp#L836)

```powershell
$research = "C:/Projects/Warlords 3 Darklords Rising Source/ResearchFiles/Warlords 2"
python src/modern/warlords2-classic/tests/sea_selection_dos.py `
  build/classic-native/src/modern/warlords2-classic/Release/warlords2_classic_compare.dll `
  $research "C:/Games/Warlords II Classic" "$research/references/tournament/A14T20S4.SAV"
```

## Joining and splitting armies

On the Windows board, select a stack and open **Group**. Use **Join all armies on this tile** or **Separate all armies on this tile**, or open an individual army's menu to select its group or change its membership. The status line shows how many armies the next move will order. The Windows replay separates three dwarves and moves army 47 to (47,49), leaving armies 77 and 122 on their original tile. [Windows group replay](tests/board_window.py)

The terminal accepts `portraits` after `select ARMY`. It shows the units on that square, their groups and which portraits are selected. Enter `split` to separate every unit and select the first portrait. Enter `toggle ARMY` to add or remove a member. The last selected army stays selected. Enter `portrait ARMY` to select that army's existing group, or `join` to select all armies on the square. The selected leader's existing destination is copied to the other members.

The WC97 round-20 save supplies two examples. After ending three turns to reach Roger, enter `select 5`, `split`, `toggle 11`, then `step 5 W`. Roger and the spiders reach 90,86, leaving the other six defenders at Garmisch-P. With seed 42, taking the south step instead sends the two-army group into a field battle. The attackers lose one member and defeat seven opponents. In the save's starting position, enter `select 47`, `split`, `toggle 47`, `portrait 77`, `join`, then `moveall`. The three dwarves follow their saved route to 47,49.

The comparison executes all four portrait commands and the resulting moves in each original Classic executable. It checks portrait order, group borders, selection pointers, group identifiers in the army records, destinations, casualties, map state and the next side. It supplies the saved world and omits display, sound and mouse effects. The terminal uses the original behavior for sorting and membership. Its deterministic allocator reserves group ID 1 for defending armies. All three DOS games leave the allocation word for ID 1 uninitialized if the current side has no army using that ID. In the same original dwarf session, a toggle can consequently allocate ID 1 and a later join can allocate ID 11. The replay reads that stack word at entry to the original routine and supplies it explicitly to the reconstructed code. Nine controlled cases per edition cover both initial states, an exhausted ID pool, ownership, released army slots and the last allocatable ID.

The descriptive names come from the Classic routines' actions and callers. Warlords III's stack panel contains related routines for sorting portraits, choosing group IDs, toggling membership and applying a group to the game. The Classic 1.11 export splits the portrait sorter into six entries. The observed branches use near jumps inside one 544-byte routine, with one prologue and one far return. The function and call indexes verify those six opcodes and the complete routine hash against the 1.11 executable. [Edition-specific names and hashes](name-map.tsv) · [Six original internal jumps](internal-jumps.tsv) · [Playthrough and allocator comparison](tests/group_orders_dos.py) · [Warlords III stack panel and group allocator](https://github.com/GeneralAtrox/warlords-3-darklords-rising-source/blob/3752fc74c82e56526333277f5e3837ada87b5bf2/src/versions/0.10b/War3/Stack.cpp#L443) · [Warlords III army toggle and application](https://github.com/GeneralAtrox/warlords-3-darklords-rising-source/blob/3752fc74c82e56526333277f5e3837ada87b5bf2/src/versions/0.10b/War3/Stack.cpp#L634)

```powershell
$research = "C:/Projects/Warlords 3 Darklords Rising Source/ResearchFiles/Warlords 2"
python src/modern/warlords2-classic/tests/group_orders_dos.py `
  build/classic-native/src/modern/warlords2-classic/Release/warlords2_classic_compare.dll `
  $research "C:/Games/Warlords II Classic" "$research/references/tournament/A14T20S4.SAV"
```

### Classic board pixels

The board painter loads the installed Classic EGA pictures and palette and draws into a 360 by 360 pixel surface. Classic 1.02 and 1.02a share the last army mask loaded across all nine colours. Classic 1.11 keeps a mask for each colour. The map display supplies the draw order and coordinates.

With the native comparison library built, run these checks against your Classic installation and local research files. The first checks army-stack drawing commands, sprite masks and masked blending. The second replays the DOS raster routines for 62 army positions in the tournament save and an additional board with fog, comparing every byte in all four planes including scan-line padding.

```powershell
$dll = "build/classic-native/src/modern/warlords2-classic/Release/warlords2_classic_compare.dll"
python src/modern/warlords2-classic/tests/board_graphics_dos.py $dll $research "C:/Games/Warlords II Classic"
python src/modern/warlords2-classic/tests/board_frame_dos.py $dll $research "C:/Games/Warlords II Classic" "$research/references/tournament/A14T20S4.SAV"
```

## Human city production

Double-click any corner of an owned city on the Windows board and open **City**. The menu shows the current unit, remaining turns, and the available slots with their scenario-defined unit names, production time, strength, movement and cost. Selecting a slot restarts its production time. Stopping production clears the queue and its vector destination.

The DOS city panel stores its highlighted city and unit separately from the game record. In 1.11 its slot handler at `7312:00c8` calls `7312:00ff`, which uses the original four-slot lookup and writes the unit and countdown. With duplicate unit types it uses the first matching slot's time. The human action preserves outgoing vector orders and has no treasury threshold. The stop callback at `7312:0185` also clears vectoring and both destination coordinates. The ordinary computer production selector has its own gold check. The Windows menu supplies the user interface for these recovered commands.

All three DOS editions ran 72 comparisons each across three slot layouts and four prior selections. The tests compare the highlighted unit, the full 65-byte city record and both adjacent records. Six Windows runs exercised all three available choices and cancellation in Mirea and in the saved city of Sapporo before ending the turn. [Edition names and original addresses](name-map.tsv) · [Original callbacks](tests/city_menu_dos.py) · [Windows city interaction](tests/board_window.py)

### Classic production delivery

Select a producing city and choose **City → Choose delivery destination on map**. Scroll with the arrow keys and click near an owned city or a planted standard. The delivery order follows the closest eligible destination, with cities winning ties. Up to four cities can supply the same destination. Click near the producing city or use **Recruit locally** to clear its route. Press Escape to exit destination selection and keep the existing order.

In 1.11 the city map handler at `7312:028b` calls the nearest destination routine at `8637:0651` and counts existing orders at `7312:0410`. The handler is reached from both the city map dispatcher and the separate vector screen. The Warlords III `prodctyEvent` callback has an analogous modified map click that sets or clears a `ccCityVector` order. The Classic routine also compares each click against the planted standard and enforces the incoming limit itself. [Edition addresses and digests](name-map.tsv) · [Original call graph](../../../research/call-map.tsv) · [Warlords III callback](https://github.com/GeneralAtrox/warlords-3-darklords-rising-source/blob/3752fc74c82e56526333277f5e3837ada87b5bf2/src/versions/0.10b/War3/Prodcty.cpp#L171)

Each original release matched 11 destination lookups and complete city records after the map action, including local cancellation, a planted standard, the four-city limit and a stopped queue. The private Windows board test checks the saved Sapporo-to-The Couch order, cancellation and local recruitment on all three editions. The recruitment comparison checks subsequent dispatch and arrival for both city and standard deliveries. [Original map input](tests/delivery_dos.py) · [Windows board test](tests/board_window.py) · [Recruitment comparison](tests/recruitment_dos.py)

## Temple blessings

Select an army or stack on a temple tile and choose **Orders → Bless at temple**. The selected leader must have movement points remaining. Each of the first four temples can bless an army once. A blessing gives one strength point up to nine, plus one experience point up to 60 for a hero. The army keeps its movement points. The status line reports how many armies received a blessing.

In 1.11 the site dispatcher at `6773:0000` calls the blessing at `6773:0908` for a stack without a hero. With a hero it checks the tile flag and opens the temple dialog, whose confirmation callback at `4ad2:0132` calls the same blessing. Warlords III retains the strength and hero-experience effects in `msgBless`, identified at RVA `000e97e0` in `war3.pdb`. [Classic edition addresses](name-map.tsv) · [DOS confirmation callers](../../../research/callers.tsv) · [Warlords III blessing](https://github.com/GeneralAtrox/warlords-3-darklords-rising-source/blob/3752fc74c82e56526333277f5e3837ada87b5bf2/src/versions/0.10b/War3/Medal.cpp#L326)

The original comparison ran 26 cases per edition through the temple dispatcher and, where applicable, the hero confirmation callback. It checked single armies and groups, all four temple bits, stopped and flagged entries, repeat visits, and the capped hero record. The Windows replay uses a temporary copy of the WC97 save with the WarBOT Temple garrison's blessing flag cleared and verifies that a repeat visit grants nothing further. [Original temple comparison](tests/temple_dos.py) · [Windows temple replay](tests/board_window.py)

### Temple quests

With quests enabled, bring a hero with movement remaining to a temple and choose **Orders → Request a temple quest**. Use **Current quest** to see the objective, progress, and the reward after completion. Only one quest can be active per side. Run `W2START` with `--quests` to enable the same scenario option that hides unrevealed rich sites.

The original temple dispatcher checks the option, active quest record, and selected hero before enabling the request. The request can assign a missing item, enemy hero or magical army, an enemy casualty count, an occupation or raze target, or a gold goal. Battles, city actions, item acquisition and the next turn update the hero's quest. On success the game awards allies, an item, gold, or the location of a hidden site and gives the hero ten experience points.

The comparison matches 108 assignments, four request-button states, 115 reward selections, all four awards, and 17 completion cases in each of Classic 1.02, 1.02a, and 1.11. It checks exact RNG state, quest records, map and history changes, army allocation and hero experience. The Windows replay opens the temple with a hero, requests and reviews the objective, then completes a saved item quest by picking up its target through the Hero menu. [Original quest routines](tests/quest_dos.py) · [Windows quest replay](tests/board_window.py) · [Names and edition evidence](name-map.tsv)

### Searching ruins

Select a hero or a stack with a hero on a ruin tile and press **Z** or choose **Orders → Search ruin**. The selected army needs movement remaining. A successful search can expose an item, add gold, or recruit allies. Take an exposed item from the Hero menu. A guardian can kill the hero and leave the ruin available for another attempt. The guardian check counts all armies on the tile and uses the hero's strength and carried items.

The original Z shortcut calls the site-search overlay in all three Classic editions. In 1.11 the dispatcher at `6773:0000` calls the ruin routine at `6773:01ab` and its guardian decision at `6773:0814`. A computer hero searches on arrival through the counterpart of `5c85:154f`. The analogous Warlords III routines are `doSearch`, `msgApplyRuinResults`, and `aiSearch`. [Classic edition addresses](name-map.tsv) · [Original caller map](../../../research/call-map.tsv) · [Warlords III search](https://github.com/GeneralAtrox/warlords-3-darklords-rising-source/blob/3752fc74c82e56526333277f5e3837ada87b5bf2/src/versions/0.10b/War3/Search.cpp#L290)

The comparison runs 16 original cases per edition through the Z shortcut and the computer arrival callback. It checks the map, army pool, items, treasury, history, hero records, random state, and the scouting orders assigned to slow allies on a hidden map. The Windows replay uncovers a saved quest item by searching a ruin and completes the quest by taking the item. [Original ruin comparison](tests/ruin_dos.py) · [Windows board replay](tests/board_window.py)

### Computer ruin orders

The computer hero phase rechecks existing search orders and rules out previously searched or claimed sites when assigning a new destination. Early Classic versions allow nearby ordinary sites and a wider range for rich sites. Classic 1.11 changes those distances and can shorten them further according to its campaign settings. The original goal chooser in 1.11 also adds 20 to the temple and site rolls. The issued order selects eligible members of the hero's party and runs the standard march. When a ruin supplies eligible allies on a hidden map, the arrival routine issues scouting orders. Scouts rank nearby unexplored terrain, use known roads and terrain preferences, and reveal a wider area when flying. [Original callers and editions](name-map.tsv) · [Warlords III hero routing](https://github.com/GeneralAtrox/warlords-3-darklords-rising-source/blob/3752fc74c82e56526333277f5e3837ada87b5bf2/src/versions/0.10b/War3/aigrade1.cpp#L159)

The original comparisons validate 96 eligibility checks, 12 candidate scans, 48 goal choices, four issued orders, 12 frontier scans and 12 reveal steps per edition. The native play test starts with an unassigned hero and checks search, recruitment, scout movement and newly revealed tiles. [Original and native checks](tests/computer_ruins_dos.py)

### Later scouting turns and city assault orders

The hidden-map search phase resumes existing orders on later turns. Heroes move first, regular scouts follow in descending army order, and the phase refreshes the number of flying and ground scouts. City-defense priorities can interrupt a hero's scouting order.

Heroes rank enemy cities by distance, existing orders and simulated combat odds. Scouts reinstate their exploration order before considering a nearby assault, including after a temple visit. They keep scouting if the estimate is too low and march on the city if diplomacy and the odds allow it. The original march either redirects the army or resolves the siege at the encountered city. [Original callers and editions](name-map.tsv)

Across Classic 1.02, 1.02a and 1.11, the original scouting phase matches the army records, map visibility, scout counts and random state in twelve cases per edition. The comparison covers temple blessings for ordinary scouts and heroes, prior blessings, a partial approach and an interrupted approach after embarkation. A temple visit clears the temporary destination and order while leaving the scout eligible to explore. Two fixtures each advance through consecutive moving turns. The comparison also checks eight combat estimates, eight hero city choices and eight scout assault decisions per edition. [Original scouting and assault comparison](tests/scout_turn_dos.py)

### Computer sieges and conquest

The computer resolves occupied-city battles during its march on both visible and hidden maps. At contact it considers the defender's diplomatic stance and simulates combat before deciding whether to commit. The fallback search covers 15 squares around the army. It uses the cheapest approach for travel cost and simulates the encounter at the city square. An alternative destination changes the surviving party's city order and the same march continues. The Sorcery round-eleven comparison reaches this decision at Moonlight in 1.02 and 1.02a. Victory transfers the city, part of the defender's treasury and all four map squares, cancels incoming production and reveals the city footprint under fog.

An early capture from a human can lead to occupation, sacking or razing according to the computer's campaign settings, nearby allies and the value of the city's production. The 1.11 rules also account for whether razing is enabled. If a siege starts a war, the port records the original event priority and factions and leaves the event name empty. The original reads an unspecified string for that event.

The original executable comparison replays eight orders per edition. It covers victory and defeat with and without fog, a rerouted assault, a truce broken at contact, sacking and razing. It compares the complete army pool and map, visibility, city records, treasuries, casualty totals, diplomacy, history and random state through the end of the march. [Original computer siege comparison](tests/computer_siege_dos.py) · [Function and caller evidence](name-map.tsv)

### Standing orders after a capture

The two computer movement passes reconsider expeditions headed toward a city their side has already taken. They check neighbouring neutrals near the army first, then the old destination's neighbours. The nearest eligible visible city wins. Against stronger neutrals the group needs estimated combat odds of at least 75 percent. If no neutral qualifies, the group can resume exploring in an early hidden game or continue into the friendly city.

The Tutorial replay follows the original capture of Dragonwood, then gives army 5 a standing order to the captured city. In all three editions, the army turns toward Zekond. The replay compares ten complete turns through the human handoffs, including the route, all armies and cities, strategy records, economy, diplomacy, casualty totals, viewport and random state. [Original computer-turn comparison](tests/post_capture_turn_dos.py) · [Function and caller evidence](name-map.tsv)

### Stranded computer armies

After the first movement pass, the computer directs idle armies outside cities to a reachable refuge. It can disband a weak ground unit or a company that cannot reach an eligible city. Otherwise it forms a group from the units with movement left and issues a standard city order. The last rescue pass reconsiders stranded units with extra movement before production.

Classic 1.02 clears an order to a ruined city on the first pass when the army has exactly two points above its base movement. The later editions do so whenever the army still has its base movement. The last pass requires exactly two extra points in 1.02 and at least two in 1.02a and 1.11.

Seven original cases per edition compare disbanding a weak unit, returning a group, failing to find refuge, reacting to a ruined destination with and without bonus movement, and retrying with two or more extra points. The replay compares every army record, map tile, strategy record and random state. [Original rescue comparisons](tests/rescue_dos.py) · [Function and caller evidence](name-map.tsv)

### Opportunistic garrison attacks

After the second movement pass, eligible garrisons assess nearby neutral cities and cities held by an enemy at war. The computer compares estimated travel turns and uses combat odds to break a tie. A small party stays home if it has zero estimated odds against a close threat. If the treasury holds fewer than 40 gold and upkeep exceeds income, the attack threshold falls from 85 to 65 percent.

Nine original cases per edition cover undersized parties, defense orders, rallying garrisons, travel time, an undiscovered destination, a threat veto, the treasury threshold, and a march that captures Dragonwood. The comparison checks army records, the map, casualties, computer strategy and random state. The capture also compares ownership, production and treasuries. [Original garrison attack comparisons](tests/quick_attack_dos.py) · [Function and caller evidence](name-map.tsv)

### City planning under fog

After movement and opportunistic attacks, the computer refreshes the cities it has discovered. A visible tile one square outside a city's footprint is enough to mark the city seen. A city waiting for a neutral destination can then start planning an expedition as soon as an eligible neighbouring neutral city is known. The subsequent production review can return a city to waiting if its eligible neighbours are all still hidden.

The original comparison runs 11 cases per edition through the discovery pass and production review. It checks visibility at and beyond the boundary, terrain markers, known alternatives, enemy and reserved cities, the distance cutoff and the visible-map gate. Strategy records, visibility, armies and random state are compared. [Original hidden-city comparison](tests/hidden_city_dos.py) · [Function and caller evidence](name-map.tsv)

### Assault suppliers, rally cities and marching parties

The early computer assault review sets a production strength floor and assigns eligible cities to supply ongoing plans. With more plans active it reserves sources of flying, fast and mobile units in that order. The remaining suppliers and their production slots determine each plan's minimum movement requirement. The review clears old rally roles and assigns them to the current plan targets.

The assault controller checks whether a plan still has enemy cities to target and finds another rally when the current one is lost or shared by two plans. Parties already on the march can attack nearby field armies. At the rally, the computer weighs combat odds, distance and strategic priority before sending a party. After a capture it can move the rally, call up reinforcements, or apply the plan's pillage, sack or raze policy. Classic 1.11 changes the loot and razing thresholds.

Seven supplier and 14 assault scenarios on each original Classic edition compare strategy and random state. The assault replay also compares armies, the map, casualties, ownership and the treasury through the original dispatcher, a contested capture, a field detour, reinforcements and each city treatment. [Original supplier comparisons](tests/assault_supply_dos.py) · [Original assault comparisons](tests/assault_party_dos.py) · [Function and caller evidence](name-map.tsv)

### Starting a new assault

After movement and discovery, the computer can fill the first open plan slot when enough cities can support a new assault. It ranks rivals by recent conflict, political scores, territory and diplomacy. It then chooses a rally city and up to six objectives using the city links. When the graph has no route to a known enemy stronghold, it can choose the nearest eligible rally by map distance. It proposes war and releases the rally from any older plan's supplier list before production assigns the new deliveries.

Fifteen original cases per edition compare the planning gates, diplomacy restrictions, route costs, rally fallback, supplier reassignment and city treatment policy. A controlled Tutorial front compares two full turns in each edition through the human handoffs. Skullcrag starts supplying the new rally at Dragonwood, and a unit enters transit on the second turn. [Original planning and handoff comparisons](tests/assault_plan_dos.py) · [Function and caller evidence](name-map.tsv)
