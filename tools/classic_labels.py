"""Read the pinned community function labels for Classic 1.02."""
from hashlib import sha256
import re


LABEL_HASH = "dba564ccf68bcbffc99b9bcedecdd55e49816e41ea727636571920978bb5b3dd"


def hand_labels(research):
    source = research / "Warlords 2/references/jstrand-classic/tools/ghidra/war2_labels.txt"
    raw = source.read_bytes()
    if sha256(raw).hexdigest() != LABEL_HASH:
        raise ValueError("Unexpected version of the Classic 1.02 hand labels")
    labels = {}
    for number, line in enumerate(raw.decode("utf-8").splitlines(), 1):
        parsed = re.match(r"^([\da-fA-F]{4}):([\da-fA-F]{4})\s+func\s+([\w.]+)", line)
        if parsed:
            segment, ip, label = parsed.groups()
            address = f"{int(segment, 16) + 0x1000:04x}:{ip.lower()}"
            labels[address] = (label, number)
    return labels
