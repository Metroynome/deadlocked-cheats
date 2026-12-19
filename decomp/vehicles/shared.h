#ifndef DECOMP_VEHICLES_SHARED_H
#define DECOMP_VEHICLES_SHARED_H

#include <libdl/vehicle.h>
#include <libdl/math3d.h>

/*
 * PS2 EE ABI only: 32-bit pointers, 16-byte VECTOR/MATRIX alignment.
 * Reuse libdl's canonical SDK layouts instead of duplicating them.
 * dltypes.txt: VehicleBase 0x340, tDR_Profile 0x28,
 * tDR_PositionHistory 0x30, tDR_Vars 0x190, VehicleInterface_t 0xd0.
 * tDR_Driver is not present in the supplied dltypes.txt.
 */
typedef Vehicle vehicleBase_t;
typedef struct tDR_Profile tDRProfile_t;
typedef struct tDR_PositionHistory tDRPositionHistory_t;
typedef struct tDR_Vars tDRVars_t;

/* Verified prefix view, not a claim that the complete Puma pvar ends here.
 * Unknown bytes remain opaque until their reads/writes have been recovered.
 */
typedef struct pumaVars {
	/* 0x000 */ float *healthDisplay;
	/* 0x004 */ u8 unknown004[0x4c];
	/* 0x050 */ float displayedHealth;
	/* 0x054 */ int configuredHealth;
	/* 0x058 */ u8 unknown058[0x0c];
	/* 0x064 */ float init064;
	/* 0x068 */ u8 unknown068[0x23];
	/* 0x08b */ u8 deletionRequested;
	/* 0x08c */ u8 init08c;
	/* 0x08d */ u8 unknown08d[0x243];
	/* 0x2d0 */ vehicleBase_t *vehicle;
	/* 0x2d4 */ u8 autoSpawn;
	/* 0x2d5 */ u8 preventEnter;
	/* 0x2d6 */ u8 stopVisualTimer;
	/* 0x2d7 */ u8 unknown2d7;
	/* 0x2d8 */ float reset2d8;
	/* 0x2dc */ float reset2dc;
	/* 0x2e0 */ float reset2e0;
	/* 0x2e4 */ float reset2e4;
	/* 0x2e8 */ float reset2e8;
	/* 0x2ec */ float reset2ec;
	/* 0x2f0 */ Moby *tireEffects[2];
	/* 0x2f8 */ u8 unknown2f8[8];
	/* 0x300 */ u32 reset300;
	/* 0x304 */ u32 reset304;
	/* 0x308 */ u8 unknown308[4];
	/* 0x30c */ u32 reset30c;
	/* 0x310 */ u8 reset310;
	/* 0x311 */ u8 unknown311;
	/* 0x312 */ u8 reset312;
	/* 0x313 */ u8 unknown313;
	/* 0x314 */ u16 reset314;
	/* 0x316 */ u8 unknown316;
	/* 0x317 */ u8 passengerFireTimer;
	/* 0x318 */ u16 reset318;
	/* 0x31a */ u16 reset31a;
	/* 0x31c */ u16 reset31c;
	/* 0x31e */ u16 reset31e;
	/* 0x320 */ u32 reset320;
	/* 0x324 */ float passengerYaw;
	/* 0x328 */ float passengerPitch;
	/* 0x32c */ u8 passengerCamera;
	/* 0x32d */ u8 init32d;
	/* 0x32e */ signed char passengerCameraResetTimer;
	/* 0x32f */ u8 missionHintTimer;
	/* 0x330 */ u16 missionTimer;
	/* 0x332 */ short aimMobyIndex;
	/* 0x334 */ u8 spawnMode;
	/* 0x335 */ u8 preventExit;
	/* 0x336 */ u8 reset336;
	/* 0x337 */ u8 reset337;
	/* 0x338 */ u32 reset338;
	/* 0x33c */ u32 reset33c;
	/* 0x340 */ u8 unknown340[8];
	/* 0x348 */ short init348[4];
	/* 0x350 */ int attachedMobyIndexes[7];
	/* 0x36c */ u8 unknown36c[4];
	/* 0x370 */ VECTOR reset370;
	/* 0x380 */ VECTOR reset380;
	/* 0x390 */ u8 unknown390[0x40];
	/* 0x3d0 */ VECTOR reset3d0;
	/* 0x3e0 */ VECTOR reset3e0;
	/* 0x3f0 */ float wheelCompression[4];
	/* 0x400 */ float previousWheelCompression[4];
	/* 0x410 */ u32 init410[4];
	/* 0x420 */ u8 jointManipulatorsA[8][0x40];
	/* 0x620 */ u8 turretYawManipulatorHeader[0x10];
	/* 0x630 */ VECTOR turretYawRotation;
	/* 0x640 */ u8 turretYawManipulatorTail[0x20];
	/* 0x660 */ u8 turretPitchManipulatorHeader[0x10];
	/* 0x670 */ VECTOR turretPitchRotation;
	/* 0x680 */ u8 turretPitchManipulatorTail[0x20];
	/* 0x6a0 */ u8 jointManipulatorsB[2][0x40];
	/* 0x720 */ u8 unknown720[5];
	/* 0x725 */ u8 cameraResetDelay;
	/* 0x726 */ u8 groundedDriverTimer;
	/* 0x727 */ u8 unknown727[3];
	/* 0x72a */ short init72a;
} pumaVars_t;

/* VehicleBase virtual table at 0x0038d560 in the Sarathos MP dump.
 * Header and trailing slots are zero, not callable methods.
 */
typedef struct vehicleVtable {
	/* 0x00 */ void *header0;
	/* 0x04 */ void *header1;
	/* 0x08 */ void (*initInstance)(vehicleBase_t *vehicle);
	/* 0x0c */ void (*update)(vehicleBase_t *vehicle);
	/* 0x10 */ Moby *(*getMoby)(vehicleBase_t *vehicle);
	/* 0x14 */ void (*handleEvent)(vehicleBase_t *vehicle, GuberEvent *event);
	/* 0x18 */ void (*notifyChildSpawned)(Guber *guber, Guber *child);
	/* 0x1c */ int (*friendlyToTeam)(vehicleBase_t *vehicle, int team);
	/* 0x20 */ int (*getTeam)(vehicleBase_t *vehicle);
	/* 0x24 */ void *end;
} vehicleVtable_t;

typedef struct vehiclePosRotUpdateMessage {
	/* 0x00 */ u8 flags;
	/* 0x01 */ u8 padding01[3];
	/* 0x04 */ u32 uid;
	/* 0x08 */ int timeStamp;
	/* 0x0c */ short rotX;
	/* 0x0e */ short rotY;
	/* 0x10 */ short rotZ;
	/* 0x12 */ short posX;
	/* 0x14 */ short posY;
	/* 0x16 */ short posZ;
} vehiclePosRotUpdateMessage_t;

typedef struct vehicleSpawnEffectVars {
	/* 0x00 */ vehicleBase_t *vehicle;
	/* 0x04 */ Moby *vehiclePad;
	/* 0x08 */ float stageFrac;
	/* 0x0c */ float effectRadius;
	/* 0x10 */ float effectHeight;
	/* 0x14 */ float collScale;
	/* 0x18 */ int color;
	/* 0x1c */ int glowsColor;
	/* 0x20 */ VECTOR spawnPadSurfacePos;
} vehicleSpawnEffectVars_t;

vehicleBase_t *pumaGetVehicleBase(Moby *moby);
float pumaGetExitGroundHeight(Moby *moby);
int pumaCheckSpecialEnterRules(Moby *moby);
int pumaCheckSpecialExitRules(Moby *moby);
void pumaSetAutoSpawn(Moby *moby, u8 enabled);
int pumaIsPlayerLockedIn(Moby *moby);
void pumaGetPassengerCameraPosition(Moby *moby, VECTOR position);

void vehicleInitInstance(vehicleBase_t *vehicle);
void vehicleUpdate(vehicleBase_t *vehicle);
Moby *vehicleGetMoby(vehicleBase_t *vehicle);
int vehicleFriendlyToTeam(vehicleBase_t *vehicle, int team);
int vehicleGetTeam(vehicleBase_t *vehicle);
void vehicleNotifyChildSpawned(Guber *guber, Guber *child);

#endif
