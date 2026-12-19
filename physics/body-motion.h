#ifndef DEADLOCKED_VEHICLE_BODY_MOTION_H
#define DEADLOCKED_VEHICLE_BODY_MOTION_H

/*
 * Basis rows are the vehicle's forward, side and up axes in world space.
 * Only the first three lanes are XYZ. The fourth lane is preserved.
 * Positive throttle is reverse in the Hoverbike's normalized input.
 */
void vehicleHoverbikeBodyMotion(float velocity[4], const float basis[3][4],
	float throttle, float lateral, float steeringVelocity);

#endif
