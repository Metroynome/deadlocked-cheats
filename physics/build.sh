#!/bin/sh
set -eu
cd "$(dirname "$0")"
: "${CC:=cc}"
mkdir -p build
printf '%s\n' '#include "physics-swap.h"'  \
	'PUMA driving PUMA_DRIVING_PROFILE' \
	'PUMA acceleration PUMA_ACCELERATION_PROFILE' \
	'PUMA body_physics PUMA_BODY_PHYSICS_PROFILE' \
	'PUMA angular_dynamics PUMA_ANGULAR_DYNAMICS_PROFILE' \
	'PUMA handling PUMA_HANDLING_PROFILE' \
	'PUMA primary_shot PUMA_PRIMARY_SHOT_PROFILE' \
	'PUMA passenger_shot PUMA_PASSENGER_SHOT_PROFILE' \
	'HOVERBIKE driving HOVERBIKE_DRIVING_PROFILE' \
	'HOVERBIKE acceleration HOVERBIKE_ACCELERATION_PROFILE' \
	'HOVERBIKE body_physics HOVERBIKE_BODY_PHYSICS_PROFILE' \
	'HOVERBIKE angular_dynamics HOVERBIKE_ANGULAR_DYNAMICS_PROFILE' \
	'HOVERBIKE handling HOVERBIKE_HANDLING_PROFILE' \
	'HOVERBIKE primary_shot HOVERBIKE_PRIMARY_SHOT_PROFILE' \
	'HOVERBIKE passenger_shot HOVERBIKE_PASSENGER_SHOT_PROFILE' |
	"$CC" -E -P -I. "$@" -x c - > build/selections.txt
python3 generate.py build/selections.txt build/vehicle-physics-swap.pnach
