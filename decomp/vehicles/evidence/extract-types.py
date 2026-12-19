from pathlib import Path
import re
root = Path(__file__).resolve().parents[1]
types = Path("D:/PS2/ISOs/deadlocked-proto-decomp/dltypes.txt").read_text()
names = ["tDR_Profile", "tDR_PositionHistory", "tDR_Vars", "Vehicle", "VehicleBase", "VehicleInterface_t", "VehicleSpawnPadInterface_t", "SpiderTankControllerInterface_t", "SpiderTankMainInterface_t", "VehicleMaster", "tNW_VehiclePosRotUpdateMessage", "update10094", "update8248"]
blocks = [re.search(r"^struct " + re.escape(n) + r"(?= |:).*?^};", types, re.M | re.S).group() for n in names]
(root / "evidence/dltypes.txt").write_text("\n\n".join(blocks) + "\n")
out = ['#include "../shared.h"', '#include <stddef.h>', '#define CHECK(name, expr) typedef char name[(expr) ? 1 : -1]', 'CHECK(pointerSize, sizeof(void *) == 4);', 'CHECK(vectorSize, sizeof(VECTOR) == 0x10);', 'CHECK(vectorAlignment, __alignof__(VECTOR) == 0x10);']
for name, alias, size in [("tDR_Profile","tDRProfile_t",0x28),("tDR_PositionHistory","tDRPositionHistory_t",0x30),("tDR_Vars","tDRVars_t",0x190),("VehicleBase","vehicleBase_t",0x340)]:
	out.append(f"CHECK(size{alias}, sizeof({alias}) == {size:#x});")
	block = blocks[names.index(name)]
	for offset, member in re.findall(r"/\* (0x[0-9a-f]+) \*/[^;\n]*?\b(\w+)(?:\[[^\]]*\])?;", block):
		out.append(f"CHECK(offset{alias}{member}, offsetof({alias}, {member}) == {offset});")
for alias,size in [("vehicleVtable_t",0x28),("vehiclePosRotUpdateMessage_t",0x18),("vehicleSpawnEffectVars_t",0x30),("struct VehicleInterface",0xd0)]:
	out.append(f"CHECK(size{alias.replace(' ','')}, sizeof({alias}) == {size:#x});")
for member,offset in [("vehicle",0x2d0),("autoSpawn",0x2d4),("preventEnter",0x2d5),("preventExit",0x335)]:
	out.append(f"CHECK(offsetPuma{member}, offsetof(pumaVars_t, {member}) == {offset:#x});")
out.extend(["CHECK(mobyPvar, offsetof(Moby, pVar) == 0xac);", "CHECK(mobyPosition, offsetof(Moby, pos) == 0x10);"])
(root / "evidence/abi-check.c").write_text("\n".join(out) + "\n")
print(f"Generated {len(out)-3} ABI checks")
