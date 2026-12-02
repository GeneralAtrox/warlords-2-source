# DOS research indexes

Each address is a segmented Ghidra address in the corresponding edition's analysis image, loaded at segment 1000h. Two editions can use the same address for different functions. Use the edition column and original executable hash when examining a listing.

| Index | Contents |
| --- | --- |
| [Editions](editions.tsv) | Identity and research location of the original binaries |
| [Coverage](coverage.tsv) | Indexed, compiled and remaining function entries by edition, plus the number of unported direct callers of the reconstructed routines |
| [Functions](functions.tsv) | Every indexed entry with its original listing label, available naming evidence and C name where reconstructed |
| [Compiler symbol matches](donor-symbols.tsv) | 831 edition-specific identifications from 115 original Borland symbol names, with complete function hashes and file offsets in at least two shipping companion programs per match |
| [Classic edition matches](classic-edition-matches.tsv) | Complete instruction and direct-callee matches for 179 functions in 1.02a and 176 in 1.11, compared with Classic 1.02. Each row gives both file offsets, both hashes and the names of known functions from the 1.02 community listing. |
| [Calls](calls.tsv) | Calls from the analysis export, including unresolved sites where the export records them |
| [Calls within the compiled modules](call-map.tsv) | Direct calls between reconstructed routines |
| [Callers still to reconstruct](callers.tsv) | Unported game routines that call a recovered function |

A generated address label or a name from a community listing is a starting point for investigation. The per-module name maps record which names were verified through symbols, Warlords III source, runtime behavior or original instructions. A blank compiled-name column means that entry has no corresponding reconstructed C function in this build. Function-entry counts are per edition and include repeated code.

To check the maps, run `python tools/verify_maps.py PATH_TO_ResearchFiles` from the checkout with the archived executables and per-release Ghidra exports available. Add `--write` to regenerate the tables after reviewing a source change.

The Classic projects were cross-checked against the published 1.02 listings and hand labels. [Classic reference](https://github.com/jstrand/warlords2-remake/tree/4854c266ac6b20ad725c7494a11affb3cf52ca12)

The six Deluxe exports identify 37,291 caller/target pairs including the separately verified checksum calls. The current map locates 56,468 individual call instructions. A caller can invoke the same routine from several places. For 532 pairs the exact instruction is still unresolved and the site column remains blank. Indirect calls with unknown targets are outside these counts. [Call map](calls.tsv) · [Original file offsets and instruction bytes](deluxe-call-sites.tsv)

To reproduce the locations, install Python Capstone 5 and run `python tools/trace_deluxe_calls.py PATH_TO_ResearchFiles`. The tracer rebuilds each game's overlays from the original executable and verifies the result against the archived analysis image. It follows branches from indexed entries and compares the call instruction with the bytes at the original file offset. For a far call through an overlay it also checks the relocated destination. Each location must correspond to a caller/target pair in the export. The main verifier independently decodes each recorded destination and checks the input offsets and bytes. For example, the recovered calls at offsets 11 and 23 of the SAGE dice initializer lead to the clock reader and random-seed setter in all six games. The first-turn test also executes those calls. [Tracer](../tools/trace_deluxe_calls.py) · [Execution check](../src/modern/warlords2-deluxe/verify_first_turn.py)

To reproduce the symbol matches, install Python Capstone 5 and run `python tools/match_donor_symbols.py PATH_TO_ResearchFiles`. This reads the original TDINFO records, checks each donor executable hash, follows every branch in a contiguous function through its returns, and requires a unique game entry and agreement on the name across donors. In 789 matches the entire routine is byte-identical. In the other 42, only direct-call address operands change and each called routine had already been independently identified. The symbol table gives the donor and game file offsets for review.

Run `python tools/match_classic_editions.py PATH_TO_ResearchFiles` to reproduce the Classic comparison. Its first pass matches complete functions with no calls. Subsequent passes accept a caller once each direct call points to the previously matched function in the other executable. Each instruction signature must be unique among the eligible indexed functions in both editions. Indirect calls and ambiguous signatures are excluded. The table identifies matching code and direct callees. The state of the global data used by that code can still differ across editions. For 201 rows the table also gives the line of the community hand label. Original compiler symbols, when available, have priority in the function index. [Pinned Classic 1.02 hand labels](https://github.com/jstrand/warlords2-remake/blob/4854c266ac6b20ad725c7494a11affb3cf52ca12/tools/ghidra/war2_labels.txt)
