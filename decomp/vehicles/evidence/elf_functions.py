import struct
from pathlib import Path

def functions(path):
	data = Path(path).read_bytes()
	if data[:6] != b"\x7fELF\x01\x01":
		raise ValueError("Expected little-endian ELF32")
	if struct.unpack_from("<H", data, 18)[0] != 8:
		raise ValueError("Expected MIPS ELF")
	shoff = struct.unpack_from("<I", data, 32)[0]
	shsize, shnum = struct.unpack_from("<HH", data, 46)
	sections = [struct.unpack_from("<10I", data, shoff + i * shsize) for i in range(shnum)]
	result = {}
	for section in sections:
		if section[1] != 2:
			continue
		strings = sections[section[6]]
		names = data[strings[4]:strings[4] + strings[5]]
		for off in range(section[4], section[4] + section[5], section[9]):
			name, value, size, info, other, index = struct.unpack_from("<IIIBBH", data, off)
			if info & 15 != 2 or not index or index >= len(sections):
				continue
			name = names[name:names.find(b"\0", name)].decode()
			body = sections[index]
			start = body[4] + value - body[3]
			result[name] = data[start:start + size]
	return result

