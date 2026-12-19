"""Install or restore the 27-function Puma smoke-test payload via local PCSX2 MCP."""
import argparse
import json
import re
import subprocess
from pathlib import Path

parser = argparse.ArgumentParser()
parser.add_argument("mode", choices=("check", "apply", "verify", "restore"))
parser.add_argument("--bridge", required=True, type=Path)
args = parser.parse_args()
build = Path(__file__).resolve().parents[1] / "build"
manifest = json.loads((build / "puma-bulk.json").read_text())
rollback = build / "puma-bulk-rollback.json"
base = manifest["base"]
payload = bytes.fromhex(manifest["payload"])
hooks = manifest["hooks"]
exit_test = bytes.fromhex("180080c4003f013c")
proc = subprocess.Popen(["node", str(args.bridge.resolve())],
	stdin=subprocess.PIPE, stdout=subprocess.PIPE, text=True)

def rpc(method, params, request_id=None):
	packet = dict(jsonrpc="2.0", method=method, params=params)
	if request_id is not None:
		packet["id"] = request_id
	proc.stdin.write(json.dumps(packet) + "\n")
	proc.stdin.flush()
	if request_id is not None:
		reply = json.loads(proc.stdout.readline())
		if "error" in reply:
			raise RuntimeError(reply["error"])
		return reply["result"]

def call(name, **kwargs):
	result = rpc("tools/call", dict(name="pcsx2_" + name, arguments=kwargs), 2)
	message = result["content"][0]["text"]
	if result.get("isError"):
		raise RuntimeError(message)
	return message

def read(address, length):
	result = call("read_memory", address=hex(address), length=length, format="hex")
	hex_line = result.strip().splitlines()[-1]
	if not re.fullmatch(r"[0-9a-fA-F]+", hex_line) or len(hex_line) != length * 2:
		raise RuntimeError(result)
	return bytes.fromhex(hex_line)

def write(address, data):
	call("write_memory", address=hex(address), data=data.hex())
	if read(address, len(data)) != data:
		raise RuntimeError(f"Failed readback at {address:#010x}")

def check_target():
	info = call("game_info")
	if "SCUS-97465" not in info or "9bfbcd42" not in info.lower():
		raise RuntimeError("Expected retail NTSC-U Deadlocked (CRC 9BFBCD42)")
	if read(0x003867bc, 4) != bytes.fromhex("90b14500"):
		raise RuntimeError("Sarathos MP Puma interface is absent")

def preflight():
	check_target()
	originals = []
	for hook in hooks:
		entry = read(hook["address"], 8)
		if entry != bytes.fromhex(hook["original"]) and not (
			hook["address"] == 0x0045b190 and entry == exit_test
		):
			raise RuntimeError(f"Unexpected original entry: {hook['name']} at {hook['address']:#010x}")
		originals.append(entry)
	for off in range(0, len(payload), 1024):
		block = read(base + off, min(1024, len(payload) - off))
		if any(block):
			raise RuntimeError(f"Payload range is in use at or after {base + off:#010x}")
	return originals

def write_payload(data):
	for off in range(0, len(data), 1024):
		write(base + off, data[off:off + 1024])

try:
	rpc("initialize", dict(protocolVersion="2024-11-05", capabilities={},
		clientInfo=dict(name="puma-test", version="1")), 1)
	rpc("notifications/initialized", {})
	print(call("connect"))
	if args.mode == "verify":
		check_target()
		active = [hook for hook in hooks if read(hook["address"], 8) == bytes.fromhex(hook["entry"])]
		print(f"{len(active)}/{len(hooks)} hooks active")
		if len(active) != len(hooks):
			raise RuntimeError("One or more live hooks changed after installation")
	elif args.mode == "check":
		preflight()
		print(f"Checked {len(hooks)} Sarathos entries and {len(payload)} unused payload bytes.")
	else:
		check_target()
		already_paused = "paused=true" in call("status").lower()
		print(call("pause"))
		try:
			if args.mode == "apply":
				originals = preflight()
				rollback.write_text(json.dumps([entry.hex() for entry in originals]) + "\n")
				installed = []
				try:
					write_payload(payload)
					for hook, original in zip(hooks, originals):
						installed.append((hook["address"], original))
						write(hook["address"], bytes.fromhex(hook["entry"]))
				except Exception:
					for address, original in reversed(installed):
						write(address, original)
					write_payload(bytes(len(payload)))
					raise
				print(f"Installed and read back {len(hooks)} Puma test hooks.")
			else:
				originals = [bytes.fromhex(entry) for entry in json.loads(rollback.read_text())]
				if len(originals) != len(hooks) or any(
					read(hook["address"], 8) != bytes.fromhex(hook["entry"]) for hook in hooks
				):
					raise RuntimeError("The current hooks do not match the rollback manifest")
				for hook, original in zip(hooks, originals):
					write(hook["address"], original)
				# Leave the payload mapped for any call frames already in flight.
				print(f"Restored {len(hooks)} entry points.")
		finally:
			if not already_paused:
				print(call("continue"))
finally:
	proc.terminate()
