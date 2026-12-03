/* mob_ik.h — Pure-C analytical 2-bone sagittal Foot IK & pelvis slope grounding.
 *
 * Solves exact Law-of-Cosines knee/hock flexion and pelvis drop so biped boots
 * and quadruped hooves/paws plant solidly on sloped or uneven terrain without
 * floating or clipping.
 *
 * Included by mob_anim.h after mob_mesh3d.h. Zero external dependencies.
 */

#ifndef ND_MOB_IK_H
#define ND_MOB_IK_H

#include <math.h>
#include <stdint.h>

/* Solve a 2-bone sagittal leg chain (L1 = upper bone, L2 = lower bone) from
 * hip pivot to ankle/foot target offset (target_dy forward, target_down >= 0).
 *   bend_sign < 0 : knee bends backward (human knee, quad foreleg carpus)
 *   bend_sign > 0 : knee/hock bends forward (quad hind stifle/hock)
 * Outputs joint angles (out_hip_rx, out_knee_rx) in radians matching mob_m34_pivot_euler. */
static inline void
mob_ik_solve_2bone_sagittal(float L1, float L2,
                            float target_dy, float target_down,
                            float bend_sign,
                            float *out_hip_rx, float *out_knee_rx)
{
	if (!out_hip_rx || !out_knee_rx || L1 < 1e-4f || L2 < 1e-4f)
		return;

	float min_r = fabsf(L1 - L2) + 0.015f * (L1 + L2);
	float max_r = 0.994f * (L1 + L2);
	float td = (target_down > 0.01f) ? target_down : 0.01f;
	float d = sqrtf(target_dy * target_dy + td * td);
	if (d < min_r) d = min_r;
	if (d > max_r) d = max_r;

	float cos_k = (L1 * L1 + L2 * L2 - d * d) / (2.0f * L1 * L2);
	cos_k = mob_clampf(cos_k, -0.9999f, 0.9999f);
	float knee_flex = 3.14159265f - acosf(cos_k); /* >= 0 */

	float cos_h = (L1 * L1 + d * d - L2 * L2) / (2.0f * L1 * d);
	cos_h = mob_clampf(cos_h, -0.9999f, 0.9999f);
	float hip_off = acosf(cos_h);

	float base_a = atan2f(target_dy, td);
	float sgn = (bend_sign < 0.0f) ? -1.0f : 1.0f;

	/* When sgn < 0 (knee bends back: knee_rx = -knee_flex), hip leans +hip_off forward */
	*out_hip_rx  = base_a - sgn * hip_off;
	*out_knee_rx = sgn * knee_flex;
}

static inline float
mob_ik_bone_len(const mob_bone_t *b)
{
	float dx = b->tx - b->hx;
	float dy = b->ty - b->hy;
	float dz = b->tz - b->hz;
	return sqrtf(dx * dx + dy * dy + dz * dz);
}

/* Apply analytical 2-bone foot IK to a biped pose (called before mob_eval_fk_chain).
 *   foot_dz[0..1] = ground height delta (m) under Left and Right feet vs actor root z.
 *   stance_w[0..1] = [0..1] stance blend (1 = planted, 0 = mid-swing / airborne). */
static inline void
mob_ik_apply_biped(const mob_skel3d_t *sk,
                   const float foot_dz[2],
                   const float stance_w[2],
                   float slope_pitch,
                   float *rx,
                   float *inout_root_dz)
{
	if (!sk || !foot_dz || !stance_w || !rx || !inout_root_dz)
		return;
	float dzL = mob_clampf(foot_dz[0], -0.45f, 0.45f);
	float dzR = mob_clampf(foot_dz[1], -0.45f, 0.45f);
	float swL = mob_clampf(stance_w[0], 0.0f, 1.0f);
	float swR = mob_clampf(stance_w[1], 0.0f, 1.0f);
	if (swL < 0.01f && swR < 0.01f) return;

	/* Drop pelvis to match the lower-standing planted foot so neither leg hyper-extends */
	float min_dz = (dzL < dzR) ? dzL : dzR;
	float drop_w = (swL > swR) ? swL : swR;
	/* Also prevent uphill knee from locking over-straight: gentle 1.5cm natural flexion margin */
	float pelvis_drop = min_dz * drop_w;
	*inout_root_dz += pelvis_drop;

	const uint8_t up_b[2] = { MOB_BIPED_LEG_L_UP, MOB_BIPED_LEG_R_UP };
	const uint8_t lo_b[2] = { MOB_BIPED_LEG_L_LO, MOB_BIPED_LEG_R_LO };
	const uint8_t ft_b[2] = { MOB_BIPED_FOOT_L,   MOB_BIPED_FOOT_R };
	const float   dzs[2]  = { dzL, dzR };
	const float   sws[2]  = { swL, swR };

	for (int s = 0; s < 2; s++) {
		if (sws[s] < 0.01f) continue;
		const mob_bone_t *bu = &sk->bones[up_b[s]];
		const mob_bone_t *bl = &sk->bones[lo_b[s]];
		float L1 = mob_ik_bone_len(bu);
		float L2 = mob_ik_bone_len(bl);
		float rest_down = bu->hz - bl->tz;
		if (L1 < 0.05f || L2 < 0.05f || rest_down < 0.05f) continue;

		/* Compute current FK ankle forward/down offset from hip */
		float a1 = rx[up_b[s]] + rx[MOB_BIPED_PELVIS];
		float a2 = a1 + rx[lo_b[s]];
		float fk_dy   = L1 * sinf(a1) + L2 * sinf(a2);
		float fk_down = L1 * cosf(a1) + L2 * cosf(a2);

		/* Target ankle height: rest_down + pelvis_drop - foot_dz (so uphill foot lifts up) */
		float tgt_down = rest_down + pelvis_drop - dzs[s];
		float blend_down = mob_lerpf(fk_down, tgt_down, sws[s]);

		float ik_h = 0.0f, ik_k = 0.0f;
		mob_ik_solve_2bone_sagittal(L1, L2, fk_dy, blend_down, -1.0f, &ik_h, &ik_k);

		/* Remove pelvis pitch so global thigh matches ik_h cleanly */
		rx[up_b[s]] = mob_lerpf(rx[up_b[s]], ik_h - rx[MOB_BIPED_PELVIS], sws[s]);
		rx[lo_b[s]] = mob_lerpf(rx[lo_b[s]], ik_k, sws[s]);
		float foot_flat = mob_clampf(slope_pitch - (rx[MOB_BIPED_PELVIS] + rx[up_b[s]] + rx[lo_b[s]]),
		                             -0.45f, 0.45f);
		rx[ft_b[s]] = mob_lerpf(rx[ft_b[s]], foot_flat, sws[s] * 0.85f);
	}
}

/* Apply analytical 2-bone foot IK to a 4-legged quadruped pose (FL, FR, BL, BR). */
static inline void
mob_ik_apply_quadruped(const mob_skel3d_t *sk,
                       const float foot_dz[4],
                       const float stance_w[4],
                       float *rx,
                       float *inout_root_dz)
{
	if (!sk || !foot_dz || !stance_w || !rx || !inout_root_dz)
		return;

	float min_dz = 0.0f;
	float max_sw = 0.0f;
	for (int k = 0; k < 4; k++) {
		float dz = mob_clampf(foot_dz[k], -0.35f, 0.35f);
		if (k == 0 || dz < min_dz) min_dz = dz;
		if (stance_w[k] > max_sw) max_sw = stance_w[k];
	}
	if (max_sw < 0.01f) return;

	float pelvis_drop = min_dz * max_sw;
	*inout_root_dz += pelvis_drop;

	static const uint8_t up_b[4] = {
		MOB_BONE_LEG_FL_UP, MOB_BONE_LEG_FR_UP, MOB_BONE_LEG_BL_UP, MOB_BONE_LEG_BR_UP
	};
	static const uint8_t lo_b[4] = {
		MOB_BONE_LEG_FL_LO, MOB_BONE_LEG_FR_LO, MOB_BONE_LEG_BL_LO, MOB_BONE_LEG_BR_LO
	};

	for (int k = 0; k < 4; k++) {
		float sw = mob_clampf(stance_w[k], 0.0f, 1.0f);
		if (sw < 0.01f) continue;
		const mob_bone_t *bu = &sk->bones[up_b[k]];
		const mob_bone_t *bl = &sk->bones[lo_b[k]];
		float L1 = mob_ik_bone_len(bu);
		float L2 = mob_ik_bone_len(bl);
		float rest_down = bu->hz - bl->tz;
		if (L1 < 0.03f || L2 < 0.03f || rest_down < 0.03f) continue;

		float a1 = rx[up_b[k]] + rx[MOB_BONE_PELVIS];
		float a2 = a1 + rx[lo_b[k]];
		float fk_dy   = L1 * sinf(a1) + L2 * sinf(a2);
		float fk_down = L1 * cosf(a1) + L2 * cosf(a2);

		float dz = mob_clampf(foot_dz[k], -0.35f, 0.35f);
		float tgt_down = rest_down + pelvis_drop - dz;
		float blend_down = mob_lerpf(fk_down, tgt_down, sw);

		/* Front knees bend back (-1); hind hocks bend forward (+1) */
		float bsign = (k < 2) ? -1.0f : 1.0f;
		float ik_h = 0.0f, ik_k = 0.0f;
		mob_ik_solve_2bone_sagittal(L1, L2, fk_dy, blend_down, bsign, &ik_h, &ik_k);

		rx[up_b[k]] = mob_lerpf(rx[up_b[k]], ik_h - rx[MOB_BONE_PELVIS], sw);
		rx[lo_b[k]] = mob_lerpf(rx[lo_b[k]], ik_k, sw);
	}
}

#endif /* ND_MOB_IK_H */
