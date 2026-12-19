"""Reproduce retail scheduling and unreachable padding in historical GCC output."""
import re
import sys
from pathlib import Path

mode, source, output = sys.argv[1:]
assembly = Path(source).read_text()

def schedule(name, rewrites):
	start = assembly.index("\n" + name + ":\n")
	end = assembly.index("\n\t.end\t" + name, start)
	section = assembly[start:end]
	for pattern, reorder in rewrites:
		section, count = re.subn(pattern, reorder, section, flags=re.M)
		if count != 1:
			raise SystemExit(f"Unexpected GCC output for {name}")
	return assembly[:start] + section + assembly[end:]

if mode == "camera":
	result = schedule("pumaGetPassengerCameraPosition", [
		(r"^(\tmove[ \t]+\$16,\$5\n)(\tmove[ \t]+\$6,\$sp\n)", r"\2\1"),
	])
elif mode == "tires":
	result = schedule("pumaDestroyTireEffects", [
		(r"^(\tsd[ \t]+\$31,16\(\$sp\)\n)(\taddu[ \t]+\$16,\$5,752\n)", r"\2\1"),
		(r"^(\tmove[ \t]+\$4,\$2\n)(\t.set\tnoreorder\n\t.set\tnomacro\n\tbeq[ \t]+\$2,\$0,\$L\d+\n)(\taddu[ \t]+\$17,\$17,-1\n)", r"\3\2\1"),
	])
elif mode == "collision":
	# Keep the class pointer in a0 and sink the collision pointer store
	# into the unconditional branch. Both paths share the RA reload.
	result = schedule("pumaSetActiveCollision", [
		(r"^\tlw\t\$5,36\(\$6\)$", r"\tlw\t$4,36($6)"),
		(r"^\tlw\t\$4,16\(\$5\)\n\tlhu\t\$2,68\(\$5\)\n\tsw\t\$4,152\(\$6\)$",
		 r"\tlhu\t$2,68($4)"),
		(r"^(\t.set\tnoreorder\n\t.set\tnomacro\n\tb\t(\$L\d+)\n)\tld\t\$31,0\(\$sp\)$",
		 r"\tlw\t$2,16($4)\n\1\tsw\t$2,152($6)\n\tnop"),
		(r"^\tld\t\$31,0\(\$sp\)\n(\$L\d+:\n\t.set\tnoreorder\n\t.set\tnomacro\n\tj\t\$31)$",
		 lambda m: m[1].replace("\n\t.set\tnoreorder", "\n\tld\t$31,0($sp)\n\t.set\tnoreorder", 1)),
	])
else:
	raise SystemExit(f"Unknown schedule: {mode}")
Path(output).write_text(result)
