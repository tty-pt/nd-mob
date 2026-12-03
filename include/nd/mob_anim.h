/* mob_anim.h — Pure-C hierarchical FK procedural animation & 2-bone LBS skinning.
 *
 * Phase 4 of CREATURES.md:
 *   Evaluates smooth, distance-locked quadruped animation (idle breathing/graze,
 *   diagonal trot, bounding canter/sprint, cornering anticipation, expressive hop
 *   with landing squash, wading/swimming paddle, interact head-nudge, and terrain
 *   slope grounding) directly on mob_skel3d_t bind pivots.
 *
 * Zero external dependencies beyond <nd/mob_mesh3d.h>, <math.h>, <stdint.h>.
 */

#ifndef ND_MOB_ANIM_H
#define ND_MOB_ANIM_H

#include <nd/mob_mesh3d.h>
#include <nd/mob_ik.h>
#include <math.h>
#include <stdint.h>

typedef enum {
	MOB_ACT_NONE   = 0,
	MOB_ACT_SWING  = 1, /* right-hand weapon/tool slash */
	MOB_ACT_USE    = 2, /* two-hand reach / interact / craft */
	MOB_ACT_SIT    = 3, /* seated posture */
	MOB_ACT_CROUCH = 4, /* crouched stealth / brace */
	MOB_ACT_EMOTE  = 5, /* friendly wave / greet */
	MOB_ACT_DOWNED = 6  /* prone / incapacitated */
} mob_action_t;

typedef struct {
	float gait_phase;   /* continuous radians, distance-locked when moving */
	float speed_norm;   /* 0.0 = idle, ~0.55 = walk/trot, 1.0 = sprint/canter */
	float turn_rate;    /* smoothed yaw angular velocity (rad/s, clamped +-4) */
	float hop_z;        /* vertical hop offset in meters (>= 0) */
	float hop_vel;      /* vertical hop velocity (m/s) */
	float land_squash;  /* [0..1] landing squash recovery pulse */
	float idle_sec;     /* continuous seconds spent standing still */
	float anim_sec;     /* continuous wall clock seconds */
	float interact_t;   /* [0..1] decaying head-nudge / hand-reach interact pulse */
	float slope_pitch;  /* terrain pitch rad along actor +Y (positive = uphill) */
	float slope_roll;   /* terrain roll rad along actor +X */
	uint8_t in_water;   /* 1 when wading/swimming */
	uint8_t action_id;  /* mob_action_t: upper-body / posture action overlay */
	float action_phase; /* [0..1] normalized phase of active action_id */
	float look_yaw;     /* additive head/neck yaw target (rad, clamped +-1.1) */
	float look_pitch;   /* additive head/neck pitch target (rad, clamped +-0.7) */
	/* Phase 4 secondary spring & living-motion channels (zero-init safe) */
	float cloak_pitch;  /* secondary cloth/tail pitch rad */
	float cloak_roll;   /* secondary cloth/tail lateral sway rad */
	float hair_pitch;   /* secondary hair/beard/mane pitch rad */
	float hair_roll;    /* secondary hair/beard/mane lateral sway rad */
	float breath_t;     /* [0..1] living ribcage expansion cycle */
	uint8_t weapon_r;   /* creature_biped_genes_t.weapon_r (0=none..5=lantern) */
	uint8_t weapon_l;   /* creature_biped_genes_t.weapon_l (0=none, 1=shield..) */
	float foot_dz[4];   /* terrain height delta (m) at each foot vs actor root z */
	uint8_t ik_active;  /* 1 when foot_dz[] probes are populated */
} mob_anim_params_t;

typedef struct {
	/* Row-major 3x4 affine transforms mapping bind-pose mesh space -> posed mesh space.
	 * At zero pose, every matrix is exact identity. */
	float m[MOB_MAX_BONES][12];
	uint8_t count;
} mob_pose3d_t;

static inline float
mob_smoothstep(float e0, float e1, float x)
{
	float t = mob_clampf((x - e0) / (e1 - e0), 0.0f, 1.0f);
	return t * t * (3.0f - 2.0f * t);
}

/* Compose 3x4 affine matrices: out = A * B */
static inline void
mob_m34_mul(const float A[12], const float B[12], float out[12])
{
	float r[12];
	for (int row = 0; row < 3; row++) {
		const float *a = &A[row * 4];
		r[row * 4 + 0] = a[0] * B[0] + a[1] * B[4] + a[2] * B[8];
		r[row * 4 + 1] = a[0] * B[1] + a[1] * B[5] + a[2] * B[9];
		r[row * 4 + 2] = a[0] * B[2] + a[1] * B[6] + a[2] * B[10];
		r[row * 4 + 3] = a[0] * B[3] + a[1] * B[7] + a[2] * B[11] + a[3];
	}
	for (int i = 0; i < 12; i++) out[i] = r[i];
}

/* Build 3x4 matrix for T(px+tx, py+ty, pz+tz) * Rz(rz) * Ry(ry) * Rx(rx) * T(-px, -py, -pz).
 * Convention:
 *   +rx pitches +Y toward +Z (uphill / nose up / leg swing forward)
 *   +ry rolls   +X toward +Z (slope roll / banking)
 *   +rz yaws    +X toward +Y (turning head / tail wag)
 */
static inline void
mob_m34_pivot_euler(float px, float py, float pz,
                    float rx, float ry, float rz,
                    float tx, float ty, float tz,
                    float out[12])
{
	float cx = cosf(rx), sx = sinf(rx);
	float cy = cosf(ry), sy = sinf(ry);
	float cz = cosf(rz), sz = sinf(rz);

	/* R = Rz * Ry * Rx (exact SO(3), det = +1) */
	float r00 = cz * cy;
	float r01 = -cz * sy * sx - sz * cx;
	float r02 = -cz * sy * cx + sz * sx;

	float r10 = sz * cy;
	float r11 = -sz * sy * sx + cz * cx;
	float r12 = -sz * sy * cx - cz * sx;

	float r20 = sy;
	float r21 = cy * sx;
	float r22 = cy * cx;

	out[0] = r00; out[1] = r01; out[2]  = r02;
	out[4] = r10; out[5] = r11; out[6]  = r12;
	out[8] = r20; out[9] = r21; out[10] = r22;

	out[3]  = (px + tx) - (r00 * px + r01 * py + r02 * pz);
	out[7]  = (py + ty) - (r10 * px + r11 * py + r12 * pz);
	out[11] = (pz + tz) - (r20 * px + r21 * py + r22 * pz);
}

static inline void
mob_pose_identity(mob_pose3d_t *out, uint8_t count)
{
	if (count > MOB_MAX_BONES) count = MOB_MAX_BONES;
	out->count = count;
	for (uint8_t i = 0; i < count; i++) {
		float *m = out->m[i];
		m[0] = 1.0f; m[1] = 0.0f; m[2]  = 0.0f; m[3]  = 0.0f;
		m[4] = 0.0f; m[5] = 1.0f; m[6]  = 0.0f; m[7]  = 0.0f;
		m[8] = 0.0f; m[9] = 0.0f; m[10] = 1.0f; m[11] = 0.0f;
	}
}

/* Phase 4: Evaluate full hierarchical ungulate pose from runtime motion state. */
static inline void
mob_eval_ungulate_pose(const mob_skel3d_t *bind_skel,
                       const mob_anim_params_t *p,
                       mob_pose3d_t *out)
{
	if (!bind_skel || !out) return;
	uint8_t n = bind_skel->count;
	if (n > MOB_MAX_BONES) n = MOB_MAX_BONES;
	out->count = n;
	if (!p) {
		mob_pose_identity(out, n);
		return;
	}

	float rx[MOB_MAX_BONES];
	float ry[MOB_MAX_BONES];
	float rz[MOB_MAX_BONES];
	for (uint8_t i = 0; i < MOB_MAX_BONES; i++) {
		rx[i] = 0.0f;
		ry[i] = 0.0f;
		rz[i] = 0.0f;
	}

	float sp      = mob_clampf(p->speed_norm, 0.0f, 1.25f);
	float move_w  = mob_smoothstep(0.03f, 0.22f, sp);
	float trot_w  = mob_smoothstep(0.05f, 0.60f, sp);
	float cant_w  = mob_smoothstep(0.62f, 1.00f, sp);
	float idle_w  = 1.0f - move_w;
	float swim_w  = p->in_water ? 1.0f : 0.0f;
	float hop_z   = (p->hop_z > 0.0f) ? p->hop_z : 0.0f;
	float air_w   = mob_clampf(hop_z * 6.5f, 0.0f, 1.0f);
	float ground_w = (1.0f - air_w) * (1.0f - swim_w);
	float land_sq = mob_clampf(p->land_squash, 0.0f, 1.0f);
	float turn    = mob_clampf(p->turn_rate, -4.5f, 4.5f);
	float ph      = p->gait_phase;
	float t       = p->anim_sec;

	/* 1. Idle breathing, curious look-around, ear flick & relaxed grazing dip */
	float breath = sinf(t * 2.25f);
	float graze_ramp = mob_smoothstep(3.2f, 5.0f, p->idle_sec) * idle_w * ground_w *
	                   (1.0f - mob_clampf(p->interact_t * 3.0f, 0.0f, 1.0f));
	float graze_bob = sinf(t * 3.4f) * 0.07f * graze_ramp;
	float look_yaw  = (sinf(t * 0.55f) * 0.22f + sinf(t * 1.17f) * 0.08f) * idle_w * (1.0f - graze_ramp * 0.7f);
	float ear_pulse = powf(fmaxf(0.0f, sinf(t * 0.93f + 0.7f)), 18.0f);
	float tail_idle = sinf(t * 2.8f) * 0.14f * (0.4f + 0.6f * powf(fmaxf(0.0f, sinf(t * 0.42f)), 4.0f));

	/* 2. Locomotion gait: smooth blend from diagonal trot to bounding canter */
	float gait_amp = (0.38f * trot_w + 0.24f * cant_w) * ground_w;
	float leg_ph[4];
	/* Diagonal trot: FL(0) & BR(3) in phase, FR(1) & BL(2) opposite;
	 * Canter shifts FR/BR slightly behind FL/BL for joyful bounding gallop. */
	leg_ph[0] = ph;
	leg_ph[1] = ph + mob_lerpf(3.14159265f, 0.48f, cant_w);
	leg_ph[2] = ph + mob_lerpf(3.14159265f, 3.14159265f, cant_w);
	leg_ph[3] = ph + mob_lerpf(0.0f,        3.62f, cant_w);

	/* Root bob, gallop pitch, swim buoyancy, landing squash & terrain slope grounding */
	float bob_trot = sinf(ph * 2.0f) * 0.015f * trot_w * (1.0f - cant_w * 0.6f);
	float bob_cant = sinf(ph) * 0.032f * cant_w;
	float bob_swim = sinf(t * 3.2f) * 0.022f * swim_w;
	float root_dz  = hop_z + (bob_trot + bob_cant) * ground_w + bob_swim
	                 - land_sq * 0.036f + breath * 0.004f * idle_w;

	float slope_p = mob_clampf(p->slope_pitch, -0.38f, 0.38f) * ground_w;
	float slope_r = mob_clampf(p->slope_roll,  -0.30f, 0.30f) * ground_w;

	/* Pelvis (root) pitch/roll */
	float hop_pitch = mob_clampf(p->hop_vel * 0.14f, -0.26f, 0.30f) * air_w;
	float cant_pitch = cosf(ph) * 0.12f * cant_w * ground_w;
	rx[MOB_BONE_PELVIS] = slope_p + hop_pitch + cant_pitch + 0.06f * swim_w;
	ry[MOB_BONE_PELVIS] = slope_r - turn * (0.045f * move_w) + sinf(ph) * 0.045f * trot_w * ground_w;

	/* Spine flex & counter-roll */
	rx[MOB_BONE_SPINE_MID] = -cant_pitch * 0.55f + breath * 0.022f * idle_w - land_sq * 0.08f;
	ry[MOB_BONE_SPINE_MID] = -sinf(ph) * 0.055f * trot_w * ground_w;
	rz[MOB_BONE_SPINE_MID] = turn * 0.045f;

	rx[MOB_BONE_CHEST] = breath * 0.028f * idle_w - cant_pitch * 0.45f + 0.05f * swim_w;
	rz[MOB_BONE_CHEST] = turn * 0.055f;

	/* Neck & Head: counter-stabilized during trot, eager forward lean in canter,
	 * grazing dip when idle, head-up when swimming, friendly nod on interact. */
	float interact_nod = sinf(mob_clampf(p->interact_t, 0.0f, 1.0f) * 3.14159265f) * 0.36f;
	float head_lead_yaw = mob_clampf(turn * 0.10f, -0.32f, 0.32f);

	rx[MOB_BONE_NECK] = -0.52f * graze_ramp + graze_bob
	                    - 0.10f * cant_w * ground_w
	                    + sinf(ph * 2.0f - 0.6f) * 0.05f * trot_w * ground_w
	                    + 0.22f * swim_w
	                    - interact_nod * 0.65f;
	rz[MOB_BONE_NECK] = head_lead_yaw * 0.55f + look_yaw * 0.55f;

	rx[MOB_BONE_HEAD] = -0.28f * graze_ramp - graze_bob * 0.5f
	                    + 0.08f * cant_w * ground_w
	                    - sinf(ph * 2.0f - 0.8f) * 0.04f * trot_w * ground_w
	                    + 0.14f * swim_w
	                    - interact_nod * 0.55f;
	rz[MOB_BONE_HEAD] = head_lead_yaw * 0.45f + look_yaw * 0.45f;

	/* Ears: lively bounce during trot/canter, sweep back when sprinting, occasional idle flick */
	float ear_bounce = sinf(ph * 2.0f - 1.1f) * (0.14f * trot_w + 0.12f * cant_w) * ground_w;
	float ear_perk = interact_nod * 0.50f + air_w * 0.20f;
	ry[MOB_BONE_EAR_L] = -(ear_bounce + ear_perk + ear_pulse * 0.30f);
	ry[MOB_BONE_EAR_R] = +(ear_bounce + ear_perk + ear_pulse * 0.16f);
	rz[MOB_BONE_EAR_L] = -0.18f * cant_w;
	rz[MOB_BONE_EAR_R] = +0.18f * cant_w;

	/* Tail: energetic sway while trotting/cantering + idle wag + secondary tip lag */
	rz[MOB_BONE_TAIL] = sinf(ph) * (0.28f * trot_w + 0.18f * cant_w) * ground_w + tail_idle * idle_w;
	rx[MOB_BONE_TAIL] = 0.16f * cant_w + 0.14f * air_w + interact_nod * 0.35f;

	/* Secondary spring bones: mane flutter & tail tip follow-through */
	rx[MOB_UNGULATE_MANE] = mob_clampf(p->hair_pitch * 0.70f + sinf(ph * 2.0f - 0.5f) * 0.12f * (trot_w + cant_w), -0.45f, 0.45f);
	ry[MOB_UNGULATE_MANE] = mob_clampf(p->hair_roll * 0.85f + sinf(t * 2.8f) * 0.03f, -0.40f, 0.40f);
	rx[MOB_UNGULATE_TAIL_TIP] = mob_clampf(p->cloak_pitch * 0.85f + 0.12f * cant_w, -0.60f, 0.45f);
	rz[MOB_UNGULATE_TAIL_TIP] = mob_clampf(p->cloak_roll * 1.10f + sinf(ph - 0.7f) * 0.22f * (trot_w + cant_w), -0.55f, 0.55f);

	/* 4 Legs: upper swing + realistic lower-leg knee/hock bend during forward swing,
	 * midair hop tuck, landing crouch, and water paddling. */
	static const uint8_t up_bones[4] = {
		MOB_BONE_LEG_FL_UP, MOB_BONE_LEG_FR_UP, MOB_BONE_LEG_BL_UP, MOB_BONE_LEG_BR_UP
	};
	static const uint8_t lo_bones[4] = {
		MOB_BONE_LEG_FL_LO, MOB_BONE_LEG_FR_LO, MOB_BONE_LEG_BL_LO, MOB_BONE_LEG_BR_LO
	};

	for (int li = 0; li < 4; li++) {
		int is_front = (li < 2);
		float s_up = sinf(leg_ph[li]);
		float c_up = cosf(leg_ph[li]);

		/* Walk/trot/canter upper swing (+rx swings leg forward toward +Y) */
		float up_ang = s_up * gait_amp;

		/* Knee/hock bends backward (-rx on front knee, +rx on hind hock) when lifting foot forward */
		float lift = fmaxf(0.0f, c_up);
		float lo_ang = is_front
			? (-lift * (0.58f * trot_w + 0.32f * cant_w) * ground_w)
			: (+lift * (0.48f * trot_w + 0.28f * cant_w) * ground_w);

		/* Hop tuck & reach */
		if (air_w > 0.001f) {
			float rise = mob_clampf(p->hop_vel * 0.45f, -1.0f, 1.0f);
			if (is_front) {
				up_ang += (0.48f + 0.18f * rise) * air_w;
				lo_ang += (-0.75f - 0.15f * rise) * air_w;
			} else {
				up_ang += (-0.42f - 0.22f * rise) * air_w;
				lo_ang += (+0.52f) * air_w;
			}
		}

		/* Landing crouch */
		if (land_sq > 0.001f) {
			up_ang += (is_front ? +0.26f : -0.26f) * land_sq;
			lo_ang += (is_front ? -0.44f : +0.44f) * land_sq;
		}

		/* Water paddling */
		if (swim_w > 0.001f) {
			float sw_ph = t * 6.8f + (float)(li & 1) * 3.14159265f + (is_front ? 0.0f : 1.57f);
			up_ang += (sinf(sw_ph) * 0.48f + (is_front ? 0.22f : -0.22f)) * swim_w;
			lo_ang += (is_front ? -0.38f : 0.32f) * (0.5f + 0.5f * cosf(sw_ph)) * swim_w;
		}

		rx[up_bones[li]] = up_ang;
		rx[lo_bones[li]] = lo_ang;
	}

	/* Terrain-locked 2-bone analytical foot IK for quadrupeds (FL, FR, BL, BR) */
	if (p->ik_active && ground_w > 0.05f) {
		float qsw[4];
		for (int li = 0; li < 4; li++) {
			float lift = fmaxf(0.0f, cosf(leg_ph[li])) * move_w;
			qsw[li] = ground_w * mob_clampf(1.0f - lift * 0.85f, 0.0f, 1.0f);
		}
		mob_ik_apply_quadruped(bind_skel, p->foot_dz, qsw, rx, &root_dz);
	}

	/* Hierarchical forward kinematics (bones are topologically ordered: parent < i) */
	for (uint8_t i = 0; i < n; i++) {
		const mob_bone_t *bn = &bind_skel->bones[i];
		float local_m[12];
		float tx = 0.0f, ty = 0.0f, tz = (i == MOB_BONE_PELVIS) ? root_dz : 0.0f;
		mob_m34_pivot_euler(bn->hx, bn->hy, bn->hz,
		                    rx[i], ry[i], rz[i],
		                    tx, ty, tz, local_m);
		if (bn->parent >= 0 && bn->parent < (int8_t)i) {
			mob_m34_mul(out->m[bn->parent], local_m, out->m[i]);
		} else {
			for (int k = 0; k < 12; k++) out->m[i][k] = local_m[k];
		}
	}
}

/* Shared topological FK composer */
static inline void
mob_eval_fk_chain(const mob_skel3d_t *bind_skel,
                  const float rx[MOB_MAX_BONES],
                  const float ry[MOB_MAX_BONES],
                  const float rz[MOB_MAX_BONES],
                  float root_tx, float root_ty, float root_tz,
                  mob_pose3d_t *out)
{
	uint8_t n = bind_skel->count;
	if (n > MOB_MAX_BONES) n = MOB_MAX_BONES;
	out->count = n;
	for (uint8_t i = 0; i < n; i++) {
		const mob_bone_t *bn = &bind_skel->bones[i];
		float local_m[12];
		float tx = (i == 0) ? root_tx : 0.0f;
		float ty = (i == 0) ? root_ty : 0.0f;
		float tz = (i == 0) ? root_tz : 0.0f;
		mob_m34_pivot_euler(bn->hx, bn->hy, bn->hz,
		                    rx[i], ry[i], rz[i],
		                    tx, ty, tz, local_m);
		if (bn->parent >= 0 && bn->parent < (int8_t)i) {
			mob_m34_mul(out->m[bn->parent], local_m, out->m[i]);
		} else {
			for (int k = 0; k < 12; k++) out->m[i][k] = local_m[k];
		}
	}
}

/* Evaluate hierarchical piscine swim pose (travelling lateral S-wave + fin sculling). */
static inline void
mob_eval_piscine_pose(const mob_skel3d_t *bind_skel,
                      const mob_anim_params_t *p,
                      mob_pose3d_t *out)
{
	if (!bind_skel || !out) return;
	uint8_t n = bind_skel->count;
	if (n > MOB_MAX_BONES) n = MOB_MAX_BONES;
	if (!p || n < MOB_PISCINE_BONE_COUNT) {
		mob_pose_identity(out, n);
		return;
	}

	float rx[MOB_MAX_BONES], ry[MOB_MAX_BONES], rz[MOB_MAX_BONES];
	for (uint8_t i = 0; i < MOB_MAX_BONES; i++)
		rx[i] = ry[i] = rz[i] = 0.0f;

	float sp   = mob_clampf(p->speed_norm, 0.0f, 1.25f);
	float turn = mob_clampf(p->turn_rate, -4.5f, 4.5f);
	float t    = p->anim_sec;
	float ph   = p->gait_phase + t * (2.6f + sp * 4.8f);
	float amp  = 0.12f + 0.24f * sp;

	/* Gentle hovering buoyancy + banking roll into turns */
	float root_dz = sinf(t * 1.9f) * 0.025f + p->hop_z;
	rx[MOB_FISH_BODY_MID]  = mob_clampf(p->slope_pitch, -0.32f, 0.32f) + cosf(t * 1.9f) * 0.04f;
	ry[MOB_FISH_BODY_MID]  = -turn * 0.09f;
	rz[MOB_FISH_BODY_MID]  = sinf(ph) * (amp * 0.35f);

	/* Head counter-stabilizes slightly against tail recoil */
	rz[MOB_FISH_HEAD]      = -sinf(ph + 0.35f) * (amp * 0.22f) + turn * 0.08f;
	rz[MOB_FISH_SNOUT]     = turn * 0.04f;

	/* Travelling wave down tail chain with increasing amplitude & phase lag */
	rz[MOB_FISH_TAIL_1]    = sinf(ph - 0.85f) * (amp * 0.85f) - turn * 0.12f;
	rz[MOB_FISH_TAIL_2]    = sinf(ph - 1.70f) * (amp * 1.25f) - turn * 0.14f;
	rz[MOB_FISH_CAUDAL_UP] = sinf(ph - 2.35f) * (amp * 1.15f);
	rz[MOB_FISH_CAUDAL_LO] = sinf(ph - 2.35f) * (amp * 1.15f);

	/* Pectoral fin sculling */
	float scull = sinf(t * 3.8f + sp * 2.0f) * (0.18f + 0.10f * (1.0f - sp));
	rz[MOB_FISH_PEC_L]     = -0.15f + scull;
	rz[MOB_FISH_PEC_R]     = +0.15f - scull;
	ry[MOB_FISH_PEC_L]     =  cosf(t * 3.8f) * 0.14f;
	ry[MOB_FISH_PEC_R]     = -cosf(t * 3.8f) * 0.14f;

	mob_eval_fk_chain(bind_skel, rx, ry, rz, 0.0f, 0.0f, root_dz, out);
}

/* Evaluate hierarchical avian pose (wingbeat/glide in flight, folded-wing hop/perch on ground). */
static inline void
mob_eval_avian_pose(const mob_skel3d_t *bind_skel,
                    const mob_anim_params_t *p,
                    mob_pose3d_t *out)
{
	if (!bind_skel || !out) return;
	uint8_t n = bind_skel->count;
	if (n > MOB_MAX_BONES) n = MOB_MAX_BONES;
	if (!p || n < MOB_AVIAN_BONE_COUNT) {
		mob_pose_identity(out, n);
		return;
	}

	float rx[MOB_MAX_BONES], ry[MOB_MAX_BONES], rz[MOB_MAX_BONES];
	for (uint8_t i = 0; i < MOB_MAX_BONES; i++)
		rx[i] = ry[i] = rz[i] = 0.0f;

	float sp     = mob_clampf(p->speed_norm, 0.0f, 1.25f);
	float turn   = mob_clampf(p->turn_rate, -4.5f, 4.5f);
	float hop_z  = (p->hop_z > 0.0f) ? p->hop_z : 0.0f;
	float t      = p->anim_sec;
	float air_w  = mob_clampf(hop_z * 3.5f + mob_smoothstep(0.35f, 0.65f, sp), 0.0f, 1.0f);
	float gnd_w  = 1.0f - air_w;

	/* Wingbeat cycle (smooth arched seagull/falcon dihedral, periodically glides) */
	float flap_ph   = t * (8.5f + sp * 4.5f) + p->gait_phase * 0.5f;
	float glide_env = 0.55f + 0.45f * sinf(t * 1.1f);
	float flap_amp  = (0.44f + 0.24f * glide_env) * air_w;
	float flap_in   = sinf(flap_ph) * flap_amp;
	float flap_out  = sinf(flap_ph - 0.42f) * (flap_amp * 0.34f);

	/* Grounded hop & curious bird head-cock */
	float hop_bob = fabsf(sinf(p->gait_phase)) * 0.045f * mob_smoothstep(0.05f, 0.35f, sp) * gnd_w;
	float flap_bob = -sinf(flap_ph) * 0.030f * air_w;
	float root_dz = hop_z + hop_bob + flap_bob;

	/* Body attitude: aerodynamic forward pitch in flight, upright alert on ground */
	rx[MOB_BIRD_PELVIS] = -0.26f * air_w + mob_clampf(p->slope_pitch, -0.30f, 0.30f) * gnd_w;
	ry[MOB_BIRD_PELVIS] = -turn * 0.18f * air_w;
	rx[MOB_BIRD_CHEST]  = sinf(t * 2.8f) * 0.03f * gnd_w;

	/* Alert head bob & look-around */
	float look = sinf(t * 1.3f) * 0.26f * gnd_w;
	rx[MOB_BIRD_NECK]   = +0.20f * air_w + sinf(t * 4.2f) * 0.05f * gnd_w;
	rz[MOB_BIRD_NECK]   = look * 0.5f + mob_clampf(turn * 0.12f, -0.30f, 0.30f);
	rz[MOB_BIRD_HEAD]   = look * 0.5f;
	ry[MOB_BIRD_HEAD]   = sinf(t * 0.9f) * 0.16f * gnd_w; /* inquisitive head tilt */

	/* Tail counterbalance & flight rudder */
	rx[MOB_BIRD_TAIL]   = +0.18f * air_w + sinf(t * 3.1f) * 0.08f * gnd_w;
	rz[MOB_BIRD_TAIL]   = -turn * 0.14f * air_w;

	/* Wings: folded back snugly along flanks when perched, gracefully arched when airborne */
	/* Left wing points -X: +ry lifts wingtip up, -rz sweeps wing back along -Y */
	ry[MOB_BIRD_WING_L_IN]  = (+0.16f + flap_in) * air_w - 0.52f * gnd_w;
	rz[MOB_BIRD_WING_L_IN]  = -0.10f * air_w + 1.12f * gnd_w;
	ry[MOB_BIRD_WING_L_OUT] = (-0.08f + flap_out) * air_w - 0.18f * gnd_w;
	rz[MOB_BIRD_WING_L_OUT] = -0.16f * air_w + 0.38f * gnd_w;

	/* Right wing points +X: -ry lifts wingtip up, +rz sweeps wing back along -Y */
	ry[MOB_BIRD_WING_R_IN]  = (-0.16f - flap_in) * air_w + 0.52f * gnd_w;
	rz[MOB_BIRD_WING_R_IN]  = +0.10f * air_w - 1.12f * gnd_w;
	ry[MOB_BIRD_WING_R_OUT] = (+0.08f - flap_out) * air_w + 0.18f * gnd_w;
	rz[MOB_BIRD_WING_R_OUT] = +0.16f * air_w - 0.38f * gnd_w;

	/* Legs tucked aerodynamically rearward under tail in flight; alternating stride when grounded */
	float leg_sw = sinf(p->gait_phase) * 0.35f * mob_smoothstep(0.05f, 0.35f, sp) * gnd_w;
	rx[MOB_BIRD_LEG_L]  = -1.48f * air_w + leg_sw;
	rx[MOB_BIRD_LEG_R]  = -1.48f * air_w - leg_sw;
	rx[MOB_BIRD_FOOT_L] = -0.75f * air_w;
	rx[MOB_BIRD_FOOT_R] = -0.75f * air_w;

	mob_eval_fk_chain(bind_skel, rx, ry, rz, 0.0f, 0.0f, root_dz, out);
}

/* Evaluate hierarchical biped (human/humanoid) pose:
 *   - Upright idle breathing, subtle weight shift, natural head look-around / target look
 *   - Counter-phased walking and sprinting strides with knee bend, ankle push-off,
 *     opposite arm swing, elbow flex, pelvic/thoracic counter-twist & sprint lean
 *   - Jump tuck & landing squash, swimming breaststroke/tread
 *   - Dynamic trailing cloak drag
 *   - Upper-body / posture actions: SWING, USE, SIT, CROUCH, EMOTE, DOWNED
 */
static inline void
mob_eval_biped_pose(const mob_skel3d_t *bind_skel,
                    const mob_anim_params_t *p,
                    mob_pose3d_t *out)
{
	if (!bind_skel || !out) return;
	uint8_t n = bind_skel->count;
	if (n > MOB_MAX_BONES) n = MOB_MAX_BONES;
	if (!p || n < MOB_BIPED_BONE_COUNT) {
		mob_pose_identity(out, n);
		return;
	}

	float rx[MOB_MAX_BONES], ry[MOB_MAX_BONES], rz[MOB_MAX_BONES];
	for (uint8_t i = 0; i < MOB_MAX_BONES; i++)
		rx[i] = ry[i] = rz[i] = 0.0f;

	float sp      = mob_clampf(p->speed_norm, 0.0f, 1.25f);
	float move_w  = mob_smoothstep(0.03f, 0.22f, sp);
	float walk_w  = mob_smoothstep(0.05f, 0.58f, sp);
	float run_w   = mob_smoothstep(0.60f, 1.00f, sp);
	float idle_w  = 1.0f - move_w;
	float swim_w  = p->in_water ? 1.0f : 0.0f;
	float hop_z   = (p->hop_z > 0.0f) ? p->hop_z : 0.0f;
	float air_w   = mob_clampf(hop_z * 5.0f, 0.0f, 1.0f);
	float gnd_w   = (1.0f - air_w) * (1.0f - swim_w);
	float land_sq = mob_clampf(p->land_squash, 0.0f, 1.0f);
	float turn    = mob_clampf(p->turn_rate, -4.5f, 4.5f);
	float ph      = p->gait_phase;
	float t       = p->anim_sec;

	/* 1. Breathing & idle micro-motion */
	float breath = sinf(t * 2.05f);
	float idle_look_y = (sinf(t * 0.48f) * 0.16f + sinf(t * 1.11f) * 0.05f) * idle_w;
	float tgt_yaw   = mob_clampf(p->look_yaw, -1.10f, 1.10f);
	float tgt_pitch = mob_clampf(p->look_pitch, -0.70f, 0.70f);

	/* 2. Root bob & pelvis counter-twist + sculptural contrapposto weight shift when grounded & idle */
	float cw = idle_w * gnd_w * ((p->action_id == MOB_ACT_NONE || p->action_id == MOB_ACT_SWING || p->action_id == MOB_ACT_EMOTE) ? 1.0f : 0.0f);
	float step_bob = -fabsf(cosf(ph)) * (0.024f * walk_w + 0.032f * run_w) * gnd_w;
	float swim_bob = sinf(t * 2.8f) * 0.035f * swim_w;
	float root_dz  = hop_z + step_bob + swim_bob - land_sq * 0.075f - 0.020f * cw + breath * 0.004f * idle_w;
	/* Weight-transferred COM sway: shifts pelvis laterally over right stance foot (+X) in idle */
	float root_tx  = -sinf(ph) * (0.022f * walk_w + 0.014f * run_w) * gnd_w + 0.044f * cw;

	/* Forward lean when running, slight bank into turns.
	 * +ry raises right hip (+X) and drops unloaded left hip (-X) over planted right leg. */
	float fwd_lean = (0.04f * walk_w + 0.16f * run_w) * gnd_w + 0.28f * swim_w;
	rx[MOB_BIPED_PELVIS]   = -fwd_lean * 0.35f + mob_clampf(p->slope_pitch * 0.35f, -0.18f, 0.18f) * gnd_w;
	ry[MOB_BIPED_PELVIS]   = -turn * 0.055f * move_w + sinf(ph) * 0.035f * walk_w * gnd_w + 0.115f * cw;
	rz[MOB_BIPED_PELVIS]   = sinf(ph) * (0.09f * walk_w + 0.06f * run_w) * gnd_w - 0.145f * cw;

	/* Spine & chest counter-tilt and counter-yaw against pelvis (classic S-curve balance) */
	rx[MOB_BIPED_SPINE_LO] = -fwd_lean * 0.35f + breath * 0.018f * idle_w - land_sq * 0.10f;
	ry[MOB_BIPED_SPINE_LO] = -0.060f * cw;
	rz[MOB_BIPED_SPINE_LO] = -rz[MOB_BIPED_PELVIS] * 0.62f + turn * 0.04f;

	rx[MOB_BIPED_CHEST]    = -fwd_lean * 0.30f + breath * 0.026f * idle_w;
	ry[MOB_BIPED_CHEST]    = -0.072f * cw;
	rz[MOB_BIPED_CHEST]    = -rz[MOB_BIPED_PELVIS] * 0.72f + turn * 0.06f + 0.140f * cw;

	/* Head & neck: stabilized upright + composed contrapposto gaze + look_yaw/look_pitch */
	float head_yaw   = idle_look_y + tgt_yaw + mob_clampf(turn * 0.12f, -0.35f, 0.35f) - 0.115f * cw;
	float head_pitch = fwd_lean * 0.55f + tgt_pitch - sinf(t * 2.05f) * 0.012f * idle_w;
	rx[MOB_BIPED_NECK] = head_pitch * 0.45f;
	ry[MOB_BIPED_NECK] = +0.022f * cw;
	rz[MOB_BIPED_NECK] = head_yaw * 0.45f;
	rx[MOB_BIPED_HEAD] = head_pitch * 0.55f;
	ry[MOB_BIPED_HEAD] = +0.016f * cw;
	rz[MOB_BIPED_HEAD] = head_yaw * 0.55f;

	/* 3. Legs: counter-phased walk/run cycle, contrapposto idle stance, jump tuck, landing crouch, swim tread */
	float leg_amp = (0.42f * walk_w + 0.38f * run_w) * gnd_w;
	float sL = sinf(ph), cL = cosf(ph);
	float sR = -sL,      cR = -cL;

	/* Left leg (relaxed free leg in contrapposto idle: bent knee, natural outward foot turnout) */
	float l_hip  = sL * leg_amp + 0.22f * cw;
	float l_knee = -fmaxf(0.0f, cL) * (0.62f * walk_w + 0.58f * run_w) * gnd_w
	               - fmaxf(0.0f, -sL) * 0.18f * walk_w * gnd_w - 0.36f * cw;
	float l_foot = (fmaxf(0.0f, -cL) * 0.22f - fmaxf(0.0f, cL) * 0.14f) * (walk_w + 0.5f * run_w) * gnd_w + 0.14f * cw;

	/* Right leg (planted load-bearing leg in contrapposto idle) */
	float r_hip  = sR * leg_amp - 0.04f * cw;
	float r_knee = -fmaxf(0.0f, cR) * (0.62f * walk_w + 0.58f * run_w) * gnd_w
	               - fmaxf(0.0f, -sR) * 0.18f * walk_w * gnd_w - 0.04f * cw;
	float r_foot = (fmaxf(0.0f, -cR) * 0.22f - fmaxf(0.0f, cR) * 0.14f) * (walk_w + 0.5f * run_w) * gnd_w;
	/* +rz turns left knee/foot outward (-X); -rz turns right foot slightly outward (+X) */
	rz[MOB_BIPED_LEG_L_UP] = +0.20f * cw;
	rz[MOB_BIPED_LEG_R_UP] = -0.06f * cw;
	/* Compensate pelvis roll so stance leg stays vertical and free leg rests comfortably */
	ry[MOB_BIPED_LEG_L_UP] = -0.10f * cw;
	ry[MOB_BIPED_LEG_R_UP] = -0.08f * cw;

	/* Midair jump pose */
	if (air_w > 0.001f) {
		float rise = mob_clampf(p->hop_vel * 0.35f, -1.0f, 1.0f);
		l_hip  += (0.45f + 0.20f * rise) * air_w;
		l_knee += (-0.75f - 0.15f * rise) * air_w;
		r_hip  += (-0.25f + 0.12f * rise) * air_w;
		r_knee += (-0.42f) * air_w;
	}
	/* Landing crouch */
	if (land_sq > 0.001f) {
		l_hip  += 0.38f * land_sq;
		r_hip  += 0.38f * land_sq;
		l_knee -= 0.72f * land_sq;
		r_knee -= 0.72f * land_sq;
		l_foot += 0.30f * land_sq;
		r_foot += 0.30f * land_sq;
	}
	/* Water kick */
	if (swim_w > 0.001f) {
		float kph = t * 5.6f;
		l_hip  += (sinf(kph) * 0.45f + 0.15f) * swim_w;
		r_hip  += (-sinf(kph) * 0.45f + 0.15f) * swim_w;
		l_knee -= (0.35f + 0.25f * fmaxf(0.0f, cosf(kph))) * swim_w;
		r_knee -= (0.35f + 0.25f * fmaxf(0.0f, -cosf(kph))) * swim_w;
	}

	rx[MOB_BIPED_LEG_L_UP] = l_hip;
	rx[MOB_BIPED_LEG_L_LO] = l_knee;
	rx[MOB_BIPED_FOOT_L]   = l_foot;
	rx[MOB_BIPED_LEG_R_UP] = r_hip;
	rx[MOB_BIPED_LEG_R_LO] = r_knee;
	rx[MOB_BIPED_FOOT_R]   = r_foot;

	/* 4. Arms: opposite to legs (+rx swings arm forward, +rx flexes elbow forward) */
	float arm_amp = (0.36f * walk_w + 0.42f * run_w) * gnd_w;
	float l_sh = -sL * arm_amp - 0.05f * cw;
	float r_sh = -sR * arm_amp + 0.06f * cw;
	float l_el = (0.14f + 0.20f * cw + 0.22f * walk_w + 0.78f * run_w + 0.16f * fmaxf(0.0f, -sL) * walk_w);
	float r_el = (0.14f + 0.10f * cw + 0.22f * walk_w + 0.78f * run_w + 0.16f * fmaxf(0.0f, -sR) * walk_w);

	/* Natural relaxed shoulder drape (no Playmobil A-pose flare) */
	ry[MOB_BIPED_CLAVICLE_L] = +0.025f * cw;
	ry[MOB_BIPED_CLAVICLE_R] = -0.020f * cw;
	ry[MOB_BIPED_ARM_L_UP] = -0.020f - 0.028f * breath * idle_w - 0.18f * air_w;
	ry[MOB_BIPED_ARM_R_UP] = +0.025f + 0.028f * breath * idle_w + 0.18f * air_w;

	if (air_w > 0.001f) {
		l_sh += 0.35f * air_w;
		r_sh += 0.35f * air_w;
		l_el += 0.35f * air_w;
		r_el += 0.35f * air_w;
	}
	if (swim_w > 0.001f) {
		float sph = t * 4.4f;
		l_sh += (0.85f + sinf(sph) * 0.55f) * swim_w;
		r_sh += (0.85f + sinf(sph) * 0.55f) * swim_w;
		ry[MOB_BIPED_ARM_L_UP] -= (0.45f + 0.35f * cosf(sph)) * swim_w;
		ry[MOB_BIPED_ARM_R_UP] += (0.45f + 0.35f * cosf(sph)) * swim_w;
		l_el += 0.45f * swim_w;
		r_el += 0.45f * swim_w;
	}

	/* Weapon-aware ready stances (grounded idle/walk/run, preserves swimming/actions) */
	if (swim_w < 0.5f && p->action_id == MOB_ACT_NONE) {
		float w_blend = 0.85f * idle_w + 0.52f * move_w;
		if (p->weapon_r == 1u) {
			/* Longsword: heroic diagonal carry forward & outward clear of torso/face */
			r_sh = mob_lerpf(r_sh, 0.20f - sR * 0.14f * move_w, w_blend);
			r_el = fmaxf(r_el, mob_lerpf(0.58f, 0.44f, run_w) * w_blend);
			ry[MOB_BIPED_ARM_R_UP] += 0.16f * w_blend;
			rz[MOB_BIPED_ARM_R_LO] -= 0.06f * w_blend;
			rx[MOB_BIPED_HAND_R]   -= 0.26f * w_blend;
		} else if (p->weapon_r == 2u) {
			/* Archmage Staff: planted upright forward grip */
			r_sh = mob_lerpf(r_sh, 0.36f + sinf(ph) * 0.08f * move_w, w_blend);
			r_el = mob_lerpf(r_el, 0.95f, w_blend);
			rx[MOB_BIPED_HAND_R] -= 0.22f * w_blend;
		} else if (p->weapon_r == 3u) {
			/* Recurve Bow: archer carry */
			r_sh = mob_lerpf(r_sh, 0.24f - sR * 0.12f * move_w, w_blend);
			r_el = mob_lerpf(r_el, 0.68f, w_blend);
			ry[MOB_BIPED_ARM_R_UP] += 0.08f * w_blend;
		} else if (p->weapon_r == 4u) {
			/* Bearded Battleaxe: braced combat readiness */
			r_sh = mob_lerpf(r_sh, 0.22f - sR * 0.14f * move_w, w_blend);
			r_el = mob_lerpf(r_el, 0.72f, w_blend);
			ry[MOB_BIPED_ARM_R_UP] += 0.10f * w_blend;
			rx[MOB_BIPED_HAND_R]   -= 0.22f * w_blend;
		} else if (p->weapon_r == 5u) {
			/* Lantern: carried lifted forward */
			r_sh = mob_lerpf(r_sh, 0.48f + sinf(ph) * 0.05f * move_w, w_blend);
			r_el = mob_lerpf(r_el, 0.88f, w_blend);
			rx[MOB_BIPED_HAND_R] -= 0.18f * w_blend;
		}
		if (p->weapon_l == 1u) {
			/* Heater Shield: braced defensively across left flank with forearm cleanly behind boss */
			l_sh = mob_lerpf(l_sh, 0.26f - sL * 0.10f * move_w, w_blend);
			l_el = mob_lerpf(l_el, 0.96f, w_blend);
			ry[MOB_BIPED_ARM_L_UP] += 0.10f * w_blend;
			rz[MOB_BIPED_ARM_L_LO] -= 0.18f * w_blend;
		}
	}

	/* Interact reach overlay (when interact_t > 0 and no explicit action) */
	if (p->interact_t > 0.001f && p->action_id == MOB_ACT_NONE) {
		float iw = sinf(mob_clampf(p->interact_t, 0.0f, 1.0f) * 3.14159265f);
		r_sh = mob_lerpf(r_sh, 1.05f, iw);
		r_el = mob_lerpf(r_el, 0.45f, iw);
		rx[MOB_BIPED_CHEST] -= 0.10f * iw;
	}

	rx[MOB_BIPED_ARM_L_UP] = l_sh;
	rx[MOB_BIPED_ARM_L_LO] = l_el;
	rx[MOB_BIPED_ARM_R_UP] = r_sh;
	rx[MOB_BIPED_ARM_R_LO] = r_el;

	/* 5. Action / posture overlays (SWING, USE, SIT, CROUCH, EMOTE, DOWNED) */
	float ap = mob_clampf(p->action_phase, 0.0f, 1.0f);
	switch ((mob_action_t)p->action_id) {
	case MOB_ACT_SWING: {
		/* Windup (0..0.32) -> fast slash (0.32..0.72) -> recovery (0.72..1.0) */
		float env = sinf(ap * 3.14159265f);
		float slash = (ap < 0.35f)
			? mob_lerpf(0.0f, 2.05f, ap / 0.35f)
			: mob_lerpf(2.05f, -0.55f, (ap - 0.35f) / 0.65f);
		rx[MOB_BIPED_ARM_R_UP] = mob_lerpf(rx[MOB_BIPED_ARM_R_UP], slash, env);
		ry[MOB_BIPED_ARM_R_UP] += 0.32f * env;
		rx[MOB_BIPED_ARM_R_LO] = mob_lerpf(rx[MOB_BIPED_ARM_R_LO], 0.55f + 0.45f * (1.0f - ap), env);
		rx[MOB_BIPED_HAND_R]   = -0.25f * env;
		rz[MOB_BIPED_CHEST]   += mob_lerpf(-0.32f, 0.42f, ap) * env;
		rx[MOB_BIPED_CHEST]   -= 0.14f * env;
		break;
	}
	case MOB_ACT_USE: {
		float env = sinf(ap * 3.14159265f);
		rx[MOB_BIPED_ARM_L_UP] = mob_lerpf(rx[MOB_BIPED_ARM_L_UP], 0.95f, env);
		rx[MOB_BIPED_ARM_R_UP] = mob_lerpf(rx[MOB_BIPED_ARM_R_UP], 1.05f, env);
		rx[MOB_BIPED_ARM_L_LO] = mob_lerpf(rx[MOB_BIPED_ARM_L_LO], 0.65f, env);
		rx[MOB_BIPED_ARM_R_LO] = mob_lerpf(rx[MOB_BIPED_ARM_R_LO], 0.65f, env);
		ry[MOB_BIPED_ARM_L_UP] += 0.18f * env;
		ry[MOB_BIPED_ARM_R_UP] -= 0.18f * env;
		rx[MOB_BIPED_CHEST]    -= 0.12f * env;
		break;
	}
	case MOB_ACT_SIT: {
		float seat_drop = bind_skel->bones[MOB_BIPED_LEG_L_UP].hz * 0.42f;
		root_dz = -seat_drop + breath * 0.004f;
		rx[MOB_BIPED_LEG_L_UP] = +1.42f;
		rx[MOB_BIPED_LEG_R_UP] = +1.42f;
		rx[MOB_BIPED_LEG_L_LO] = -1.38f;
		rx[MOB_BIPED_LEG_R_LO] = -1.38f;
		rx[MOB_BIPED_FOOT_L]   = +0.05f;
		rx[MOB_BIPED_FOOT_R]   = +0.05f;
		rx[MOB_BIPED_ARM_L_UP] = +0.42f;
		rx[MOB_BIPED_ARM_R_UP] = +0.42f;
		rx[MOB_BIPED_ARM_L_LO] = +0.72f;
		rx[MOB_BIPED_ARM_R_LO] = +0.72f;
		break;
	}
	case MOB_ACT_CROUCH: {
		float cr_drop = bind_skel->bones[MOB_BIPED_LEG_L_UP].hz * 0.24f;
		root_dz -= cr_drop;
		rx[MOB_BIPED_PELVIS]   -= 0.18f;
		rx[MOB_BIPED_SPINE_LO] -= 0.16f;
		rx[MOB_BIPED_HEAD]     += 0.28f;
		rx[MOB_BIPED_LEG_L_UP] += 0.58f;
		rx[MOB_BIPED_LEG_R_UP] += 0.58f;
		rx[MOB_BIPED_LEG_L_LO] -= 1.05f;
		rx[MOB_BIPED_LEG_R_LO] -= 1.05f;
		rx[MOB_BIPED_FOOT_L]   += 0.42f;
		rx[MOB_BIPED_FOOT_R]   += 0.42f;
		break;
	}
	case MOB_ACT_EMOTE: {
		float wave = sinf(t * 7.5f + ap * 12.566f) * 0.35f;
		rx[MOB_BIPED_ARM_R_UP] = 2.35f;
		ry[MOB_BIPED_ARM_R_UP] = 0.42f + wave * 0.4f;
		rx[MOB_BIPED_ARM_R_LO] = 0.55f + wave;
		ry[MOB_BIPED_HEAD]     = -0.10f;
		break;
	}
	case MOB_ACT_DOWNED: {
		float pel_z = bind_skel->bones[MOB_BIPED_PELVIS].hz;
		root_dz = -(pel_z - 0.14f);
		rx[MOB_BIPED_PELVIS]   = -1.52f;
		rx[MOB_BIPED_LEG_L_UP] = 0.12f;
		rx[MOB_BIPED_LEG_R_UP] = -0.08f;
		rx[MOB_BIPED_LEG_L_LO] = -0.18f;
		rx[MOB_BIPED_LEG_R_LO] = -0.12f;
		ry[MOB_BIPED_ARM_L_UP] = -0.45f;
		ry[MOB_BIPED_ARM_R_UP] = +0.52f;
		rx[MOB_BIPED_ARM_L_LO] = 0.25f;
		rx[MOB_BIPED_ARM_R_LO] = 0.32f;
		break;
	}
	case MOB_ACT_NONE:
	default:
		break;
	}

	/* 6. Living breathing chest/clavicle lift + secondary cloth/hair/beard springs */
	float br_s = (p->breath_t > 0.0001f) ? ((p->breath_t - 0.5f) * 2.0f) : breath;
	rx[MOB_BIPED_CHEST]      += br_s * 0.018f * (0.35f + 0.65f * idle_w);
	ry[MOB_BIPED_CLAVICLE_L] -= br_s * 0.016f * (0.35f + 0.65f * idle_w);
	ry[MOB_BIPED_CLAVICLE_R] += br_s * 0.016f * (0.35f + 0.65f * idle_w);

	float cl_base_rx = -(0.05f + 0.18f * walk_w + 0.30f * run_w + 0.18f * air_w)
	                 + p->cloak_pitch * 0.55f
	                 + sinf(t * 3.1f + ph * 0.5f) * (0.03f + 0.06f * move_w);
	float cl_base_ry = -turn * 0.06f + p->cloak_roll * 0.55f;
	rx[MOB_BIPED_CLOAK]     = mob_clampf(cl_base_rx, -0.70f, 0.35f);
	ry[MOB_BIPED_CLOAK]     = mob_clampf(cl_base_ry, -0.45f, 0.45f);
	rx[MOB_BIPED_CLOAK_MID] = mob_clampf(p->cloak_pitch * 0.42f + sinf(t * 3.1f - 0.7f + ph * 0.5f) * (0.04f + 0.07f * move_w), -0.50f, 0.40f);
	ry[MOB_BIPED_CLOAK_MID] = mob_clampf(p->cloak_roll * 0.45f, -0.40f, 0.40f);
	rx[MOB_BIPED_CLOAK_HEM] = mob_clampf(p->cloak_pitch * 0.38f + sinf(t * 3.1f - 1.4f + ph * 0.5f) * (0.05f + 0.09f * move_w), -0.55f, 0.45f);
	ry[MOB_BIPED_CLOAK_HEM] = mob_clampf(p->cloak_roll * 0.50f, -0.45f, 0.45f);

	rx[MOB_BIPED_HAIR_BACK] = mob_clampf(p->hair_pitch * 0.75f + sinf(t * 2.6f + ph * 0.5f) * (0.025f + 0.05f * move_w), -0.50f, 0.35f);
	ry[MOB_BIPED_HAIR_BACK] = mob_clampf(p->hair_roll * 0.80f - turn * 0.05f, -0.42f, 0.42f);
	rx[MOB_BIPED_BEARD]     = mob_clampf(p->hair_pitch * 0.40f + sinf(t * 2.4f) * 0.015f, -0.30f, 0.30f);
	ry[MOB_BIPED_BEARD]     = mob_clampf(p->hair_roll * 0.45f, -0.25f, 0.25f);

	/* Terrain-locked 2-bone analytical foot IK for bipeds */
	if (p->ik_active && gnd_w > 0.05f &&
	    (p->action_id == MOB_ACT_NONE || p->action_id == MOB_ACT_SWING || p->action_id == MOB_ACT_EMOTE)) {
		float bsw[2];
		bsw[0] = gnd_w * mob_clampf(1.0f - fmaxf(0.0f, cL) * move_w * 0.85f, 0.0f, 1.0f);
		bsw[1] = gnd_w * mob_clampf(1.0f - fmaxf(0.0f, cR) * move_w * 0.85f, 0.0f, 1.0f);
		mob_ik_apply_biped(bind_skel, p->foot_dz, bsw, p->slope_pitch, rx, &root_dz);
	}

	mob_eval_fk_chain(bind_skel, rx, ry, rz, root_tx, 0.0f, root_dz, out);
}

/* Unified archetype-dispatched hierarchical FK pose evaluator. */
static inline void
mob_eval_pose(uint8_t archetype, const mob_skel3d_t *bind_skel,
              const mob_anim_params_t *p, mob_pose3d_t *out)
{
	switch (archetype) {
	case CREATURE_ARCH_PISCINE:
		mob_eval_piscine_pose(bind_skel, p, out);
		break;
	case CREATURE_ARCH_AVIAN:
		mob_eval_avian_pose(bind_skel, p, out);
		break;
	case CREATURE_ARCH_BIPED:
		mob_eval_biped_pose(bind_skel, p, out);
		break;
	case CREATURE_ARCH_QUAD_UNGULATE:
	default:
		mob_eval_ungulate_pose(bind_skel, p, out);
		break;
	}
}

/* Linear Blend Skinning (2-bone) transforming bind_vtx -> out_vtx (positions + unit normals). */
static inline void
mob_skin_mesh(const mob_vtx3d_t *bind_vtx, uint32_t vtx_count,
              const mob_pose3d_t *pose, mob_vtx3d_t *out_vtx)
{
	if (!bind_vtx || !pose || !out_vtx) return;
	for (uint32_t i = 0; i < vtx_count; i++) {
		const mob_vtx3d_t *sv = &bind_vtx[i];
		mob_vtx3d_t *dv = &out_vtx[i];
		uint8_t b0 = (sv->bone_idx < pose->count) ? sv->bone_idx : 0u;
		uint8_t b1 = (sv->bone_idx2 < pose->count) ? sv->bone_idx2 : b0;
		float w0 = sv->bone_weight;
		const float *m0 = pose->m[b0];

		float px, py, pz, nx, ny, nz;
		if (b1 == b0 || w0 >= 0.999f) {
			px = m0[0] * sv->x + m0[1] * sv->y + m0[2]  * sv->z + m0[3];
			py = m0[4] * sv->x + m0[5] * sv->y + m0[6]  * sv->z + m0[7];
			pz = m0[8] * sv->x + m0[9] * sv->y + m0[10] * sv->z + m0[11];
			nx = m0[0] * sv->nx + m0[1] * sv->ny + m0[2]  * sv->nz;
			ny = m0[4] * sv->nx + m0[5] * sv->ny + m0[6]  * sv->nz;
			nz = m0[8] * sv->nx + m0[9] * sv->ny + m0[10] * sv->nz;
		} else {
			float w1 = 1.0f - w0;
			const float *m1 = pose->m[b1];
			float bm[12];
			for (int k = 0; k < 12; k++)
				bm[k] = m0[k] * w0 + m1[k] * w1;
			px = bm[0] * sv->x + bm[1] * sv->y + bm[2]  * sv->z + bm[3];
			py = bm[4] * sv->x + bm[5] * sv->y + bm[6]  * sv->z + bm[7];
			pz = bm[8] * sv->x + bm[9] * sv->y + bm[10] * sv->z + bm[11];
			nx = bm[0] * sv->nx + bm[1] * sv->ny + bm[2]  * sv->nz;
			ny = bm[4] * sv->nx + bm[5] * sv->ny + bm[6]  * sv->nz;
			nz = bm[8] * sv->nx + bm[9] * sv->ny + bm[10] * sv->nz;
		}
		float nlen = sqrtf(nx * nx + ny * ny + nz * nz);
		if (nlen > 1e-6f) { nx /= nlen; ny /= nlen; nz /= nlen; }
		else { nx = sv->nx; ny = sv->ny; nz = sv->nz; }

		*dv = *sv;
		dv->x = px; dv->y = py; dv->z = pz;
		dv->nx = nx; dv->ny = ny; dv->nz = nz;
	}
}

#endif /* !ND_MOB_ANIM_H */
