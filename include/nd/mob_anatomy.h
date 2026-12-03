/* mob_anatomy.h — Pure-C musculoskeletal harmonic sculpting & articulated 5-digit hands.
 *
 * Applies continuous anatomical muscle/bone surface modulation to biped Catmull-Clark
 * control cages (sternum furrow, pectoral shelves, dorsal spinal groove, scapulae,
 * deltoid/biceps/triceps, brachioradialis, quadriceps/patella, calf/Achilles pinch)
 * scaled by continuous 5-stage ontogeny (Baby -> Child -> Youth -> Adult -> Elder)
 * and builds an articulated 5-digit palm + thumb + 4-finger hand cage.
 *
 * Included by mob_mesh3d.h after mob_subdiv.h. Zero external dependencies.
 */

#ifndef ND_MOB_ANATOMY_H
#define ND_MOB_ANATOMY_H

#include <math.h>
#include <stdint.h>

/* Sculpt musculoskeletal harmonics onto a biped control cage before Catmull-Clark
 * subdivision. Coordinates are in meters (+X right, +Y forward, +Z up). */
static inline void
mob_anat_sculpt_biped_cage(mob_sd_mesh_t *cage, const mob_skel3d_t *skel,
                           float age, float weight, float v_taper)
{
	if (!cage || !skel || cage->vtx_count == 0u) return;

	float baby  = 1.0f - mob_head_smoothstep(0.02f, 0.28f, age);
	float adult = mob_head_smoothstep(0.14f, 0.54f, age);
	float elder = mob_head_smoothstep(0.74f, 1.00f, age);

	/* Babies have round subcutaneous fat; adults show defined muscle; elders lean & bony */
	float musc  = mob_lerpf(0.08f, 0.85f + 0.35f * v_taper, adult)
	            * (1.0f - 0.36f * elder)
	            * mob_clampf(1.12f - 0.28f * weight, 0.65f, 1.25f);
	float bone_sharp = (0.35f + 0.65f * adult) * (1.0f + 0.38f * elder) * (1.0f - 0.72f * baby);

	float z_hip   = skel->bones[MOB_BIPED_PELVIS].hz;
	float z_waist = skel->bones[MOB_BIPED_PELVIS].tz;
	float z_chest = skel->bones[MOB_BIPED_CHEST].hz;
	float z_shld  = skel->bones[MOB_BIPED_CHEST].tz;
	float z_knee  = skel->bones[MOB_BIPED_LEG_L_LO].hz;
	float z_ankle = skel->bones[MOB_BIPED_FOOT_L].hz;

	float torso_span = (z_shld - z_hip > 0.05f) ? (z_shld - z_hip) : 0.45f;
	float leg_span   = (z_hip - z_ankle > 0.05f) ? (z_hip - z_ankle) : 0.75f;

	for (uint32_t i = 0; i < cage->vtx_count; i++) {
		mob_sd_vtx_t *v = &cage->vtx[i];
		uint8_t b = v->bone0;

		/* 1. Torso musculoskeletal planes (Pelvis, Spine, Chest) */
		if (b == MOB_BIPED_PELVIS || b == MOB_BIPED_SPINE_LO || b == MOB_BIPED_CHEST) {
			float rad = sqrtf(v->x * v->x + v->y * v->y);
			if (rad > 0.025f) {
				float ux = v->x / rad;
				float uy = v->y / rad;
				float ht = mob_clampf((v->z - z_hip) / torso_span, 0.0f, 1.0f);

				/* Dorsal spinal furrow (-Y center) flanked by erector spinae & scapulae */
				if (uy < -0.15f) {
					float back_w = mob_clampf((-uy - 0.15f) / 0.85f, 0.0f, 1.0f);
					float spine_groove = expf(-ux * ux * 22.0f) * back_w;
					float erector      = expf(-(fabsf(ux) - 0.36f) * (fabsf(ux) - 0.36f) * 18.0f) * back_w;
					float scapula      = expf(-(fabsf(ux) - 0.48f) * (fabsf(ux) - 0.48f) * 14.0f)
					                   * mob_head_smoothstep(0.45f, 0.78f, ht)
					                   * (1.0f - mob_head_smoothstep(0.84f, 1.00f, ht)) * back_w;
					float glute        = expf(-(fabsf(ux) - 0.38f) * (fabsf(ux) - 0.38f) * 12.0f)
					                   * (1.0f - mob_head_smoothstep(0.08f, 0.30f, ht)) * back_w;

					float dr = (-0.011f * (0.5f + 0.5f * bone_sharp) * spine_groove)
					         + ( 0.008f * musc * erector)
					         + ( 0.012f * (0.6f * musc + 0.4f * bone_sharp) * scapula)
					         + ( 0.014f * (0.5f + 0.5f * musc) * glute);
					v->x += ux * dr;
					v->y += uy * dr;
				}
				/* Anterior sternum groove + pectoral shelves + rectus plane (+Y) */
				if (uy > 0.15f) {
					float fwd_w = mob_clampf((uy - 0.15f) / 0.85f, 0.0f, 1.0f);
					float chest_band = mob_head_smoothstep(0.46f, 0.68f, ht)
					                 * (1.0f - mob_head_smoothstep(0.82f, 0.98f, ht));
					float sternum = expf(-ux * ux * 26.0f) * chest_band * fwd_w;
					float pec     = expf(-(fabsf(ux) - 0.40f) * (fabsf(ux) - 0.40f) * 14.0f) * chest_band * fwd_w;
					float clav    = expf(-((ht - 0.90f) * (ht - 0.90f)) * 90.0f)
					              * (1.0f - expf(-ux * ux * 24.0f)) * fwd_w;
					float rectus  = expf(-(fabsf(ux) - 0.24f) * (fabsf(ux) - 0.24f) * 18.0f)
					              * mob_head_smoothstep(0.18f, 0.36f, ht)
					              * (1.0f - mob_head_smoothstep(0.48f, 0.64f, ht)) * fwd_w;
					float waist_pinch = mob_head_smoothstep(0.18f, 0.36f, ht)
					                  * (1.0f - mob_head_smoothstep(0.36f, 0.58f, ht))
					                  * (1.0f - baby * 0.85f);

					float dr = (-0.010f * (0.6f * musc + 0.4f * bone_sharp) * sternum)
					         + ( 0.013f * musc * pec)
					         + ( 0.008f * bone_sharp * clav)
					         + ( 0.006f * musc * rectus);
					v->x += ux * dr - ux * (0.010f * v_taper * waist_pinch);
					v->y += uy * dr;
				}
				(void)z_waist;
				(void)z_chest;
			}
		}

		/* 2. Leg anatomical landmarks (Quadriceps sweep, Knee patella, Calf belly, Achilles pinch) */
		if (b == MOB_BIPED_LEG_L_UP || b == MOB_BIPED_LEG_R_UP ||
		    b == MOB_BIPED_LEG_L_LO || b == MOB_BIPED_LEG_R_LO) {
			float sx = (b == MOB_BIPED_LEG_L_UP || b == MOB_BIPED_LEG_L_LO)
			         ? skel->bones[MOB_BIPED_LEG_L_UP].hx : skel->bones[MOB_BIPED_LEG_R_UP].hx;
			float side = (sx < 0.0f) ? -1.0f : 1.0f;
			float dx = v->x - sx;
			float dy = v->y;
			float rad = sqrtf(dx * dx + dy * dy);
			if (rad > 0.012f) {
				float ux = dx / rad;
				float uy = dy / rad;
				float lt = mob_clampf((v->z - z_ankle) / leg_span, 0.0f, 1.0f);
				float knee_t = mob_clampf((z_knee - z_ankle) / leg_span, 0.25f, 0.65f);

				/* Quadriceps anterior sweep above knee */
				float quad = mob_head_smoothstep(knee_t + 0.06f, knee_t + 0.28f, lt)
				           * (1.0f - mob_head_smoothstep(0.84f, 1.0f, lt))
				           * mob_clampf(uy * 0.7f + 0.3f, 0.0f, 1.0f);
				/* Calf gastrocnemius posterior-outer fullness below knee */
				float calf = mob_head_smoothstep(0.14f, knee_t - 0.14f, lt)
				           * (1.0f - mob_head_smoothstep(knee_t - 0.14f, knee_t - 0.02f, lt))
				           * mob_clampf(-uy * 0.8f + 0.2f, 0.0f, 1.0f);
				/* Achilles tendon narrowing near ankle */
				float achilles = (1.0f - mob_head_smoothstep(0.02f, 0.16f, lt))
				               * mob_clampf(-uy, 0.0f, 1.0f);
				/* Anterior shin tibial ridge */
				float shin = mob_head_smoothstep(0.04f, knee_t - 0.04f, lt)
				           * (1.0f - mob_head_smoothstep(knee_t - 0.04f, knee_t + 0.04f, lt))
				           * expf(-ux * ux * 12.0f) * mob_clampf(uy, 0.0f, 1.0f);

				float dr = ( 0.008f * musc * quad)
				         + ( 0.011f * musc * calf)
				         - ( 0.007f * bone_sharp * achilles)
				         + ( 0.004f * bone_sharp * shin);
				v->x += ux * dr + side * (0.003f * musc * calf * (ux * side > 0.0f ? 1.0f : 0.0f));
				v->y += uy * dr;
			}
		}

		/* 3. Arm deltoid / bicep / forearm taper */
		if (b == MOB_BIPED_ARM_L_UP || b == MOB_BIPED_ARM_R_UP ||
		    b == MOB_BIPED_ARM_L_LO || b == MOB_BIPED_ARM_R_LO) {
			const mob_bone_t *bu = (b == MOB_BIPED_ARM_L_UP || b == MOB_BIPED_ARM_L_LO)
			                     ? &skel->bones[MOB_BIPED_ARM_L_UP] : &skel->bones[MOB_BIPED_ARM_R_UP];
			const mob_bone_t *bl = (b == MOB_BIPED_ARM_L_UP || b == MOB_BIPED_ARM_L_LO)
			                     ? &skel->bones[MOB_BIPED_ARM_L_LO] : &skel->bones[MOB_BIPED_ARM_R_LO];
			float arm_z0 = bl->tz;
			float arm_z1 = bu->hz;
			float at = mob_clampf((v->z - arm_z0) / ((arm_z1 - arm_z0 > 0.05f) ? (arm_z1 - arm_z0) : 0.45f), 0.0f, 1.0f);
			float cx = mob_lerpf(bl->tx, bu->hx, at);
			float cy = mob_lerpf(bl->ty, bu->hy, at);
			float dx = v->x - cx;
			float dy = v->y - cy;
			float rad = sqrtf(dx * dx + dy * dy);
			if (rad > 0.010f) {
				float ux = dx / rad;
				float uy = dy / rad;
				float side = (bu->hx < 0.0f) ? -1.0f : 1.0f;
				/* Outer deltoid cap near shoulder (at in 0.74..0.98) */
				float delt = mob_head_smoothstep(0.70f, 0.88f, at)
				           * mob_clampf(ux * side * 0.7f + 0.3f, 0.0f, 1.0f);
				/* Anterior bicep bulge (at in 0.56..0.78) */
				float bicep = mob_head_smoothstep(0.54f, 0.68f, at)
				            * (1.0f - mob_head_smoothstep(0.68f, 0.82f, at))
				            * mob_clampf(uy, 0.0f, 1.0f);
				/* Lateral brachioradialis forearm flare just below elbow (at in 0.24..0.46) */
				float fore = mob_head_smoothstep(0.18f, 0.36f, at)
				           * (1.0f - mob_head_smoothstep(0.36f, 0.50f, at))
				           * mob_clampf(uy * 0.5f + ux * side * 0.5f, 0.0f, 1.0f);
				float dr = 0.009f * musc * delt + 0.007f * musc * bicep + 0.005f * musc * fore;
				v->x += ux * dr;
				v->y += uy * dr;
			}
		}
	}
}

/* Emit a sculpted 5-digit articulated hand (contoured palm + 4 curled fingers + opposable thumb)
 * into a Catmull-Clark control cage using profile lofts so knuckles & wrist taper cleanly. */
static inline void
mob_anat_emit_hand(mob_sd_mesh_t *cage, float sx,
                   const mob_bone_t *al, const mob_bone_t *ah,
                   uint8_t b_lo, uint8_t b_hd, uint8_t tile_skin)
{
	if (!cage || !al || !ah) return;
	float hlen = fabsf(ah->hz - ah->tz);
	if (hlen < 0.02f) hlen = 0.09f;
	float hr = ah->r0 * 1.18f;
	if (hr < 0.010f) hr = 0.028f;

	/* 1. Contoured Metacarpal Palm Loft (wrist -> knuckle arch) */
	mob_sd_ring_t palm[4] = {
		{ al->tx, al->ty, ah->hz,
		  hr * 0.42f, hr * 0.72f, 0.0f, 0.00f,
		  b_hd, b_lo, 0.75f, 1u,
		  MOB_MAT_SKIN, MOB_PAL_PRIMARY, tile_skin, 1.4f, 0.96f, 0.96f, 0.96f, 0.94f, 0.0f, 0.0f },
		{ mob_lerpf(ah->hx, ah->tx, 0.25f), mob_lerpf(ah->hy, ah->ty, 0.25f) + hr * 0.05f, mob_lerpf(ah->hz, ah->tz, 0.22f),
		  hr * 0.46f, hr * 0.96f, 0.0f, 0.35f,
		  b_hd, b_lo, 0.88f, 0u,
		  MOB_MAT_SKIN, MOB_PAL_PRIMARY, tile_skin, 1.4f, 0.99f, 0.98f, 0.98f, 0.98f, 0.0f, 0.0f },
		{ mob_lerpf(ah->hx, ah->tx, 0.56f), mob_lerpf(ah->hy, ah->ty, 0.56f) + hr * 0.04f, mob_lerpf(ah->hz, ah->tz, 0.48f),
		  hr * 0.44f, hr * 1.00f, 0.0f, 0.72f,
		  b_hd, b_hd, 1.0f, 1u,
		  MOB_MAT_SKIN, MOB_PAL_PRIMARY, tile_skin, 1.4f, 1.00f, 0.99f, 0.98f, 1.00f, 0.0f, 0.0f },
		{ mob_lerpf(ah->hx, ah->tx, 0.66f), mob_lerpf(ah->hy, ah->ty, 0.66f), mob_lerpf(ah->hz, ah->tz, 0.56f),
		  hr * 0.34f, hr * 0.88f, 0.0f, 1.00f,
		  b_hd, b_hd, 1.0f, 0u,
		  MOB_MAT_SKIN, MOB_PAL_PRIMARY, tile_skin, 1.4f, 0.98f, 0.97f, 0.96f, 0.96f, 0.0f, 0.0f }
	};
	mob_sd_add_profile_loft(cage, palm, 4, 6, NULL, NULL, NULL,
	                        1.0f, 0.0f, 0.0f, 1, 1, 0.22f, 0.22f, NULL, NULL);

	/* 2. Four distinct articulated fingers (index -> pinky), naturally curled inward toward torso */
	static const float k_fy[4]   = {  0.66f,  0.22f, -0.22f, -0.64f };
	static const float k_flen[4] = {  0.50f,  0.56f,  0.52f,  0.42f };
	static const float k_frad[4] = {  0.22f,  0.23f,  0.21f,  0.18f };
	float z_knuckle = mob_lerpf(ah->hz, ah->tz, 0.50f);

	for (int f = 0; f < 4; f++) {
		float fy = ah->ty + hr * k_fy[f];
		float fl = hlen * k_flen[f];
		float fr = hr * k_frad[f];
		float curl = -sx * fr * 0.65f; /* gentle relaxed grip curl inward */
		mob_sd_ring_t dig[3] = {
			{ ah->tx, fy, z_knuckle,
			  fr * 1.02f, fr * 1.02f, 0.0f, 0.0f,
			  b_hd, b_hd, 1.0f, 0u,
			  MOB_MAT_SKIN, MOB_PAL_PRIMARY, tile_skin, 1.2f, 0.98f, 0.97f, 0.96f, 0.95f, 0.0f, 0.0f },
			{ ah->tx + curl * 0.45f, fy, z_knuckle - fl * 0.52f,
			  fr * 0.92f, fr * 0.92f, 0.0f, 0.5f,
			  b_hd, b_hd, 1.0f, 0u,
			  MOB_MAT_SKIN, MOB_PAL_PRIMARY, tile_skin, 1.2f, 0.97f, 0.95f, 0.94f, 0.96f, 0.0f, 0.0f },
			{ ah->tx + curl * 1.25f, fy, z_knuckle - fl,
			  fr * 0.68f, fr * 0.72f, 0.0f, 1.0f,
			  b_hd, b_hd, 1.0f, 0u,
			  MOB_MAT_SKIN, MOB_PAL_PRIMARY, tile_skin, 1.2f, 0.95f, 0.92f, 0.90f, 0.94f, 0.0f, 0.0f }
		};
		mob_sd_add_profile_loft(cage, dig, 3, 4, NULL, NULL, NULL,
		                        1.0f, 0.0f, 0.0f, 1, 1, 0.35f, 0.45f, NULL, NULL);
	}

	/* 3. Opposable articulated thumb (2 phalanges forward & inward) */
	float tx0 = ah->hx - sx * hr * 0.20f;
	float ty0 = ah->hy + hr * 0.84f;
	float tz0 = mob_lerpf(ah->hz, ah->tz, 0.28f);
	float tr  = hr * 0.26f;
	mob_sd_ring_t thumb[3] = {
		{ tx0, ty0, tz0,
		  tr * 1.10f, tr * 1.05f, 0.0f, 0.0f,
		  b_hd, b_lo, 0.90f, 0u,
		  MOB_MAT_SKIN, MOB_PAL_PRIMARY, tile_skin, 1.2f, 0.98f, 0.97f, 0.96f, 0.96f, 0.0f, 0.0f },
		{ tx0 - sx * tr * 0.70f, ty0 + hr * 0.42f, tz0 - hlen * 0.16f,
		  tr * 0.92f, tr * 0.90f, 0.0f, 0.5f,
		  b_hd, b_hd, 1.0f, 0u,
		  MOB_MAT_SKIN, MOB_PAL_PRIMARY, tile_skin, 1.2f, 0.97f, 0.96f, 0.95f, 0.96f, 0.0f, 0.0f },
		{ tx0 - sx * tr * 1.15f, ty0 + hr * 0.52f, tz0 - hlen * 0.34f,
		  tr * 0.72f, tr * 0.72f, 0.0f, 1.0f,
		  b_hd, b_hd, 1.0f, 0u,
		  MOB_MAT_SKIN, MOB_PAL_PRIMARY, tile_skin, 1.2f, 0.96f, 0.94f, 0.92f, 0.95f, 0.0f, 0.0f }
	};
	mob_sd_add_profile_loft(cage, thumb, 3, 4, NULL, NULL, NULL,
	                        1.0f, 0.0f, 0.0f, 1, 1, 0.35f, 0.45f, NULL, NULL);
}

#endif /* ND_MOB_ANATOMY_H */
