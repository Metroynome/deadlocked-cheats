"""Build a manifest for relocating compiled Sarathos Puma test routines."""
import json
import struct
import sys
from pathlib import Path

image = Path(sys.argv[1]).read_bytes()
payload = bytearray(Path(sys.argv[2]).read_bytes())
refs = json.loads(Path(__file__).with_name("retail-leaves.json").read_text())
base, = struct.unpack_from("<I", image, 24)  # Linker entry is the payload start.
if base != 0x000a0000 or not payload or len(payload) > 0x10000:
	raise SystemExit("Unexpected payload address or size")
shoff, = struct.unpack_from("<I", image, 32)
shsize, shnum = struct.unpack_from("<HH", image, 46)
sections = [struct.unpack_from("<10I", image, shoff + n * shsize) for n in range(shnum)]
for _, kind, flags, addr, off, size, *_ in sections:
	if size and flags & 2:
		if addr < base or addr + size > base + 0x10000:
			raise SystemExit("Payload section is outside the reserved range")
		if kind == 8:
			if addr < base + len(payload):
				raise SystemExit("Uninitialized state overlaps payload bytes")
			payload.extend(bytes(addr + size - base - len(payload)))
			continue
		if payload[addr - base:addr - base + size] != image[off:off + size]:
			raise SystemExit("Payload section does not agree with the linked ELF")

symbols = {}
for section in sections:
	if section[1] != 2:
		continue
	strtab = sections[section[6]]
	strings = image[strtab[4]:strtab[4] + strtab[5]]
	for off in range(section[4], section[4] + section[5], section[9]):
		name, address, size, info, _, index = struct.unpack_from("<IIIBBH", image, off)
		if info & 15 == 2 and index and size:
			symbols[strings[name:strings.index(0, name)].decode()] = (address, size)
hooks = []
for name, ref in refs.items():
	source = int(ref["address"], 16)
	target, size = symbols[name]
	if not (base <= target and target + size <= base + len(payload)) or (source | target) & 3:
		raise SystemExit(f"Invalid hook {name}")
	if ((source + 4) ^ target) & 0xf0000000:
		raise SystemExit(f"Jump out of range for {name}")
	original = bytes(ref["data"])
	if len(original) < 8:
		raise SystemExit(f"Short entry {name}")
	hooks.append(dict(name=name, address=source, original=original[:8].hex(),
		entry=struct.pack("<II", 0x08000000 | (target >> 2), 0).hex(),
		target=target))
hooks.sort(key=lambda hook: hook["address"])
if any(a["address"] + 8 > b["address"] for a, b in zip(hooks, hooks[1:])):
	raise SystemExit("Overlapping hook slots")
Path(sys.argv[3]).write_text(json.dumps(dict(base=base, payload=payload.hex(), hooks=hooks), indent=2) + "\n")
