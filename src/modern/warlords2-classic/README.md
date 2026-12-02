# Warlords II Classic path cache

The C library reconstructs the resident movement cache used in DOS Classic 1.02, 1.02a and 1.11. It can store a route, find a suffix starting at a particular tile, and replay movement steps within the Classic map bounds. [Public C API](path_cache.h) · [Function name map](name-map.tsv)

| Operation | Reconstructed behavior |
| --- | --- |
| `w2c_clearStore`, `w2c_clearStorePaths` | Clear one 214-byte entry or all 20 entries when movement memory is available. |
| `w2c_lordsCurmv0`, `w2c_onStorePath` | Walk the original nine-entry direction tables. Values 0–7 step clockwise from north, 8 leaves the point in place, and 255 ends a stored route. A stored terminator is tested before checking the tile, which matters at the destination. |
| `w2c_checkThisStore`, `w2c_checkStore` | Match destination, status and bonus, copy the remaining path bytes and refresh the entry count to two. A full lookup tries slots 1–19 in order. A single-slot lookup tries slot zero. |
| `w2c_setStorePath` | Write slot zero, take the first unused slot, or replace the first shortest route when the proposed distance is strictly greater. Occupied entries preceding an empty slot are still measured. |

The caller owns the cache and move buffers. The original used DOS memory handles and far pointers. The API takes the move’s 200 path bytes inline and preserves the DOS cache record layout. Caller-provided coordinates and slot numbers should describe a valid Classic game state. The movement-step API rejects direction indices outside 0–8. The original indexed adjacent memory for invalid inputs. Its upper-edge checks use equality with 112 and 156. The native code retains those exact comparisons.

Classic calls the map-distance service indirectly. Supply the active service to `w2c_setStorePath` whenever a full search can visit an occupied slot. It receives the stored destination first, followed by the stored origin. The renderer and the `andTrackIt` debug display are outside this library.

## Evidence

The seven function names are inferred from matching Warlords III source. The name map records the segmented Ghidra address at load segment 0x1000, original file offset, SHA-256 of the function body, Warlords III source location and behavior checked for each edition. The lookup label is from the published 1.02 export or the local 1.02a/1.11 function index. Some local labels already carry the donated source spelling. [Movement cache source](https://github.com/GeneralAtrox/warlords-3-darklords-rising-source/blob/3752fc74c82e56526333277f5e3837ada87b5bf2/src/versions/0.10b/War3/newmv.cpp) · [Movement structures](https://github.com/GeneralAtrox/warlords-3-darklords-rising-source/blob/3752fc74c82e56526333277f5e3837ada87b5bf2/src/versions/0.10b/War3/newmv.h) · [Movement step source](https://github.com/GeneralAtrox/warlords-3-darklords-rising-source/blob/3752fc74c82e56526333277f5e3837ada87b5bf2/src/versions/0.10b/War3/Aiutil.cpp)

The ordinary CTest uses synthetic paths. For the separate executable comparison, build the native shared target and run the following from the repository root. The example uses a Windows x64 Release build, Python with Unicorn 2.x, and the local research collection.

```powershell
cmake -S . -B build/early-warlords-native
cmake --build build/early-warlords-native --config Release --target warlords2_classic_compare
python src/modern/warlords2-classic/tests/compare_dos.py `
  build/early-warlords-native/src/modern/warlords2-classic/Release/warlords2_classic_compare.dll `
  "ResearchFiles/Warlords 2/references/local-builds"
```

The comparison checks the input digest, executes each original entry in a 16-bit CPU emulator, and calls the compiled library on the same inputs. It supplies the DOS memory lock/unlock services and a deterministic callback through the original map-distance dispatch vector. All cache decisions and step arithmetic execute from the selected game binary. Each edition passed 262 cases covering the entire cache and path buffers, guard bytes, return values and callback arguments. [Executable comparison](tests/compare_dos.py) · [Asset-free CTest](tests/path_cache_test.c)
