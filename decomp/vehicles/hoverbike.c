#include "shared.h"
#include <libdl/game.h>
#include <libdl/sound.h>

/* Sarathos MP update8276 pvar view. Unknown ranges are kept opaque. */
typedef struct hoverbikeVars {
	/* 0x000 */ u8 unknown000[0x50];
	/* 0x050 */ float displayedHealth;
	/* 0x054 */ int configuredHealth;
	/* 0x058 */ u8 unknown058[0x33];
	/* 0x08b */ u8 deletionRequested;
	/* 0x08c */ u8 unknown08c[0xe4];
	/* 0x170 */ vehicleBase_t *vehicle;
	/* 0x174 */ u8 unknown174[0xc];
	/* 0x180 */ VECTOR riderPosition;
	/* 0x190 */ VECTOR cameraOffset;
	/* 0x1a0 */ VECTOR cameraRotation;
	/* 0x1b0 */ u8 unknown1b0[0x1c];
	/* 0x1cc */ u8 stopTimer;
	/* 0x1cd */ u8 cameraSlot;
	/* 0x1ce */ u8 unknown1ce;
	/* 0x1cf */ u8 deathSoundPlayed;
	/* 0x1d0 */ u8 unknown1d0[4];
	/* 0x1d4 */ float groundProbeFraction;
	/* 0x1d8 */ u8 unknown1d8[0x1c];
	/* 0x1f4 */ float suspensionAmount;
	/* 0x1f8 */ float mountFraction;
	/* 0x1fc */ float suspensionVisual;
	/* 0x200 */ u8 unknown200[2];
	/* 0x202 */ u8 disableGroundAndMovement;
	/* 0x203 */ u8 unknown203;
	/* 0x204 */ short soundHandles[3];
	/* 0x20a */ u8 unknown20a[6];
	/* 0x210 */ u8 spawnMode;
	/* 0x211 */ u8 unknown211[3];
	/* 0x214 */ float riderYaw;
} hoverbikeVars_t;

#define HOVERBIKE_RULES (*(const int *)0x0021e698)
#define HOVERBIKE_LEVEL (*(const int *)0x0021de10)

int hoverbikeInit(Moby *moby, hoverbikeVars_t *vars);
u32 hoverbikeClearInput(Moby *moby, hoverbikeVars_t *vars);
u32 hoverbikeSteer(Moby *moby, hoverbikeVars_t *vars);
void hoverbikeIntegrateMovement(Moby *moby, hoverbikeVars_t *vars, int buttons);

static int hoverbikePlayerSlot(Player *player)
{
	int (**vtable)(Player *) = *(int (***)(Player *))((u8 *)player + 0x14);

	return vtable[0x4c / 4](player);
}

static void hoverbikeRotateOffset(Moby *moby, VECTOR result, const float *offset)
{
	int axis;

	for (axis = 0; axis < 3; ++axis) {
		result[axis] = moby->rMtx.v0[axis] * offset[0]
			+ moby->rMtx.v1[axis] * offset[1]
			+ moby->rMtx.v2[axis] * offset[2];
	}
	result[3] = 0.0f;
}

/* Sarathos MP 0x00465040, interface slot 0x88. */
vehicleBase_t *hoverbikeGetVehicleBase(Moby *moby)
{
	hoverbikeVars_t *vars = moby->pVar;

	return vars->vehicle;
}

/* Sarathos MP 0x00465250, interface slot 0x94.
 * Calls the still-retail steering, suspension, and contact solvers.
 */
void hoverbikeUpdatePhysics(Moby *moby)
{
	hoverbikeVars_t *vars = moby->pVar;
	vehicleBase_t *vehicle = vars->vehicle;
	int (*canBeginMount)(Moby *, hoverbikeVars_t *) =
		(int (*)(Moby *, hoverbikeVars_t *))0x00460ca8;
	int (*checkDismount)(Moby *, hoverbikeVars_t *) =
		(int (*)(Moby *, hoverbikeVars_t *))0x00460cb8;
	void (*beginMount)(Moby *, hoverbikeVars_t *) =
		(void (*)(Moby *, hoverbikeVars_t *))0x00460da8;
	void (*dismount)(Moby *, hoverbikeVars_t *) =
		(void (*)(Moby *, hoverbikeVars_t *))0x00460f70;
	void (*decrementTimer)(u8 *) = (void (*)(u8 *))0x004d6e50;
	float (*animationFrame)(Moby *) = (float (*)(Moby *))0x004f7930;
	void (*playSound)(int, int, Moby *) = (void (*)(int, int, Moby *))0x0058f6d0;
	Player *riders[2];
	float amount;
	int i;

	if (moby->subState == 11 && vars->disableGroundAndMovement)
		return;
	switch (moby->state) {
	case 2:
		if (canBeginMount(moby, vars))
			beginMount(moby, vars);
		break;
	case 3:
		if (checkDismount(moby, vars)) {
			dismount(moby, vars);
		} else if (animationFrame(((Player *)vehicle->pDriver)->pMoby) > 7.0f) {
			vars->mountFraction += 0.022727273f;
			if (vars->mountFraction >= 1.0f) {
				vars->mountFraction = 1.0f;
				playSound(2, 0, moby);
				mobySetState(moby, 4, -1);
				if (vehicle->pDriver)
					*((u8 *)vehicle->pDriver + 0x2663) = 0;
			}
		}
		hoverbikeClearInput(moby, vars);
		hoverbikeIntegrateMovement(moby, vars, 0);
		break;
	case 4:
		if (checkDismount(moby, vars)) {
			dismount(moby, vars);
			hoverbikeClearInput(moby, vars);
			hoverbikeIntegrateMovement(moby, vars, 0);
		} else {
			hoverbikeIntegrateMovement(moby, vars, hoverbikeSteer(moby, vars));
		}
		break;
	case 5:
		decrementTimer(&vars->stopTimer);
		if (canBeginMount(moby, vars))
			beginMount(moby, vars);
		hoverbikeClearInput(moby, vars);
		hoverbikeIntegrateMovement(moby, vars, 0);
		amount = 1.0f;
		for (i = 0; i < 3; ++i) {
			const u8 *contact = (const u8 *)0x0037a3c0 + i * 0xc0;

			if (contact[0xb9] && *(const float *)(contact + 0xb0) < amount)
				amount = *(const float *)(contact + 0xb0);
		}
		if (!vars->stopTimer && amount < 0.3f && vector_length(vehicle->vel) < 0.016666668f) {
			vehicle->speed = 0.0f;
			*(u128 *)vehicle->vel = 0;
			mobySetState(moby, 2, -1);
		}
		break;
	}
	if (vars->suspensionAmount < 0.0f) {
		amount = vars->suspensionVisual + 0.1f;
		vars->suspensionVisual = amount < -vars->suspensionAmount ? amount : -vars->suspensionAmount;
	} else {
		amount = vars->suspensionVisual - 0.15f;
		vars->suspensionVisual = amount > 0.18f ? amount : 0.18f;
	}
	if (vehicle->flags & 4) {
		riders[0] = (Player *)vehicle->pDriver;
		riders[1] = (Player *)vehicle->pPassenger;
		for (i = 0; i < 2; ++i) {
			if (riders[i] && riders[i]->isLocal) {
				float *position = (float *)((u8 *)riders[i] + 0x2f04);

				position[0] = moby->pos[0];
				position[1] = moby->pos[1];
				position[2] = moby->pos[2];
			}
		}
		vector_copy(vehicle->netLocalPos, moby->pos);
		vector_copy(vehicle->netLocalRot, moby->rot);
	}
}

static void hoverbikeUpdateMountCamera(Moby *moby, hoverbikeVars_t *vars)
{
	void (*updateCameraPosition)(int, u128) = (void (*)(int, u128))0x0049f9d8;
	void (*updateCameraRotation)(int, VECTOR) = (void (*)(int, VECTOR))0x0049fa40;
	float (*addAngles)(float, float) = (float (*)(float, float))0x004d7488;
	int slot = hoverbikePlayerSlot((Player *)vars->vehicle->pDriver);
	const float *offset = *(const float *const *)(slot == 0 ? 0x00221bc0 : 0x00221be0);
	float yawOffset = *(const float *)(slot == 0 ? 0x00221be4 : 0x00221be8);
	VECTOR riderOffset;
	VECTOR cameraPosition;

	hoverbikeRotateOffset(moby, riderOffset, offset);
	vector_add(vars->riderPosition, moby->pos, riderOffset);
	vars->riderYaw = addAngles(moby->rot[2], yawOffset);
	hoverbikeRotateOffset(moby, vars->cameraOffset, *(const float *const *)0x00221c00);
	vector_scale(riderOffset, riderOffset, 0.5f);
	vector_add(vars->cameraOffset, vars->cameraOffset, riderOffset);
	vars->cameraRotation[0] = 0.0f;
	vars->cameraRotation[1] = 0.2617994f;
	vars->cameraRotation[2] = addAngles(moby->rot[2], yawOffset * *(const float *)0x00221c04);
	vector_add(cameraPosition, vars->cameraOffset, moby->pos);
	updateCameraPosition(vars->cameraSlot, *(const u128 *)cameraPosition);
	updateCameraRotation(vars->cameraSlot, vars->cameraRotation);
}

static void hoverbikeUpdateLowHealth(vehicleBase_t *vehicle, hoverbikeVars_t *vars)
{
	Player *driver = (Player *)vehicle->pDriver;
	void (*queueHelp)(int, int, int) = (void (*)(int, int, int))0x004e3900;

	vars->displayedHealth = vehicle->hitPoints;
	if (!driver || (float)(vars->configuredHealth / 2) <= vehicle->hitPoints)
		return;
	if (gameType != 1) {
		queueHelp(0x2fa0, 0x675, 2);
	} else if (Settings.HelpTextOn && vehicle->hitPoints > 0.0f && driver->isLocal) {
		u32 (*hudFlags)(int) = (u32 (*)(int))0x005403a8;
		const char *(*getMessage)(int) = (const char *(*)(int))0x004e4180;
		void (*showMessage)(int, const char *, int) = (void (*)(int, const char *, int))0x00540140;
		u16 *shown = (u16 *)0x001f7274;

		if ((hudFlags(hoverbikePlayerSlot(driver)) & 0x20) && !*shown) {
			int slot = hoverbikePlayerSlot(driver);

			showMessage(slot, getMessage(0x339b), 180);
			if (*shown != 0xffff)
				++*shown;
		}
	}
}

static void hoverbikeUpdateTutorial(Moby *moby, hoverbikeVars_t *vars)
{
	int (*isBlocked)(void) = (int (*)(void))0x004b3fd0;
	void (*showTutorial)(int, int, void (*)(void)) =
		(void (*)(int, int, void (*)(void)))0x004e1f48;
	u16 *shown = (u16 *)0x001f6788;
	u32 *previousFrame = (u32 *)0x001f678c;
	u32 *levelFlags = (u32 *)0x001f6790;
	Player **players = (Player **)0x00344c38;
	u32 now = *(const u32 *)0x0021da70;
	int i;

	if (gameType == 1 || isBlocked() || *(const int *)0x0021ddb4 == 2 ||
		moby->state != 4 || !vars->vehicle || !vars->vehicle->pDriver || *shown)
		return;
	if (!*previousFrame) {
		if (now)
			*previousFrame = now;
		return;
	}
	if (now - *previousFrame < 61)
		return;
	if (*previousFrame < now)
		*previousFrame = now;
	showTutorial(0x326e, 6, (void (*)(void))0x0045ff88);
	if (*shown != 0xffff)
		++*shown;
	if (*previousFrame < *(const u32 *)0x0021da70)
		*previousFrame = *(const u32 *)0x0021da70;
	*levelFlags |= ((u32)1 << ((HOVERBIKE_LEVEL - 1) % 20 & 31)) | 0x80000000;
	for (i = 0; i < 10; ++i) {
		if (players[i])
			*(u16 *)((u8 *)players[i] + 0x3ba) = 30;
	}
}

static void hoverbikeSetBasis(Moby *moby);

static void hoverbikeUpdateRider(Moby *moby, hoverbikeVars_t *vars, Player *driver)
{
	void (*updateMountedRider)(Moby *) = (void (*)(Moby *))0x00460c20;
	float (*animationFrame)(Moby *) = (float (*)(Moby *))0x004f7930;
	float (*addAngles)(float, float) = (float (*)(float, float))0x004d7488;
	float (*subtractAngles)(float, float) = (float (*)(float, float))0x004d74d0;
	u128 (*lerpVector)(u128, u128, float) = (u128 (*)(u128, u128, float))0x00504cf0;
	float *riderYaw = (float *)((u8 *)driver + 0xb8);
	u128 *riderPosition = (u128 *)((u8 *)driver + 0xa0);
	VECTOR target;
	float triangle;

	if (moby->state != 3) {
		updateMountedRider(moby);
		return;
	}
	if (animationFrame(driver->pMoby) > 7.0f) {
		triangle = vars->mountFraction < 0.5f
			? 1.0f - 2.0f * vars->mountFraction
			: 2.0f * (vars->mountFraction - 0.5f);
		hoverbikeRotateOffset(moby, target, *(const float *const *)0x00221ba0);
		vector_add(target, moby->pos, target);
		target[2] += (1.0f - triangle * triangle) * 2.5f;
		*riderPosition = lerpVector(*(const u128 *)vars->riderPosition, *(const u128 *)target, vars->mountFraction);
		*riderYaw = addAngles(moby->rot[2], subtractAngles(vars->riderYaw, moby->rot[2])
			* (1.0f - vars->mountFraction));
	} else {
		*riderPosition = *(const u128 *)vars->riderPosition;
		*riderYaw = vars->riderYaw;
	}
	*(u128 *)driver->pMoby->pos = *riderPosition;
	driver->pMoby->rot[2] = *riderYaw;
	hoverbikeSetBasis(driver->pMoby);
}

/* Sarathos MP 0x0045ffc8, update8276. C candidate; engine calls are retail. */
void hoverbikeUpdate(Moby *moby)
{
	hoverbikeVars_t *vars = moby->pVar;
	vehicleBase_t *vehicle;
	int wasInitialized = moby->state != 0;
	int (*trySpawn)(Moby *, int, int) = (int (*)(Moby *, int, int))0x0061bb60;
	void (*beginMount)(Moby *, hoverbikeVars_t *) =
		(void (*)(Moby *, hoverbikeVars_t *))0x00460da8;
	void (*finishMount)(Moby *) = (void (*)(Moby *))0x00467308;
	void (*playSound)(int, int, Moby *) = (void (*)(int, int, Moby *))0x0058f6d0;
	void (*updateGround)(Moby *, float, float, float) =
		(void (*)(Moby *, float, float, float))0x00504058;
	void (*registerDraw)(void *, void (*)(Moby *), Moby *) =
		(void (*)(void *, void (*)(Moby *), Moby *))0x004c4650;
	void (*updateSound)(Moby *, hoverbikeVars_t *) =
		(void (*)(Moby *, hoverbikeVars_t *))0x00464ab0;

	if (!wasInitialized && !hoverbikeInit(moby, vars))
		return;

	if (moby->state == 1) {
		if (!trySpawn(moby, vars->spawnMode == 0xff, vars->spawnMode == 2))
			return;
		beginMount(moby, vars);
		if (*(const int *)0x0021ea64)
			finishMount(moby);
		else
			hoverbikeUpdateMountCamera(moby, vars);
	}
	if (vars->deletionRequested == 1) {
		if (gameType == 1) {
			moby->subState = 8;
			vars->deletionRequested = 0;
		} else {
			mobyDestroy(moby);
		}
		return;
	}

	vehicle = vars->vehicle;
	if (vehicle)
		hoverbikeUpdateLowHealth(vehicle, vars);
	if (moby->subState == 10) {
		if (!vars->deathSoundPlayed) {
			playSound(7, 0, moby);
			soundKillByHandle(vars->soundHandles[2]);
			soundKillByHandle(vars->soundHandles[1]);
			soundKillByHandle(vars->soundHandles[0]);
			vars->deathSoundPlayed = 1;
		}
		return;
	}
	hoverbikeUpdateTutorial(moby, vars);
	if (vehicle->pDriver)
		hoverbikeUpdateRider(moby, vars, (Player *)vehicle->pDriver);
	if (vehicle->hitPoints <= 0.0f)
		return;
	if (!vars->disableGroundAndMovement) {
		float ground = -1.0f;

		if (!vehicle->inAir)
			ground = moby->pos[2] + moby->rMtx.v2[2] * (0.25f - 2.0f * vars->groundProbeFraction);
		updateGround(moby, 24.0f, ground, 1.5f);
	}
	if (((unsigned)moby->state - 3 < 2) && moby->drawn && vehicle->hitPoints > 0.0f)
		registerDraw((void *)0x0022251c, (void (*)(Moby *))0x004677f0, moby);
	if (wasInitialized)
		updateSound(moby, vars);
}

/* Sarathos MP 0x00467288. */
float hoverbikeGetExitGroundHeight(Moby *moby)
{
	return moby->pos[2];
}

/* Sarathos MP 0x00467298. */
int hoverbikeCheckSpecialEnterRules(Moby *moby)
{
	return ((const u8 *)moby->pVar)[0x20e] == 0;
}

/* Sarathos MP 0x004672a8. */
int hoverbikeCheckSpecialExitRules(Moby *moby)
{
	if (((const u8 *)moby->pVar)[0x211])
		return 0;
	return moby->state != 3;
}

/* Sarathos MP 0x004672d0. */
void hoverbikeSetAutoSpawn(Moby *moby, u8 enabled)
{
	((u8 *)moby->pVar)[0x20f] = enabled;
}

/* Sarathos MP 0x004672e0. Only the driver's seat participates. */
int hoverbikeIsPlayerLockedIn(Moby *moby)
{
	hoverbikeVars_t *vars = moby->pVar;

	return vars->vehicle->pDriver && ((const u8 *)vars)[0x211];
}

static void hoverbikeSetBasis(Moby *moby)
{
	float sx = sinf(moby->rot[0]);
	float cx = cosf(moby->rot[0]);
	float sy = sinf(moby->rot[1]);
	float cy = cosf(moby->rot[1]);
	float sz = sinf(moby->rot[2]);
	float cz = cosf(moby->rot[2]);

	moby->rMtx.v0[0] = cy * cz;
	moby->rMtx.v0[1] = cy * sz;
	moby->rMtx.v0[2] = -sy;
	moby->rMtx.v0[3] = 0.0f;
	moby->rMtx.v1[0] = cz * sx * sy - cx * sz;
	moby->rMtx.v1[1] = cx * cz + sx * sy * sz;
	moby->rMtx.v1[2] = cy * sx;
	moby->rMtx.v1[3] = 0.0f;
	moby->rMtx.v2[0] = cx * sy * cz + sx * sz;
	moby->rMtx.v2[1] = -cz * sx + cx * sy * sz;
	moby->rMtx.v2[2] = cx * cy;
	moby->rMtx.v2[3] = 0.0f;
}

/* Sarathos MP 0x00465050, interface slot 0x90. */
void hoverbikeReinitPhysics(Moby *moby)
{
	hoverbikeVars_t *vars = moby->pVar;
	vehicleBase_t *vehicle = vars->vehicle;
	u8 *data = (u8 *)vars;
	int offset;

	moby->modeBits &= 0xfffd;
	hoverbikeSetBasis(moby);
	*(u128 *)vehicle->vel = 0;
	vehicle->speed = 0.0f;
	vehicle->hitPoints = (float)vars->configuredHealth;
	vehicle->maxHP = vehicle->hitPoints;
	for (offset = 0x1b0; offset <= 0x1c8; offset += 4)
		*(u32 *)(data + offset) = 0;
	vars->stopTimer = 0;
	data[0x200] = 0;
	vars->disableGroundAndMovement = 0;
	vehicle->whichGun = 0;
	vehicle->inAir = 0;
	*(u32 *)(data + 0x1d8) = 0;
	data[0x203] = 2;
	vars->soundHandles[2] = -1;
	vars->deathSoundPlayed = 0;
	for (offset = 0x1dc; offset <= 0x1fc; offset += 4)
		*(u32 *)(data + offset) = 0;
	vars->soundHandles[0] = -1;
	vars->soundHandles[1] = -1;
	mobySetState(moby, 2, -1);
}

/* Sarathos MP 0x00460850. */
int hoverbikeInit(Moby *moby, hoverbikeVars_t *vars)
{
	u8 *data = (u8 *)vars;
	const signed char *const *options = (const signed char *const *)0x0021dff0;
	void (*setupMoby)(Moby *, int) = (void (*)(Moby *, int))0x005cd9a8;
	vehicleBase_t *(*createBase)(int, Moby *) = (vehicleBase_t *(*)(int, Moby *))0x00614d80;
	void (*setupHealth)(vehicleBase_t *, float, float, float) =
		(void (*)(vehicleBase_t *, float, float, float))0x00614f10;
	void (*attachManipulator)(Moby *, int, void *) = (void (*)(Moby *, int, void *))0x004f7fe8;
	int i;

	if (data[0x212] && (gameType != 0 || HOVERBIKE_RULES != 1)) {
		mobyDestroy(moby);
		return 0;
	}
	moby->updateDist = (char)0xff;
	moby->drawDist = 0x1ff;
	moby->modeBits |= 0x100;
	moby->scale = moby->pClass->gScale * 1.2f;
	hoverbikeSetBasis(moby);
	*(float **)data = &vars->displayedHealth;
	moby->modeBits |= 0x5020;
	if (gameType != 1)
		*(u32 *)(data + 0x10) = 0;
	data[0x8c] = 3;
	*(float *)(data + 0x64) = 0.5f;
	moby->triggers &= 0xe7;
	setupMoby(moby, -1);
	vars->vehicle = createBase(MOBY_ID_VEHICLE_HOVERBIKE, moby);
	if (gameType == 1)
		setupHealth(vars->vehicle, 75.0f, 7.0f, 0.0f);
	else
		setupHealth(vars->vehicle, 100.0f, 2.0f, 0.0f);
	vars->cameraSlot = 0x40;
	attachManipulator(moby, 4, data + 0x2a0);
	attachManipulator(moby, 7, data + 0x2e0);
	attachManipulator(moby, 5, data + 0x320);
	attachManipulator(moby, 8, data + 0x360);
	attachManipulator(moby, 6, data + 0x3a0);
	attachManipulator(moby, 2, data + 0x220);
	attachManipulator(moby, 3, data + 0x260);
	for (i = 0; i < 3; ++i) {
		attachManipulator(moby, i + 10, data + 0x3e0 + i * 0x40);
		attachManipulator(moby, i + 13, data + 0x4a0 + i * 0x40);
		attachManipulator(moby, i + 16, data + 0x560 + i * 0x40);
	}
	hoverbikeReinitPhysics(moby);
	if (gameType == 1 && data[0x20f] && !(*options)[2])
		data[0x20f] = 0;
	if (!data[0x20f])
		moby->subState = 8;
	if (vars->spawnMode)
		mobySetState(moby, 1, -1);
	return 1;
}

/* Sarathos MP 0x00467200, interface slot 0xa8. */
void hoverbikeUpdateVisuals(Moby *moby)
{
	hoverbikeVars_t *vars = moby->pVar;
	int (*shouldUpdateEffects)(Moby *) = (int (*)(Moby *))0x00461a08;
	void (*updateEffects)(Moby *, hoverbikeVars_t *) =
		(void (*)(Moby *, hoverbikeVars_t *))0x00466f30;
	void (*updateStoppedVisuals)(vehicleBase_t *, Moby *, int, const void *) =
		(void (*)(vehicleBase_t *, Moby *, int, const void *))0x0061a1d0;

	if (shouldUpdateEffects(moby))
		updateEffects(moby, vars);
	if (moby->subState == 9)
		updateStoppedVisuals(vars->vehicle, moby, 5, (const void *)0x00386a90);
	((void (*)(Moby *))0x00465e50)(moby);
	((void (*)(Moby *))0x00466108)(moby);
	((void (*)(Moby *))0x00466388)(moby);
}

/* Sarathos MP 0x00465ae8, interface slot 0xa4. */
void hoverbikeUpdateRemoteVehicle(Moby *moby)
{
	hoverbikeVars_t *vars = moby->pVar;
	vehicleBase_t *vehicle = vars->vehicle;
	Player *driver = (Player *)vehicle->pDriver;
	float (*diffAngles)(float, float) = (float (*)(float, float))0x004d7570;
	void (*moveAngle)(float, float, float *, int) =
		(void (*)(float, float, float *, int))0x00505500;
	void (*accelerateAngle)(float, float, float, float, float *, float *, int) =
		(void (*)(float, float, float, float, float *, float *, int))0x00505580;
	const u8 *remoteState;
	VECTOR delta;
	float yaw;
	float yawSpeed;
	int axis;

	if (moby->subState == 11 && vars->disableGroundAndMovement)
		return;
	if (!(vehicle->flags & 2)) {
		remoteState = driver && !driver->isLocal ?
			*(const u8 *const *)((const u8 *)driver + 0x2f28) : 0;
		yaw = vehicle->netUpdatedRot[2];
		if (remoteState && (*(const u32 *)(remoteState + 0x14) & 4)) {
			const float *remotePos = (const float *)((const u8 *)driver + 0x3a20);
			float factor = 1.0f;
			float distance;

			for (axis = 0; axis < 3; ++axis)
				delta[axis] = remotePos[axis] - moby->pos[axis];
			distance = sqrtf(delta[0] * delta[0] + delta[1] * delta[1] + delta[2] * delta[2]);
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
			hoverbikeUpdatePhysics(moby);
			return;
		}
	}

	vector_copy(moby->pos, vehicle->drVars.Pos_Current);
	for (axis = 0; axis < 3; ++axis) {
		accelerateAngle(vehicle->netUpdatedRot[axis], 0.08f, 0.1f, 8.333333f,
			&moby->rot[axis], (float *)((u8 *)vars + 0x1c0) + axis, 0);
	}
}

/* Sarathos MP 0x004657d0, interface slot 0x9c. */
void hoverbikeUpdateDriverAttack(Moby *moby)
{
	hoverbikeVars_t *vars = moby->pVar;
	vehicleBase_t *vehicle = vars->vehicle;
	Player *driver = (Player *)vehicle->pDriver;
	u8 *fireTimer = (u8 *)vars + 0x200;
	void (*updateCamera)(Moby *, hoverbikeVars_t *) =
		(void (*)(Moby *, hoverbikeVars_t *))0x00460fe0;
	Moby *(*findTarget)(Player *, u128, VECTOR, int, int, float, float, float, float, float) =
		(Moby *(*)(Player *, u128, VECTOR, int, int, float, float, float, float, float))0x005f6350;
	void (*drawTarget)(int, Moby *, u32, u128, int, int, int,
		float, float, float, float, float, float, float) =
		(void (*)(int, Moby *, u32, u128, int, int, int,
			float, float, float, float, float, float, float))0x004b36d0;
	void (*spawnShot)(Player *, int, u8, Moby *, VECTOR, int) =
		(void (*)(Player *, int, u8, Moby *, VECTOR, int))0x0061d888;
	void (*decrementTimer)(u8 *) = (void (*)(u8 *))0x004d6e50;
	VECTOR origin;
	VECTOR forward;
	VECTOR aimPoint;
	Moby *target;

	if (vars->cameraSlot != 0x40 && vars->cameraSlot != 0x7f)
		updateCamera(moby, vars);
	if (!driver->isLocal || vehicle->hitPoints <= 0.0f || moby->state == 3 ||
		moby->subState == 10 || moby->subState == 11 || moby->subState == 7 || moby->subState == 8)
		return;

	moby->collData = 0;
	vector_copy(forward, vehicle->pMoby->rMtx.v0);
	vector_scale(origin, vehicle->pMoby->rMtx.v2, 0.5f);
	vector_add(origin, moby->pos, origin);
	target = findTarget(driver, *(const u128 *)origin, forward, 0, 0,
		0.08726646f, 0.34906584f, 70.0f, 0.6981317f, 0.2617994f);
	moby->collData = *(int *const *)((const u8 *)moby->pClass + 0x10);
	if (!target) {
		vector_scale(aimPoint, forward, 70.0f);
		vector_add(aimPoint, origin, aimPoint);
	} else {
		const u8 *targetVars = (const u8 *)mobyGetTargetVars(target);
		float height = targetVars ? *(const float *)(targetVars + 0x14) : 0.1f;
		VECTOR cameraDelta;
		float reticuleScale;

		vector_subtract(cameraDelta, driver->camera->pos, target->pos);
		reticuleScale = 0.9f - vector_length(cameraDelta) / 150.0f * 0.65f;
		vector_scale(aimPoint, target->rMtx.v2, height);
		vector_add(aimPoint, target->pos, aimPoint);
		if (driver->isLocal) {
			drawTarget(hoverbikePlayerSlot(driver), moby, 0xff0f0fff,
				*(const u128 *)aimPoint, 0x26, -1, 4,
				reticuleScale < 0.0f ? -reticuleScale : reticuleScale,
				0.0f, 90.0f, 0.5f, 0.5f, 40.0f, 40.0f);
		}
	}
	if ((driver->pPad->bits & 0x28) && *fireTimer == 0 && driver->timers.noInput == 0) {
		spawnShot(driver, 0x11, (u8)vehicle->whichGun, target, aimPoint, 0);
		vehicle->whichGun ^= 1;
		*fireTimer = 4;
	}
	decrementTimer(fireTimer);
}

/* Sarathos MP 0x00461818. */
u32 hoverbikeClearInput(Moby *moby, hoverbikeVars_t *vars)
{
	float *input = (float *)0x0037a630;
	void (*smooth)(float *, float, float, float, float) =
		(void (*)(float *, float, float, float, float))0x00505940;
	int i;

	smooth((float *)((u8 *)vars + 0x1c8), 0.0f, 0.0014544411f, 0.0014544411f, 0.14544411f);
	input[5] = 0.0f;
	for (i = 0; i < 5; ++i)
		input[i] = 0.0f;
	vars->suspensionAmount = 0.0f;
	*(float *)((u8 *)vars + 0x1f0) = 0.0f;
	return 0;
}

/* Sarathos MP 0x00464938. Collision and contact stages remain retail. */
void hoverbikeIntegrateMovement(Moby *moby, hoverbikeVars_t *vars, int buttons)
{
	vehicleBase_t *vehicle = vars->vehicle;
	float contactA;
	float contactB;
	float contactC[2];
	int axis;

	((void (*)(Moby *, hoverbikeVars_t *))0x004627a8)(moby, vars);
	((void (*)(Moby *, hoverbikeVars_t *))0x00462d18)(moby, vars);
	((void (*)(Moby *, hoverbikeVars_t *))0x00463490)(moby, vars);
	((void (*)(Moby *, hoverbikeVars_t *))0x00463668)(moby, vars);
	((void (*)(Moby *, hoverbikeVars_t *))0x004638f0)(moby, vars);
	((void (*)(Moby *, hoverbikeVars_t *))0x00463c68)(moby, vars);
	((void (*)(Moby *, hoverbikeVars_t *, float *, float *, float *))0x00463ed0)(
		moby, vars, &contactA, &contactB, contactC);
	((void (*)(Moby *, hoverbikeVars_t *, int, float *))0x00464028)(moby, vars, buttons, &contactA);
	((void (*)(Moby *, hoverbikeVars_t *, int, float *))0x00464178)(moby, vars, buttons, &contactB);
	((void (*)(Moby *, hoverbikeVars_t *, int, float *))0x00464300)(moby, vars, buttons, contactC);
	((void (*)(Moby *, hoverbikeVars_t *, float, float, float))0x00463f50)(
		moby, vars, contactA, contactB, contactC[0]);
	((void (*)(Moby *, hoverbikeVars_t *, int))0x00464308)(moby, vars, buttons);
	for (axis = 0; axis < 3; ++axis)
		moby->pos[axis] += vehicle->vel[axis];
	((void (*)(Moby *, hoverbikeVars_t *))0x00461b98)(moby, vars);
	vehicle->speed = vector_length(vehicle->vel);
}

static float hoverbikeClampStick(float value)
{
	if (value < -1.0f)
		return -1.0f;
	if (value > 1.0f)
		return 1.0f;
	return value;
}

/* Sarathos MP 0x004612c0. Normalize pad axes and calculate steering. */
u32 hoverbikeSteer(Moby *moby, hoverbikeVars_t *vars)
{
	Player *driver = (Player *)vars->vehicle->pDriver;
	u8 *data = (u8 *)vars;
	float *input = (float *)0x0037a630;
	const float *sticks;
	const int *cameraAzimuth = (const int *)0x00171e78;
	u32 buttons;
	float steering;
	float steerScale;
	float tilt;
	float rate;
	float desired;
	int pair;
	int firstPerson;
	void (*approach)(float *, float, float) = (void (*)(float *, float, float))0x00504db0;
	void (*smooth)(float *, float, float, float, float) =
		(void (*)(float *, float, float, float, float))0x00505940;
	void (*decrementTimer)(u8 *) = (void (*)(u8 *))0x004d6e50;

	if (!driver || *(const u16 *)((const u8 *)driver + 0x3ba))
		return hoverbikeClearInput(moby, vars);
	sticks = (const float *)((const u8 *)driver->pPad + 0x100);
	for (pair = 0; pair < 4; pair += 2) {
		float x = sticks[pair];
		float y = sticks[pair + 1];
		float absX = x < 0.0f ? -x : x;
		float absY = y < 0.0f ? -y : y;
		float length = sqrtf(x * x + y * y);
		int major = absX > absY ? pair : pair + 1;
		int minor = major == pair ? pair + 1 : pair;

		if (length < 0.01f) {
			input[pair] = x;
			input[pair + 1] = y;
		} else {
			float majorValue = sticks[major];
			float magnitude = majorValue < 0.0f ? -majorValue : majorValue;

			input[major] = hoverbikeClampStick(majorValue > 0.0f ? length : -length);
			input[minor] = hoverbikeClampStick(sticks[minor] * (length / magnitude));
		}
	}
	steering = hoverbikeClampStick(-input[0]);
	firstPerson = Settings.FirstPersonModeOn[driver->mpIndex];
	if (firstPerson && cameraAzimuth[firstPerson * 10 + driver->mpIndex])
		steering = -steering;
	input[4] = steering;
	*(float *)(data + 0x1f0) = steering;
	buttons = driver->pPad->bits;
	tilt = 0.0f;
	if (((buttons & 3) == 1 && steering > 0.0f) ||
		((buttons & 3) == 2 && steering < 0.0f))
		tilt = 1.0f;
	else if ((input[2] < 0.0f && steering > 0.0f) || (input[2] > 0.0f && steering < 0.0f))
		tilt = input[2] < 0.0f ? -input[2] : input[2];
	approach((float *)(data + 0x218), 1.0f + tilt * 0.5f, 0.016666668f);
	approach((float *)(data + 0x21c), 1.0f + (input[3] > 0.0f ? input[3] : 0.0f), 0.016666668f);
	if (steering > 0.99f || steering < -0.99f) {
		if (data[0x20d] < 30)
			++data[0x20d];
	} else {
		decrementTimer(data + 0x20d);
	}
	steerScale = *(float *)(data + 0x218) * *(float *)(data + 0x21c)
		* (1.0f + ((float)data[0x20d] / 30.0f) * 0.5f);
	if (steerScale > 5.0f)
		steerScale = 5.0f;
	desired = steering * 0.14544411f * steerScale;
	rate = (1.0f + (steerScale - 1.0f) * 0.25f) * 0.0014544411f;
	tilt = *(float *)(data + 0x1c8);
	if (desired != 0.0f || rate <= (tilt < 0.0f ? -tilt : tilt))
		smooth((float *)(data + 0x1c8), desired, rate, rate, 0.14544411f);
	else
		*(float *)(data + 0x1c8) = 0.0f;
	if (data[0x1ce]) {
		input[5] = 0.0f;
		vars->suspensionAmount = 0.0f;
		return buttons & 0x28;
	}
	tilt = (buttons & 3) == 1 ? -1.0f : ((buttons & 3) == 2 ? 1.0f : 0.0f);
	input[5] = hoverbikeClampStick(tilt + input[2]);
	vars->suspensionAmount = input[3];
	return buttons & 0x6f;
}
