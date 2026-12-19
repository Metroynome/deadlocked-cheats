"""Compare compiled ELF32 MIPS function bytes with the captured retail dump.
Usage: python verify.py puma.o vehiclebase.o
Exit status 1 means at least one function remains nonmatching.
No byte masking, relocation skipping, or assembly fallback is used.
"""
import argparse
import json
import sys
from pathlib import Path

from elf_functions import functions

parser = argparse.ArgumentParser()
parser.add_argument("--retail", type=Path, default=Path(__file__).with_name("retail-leaves.json"))
parser.add_argument("--report", type=Path, default=Path(__file__).with_name("matching.json"))
parser.add_argument("objects", nargs="+")
args = parser.parse_args()
retail = json.loads(args.retail.read_text())
compiled = {}
for path in args.objects:
	if "=" in path:
		name, obj = path.split("=", 1)
		compiled[name] = functions(obj)[name]
	else:
		compiled.update(functions(path))
report = []
for name, reference in retail.items():
	expected = bytes(reference["data"])
	actual = compiled.get(name)
	match = actual == expected
	report.append(dict(name=name, address=reference["address"], retail_size=len(expected),
		compiled_size=None if actual is None else len(actual), exact_match=match))
	if actual is not None and not match:
		offset = next((i for i in range(0, max(len(actual), len(expected)), 4)
			if actual[i:i + 4] != expected[i:i + 4]), None)
		if offset is not None:
			report[-1].update(first_difference_offset=offset,
				retail_word_bytes=expected[offset:offset + 4].hex(),
				compiled_word_bytes=actual[offset:offset + 4].hex())
	print(("%-9s " % ("MATCH" if match else "NONMATCH")) + name)
args.report.write_text(json.dumps(report, indent=2) + "\n")
print("%d/%d exact function-byte matches" % (sum(row["exact_match"] for row in report), len(report)))
sys.exit(0 if all(row["exact_match"] for row in report) else 1)
