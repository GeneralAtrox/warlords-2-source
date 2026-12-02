# Behavior-preserving changes

| Reconstructed routine | Change and proof | Original comparison |
| --- | --- | --- |
| Classic route costing | End a budget-only calculation as soon as the running cost exceeds the movement allowance. The remaining step costs are nonnegative, their bounded total fits the signed DOS word, and this path writes no per-step results. When costs are requested the full walk still runs. | All three Classic releases. The test compares return values, memory and callback order. [Classic movement](../src/modern/warlords2-classic/README.md) · [DOS checks](../src/modern/warlords2-classic/tests/gameplay_dos.py) |
| Deluxe palette tinting | When all three tint values are zero, every multiplication and division produces zero. Clear exactly the selected RGB triplets and preserve the original palette-read and fade-submit callbacks, their order and their ranges. | All six Deluxe builds. The test compares the callback events and resulting bytes. [Deluxe palette checks](../src/modern/warlords2-deluxe/verify_originals.py) |
