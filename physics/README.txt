Deadlocked vehicle physics experiments

This folder builds a standalone Sarathos MP PNACH for retail NTSC-U
(CRC 9BFBCD42). It needs Python 3 and a C preprocessor, with no PS2
SDK requirement. Both vehicles use their stock tuning by default.

  sh build.sh -DPUMA_HAS_HOVERBIKE_PHYSICS=true
  sh build.sh -DHOVERBIKE_HAS_PUMA_PHYSICS=true
  sh build.sh -DPUMA_PHYSICS_PROFILE=HOVERBIKE -DHOVERBIKE_PHYSICS_PROFILE=PUMA

Output: build/vehicle-physics-swap.pnach

The experiment changes forward/reverse speed tuning at guarded retail
instructions. Steering, suspension, and collision still use the
receiver's own code, along with its shooting, effects, and visuals.
This is the same scope as the live Puma/Hoverbike test.

To add Hovership tuning later, add a HOVERSHIP donor to profiles.json
once its forward/reverse values are verified. Select it with
-DPUMA_PHYSICS_PROFILE=HOVERSHIP or -DHOVERBIKE_PHYSICS_PROFILE=HOVERSHIP.
A new receiver also needs map-specific guard addresses, verified patch
sites, and a selector. The generator rejects unknown donors and profiles
whose values cannot fit a receiver's instruction encoding.

Build each configuration separately. Test in a fresh local Sarathos
match or restore any earlier live hooks before enabling the PNACH.

Independent module slots

For each receiver, DRIVING_PROFILE selects verified speed tuning.
BODY_PHYSICS_PROFILE selects a body controller, PRIMARY_SHOT_PROFILE
selects driver fire, and PASSENGER_SHOT_PROFILE selects passenger fire.
Each slot can be STOCK. The older PHYSICS_PROFILE spelling still
selects driving speed tuning for compatibility.

Example configuration once the two receiver adapters are implemented:
  sh build.sh -DPUMA_BODY_PHYSICS_PROFILE=HOVERSHIP \
    -DPUMA_PRIMARY_SHOT_PROFILE=LANDSTALKER_MORTAR

This combination currently fails validation before emitting a patch.
Sarathos contains the Hovership initializer (0x004741a0) and a main
update candidate (0x00474898). It also contains the Landstalker
initializer (0x004795a8) and a mortar constructor (0x004898d0) that
creates projectile class 0x2052. Code presence and class asset
availability are independent. The mortar adapter needs to validate
that the projectile class is loaded and give the shot the Puma driver's
ownership, a valid muzzle joint, and target data. The flight adapter
needs to translate Puma driver input and private state to the donor
flight controller while preserving Puma weapons and effects.

A verified static adapter recipe is keyed by receiver.slot.donor
under verified_adapters in profiles.json. It declares a retail
interface pointer guard and a list of verified address/word writes.
Payload-based adapters additionally need a linked payload and verified
entry routing. The generator rejects overlapping writes across slots.
