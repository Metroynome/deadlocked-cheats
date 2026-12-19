#include "shared.h"

/* Sarathos MP 0x005cf2e0; original virtual method is empty. */
void vehicleInitInstance(vehicleBase_t *vehicle)
{
}

/* Sarathos MP 0x005cf2e8; original virtual method is empty. */
void vehicleUpdate(vehicleBase_t *vehicle)
{
}

/* Sarathos MP 0x0061bf80. */
Moby *vehicleGetMoby(vehicleBase_t *vehicle)
{
	return vehicle->pMoby;
}

/* Sarathos MP 0x0061bf50; team 10 is never friendly, even to itself. */
int vehicleFriendlyToTeam(vehicleBase_t *vehicle, int team)
{
	#ifdef VEHICLE_RETAIL_MATCH_COMPILER
	int ownTeam = vehicle->teamNum;
	int friendly = 0;

	if (ownTeam != 10) {
		register int equal __asm__("$2") = ownTeam == team;

		__asm__("" : "+r"(equal));
		friendly = equal;
	}
	return friendly;
#else
	return vehicle->teamNum != 10 && vehicle->teamNum == team;
#endif
}

/* Sarathos MP 0x0061bf78. */
int vehicleGetTeam(vehicleBase_t *vehicle)
{
	return vehicle->teamNum;
}

/* Sarathos MP 0x005cf2c8; inherited Guber virtual method is empty. */
void vehicleNotifyChildSpawned(Guber *guber, Guber *child)
{
}

/*
 * HandleEvent (0x006160c8) is not replaced here yet. It dispatches all 16
 * network event cases, including seat arbitration, damage and repair FX.
 * Do not install a replacement vtable until this method is recovered.
 * Full original table and decompiler evidence are in evidence/.
 */
