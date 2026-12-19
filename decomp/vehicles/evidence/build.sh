#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
: "${EE_CC:=ee-gcc}"
: "${PS2SDK:?Set PS2SDK to the PS2SDK root}"
: "${LIBDL_INCLUDE:=../../../libdl/include}"
: "${LIBDL_ARCHIVE:=../../../libdl/lib/libdl.a}"
mkdir -p build/include/libdl
cp -R "$LIBDL_INCLUDE/." build/include/libdl/
for source in puma vehiclebase shared hovership hoverbike landstalker; do
	"$EE_CC" -O2 -G0 -fno-builtin -Ibuild/include -I"$PS2SDK/common/include" -c "$source.c" -o "build/$source.o"
done
"$EE_CC" -O2 -G0 -Ibuild/include -I"$PS2SDK/common/include" -c evidence/abi-check.c -o build/abi-check.o
"$EE_CC" -nostdlib -r -Wl,--defsym,pumaRetailNotifyDriver=0x00606328 -Wl,--defsym,pumaRetailKillMobySound=0x0058f198 build/puma.o build/vehiclebase.o build/shared.o build/hovership.o build/hoverbike.o build/landstalker.o "$LIBDL_ARCHIVE" -o build/vehicles.o
if [ "${1:-}" = bulk-test ]; then
	"${EE_LD:-ee-ld}" -EL -T evidence/bulk-test.ld --defsym pumaRetailNotifyDriver=0x00606328 --defsym pumaRetailKillMobySound=0x0058f198 -o build/puma-bulk.elf build/puma.o build/vehiclebase.o "$LIBDL_ARCHIVE"
	"${EE_OBJCOPY:-ee-objcopy}" -O binary build/puma-bulk.elf build/puma-bulk.bin
	python3 evidence/bulk-test.py build/puma-bulk.elf build/puma-bulk.bin build/puma-bulk.json
elif [ "${1:-}" = hoverbike-verify ]; then
	python3 evidence/verify.py --retail evidence/hoverbike-retail.json --report evidence/hoverbike-matching.json build/hoverbike.o
elif [ "${1:-}" = cheat ]; then
	python3 evidence/cheat.py build/puma.o build/puma-sarathos.pnach
else
	if [ -n "${EE_MATCH_CC:-}" ]; then
		for source in puma vehiclebase; do
			"$EE_CC" -E -P -D_Bool=char -DVEHICLE_RETAIL_MATCH_COMPILER -Ibuild/include -I"$PS2SDK/common/include" "$source.c" -o "build/$source.i"
			"$EE_MATCH_CC" -O2 -G0 -fno-builtin -S "build/$source.i" -o "build/$source-match.s"
			"${EE_AS:-ee-as}" -EL -o "build/$source-match.o" "build/$source-match.s"
		done
		"${EE_LD:-ee-ld}" -EL -Ttext 0x00450000 -e pumaGetVehicleBase \
			--defsym mobyDestroy=0x004f76a0 --defsym mobyGetJointMatrix=0x004f8150 \
			--defsym pumaRetailNotifyDriver=0x00606328 --defsym pumaRetailKillMobySound=0x0058f198 \
			-o build/puma-match.elf build/puma-match.o "$LIBDL_ARCHIVE"
		cameraMatch=build/puma-match.elf
		tireMatch=build/puma-match.elf
		if [ -n "${EE_CAMERA_CC:-}" ]; then
			"$EE_CAMERA_CC" -O3 -ffast-math -G0 -fno-builtin -S build/puma.i -o build/puma-camera.s
			python3 evidence/schedule-puma.py camera build/puma-camera.s build/puma-camera-scheduled.s
			"${EE_AS:-ee-as}" -EL -o build/puma-camera.o build/puma-camera-scheduled.s
			"${EE_LD:-ee-ld}" -EL -Ttext 0x00450000 -e pumaGetVehicleBase \
				--defsym mobyDestroy=0x004f76a0 --defsym mobyGetJointMatrix=0x004f8150 \
				--defsym pumaRetailNotifyDriver=0x00606328 --defsym pumaRetailKillMobySound=0x0058f198 \
				-o build/puma-camera.elf build/puma-camera.o "$LIBDL_ARCHIVE"
			cameraMatch=build/puma-camera.elf
			"$EE_CAMERA_CC" -O2 -fno-schedule-insns2 -G0 -fno-builtin -S build/puma.i -o build/puma-tires.s
			python3 evidence/schedule-puma.py tires build/puma-tires.s build/puma-tires-scheduled.s
			"${EE_AS:-ee-as}" -EL -o build/puma-tires.o build/puma-tires-scheduled.s
			"${EE_LD:-ee-ld}" -EL -Ttext 0x00450000 -e pumaGetVehicleBase \
				--defsym mobyDestroy=0x004f76a0 --defsym mobyGetJointMatrix=0x004f8150 \
				--defsym pumaRetailNotifyDriver=0x00606328 --defsym pumaRetailKillMobySound=0x0058f198 \
				-o build/puma-tires.elf build/puma-tires.o "$LIBDL_ARCHIVE"
			tireMatch=build/puma-tires.elf
		fi
		"$EE_MATCH_CC" -O3 -ffast-math -G0 -fno-builtin -S build/puma.i -o build/puma-collision.s
		python3 evidence/schedule-puma.py collision build/puma-collision.s build/puma-collision-scheduled.s
		"${EE_AS:-ee-as}" -EL -o build/puma-collision.o build/puma-collision-scheduled.s
		"${EE_LD:-ee-ld}" -EL -Ttext 0x00450000 -e pumaGetVehicleBase \
			--defsym mobyDestroy=0x004f76a0 --defsym mobyGetJointMatrix=0x004f8150 \
			--defsym pumaRetailNotifyDriver=0x00606328 --defsym pumaRetailKillMobySound=0x0058f198 \
			-o build/puma-collision.elf build/puma-collision.o "$LIBDL_ARCHIVE"
		python3 evidence/verify.py build/puma.o build/vehiclebase.o \
			pumaIsPlayerLockedIn=build/puma-match.elf pumaGetExitGroundHeight=build/puma-match.elf \
			"pumaGetPassengerCameraPosition=$cameraMatch" "pumaDestroyTireEffects=$tireMatch" \
			pumaNotifyGroundedDriver=build/puma-match.elf pumaSetActiveCollision=build/puma-collision.elf \
			vehicleFriendlyToTeam=build/vehiclebase-match.o
	else
		python3 evidence/verify.py build/puma.o build/vehiclebase.o
	fi
fi
