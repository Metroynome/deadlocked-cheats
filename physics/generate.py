"""Resolve independent vehicle modules and generate the Sarathos MP PNACH."""
import argparse
import json
from pathlib import Path
import struct

parser = argparse.ArgumentParser()
parser.add_argument("selections", type=Path)
parser.add_argument("output", type=Path)
args = parser.parse_args()
config = json.loads(Path(__file__).with_name("profiles.json").read_text())
profiles = config["profiles"]
receivers = config["receivers"]
lines = ["// Sarathos MP (NTSC-U) vehicle physics test"]
seen = set()
used_sites = set()

slots = ("driving", "acceleration", "body_physics", "angular_dynamics", "handling",
	"primary_shot", "passenger_shot")
expected = {(receiver, slot) for receiver in receivers for slot in slots}
selections = []
for row in args.selections.read_text().splitlines():
	if not row.strip():
		continue
	parts = row.split()
	if len(parts) != 3:
		raise SystemExit(f"Invalid module selection: {row}")
	receiver, slot, donor = parts
	key = receiver, slot
	if key in seen or key not in expected:
		raise SystemExit(f"Invalid or repeated module selection: {row}")
	seen.add(key)
	if slot in ("driving", "acceleration"):
		if donor != "STOCK" and donor not in profiles:
			raise SystemExit(f"Unknown {slot} profile: {receiver} <- {donor}")
	elif donor != "STOCK" and f"{receiver}.{slot}.{donor}" not in config["verified_adapters"]:
		reason = config["pending_modules"].get(slot, {}).get(donor, "No verified adapter is registered.")
		raise SystemExit(f"{receiver}.{slot} <- {donor} is unavailable. {reason}")
	selections.append((receiver, slot, donor))

if seen != expected:
	raise SystemExit("An expected vehicle module selection is missing")

for receiver, slot, donor in selections:
	if donor == "STOCK" or (slot in ("driving", "acceleration") and donor == receiver):
		continue
	writes = []
	if slot in ("driving", "acceleration"):
		target = receivers[receiver]
		label = f"{receiver.title()} with {donor.title()} {slot} tuning"
		sites = target["sites"] if slot == "driving" else target["acceleration_sites"]
		for site in sites:
			if slot == "driving":
				value = profiles[donor][site["speed"]] * site.get("scale", 1) / site.get("divisor", 1)
			else:
				bits = int(profiles[donor]["acceleration"][site["rate"]], 0)
				value, = struct.unpack("<f", struct.pack("<I", bits))
			bits, = struct.unpack("<I", struct.pack("<f", value))
			address = int(site["address"], 0)
			writes.append((address, 0x3c010000 | (bits >> 16)))
			if site["format"] == "lui_ori":
				writes.append((address + 4, 0x34210000 | (bits & 0xffff)))
			elif site["format"] != "lui" or bits & 0xffff:
				raise SystemExit(f"{donor} cannot be represented at {address:#010x}")
	else:
		target = config["verified_adapters"][f"{receiver}.{slot}.{donor}"]
		label = f"{receiver.title()} {slot}: {donor}"
		entries = target["writes"]
		if "base_profile" in target:
			base = config["verified_adapters"][f"{receiver}.{slot}.{target['base_profile']}"]
			entries = base["writes"] + entries
		writes = [(int(entry["address"], 0), int(entry["word"], 0))
			for entry in entries]
	slot_address = int(target["slot"], 0)
	callback = int(target["callback"], 0)
	addresses = {address for address, _ in writes}
	if len(addresses) != len(writes) or slot_address & 3:
		raise SystemExit(f"Duplicate patch sites or misaligned guard for {receiver}.{slot}")
	if not writes or len(writes) > 254 or any(
		address in used_sites or address & 3 or not 0 <= address < 0x02000000
		or not 0 <= word <= 0xffffffff for address, word in writes):
		raise SystemExit(f"Invalid or overlapping writes for {receiver}")
	used_sites.update(address for address, _ in writes)
	lines.append(f"// {label}")
	lines.append(f"patch=1,EE,E0{len(writes) + 1:02X}{callback & 0xffff:04X},extended,{slot_address:08X}")
	lines.append(f"patch=1,EE,E0{len(writes):02X}{callback >> 16:04X},extended,{slot_address + 2:08X}")
	lines.extend(f"patch=1,EE,2{address:07X},extended,{word:08X}" for address, word in writes)

args.output.write_text("\n".join(lines) + "\n")
