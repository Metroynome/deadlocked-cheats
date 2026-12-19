#include "body-motion.h"

#include <math.h>

static float vehicleApproachZero(float value, float step)
{
	if (value > 0.0f)
		return fmaxf(0.0f, value - step);
	return fminf(0.0f, value + step);
}

/* Sarathos 0x00464028. Forward/reverse acceleration in body coordinates. */
static float hoverbikeForwardVelocity(float velocity, float throttle)
{
	velocity = vehicleApproachZero(velocity, 0.0011111111f);
	if (throttle > 0.0f) {
		float deceleration = velocity > 0.0f ? 0.008333334f : 0.0027777778f;
		float limit = fmaxf(-0.13333334f, fminf(velocity - throttle * deceleration,
			-0.13333334f * throttle));

		return fmaxf(velocity - throttle * deceleration, limit);
	} else {
		float accelerated = velocity + -throttle * 0.009722223f;
		float limit = fminf(0.40000004f, fmaxf(accelerated, -0.40000004f * throttle));

		return fminf(accelerated, limit);
	}
}

/* Sarathos 0x00464178. Lateral velocity and counter-steer response. */
static float hoverbikeSideVelocity(float velocity, float lateral, float steeringVelocity)
{
	float damping = steeringVelocity * velocity < 0.0f ? 0.004166667f : 0.0016666667f;

	if (lateral < 0.0f) {
		if (velocity > 0.16666667f)
			return fmaxf(0.16666667f, velocity - 0.0033333334f);
		if (velocity < 0.0f)
			velocity += damping;
		return fminf(0.16666667f, velocity + 0.0069444445f);
	}
	if (lateral > 0.0f) {
		if (velocity < -0.16666667f)
			return fminf(-0.16666667f, velocity + 0.0033333334f);
		if (velocity > 0.0f)
			velocity -= damping;
		return fmaxf(-0.16666667f, velocity - 0.0069444445f);
	}
	return vehicleApproachZero(velocity, damping);
}

/* Sarathos 0x00463ed0 and 0x00463f50, with the two input stages between them. */
void vehicleHoverbikeBodyMotion(float velocity[4], const float basis[3][4],
	float throttle, float lateral, float steeringVelocity)
{
	float local[3];
	float speed;
	int i;

	for (i = 0; i < 3; ++i) {
		local[i] = velocity[0] * basis[i][0] + velocity[1] * basis[i][1]
			+ velocity[2] * basis[i][2];
	}
	local[0] = hoverbikeForwardVelocity(local[0], throttle);
	local[1] = hoverbikeSideVelocity(local[1], lateral, steeringVelocity);
	for (i = 0; i < 3; ++i) {
		velocity[i] = local[0] * basis[0][i] + local[1] * basis[1][i]
			+ local[2] * basis[2][i];
	}
	speed = sqrtf(velocity[0] * velocity[0] + velocity[1] * velocity[1]
		+ velocity[2] * velocity[2]);
	if (speed > 0.4166667f) {
		float factor = 0.4166667f / speed;

		for (i = 0; i < 3; ++i)
			velocity[i] *= factor;
	}
}
