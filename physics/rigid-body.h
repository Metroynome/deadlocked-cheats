#ifndef DEADLOCKED_RIGID_BODY_H
#define DEADLOCKED_RIGID_BODY_H

typedef struct physicsVec {
	/* 0x00 */ float x;
	/* 0x04 */ float y;
	/* 0x08 */ float z;
} physicsVec_t;

typedef struct physicsQuat {
	/* 0x00 */ physicsVec_t vector;
	/* 0x0c */ float scalar;
} physicsQuat_t;

typedef struct physicsBody {
	/* 0x00 */ physicsVec_t position;
	/* 0x0c */ physicsVec_t velocity;
	/* 0x18 */ physicsVec_t angularVelocity;
	/* 0x24 */ physicsQuat_t orientation;
	/* 0x34 */ physicsVec_t inverseInertia;
	/* 0x40 */ float inverseMass;
} physicsBody_t;

typedef struct physicsContact {
	/* 0x00 */ physicsVec_t point;
	/* 0x0c */ physicsVec_t normal;
	/* 0x18 */ physicsVec_t forward;
	/* 0x24 */ float penetration;
	/* 0x28 */ float longitudinalGrip;
	/* 0x2c */ float lateralGrip;
	/* 0x30 */ float targetSpeed;
	/* 0x34 */ float driveImpulseLimit;
} physicsContact_t;

/* One valid ground probe, in world space. A missed probe is omitted. */
typedef struct physicsHoverSupport {
	/* 0x00 */ physicsVec_t point;
	/* 0x0c */ physicsVec_t normal;
	/* 0x18 */ float distance;
	/* 0x1c */ float rideHeight;
	/* 0x20 */ float stiffness;
	/* 0x24 */ float damping;
	/* 0x28 */ float maxForce;
} physicsHoverSupport_t;

/* World-space contacts with a unit outward normal and an orthogonal unit
 * forward tangent. Orientations are unit quaternions (local to world).
 * Inertia is diagonal in body space. All velocities are per second.
 * Provide a positive step interval and nonnegative grip and impulse limits.
 * A zero drive impulse limit lets a wheel coast. A positive limit with
 * zero target speed brakes it. Hull contacts can use a large impulse limit.
 * Callers collect fresh contacts for each step against static geometry.
 */
void physicsStepBody(physicsBody_t *body, const physicsContact_t *contacts,
	int contactCount, physicsVec_t gravity, float dt);

/* Apply push-only suspension at valid probe points, then resolve hull
 * contacts. Probe normals must be unit vectors. The caller selects
 * which probes can reach the ground for the current orientation.
 */
void physicsStepHoverbike(physicsBody_t *body, const physicsHoverSupport_t *supports,
	int supportCount, const physicsContact_t *contacts, int contactCount,
	physicsVec_t gravity, float dt);

#endif
