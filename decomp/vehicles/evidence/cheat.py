"""Emit a Sarathos MP PCSX2 patch for the recovered exit-height callback."""
import json
import struct
import sys
from pathlib import Path

from elf_functions import functions

name = "pumaGetExitGroundHeight"
reference = json.loads(Path(__file__).with_name("retail-leaves.json").read_text())[name]
address = int(reference["address"], 16)
original = bytes(reference["data"])
body = functions(sys.argv[1])[name]
if len(body) != len(original) or len(body) % 4:
	raise SystemExit("Compiled function does not fit the retail slot")
if body[-8:-4] != bytes.fromhex("0800e003"):
	raise SystemExit("Expected a leaf ending in jr ra and its delay slot")
# The expected compiler output contains only local register/FPU operations.
for word, in struct.iter_unpack("<I", body):
	if word >> 26 not in (0, 0x0f, 0x11, 0x31) or (word >> 26 == 0 and word != 0x03e00008):
		raise SystemExit("Unexpected instruction in exit-height replacement")

words = list(struct.iter_unpack("<I", body))
# Gate the writes on both halves of the Puma interface's exit-height pointer.
slot = 0x003867bc
lines = [
	"// Sarathos MP (NTSC-U), Puma exit ground height C replacement",
	f"patch=1,EE,E0{len(words) + 1:02X}{address & 0xffff:04X},extended,{slot:08X}",
	f"patch=1,EE,E0{len(words):02X}{address >> 16:04X},extended,{slot + 2:08X}",
]
lines.extend(f"patch=1,EE,2{address + 4 * i:07X},extended,{word:08X}" for i, (word,) in enumerate(words))
Path(sys.argv[2]).write_text("\n".join(lines) + "\n")
