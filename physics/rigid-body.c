#include <math.h>
#include "rigid-body.h"

static physicsVec_t add(physicsVec_t a, physicsVec_t b)
{
	return (physicsVec_t){a.x + b.x, a.y + b.y, a.z + b.z};
}

static physicsVec_t scale(physicsVec_t a, float s)
{
	return (physicsVec_t){a.x * s, a.y * s, a.z * s};
}

static float dot(physicsVec_t a, physicsVec_t b)
{
	return a.x * b.x + a.y * b.y + a.z * b.z;
}

static physicsVec_t cross(physicsVec_t a, physicsVec_t b)
{
	return (physicsVec_t){
		a.y * b.z - a.z * b.y,
		a.z * b.x - a.x * b.z,
		a.x * b.y - a.y * b.x
	};
}

static physicsVec_t rotate(physicsQuat_t q, physicsVec_t v)
{
	physicsVec_t twiceCross = scale(cross(q.vector, v), 2.0f);
	return add(add(v, scale(twiceCross, q.scalar)), cross(q.vector, twiceCross));
}

static physicsVec_t angularResponse(const physicsBody_t *body, physicsVec_t torque)
{
	physicsQuat_t inverse = {scale(body->orientation.vector, -1.0f),
		body->orientation.scalar};
	physicsVec_t local = rotate(inverse, torque);

	local.x *= body->inverseInertia.x;
	local.y *= body->inverseInertia.y;
	local.z *= body->inverseInertia.z;
	return rotate(body->orientation, local);
}

static float responseAlong(const physicsBody_t *body, physicsVec_t arm,
	physicsVec_t direction, float targetSpeed)
{
	physicsVec_t axis = cross(arm, direction);
	physicsVec_t pointVelocity = add(body->velocity, cross(body->angularVelocity, arm));
	float inverseEffectiveMass = body->inverseMass + dot(axis, angularResponse(body, axis));

	return (targetSpeed - dot(pointVelocity, direction)) / inverseEffectiveMass;
}

static void applyImpulse(physicsBody_t *body, physicsVec_t arm, physicsVec_t impulse)
{
	body->velocity = add(body->velocity, scale(impulse, body->inverseMass));
	body->angularVelocity = add(body->angularVelocity, angularResponse(body, cross(arm, impulse)));
}

static void solveContact(physicsBody_t *body, const physicsContact_t *contact, float dt)
{
	physicsVec_t arm = add(contact->point, scale(body->position, -1.0f));
	float separationSpeed = fminf(2.0f, fmaxf(contact->penetration - 0.005f, 0.0f) * 0.2f / dt);
	float normalImpulse = responseAlong(body, arm, contact->normal, separationSpeed);
	float forwardGrip;
	float forwardLimit;
	float forwardImpulse;
	float lateralLimit;
	float lateralImpulse;
	float gripUsed;
	physicsVec_t side;

	if (normalImpulse <= 0.0f)
		return;

	applyImpulse(body, arm, scale(contact->normal, normalImpulse));
	side = cross(contact->normal, contact->forward);
	forwardGrip = contact->longitudinalGrip * normalImpulse;
	forwardLimit = fminf(forwardGrip, contact->driveImpulseLimit);
	lateralLimit = contact->lateralGrip * normalImpulse;

	forwardImpulse = responseAlong(body, arm, contact->forward, contact->targetSpeed);
	forwardImpulse = fmaxf(-forwardLimit, fminf(forwardLimit, forwardImpulse));
	applyImpulse(body, arm, scale(contact->forward, forwardImpulse));

	/* Reserve the remaining portion of the contact's friction ellipse. */
	gripUsed = forwardGrip > 0.0f ? forwardImpulse / forwardGrip : 0.0f;
	lateralLimit *= sqrtf(fmaxf(0.0f, 1.0f - gripUsed * gripUsed));
	lateralImpulse = responseAlong(body, arm, side, 0.0f);
	lateralImpulse = fmaxf(-lateralLimit, fminf(lateralLimit, lateralImpulse));
	applyImpulse(body, arm, scale(side, lateralImpulse));
}

void physicsStepBody(physicsBody_t *body, const physicsContact_t *contacts,
	int contactCount, physicsVec_t gravity, float dt)
{
	physicsQuat_t q;
	physicsVec_t delta;
	float invLength;

	if (dt <= 0.0f || body->inverseMass <= 0.0f)
		return;

	body->velocity = add(body->velocity, scale(gravity, dt));
	for (int i = 0; i < contactCount; ++i)
		solveContact(body, &contacts[i], dt);

	body->position = add(body->position, scale(body->velocity, dt));
	q = body->orientation;
	delta = scale(body->angularVelocity, 0.5f * dt);
	q.scalar -= dot(delta, q.vector);
	q.vector = add(q.vector, add(scale(delta, body->orientation.scalar), cross(delta, q.vector)));
	invLength = 1.0f / sqrtf(dot(q.vector, q.vector) + q.scalar * q.scalar);
	body->orientation = (physicsQuat_t){scale(q.vector, invLength), q.scalar * invLength};
}

void physicsStepHoverbike(physicsBody_t *body, const physicsHoverSupport_t *supports,
	int supportCount, const physicsContact_t *contacts, int contactCount,
	physicsVec_t gravity, float dt)
{
	physicsBody_t initial = *body;

	if (dt <= 0.0f || body->inverseMass <= 0.0f)
		return;

	for (int i = 0; i < supportCount; ++i) {
		const physicsHoverSupport_t *support = &supports[i];
		float compression = support->rideHeight - support->distance;
		physicsVec_t arm;
		physicsVec_t pointVelocity;
		float normalSpeed;
		float force;

		if (compression <= 0.0f || support->maxForce <= 0.0f)
			continue;

		/* All springs sample the same velocities so probe order cannot
		 * create torque at a symmetric landing.
		 */
		arm = add(support->point, scale(initial.position, -1.0f));
		pointVelocity = add(initial.velocity, cross(initial.angularVelocity, arm));
		normalSpeed = dot(pointVelocity, support->normal);
		force = support->stiffness * compression - support->damping * normalSpeed;
		force = fmaxf(0.0f, fminf(force, support->maxForce));
		applyImpulse(body, arm, scale(support->normal, force * dt));
	}

	physicsStepBody(body, contacts, contactCount, gravity, dt);
}
