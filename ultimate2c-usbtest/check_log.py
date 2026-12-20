"""Compare v0.8 EGC events with same-port raw reports in a dual Wii log."""
import re
import sys

lines = open(sys.argv[1], encoding="utf-8").read().splitlines()
state = [0, 0]
counts = [0, 0]
peak = [0, 0]
overlap = 0
previous = 0
for index, line in enumerate(lines):
    match = re.fullmatch(r"\s*(\d+) USB([12]) EGC #\d+ buttons=(\w+) axes=(.*)", line)
    if not match:
        continue
    stamp, slot, buttons, axes = match.groups()
    raw = lines[index+1].split()
    assert raw[:3] == [stamp, "USB"+slot, "change"], line
    p = bytes.fromhex("".join(raw[3:]))
    assert len(p) == 10 and p[0] == 1
    mask = int.from_bytes(p[1:3], "little")
    # HID bit order from the 0.7 guide, mapped to EGC enum indices.
    mapping = [0, 1, 19, 2, 3, 18, 9, 10, 17, 16, 4, 6, 5, 7, 8]
    expected = sum(1 << j for k, j in enumerate(mapping) if mask & (1 << k))
    for j, direction in zip([11, 14, 12, 13], [0, 2, 4, 6]):
        if p[3] < 8 and (p[3] - direction) % 8 in (0, 1, 7):
            expected |= 1 << j
    sticks = [0 if v in (127, 128) else (255-v if j%2 else v)*257-32768
              for j, v in enumerate(p[4:8])]
    assert expected == int(buttons, 16) and sticks == list(map(int, axes.split(","))), line
    if all(state):
        overlap += int(stamp) - previous
    previous = int(stamp)
    i = int(slot)-1
    state[i] = expected
    peak[i] = max(peak[i], expected.bit_count())
    counts[i] += 1
assert all(counts) and overlap > 0
print("Matched events", counts, "peak button counts", peak, "overlap ms", overlap)
