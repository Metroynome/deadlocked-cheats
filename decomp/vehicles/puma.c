#include "shared.h"
#include <libdl/game.h>
#include <libdl/collision.h>

/* Sarathos MP 0x00453740; VehicleInterface_t.GetVehicleBase. */
vehicleBase_t *pumaGetVehicleBase(Moby *moby)
{
	pumaVars_t *vars = moby->pVar;
	return vars->vehicle;
}

/* Sarathos MP 0x0045b190; world Z is VECTOR element 2. */
float pumaGetExitGroundHeight(Moby *moby)
{
	#ifdef VEHICLE_RETAIL_MATCH_COMPILER
	register float clearance __asm__("$f0") = 0.5f;

	/* Keep the constant in f0 before the position load. */
	__asm__("" : "+f"(clearance) : : "memory");
	return moby->pos[2] - clearance;
#else
	return moby->pos[2] - 0.5f;
#endif
}

/* Sarathos MP 0x0045b1a8. */
int pumaCheckSpecialEnterRules(Moby *moby)
{
	pumaVars_t *vars = moby->pVar;
	return vars->preventEnter == 0;
}

/* Sarathos MP 0x0045b1b8. */
int pumaCheckSpecialExitRules(Moby *moby)
{
	pumaVars_t *vars = moby->pVar;
	return vars->preventExit == 0;
}

/* Sarathos MP 0x0045b1c8; the original stores the input byte unchanged. */
void pumaSetAutoSpawn(Moby *moby, u8 enabled)
{
	pumaVars_t *vars = moby->pVar;
	vars->autoSpawn = enabled;
}

/* Sarathos MP 0x0045b1d8; no extra null checks in the original. */
int pumaIsPlayerLockedIn(Moby *moby)
{
	pumaVars_t *vars = moby->pVar;
	vehicleBase_t *vehicle = vars->vehicle;

	if (!vehicle->pDriver) {
		if (!vehicle->pPassenger)
			return 0;
	}
	return vars->preventExit != 0;
}

/* Sarathos MP 0x00459bb0; the translation row of joint 8's matrix.
 * Semantic recovery; library inlining/code generation still needs matching.
 */
void pumaGetPassengerCameraPosition(Moby *moby, VECTOR position)
{
	MATRIX joint;

	mobyGetJointMatrix(moby, 8, joint);
	*(u128 *)position = *(const u128 *)&joint[12];
}

/* Sarathos MP 0x00453df8. The original receives the pvar in a1. */
void pumaDestroyTireEffects(Moby *moby, pumaVars_t *vars)
{
	Moby **effect = vars->tireEffects;
	int remaining = 1;

	do {
		Moby *attached = *effect;

		--remaining;
#ifdef VEHICLE_RETAIL_MATCH_COMPILER
		/* Keep the loaded pointer available for both the check and the call. */
		__asm__("" : "+r"(attached));
#endif
		if (attached) {
			mobyDestroy(attached);
			*effect = 0;
		}
		++effect;
	} while (remaining >= 0);
}

/* Sarathos MP 0x0045a6d0. */
int pumaHasDriver(Moby *moby)
{
	pumaVars_t *vars = moby->pVar;

	return vars->vehicle->pDriver != 0;
}

/* Sarathos MP 0x004562c0. The rider-side routine is still game code. */
void pumaNotifyGroundedDriver(Moby *moby)
{
	pumaVars_t *vars = moby->pVar;
	vehicleBase_t *vehicle = vars->vehicle;
	extern void pumaRetailNotifyDriver(Player *);

	if (!*(const volatile u8 *)&vehicle->inAir && vehicle->pDriver) {
		((pumaVars_t *)moby->pVar)->groundedDriverTimer = 0x17;
		pumaRetailNotifyDriver((Player *)vehicle->pDriver);
		__asm__ volatile("" : : : "memory");
	}
}

/* Sarathos MP 0x004536d0. Collision data comes from the Moby class. */
void pumaSetActiveCollision(Moby *moby, int enabled)
{
	extern void pumaRetailKillMobySound(Moby *, int);
	const u8 *classData;

	if (enabled) {
		volatile u16 *mode = &moby->modeBits;
		u16 modeBits = *mode & 0xffbe;

		*mode = modeBits;
		classData = (const u8 *)moby->pClass;
		*mode = modeBits | (*(const u16 *)(classData + 0x44) & 0x1000);
		moby->collData = *(int *const *)(classData + 0x10);
	} else {
		moby->collData = 0;
		moby->modeBits = (moby->modeBits | 0x41) & 0xefff;
		pumaRetailKillMobySound(moby, 1);
		__asm__ volatile("" : : : "memory");
	}
}


/* Sarathos MP 0x004538c8. The first argument is unused by the game. */
void pumaResetPassengerCameraTimer(Moby *moby, pumaVars_t *vars)
{
	vars->passengerCameraResetTimer = 30;
}

/* Sarathos MP 0x00454530. The wheel and visual calls still use retail code. */
void pumaReinitPhysics(Moby *moby)
{
	pumaVars_t *vars = moby->pVar;
	vehicleBase_t *vehicle = vars->vehicle;
	const float *springTravel = (const float *)0x00221a48;
	const float *springOffset = (const float *)0x00221a58;
	float *wheelLimits = (float *)0x002236e0;
	void (*frontWheelUpdate)(pumaVars_t *, int) = (void (*)(pumaVars_t *, int))0x004588c0;
	void (*rearWheelUpdate)(pumaVars_t *, int) = (void (*)(pumaVars_t *, int))0x004589b0;
	void (*refreshVisuals)(Moby *) = (void (*)(Moby *))0x00453e48;
	int wheel;

	*(u128 *)vehicle->vel = 0;
	vehicle->speed = 0.0f;
	vehicle->hitPoints = (float)vars->configuredHealth;
	vehicle->maxHP = vehicle->hitPoints;
	*(u128 *)vars->reset370 = 0;
	*(u128 *)vars->reset3d0 = 0;
	*(u128 *)vars->reset380 = 0;
	vars->reset2dc = 0.007f;
	vars->reset2e4 = 0.0f;
	vars->reset3e0[0] = -0.0f;
	vars->reset3e0[1] = -0.0f;
	vars->reset3e0[2] = -1.0f;
	vars->reset3e0[3] = 0.0f;
	*(u128 *)vehicle->rotSpeed = 0;
	vars->reset318 = 0;
	vars->reset31a = 0;
	vars->reset2e0 = 0.0f;
	vars->reset312 = 0;
	vars->reset30c = 0;
	vars->reset310 = 0;
	vars->reset337 = 0;
	vars->reset314 = 0;
	vars->reset2d8 = 0.6f;
	vars->reset336 = 4;
	pumaDestroyTireEffects(moby, vars);
	vars->passengerCamera = 0x40;
	vars->passengerYaw = -999.0f;
	vars->reset2e8 = 0.0f;
	vars->reset2ec = 0.0f;
	vars->reset300 = 0;
	vars->reset304 = 0;
	vars->reset320 = 0;
	vars->reset31c = 0;
	vars->reset31e = 0;
	vars->passengerPitch = 0.0f;
	vars->passengerCameraResetTimer = 0;
	vars->reset338 = 0;
	vars->reset33c = 0;
	for (wheel = 0; wheel < 4; ++wheel) {
		float travel = springTravel[wheel];

		vars->wheelCompression[wheel] = 0.0f;
		vars->previousWheelCompression[wheel] = -1.0f;
		wheelLimits[wheel] = springOffset[wheel] + (travel < 0.0f ? -travel : travel);
	}

	frontWheelUpdate(vars, 0);
	frontWheelUpdate(vars, 1);
	rearWheelUpdate(vars, 2);
	rearWheelUpdate(vars, 3);
	vehicle->flags &= ~(u32)8;
	refreshVisuals(moby);
	vehicle->flags |= 8;
}

/* Sarathos MP 0x0045b208. Called by update8292 when state is zero. */
void pumaInit(Moby *moby, pumaVars_t *vars)
{
	void (*setupMoby)(Moby *, int) = (void (*)(Moby *, int))0x005cd9a8;
	void (*findGround)(Moby *, VECTOR, float) = (void (*)(Moby *, VECTOR, float))0x00617920;
	vehicleBase_t *(*createBase)(int, Moby *) = (vehicleBase_t *(*)(int, Moby *))0x00614d80;
	void (*setupHealth)(vehicleBase_t *, float, float, float) =
		(void (*)(vehicleBase_t *, float, float, float))0x00614f10;
	void (*alignToGround)(Moby *) = (void (*)(Moby *))0x0045b088;
	void (*attachManipulator)(Moby *, int, void *) = (void (*)(Moby *, int, void *))0x004f7fe8;
	const int *rules = (const int *)0x0021e698;
	const signed char *const *options = (const signed char *const *)0x0021dff0;
	int i;

	for (i = 0; i < 7; ++i) {
		int index = vars->attachedMobyIndexes[i];

		if (index != -1) {
			Moby *attached = mobyListGetStart() + index;

			attached->collData = 0;
			attached->modeBits |= 0x41;
		}
	}

	vars->healthDisplay = &((pumaVars_t *)moby->pVar)->displayedHealth;
	moby->modeBits |= 0x5020;
	vars->init064 = 0.95f;
	vars->init08c = 3;
	moby->drawDist = 0x1ff;
	moby->updateDist = (char)0xff;
	moby->triggers &= 0xe7;
	setupMoby(moby, -1);
	findGround(moby, moby->pos, 1.5f);
	vars->vehicle = createBase(MOBY_ID_VEHICLE_PUMA, moby);
	if (gameType == 1)
		setupHealth(vars->vehicle, 200.0f, 5.0f, 20.0f);
	else
		setupHealth(vars->vehicle, 200.0f, 1.0f, 30.0f);

	vars->init32d = 2;
	vars->init72a = -1;
	for (i = 0; i < 4; ++i)
		vars->init348[i] = -1;
	for (i = 3; i >= 0; --i)
		vars->init410[i] = 0;
	vars->tireEffects[0] = 0;
	vars->tireEffects[1] = 0;
	pumaReinitPhysics(moby);
	alignToGround(moby);
	vector_copy(vars->vehicle->initPos, moby->pos);
	*(u128 *)vars->vehicle->initRot = *(const u128 *)&moby->rot;
	moby->scale = moby->pClass->gScale;

	for (i = 0; i < 12; ++i) {
		u8 *manipulator = (u8 *)vars + 0x420 + 0x40 * i;

		if (!manipulator[1])
			attachManipulator(moby, i, manipulator);
	}

	vars->reset338 = 0;
	vars->reset33c = 0;
	if (gameType == 0 && *rules == 0)
		*(int *)0x00386744 = 0;
	mobySetState(moby, vars->spawnMode ? 2 : 1, -1);
	if (gameType == 1 && vars->autoSpawn && !**options)
		vars->autoSpawn = 0;
	if (!vars->autoSpawn)
		moby->subState = 8;
	vars->groundedDriverTimer = 0;
	vars->aimMobyIndex = -1;
	vars->missionHintTimer = 0;
	vars->missionTimer = 0;
	vars->cameraResetDelay = 0;
}

/* These engine entry points and globals belong to the Sarathos MP image. */
static int pumaGetPlayerSlot(Player *player)
{
	int (**vtable)(Player *) = *(int (***)(Player *))((u8 *)player + 0x14);

	return vtable[0x4c / 4](player);
}

static void pumaDismissTutorial(void)
{
	void (*playSound)(int, int, int) = (void (*)(int, int, int))0x0058f918;
	void (*updateSound)(void) = (void (*)(void))0x0058d608;
	void (*killMessage)(void) = (void (*)(void))0x004e1fe0;

	playSound(0xe, 0, 0);
	updateSound();
	updateSound();
	killMessage();
}

static void pumaUpdateTutorial(pumaVars_t *vars)
{
	int (*isTutorialBlocked)(void) = (int (*)(void))0x004b3fd0;
	void (*showMessage)(int, int, void (*)(void)) =
		(void (*)(int, int, void (*)(void)))0x004e1f48;
	u16 *shown = (u16 *)0x001f3290;
	u32 *previousFrame = (u32 *)0x001f3294;
	u32 *flags = (u32 *)0x001f3298;
	u32 frame = *(const u32 *)0x0021da70;
	const int rules = *(const int *)0x0021e698;
	const int level = *(const int *)0x0021de10;
	Player **players = (Player **)0x00344c38;
	int message;
	int i;

	if (isTutorialBlocked() || *(const int *)0x0021ddb4 == 2 ||
		gameType == 1 || !vars->vehicle || !vars->vehicle->pDriver || *shown)
		return;
	if (!*previousFrame) {
		if (frame)
			*previousFrame = frame;
		return;
	}
	if (frame - *previousFrame < 31)
		return;
	if (*previousFrame < frame)
		*previousFrame = frame;

	i = ((Player *)vars->vehicle->pDriver)->mpIndex;
	if (Settings.FirstPersonModeOn[i] == 0)
		message = (gameType == 0 && rules == 1) ? 0x34b4 : 0x34b3;
	else
		message = (gameType == 0 && rules == 1) ? 0x3270 : 0x326f;
	*(int *)0x0021ef20 = 1;
	showMessage(message, 2, pumaDismissTutorial);

	if (*shown != 0xffff)
		++*shown;
	if (*previousFrame < frame)
		*previousFrame = frame;
	*flags |= ((u32)1 << ((level - 1) % 20 & 31)) | 0x80000000;
	for (i = 0; i < 10; ++i) {
		if (players[i])
			*(u16 *)((u8 *)players[i] + 0x3ba) = 30;
	}
}

static void pumaLerpTurretAxis(VECTOR rotation, int axis, float angle, float blend)
{
	u128 (*quatLerp)(u128, u128, float) = (u128 (*)(u128, u128, float))0x005b9cf0;
	VECTOR axisVector = {0, 0, 0, 0};
	VECTOR target;

	axisVector[axis] = 1.0f;
	quat_fromangleaxis(target, axisVector, angle);
	*(u128 *)rotation = quatLerp(*(const u128 *)target, *(const u128 *)rotation, blend);
}

static void pumaUpdateScriptedTurret(Moby *moby, pumaVars_t *vars)
{
	void (*getTargetPosition)(Moby *, VECTOR, int) = (void (*)(Moby *, VECTOR, int))0x00510fb0;
	void (*getJointWorld)(Moby *, int, VECTOR) = (void (*)(Moby *, int, VECTOR))0x004f82b8;
	float (*subtractAngles)(float, float) = (float (*)(float, float))0x004d74d0;
	VECTOR target;
	VECTOR joint;
	VECTOR delta;
	float yaw;
	float pitch;

	if (vars->aimMobyIndex < 0)
		return;
	if (!vars->vehicle->pDriver) {
		vars->aimMobyIndex = -1;
		pumaResetPassengerCameraTimer(moby, vars);
		return;
	}
	getTargetPosition(mobyListGetStart() + vars->aimMobyIndex, target, 0);
	getJointWorld(moby, 9, joint);
	vector_subtract(delta, target, joint);
	yaw = subtractAngles(atan2f(delta[0], delta[1]), moby->rot[2]);
	pumaLerpTurretAxis(vars->turretYawRotation, 2, yaw, 0.8f);
	pitch = subtractAngles(-atan2f(sqrtf(delta[0] * delta[0] + delta[1] * delta[1]), delta[2]), moby->rot[1]);
	if (pitch > 0.2617994f)
		pitch = 0.2617994f;
	if (pitch < -0.7853982f)
		pitch = -0.7853982f;
	pumaLerpTurretAxis(vars->turretPitchRotation, 0, pitch, 0.8f);
}

/* Sarathos MP 0x0045b510. C recovery, pending retail byte and behavior checks. */
void pumaUpdate(Moby *moby)
{
	pumaVars_t *vars = moby->pVar;
	vehicleBase_t *vehicle;
	int (*trySpawn)(Moby *, int, int) = (int (*)(Moby *, int, int))0x0061bb60;
	int (*decrementTimer)(u8 *) = (int (*)(u8 *))0x004d6e50;
	void (*decrementShortTimer)(u16 *) = (void (*)(u16 *))0x004d6df0;
	void (*deactivateCamera)(int, int) = (void (*)(int, int))0x0049fcf0;
	void (*updatePhysics)(Moby *) = (void (*)(Moby *))0x00456300;
	void (*updateMoby)(Moby *, float, float, float) =
		(void (*)(Moby *, float, float, float))0x00504058;
	void (*postUpdate)(Moby *) = (void (*)(Moby *))0x0045a6e8;
	void (*queueHelp)(int, int, int) = (void (*)(int, int, int))0x004e3900;
	void (*queueMissionHelp)(int, int, int) = (void (*)(int, int, int))0x004e3a80;
	const int rules = *(const int *)0x0021e698;
	Player *driver;

	if (moby->state == 0) {
		pumaInit(moby, vars);
		return;
	}
	if (moby->state == 2) {
		if (!trySpawn(moby, vars->spawnMode == 0xff, 0))
			return;
		mobySetState(moby, 1, -1);
	}
	if (vars->deletionRequested == 1) {
		pumaDestroyTireEffects(moby, vars);
		mobyDestroy(moby);
		return;
	}

	vehicle = vars->vehicle;
	if (vehicle) {
		vars->displayedHealth = vehicle->hitPoints;
		driver = (Player *)vehicle->pDriver;
		if (driver && vehicle->hitPoints < (float)(vars->configuredHealth / 2)) {
			if (gameType != 1) {
				queueHelp(0x2fa0, 0x675, 2);
			} else if (Settings.HelpTextOn && vehicle->hitPoints > 0.0f && driver->isLocal) {
				u32 (*getHudFlags)(int) = (u32 (*)(int))0x005403a8;
				const char *(*getMessage)(int) = (const char *(*)(int))0x004e4180;
				void (*showHudMessage)(int, const char *, int) =
					(void (*)(int, const char *, int))0x00540140;
				u16 *shown = (u16 *)0x001f7274;

				if ((getHudFlags(pumaGetPlayerSlot(driver)) & 0x20) && !*shown) {
					int slot = pumaGetPlayerSlot(driver);

					showHudMessage(slot, getMessage(0x339b), 180);
					if (*shown != 0xffff)
						++*shown;
				}
			}
		}
	}
	if (**(const int *const *)0x0021dda4 >= 2)
		moby->lod_trans = 0x10;
	if (vehicle->flags & 8)
		vars->reset2e0 = 0.0f;

	if (moby->state == 1) {
		if (gameType == 0 && rules == 0)
			pumaUpdateScriptedTurret(moby, vars);
		if (vars->cameraResetDelay && decrementTimer(&vars->cameraResetDelay))
			pumaResetPassengerCameraTimer(moby, vars);
		if (!vehicle->pPassenger && vars->passengerCamera != 0x40) {
			if (vars->passengerCamera != 0x7f)
				deactivateCamera(vars->passengerCamera, 0);
			vars->passengerCamera = 0x40;
			pumaResetPassengerCameraTimer(moby, vars);
		}
		if (vars->passengerCameraResetTimer >= 0) {
			--vars->passengerCameraResetTimer;
			if (!vars->passengerCameraResetTimer) {
				vars->turretYawRotation[0] = 0.0f;
				vars->turretYawRotation[1] = 0.0f;
				vars->turretYawRotation[2] = 0.0f;
				vars->turretYawRotation[3] = 1.0f;
				vector_copy(vars->turretPitchRotation, vars->turretYawRotation);
			} else {
				pumaLerpTurretAxis(vars->turretYawRotation, 2, 0.0f, 0.9f);
				pumaLerpTurretAxis(vars->turretPitchRotation, 0, 0.0f, 0.9f);
			}
		}
		if (vehicle->pPassenger && vars->passengerFireTimer && (vehicle->flags & 8))
			updatePhysics(moby);
	}

	updateMoby(moby, 24.0f, -1.0f, 0.0f);
	postUpdate(moby);
	pumaUpdateTutorial(vars);

	if (gameType == 0 && rules == 0 && *(const int *)0x0021de10 == 13 &&
		*(const int *)0x0021ea58 == 1 && vehicle->pDriver) {
		if (vars->missionHintTimer < 60 && ++vars->missionHintTimer == 60)
			queueMissionHelp(0x2877, 0x1f5, 2);
		decrementShortTimer(&vars->missionTimer);
	}
}


typedef struct pumaDamageCamera {
	/* 0x00 */ float amplitude;
	/* 0x04 */ u8 unknown04[4];
	/* 0x08 */ int durationA;
	/* 0x0c */ int elapsed;
	/* 0x10 */ float secondaryAmplitude;
	/* 0x14 */ u8 unknown14[4];
	/* 0x18 */ int durationB;
	/* 0x1c */ u8 unknown1c[4];
	/* 0x20 */ float falloff;
	/* 0x24 */ u8 unknown24[4];
	/* 0x28 */ int durationC;
	/* 0x2c */ u8 unknown2c[0x444];
} pumaDamageCamera_t;

static void pumaSetDamageCamera(int slot)
{
	pumaDamageCamera_t *camera = (pumaDamageCamera_t *)0x0022cde0 + slot;

	camera->amplitude = 0.3f;
	camera->secondaryAmplitude = 0.1f;
	camera->falloff = 0.01f;
	camera->durationC = 24;
	camera->elapsed = 0;
	camera->durationA = 24;
	camera->durationB = 24;
}

/* Sarathos MP 0x00453750. DamageReact in the vehicle interface. */
void pumaDamageReact(Moby *moby)
{
	void (*rumble)(int, PAD *) = (void (*)(int, PAD *))0x004ad290;
	void (*playMobySound)(int, int, Moby *) = (void (*)(int, int, Moby *))0x0058f6d0;
	pumaVars_t *vars = moby->pVar;
	vehicleBase_t *vehicle = vars->vehicle;
	Player *driver = (Player *)vehicle->pDriver;
	Player *passenger;
	int slot = -1;

	if (driver && driver->isLocal) {
		int driverSlot = pumaGetPlayerSlot(driver);

		rumble(0x12, driver->pPad);
		pumaSetDamageCamera(driverSlot);
		vehicle = vars->vehicle;
	}
	passenger = (Player *)vehicle->pPassenger;
	if (passenger && passenger->isLocal) {
		rumble(0x12, passenger->pPad);
		slot = pumaGetPlayerSlot(passenger);
	}
	if (slot >= 0)
		pumaSetDamageCamera(slot);
	playMobySound(2, 0, moby);
}

/* Sarathos MP 0x00458558. The local physics callback remains retail. */
void pumaUpdateRemoteVehicle(Moby *moby)
{
	pumaVars_t *vars = moby->pVar;
	vehicleBase_t *vehicle = vars->vehicle;
	Player *driver = (Player *)vehicle->pDriver;
	float (*diffAngles)(float, float) = (float (*)(float, float))0x004d7570;
	void (*moveAngle)(float, float, float *, int) =
		(void (*)(float, float, float *, int))0x00505500;
	void (*accelerateAngle)(float, float, float, float, float *, float *, int) =
		(void (*)(float, float, float, float, float *, float *, int))0x00505580;
	void (*updatePhysics)(Moby *) = (void (*)(Moby *))0x00456300;
	const u8 *remoteState;
	float distance;
	float factor;
	float yaw;
	float yawSpeed;
	VECTOR delta;
	int axis;

	if (moby->subState == 11 && (vars->reset314 & 8))
		return;
	if (!(vehicle->flags & 2)) {
		remoteState = driver && !driver->isLocal ?
			*(const u8 *const *)((const u8 *)driver + 0x2f28) : 0;
		yaw = vehicle->netUpdatedRot[2];
		if (remoteState && (*(const u32 *)(remoteState + 0x14) & 4)) {
			const float *remotePos = (const float *)((const u8 *)driver + 0x3a20);

			for (axis = 0; axis < 3; ++axis)
				delta[axis] = remotePos[axis] - moby->pos[axis];
			distance = sqrtf(delta[0] * delta[0] + delta[1] * delta[1] + delta[2] * delta[2]);
			factor = 1.0f;
			if (distance < 1.5f)
				factor = 1.0f / 10.0f;
			else if (distance < 3.0f)
				factor = 1.75f / 10.0f;
			else if (distance < 5.0f)
				factor = 2.5f / 10.0f;
			for (axis = 0; axis < 3; ++axis)
				moby->pos[axis] += delta[axis] * factor;
			yaw = *(const float *)((const u8 *)driver + 0x3a58);
		} else {
			for (axis = 0; axis < 3; ++axis)
				moby->pos[axis] += (vehicle->netUpdatedPos[axis] - moby->pos[axis]) * 0.1f;
		}
		yawSpeed = diffAngles(moby->rot[2], vehicle->netUpdatedRot[2]) > 0.7853982f ? 120.0f : 10.0f;
		moveAngle(yaw, yawSpeed * 0.017453292f * 0.016666668f, &moby->rot[2], 0);
		if (!(vehicle->flags & 2)) {
			updatePhysics(moby);
			return;
		}
	}

	vector_copy(moby->pos, vehicle->drVars.Pos_Current);
	for (axis = 0; axis < 3; ++axis) {
		accelerateAngle(vehicle->netUpdatedRot[axis], 0.008f, 0.1f, 4.1666667f,
			&moby->rot[axis], &vars->reset380[axis], 0);
	}
}

/* Sarathos MP 0x004588c0 and 0x004589b0 use the same compression limit. */
static int pumaUpdateWheelCompression(pumaVars_t *vars, int wheel, float *compression)
{
	float previous = vars->previousWheelCompression[wheel];
	float current = vars->wheelCompression[wheel];
	float difference = previous - current;
	float magnitude = difference < 0.0f ? -difference : difference;

	if (magnitude < 0.0005f)
		return 0;
	if (difference > 0.16666667f)
		current = previous - 0.16666667f;
	vars->previousWheelCompression[wheel] = current;
	*compression = current;
	return 1;
}

static void pumaSetWheelRotation(pumaVars_t *vars, int manipulator, float halfAngle)
{
	float *rotation = (float *)((u8 *)vars + 0x430 + manipulator * 0x40);

	/* Retail passes the half angle in vf15 and stores the Y-axis quaternion. */
	union {
		float angle;
		u32 bits;
	} input;

	input.angle = halfAngle;
	__asm__ volatile(
		"vsub.xyzw $vf1, $vf0, $vf0\n\t"
		"qmtc2 %0, $vf15\n\t"
		"vcallms 0xc60\n\t"
		"vaddx.y $vf1, $vf1, $vf15\n\t"
		"vsuby.w $vf1, $vf1, $vf15\n\t"
		"sqc2 $vf1, 0(%1)\n\t"
		"qmtc2 $0, $vf21"
		: : "r"(input.bits), "r"(rotation) : "memory");
}

/* Sarathos MP 0x004588c0. */
void pumaUpdateFrontWheelCompression(pumaVars_t *vars, int wheel)
{
	float compression;

	if (pumaUpdateWheelCompression(vars, wheel, &compression))
		pumaSetWheelRotation(vars, wheel == 1, -(compression * 0.6f) * 0.5f);
}

/* Sarathos MP 0x004589b0. */
void pumaUpdateRearWheelCompression(pumaVars_t *vars, int wheel)
{
	float compression;
	int manipulator = wheel == 2 ? 2 : (wheel == 3 ? 3 : 0);

	if (pumaUpdateWheelCompression(vars, wheel, &compression))
		pumaSetWheelRotation(vars, manipulator, compression * 0.6f * 0.5f);
}

/* Sarathos MP 0x004599a8. Effects and unrecovered visual stages use retail. */
void pumaUpdateVisuals(Moby *moby)
{
	pumaVars_t *vars = moby->pVar;
	vehicleBase_t *vehicle = vars->vehicle;
	void (*decrementExplosionTimer)(int *) = (void (*)(int *))0x004d6db8;
	void (*decrementStopTimer)(u8 *) = (void (*)(u8 *))0x004d6e50;
	void (*playMobySound)(int, int, Moby *) = (void (*)(int, int, Moby *))0x0058f6d0;
	void (*queueHelp)(int, int, int) = (void (*)(int, int, int))0x004e3978;
	float (*randomRange)(float, float) = (float (*)(float, float))0x00500748;
	void (*spawnEffect)(Moby *, const float *, int, int, int) =
		(void (*)(Moby *, const float *, int, int, int))0x004546f8;
	void (*updateFirstVisualStage)(Moby *) = (void (*)(Moby *))0x004590b8;
	void (*updateTireEffects)(Moby *) = (void (*)(Moby *))0x00453e48;
	void (*updateNextVisualStage)(Moby *) = (void (*)(Moby *))0x00458aa8;
	void (*updateThirdVisualStage)(Moby *) = (void (*)(Moby *))0x00458ec8;
	void (*updateFourthVisualStage)(Moby *) = (void (*)(Moby *))0x00459398;
	void (*finishVisuals)(vehicleBase_t *, Moby *, int, const void *) =
		(void (*)(vehicleBase_t *, Moby *, int, const void *))0x0061a1d0;
	int timer = 0;
	int sinking = 0;

	if (moby->subState == 11) {
		sinking = 1;
		timer = vehicle->explodeTime;
		decrementExplosionTimer(&vehicle->explodeTime);
	} else if (moby->subState == 9 && (vars->reset314 & 8)) {
		sinking = 1;
		timer = vars->stopVisualTimer;
		decrementStopTimer(&vars->stopVisualTimer);
	}

	if (sinking) {
		if (timer >= 178) {
			if (timer == 180) {
				playMobySound(13, 0, moby);
				if (gameType == 0 && *(const int *)0x0021e698 == 0 &&
					*(const int *)0x0021de10 == 4)
					queueHelp(0x26c1, 0x6a, 2);
			}
			randomRange(-1.5f, 1.5f);
			randomRange(-1.5f, 1.5f);
			randomRange(-1.0f, 0.0f);
			spawnEffect(moby, (const float *)0x002225d0, 2, 20, 1);
		}
		moby->pos[2] -= 0.010000001f;
		moby->rot[1] += 0.0029088822f;
		moby->rot[0] += 0.0029088822f;
		vehicle->speed = 0.0f;
		*(u128 *)vehicle->vel = 0;
	}
	updateFirstVisualStage(moby);
	updateTireEffects(moby);
	updateNextVisualStage(moby);
	updateThirdVisualStage(moby);
	updateFourthVisualStage(moby);
	pumaUpdateFrontWheelCompression(vars, 0);
	pumaUpdateFrontWheelCompression(vars, 1);
	pumaUpdateRearWheelCompression(vars, 2);
	pumaUpdateRearWheelCompression(vars, 3);
	finishVisuals(vehicle, moby, 5, (const void *)0x00386520);
}


/* Sarathos MP 0x0045b088. Align the Moby basis to the hit surface. */
void pumaAlignToGround(Moby *moby)
{
	VECTOR from;
	VECTOR to;

	vector_add(from, moby->pos, moby->rMtx.v2);
	vector_scale(to, moby->rMtx.v2, -2.0f);
	vector_add(to, moby->pos, to);
	if (CollLine_Fix(from, to, 4, moby, 0)) {
		void (*decomposeRotation)(mtx3 *, VECTOR) =
			(void (*)(mtx3 *, VECTOR))0x00506738;

		vector_normalize(moby->rMtx.v2, CollLine_Fix_GetHitNormal());
		vector_outerproduct(moby->rMtx.v1, moby->rMtx.v2, moby->rMtx.v0);
		vector_outerproduct(moby->rMtx.v0, moby->rMtx.v1, moby->rMtx.v2);
		decomposeRotation(&moby->rMtx, moby->rot);
	}
}
