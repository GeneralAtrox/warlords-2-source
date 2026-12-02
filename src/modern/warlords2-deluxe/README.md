# Warlords II Deluxe DOS

This C99 library builds seven movement, checksum and palette routines from Deluxe 2.2, 2.2.3, 2.2.4, the 2.2.4 fast-PC build, the 2.2.5 demo and 2.2.6. The seven routines share behavior across these editions. The native interfaces represent DOS far pointers, file reads and palette services explicitly. [Header](deluxe.h) · [Implementation](deluxe.c)

| Functions | How the names were identified | Behavior reproduced |
| --- | --- | --- |
| `lordsDirection`, `lordsCurmv0`, `lordsDistance` | The same three functions in the donated Warlords III movement source have matching direction results, step tables and distance calculation. The Warlords II spellings are inferred. | Eight compass directions and the same-tile value 255. Steps commit both coordinates after the edge tests. Deluxe checks equality at 112 and 156, so an already out-of-range coordinate can pass. Distance uses wrapped 16-bit differences, floating-point squares and a truncated return in the low 16 bits. |
| `xDataCRC32`, `xHandleCRC32` | Borland debug records in `W2GEO.EXE` give these names. The complete 121-byte and 89-byte routines occur once in that companion program and once in every game executable. | The checksum XORs complete little-endian 32-bit words. One to three trailing bytes in each block have no effect. Memory input advances in 512-byte blocks. Stream input processes each successful read separately and requests up to 256 bytes. |
| `xorChecksumWords` | This descriptive name comes from the 80-byte routine called directly by both named checksum entry points. | The routine updates the supplied accumulator and returns the same 32 bits, including the original value when there are fewer than four bytes. The C interface returns that value to its callers. |
| `xFadePortionToColor` | The complete 202-byte routine matches the `_xFadePortionToColor` debug symbol in the companion program. | The routine reads a range of palette entries, averages each RGB triple, scales the three channels by the tint divided by 63 and sends the same range to the transition driver. The original signed bytes, 16-bit products and integer division determine the rounding. |

The `w2d_` prefix distinguishes the native functions from the other editions at link time. The [name map](name-map.tsv) records the Ghidra address, original file offset, length, SHA-256, naming evidence and behavior check for each of the 42 function/edition pairs. These addresses use the local Ghidra project's load segment of `1000h`. [Warlords III movement source](https://github.com/GeneralAtrox/warlords-3-darklords-rising-source/blob/3752fc74c82e56526333277f5e3837ada87b5bf2/src/versions/0.10b/War3/newmv.cpp)

## Running the comparisons

The normal CTest target `warlords2_deluxe_core` runs compiled fixtures using synthetic input. The second check loads a native build of `warlords2_deluxe_probe` and exercises the archived DOS executables with Python and Unicorn 2.1.4. It requires the six original DOS executables, the W2GEO donor and its symbol table, and the per-edition research exports under `ResearchFiles/Warlords 2`. For an existing native Release build on Windows, run the following from the repository root, substituting its probe DLL path.

```powershell
python src/modern/warlords2-deluxe/verify_originals.py path/to/warlords2_deluxe_probe.dll
```

The verifier checks both the original executable hash and the overlay-expanded analysis image hash. The latter resolves the Borland overlays and translates the compiler's floating-point interrupt encodings to x87 instructions. Both original math callees run in the CPU emulator. File reads, palette reads and palette submissions use controlled callbacks so the C and DOS programs get identical inputs. The movement and checksum computations execute in full. The ranges passed to the palette driver and the resulting RGB bytes are compared independently. [Comparison program](verify_originals.py)

| Comparison in each edition | Cases |
| --- | ---: |
| Directions and distances across all combinations of five signed coordinate values | 1,250 |
| Step result and both output coordinates, including map edges, wrapping and a no-move key | 81 |
| Memory checksums, accumulator updates, stream reads, partial words and segment wrap | 29 |
| Palette ranges, call order and colors, including all 256 entries in a single call | 5 |
| **Total per edition** | **1,365** |

All 8,190 comparisons passed across the six verified executables. The source covers direction keys 0 through 8, nonnegative memory lengths, successful reads and EOF, and valid VGA palette spans. For keys above 8 the native entry point returns failure and preserves both coordinates. The asset-free checks cover this native extension. The DOS file manager, palette hardware driver and gameplay loop remain outside this library.
