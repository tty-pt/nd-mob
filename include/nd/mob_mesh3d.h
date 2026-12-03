/* mob_mesh3d.h — Pure-C skeleton-first procedural 3D creature mesh generator.
 *
 * Phase 1, 2 & 3 of CREATURES.md:
 *   1. Build metric skeleton from creature_dna_t + creature_state_t (aging curves).
 *   2. Emit watertight, outward-wound sculpted anatomical volumes (fleece puffs,
 *      cupped elliptical ears, 3D eyes + catchlights, nose pad, flared hooves)
 *      with 2-bone smooth skinning weights, sub-material IDs, baked object-space
 *      AO, and exact centered/z-grounded bind skeleton + bounding box.
 *
 * Zero external dependencies beyond <nd/mob_dna.h>, <math.h>, <stdint.h>.
 */

#ifndef ND_MOB_MESH3D_H
#define ND_MOB_MESH3D_H

#include <nd/mob_dna.h>
#include <math.h>
#include <stdint.h>

#define MOB_MAX_BONES 32

typedef enum {
	MOB_MAT_WOOL    = 0, /* Sculpted fleece / fur / plumage: velvet grazing sheen + sunlit rim */
	MOB_MAT_SKIN    = 1, /* Sleek skin / face / muzzle / ears / hands: warm subsurface scatter */
	MOB_MAT_GLOSS   = 2, /* Glossy eyes, catchlights, nose pad, hooves, horns, wet scales */
	MOB_MAT_CLOTH   = 3, /* Matte woven fabric / tunics / robes / cloaks */
	MOB_MAT_LEATHER = 4, /* Boots, belts, straps, vests, saddles */
	MOB_MAT_METAL   = 5, /* Armor, helms, cuirasses, buckles, blades */
	MOB_MAT_HAIR    = 6, /* Human hair, beards, manes */
	MOB_MAT_COUNT
} mob_mat_t;

typedef enum {
	MOB_BONE_PELVIS = 0,
	MOB_BONE_SPINE_MID,
	MOB_BONE_CHEST,
	MOB_BONE_NECK,
	MOB_BONE_HEAD,
	MOB_BONE_SNOUT,
	MOB_BONE_EAR_L,
	MOB_BONE_EAR_R,
	MOB_BONE_HORN_L,
	MOB_BONE_HORN_R,
	MOB_BONE_TAIL,
	MOB_BONE_LEG_FL_UP,
	MOB_BONE_LEG_FL_LO,
	MOB_BONE_LEG_FR_UP,
	MOB_BONE_LEG_FR_LO,
	MOB_BONE_LEG_BL_UP,
	MOB_BONE_LEG_BL_LO,
	MOB_BONE_LEG_BR_UP,
	MOB_BONE_LEG_BR_LO,
	MOB_UNGULATE_MANE,     /* secondary spring bone for mane */
	MOB_UNGULATE_TAIL_TIP, /* secondary spring bone for tail tip */
	MOB_UNGULATE_BONE_COUNT
} mob_ungulate_bone_t;

typedef enum {
	MOB_FISH_BODY_MID = 0,
	MOB_FISH_HEAD,
	MOB_FISH_SNOUT,
	MOB_FISH_TAIL_1,
	MOB_FISH_TAIL_2,
	MOB_FISH_CAUDAL_UP,
	MOB_FISH_CAUDAL_LO,
	MOB_FISH_DORSAL,
	MOB_FISH_PEC_L,
	MOB_FISH_PEC_R,
	MOB_FISH_PELVIC,
	MOB_PISCINE_BONE_COUNT
} mob_piscine_bone_t;

typedef enum {
	MOB_BIRD_PELVIS = 0,
	MOB_BIRD_CHEST,
	MOB_BIRD_NECK,
	MOB_BIRD_HEAD,
	MOB_BIRD_BEAK,
	MOB_BIRD_TAIL,
	MOB_BIRD_WING_L_IN,
	MOB_BIRD_WING_L_OUT,
	MOB_BIRD_WING_R_IN,
	MOB_BIRD_WING_R_OUT,
	MOB_BIRD_LEG_L,
	MOB_BIRD_FOOT_L,
	MOB_BIRD_LEG_R,
	MOB_BIRD_FOOT_R,
	MOB_BIRD_CREST,
	MOB_AVIAN_BONE_COUNT
} mob_avian_bone_t;

typedef enum {
	MOB_BIPED_PELVIS = 0,
	MOB_BIPED_SPINE_LO,
	MOB_BIPED_CHEST,
	MOB_BIPED_NECK,
	MOB_BIPED_HEAD,
	MOB_BIPED_HAIR,       /* hair cap / headgear / helm */
	MOB_BIPED_CLAVICLE_L,
	MOB_BIPED_ARM_L_UP,
	MOB_BIPED_ARM_L_LO,
	MOB_BIPED_HAND_L,     /* left held-item attachment socket */
	MOB_BIPED_CLAVICLE_R,
	MOB_BIPED_ARM_R_UP,
	MOB_BIPED_ARM_R_LO,
	MOB_BIPED_HAND_R,     /* right held-item attachment socket */
	MOB_BIPED_LEG_L_UP,
	MOB_BIPED_LEG_L_LO,
	MOB_BIPED_FOOT_L,
	MOB_BIPED_LEG_R_UP,
	MOB_BIPED_LEG_R_LO,
	MOB_BIPED_FOOT_R,
	MOB_BIPED_CLOAK,      /* upper cape / cloak bone */
	MOB_BIPED_CLOAK_MID,  /* mid-cloak secondary spring bone */
	MOB_BIPED_CLOAK_HEM,  /* cloak hem secondary spring bone */
	MOB_BIPED_HAIR_BACK,  /* trailing hair cards secondary spring bone */
	MOB_BIPED_BEARD,      /* chin/jaw beard cards secondary spring bone */
	MOB_BIPED_BONE_COUNT
} mob_biped_bone_t;

typedef struct {
	int8_t parent;
	float hx, hy, hz; /* head position (meters) */
	float tx, ty, tz; /* tail position (meters) */
	float r0, r1;     /* radius at head and tail (meters) */
} mob_bone_t;

typedef struct {
	mob_bone_t bones[MOB_MAX_BONES];
	uint8_t count;
} mob_skel3d_t;

typedef struct {
	float x, y, z;
	float nx, ny, nz;
	float r, g, b, a;
	float ao;          /* baked sculptural ambient occlusion [0.4..1.0] */
	uint8_t bone_idx;  /* primary bone */
	uint8_t bone_idx2; /* secondary blend bone (== bone_idx if rigid) */
	uint8_t mat_id;    /* mob_mat_t: WOOL/SKIN/GLOSS/CLOTH/LEATHER/METAL/HAIR */
	uint8_t pal_slot;  /* mob_pal_slot_t: 0=baked RGB, 1..4=per-instance palette[0..3] */
	float bone_weight; /* weight of bone_idx in (0..1]; bone_idx2 gets (1 - bone_weight) */
	float u, v;        /* tile-local UV in [0..1] (wrapped for tiling materials) */
	uint8_t uv_tile;   /* mob_atlas_tile_t: 0=none, 1..11=procedural atlas tile */
	uint8_t surf_flags;/* MOB_SURF_CUTOUT | MOB_SURF_ANISO_V | MOB_SURF_BLINK */
	uint8_t aux0;      /* signed eyelid blink travel (128=0) / card layer */
	uint8_t aux1;      /* reserved / secondary hint */
	float uv_scale;    /* UV detail tiling / anisotropy strength (default 1.0) */
} mob_vtx3d_t;

typedef struct {
	mob_vtx3d_t *vtx;
	uint16_t *idx;
	uint32_t vtx_count;
	uint32_t idx_count;
	uint32_t max_vtx;
	uint32_t max_idx;
	float min_x, max_x;
	float min_y, max_y;
	float min_z, max_z;
	mob_skel3d_t skel; /* centered & z-grounded bind skeleton matching vtx space */
} mob_mesh3d_t;

static inline float
mob_clampf(float v, float lo, float hi)
{
	return v < lo ? lo : (v > hi ? hi : v);
}

static inline float
mob_lerpf(float a, float b, float t)
{
	return a + (b - a) * t;
}

static inline void
mob_rgba_u32(uint32_t c, float *r, float *g, float *b, float *a)
{
	*r = (float)((c >> 24) & 0xFFu) / 255.0f;
	*g = (float)((c >> 16) & 0xFFu) / 255.0f;
	*b = (float)((c >> 8)  & 0xFFu) / 255.0f;
	*a = (float)(c & 0xFFu) / 255.0f;
}

#include <nd/mob_atlas.h>

static inline uint8_t
mob_mat_default_tile(uint8_t mat_id)
{
	switch (mat_id) {
	case MOB_MAT_WOOL:    return MOB_TILE_WOOL;
	case MOB_MAT_SKIN:    return MOB_TILE_SKIN;
	case MOB_MAT_CLOTH:   return MOB_TILE_CLOTH;
	case MOB_MAT_LEATHER: return MOB_TILE_LEATHER;
	case MOB_MAT_METAL:   return MOB_TILE_METAL;
	case MOB_MAT_HAIR:    return MOB_TILE_HAIR_LOCK;
	default:              return MOB_TILE_NONE;
	}
}

#include <nd/mob_sdf.h>
#include <nd/mob_subdiv.h>
#include <nd/mob_head3d.h>
#include <nd/mob_anatomy.h>

/* Phase 1: Build QUAD_UNGULATE skeleton with 5-stage baby->elder allometry.
 * Coordinate convention (meters): +Y is forward (nose), +Z is up, +X is right.
 */
static inline void
mob_build_ungulate_skel(const creature_dna_t *dna, const creature_state_t *st,
                        mob_skel3d_t *out)
{
	float age  = mob_clampf(st ? st->age : 0.5f, 0.0f, 1.0f);
	float wt   = mob_clampf(st ? st->weight : 0.6f, 0.0f, 1.0f);
	float coat = (st && st->coat_state) ? 0.15f : dna->coat_density;
	float base_m = (dna->base_scale > 0.05f) ? dna->base_scale : 1.0f;

	/* Continuous baby -> child -> youth -> adult -> elder allometry:
	 *   newborn: ~0.46x scale, proportionally longer spindly legs, large cranium,
	 *            stubby muzzle, zero horns.
	 *   elder:   deeper belly/dewlap, subtle swayback, slightly lowered head. */
	float baby        = 1.0f - mob_head_smoothstep(0.02f, 0.30f, age);
	float elder       = mob_head_smoothstep(0.72f, 1.00f, age);
	float mat_t       = mob_head_smoothstep(0.00f, 0.52f, age);
	float growth      = mob_lerpf(0.46f, 1.00f, mat_t) * (1.0f - 0.03f * elder) * base_m;
	float head_ratio  = mob_lerpf(1.42f, 0.92f, mob_head_smoothstep(0.00f, 0.56f, age));
	float snout_ratio = mob_lerpf(0.62f, 1.02f, mob_head_smoothstep(0.04f, 0.55f, age));
	float leg_allom   = 1.0f + 0.16f * baby - 0.04f * elder;
	float horn_growth = mob_clampf((age - 0.18f) / 0.52f, 0.0f, 1.0f) * (1.0f + 0.15f * elder);
	float swayback    = elder * 0.055f * growth;
	float hunch       = elder * 0.06f;

	int is_horse  = (dna->species == CREATURE_SPECIES_HORSE);
	int is_bovine = (dna->species == CREATURE_SPECIES_COW);

	float leg_h     = (0.36f + dna->limb_length * 0.36f) * growth * leg_allom;
	float torso_len = (0.58f + dna->torso_length * 0.50f) * growth * (1.0f - 0.10f * baby);
	float chest_r   = (0.18f + dna->chest_depth * 0.14f + coat * 0.065f) * growth * (0.85f + 0.25f * wt) * (1.0f - 0.10f * baby);
	float belly_r   = (0.19f + dna->arch.quad.belly_roundness * 0.16f + coat * 0.075f) * growth * (0.80f + 0.35f * wt) * (1.0f + 0.08f * elder);
	float hip_r     = (0.17f + dna->hip_width * 0.13f + coat * 0.055f) * growth;
	if (is_horse) {
		torso_len *= 1.06f;
		belly_r   *= 0.90f;
	} else if (is_bovine) {
		torso_len *= 1.08f;
		chest_r   *= 1.05f;
		belly_r   *= 1.02f;
	}

	float z_hip   = leg_h + hip_r * 0.54f;
	float z_chest = leg_h + chest_r * 0.59f - hunch * 0.10f * growth;
	float z_mid   = (z_hip + z_chest) * 0.5f - swayback;
	if (is_horse) {
		z_chest += 0.025f * growth;
		z_mid   -= 0.020f * growth; /* subtle equine saddle back dip */
	} else if (is_bovine) {
		z_hip   += 0.030f * growth; /* tall angular bovine hip/rump */
		z_chest += 0.020f * growth;
	}

	out->count = MOB_UNGULATE_BONE_COUNT;
	mob_bone_t *b = out->bones;

	/* Spine chain: Pelvis -> SpineMid -> Chest */
	b[MOB_BONE_PELVIS]    = (mob_bone_t){ -1, 0.0f, -torso_len * 0.46f, z_hip,
	                                      0.0f, -torso_len * 0.12f, z_mid, hip_r, belly_r };
	b[MOB_BONE_SPINE_MID] = (mob_bone_t){ MOB_BONE_PELVIS, 0.0f, -torso_len * 0.12f, z_mid,
	                                      0.0f,  torso_len * 0.18f, z_chest, belly_r, chest_r };
	b[MOB_BONE_CHEST]     = (mob_bone_t){ MOB_BONE_SPINE_MID, 0.0f, torso_len * 0.18f, z_chest,
	                                      0.0f,  torso_len * 0.46f, z_chest + 0.03f * growth, chest_r, chest_r * 0.84f };

	/* Neck & Head (species-authentic carriage: high arched horse, thick forward cow, classic sheep) */
	float neck_l = (0.14f + dna->neck_length * 0.30f) * growth;
	if (is_horse)  neck_l *= 1.18f;
	if (is_bovine) neck_l *= 1.42f;
	float neck_rise = is_horse ? (0.64f + dna->arch.quad.neck_arch * 0.28f)
	                : (is_bovine ? 0.30f : (0.52f + dna->arch.quad.neck_arch * 0.35f));
	float neck_fwd  = is_bovine ? 0.90f : (is_horse ? 0.54f : 0.56f);
	float neck_z = z_chest + 0.03f * growth + neck_l * neck_rise - hunch * 0.18f * growth;
	float neck_y = torso_len * 0.45f + neck_l * neck_fwd;
	float neck_r = chest_r * (is_bovine ? 0.56f : (is_horse ? 0.58f : 0.54f));
	b[MOB_BONE_NECK] = (mob_bone_t){ MOB_BONE_CHEST, 0.0f, torso_len * 0.44f, z_chest + 0.02f * growth,
	                                 0.0f, neck_y, neck_z, neck_r, neck_r * (is_bovine ? 0.78f : 0.72f) };

	float head_r = (0.105f + dna->head_scale * 0.07f) * growth * head_ratio;
	if (is_horse)  head_r *= 1.14f;
	if (is_bovine) head_r *= 1.24f;
	float head_l = head_r * (is_horse ? 1.48f : (is_bovine ? 1.22f : (1.26f + 0.12f * mat_t)));
	float head_drop = is_horse ? (head_l * 0.52f) : (is_bovine ? (head_l * 0.38f) : (0.025f * growth));
	float head_fwd  = is_horse ? (head_l * 0.84f) : (is_bovine ? (head_l * 0.90f) : head_l);
	b[MOB_BONE_HEAD] = (mob_bone_t){ MOB_BONE_NECK, 0.0f, neck_y - head_r * 0.14f, neck_z,
	                                 0.0f, neck_y + head_fwd, neck_z - head_drop, head_r, head_r * (is_bovine ? 0.84f : 0.72f) };

	float snout_l = (0.06f + dna->arch.quad.snout_length * 0.125f) * growth * head_ratio * snout_ratio;
	if (is_horse)  snout_l *= 1.16f;
	if (is_bovine) snout_l *= 1.04f;
	float snout_drop = is_horse ? (snout_l * 0.62f) : (is_bovine ? (snout_l * 0.44f) : (0.030f * growth));
	float snout_fwd  = is_horse ? (snout_l * 0.78f) : (is_bovine ? (snout_l * 0.88f) : snout_l);
	float snt_hy = neck_y + head_fwd * 0.84f;
	float snt_hz = neck_z - head_drop * 0.84f;
	b[MOB_BONE_SNOUT] = (mob_bone_t){ MOB_BONE_HEAD, 0.0f, snt_hy, snt_hz,
	                                  0.0f, snt_hy + snout_fwd, snt_hz - snout_drop,
	                                  head_r * (is_bovine ? 0.72f : 0.58f),
	                                  head_r * (is_bovine ? 0.56f : (is_horse ? 0.42f : 0.37f)) };

	/* Ears: upright pricked alert ears on horse, broad cupped lateral ears on cattle/ruminants */
	float ear_l  = (0.075f + dna->arch.quad.ear_size * 0.115f) * growth * head_ratio;
	if (is_bovine) ear_l *= 1.24f;
	if (is_horse)  ear_l *= 1.08f;
	float pricked = 1.0f - mob_clampf(dna->arch.quad.ear_droop * 2.2f, 0.0f, 1.0f);
	float ear_bx = head_r * mob_lerpf(0.66f, 0.40f, pricked);
	float ear_bz = neck_z + head_r * mob_lerpf(0.36f, 0.58f, pricked);
	float ear_dx = ear_l * mob_lerpf(0.84f, 0.20f, pricked);
	float ear_dy = ear_l * mob_lerpf(0.14f, 0.26f, pricked);
	float ear_dz = ear_l * mob_lerpf(is_bovine ? 0.14f : -dna->arch.quad.ear_droop * 0.58f, 0.92f, pricked);
	b[MOB_BONE_EAR_L] = (mob_bone_t){ MOB_BONE_HEAD,
	                                  -ear_bx, neck_y + head_fwd * 0.14f, ear_bz,
	                                  -ear_bx - ear_dx, neck_y + head_fwd * 0.14f + ear_dy,
	                                   ear_bz + ear_dz, head_r * (is_bovine ? 0.30f : 0.26f), head_r * 0.11f };
	b[MOB_BONE_EAR_R] = (mob_bone_t){ MOB_BONE_HEAD,
	                                   ear_bx, neck_y + head_fwd * 0.14f, ear_bz,
	                                   ear_bx + ear_dx, neck_y + head_fwd * 0.14f + ear_dy,
	                                   ear_bz + ear_dz, head_r * (is_bovine ? 0.30f : 0.26f), head_r * 0.11f };

	/* Horns (grow with age; broader outward-curving horns on cattle) */
	float horn_l = dna->arch.quad.horn_size * horn_growth * (is_bovine ? 0.36f : 0.26f) * growth;
	float horn_r = (is_bovine ? 0.036f : 0.025f) * horn_growth * growth;
	b[MOB_BONE_HORN_L] = (mob_bone_t){ MOB_BONE_HEAD,
	                                   -head_r * 0.48f, neck_y + head_fwd * 0.22f, neck_z + head_r * 0.68f,
	                                   -head_r * 0.48f - horn_l * (is_bovine ? 0.85f : 0.50f),
	                                    neck_y + head_fwd * 0.22f + (is_bovine ? horn_l * 0.26f : -horn_l * dna->arch.quad.horn_curl * 0.60f),
	                                    neck_z + head_r * 0.68f + horn_l * (is_bovine ? 0.62f : 0.70f), horn_r, horn_r * 0.30f };
	b[MOB_BONE_HORN_R] = (mob_bone_t){ MOB_BONE_HEAD,
	                                    head_r * 0.48f, neck_y + head_fwd * 0.22f, neck_z + head_r * 0.68f,
	                                    head_r * 0.48f + horn_l * (is_bovine ? 0.85f : 0.50f),
	                                    neck_y + head_fwd * 0.22f + (is_bovine ? horn_l * 0.26f : -horn_l * dna->arch.quad.horn_curl * 0.60f),
	                                    neck_z + head_r * 0.68f + horn_l * (is_bovine ? 0.62f : 0.70f), horn_r, horn_r * 0.30f };

	/* Tail (long cascading horse tail, long hanging cow switch, short lamb/sheep tail) */
	float tail_l = is_horse  ? ((0.38f + dna->arch.quad.tail_length * 0.32f) * growth)
	             : is_bovine ? ((0.34f + dna->arch.quad.tail_length * 0.32f) * growth)
	             : ((0.085f + dna->arch.quad.tail_length * 0.28f) * growth);
	float tail_back = is_horse ? 0.28f : (is_bovine ? 0.20f : 0.50f);
	float tail_drop = is_horse ? 0.94f : (is_bovine ? 0.96f : 0.78f);
	b[MOB_BONE_TAIL] = (mob_bone_t){ MOB_BONE_PELVIS, 0.0f, -torso_len * 0.46f, z_hip + hip_r * 0.24f,
	                                 0.0f, -torso_len * 0.46f - tail_l * tail_back,
	                                 z_hip + hip_r * 0.24f - tail_l * tail_drop,
	                                 hip_r * (is_bovine ? 0.17f : 0.28f), hip_r * (is_bovine ? 0.12f : 0.18f) };

	/* 4 Legs with genuine S-curved joint offsets in Y (sloped scapula -> carpus -> pastern; femur -> hock -> pastern) */
	float sx     = (0.075f + dna->shoulder_width * 0.11f) * growth * (is_horse ? 0.80f : 1.0f);
	float hx     = (0.075f + dna->hip_width * 0.11f) * growth * (is_horse ? 0.86f : 1.0f);
	float leg_r  = (0.032f + dna->joint_thickness * 0.030f) * growth;
	float hoof_r = leg_r * (is_horse ? 0.84f : 0.80f);
	float knee_z = leg_h * (is_horse ? 0.48f : 0.52f);
	float hoof_z = hoof_r * 0.60f;
	float fl_hy  = torso_len * (is_horse ? 0.35f : 0.34f);
	float fl_ky  = torso_len * (is_horse ? 0.31f : 0.35f);
	float fl_ty  = torso_len * (is_horse ? 0.32f : 0.34f);
	float bl_hy  = -torso_len * (is_horse ? 0.32f : 0.34f);
	float bl_ky  = -torso_len * (is_horse ? 0.45f : (is_bovine ? 0.44f : 0.42f));
	float bl_ty  = -torso_len * (is_horse ? 0.37f : 0.35f);

	b[MOB_BONE_LEG_FL_UP] = (mob_bone_t){ MOB_BONE_CHEST, -sx, fl_hy, z_chest - chest_r * (is_horse ? 0.14f : 0.22f),
	                                      -sx, fl_ky, knee_z, leg_r * (is_horse ? 1.68f : (is_bovine ? 1.50f : 1.38f)), leg_r * (is_bovine ? 1.02f : 0.96f) };
	b[MOB_BONE_LEG_FL_LO] = (mob_bone_t){ MOB_BONE_LEG_FL_UP, -sx, fl_ky, knee_z,
	                                      -sx, fl_ty, hoof_z, leg_r * (is_bovine ? 1.02f : 0.96f), hoof_r };
	b[MOB_BONE_LEG_FR_UP] = (mob_bone_t){ MOB_BONE_CHEST,  sx, fl_hy, z_chest - chest_r * (is_horse ? 0.14f : 0.22f),
	                                       sx, fl_ky, knee_z, leg_r * (is_horse ? 1.68f : (is_bovine ? 1.50f : 1.38f)), leg_r * (is_bovine ? 1.02f : 0.96f) };
	b[MOB_BONE_LEG_FR_LO] = (mob_bone_t){ MOB_BONE_LEG_FR_UP,  sx, fl_ky, knee_z,
	                                       sx, fl_ty, hoof_z, leg_r * (is_bovine ? 1.02f : 0.96f), hoof_r };

	b[MOB_BONE_LEG_BL_UP] = (mob_bone_t){ MOB_BONE_PELVIS, -hx, bl_hy, z_hip - hip_r * 0.20f,
	                                      -hx, bl_ky, knee_z, leg_r * (is_horse ? 1.72f : (is_bovine ? 1.56f : 1.48f)), leg_r * (is_bovine ? 1.02f : 0.96f) };
	b[MOB_BONE_LEG_BL_LO] = (mob_bone_t){ MOB_BONE_LEG_BL_UP, -hx, bl_ky, knee_z,
	                                      -hx, bl_ty, hoof_z, leg_r * (is_bovine ? 1.02f : 0.96f), hoof_r };
	b[MOB_BONE_LEG_BR_UP] = (mob_bone_t){ MOB_BONE_PELVIS,  hx, bl_hy, z_hip - hip_r * 0.20f,
	                                       hx, bl_ky, knee_z, leg_r * (is_horse ? 1.72f : (is_bovine ? 1.56f : 1.48f)), leg_r * (is_bovine ? 1.02f : 0.96f) };
	b[MOB_BONE_LEG_BR_LO] = (mob_bone_t){ MOB_BONE_LEG_BR_UP,  hx, bl_ky, knee_z,
	                                       hx, bl_ty, hoof_z, leg_r * (is_bovine ? 1.02f : 0.96f), hoof_r };

	/* Secondary spring bones for mane & tail tip */
	b[MOB_UNGULATE_MANE] = (mob_bone_t){ MOB_BONE_NECK,
	                                     0.0f, mob_lerpf(b[MOB_BONE_NECK].hy, b[MOB_BONE_NECK].ty, 0.5f),
	                                     mob_lerpf(b[MOB_BONE_NECK].hz, b[MOB_BONE_NECK].tz, 0.5f) + neck_r * 0.85f,
	                                     0.0f, mob_lerpf(b[MOB_BONE_NECK].hy, b[MOB_BONE_NECK].ty, 0.4f),
	                                     mob_lerpf(b[MOB_BONE_NECK].hz, b[MOB_BONE_NECK].tz, 0.4f),
	                                     neck_r * 0.4f, neck_r * 0.2f };
	b[MOB_UNGULATE_TAIL_TIP] = (mob_bone_t){ MOB_BONE_TAIL,
	                                         0.0f, mob_lerpf(b[MOB_BONE_TAIL].hy, b[MOB_BONE_TAIL].ty, 0.55f),
	                                         mob_lerpf(b[MOB_BONE_TAIL].hz, b[MOB_BONE_TAIL].tz, 0.55f),
	                                         0.0f, b[MOB_BONE_TAIL].ty, b[MOB_BONE_TAIL].tz - tail_l * 0.35f,
	                                         hip_r * 0.18f, hip_r * 0.08f };
}

typedef struct {
	uint8_t bone_idx;
	uint8_t bone_idx2;  /* parent bone for smooth joint blend (== bone_idx if rigid) */
	uint8_t mat_id;     /* mob_mat_t */
	uint8_t pal_slot;   /* mob_pal_slot_t (0 = baked RGB, 1..4 = live per-instance palette) */
	uint32_t sides;
	float cap_scale;
	float scale_u;      /* elliptical scale along basis U (default 1.0) */
	float scale_v;      /* elliptical scale along basis V (default 1.0) */
	float puff_amp;     /* deterministic multi-lobe fleece sculpting amplitude [0..0.22] */
	float puff_phase;   /* deterministic phase offset per bone */
	float joint_blend;  /* weight of bone_idx2 on head rings [0..0.45] */
	float r, g, b, a;
	float inner_r, inner_g, inner_b; /* optional inner-face tint when inner_mix > 0 */
	float inner_mix;
	float ao_lo, ao_hi;
} mob_capsule_desc_t;

/* Emit a closed, watertight, outward-CCW sculpted domed capsule along one bone.
 * Topology: south pole + 4 rings (head-cap, head, tail, tail-cap) + north pole.
 * Every edge is shared by exactly 2 triangles (zero open boundaries).
 * Recomputes smooth area-weighted outward vertex normals across emitted triangles
 * so elliptical cross-sections and wool fleece lobes shade cleanly without seams.
 */
static inline void
mob_emit_bone_capsule_ex(mob_mesh3d_t *m, const mob_bone_t *b, const mob_capsule_desc_t *d)
{
	uint32_t sides = (d->sides < 3u) ? 3u : d->sides;
	if (b->r0 <= 0.0005f && b->r1 <= 0.0005f) return;
	uint32_t need_v = 2u + 4u * sides;
	uint32_t need_i = sides * 24u;
	if (m->vtx_count + need_v > m->max_vtx) return;
	if (m->idx_count + need_i > m->max_idx) return;

	float dx = b->tx - b->hx;
	float dy = b->ty - b->hy;
	float dz = b->tz - b->hz;
	float len = sqrtf(dx * dx + dy * dy + dz * dz);
	if (len < 1e-5f) return;
	dx /= len; dy /= len; dz /= len;

	/* Right-handed orthonormal basis (u, v, d) with u x v = d.
	 * Keep u aligned with lateral +-X for both horizontal (+-Y) and vertical (+-Z) bones. */
	float ux = (fabsf(dz) < 0.9f) ? -dy :  dz;
	float uy = (fabsf(dz) < 0.9f) ?  dx :  0.0f;
	float uz = (fabsf(dz) < 0.9f) ?  0.0f : -dx;
	float ulen = sqrtf(ux * ux + uy * uy + uz * uz);
	if (ulen < 1e-5f) return;
	ux /= ulen; uy /= ulen; uz /= ulen;

	float vx = dy * uz - dz * uy;
	float vy = dz * ux - dx * uz;
	float vz = dx * uy - dy * ux;

	float r0 = (b->r0 > 0.0005f) ? b->r0 : 0.0005f;
	float r1 = (b->r1 > 0.0005f) ? b->r1 : 0.0005f;
	float c0 = r0 * d->cap_scale;
	float c1 = r1 * d->cap_scale;
	float su = (d->scale_u > 0.05f) ? d->scale_u : 1.0f;
	float sv = (d->scale_v > 0.05f) ? d->scale_v : 1.0f;
	float jb = mob_clampf(d->joint_blend, 0.0f, 0.45f);
	uint8_t b1 = d->bone_idx;
	uint8_t b2 = (jb > 0.001f) ? d->bone_idx2 : d->bone_idx;
	uint8_t pole_pal = (d->pal_slot == MOB_PAL_VENTRAL_BASE) ? MOB_PAL_PRIMARY : d->pal_slot;

	const float two_pi = 6.28318530718f;
	uint32_t v_start = m->vtx_count;
	uint32_t i_start = m->idx_count;
	uint32_t pole_s = m->vtx_count;

	uint8_t def_tile = mob_mat_default_tile(d->mat_id);
	/* South pole (head cap tip) */
	float ao_s = mob_clampf(mob_lerpf(d->ao_lo, d->ao_hi, 0.5f + 0.5f * (-dz)), 0.42f, 1.0f);
	m->vtx[m->vtx_count++] = (mob_vtx3d_t){
		b->hx - dx * c0, b->hy - dy * c0, b->hz - dz * c0,
		0.0f, 0.0f, 0.0f, d->r, d->g, d->b, d->a, ao_s,
		b1, b2, d->mat_id, pole_pal, 1.0f - jb,
		0.5f, 0.0f, def_tile, 0u, 128u, 0u, 1.0f
	};

	/* 4 rings along +d: [0]=head-cap, [1]=head, [2]=tail, [3]=tail-cap */
	const float ring_cx[4] = {
		b->hx - dx * (c0 * 0.54f), b->hx, b->tx, b->tx + dx * (c1 * 0.54f)
	};
	const float ring_cy[4] = {
		b->hy - dy * (c0 * 0.54f), b->hy, b->ty, b->ty + dy * (c1 * 0.54f)
	};
	const float ring_cz[4] = {
		b->hz - dz * (c0 * 0.54f), b->hz, b->tz, b->tz + dz * (c1 * 0.54f)
	};
	const float ring_rad[4]  = { r0 * 0.80f, r0, r1, r1 * 0.80f };
	const float ring_t[4]    = { 0.0f, 0.30f, 0.72f, 1.0f };
	const float ring_jw[4]   = { jb, jb * 0.55f, 0.0f, 0.0f };

	uint32_t ring_base[4];
	for (uint32_t r = 0; r < 4u; r++) {
		ring_base[r] = m->vtx_count;
		float puff_ring = (r == 1u || r == 2u) ? 1.0f : 0.62f;
		for (uint32_t i = 0; i < sides; i++) {
			float ang = two_pi * (float)i / (float)sides;
			float ca_ = cosf(ang);
			float sa_ = sinf(ang);

			/* Deterministic multi-lobe woolly fleece sculpting (object-space, zero swimming) */
			float puff = 0.0f;
			if (d->puff_amp > 0.001f) {
				float p1 = cosf(3.0f * ang + ring_t[r] * 4.4f + d->puff_phase);
				float p2 = sinf(5.0f * ang - ring_t[r] * 5.8f + d->puff_phase * 1.7f);
				puff = (0.62f * p1 + 0.38f * p2) * d->puff_amp * puff_ring;
			}
			float r_eff = ring_rad[r] * (1.0f + puff);
			float rx = ux * (ca_ * su) + vx * (sa_ * sv);
			float ry = uy * (ca_ * su) + vy * (sa_ * sv);
			float rz = uz * (ca_ * su) + vz * (sa_ * sv);

			float cr = d->r, cg = d->g, cb = d->b;
			uint8_t v_pal = pole_pal;
			if (d->puff_amp > 0.001f) {
				/* Baked object-space wool tuft brightness & crevice shadow */
				float shade = 1.0f + puff * 0.32f;
				cr = mob_clampf(cr * shade, 0.0f, 1.0f);
				cg = mob_clampf(cg * shade, 0.0f, 1.0f);
				cb = mob_clampf(cb * shade, 0.0f, 1.0f);
			}
			if (d->inner_mix > 0.001f && sa_ < 0.0f) {
				float im = mob_clampf((-sa_) * d->inner_mix, 0.0f, 1.0f);
				if (d->pal_slot == MOB_PAL_VENTRAL_BASE) {
					v_pal = (uint8_t)(MOB_PAL_VENTRAL_BASE + (uint32_t)(im * 239.0f + 0.5f));
				} else {
					cr = mob_lerpf(cr, d->inner_r, im);
					cg = mob_lerpf(cg, d->inner_g, im);
					cb = mob_lerpf(cb, d->inner_b, im);
				}
			}

			float ao_n = mob_clampf(0.5f + 0.5f * rz, 0.0f, 1.0f);
			float ao = mob_clampf(mob_lerpf(d->ao_lo, d->ao_hi, ao_n) + puff * 0.25f, 0.42f, 1.0f);
			float w2 = ring_jw[r];
			float u_c = (float)i / (float)sides;
			float v_c = 0.08f + 0.84f * ring_t[r];
			m->vtx[m->vtx_count++] = (mob_vtx3d_t){
				ring_cx[r] + rx * r_eff,
				ring_cy[r] + ry * r_eff,
				ring_cz[r] + rz * r_eff,
				0.0f, 0.0f, 0.0f, cr, cg, cb, d->a, ao,
				b1, (w2 > 0.001f) ? b2 : b1, d->mat_id, v_pal, 1.0f - w2,
				u_c, v_c, def_tile, 0u, 128u, 0u, 1.0f
			};
		}
	}

	/* North pole (tail cap tip) */
	uint32_t pole_n = m->vtx_count;
	float ao_n = mob_clampf(mob_lerpf(d->ao_lo, d->ao_hi, 0.5f + 0.5f * dz), 0.42f, 1.0f);
	m->vtx[m->vtx_count++] = (mob_vtx3d_t){
		b->tx + dx * c1, b->ty + dy * c1, b->tz + dz * c1,
		0.0f, 0.0f, 0.0f, d->r, d->g, d->b, d->a, ao_n,
		b1, b1, d->mat_id, pole_pal, 1.0f,
		0.5f, 1.0f, def_tile, 0u, 128u, 0u, 1.0f
	};

	/* South cap fan (CCW outward: pole_s -> next -> cur) */
	for (uint32_t i = 0; i < sides; i++) {
		uint32_t i0 = ring_base[0] + i;
		uint32_t i1 = ring_base[0] + ((i + 1u) % sides);
		m->idx[m->idx_count++] = (uint16_t)pole_s;
		m->idx[m->idx_count++] = (uint16_t)i1;
		m->idx[m->idx_count++] = (uint16_t)i0;
	}

	/* 3 quad strips between consecutive rings (CCW outward) */
	for (uint32_t r = 0; r < 3u; r++) {
		for (uint32_t i = 0; i < sides; i++) {
			uint32_t a0 = ring_base[r] + i;
			uint32_t a1 = ring_base[r] + ((i + 1u) % sides);
			uint32_t b0 = ring_base[r + 1u] + i;
			uint32_t b1 = ring_base[r + 1u] + ((i + 1u) % sides);
			m->idx[m->idx_count++] = (uint16_t)a0;
			m->idx[m->idx_count++] = (uint16_t)a1;
			m->idx[m->idx_count++] = (uint16_t)b0;
			m->idx[m->idx_count++] = (uint16_t)a1;
			m->idx[m->idx_count++] = (uint16_t)b1;
			m->idx[m->idx_count++] = (uint16_t)b0;
		}
	}

	/* North cap fan (CCW outward: pole_n -> cur -> next) */
	for (uint32_t i = 0; i < sides; i++) {
		uint32_t i0 = ring_base[3] + i;
		uint32_t i1 = ring_base[3] + ((i + 1u) % sides);
		m->idx[m->idx_count++] = (uint16_t)pole_n;
		m->idx[m->idx_count++] = (uint16_t)i0;
		m->idx[m->idx_count++] = (uint16_t)i1;
	}

	/* Accumulate area-weighted smooth outward normals from emitted CCW triangles */
	for (uint32_t t = i_start; t < m->idx_count; t += 3u) {
		mob_vtx3d_t *va = &m->vtx[m->idx[t + 0u]];
		mob_vtx3d_t *vb = &m->vtx[m->idx[t + 1u]];
		mob_vtx3d_t *vc = &m->vtx[m->idx[t + 2u]];
		float e1x = vb->x - va->x, e1y = vb->y - va->y, e1z = vb->z - va->z;
		float e2x = vc->x - va->x, e2y = vc->y - va->y, e2z = vc->z - va->z;
		float fnx = e1y * e2z - e1z * e2y;
		float fny = e1z * e2x - e1x * e2z;
		float fnz = e1x * e2y - e1y * e2x;
		va->nx += fnx; va->ny += fny; va->nz += fnz;
		vb->nx += fnx; vb->ny += fny; vb->nz += fnz;
		vc->nx += fnx; vc->ny += fny; vc->nz += fnz;
	}
	for (uint32_t v = v_start; v < m->vtx_count; v++) {
		mob_vtx3d_t *vt = &m->vtx[v];
		float nlen = sqrtf(vt->nx * vt->nx + vt->ny * vt->ny + vt->nz * vt->nz);
		if (nlen > 1e-6f) {
			vt->nx /= nlen; vt->ny /= nlen; vt->nz /= nlen;
		} else {
			vt->nx = 0.0f; vt->ny = 0.0f; vt->nz = 1.0f;
		}
	}
}

/* Backwards-compatible simple capsule helper */
static inline void
mob_emit_bone_capsule(mob_mesh3d_t *m, const mob_bone_t *b, uint8_t bone_idx,
                      uint32_t sides, float cap_scale,
                      float cr, float cg, float cb, float ca,
                      float ao_lo, float ao_hi)
{
	mob_capsule_desc_t d = {
		.bone_idx = bone_idx, .bone_idx2 = bone_idx, .mat_id = MOB_MAT_WOOL,
		.sides = sides, .cap_scale = cap_scale, .scale_u = 1.0f, .scale_v = 1.0f,
		.puff_amp = 0.0f, .puff_phase = 0.0f, .joint_blend = 0.0f,
		.r = cr, .g = cg, .b = cb, .a = ca,
		.inner_r = 0.0f, .inner_g = 0.0f, .inner_b = 0.0f, .inner_mix = 0.0f,
		.ao_lo = ao_lo, .ao_hi = ao_hi
	};
	mob_emit_bone_capsule_ex(m, b, &d);
}

/* Emit a small closed sphere (as a short domed capsule) for eyes, catchlights, or nose pad */
static inline void
mob_emit_sphere(mob_mesh3d_t *m, float cx, float cy, float cz, float rad,
                uint8_t bone_idx, uint8_t mat_id, uint32_t sides,
                float r, float g, float b, float a, float ao_lo, float ao_hi)
{
	if (rad <= 0.0008f) return;
	float half = rad * 0.25f;
	mob_bone_t sb = {
		.parent = (int8_t)bone_idx,
		.hx = cx, .hy = cy - half, .hz = cz,
		.tx = cx, .ty = cy + half, .tz = cz,
		.r0 = rad, .r1 = rad
	};
	mob_capsule_desc_t d = {
		.bone_idx = bone_idx, .bone_idx2 = bone_idx, .mat_id = mat_id,
		.sides = sides, .cap_scale = 0.78f, .scale_u = 1.0f, .scale_v = 1.0f,
		.puff_amp = 0.0f, .puff_phase = 0.0f, .joint_blend = 0.0f,
		.r = r, .g = g, .b = b, .a = a,
		.inner_r = 0.0f, .inner_g = 0.0f, .inner_b = 0.0f, .inner_mix = 0.0f,
		.ao_lo = ao_lo, .ao_hi = ao_hi
	};
	mob_emit_bone_capsule_ex(m, &sb, &d);
}

/* Emit a smooth, watertight closed curved tube along a 3D centerline (for sculpted
 * hair locks, beard locks, curved horns, horse mane/tail strands, and wing pinions). */
static inline void
mob_emit_curved_strand(mob_mesh3d_t *m, float (*pts)[3], const float *rads,
                       uint32_t segs, uint32_t ring, float su, float sv,
                       uint8_t b0, uint8_t b1, float bw_end,
                       uint8_t mat_id, uint8_t pal_slot,
                       float cr, float cg, float cb, float ao_lo, float ao_hi)
{
	if (!m || !pts || !rads || segs < 2u || ring < 4u) return;
	uint32_t need_v = 2u + segs * ring;
	uint32_t need_i = (ring * 2u + (segs - 1u) * ring * 2u) * 3u;
	if (m->vtx_count + need_v > m->max_vtx || m->idx_count + need_i > m->max_idx)
		return;

	uint32_t v_base = m->vtx_count;
	uint32_t i_start = m->idx_count;
	uint32_t sp = v_base;
	uint32_t np = v_base + 1u;

	/* Start/end cap directions */
	float t0x = pts[1][0] - pts[0][0], t0y = pts[1][1] - pts[0][1], t0z = pts[1][2] - pts[0][2];
	float t0l = sqrtf(t0x * t0x + t0y * t0y + t0z * t0z);
	if (t0l > 1e-6f) { t0x /= t0l; t0y /= t0l; t0z /= t0l; } else { t0x = 0.0f; t0y = 0.0f; t0z = -1.0f; }

	float t1x = pts[segs - 1u][0] - pts[segs - 2u][0];
	float t1y = pts[segs - 1u][1] - pts[segs - 2u][1];
	float t1z = pts[segs - 1u][2] - pts[segs - 2u][2];
	float t1l = sqrtf(t1x * t1x + t1y * t1y + t1z * t1z);
	if (t1l > 1e-6f) { t1x /= t1l; t1y /= t1l; t1z /= t1l; } else { t1x = t0x; t1y = t0y; t1z = t0z; }

	uint8_t s_tile = mob_mat_default_tile(mat_id);
	uint8_t s_flags = (mat_id == MOB_MAT_HAIR) ? MOB_SURF_ANISO_V : 0u;
	float cap0 = rads[0] * 0.55f;
	float cap1 = rads[segs - 1u] * 0.65f;
	m->vtx[sp] = (mob_vtx3d_t){
		pts[0][0] - t0x * cap0, pts[0][1] - t0y * cap0, pts[0][2] - t0z * cap0,
		-t0x, -t0y, -t0z,
		cr, cg, cb, 1.0f, ao_lo,
		b0, b1, mat_id, pal_slot, 1.0f,
		0.5f, 0.0f, s_tile, s_flags, 128u, 0u, 1.0f
	};
	m->vtx[np] = (mob_vtx3d_t){
		pts[segs - 1u][0] + t1x * cap1, pts[segs - 1u][1] + t1y * cap1, pts[segs - 1u][2] + t1z * cap1,
		t1x, t1y, t1z,
		cr, cg, cb, 1.0f, ao_hi,
		b0, b1, mat_id, pal_slot, mob_clampf(bw_end, 0.05f, 1.0f),
		0.5f, 1.0f, s_tile, s_flags, 128u, 0u, 1.0f
	};

	/* Parallel-transport frame along the curve to prevent twisting */
	float ux, uy, uz;
	if (fabsf(t0z) < 0.85f) {
		ux = -t0y; uy = t0x; uz = 0.0f;
	} else {
		ux = 1.0f; uy = 0.0f; uz = -t0x / (fabsf(t0z) > 1e-5f ? t0z : 1.0f);
	}
	float ul = sqrtf(ux * ux + uy * uy + uz * uz);
	if (ul > 1e-6f) { ux /= ul; uy /= ul; uz /= ul; } else { ux = 1.0f; uy = 0.0f; uz = 0.0f; }

	for (uint32_t s = 0; s < segs; s++) {
		uint32_t s0 = (s > 0u) ? (s - 1u) : 0u;
		uint32_t s1 = (s + 1u < segs) ? (s + 1u) : (segs - 1u);
		float tx = pts[s1][0] - pts[s0][0];
		float ty = pts[s1][1] - pts[s0][1];
		float tz = pts[s1][2] - pts[s0][2];
		float tl = sqrtf(tx * tx + ty * ty + tz * tz);
		if (tl > 1e-6f) { tx /= tl; ty /= tl; tz /= tl; }
		else { tx = t0x; ty = t0y; tz = t0z; }

		/* Re-orthogonalize u against current tangent T */
		float dot_ut = ux * tx + uy * ty + uz * tz;
		ux -= tx * dot_ut;
		uy -= ty * dot_ut;
		uz -= tz * dot_ut;
		ul = sqrtf(ux * ux + uy * uy + uz * uz);
		if (ul > 1e-6f) { ux /= ul; uy /= ul; uz /= ul; }
		else { ux = 1.0f; uy = 0.0f; uz = 0.0f; }

		/* v = T x u (right-handed u x v = T) */
		float vx = ty * uz - tz * uy;
		float vy = tz * ux - tx * uz;
		float vz = tx * uy - ty * ux;

		float frac = (float)s / (float)(segs - 1u);
		float bw = mob_clampf(mob_lerpf(1.0f, bw_end, frac), 0.05f, 1.0f);
		float ao_s = mob_lerpf(ao_lo, ao_hi, frac);
		float ru = rads[s] * su;
		float rv = rads[s] * sv;

		for (uint32_t k = 0; k < ring; k++) {
			float ang = (float)k * (6.28318530718f / (float)ring);
			float ca = cosf(ang), sa = sinf(ang);
			float px = pts[s][0] + ux * (ca * ru) + vx * (sa * rv);
			float py = pts[s][1] + uy * (ca * ru) + vy * (sa * rv);
			float pz = pts[s][2] + uz * (ca * ru) + vz * (sa * rv);
			uint32_t vi = v_base + 2u + s * ring + k;
			m->vtx[vi] = (mob_vtx3d_t){
				px, py, pz,
				0.0f, 0.0f, 1.0f,
				cr, cg, cb, 1.0f, ao_s,
				b0, b1, mat_id, pal_slot, bw,
				(float)k / (float)ring, frac, s_tile, s_flags, 128u, 0u, 1.0f
			};
		}
	}
	m->vtx_count = v_base + need_v;

	for (uint32_t k = 0; k < ring; k++) {
		uint32_t k1 = (k + 1u) % ring;
		uint32_t r0a = v_base + 2u + k;
		uint32_t r0b = v_base + 2u + k1;
		m->idx[m->idx_count++] = (uint16_t)sp;
		m->idx[m->idx_count++] = (uint16_t)r0b;
		m->idx[m->idx_count++] = (uint16_t)r0a;

		uint32_t rna = v_base + 2u + (segs - 1u) * ring + k;
		uint32_t rnb = v_base + 2u + (segs - 1u) * ring + k1;
		m->idx[m->idx_count++] = (uint16_t)np;
		m->idx[m->idx_count++] = (uint16_t)rna;
		m->idx[m->idx_count++] = (uint16_t)rnb;
	}
	for (uint32_t s = 0; s + 1u < segs; s++) {
		for (uint32_t k = 0; k < ring; k++) {
			uint32_t k1 = (k + 1u) % ring;
			uint32_t a = v_base + 2u + s * ring + k;
			uint32_t b = v_base + 2u + s * ring + k1;
			uint32_t c = v_base + 2u + (s + 1u) * ring + k;
			uint32_t d = v_base + 2u + (s + 1u) * ring + k1;
			m->idx[m->idx_count++] = (uint16_t)a;
			m->idx[m->idx_count++] = (uint16_t)b;
			m->idx[m->idx_count++] = (uint16_t)c;
			m->idx[m->idx_count++] = (uint16_t)b;
			m->idx[m->idx_count++] = (uint16_t)d;
			m->idx[m->idx_count++] = (uint16_t)c;
		}
	}
	mob_head_recompute_normals(m, v_base, m->vtx_count, i_start, m->idx_count);
}

/* Phase 3: Emit a 3-column V-cambered double-sided alpha-cutout ribbon card
 * along a 3D centerline (hair locks, beards, horse mane/tail, wool tufts, feathers).
 * V-camber lifts the center column slightly along +N so cards retain 3D volume
 * from grazing angles; double-sided winding works cleanly under GL_CULL_FACE. */
static inline void
mob_emit_card_strip(mob_mesh3d_t *m, float (*pts)[3], const float *widths,
                    uint32_t segs, float camber,
                    float hint_nx, float hint_ny, float hint_nz,
                    uint8_t b0, uint8_t b1, float bw_end,
                    uint8_t mat_id, uint8_t pal_slot,
                    uint8_t uv_tile, uint8_t surf_flags,
                    float cr, float cg, float cb,
                    float ao_root, float ao_tip)
{
	if (!m || !pts || !widths || segs < 2u) return;
	uint32_t cols = 3u;
	uint32_t sheet_v = segs * cols;
	uint32_t need_v  = sheet_v * 2u; /* front + back sheet */
	uint32_t need_i  = (segs - 1u) * (cols - 1u) * 6u * 2u;
	if (m->vtx_count + need_v > m->max_vtx || m->idx_count + need_i > m->max_idx)
		return;

	float hl = sqrtf(hint_nx * hint_nx + hint_ny * hint_ny + hint_nz * hint_nz);
	if (hl > 1e-6f) { hint_nx /= hl; hint_ny /= hl; hint_nz /= hl; }
	else { hint_nx = 0.0f; hint_ny = 1.0f; hint_nz = 0.0f; }

	uint32_t v_front = m->vtx_count;
	uint32_t v_back  = v_front + sheet_v;

	for (uint32_t s = 0; s < segs; s++) {
		uint32_t s0 = (s > 0u) ? (s - 1u) : 0u;
		uint32_t s1 = (s + 1u < segs) ? (s + 1u) : (segs - 1u);
		float tx = pts[s1][0] - pts[s0][0];
		float ty = pts[s1][1] - pts[s0][1];
		float tz = pts[s1][2] - pts[s0][2];
		float tl = sqrtf(tx * tx + ty * ty + tz * tz);
		if (tl > 1e-6f) { tx /= tl; ty /= tl; tz /= tl; }
		else { tx = 0.0f; ty = 0.0f; tz = -1.0f; }

		/* Card outward normal N = orthogonalize(hint, T) */
		float dt = hint_nx * tx + hint_ny * ty + hint_nz * tz;
		float nx = hint_nx - tx * dt;
		float ny = hint_ny - ty * dt;
		float nz = hint_nz - tz * dt;
		float nl = sqrtf(nx * nx + ny * ny + nz * nz);
		if (nl < 1e-5f) {
			if (fabsf(tz) < 0.85f) { nx = -ty; ny = tx; nz = 0.0f; }
			else { nx = 1.0f; ny = 0.0f; nz = 0.0f; }
			nl = sqrtf(nx * nx + ny * ny + nz * nz);
		}
		nx /= nl; ny /= nl; nz /= nl;

		/* Card lateral width axis S = N x T (right-handed: S x T = -N, T x S = N) */
		float sx = ny * tz - nz * ty;
		float sy = nz * tx - nx * tz;
		float sz = nx * ty - ny * tx;
		float sl = sqrtf(sx * sx + sy * sy + sz * sz);
		if (sl > 1e-6f) { sx /= sl; sy /= sl; sz /= sl; }
		else { sx = 1.0f; sy = 0.0f; sz = 0.0f; }

		float frac = (float)s / (float)(segs - 1u);
		float bw   = mob_clampf(mob_lerpf(1.0f, bw_end, frac), 0.05f, 1.0f);
		float ao_s = mob_clampf(mob_lerpf(ao_root, ao_tip, frac), 0.42f, 1.0f);
		float hw   = widths[s] * 0.5f;
		float cm   = widths[s] * camber;

		static const float k_col_s[3] = { -1.0f, 0.0f, 1.0f };
		static const float k_col_u[3] = {  0.0f, 0.5f, 1.0f };
		static const float k_col_c[3] = {  0.0f, 1.0f, 0.0f };
		static const float k_col_t[3] = { -0.35f, 0.0f, 0.35f };

		for (uint32_t c = 0; c < 3u; c++) {
			float px = pts[s][0] + sx * (k_col_s[c] * hw) + nx * (k_col_c[c] * cm);
			float py = pts[s][1] + sy * (k_col_s[c] * hw) + ny * (k_col_c[c] * cm);
			float pz = pts[s][2] + sz * (k_col_s[c] * hw) + nz * (k_col_c[c] * cm);

			/* Slightly curved cylindrical normal across ribbon width for lush anisotropic sheen */
			float fnx = nx + sx * k_col_t[c];
			float fny = ny + sy * k_col_t[c];
			float fnz = nz + sz * k_col_t[c];
			float fnl = sqrtf(fnx * fnx + fny * fny + fnz * fnz);
			if (fnl > 1e-6f) { fnx /= fnl; fny /= fnl; fnz /= fnl; }

			float shade_c = (c == 1u) ? 1.0f : 0.92f;
			uint32_t fi = v_front + s * 3u + c;
			uint32_t bi = v_back  + s * 3u + c;
			m->vtx[fi] = (mob_vtx3d_t){
				px, py, pz,
				fnx, fny, fnz,
				cr * shade_c, cg * shade_c, cb * shade_c, 1.0f, ao_s,
				b0, b1, mat_id, pal_slot, bw,
				k_col_u[c], frac, uv_tile, surf_flags, 128u, 0u, 1.0f
			};
			m->vtx[bi] = (mob_vtx3d_t){
				px - nx * 0.0004f, py - ny * 0.0004f, pz - nz * 0.0004f,
				-fnx, -fny, -fnz,
				cr * shade_c * 0.90f, cg * shade_c * 0.90f, cb * shade_c * 0.90f, 1.0f,
				mob_clampf(ao_s * 0.90f, 0.42f, 1.0f),
				b0, b1, mat_id, pal_slot, bw,
				k_col_u[c], frac, uv_tile, surf_flags, 128u, 0u, 1.0f
			};
		}
	}
	m->vtx_count = v_front + need_v;

	/* Front sheet: dP/ds = +T, dP/dc = +S => T x S = +N (CCW outward: a -> c -> b) */
	for (uint32_t s = 0; s + 1u < segs; s++) {
		for (uint32_t c = 0; c < 2u; c++) {
			uint32_t fa = v_front + s * 3u + c;
			uint32_t fb = v_front + s * 3u + (c + 1u);
			uint32_t fc = v_front + (s + 1u) * 3u + c;
			uint32_t fd = v_front + (s + 1u) * 3u + (c + 1u);
			m->idx[m->idx_count++] = (uint16_t)fa;
			m->idx[m->idx_count++] = (uint16_t)fc;
			m->idx[m->idx_count++] = (uint16_t)fb;
			m->idx[m->idx_count++] = (uint16_t)fb;
			m->idx[m->idx_count++] = (uint16_t)fc;
			m->idx[m->idx_count++] = (uint16_t)fd;

			/* Back sheet: opposite winding facing -N */
			uint32_t ba = v_back + s * 3u + c;
			uint32_t bb = v_back + s * 3u + (c + 1u);
			uint32_t bc = v_back + (s + 1u) * 3u + c;
			uint32_t bd = v_back + (s + 1u) * 3u + (c + 1u);
			m->idx[m->idx_count++] = (uint16_t)ba;
			m->idx[m->idx_count++] = (uint16_t)bb;
			m->idx[m->idx_count++] = (uint16_t)bc;
			m->idx[m->idx_count++] = (uint16_t)bb;
			m->idx[m->idx_count++] = (uint16_t)bd;
			m->idx[m->idx_count++] = (uint16_t)bc;
		}
	}
}

/* Emit a watertight closed multi-strip folded draped cloak hanging from the shoulders.
 * Zero poles: top & bottom hems stitch directly between front & back cloth walls. */
static inline void
mob_emit_draped_cloak(mob_mesh3d_t *m, float z_top, float z_bot,
                      float y_top, float y_bot, float w_top, float w_bot,
                      float thick, float fold_amp,
                      uint8_t cloak_bone, uint8_t cloak_mid_bone,
                      uint8_t cloak_hem_bone, uint8_t chest_bone,
                      uint8_t pal_slot, float cr, float cg, float cb)
{
	if (!m || w_top <= 0.01f || z_top <= z_bot + 0.02f) return;
	const uint32_t W = 8u;         /* width samples across outer/inner cloth */
	const uint32_t nu = W * 2u;    /* closed perimeter loop */
	const uint32_t nv = 7u;        /* vertical rows from bottom hem (0) to shoulders (nv-1) */
	uint32_t need_v = nu * nv;
	uint32_t need_i = ((nv - 1u) * nu * 2u + (W - 1u) * 4u) * 3u;
	if (m->vtx_count + need_v > m->max_vtx || m->idx_count + need_i > m->max_idx)
		return;

	uint32_t v_base = m->vtx_count;
	uint32_t i_start = m->idx_count;
	float h_th = thick * 0.5f;

	for (uint32_t j = 0; j < nv; j++) {
		float v_up = (float)j / (float)(nv - 1u); /* 0 = bottom hem, 1 = shoulder top */
		float drop = 1.0f - v_up;
		float z = mob_lerpf(z_bot, z_top, v_up);
		float half_w = mob_lerpf(w_bot, w_top, v_up);
		float y_mid = mob_lerpf(y_bot, y_top, v_up);
		/* Cloak curves gently forward around shoulders at top, hangs freely at bottom */
		float wrap_y = 0.28f * w_top * (0.25f + 0.75f * v_up);
		/* Smooth 3-stage spring chain: CHEST->CLOAK (top), CLOAK->CLOAK_MID (mid), CLOAK_MID->CLOAK_HEM (hem) */
		uint8_t rb0, rb1;
		float bw;
		if (drop < 0.36f) {
			float f = drop / 0.36f;
			rb0 = cloak_bone; rb1 = chest_bone;
			bw  = mob_clampf(mob_lerpf(0.55f, 1.0f, f), 0.50f, 1.0f);
		} else if (drop < 0.70f) {
			float f = (drop - 0.36f) / 0.34f;
			rb0 = cloak_mid_bone; rb1 = cloak_bone;
			bw  = mob_clampf(mob_lerpf(0.25f, 0.95f, f), 0.20f, 1.0f);
		} else {
			float f = (drop - 0.70f) / 0.30f;
			rb0 = cloak_hem_bone; rb1 = cloak_mid_bone;
			bw  = mob_clampf(mob_lerpf(0.30f, 1.00f, f), 0.25f, 1.0f);
		}

		for (uint32_t k = 0; k < nu; k++) {
			float s, sign_y;
			if (k < W) {
				/* Outer back face (-Y): left (-1) -> right (+1) */
				s = -1.0f + 2.0f * ((float)k + 0.5f) / (float)W;
				sign_y = -1.0f;
			} else {
				/* Inner front face (+Y): right (+1) -> left (-1) */
				s =  1.0f - 2.0f * ((float)(k - W) + 0.5f) / (float)W;
				sign_y =  1.0f;
			}
			float fold = sinf(s * 7.8539816f) * fold_amp * (0.15f + 0.85f * drop);
			float px = s * half_w;
			float py = y_mid + wrap_y * (s * s) + fold + sign_y * h_th;
			/* Slight curved hem dip in center */
			float pz = z - (1.0f - s * s) * 0.025f * (z_top - z_bot) * drop;
			float ao = mob_clampf(0.84f + 0.12f * (fold / (fold_amp + 1e-4f)) - 0.14f * (sign_y > 0.0f ? 1.0f : 0.0f),
			                      0.52f, 0.98f);
			uint32_t vi = v_base + j * nu + k;
			/* Map v=0 at shoulders -> v=0.98 at bottom hem so embroidered trim hugs the hem */
			m->vtx[vi] = (mob_vtx3d_t){
				px, py, pz,
				0.0f, sign_y, 0.0f,
				cr, cg, cb, 1.0f, ao,
				rb0, rb1, MOB_MAT_CLOTH, pal_slot, bw,
				0.5f + 0.48f * s, 0.04f + 0.94f * drop, MOB_TILE_CLOTH, 0u, 128u, 0u, 1.0f
			};
		}
	}
	m->vtx_count = v_base + need_v;

	/* Side walls (outward CCW: dP/dk is CCW around +Z, dP/dj is +Z) */
	for (uint32_t j = 0; j + 1u < nv; j++) {
		for (uint32_t k = 0; k < nu; k++) {
			uint32_t k1 = (k + 1u) % nu;
			uint32_t a = v_base + j * nu + k;
			uint32_t b = v_base + j * nu + k1;
			uint32_t c = v_base + (j + 1u) * nu + k;
			uint32_t d = v_base + (j + 1u) * nu + k1;
			m->idx[m->idx_count++] = (uint16_t)a;
			m->idx[m->idx_count++] = (uint16_t)b;
			m->idx[m->idx_count++] = (uint16_t)c;
			m->idx[m->idx_count++] = (uint16_t)b;
			m->idx[m->idx_count++] = (uint16_t)d;
			m->idx[m->idx_count++] = (uint16_t)c;
		}
	}
	/* Bottom hem cap (j=0, outward -Z) & top shoulder cap (j=nv-1, outward +Z) */
	for (uint32_t k = 0; k + 1u < W; k++) {
		uint32_t p0 = v_base + k;
		uint32_t p1 = v_base + k + 1u;
		uint32_t q0 = v_base + (nu - 1u - k);
		uint32_t q1 = v_base + (nu - 2u - k);
		m->idx[m->idx_count++] = (uint16_t)p0;
		m->idx[m->idx_count++] = (uint16_t)q0;
		m->idx[m->idx_count++] = (uint16_t)p1;
		m->idx[m->idx_count++] = (uint16_t)p1;
		m->idx[m->idx_count++] = (uint16_t)q0;
		m->idx[m->idx_count++] = (uint16_t)q1;

		uint32_t top = v_base + (nv - 1u) * nu;
		uint32_t tp0 = top + k;
		uint32_t tp1 = top + k + 1u;
		uint32_t tq0 = top + (nu - 1u - k);
		uint32_t tq1 = top + (nu - 2u - k);
		m->idx[m->idx_count++] = (uint16_t)tp0;
		m->idx[m->idx_count++] = (uint16_t)tp1;
		m->idx[m->idx_count++] = (uint16_t)tq0;
		m->idx[m->idx_count++] = (uint16_t)tp1;
		m->idx[m->idx_count++] = (uint16_t)tq1;
		m->idx[m->idx_count++] = (uint16_t)tq0;
	}
	mob_head_recompute_normals(m, v_base, m->vtx_count, i_start, m->idx_count);
}

/* Emit a watertight fluted flared garment skirt / tunic hem / robe bell. */
static inline void
mob_emit_layered_skirt(mob_mesh3d_t *m, float cx, float cy, float z_top, float z_bot,
                       float rx_top, float ry_top, float rx_bot, float ry_bot,
                       float pleat_amp, uint8_t b0, uint8_t b1,
                       uint8_t mat_id, uint8_t pal_slot,
                       float cr, float cg, float cb)
{
	if (!m || z_top <= z_bot + 0.01f) return;
	const uint32_t nu = 24u;
	const uint32_t nv = 5u;
	uint32_t need_v = 2u + nu * nv;
	uint32_t need_i = (nu * 2u + nu * (nv - 1u) * 2u) * 3u;
	if (m->vtx_count + need_v > m->max_vtx || m->idx_count + need_i > m->max_idx)
		return;

	uint8_t sk_tile = (mat_id == MOB_MAT_CLOTH) ? MOB_TILE_TRIM_CLOTH : mob_mat_default_tile(mat_id);
	uint32_t v_base = m->vtx_count;
	uint32_t i_start = m->idx_count;
	uint32_t sp = v_base;
	uint32_t np = v_base + 1u;

	m->vtx[sp] = (mob_vtx3d_t){
		cx, cy, z_bot + 0.012f,
		0.0f, 0.0f, -1.0f,
		cr * 0.72f, cg * 0.72f, cb * 0.72f, 1.0f, 0.50f,
		b0, b1, mat_id, pal_slot, 0.85f,
		0.5f, 0.98f, sk_tile, 0u, 128u, 0u, 1.0f
	};
	m->vtx[np] = (mob_vtx3d_t){
		cx, cy, z_top,
		0.0f, 0.0f, 1.0f,
		cr, cg, cb, 1.0f, 0.88f,
		b0, b1, mat_id, pal_slot, 0.60f,
		0.5f, 0.02f, sk_tile, 0u, 128u, 0u, 1.0f
	};

	for (uint32_t j = 0; j < nv; j++) {
		float v_up = (float)j / (float)(nv - 1u);
		float drop = 1.0f - v_up;
		float hip_f = drop * (2.0f - drop);
		float z = mob_lerpf(z_bot, z_top, v_up);
		float rx = mob_lerpf(rx_top, rx_bot, hip_f);
		float ry = mob_lerpf(ry_top, ry_bot, hip_f);
		float bw = mob_clampf(mob_lerpf(0.95f, 0.55f, v_up), 0.50f, 1.0f);
		for (uint32_t k = 0; k < nu; k++) {
			float th = (float)k * (6.28318530718f / (float)nu);
			float fold = 0.65f * sinf(th * 8.0f + 0.35f) + 0.35f * sinf(th * 5.0f - 0.85f);
			float pleat = 1.0f + pleat_amp * 3.10f * fold * drop;
			float px = cx + cosf(th) * rx * pleat;
			float py = cy + sinf(th) * ry * pleat;
			float pz = z + pleat_amp * 0.24f * fold * drop * drop;
			float ao = mob_clampf(0.68f + 0.18f * v_up + 0.24f * fold * drop, 0.36f, 0.98f);
			uint32_t vi = v_base + 2u + j * nu + k;
			m->vtx[vi] = (mob_vtx3d_t){
				px, py, pz,
				cosf(th), sinf(th), 0.0f,
				cr, cg, cb, 1.0f, ao,
				b0, b1, mat_id, pal_slot, bw,
				(float)k / (float)nu, 0.04f + 0.94f * drop, sk_tile, 0u, 128u, 0u, 1.0f
			};
		}
	}
	m->vtx_count = v_base + need_v;

	for (uint32_t k = 0; k < nu; k++) {
		uint32_t k1 = (k + 1u) % nu;
		uint32_t r0a = v_base + 2u + k;
		uint32_t r0b = v_base + 2u + k1;
		m->idx[m->idx_count++] = (uint16_t)sp;
		m->idx[m->idx_count++] = (uint16_t)r0b;
		m->idx[m->idx_count++] = (uint16_t)r0a;

		uint32_t rna = v_base + 2u + (nv - 1u) * nu + k;
		uint32_t rnb = v_base + 2u + (nv - 1u) * nu + k1;
		m->idx[m->idx_count++] = (uint16_t)np;
		m->idx[m->idx_count++] = (uint16_t)rna;
		m->idx[m->idx_count++] = (uint16_t)rnb;
	}
	for (uint32_t j = 0; j + 1u < nv; j++) {
		for (uint32_t k = 0; k < nu; k++) {
			uint32_t k1 = (k + 1u) % nu;
			uint32_t a = v_base + 2u + j * nu + k;
			uint32_t b = v_base + 2u + j * nu + k1;
			uint32_t c = v_base + 2u + (j + 1u) * nu + k;
			uint32_t d = v_base + 2u + (j + 1u) * nu + k1;
			m->idx[m->idx_count++] = (uint16_t)a;
			m->idx[m->idx_count++] = (uint16_t)b;
			m->idx[m->idx_count++] = (uint16_t)c;
			m->idx[m->idx_count++] = (uint16_t)b;
			m->idx[m->idx_count++] = (uint16_t)d;
			m->idx[m->idx_count++] = (uint16_t)c;
		}
	}
	mob_head_recompute_normals(m, v_base, m->vtx_count, i_start, m->idx_count);
}

static inline void
mob_mesh3d_finalize(mob_mesh3d_t *out, const mob_skel3d_t *skel)
{
	out->skel = *skel;
	if (out->vtx_count > 0) {
		float mnx = out->vtx[0].x, mxx = out->vtx[0].x;
		float mny = out->vtx[0].y, mxy = out->vtx[0].y;
		float mnz = out->vtx[0].z, mxz = out->vtx[0].z;
		for (uint32_t i = 1; i < out->vtx_count; i++) {
			if (out->vtx[i].x < mnx) mnx = out->vtx[i].x;
			if (out->vtx[i].x > mxx) mxx = out->vtx[i].x;
			if (out->vtx[i].y < mny) mny = out->vtx[i].y;
			if (out->vtx[i].y > mxy) mxy = out->vtx[i].y;
			if (out->vtx[i].z < mnz) mnz = out->vtx[i].z;
			if (out->vtx[i].z > mxz) mxz = out->vtx[i].z;
		}
		float cx = 0.5f * (mnx + mxx);
		float cy = 0.5f * (mny + mxy);
		for (uint32_t i = 0; i < out->vtx_count; i++) {
			out->vtx[i].x -= cx;
			out->vtx[i].y -= cy;
			out->vtx[i].z -= mnz;
		}
		for (uint8_t i = 0; i < out->skel.count; i++) {
			out->skel.bones[i].hx -= cx;
			out->skel.bones[i].hy -= cy;
			out->skel.bones[i].hz -= mnz;
			out->skel.bones[i].tx -= cx;
			out->skel.bones[i].ty -= cy;
			out->skel.bones[i].tz -= mnz;
		}
		out->min_x = mnx - cx; out->max_x = mxx - cx;
		out->min_y = mny - cy; out->max_y = mxy - cy;
		out->min_z = 0.0f;     out->max_z = mxz - mnz;
	} else {
		out->min_x = out->max_x = 0.0f;
		out->min_y = out->max_y = 0.0f;
		out->min_z = out->max_z = 0.0f;
	}
}

/* Phase 2 & 3: Build watertight procedural 3D mesh from QUAD_UNGULATE skeleton.
 * Centers XY around (0, 0), plants hooves at exact z = 0.0, shifts out->skel into
 * the identical centered/grounded frame, and populates out->min_x..max_z.
 */
static inline void
mob_build_ungulate_mesh(const creature_dna_t *dna, const creature_state_t *st,
                        mob_mesh3d_t *out)
{
	mob_skel3d_t skel;
	mob_build_ungulate_skel(dna, st, &skel);

	float coat = (st && st->coat_state) ? 0.15f : dna->coat_density;
	uint8_t body_mat = (coat > 0.45f) ? MOB_MAT_WOOL : MOB_MAT_SKIN;
	float wool_puff = (coat > 0.45f) ? mob_clampf(coat * 0.14f, 0.02f, 0.15f) : 0.0f;
	int dark_face = (dna->pattern_type == CREATURE_PATTERN_PATCHED);
	uint8_t head_pal = dark_face ? MOB_PAL_SECONDARY : MOB_PAL_PRIMARY;
	uint8_t snout_pal = (dna->pattern_type == CREATURE_PATTERN_PATCHED ||
	                     dna->pattern_type == CREATURE_PATTERN_BLAZE_SOCKS)
	                  ? MOB_PAL_SECONDARY : MOB_PAL_PRIMARY;
	float base_m = (dna->base_scale > 0.05f) ? dna->base_scale : 1.0f;
	float age = mob_clampf(st ? st->age : 0.5f, 0.0f, 1.0f);

	uint8_t body_tile = (coat > 0.45f) ? MOB_TILE_WOOL : MOB_TILE_COAT;
	(void)base_m;

	out->vtx_count = 0;
	out->idx_count = 0;

	/* 1. Catmull-Clark Subdivided Anatomical Body (continuous spine -> arched neck
	 *    -> sculpted skull -> muzzle + 4 articulated leg lofts with clean UVs) */
	{
		mob_sd_mesh_t cage;
		mob_sd_init(&cage);

		const mob_bone_t *pel = &skel.bones[MOB_BONE_PELVIS];
		const mob_bone_t *mid = &skel.bones[MOB_BONE_SPINE_MID];
		const mob_bone_t *chs = &skel.bones[MOB_BONE_CHEST];
		const mob_bone_t *nck = &skel.bones[MOB_BONE_NECK];
		const mob_bone_t *hd  = &skel.bones[MOB_BONE_HEAD];
		const mob_bone_t *snt = &skel.bones[MOB_BONE_SNOUT];

		int is_horse  = (dna->species == CREATURE_SPECIES_HORSE);
		int is_bovine = (dna->species == CREATURE_SPECIES_COW);
		uint8_t mid_pal = (!is_bovine && dna->pattern_type == CREATURE_PATTERN_SPOTTED)
		                ? MOB_PAL_SECONDARY : MOB_PAL_PRIMARY;
		float snt_r = (snout_pal == MOB_PAL_PRIMARY) ? 0.88f : 1.0f;
		float snt_g = (snout_pal == MOB_PAL_PRIMARY) ? 0.84f : 1.0f;
		float snt_b = (snout_pal == MOB_PAL_PRIMARY) ? 0.82f : 1.0f;
		float uv_sc = (coat > 0.45f) ? 2.4f : 2.0f;
		float nck_depth = is_horse ? 1.32f : (is_bovine ? 1.24f : 1.06f);
		float muz_w     = is_bovine ? 1.38f : (is_horse ? 0.84f : 0.78f);

		/* Species-authentic 10-point cross-sections (ref=(1,0,0), T≈+Y => U=+X, +V=-Z belly, -V=+Z spine):
		 *   - quad_u/v:  rounded woolly sheep/lamb/pig barrel
		 *   - horse_u/v: narrow deep athletic equine barrel with sharp dorsal crest & clean brisket keel
		 *   - cow_u/v:   tall slab-sided angular rectangular bovine frame with flat vertical flanks & bony top */
		static const float quad_u[10]  = {  1.00f,  0.84f,  0.46f,  0.00f, -0.46f, -0.84f, -1.00f, -0.88f,  0.00f,  0.88f };
		static const float quad_v[10]  = {  0.08f,  0.64f,  0.94f,  1.05f,  0.94f,  0.64f,  0.08f, -0.56f, -1.04f, -0.56f };
		static const float horse_u[10] = {  0.82f,  0.70f,  0.38f,  0.00f, -0.38f, -0.70f, -0.82f, -0.70f,  0.00f,  0.70f };
		static const float horse_v[10] = {  0.06f,  0.66f,  0.98f,  1.10f,  0.98f,  0.66f,  0.06f, -0.64f, -1.10f, -0.64f };
		static const float cow_u[10]   = {  0.86f,  0.84f,  0.54f,  0.00f, -0.54f, -0.84f, -0.86f, -0.84f,  0.00f,  0.84f };
		static const float cow_v[10]   = {  0.14f,  0.76f,  0.96f,  1.02f,  0.96f,  0.76f,  0.14f, -0.76f, -1.04f, -0.76f };
		static const uint8_t quad_cr[10] = { 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 1u, 0u };

		const float *prof_u = is_horse ? horse_u : (is_bovine ? cow_u : quad_u);
		const float *prof_v = is_horse ? horse_v : (is_bovine ? cow_v : quad_v);

		mob_sd_ring_t spine[12] = {
			/* 0: Haunch / Croup rear */
			{ pel->hx, pel->hy - pel->r0 * (is_bovine ? 0.22f : 0.25f), pel->hz + pel->r0 * (is_bovine ? 0.06f : 0.0f),
			  pel->r0 * (is_bovine ? 0.84f : 0.78f), pel->r0 * (is_bovine ? 0.96f : 0.88f), 0.0f, 0.00f,
			  MOB_BONE_PELVIS, MOB_BONE_PELVIS, 1.0f, 0u,
			  body_mat, MOB_PAL_PRIMARY, body_tile, uv_sc, 1.0f, 1.0f, 1.0f, 0.94f, -0.05f, -0.04f },
			/* 1: Broad muscular pelvis / angular bovine hip vs rounded equine croup */
			{ pel->hx, pel->hy + (pel->ty - pel->hy) * 0.35f, pel->hz + pel->r0 * (is_bovine ? 0.14f : 0.10f),
			  pel->r0 * (is_horse ? 1.04f : (is_bovine ? 0.96f : 1.00f)), pel->r0 * (is_bovine ? 1.14f : 1.10f), 0.0f, 0.14f,
			  MOB_BONE_PELVIS, MOB_BONE_SPINE_MID, 0.78f, 0u,
			  body_mat, MOB_PAL_PRIMARY, body_tile, uv_sc, 1.0f, 1.0f, 1.0f, 0.98f, -0.06f, -0.06f },
			/* 2: Tucked athletic equine flank hollow vs deep slab-sided bovine barrel */
			{ mid->hx, mid->hy + (mid->ty - mid->hy) * 0.40f, mid->hz + mid->r0 * (is_horse ? 0.12f : (is_bovine ? -0.02f : -0.03f)),
			  mid->r0 * (is_horse ? 0.86f : (is_bovine ? 0.92f : 0.96f)),
			  mid->r0 * (is_horse ? 0.88f : (is_bovine ? 1.14f : 1.08f)), 0.0f, 0.30f,
			  MOB_BONE_SPINE_MID, MOB_BONE_PELVIS, 0.72f, 0u,
			  body_mat, mid_pal, body_tile, uv_sc, 1.0f, 1.0f, 1.0f, 1.00f,
			  is_horse ? -0.18f : 0.04f, is_horse ? 0.16f : 0.04f },
			/* 3: Deep thoracic ribcage + sternum brisket keel */
			{ chs->hx, chs->hy + (chs->ty - chs->hy) * 0.35f, chs->hz + chs->r0 * (is_horse ? 0.06f : 0.02f),
			  chs->r0 * (is_bovine ? 0.92f : 0.94f), chs->r0 * (is_bovine ? 1.24f : (is_horse ? 1.12f : 1.12f)), 0.0f, 0.45f,
			  MOB_BONE_CHEST, MOB_BONE_SPINE_MID, 0.72f, 0u,
			  body_mat, MOB_PAL_PRIMARY, body_tile, uv_sc, 1.0f, 1.0f, 1.0f, 1.00f, is_horse ? 0.0f : 0.10f, 0.14f },
			/* 4: Prominent withers / front chest brisket */
			{ chs->tx, chs->ty, chs->tz + chs->r1 * (is_horse ? 0.24f : (is_bovine ? 0.14f : 0.09f)),
			  chs->r1 * (is_bovine ? 0.88f : 0.86f), chs->r1 * (is_horse ? 1.04f : (is_bovine ? 1.14f : 1.08f)), 0.0f, 0.56f,
			  MOB_BONE_CHEST, MOB_BONE_NECK, 0.70f, 0u,
			  body_mat, MOB_PAL_PRIMARY, body_tile, uv_sc, 1.0f, 1.0f, 1.0f, 0.98f, is_horse ? -0.04f : 0.06f, 0.16f },
			/* 5: Lower arched muscular neck base */
			{ nck->hx, nck->hy + (nck->ty - nck->hy) * 0.24f, nck->hz + (nck->tz - nck->hz) * 0.24f,
			  nck->r0 * (is_bovine ? 0.78f : 0.72f), nck->r0 * nck_depth, 0.0f, 0.65f,
			  MOB_BONE_NECK, MOB_BONE_CHEST, 0.68f, 0u,
			  body_mat, MOB_PAL_PRIMARY, body_tile, uv_sc, 1.0f, 1.0f, 1.0f, 0.96f, 0.04f, 0.14f },
			/* 6: Upper arched neck / slender equine throatlatch */
			{ nck->hx + (nck->tx - nck->hx) * 0.78f,
			  nck->hy + (nck->ty - nck->hy) * 0.78f,
			  nck->hz + (nck->tz - nck->hz) * 0.78f,
			  nck->r1 * (is_bovine ? 0.78f : 0.68f), nck->r1 * (nck_depth * (is_horse ? 0.86f : 0.94f)), 0.0f, 0.74f,
			  MOB_BONE_NECK, MOB_BONE_HEAD, 0.68f, 0u,
			  body_mat, MOB_PAL_PRIMARY, body_tile, uv_sc, 1.0f, 1.0f, 1.0f, 0.96f, 0.02f, 0.12f },
			/* 7: Cranium / occiput / cheek jowl */
			{ hd->hx, hd->hy + (hd->ty - hd->hy) * 0.16f, hd->hz + hd->r0 * 0.06f,
			  hd->r0 * (is_bovine ? 1.08f : 0.88f), hd->r0 * (is_horse ? 1.08f : (is_bovine ? 1.04f : 0.98f)), 0.0f, 0.82f,
			  MOB_BONE_HEAD, MOB_BONE_NECK, 0.82f, 0u,
			  MOB_MAT_SKIN, head_pal, MOB_TILE_COAT, 1.8f, 1.0f, 1.0f, 1.0f, 0.96f, 0.08f, 0.04f },
			/* 8: Orbital brow / zygomatic arch */
			{ hd->hx, hd->hy + (hd->ty - hd->hy) * 0.54f, hd->hz + (hd->tz - hd->hz) * 0.54f,
			  hd->r0 * (is_bovine ? 1.02f : 0.80f), hd->r0 * (is_bovine ? 0.94f : 0.88f), 0.0f, 0.88f,
			  MOB_BONE_HEAD, MOB_BONE_HEAD, 1.0f, 0u,
			  MOB_MAT_SKIN, head_pal, MOB_TILE_COAT, 1.8f, 1.0f, 1.0f, 1.0f, 0.96f, 0.06f, 0.06f },
			/* 9: Nasal bridge / head-to-muzzle taper */
			{ snt->hx, snt->hy, snt->hz + (is_horse ? 0.0f : snt->r0 * 0.04f),
			  snt->r0 * 0.78f * muz_w, snt->r0 * (is_bovine ? 0.88f : 0.82f), 0.0f, 0.93f,
			  MOB_BONE_SNOUT, MOB_BONE_HEAD, 0.72f, 0u,
			  MOB_MAT_SKIN, head_pal, MOB_TILE_COAT, 1.6f, 1.0f, 1.0f, 1.0f, 0.96f, 0.02f, 0.04f },
			/* 10: Mid muzzle (squared velvety equine nose / broad blocky bovine snout) */
			{ snt->hx + (snt->tx - snt->hx) * 0.60f,
			  snt->hy + (snt->ty - snt->hy) * 0.60f,
			  snt->hz + (snt->tz - snt->hz) * 0.60f,
			  snt->r1 * 0.86f * muz_w, snt->r1 * (is_bovine ? 0.96f : 0.92f), 0.0f, 0.97f,
			  MOB_BONE_SNOUT, MOB_BONE_SNOUT, 1.0f, 0u,
			  MOB_MAT_SKIN, snout_pal, MOB_TILE_COAT, 1.6f, snt_r, snt_g, snt_b, 0.96f, 0.0f, 0.0f },
			/* 11: Muzzle lip plane */
			{ snt->tx, snt->ty, snt->tz,
			  snt->r1 * 0.76f * muz_w, snt->r1 * (is_bovine ? 0.84f : 0.80f), 0.0f, 1.00f,
			  MOB_BONE_SNOUT, MOB_BONE_SNOUT, 1.0f, 1u,
			  MOB_MAT_SKIN, snout_pal, MOB_TILE_COAT, 1.6f, snt_r * 0.96f, snt_g * 0.94f, snt_b * 0.94f, 0.95f, 0.0f, 0.0f }
		};
		mob_sd_add_profile_loft(&cage, spine, 12, 10, prof_u, prof_v, (coat > 0.45f) ? NULL : quad_cr,
		                        1.0f, 0.0f, 0.0f, 1, 1, 0.42f, 0.09f, NULL, NULL);

		/* Sculpted lower mandible / prominent equine cheek jowl (ganache) & bovine jaw */
		if (is_horse || is_bovine) {
			float jw = hd->r0 * (is_bovine ? 0.82f : 0.72f);
			mob_sd_ring_t jaw[4] = {
				{ hd->hx, hd->hy + (hd->ty - hd->hy) * 0.14f, hd->hz - hd->r0 * (is_horse ? 0.66f : 0.56f),
				  jw * 1.00f, hd->r0 * (is_horse ? 0.68f : 0.58f), 0.0f, 0.00f,
				  MOB_BONE_HEAD, MOB_BONE_NECK, 0.88f, 0u,
				  MOB_MAT_SKIN, head_pal, MOB_TILE_COAT, 1.8f, 0.92f, 0.90f, 0.89f, 0.88f, 0.0f, 0.0f },
				{ hd->hx, hd->hy + (hd->ty - hd->hy) * 0.58f, hd->hz + (hd->tz - hd->hz) * 0.52f - hd->r0 * (is_horse ? 0.48f : 0.42f),
				  jw * 0.84f, hd->r0 * (is_horse ? 0.50f : 0.44f), 0.0f, 0.40f,
				  MOB_BONE_HEAD, MOB_BONE_SNOUT, 0.72f, 0u,
				  MOB_MAT_SKIN, head_pal, MOB_TILE_COAT, 1.8f, 0.94f, 0.92f, 0.91f, 0.90f, 0.0f, 0.0f },
				{ snt->hx, mob_lerpf(snt->hy, snt->ty, 0.42f), mob_lerpf(snt->hz, snt->tz, 0.42f) - snt->r0 * 0.36f,
				  snt->r1 * 0.70f * muz_w, snt->r1 * 0.44f, 0.0f, 0.78f,
				  MOB_BONE_SNOUT, MOB_BONE_HEAD, 0.80f, 0u,
				  MOB_MAT_SKIN, snout_pal, MOB_TILE_COAT, 1.6f, snt_r * 0.94f, snt_g * 0.92f, snt_b * 0.91f, 0.90f, 0.0f, 0.0f },
				{ snt->tx, snt->ty - snt->r1 * 0.06f, snt->tz - snt->r1 * 0.32f,
				  snt->r1 * 0.58f * muz_w, snt->r1 * 0.34f, 0.0f, 1.00f,
				  MOB_BONE_SNOUT, MOB_BONE_SNOUT, 1.0f, 1u,
				  MOB_MAT_SKIN, snout_pal, MOB_TILE_COAT, 1.6f, snt_r * 0.90f, snt_g * 0.88f, snt_b * 0.87f, 0.88f, 0.0f, 0.0f }
			};
			mob_sd_add_profile_loft(&cage, jaw, 4, 6, NULL, NULL, NULL,
			                        1.0f, 0.0f, 0.0f, 1, 1, 0.20f, 0.16f, NULL, NULL);
		}

		/* Characteristic hanging bovine throat dewlap & deep brisket flap + subtle rear dairy udder */
		if (is_bovine) {
			mob_sd_ring_t dew[4] = {
				{ chs->hx, mob_lerpf(chs->hy, chs->ty, 0.42f), chs->hz - chs->r0 * 0.84f,
				  chs->r0 * 0.26f, chs->r0 * 0.42f, 0.0f, 0.00f,
				  MOB_BONE_CHEST, MOB_BONE_CHEST, 1.0f, 0u,
				  body_mat, MOB_PAL_PRIMARY, body_tile, uv_sc, 0.92f, 0.92f, 0.92f, 0.84f, 0.0f, 0.0f },
				{ nck->hx, mob_lerpf(chs->ty, nck->ty, 0.18f), chs->tz - chs->r0 * 0.96f,
				  nck->r0 * 0.28f, nck->r0 * 0.72f, 0.0f, 0.36f,
				  MOB_BONE_NECK, MOB_BONE_CHEST, 0.55f, 0u,
				  body_mat, MOB_PAL_PRIMARY, body_tile, uv_sc, 0.94f, 0.94f, 0.94f, 0.86f, 0.0f, 0.0f },
				{ nck->hx, mob_lerpf(nck->hy, nck->ty, 0.64f), mob_lerpf(nck->hz, nck->tz, 0.56f) - nck->r0 * 0.88f,
				  nck->r1 * 0.24f, nck->r1 * 0.62f, 0.0f, 0.74f,
				  MOB_BONE_NECK, MOB_BONE_HEAD, 0.72f, 0u,
				  body_mat, MOB_PAL_PRIMARY, body_tile, uv_sc, 0.95f, 0.95f, 0.95f, 0.88f, 0.0f, 0.0f },
				{ hd->hx, hd->hy + (hd->ty - hd->hy) * 0.24f, hd->hz - hd->r0 * 0.76f,
				  hd->r0 * 0.22f, hd->r0 * 0.34f, 0.0f, 1.00f,
				  MOB_BONE_HEAD, MOB_BONE_NECK, 0.70f, 0u,
				  body_mat, MOB_PAL_PRIMARY, body_tile, uv_sc, 0.94f, 0.94f, 0.94f, 0.88f, 0.0f, 0.0f }
			};
			mob_sd_add_profile_loft(&cage, dew, 4, 6, NULL, NULL, NULL,
			                        1.0f, 0.0f, 0.0f, 1, 1, 0.16f, 0.14f, NULL, NULL);

			/* Subtle pink dairy udder seated cleanly under rear belly between hind thighs */
			if (age >= 0.42f) {
				float ud_y = mob_lerpf(pel->hy, pel->ty, 0.45f);
				float ud_z = pel->hz - pel->r0 * 0.96f;
				mob_sd_ring_t udd[3] = {
					{ 0.0f, ud_y, ud_z + pel->r0 * 0.18f,
					  pel->r0 * 0.34f, pel->r0 * 0.44f, 0.0f, 0.0f,
					  MOB_BONE_PELVIS, MOB_BONE_SPINE_MID, 0.85f, 0u,
					  MOB_MAT_SKIN, MOB_PAL_ACCENT, MOB_TILE_SKIN, 1.4f, 0.96f, 0.88f, 0.86f, 0.76f, 0.0f, 0.0f },
					{ 0.0f, ud_y, ud_z - pel->r0 * 0.06f,
					  pel->r0 * 0.30f, pel->r0 * 0.38f, 0.0f, 0.55f,
					  MOB_BONE_PELVIS, MOB_BONE_PELVIS, 1.0f, 0u,
					  MOB_MAT_SKIN, MOB_PAL_ACCENT, MOB_TILE_SKIN, 1.4f, 0.98f, 0.90f, 0.88f, 0.74f, 0.0f, 0.0f },
					{ 0.0f, ud_y, ud_z - pel->r0 * 0.24f,
					  pel->r0 * 0.20f, pel->r0 * 0.26f, 0.0f, 1.0f,
					  MOB_BONE_PELVIS, MOB_BONE_PELVIS, 1.0f, 0u,
					  MOB_MAT_SKIN, MOB_PAL_ACCENT, MOB_TILE_SKIN, 1.4f, 0.94f, 0.84f, 0.82f, 0.70f, 0.0f, 0.0f }
				};
				mob_sd_add_profile_loft(&cage, udd, 3, 6, NULL, NULL, NULL,
				                        1.0f, 0.0f, 0.0f, 1, 1, 0.10f, 0.24f, NULL, NULL);
			}
		}

		/* Record quad boundary before legs so Holstein spots target torso/neck/head cleanly */
		uint32_t body_quad_end = cage.quad_count;

		/* 4 Articulated 7-Ring Anatomical Legs:
		 *   Fore: sloped scapula -> tucked elbow -> muscular forearm -> bony carpus -> cannon -> fetlock -> angled pastern
		 *   Hind: gluteal haunch -> forward stifle -> Achilles gaskin -> sharp backward hock -> cannon -> fetlock -> pastern */
		static const uint8_t up_legs[4] = {
			MOB_BONE_LEG_FL_UP, MOB_BONE_LEG_FR_UP, MOB_BONE_LEG_BL_UP, MOB_BONE_LEG_BR_UP
		};
		static const uint8_t lo_legs[4] = {
			MOB_BONE_LEG_FL_LO, MOB_BONE_LEG_FR_LO, MOB_BONE_LEG_BL_LO, MOB_BONE_LEG_BR_LO
		};
		static const uint8_t leg_par[4] = {
			MOB_BONE_CHEST, MOB_BONE_CHEST, MOB_BONE_PELVIS, MOB_BONE_PELVIS
		};
		float up_sh = dark_face ? 0.88f : 0.96f;
		uint8_t cannon_pal = dark_face ? MOB_PAL_SECONDARY : MOB_PAL_PRIMARY;
		uint8_t sock_pal = (dna->pattern_type == CREATURE_PATTERN_SOLID)
		                 ? MOB_PAL_PRIMARY : MOB_PAL_SECONDARY;
		for (int li = 0; li < 4; li++) {
			const mob_bone_t *lu = &skel.bones[up_legs[li]];
			const mob_bone_t *ll = &skel.bones[lo_legs[li]];
			int is_hind = (li >= 2);
			float med_k = (is_horse && !is_hind) ? 0.42f : 0.34f;
			float med_x = (lu->hx < 0.0f) ? (lu->r0 * med_k) : (-lu->r0 * med_k);
			float j_y_off = is_hind ? (-ll->r0 * (is_horse ? 0.44f : 0.28f)) : (ll->r0 * (is_horse ? 0.14f : 0.08f));
			float m1_y_off = is_hind ? (lu->r0 * (is_horse ? 0.44f : 0.22f)) : (-lu->r0 * (is_horse ? 0.52f : 0.24f));
			mob_sd_ring_t leg[7] = {
				/* 0: Broad muscular scapula / gluteal haunch root flared deep into torso */
				{ lu->hx + med_x, lu->hy + (is_hind ? lu->r0 * 0.22f : -lu->r0 * 0.16f), lu->hz + lu->r0 * (is_horse && !is_hind ? 0.58f : 0.72f),
				  lu->r0 * (is_horse && !is_hind ? 1.44f : 1.48f), lu->r0 * (is_hind ? (is_horse ? 2.18f : 1.98f) : (is_horse ? 1.94f : 1.74f)), 0.0f, 0.00f,
				  up_legs[li], leg_par[li], 0.50f, 0u,
				  body_mat, MOB_PAL_PRIMARY, body_tile, 2.0f, up_sh, up_sh, up_sh, 0.94f, 0.0f, 0.0f },
				/* 1: Elbow point tucked back (fore) / forward stifle prominence (hind) */
				{ mob_lerpf(lu->hx, lu->tx, 0.36f) + med_x * 0.35f,
				  mob_lerpf(lu->hy, lu->ty, 0.36f) + m1_y_off,
				  mob_lerpf(lu->hz, lu->tz, 0.36f),
				  mob_lerpf(lu->r0, lu->r1, 0.36f) * (is_horse ? 1.18f : 1.12f), mob_lerpf(lu->r0, lu->r1, 0.36f) * (is_hind ? 1.64f : (is_horse ? 1.56f : 1.44f)), 0.0f, 0.18f,
				  up_legs[li], up_legs[li], 1.0f, 1u,
				  body_mat, MOB_PAL_PRIMARY, body_tile, 2.0f, up_sh, up_sh, up_sh, 0.93f, 0.0f, 0.0f },
				/* 2: Forearm taper / taut Achilles gaskin hollow */
				{ mob_lerpf(lu->hx, lu->tx, 0.72f),
				  mob_lerpf(lu->hy, lu->ty, 0.72f) + (is_hind ? -lu->r1 * 0.14f : lu->r1 * 0.06f),
				  mob_lerpf(lu->hz, lu->tz, 0.72f),
				  mob_lerpf(lu->r0, lu->r1, 0.72f) * (is_horse ? 0.86f : 0.88f),
				  mob_lerpf(lu->r0, lu->r1, 0.72f) * (is_hind ? 1.24f : (is_horse ? 1.14f : 1.08f)), 0.0f, 0.38f,
				  up_legs[li], lo_legs[li], 0.80f, 0u,
				  body_mat, MOB_PAL_PRIMARY, body_tile, 2.0f, up_sh, up_sh, up_sh, 0.91f, 0.0f, 0.0f },
				/* 3: Bony carpus (knee) / sharp backward hind hock (tuber calcanei) */
				{ ll->hx, ll->hy + j_y_off, ll->hz,
				  ll->r0 * (is_bovine ? 0.86f : 0.80f), ll->r0 * (is_hind ? (is_horse ? 1.34f : 1.26f) : 1.10f), 0.0f, 0.54f,
				  lo_legs[li], up_legs[li], 0.62f, 1u,
				  MOB_MAT_SKIN, cannon_pal, MOB_TILE_COAT, 1.8f, 0.90f, 0.89f, 0.88f, 0.90f, 0.0f, 0.0f },
				/* 4: Slender metacarpal/metatarsal cannon bone + rear flexor tendon */
				{ mob_lerpf(ll->hx, ll->tx, 0.54f),
				  mob_lerpf(ll->hy, ll->ty, 0.54f) + (is_hind ? -ll->r1 * 0.08f : 0.0f),
				  mob_lerpf(ll->hz, ll->tz, 0.54f),
				  ll->r1 * (is_bovine ? 0.72f : (is_horse ? 0.60f : 0.60f)), ll->r1 * (is_bovine ? 0.84f : 0.76f), 0.0f, 0.74f,
				  lo_legs[li], lo_legs[li], 1.0f, 0u,
				  MOB_MAT_SKIN, sock_pal, MOB_TILE_COAT, 1.8f, 0.86f, 0.85f, 0.84f, 0.88f, 0.0f, 0.0f },
				/* 5: Bony fetlock joint knob (slight rear sesamoid bulge) */
				{ mob_lerpf(ll->hx, ll->tx, 0.82f),
				  mob_lerpf(ll->hy, ll->ty, 0.82f) - ll->r1 * (is_horse ? 0.26f : 0.14f),
				  mob_lerpf(ll->hz, ll->tz, 0.82f),
				  ll->r1 * (is_bovine ? 0.82f : 0.78f), ll->r1 * 0.96f, 0.0f, 0.90f,
				  lo_legs[li], lo_legs[li], 1.0f, 1u,
				  MOB_MAT_SKIN, sock_pal, MOB_TILE_COAT, 1.8f, 0.84f, 0.83f, 0.82f, 0.86f, 0.0f, 0.0f },
				/* 6: Angled forward pastern coronet seating onto hoof */
				{ ll->tx, ll->ty + ll->r1 * (is_horse ? 0.34f : 0.20f), ll->tz + ll->r1 * 0.34f,
				  ll->r1 * 0.76f, ll->r1 * 0.84f, 0.0f, 1.00f,
				  lo_legs[li], lo_legs[li], 1.0f, 1u,
				  MOB_MAT_SKIN, sock_pal, MOB_TILE_COAT, 1.8f, 0.82f, 0.81f, 0.80f, 0.84f, 0.0f, 0.0f }
			};
			mob_sd_add_tube8(&cage, leg, 7, 1.0f, 0.0f, 0.0f, 0.24f, 0.14f);

			/* Flat-soled dark keratin hooves (creased sole at ground plane, angled anterior toe wall) */
			float hr = ll->r1 * 0.96f;
			float hh = hr * 0.78f;
			if (is_horse) {
				mob_sd_ring_t hf[3] = {
					{ ll->tx, ll->ty + hr * 0.28f, ll->tz + hh * 0.45f,
					  hr * 0.82f, hr * 0.88f, 0.0f, 0.0f,
					  lo_legs[li], lo_legs[li], 1.0f, 1u,
					  MOB_MAT_GLOSS, MOB_PAL_BAKED, MOB_TILE_NONE, 1.0f, 0.18f, 0.16f, 0.14f, 0.78f, 0.0f, 0.0f },
					{ ll->tx, ll->ty + hr * 0.44f, ll->tz,
					  hr * 0.96f, hr * 1.08f, 0.0f, 0.55f,
					  lo_legs[li], lo_legs[li], 1.0f, 0u,
					  MOB_MAT_GLOSS, MOB_PAL_BAKED, MOB_TILE_NONE, 1.0f, 0.16f, 0.14f, 0.13f, 0.72f, 0.0f, 0.0f },
					{ ll->tx, ll->ty + hr * 0.52f, ll->tz - hh * 0.42f,
					  hr * 1.04f, hr * 1.14f, 0.0f, 1.0f,
					  lo_legs[li], lo_legs[li], 1.0f, 2u,
					  MOB_MAT_GLOSS, MOB_PAL_BAKED, MOB_TILE_NONE, 1.0f, 0.13f, 0.11f, 0.10f, 0.58f, 0.0f, 0.0f }
				};
				mob_sd_add_tube8(&cage, hf, 3, 1.0f, 0.0f, 0.0f, 0.08f, 0.03f);
			} else {
				for (int cl = -1; cl <= 1; cl += 2) {
					float cx_off = (float)cl * hr * 0.42f;
					mob_sd_ring_t hf[3] = {
						{ ll->tx + cx_off * 0.82f, ll->ty + hr * 0.16f, ll->tz + hh * 0.42f,
						  hr * 0.38f, hr * 0.78f, 0.0f, 0.0f,
						  lo_legs[li], lo_legs[li], 1.0f, 1u,
						  MOB_MAT_GLOSS, MOB_PAL_BAKED, MOB_TILE_NONE, 1.0f, 0.19f, 0.17f, 0.15f, 0.76f, 0.0f, 0.0f },
						{ ll->tx + cx_off, ll->ty + hr * 0.30f, ll->tz,
						  hr * 0.42f, hr * 0.94f, 0.0f, 0.55f,
						  lo_legs[li], lo_legs[li], 1.0f, 0u,
						  MOB_MAT_GLOSS, MOB_PAL_BAKED, MOB_TILE_NONE, 1.0f, 0.16f, 0.14f, 0.13f, 0.70f, 0.0f, 0.0f },
						{ ll->tx + cx_off * 1.05f, ll->ty + hr * 0.38f, ll->tz - hh * 0.40f,
						  hr * 0.40f, hr * 1.02f, 0.0f, 1.0f,
						  lo_legs[li], lo_legs[li], 1.0f, 2u,
						  MOB_MAT_GLOSS, MOB_PAL_BAKED, MOB_TILE_NONE, 1.0f, 0.13f, 0.11f, 0.10f, 0.56f, 0.0f, 0.0f }
					};
					mob_sd_add_tube8(&cage, hf, 3, 1.0f, 0.0f, 0.0f, 0.08f, 0.03f);
				}
			}
		}

		mob_sd_subdivide(&cage, 2);

		/* Tag Holstein dairy-cow body coat for crisp per-pixel procedural FBM spots in shader */
		if (is_bovine && dna->pattern_type == CREATURE_PATTERN_SPOTTED) {
			uint32_t sub_body_end = body_quad_end * 16u;
			if (sub_body_end > cage.quad_count) sub_body_end = cage.quad_count;
			for (uint32_t qi = 0; qi < sub_body_end; qi++) {
				const mob_sd_quad_t *q = &cage.quads[qi];
				if (q->pal_slot != MOB_PAL_PRIMARY) continue;
				for (int k = 0; k < 4; k++)
					cage.vtx[q->v[k]].surf_flags |= MOB_SURF_SPOTTED;
			}
		}

		mob_sd_emit_mesh(&cage, out);
		mob_sd_free(&cage);
	}

	/* 2. Cupped / pricked ears */
	for (int ei = 0; ei < 2; ei++) {
		uint8_t eb_idx = (ei == 0) ? MOB_BONE_EAR_L : MOB_BONE_EAR_R;
		const mob_bone_t *eb = &skel.bones[eb_idx];
		mob_capsule_desc_t ed = {
			.bone_idx = eb_idx, .bone_idx2 = MOB_BONE_HEAD, .mat_id = MOB_MAT_SKIN,
			.pal_slot = head_pal,
			.sides = 8u, .cap_scale = 0.55f, .scale_u = 1.05f, .scale_v = 0.38f,
			.puff_amp = 0.0f, .puff_phase = 0.0f, .joint_blend = 0.18f,
			.r = 1.0f, .g = 1.0f, .b = 1.0f, .a = 1.0f,
			.inner_r = 0.96f, .inner_g = 0.78f, .inner_b = 0.74f, .inner_mix = 0.45f,
			.ao_lo = 0.68f, .ao_hi = 0.98f
		};
		mob_emit_bone_capsule_ex(out, eb, &ed);
	}

	/* 3. Curved multi-segment horns (grow with age, curled by horn_curl) */
	for (int hi = 0; hi < 2; hi++) {
		uint8_t hb_idx = (hi == 0) ? MOB_BONE_HORN_L : MOB_BONE_HORN_R;
		const mob_bone_t *hb = &skel.bones[hb_idx];
		if (hb->r0 <= 0.002f) continue;
		float side = (hi == 0) ? -1.0f : 1.0f;
		float curl = dna->arch.quad.horn_curl;
		float pts[6][3], rads[6];
		for (int s = 0; s < 6; s++) {
			float t = (float)s / 5.0f;
			float bx = mob_lerpf(hb->hx, hb->tx, t);
			float by = mob_lerpf(hb->hy, hb->ty, t);
			float bz = mob_lerpf(hb->hz, hb->tz, t);
			float span = sqrtf((hb->tx - hb->hx) * (hb->tx - hb->hx) +
			                   (hb->tz - hb->hz) * (hb->tz - hb->hz));
			bx += side * sinf(t * 3.1415926f) * span * (0.28f + 0.25f * curl);
			by -= sinf(t * 2.5f) * span * 0.35f * curl;
			bz += sinf(t * 3.1415926f) * span * (0.22f - 0.15f * curl);
			pts[s][0] = bx; pts[s][1] = by; pts[s][2] = bz;
			rads[s] = mob_lerpf(hb->r0, hb->r1 * 0.65f, t);
		}
		mob_emit_curved_strand(out, pts, rads, 6u, 7u, 1.0f, 1.0f,
		                       hb_idx, MOB_BONE_HEAD, 0.95f,
		                       MOB_MAT_GLOSS, MOB_PAL_TERTIARY,
		                       0.92f, 0.88f, 0.80f, 0.66f, 0.94f);
	}

	/* 4. Hooded animal eyes + species-authentic nostrils / nasolabial muzzle (no cyclops sphere) */
	{
		const mob_bone_t *hb = &skel.bones[MOB_BONE_HEAD];
		const mob_bone_t *sb_n = &skel.bones[MOB_BONE_SNOUT];
		float hr = hb->r0;
		float hl = hb->ty - hb->hy;
		float baby_eye = 1.0f + 0.18f * (1.0f - mob_head_smoothstep(0.02f, 0.35f, age));
		float eye_r = hr * (dna->species == CREATURE_SPECIES_COW ? 0.155f : 0.145f) * baby_eye;
		float eye_x = hr * (dna->species == CREATURE_SPECIES_COW ? 0.78f : (dna->species == CREATURE_SPECIES_HORSE ? 0.50f : 0.56f));
		float eye_y = hb->hy + hl * (dna->species == CREATURE_SPECIES_HORSE ? 0.48f : (dna->species == CREATURE_SPECIES_COW ? 0.50f : 0.54f));
		float eye_z = (dna->species == CREATURE_SPECIES_HORSE || dna->species == CREATURE_SPECIES_COW)
		            ? (mob_lerpf(hb->hz, hb->tz, 0.45f) + hr * 0.25f)
		            : (hb->hz + hr * 0.14f);

		mob_emit_animal_eye(out, -eye_x, eye_y, eye_z, eye_r, 0x3A2212FFu, MOB_BONE_HEAD,  0.68f, MOB_MAT_SKIN, head_pal);
		mob_emit_animal_eye(out,  eye_x, eye_y, eye_z, eye_r, 0x3A2212FFu, MOB_BONE_HEAD, -0.68f, MOB_MAT_SKIN, head_pal);

		if (dna->species == CREATURE_SPECIES_COW) {
			/* Wide flat moist warm pink-taupe bovine muzzle pad + lateral nostrils */
			mob_bone_t pad = {
				.parent = MOB_BONE_SNOUT,
				.hx = sb_n->tx, .hy = sb_n->ty + sb_n->r1 * 0.04f, .hz = sb_n->tz - sb_n->r1 * 0.16f,
				.tx = sb_n->tx, .ty = sb_n->ty + sb_n->r1 * 0.18f, .tz = sb_n->tz + sb_n->r1 * 0.24f,
				.r0 = sb_n->r1 * 0.64f, .r1 = sb_n->r1 * 0.60f
			};
			mob_capsule_desc_t pd = {
				.bone_idx = MOB_BONE_SNOUT, .bone_idx2 = MOB_BONE_SNOUT,
				.mat_id = MOB_MAT_SKIN, .pal_slot = MOB_PAL_ACCENT,
				.sides = 8u, .cap_scale = 0.28f, .scale_u = 1.48f, .scale_v = 0.44f,
				.r = 0.96f, .g = 0.88f, .b = 0.86f, .a = 1.0f, .ao_lo = 0.72f, .ao_hi = 0.96f
			};
			mob_emit_bone_capsule_ex(out, &pad, &pd);
		}
		/* Paired lateral nostrils flush on muzzle sides */
		for (int ns = -1; ns <= 1; ns += 2) {
			float nx_k = (dna->species == CREATURE_SPECIES_COW) ? 0.56f
			           : ((dna->species == CREATURE_SPECIES_HORSE) ? 0.40f : 0.32f);
			float nx_off = (float)ns * sb_n->r1 * nx_k;
			float nr = sb_n->r1 * (dna->species == CREATURE_SPECIES_HORSE ? 0.18f : 0.13f);
			mob_emit_sphere(out, sb_n->tx + nx_off, sb_n->ty + sb_n->r1 * 0.04f, sb_n->tz + sb_n->r1 * 0.12f,
			                nr, MOB_BONE_SNOUT, MOB_MAT_GLOSS, 6u,
			                0.08f, 0.06f, 0.07f, 1.0f, 0.52f, 0.80f);
		}
	}

	/* 5. Breed-specific layered silhouettes:
	 *    - Horse: crest-rooted mane draping cleanly down the right neck + forelock + cascading tail
	 *    - Cow: slender hanging bovine tail stalk + dark tufted switch tassel
	 *    - Woolly breeds (lamb/sheep): woolly crown & neck ruff (volumetric fleece handles outer coat) */
	if (dna->species == CREATURE_SPECIES_HORSE) {
		const mob_bone_t *nb = &skel.bones[MOB_BONE_NECK];
		const mob_bone_t *hb = &skel.bones[MOB_BONE_HEAD];
		const mob_bone_t *tb = &skel.bones[MOB_BONE_TAIL];
		/* Solid sculpted dorsal mane crest volume backing the cutout mane cards (zero thin-card gaps) */
		{
			mob_sd_mesh_t mane_sd;
			mob_sd_init(&mane_sd);
			static const float crest_u[6] = { 0.85f, 0.55f, -0.35f, -0.65f, -0.35f, 0.55f };
			static const float crest_v[6] = { 0.00f, 0.90f,  0.90f,  0.00f, -0.90f, -0.90f };
			mob_sd_ring_t mc[7];
			for (int s = 0; s < 7; s++) {
				float frac = (float)s / 6.0f;
				float nr_f = mob_lerpf(nb->r0, nb->r1, frac);
				float my = mob_lerpf(nb->hy, nb->ty, frac);
				float mz = mob_lerpf(nb->hz, nb->tz, frac) + nr_f * 0.96f;
				float bulk = sinf(0.28f + frac * 2.55f);
				mc[s] = (mob_sd_ring_t){
					nr_f * 0.14f * bulk, my - nr_f * 0.14f, mz,
					nr_f * (0.28f + 0.16f * bulk), nr_f * (0.24f + 0.16f * bulk), 0.0f, mob_lerpf(0.24f, 0.86f, frac),
					MOB_UNGULATE_MANE, MOB_BONE_NECK, 0.72f, 0u,
					MOB_MAT_HAIR, MOB_PAL_SECONDARY, MOB_TILE_HAIR_LOCK, 0.90f,
					0.94f, 0.94f, 0.94f, 0.96f, 0.0f, 0.0f
				};
			}
			mob_sd_add_profile_loft(&mane_sd, mc, 7, 6, crest_u, crest_v, NULL,
			                        1.0f, 0.0f, 0.0f, 1, 1, 0.22f, 0.25f, NULL, NULL);
			for (uint32_t vi = 0; vi < mane_sd.vtx_count; vi++)
				mane_sd.vtx[vi].surf_flags |= MOB_SURF_ANISO_V;
			mob_sd_subdivide(&mane_sd, 1);
			mob_sd_emit_mesh(&mane_sd, out);
			mob_sd_free(&mane_sd);
		}
		/* 10 crest-rooted mane cards anchored strictly inside dorsal midline and draping along right neck */
		for (int mi = 0; mi < 10; mi++) {
			float frac = (float)mi / 9.0f;
			float nr_f = mob_lerpf(nb->r0, nb->r1, frac);
			float my = mob_lerpf(nb->hy, nb->ty, frac);
			float mz = mob_lerpf(nb->hz, nb->tz, frac) + nr_f * 0.94f;
			float mlen = nb->r0 * (0.88f + 0.34f * sinf(frac * 3.14159f));
			float jitter = ((mi & 1) ? 0.05f : -0.04f) * nb->r0;
			float pts[4][3] = {
				{ 0.0f,                     my - nr_f * 0.10f, mz - nr_f * 0.08f },
				{ nr_f * 0.34f + jitter,    my - mlen * 0.14f, mz + mlen * 0.06f },
				{ nr_f * 0.62f + jitter,    my - mlen * 0.28f, mz - mlen * 0.38f },
				{ nr_f * 0.58f + jitter,    my - mlen * 0.36f, mz - mlen * 0.86f }
			};
			float widths[4] = { nb->r0 * 0.44f, nb->r0 * 0.52f, nb->r0 * 0.46f, nb->r0 * 0.26f };
			mob_emit_card_strip(out, pts, widths, 4u, 0.16f,
			                    0.88f, -0.15f, 0.42f,
			                    MOB_UNGULATE_MANE, MOB_BONE_NECK, 0.78f,
			                    MOB_MAT_HAIR, MOB_PAL_SECONDARY,
			                    MOB_TILE_HAIR_CARD, (uint8_t)(MOB_SURF_CUTOUT | MOB_SURF_ANISO_V),
			                    0.95f, 0.95f, 0.95f, 0.64f, 0.96f);
		}
		/* Equine forelock between upright ears following sloped forehead */
		{
			float fpts[3][3] = {
				{ 0.0f, hb->hy + hb->r0 * 0.18f, hb->hz + hb->r0 * 0.76f },
				{ hb->r0 * 0.06f, mob_lerpf(hb->hy, hb->ty, 0.34f), mob_lerpf(hb->hz, hb->tz, 0.34f) + hb->r0 * 0.74f },
				{ hb->r0 * 0.10f, mob_lerpf(hb->hy, hb->ty, 0.62f), mob_lerpf(hb->hz, hb->tz, 0.62f) + hb->r0 * 0.50f }
			};
			float fwid[3] = { hb->r0 * 0.34f, hb->r0 * 0.38f, hb->r0 * 0.18f };
			mob_emit_card_strip(out, fpts, fwid, 3u, 0.14f,
			                    0.15f, 0.85f, 0.50f,
			                    MOB_BONE_HEAD, MOB_BONE_HEAD, 1.0f,
			                    MOB_MAT_HAIR, MOB_PAL_SECONDARY,
			                    MOB_TILE_HAIR_CARD, (uint8_t)(MOB_SURF_CUTOUT | MOB_SURF_ANISO_V),
			                    0.95f, 0.95f, 0.95f, 0.68f, 0.96f);
		}
		/* Solid sculpted equine tail plume core (full graceful arc visible in strict side profile) */
		{
			float dy = tb->ty - tb->hy, dz = tb->tz - tb->hz;
			float cpts[6][3], crads[6];
			for (int s = 0; s < 6; s++) {
				float t = (float)s / 5.0f;
				cpts[s][0] = tb->hx;
				cpts[s][1] = tb->hy + dy * (0.48f * sinf(t * 1.5708f) + 0.52f * t);
				cpts[s][2] = tb->hz + dz * (1.16f * t);
				crads[s]   = tb->r0 * (0.58f + 0.52f * sinf(t * 2.50f)) * (1.0f - 0.58f * t * t * t);
			}
			mob_emit_curved_strand(out, cpts, crads, 6u, 8u, 1.0f, 1.0f,
			                       MOB_UNGULATE_TAIL_TIP, MOB_BONE_TAIL, 0.85f,
			                       MOB_MAT_HAIR, MOB_PAL_SECONDARY, 0.90f, 0.90f, 0.90f, 0.56f, 0.94f);
		}
		/* 7 layered cascading horse tail cards draping around core */
		for (int ti = 0; ti < 7; ti++) {
			float ang = ((float)ti - 3.0f) * 0.36f;
			float dy = tb->ty - tb->hy, dz = tb->tz - tb->hz;
			float pts[5][3], widths[5];
			for (int s = 0; s < 5; s++) {
				float t = (float)s / 4.0f;
				pts[s][0] = tb->hx + sinf(ang) * tb->r0 * (0.35f + 1.15f * t);
				pts[s][1] = tb->hy + dy * (0.48f * sinf(t * 1.5708f) + 0.52f * t)
				          - tb->r0 * (0.24f + 0.16f * cosf(ang)) * sinf(t * 3.14159f);
				pts[s][2] = tb->hz + dz * t * 1.20f;
				widths[s] = mob_lerpf(tb->r0 * 0.92f, tb->r1 * 0.68f, t);
			}
			mob_emit_card_strip(out, pts, widths, 5u, 0.20f,
			                    sinf(ang), -cosf(ang), 0.15f,
			                    MOB_UNGULATE_TAIL_TIP, MOB_BONE_TAIL, 0.88f,
			                    MOB_MAT_HAIR, MOB_PAL_SECONDARY,
			                    MOB_TILE_HAIR_CARD, (uint8_t)(MOB_SURF_CUTOUT | MOB_SURF_ANISO_V),
			                    0.92f, 0.92f, 0.92f, 0.58f, 0.94f);
		}
	} else if (dna->species == CREATURE_SPECIES_COW) {
		const mob_bone_t *tb = &skel.bones[MOB_BONE_TAIL];
		float dy = tb->ty - tb->hy, dz = tb->tz - tb->hz;
		float spts[5][3], srads[5];
		for (int s = 0; s < 5; s++) {
			float t = (float)s / 4.0f;
			spts[s][0] = tb->hx;
			spts[s][1] = tb->hy + dy * (0.55f * t + 0.45f * sinf(t * 1.5708f));
			spts[s][2] = tb->hz + dz * (0.88f * t);
			srads[s]   = mob_lerpf(tb->r0 * 0.95f, tb->r1 * 0.68f, t);
		}
		mob_emit_curved_strand(out, spts, srads, 5u, 7u, 1.0f, 1.0f,
		                       MOB_BONE_TAIL, MOB_BONE_PELVIS, 0.84f,
		                       body_mat, MOB_PAL_PRIMARY, 0.96f, 0.96f, 0.96f, 0.62f, 0.94f);
		/* Dark tufted bovine switch tassel at tail tip */
		float tpts[4][3] = {
			{ spts[4][0], spts[4][1],                   spts[4][2] + tb->r1 * 0.35f },
			{ spts[4][0], spts[4][1] + dy * 0.08f,      spts[4][2] + dz * 0.12f },
			{ spts[4][0], spts[4][1] + dy * 0.12f,      spts[4][2] + dz * 0.28f },
			{ spts[4][0], spts[4][1] + dy * 0.10f,      spts[4][2] + dz * 0.44f }
		};
		float trads[4] = { tb->r1 * 0.78f, tb->r0 * 1.65f, tb->r0 * 1.42f, tb->r1 * 0.35f };
		mob_emit_curved_strand(out, tpts, trads, 4u, 7u, 1.0f, 1.0f,
		                       MOB_UNGULATE_TAIL_TIP, MOB_BONE_TAIL, 0.88f,
		                       MOB_MAT_HAIR, MOB_PAL_SECONDARY, 0.92f, 0.92f, 0.92f, 0.56f, 0.92f);
	} else {
		const mob_bone_t *tb = &skel.bones[MOB_BONE_TAIL];
		mob_capsule_desc_t td = {
			.bone_idx = MOB_BONE_TAIL, .bone_idx2 = MOB_BONE_PELVIS, .mat_id = body_mat,
			.pal_slot = (dna->pattern_type == CREATURE_PATTERN_BLAZE_SOCKS) ? MOB_PAL_SECONDARY : MOB_PAL_PRIMARY,
			.sides = 8u, .cap_scale = 0.72f, .scale_u = 1.0f, .scale_v = 1.0f,
			.puff_amp = wool_puff * 1.10f, .puff_phase = 3.1f, .joint_blend = 0.25f,
			.r = 1.0f, .g = 1.0f, .b = 1.0f, .a = 1.0f,
			.inner_r = 0.0f, .inner_g = 0.0f, .inner_b = 0.0f, .inner_mix = 0.0f,
			.ao_lo = 0.60f, .ao_hi = 0.96f
		};
		mob_emit_bone_capsule_ex(out, tb, &td);

		if (coat > 0.45f) {
			const mob_bone_t *hb = &skel.bones[MOB_BONE_HEAD];
			float hr = hb->r0;
			mob_bone_t crown = {
				.parent = MOB_BONE_HEAD,
				.hx = hb->hx, .hy = hb->hy + (hb->ty - hb->hy) * 0.04f, .hz = hb->hz + hr * 0.54f,
				.tx = hb->hx, .ty = hb->hy + (hb->ty - hb->hy) * 0.54f, .tz = hb->hz + hr * 0.44f,
				.r0 = hr * 0.62f, .r1 = hr * 0.48f
			};
			mob_capsule_desc_t cd = {
				.bone_idx = MOB_BONE_HEAD, .bone_idx2 = MOB_BONE_HEAD, .mat_id = MOB_MAT_WOOL,
				.pal_slot = MOB_PAL_PRIMARY,
				.sides = 8u, .cap_scale = 0.80f, .scale_u = 1.04f, .scale_v = 0.88f,
				.puff_amp = wool_puff * 1.10f, .puff_phase = 2.4f, .joint_blend = 0.0f,
				.r = 1.0f, .g = 1.0f, .b = 1.0f, .a = 1.0f,
				.inner_r = 0.0f, .inner_g = 0.0f, .inner_b = 0.0f, .inner_mix = 0.0f,
				.ao_lo = 0.76f, .ao_hi = 1.00f
			};
			mob_emit_bone_capsule_ex(out, &crown, &cd);

			const mob_bone_t *nb = &skel.bones[MOB_BONE_NECK];
			mob_bone_t ruff = {
				.parent = MOB_BONE_NECK,
				.hx = nb->hx, .hy = nb->hy - nb->r0 * 0.15f, .hz = nb->hz + nb->r0 * 0.05f,
				.tx = nb->hx, .ty = nb->hy + (nb->ty - nb->hy) * 0.52f, .tz = nb->hz + (nb->tz - nb->hz) * 0.48f,
				.r0 = nb->r0 * 1.18f, .r1 = nb->r0 * 1.02f
			};
			mob_capsule_desc_t rd = {
				.bone_idx = MOB_BONE_NECK, .bone_idx2 = MOB_BONE_CHEST, .mat_id = MOB_MAT_WOOL,
				.pal_slot = MOB_PAL_PRIMARY,
				.sides = 8u, .cap_scale = 0.78f, .scale_u = 1.08f, .scale_v = 1.00f,
				.puff_amp = wool_puff * 1.05f, .puff_phase = 4.1f, .joint_blend = 0.40f,
				.r = 1.0f, .g = 1.0f, .b = 1.0f, .a = 1.0f,
				.inner_r = 0.0f, .inner_g = 0.0f, .inner_b = 0.0f, .inner_mix = 0.0f,
				.ao_lo = 0.66f, .ao_hi = 1.00f
			};
			mob_emit_bone_capsule_ex(out, &ruff, &rd);
		}
	}

	mob_mesh3d_finalize(out, &skel);
	mob_mesh_apply_value_hierarchy(out, 0u, out->vtx_count, out->min_z, out->max_z);
	if (coat > 0.30f) {
		for (uint32_t i = 0; i < out->vtx_count; i++) {
			mob_vtx3d_t *v = &out->vtx[i];
			if (v->mat_id == MOB_MAT_WOOL && !(v->surf_flags & MOB_SURF_CUTOUT)) {
				uint8_t fw = 240u;
				if (v->bone_idx == MOB_BONE_HEAD || v->bone_idx == MOB_BONE_SNOUT ||
				    v->bone_idx == MOB_BONE_EAR_L || v->bone_idx == MOB_BONE_EAR_R)
					fw = 80u;
				else if (v->bone_idx >= MOB_BONE_LEG_FL_UP)
					fw = 120u;
				v->surf_flags |= MOB_SURF_FUR_SHELL;
				v->aux1 = fw;
			}
		}
	}
}

/* ============================================================================
 * PISCINE Archetype (fish, dolphin, shark — mobs.dsv)
 * ============================================================================ */

static inline void
mob_build_piscine_skel(const creature_dna_t *dna, const creature_state_t *st,
                       mob_skel3d_t *out)
{
	float age = mob_clampf(st ? st->age : 0.6f, 0.0f, 1.0f);
	float base_m = (dna->base_scale > 0.05f) ? dna->base_scale : 0.6f;
	/* Continuous 5-stage fish growth: fry (0.40x, larger head/eyes, shorter fins)
	 * -> prime adult (1.0x) -> trophy elder (1.08x, deeper body). */
	float baby   = 1.0f - mob_head_smoothstep(0.02f, 0.30f, age);
	float elder  = mob_head_smoothstep(0.74f, 1.00f, age);
	float growth = (mob_lerpf(0.40f, 1.00f, mob_head_smoothstep(0.0f, 0.56f, age)) + 0.08f * elder) * base_m;
	float fin_sc = mob_lerpf(0.68f, 1.06f, mob_head_smoothstep(0.05f, 0.65f, age));

	float body_l = (0.48f + dna->torso_length * 0.44f) * growth;
	float body_r = (0.10f + dna->arch.piscine.body_depth * 0.16f) * growth * (1.0f - 0.10f * baby + 0.10f * elder);
	float snout_l = (0.06f + dna->arch.piscine.snout_taper * 0.18f) * growth * (1.0f - 0.18f * baby);
	float tail_l = (0.14f + dna->arch.piscine.caudal_length * 0.24f) * growth * fin_sc;
	float dors_h = (0.07f + dna->arch.piscine.dorsal_fin * 0.24f) * growth * fin_sc;
	float pec_l  = (0.09f + dna->arch.piscine.pectoral_span * 0.22f) * growth * fin_sc;
	float cz     = body_r * 1.35f;

	out->count = MOB_PISCINE_BONE_COUNT;
	mob_bone_t *b = out->bones;

	/* Fusiform torso root -> head -> snout, and root -> tail1 -> tail2 -> caudal fork */
	b[MOB_FISH_BODY_MID] = (mob_bone_t){ -1, 0.0f, -body_l * 0.14f, cz,
	                                     0.0f,  body_l * 0.22f, cz, body_r * 0.92f, body_r };
	b[MOB_FISH_HEAD]     = (mob_bone_t){ MOB_FISH_BODY_MID, 0.0f, body_l * 0.22f, cz,
	                                     0.0f, body_l * 0.44f, cz - body_r * 0.04f,
	                                     body_r * (0.95f + 0.12f * baby), body_r * (0.56f + 0.10f * baby) };
	b[MOB_FISH_SNOUT]    = (mob_bone_t){ MOB_FISH_HEAD, 0.0f, body_l * 0.42f, cz - body_r * 0.04f,
	                                     0.0f, body_l * 0.42f + snout_l, cz - body_r * 0.08f, body_r * 0.52f, body_r * 0.18f };

	b[MOB_FISH_TAIL_1]   = (mob_bone_t){ MOB_FISH_BODY_MID, 0.0f, -body_l * 0.14f, cz,
	                                     0.0f, -body_l * 0.42f, cz, body_r * 0.88f, body_r * 0.46f };
	b[MOB_FISH_TAIL_2]   = (mob_bone_t){ MOB_FISH_TAIL_1, 0.0f, -body_l * 0.42f, cz,
	                                     0.0f, -body_l * 0.62f, cz, body_r * 0.44f, body_r * 0.18f };

	/* Forked caudal fin lobes */
	float ty2 = -body_l * 0.62f;
	b[MOB_FISH_CAUDAL_UP] = (mob_bone_t){ MOB_FISH_TAIL_2, 0.0f, ty2, cz,
	                                      0.0f, ty2 - tail_l * 0.90f, cz + tail_l * 0.68f,
	                                      body_r * 0.24f, body_r * 0.10f };
	b[MOB_FISH_CAUDAL_LO] = (mob_bone_t){ MOB_FISH_TAIL_2, 0.0f, ty2, cz,
	                                      0.0f, ty2 - tail_l * 0.84f, cz - tail_l * 0.60f,
	                                      body_r * 0.22f, body_r * 0.09f };

	/* Dorsal fin blade */
	b[MOB_FISH_DORSAL]   = (mob_bone_t){ MOB_FISH_BODY_MID, 0.0f, body_l * 0.08f, cz + body_r * 0.72f,
	                                     0.0f, -body_l * 0.18f, cz + body_r * 0.72f + dors_h,
	                                     body_r * 0.42f, body_r * 0.16f };

	/* Pectoral fins */
	float px = body_r * (0.42f + dna->shoulder_width * 0.26f);
	float py = body_l * 0.18f;
	float pz = cz - body_r * 0.28f;
	b[MOB_FISH_PEC_L]    = (mob_bone_t){ MOB_FISH_HEAD, -px, py, pz,
	                                     -px - pec_l * 0.86f, py - pec_l * 0.46f, pz - pec_l * 0.22f,
	                                     body_r * 0.24f, body_r * 0.10f };
	b[MOB_FISH_PEC_R]    = (mob_bone_t){ MOB_FISH_HEAD,  px, py, pz,
	                                      px + pec_l * 0.86f, py - pec_l * 0.46f, pz - pec_l * 0.22f,
	                                     body_r * 0.24f, body_r * 0.10f };

	/* Ventral / pelvic fin */
	b[MOB_FISH_PELVIC]   = (mob_bone_t){ MOB_FISH_TAIL_1, 0.0f, -body_l * 0.18f, cz - body_r * 0.68f,
	                                     0.0f, -body_l * 0.34f, cz - body_r * 0.68f - dors_h * 0.45f,
	                                     body_r * 0.22f, body_r * 0.09f };
}

static inline void
mob_build_piscine_mesh(const creature_dna_t *dna, const creature_state_t *st,
                       mob_mesh3d_t *out)
{
	mob_skel3d_t skel;
	mob_build_piscine_skel(dna, st, &skel);

	float age = mob_clampf(st ? st->age : 0.6f, 0.0f, 1.0f);
	/* Sleek glossy scales for bony fish; satin skin for dolphin/shark */
	uint8_t body_mat = (dna->arch.piscine.scale_gloss > 0.50f) ? MOB_MAT_GLOSS : MOB_MAT_SKIN;
	float width_scale = mob_lerpf(0.42f, 0.84f, dna->shoulder_width);
	float depth_scale = mob_lerpf(0.95f, 1.32f, dna->arch.piscine.body_depth);

	uint8_t body_tile = (body_mat == MOB_MAT_GLOSS) ? MOB_TILE_SCALES : MOB_TILE_COAT;

	out->vtx_count = 0;
	out->idx_count = 0;

	/* 1. Catmull-Clark Subdivided Fusiform Torpedo Body with smooth dorsal-to-ventral
	 *    countershading and scale/skin UVs */
	{
		mob_sd_mesh_t cage;
		mob_sd_init(&cage);

		const mob_bone_t *mid = &skel.bones[MOB_FISH_BODY_MID];
		const mob_bone_t *hd  = &skel.bones[MOB_FISH_HEAD];
		const mob_bone_t *snt = &skel.bones[MOB_FISH_SNOUT];
		const mob_bone_t *t1  = &skel.bones[MOB_FISH_TAIL_1];
		const mob_bone_t *t2  = &skel.bones[MOB_FISH_TAIL_2];

		uint8_t tail_pal = (dna->pattern_type == CREATURE_PATTERN_PATCHED ||
		                    dna->pattern_type == CREATURE_PATTERN_STRIPED)
		                 ? MOB_PAL_SECONDARY : MOB_PAL_VENTRAL_BASE;

		mob_sd_ring_t body[9] = {
			/* 0: Caudal peduncle tip */
			{ 0.0f, t2->ty, t2->tz,
			  t2->r1 * width_scale * 0.68f, 0.0f, t2->r1 * depth_scale * 0.86f, 0.00f,
			  MOB_FISH_TAIL_2, MOB_FISH_TAIL_2, 1.0f, 0u,
			  body_mat, tail_pal, body_tile, 2.2f, 1.0f, 1.0f, 1.0f, 0.94f, 0.0f, 0.0f },
			/* 1: Mid tail 2 */
			{ 0.0f, mob_lerpf(t2->ty, t2->hy, 0.55f), t2->hz,
			  mob_lerpf(t2->r1, t2->r0, 0.55f) * width_scale * 0.78f, 0.0f,
			  mob_lerpf(t2->r1, t2->r0, 0.55f) * depth_scale * 0.90f, 0.14f,
			  MOB_FISH_TAIL_2, MOB_FISH_TAIL_1, 0.72f, 0u,
			  body_mat, tail_pal, body_tile, 2.2f, 1.0f, 1.0f, 1.0f, 0.96f, 0.0f, 0.0f },
			/* 2: Tail 1 base */
			{ 0.0f, mob_lerpf(t1->ty, t1->hy, 0.48f), t1->hz,
			  mob_lerpf(t1->r1, t1->r0, 0.48f) * width_scale * 0.88f, 0.0f,
			  mob_lerpf(t1->r1, t1->r0, 0.48f) * depth_scale * 0.96f, 0.30f,
			  MOB_FISH_TAIL_1, MOB_FISH_BODY_MID, 0.72f, 0u,
			  body_mat, tail_pal, body_tile, 2.2f, 1.0f, 1.0f, 1.0f, 0.96f, 0.0f, 0.0f },
			/* 3: Mid-body aft */
			{ 0.0f, mid->hy, mid->hz,
			  mid->r0 * width_scale * 0.96f, 0.0f, mid->r0 * depth_scale * 1.02f, 0.45f,
			  MOB_FISH_BODY_MID, MOB_FISH_TAIL_1, 0.75f, 0u,
			  body_mat, MOB_PAL_VENTRAL_BASE, body_tile, 2.2f, 1.0f, 1.0f, 1.0f, 0.98f, 0.0f, 0.0f },
			/* 4: Deepest mid-body girth */
			{ 0.0f, mob_lerpf(mid->hy, mid->ty, 0.58f), mid->hz,
			  mob_lerpf(mid->r0, mid->r1, 0.58f) * width_scale * 1.04f, 0.0f,
			  mob_lerpf(mid->r0, mid->r1, 0.58f) * depth_scale * 1.06f, 0.60f,
			  MOB_FISH_BODY_MID, MOB_FISH_BODY_MID, 1.0f, 0u,
			  body_mat, MOB_PAL_VENTRAL_BASE, body_tile, 2.2f, 1.0f, 1.0f, 1.0f, 1.00f, 0.0f, 0.0f },
			/* 5: Gill / operculum crest */
			{ 0.0f, hd->hy, hd->hz,
			  hd->r0 * width_scale * 1.05f, 0.0f, hd->r0 * depth_scale * 0.98f, 0.74f,
			  MOB_FISH_HEAD, MOB_FISH_BODY_MID, 0.72f, 1u,
			  body_mat, MOB_PAL_VENTRAL_BASE, body_tile, 2.0f, 1.0f, 1.0f, 1.0f, 0.98f, 0.0f, 0.0f },
			/* 6: Orbital head region */
			{ 0.0f, mob_lerpf(hd->hy, hd->ty, 0.62f), mob_lerpf(hd->hz, hd->tz, 0.62f),
			  mob_lerpf(hd->r0, hd->r1, 0.62f) * width_scale * 0.98f, 0.0f,
			  mob_lerpf(hd->r0, hd->r1, 0.62f) * depth_scale * 0.92f, 0.85f,
			  MOB_FISH_HEAD, MOB_FISH_SNOUT, 0.78f, 0u,
			  body_mat, MOB_PAL_VENTRAL_BASE, MOB_TILE_COAT, 1.8f, 1.0f, 1.0f, 1.0f, 0.98f, 0.0f, 0.0f },
			/* 7: Snout taper */
			{ 0.0f, mob_lerpf(snt->hy, snt->ty, 0.52f), mob_lerpf(snt->hz, snt->tz, 0.52f),
			  mob_lerpf(snt->r0, snt->r1, 0.52f) * width_scale * 0.86f, 0.0f,
			  mob_lerpf(snt->r0, snt->r1, 0.52f) * depth_scale * 0.82f, 0.94f,
			  MOB_FISH_SNOUT, MOB_FISH_HEAD, 0.80f, 0u,
			  body_mat, MOB_PAL_VENTRAL_BASE, MOB_TILE_COAT, 1.8f, 1.0f, 1.0f, 1.0f, 0.96f, 0.0f, 0.0f },
			/* 8: Nose / lip tip */
			{ 0.0f, snt->ty, snt->tz,
			  snt->r1 * width_scale * 0.65f, 0.0f, snt->r1 * depth_scale * 0.66f, 1.00f,
			  MOB_FISH_SNOUT, MOB_FISH_SNOUT, 1.0f, 0u,
			  body_mat, MOB_PAL_VENTRAL_BASE, MOB_TILE_COAT, 1.8f, 1.0f, 1.0f, 1.0f, 0.94f, 0.0f, 0.0f }
		};
		mob_sd_add_loft8(&cage, body, 9, 1, 1, 1);

		mob_sd_subdivide(&cage, 2);
		mob_sd_emit_mesh(&cage, out);
		mob_sd_free(&cage);
	}

	/* 2. Crisp thin hydrodynamic fin membranes */
	static const uint8_t fin_bones[6] = {
		MOB_FISH_CAUDAL_UP, MOB_FISH_CAUDAL_LO, MOB_FISH_DORSAL,
		MOB_FISH_PELVIC, MOB_FISH_PEC_L, MOB_FISH_PEC_R
	};
	for (int fi = 0; fi < 6; fi++) {
		uint8_t i = fin_bones[fi];
		const mob_bone_t *bn = &skel.bones[i];
		uint8_t parent_b = (bn->parent >= 0 && bn->parent < skel.count) ? (uint8_t)bn->parent : i;
		int is_pec = (i == MOB_FISH_PEC_L || i == MOB_FISH_PEC_R);
		mob_capsule_desc_t d = {
			.bone_idx = i, .bone_idx2 = parent_b, .mat_id = MOB_MAT_SKIN,
			.pal_slot = MOB_PAL_SECONDARY,
			.sides = 6u, .cap_scale = is_pec ? 0.40f : 0.44f,
			.scale_u = is_pec ? 1.32f : 0.18f, .scale_v = is_pec ? 0.20f : 1.42f,
			.puff_amp = 0.0f, .puff_phase = 0.0f, .joint_blend = 0.18f,
			.r = 1.0f, .g = 1.0f, .b = 1.0f, .a = 1.0f,
			.inner_r = 0.0f, .inner_g = 0.0f, .inner_b = 0.0f, .inner_mix = 0.0f,
			.ao_lo = 0.72f, .ao_hi = 1.00f
		};
		mob_emit_bone_capsule_ex(out, bn, &d);
	}

	/* 3. Polar 3-zone glossy fish eyes (bigger proportionally on fry) */
	{
		const mob_bone_t *hb = &skel.bones[MOB_FISH_HEAD];
		float hr = hb->r0;
		float baby_eye = 1.0f + 0.28f * (1.0f - mob_head_smoothstep(0.02f, 0.35f, age));
		float eye_r = hr * 0.185f * baby_eye;
		float eye_x = hr * width_scale * 0.72f;
		float eye_y = mob_lerpf(hb->hy, hb->ty, 0.60f);
		float eye_z = hb->hz + hr * 0.20f;
		mob_emit_polar_eye(out, -eye_x, eye_y, eye_z, eye_r, 0xC89638FFu, MOB_FISH_HEAD,  0.95f);
		mob_emit_polar_eye(out,  eye_x, eye_y, eye_z, eye_r, 0xC89638FFu, MOB_FISH_HEAD, -0.95f);
	}

	mob_mesh3d_finalize(out, &skel);
}

/* ============================================================================
 * AVIAN Archetype (birds — mobs.dsv)
 * ============================================================================ */

static inline void
mob_build_avian_skel(const creature_dna_t *dna, const creature_state_t *st,
                     mob_skel3d_t *out)
{
	float age = mob_clampf(st ? st->age : 0.6f, 0.0f, 1.0f);
	float base_m = (dna->base_scale > 0.05f) ? dna->base_scale : 0.4f;
	/* Continuous 5-stage bird growth: chick (0.46x, oversized head, downy short wings/tail)
	 * -> adult (1.0x full wingspan & tail fan) -> elder (full crest & plumage). */
	float baby    = 1.0f - mob_head_smoothstep(0.02f, 0.30f, age);
	float elder   = mob_head_smoothstep(0.74f, 1.00f, age);
	float growth  = mob_lerpf(0.46f, 1.00f, mob_head_smoothstep(0.0f, 0.52f, age)) * base_m;
	float head_sc = mob_lerpf(1.42f, 1.00f, mob_head_smoothstep(0.0f, 0.50f, age));
	float wing_sc = mob_lerpf(0.58f, 1.02f, mob_head_smoothstep(0.05f, 0.55f, age));
	float tail_sc = mob_lerpf(0.45f, 1.05f, mob_head_smoothstep(0.05f, 0.58f, age));

	float leg_h   = (0.20f + dna->limb_length * 0.14f) * growth;
	float body_l  = (0.34f + dna->torso_length * 0.28f) * growth * (1.0f - 0.10f * baby);
	float chest_r = (0.14f + dna->arch.avian.breast_depth * 0.12f) * growth * (1.0f + 0.10f * baby + 0.05f * elder);
	float wing_l  = (0.32f + dna->arch.avian.wingspan * 0.56f) * growth * wing_sc;
	float tail_l  = (0.16f + dna->arch.avian.tail_fan * 0.34f) * growth * tail_sc;
	float head_r  = (0.085f + dna->head_scale * 0.065f) * growth * head_sc;
	float beak_l  = (0.055f + dna->arch.avian.beak_length * 0.145f) * growth * (0.72f + 0.28f * wing_sc + 0.08f * elder);

	float z_pel = leg_h + chest_r * 0.55f;
	float z_chs = z_pel + chest_r * 0.42f;

	out->count = MOB_AVIAN_BONE_COUNT;
	mob_bone_t *b = out->bones;

	b[MOB_BIRD_PELVIS] = (mob_bone_t){ -1, 0.0f, -body_l * 0.40f, z_pel,
	                                   0.0f,  0.0f, z_chs, chest_r * 0.78f, chest_r };
	b[MOB_BIRD_CHEST]  = (mob_bone_t){ MOB_BIRD_PELVIS, 0.0f, 0.0f, z_chs,
	                                   0.0f,  body_l * 0.42f, z_chs + chest_r * 0.32f,
	                                   chest_r, chest_r * 0.72f };

	float neck_l = (0.06f + dna->neck_length * 0.16f) * growth;
	float neck_y = body_l * 0.40f + neck_l * 0.42f;
	float neck_z = z_chs + chest_r * 0.32f + neck_l * 0.85f;
	b[MOB_BIRD_NECK]   = (mob_bone_t){ MOB_BIRD_CHEST, 0.0f, body_l * 0.38f, z_chs + chest_r * 0.28f,
	                                   0.0f, neck_y, neck_z, chest_r * 0.52f, head_r * 0.72f };
	b[MOB_BIRD_HEAD]   = (mob_bone_t){ MOB_BIRD_NECK, 0.0f, neck_y - head_r * 0.12f, neck_z,
	                                   0.0f, neck_y + head_r * 1.05f, neck_z + head_r * 0.08f,
	                                   head_r, head_r * 0.78f };
	b[MOB_BIRD_BEAK]   = (mob_bone_t){ MOB_BIRD_HEAD, 0.0f, neck_y + head_r * 0.92f, neck_z + head_r * 0.04f,
	                                   0.0f, neck_y + head_r * 0.92f + beak_l, neck_z - head_r * 0.10f,
	                                   head_r * 0.34f, head_r * 0.06f };

	b[MOB_BIRD_TAIL]   = (mob_bone_t){ MOB_BIRD_PELVIS, 0.0f, -body_l * 0.38f, z_pel,
	                                   0.0f, -body_l * 0.38f - tail_l, z_pel - tail_l * 0.20f,
	                                   chest_r * 0.50f, chest_r * 0.62f };

	/* Articulated outstretched bind-pose wings (inner + outer pinion) */
	float wx0 = chest_r * 0.72f;
	float wy0 = body_l * 0.18f;
	float wz0 = z_chs + chest_r * 0.24f;
	b[MOB_BIRD_WING_L_IN]  = (mob_bone_t){ MOB_BIRD_CHEST, -wx0, wy0, wz0,
	                                       -wx0 - wing_l * 0.48f, wy0 - wing_l * 0.08f, wz0 + wing_l * 0.05f,
	                                       chest_r * 0.42f, chest_r * 0.32f };
	b[MOB_BIRD_WING_L_OUT] = (mob_bone_t){ MOB_BIRD_WING_L_IN, -wx0 - wing_l * 0.48f, wy0 - wing_l * 0.08f, wz0 + wing_l * 0.05f,
	                                       -wx0 - wing_l, wy0 - wing_l * 0.24f, wz0 + wing_l * 0.02f,
	                                       chest_r * 0.30f, chest_r * 0.12f };
	b[MOB_BIRD_WING_R_IN]  = (mob_bone_t){ MOB_BIRD_CHEST,  wx0, wy0, wz0,
	                                        wx0 + wing_l * 0.48f, wy0 - wing_l * 0.08f, wz0 + wing_l * 0.05f,
	                                       chest_r * 0.42f, chest_r * 0.32f };
	b[MOB_BIRD_WING_R_OUT] = (mob_bone_t){ MOB_BIRD_WING_R_IN,  wx0 + wing_l * 0.48f, wy0 - wing_l * 0.08f, wz0 + wing_l * 0.05f,
	                                        wx0 + wing_l, wy0 - wing_l * 0.24f, wz0 + wing_l * 0.02f,
	                                       chest_r * 0.30f, chest_r * 0.12f };

	/* Slender legs + forward feet grounded cleanly at z = 0 */
	float lx = chest_r * 0.42f;
	float lr = chest_r * 0.14f;
	b[MOB_BIRD_LEG_L]  = (mob_bone_t){ MOB_BIRD_PELVIS, -lx, -body_l * 0.06f, z_pel - chest_r * 0.25f,
	                                   -lx, -body_l * 0.08f, lr * 1.4f, lr * 1.15f, lr * 0.78f };
	b[MOB_BIRD_FOOT_L] = (mob_bone_t){ MOB_BIRD_LEG_L, -lx, -body_l * 0.08f, lr * 1.4f,
	                                   -lx,  body_l * 0.14f, lr * 0.8f, lr * 0.90f, lr * 0.65f };
	b[MOB_BIRD_LEG_R]  = (mob_bone_t){ MOB_BIRD_PELVIS,  lx, -body_l * 0.06f, z_pel - chest_r * 0.25f,
	                                    lx, -body_l * 0.08f, lr * 1.4f, lr * 1.15f, lr * 0.78f };
	b[MOB_BIRD_FOOT_R] = (mob_bone_t){ MOB_BIRD_LEG_R,  lx, -body_l * 0.08f, lr * 1.4f,
	                                    lx,  body_l * 0.14f, lr * 0.8f, lr * 0.90f, lr * 0.65f };

	/* Optional crown crest / ear tufts (grows with age) */
	float cr_age = mob_head_smoothstep(0.15f, 0.55f, age) * (1.0f + 0.18f * elder);
	float cr_l = dna->arch.avian.crest_size * cr_age * head_r * 1.25f;
	float cr_r = (dna->arch.avian.crest_size * cr_age > 0.05f)
	           ? (head_r * 0.32f * dna->arch.avian.crest_size * cr_age) : 0.0f;
	b[MOB_BIRD_CREST]  = (mob_bone_t){ MOB_BIRD_HEAD, 0.0f, neck_y + head_r * 0.20f, neck_z + head_r * 0.72f,
	                                   0.0f, neck_y - cr_l * 0.65f, neck_z + head_r * 0.72f + cr_l * 0.85f,
	                                   cr_r, cr_r * 0.35f };
}

static inline void
mob_build_avian_mesh(const creature_dna_t *dna, const creature_state_t *st,
                     mob_mesh3d_t *out)
{
	mob_skel3d_t skel;
	mob_build_avian_skel(dna, st, &skel);
	float age = mob_clampf(st ? st->age : 0.6f, 0.0f, 1.0f);

	out->vtx_count = 0;
	out->idx_count = 0;

	/* 1. Catmull-Clark Subdivided Feathered Body (pelvis -> plump keel breast -> neck -> head)
	 *    plus creased sharp tapered beak */
	{
		mob_sd_mesh_t cage;
		mob_sd_init(&cage);

		const mob_bone_t *pel = &skel.bones[MOB_BIRD_PELVIS];
		const mob_bone_t *chs = &skel.bones[MOB_BIRD_CHEST];
		const mob_bone_t *nck = &skel.bones[MOB_BIRD_NECK];
		const mob_bone_t *hd  = &skel.bones[MOB_BIRD_HEAD];
		const mob_bone_t *bk  = &skel.bones[MOB_BIRD_BEAK];
		uint8_t hd_pal = (dna->pattern_type == CREATURE_PATTERN_PATCHED)
		               ? MOB_PAL_SECONDARY : MOB_PAL_VENTRAL_BASE;

		mob_sd_ring_t body[8] = {
			/* 0: Tail rump */
			{ 0.0f, pel->hy, pel->hz,
			  pel->r0 * 0.72f, pel->r0 * 0.80f, 0.0f, 0.00f,
			  MOB_BIRD_PELVIS, MOB_BIRD_PELVIS, 1.0f, 0u,
			  MOB_MAT_WOOL, MOB_PAL_VENTRAL_BASE, MOB_TILE_WOOL, 2.2f, 1.0f, 1.0f, 1.0f, 0.94f, 0.0f, 0.0f },
			/* 1: Pelvis */
			{ 0.0f, mob_lerpf(pel->hy, pel->ty, 0.55f), mob_lerpf(pel->hz, pel->tz, 0.55f),
			  pel->r1 * 0.92f, pel->r1 * 1.04f, 0.0f, 0.18f,
			  MOB_BIRD_PELVIS, MOB_BIRD_CHEST, 0.70f, 0u,
			  MOB_MAT_WOOL, MOB_PAL_VENTRAL_BASE, MOB_TILE_WOOL, 2.2f, 1.0f, 1.0f, 1.0f, 0.96f, 0.0f, 0.0f },
			/* 2: Plump keel breast */
			{ 0.0f, mob_lerpf(chs->hy, chs->ty, 0.45f), mob_lerpf(chs->hz, chs->tz, 0.45f),
			  chs->r0 * 0.98f, chs->r0 * 1.12f, 0.0f, 0.40f,
			  MOB_BIRD_CHEST, MOB_BIRD_PELVIS, 0.78f, 0u,
			  MOB_MAT_WOOL, MOB_PAL_VENTRAL_BASE, MOB_TILE_WOOL, 2.2f, 1.0f, 1.0f, 1.0f, 1.00f, -0.08f, 0.0f },
			/* 3: Upper chest / crop */
			{ 0.0f, chs->ty, chs->tz,
			  chs->r1 * 0.94f, chs->r1 * 1.02f, 0.0f, 0.58f,
			  MOB_BIRD_CHEST, MOB_BIRD_NECK, 0.72f, 0u,
			  MOB_MAT_WOOL, MOB_PAL_VENTRAL_BASE, MOB_TILE_WOOL, 2.2f, 1.0f, 1.0f, 1.0f, 0.98f, 0.0f, 0.0f },
			/* 4: Neck */
			{ 0.0f, mob_lerpf(nck->hy, nck->ty, 0.55f), mob_lerpf(nck->hz, nck->tz, 0.55f),
			  mob_lerpf(nck->r0, nck->r1, 0.55f) * 0.92f, mob_lerpf(nck->r0, nck->r1, 0.55f) * 0.96f, 0.0f, 0.72f,
			  MOB_BIRD_NECK, MOB_BIRD_HEAD, 0.68f, 0u,
			  MOB_MAT_WOOL, MOB_PAL_VENTRAL_BASE, MOB_TILE_WOOL, 2.0f, 1.0f, 1.0f, 1.0f, 0.96f, 0.0f, 0.0f },
			/* 5: Cranium rear */
			{ 0.0f, hd->hy + (hd->ty - hd->hy) * 0.16f, hd->hz + hd->r0 * 0.04f,
			  hd->r0 * 0.96f, hd->r0 * 0.98f, 0.0f, 0.84f,
			  MOB_BIRD_HEAD, MOB_BIRD_NECK, 0.85f, 0u,
			  MOB_MAT_WOOL, hd_pal, MOB_TILE_WOOL, 1.8f, 1.0f, 1.0f, 1.0f, 0.98f, 0.0f, 0.0f },
			/* 6: Orbital brow */
			{ 0.0f, mob_lerpf(hd->hy, hd->ty, 0.62f), mob_lerpf(hd->hz, hd->tz, 0.62f),
			  hd->r0 * 0.88f, hd->r0 * 0.90f, 0.0f, 0.93f,
			  MOB_BIRD_HEAD, MOB_BIRD_HEAD, 1.0f, 0u,
			  MOB_MAT_WOOL, hd_pal, MOB_TILE_WOOL, 1.8f, 1.0f, 1.0f, 1.0f, 0.98f, 0.0f, 0.0f },
			/* 7: Forehead / beak root */
			{ 0.0f, hd->ty, hd->tz,
			  hd->r1 * 0.72f, hd->r1 * 0.74f, 0.0f, 1.00f,
			  MOB_BIRD_HEAD, MOB_BIRD_HEAD, 1.0f, 0u,
			  MOB_MAT_WOOL, hd_pal, MOB_TILE_WOOL, 1.8f, 1.0f, 1.0f, 1.0f, 0.96f, 0.0f, 0.0f }
		};
		mob_sd_add_tube8(&cage, body, 8, 1.0f, 0.0f, 0.0f, 0.42f, 0.36f);

		/* Creased arched/hooked sharp avian beak */
		float hook_z = bk->r0 * ((dna->species == CREATURE_SPECIES_PARROT || dna->species == CREATURE_SPECIES_OWL) ? 0.52f
		                       : ((dna->species == CREATURE_SPECIES_WOODPECKER) ? 0.06f : 0.24f));
		mob_sd_ring_t beak[4] = {
			{ bk->hx, bk->hy, bk->hz,
			  bk->r0 * 0.84f, bk->r0 * 0.98f, 0.0f, 0.00f,
			  MOB_BIRD_BEAK, MOB_BIRD_HEAD, 0.85f, 1u,
			  MOB_MAT_GLOSS, MOB_PAL_TERTIARY, MOB_TILE_NONE, 1.0f, 1.0f, 0.90f, 0.68f, 0.94f, 0.0f, 0.0f },
			{ mob_lerpf(bk->hx, bk->tx, 0.42f), mob_lerpf(bk->hy, bk->ty, 0.42f), mob_lerpf(bk->hz, bk->tz, 0.42f) + hook_z * 0.14f,
			  mob_lerpf(bk->r0, bk->r1, 0.42f) * 0.78f, mob_lerpf(bk->r0, bk->r1, 0.42f) * 0.96f, 0.0f, 0.42f,
			  MOB_BIRD_BEAK, MOB_BIRD_BEAK, 1.0f, 1u,
			  MOB_MAT_GLOSS, MOB_PAL_TERTIARY, MOB_TILE_NONE, 1.0f, 1.0f, 0.90f, 0.68f, 0.96f, 0.0f, 0.0f },
			{ mob_lerpf(bk->hx, bk->tx, 0.80f), mob_lerpf(bk->hy, bk->ty, 0.80f), mob_lerpf(bk->hz, bk->tz, 0.80f) - hook_z * 0.22f,
			  mob_lerpf(bk->r0, bk->r1, 0.80f) * 0.64f, mob_lerpf(bk->r0, bk->r1, 0.80f) * 0.80f, 0.0f, 0.80f,
			  MOB_BIRD_BEAK, MOB_BIRD_BEAK, 1.0f, 2u,
			  MOB_MAT_GLOSS, MOB_PAL_TERTIARY, MOB_TILE_NONE, 1.0f, 0.96f, 0.86f, 0.62f, 0.97f, 0.0f, 0.0f },
			{ bk->tx, bk->ty + bk->r0 * 0.06f, bk->tz - hook_z,
			  bk->r1 * 0.45f, bk->r1 * 0.52f, 0.0f, 1.00f,
			  MOB_BIRD_BEAK, MOB_BIRD_BEAK, 1.0f, 2u,
			  MOB_MAT_GLOSS, MOB_PAL_TERTIARY, MOB_TILE_NONE, 1.0f, 0.90f, 0.80f, 0.56f, 0.98f, 0.0f, 0.0f }
		};
		mob_sd_add_tube8(&cage, beak, 4, 1.0f, 0.0f, 0.0f, 0.10f, 0.52f);

		mob_sd_subdivide(&cage, 2);
		mob_sd_emit_mesh(&cage, out);
		mob_sd_free(&cage);
	}

	/* 2. Slender talons/legs, crest, and base inner wings */
	static const uint8_t bird_parts[7] = {
		MOB_BIRD_WING_L_IN, MOB_BIRD_WING_R_IN,
		MOB_BIRD_LEG_L, MOB_BIRD_FOOT_L, MOB_BIRD_LEG_R, MOB_BIRD_FOOT_R,
		MOB_BIRD_CREST
	};
	for (int pi = 0; pi < 7; pi++) {
		uint8_t i = bird_parts[pi];
		const mob_bone_t *bn = &skel.bones[i];
		uint8_t parent_b = (bn->parent >= 0 && bn->parent < skel.count) ? (uint8_t)bn->parent : i;
		mob_capsule_desc_t d = {
			.bone_idx = i, .bone_idx2 = parent_b, .mat_id = MOB_MAT_WOOL,
			.pal_slot = MOB_PAL_VENTRAL_BASE,
			.sides = 7u, .cap_scale = 0.46f, .scale_u = 1.0f, .scale_v = 1.0f,
			.puff_amp = 0.0f, .puff_phase = 0.0f, .joint_blend = 0.20f,
			.r = 1.0f, .g = 1.0f, .b = 1.0f, .a = 1.0f,
			.inner_r = 1.0f, .inner_g = 1.0f, .inner_b = 1.0f, .inner_mix = 0.0f,
			.ao_lo = 0.64f, .ao_hi = 1.00f
		};
		if (i == MOB_BIRD_WING_L_IN || i == MOB_BIRD_WING_R_IN) {
			d.scale_u = 1.48f; d.scale_v = 0.24f; d.inner_mix = 0.25f;
		} else if (i == MOB_BIRD_LEG_L || i == MOB_BIRD_LEG_R ||
		           i == MOB_BIRD_FOOT_L || i == MOB_BIRD_FOOT_R) {
			d.mat_id = MOB_MAT_SKIN; d.pal_slot = MOB_PAL_BAKED;
			d.sides = 5u; d.cap_scale = 0.40f; d.joint_blend = 0.15f;
			d.r = 0.78f; d.g = 0.56f; d.b = 0.28f; d.ao_lo = 0.58f;
		} else if (i == MOB_BIRD_CREST) {
			d.pal_slot = MOB_PAL_SECONDARY; d.sides = 6u;
			d.scale_u = 0.48f; d.scale_v = 1.25f; d.joint_blend = 0.0f;
		}
		mob_emit_bone_capsule_ex(out, bn, &d);
	}

	/* 3. Phase 3: Layered alpha-cutout primary wing pinion feather cards (5 per outer wing) */
	for (int side = -1; side <= 1; side += 2) {
		uint8_t w_out = (side < 0) ? MOB_BIRD_WING_L_OUT : MOB_BIRD_WING_R_OUT;
		uint8_t w_in  = (side < 0) ? MOB_BIRD_WING_L_IN  : MOB_BIRD_WING_R_IN;
		const mob_bone_t *wb = &skel.bones[w_out];
		float dx = wb->tx - wb->hx, dy = wb->ty - wb->hy, dz = wb->tz - wb->hz;
		for (int f = 0; f < 5; f++) {
			float t_f = (float)f / 4.0f; /* 0 = leading longest primary, 4 = trailing secondary */
			float reach = 1.06f - 0.28f * t_f;
			float sweep_y = -wb->r0 * (0.18f + 1.35f * t_f);
			float z_step = wb->r0 * (0.04f - 0.06f * t_f);
			float pts[4][3] = {
				{ wb->hx + dx * (0.04f * t_f), wb->hy + sweep_y * 0.20f, wb->hz + z_step },
				{ wb->hx + dx * reach * 0.38f, wb->hy + dy * 0.38f + sweep_y * 0.48f, wb->hz + dz * 0.38f + wb->r0 * 0.08f + z_step },
				{ wb->hx + dx * reach * 0.72f, wb->hy + dy * 0.72f + sweep_y * 0.78f, wb->hz + dz * 0.72f + wb->r0 * 0.06f + z_step },
				{ wb->hx + dx * reach,         wb->hy + dy * reach + sweep_y,         wb->hz + dz * reach + z_step }
			};
			float w0 = wb->r0 * (1.15f - 0.12f * t_f);
			float widths[4] = { w0 * 0.85f, w0 * 1.05f, w0 * 0.90f, w0 * 0.40f };
			mob_emit_card_strip(out, pts, widths, 4u, 0.10f,
			                    0.0f, 0.15f, 0.98f,
			                    w_out, w_in, 0.90f,
			                    MOB_MAT_WOOL, MOB_PAL_SECONDARY,
			                    MOB_TILE_FEATHER, (uint8_t)(MOB_SURF_CUTOUT | MOB_SURF_ANISO_V),
			                    1.0f - 0.06f * t_f, 1.0f - 0.06f * t_f, 1.0f - 0.06f * t_f,
			                    0.68f, 0.98f);
		}
	}

	/* 4. Phase 3: Fanned 7-feather tail rectrix cards */
	{
		const mob_bone_t *tb = &skel.bones[MOB_BIRD_TAIL];
		float dy = tb->ty - tb->hy, dz = tb->tz - tb->hz;
		for (int f = -3; f <= 3; f++) {
			float fan = (float)f / 3.0f; /* -1..+1 */
			float reach = 1.0f - 0.10f * fabsf(fan);
			float z_step = (3.0f - fabsf((float)f)) * tb->r0 * 0.03f;
			float pts[3][3] = {
				{ tb->hx + fan * tb->r0 * 0.38f, tb->hy, tb->hz + z_step },
				{ tb->hx + fan * tb->r1 * 1.02f, tb->hy + dy * 0.52f * reach, tb->hz + dz * 0.52f * reach + z_step },
				{ tb->hx + fan * tb->r1 * 1.72f, tb->hy + dy * reach,         tb->hz + dz * reach + z_step }
			};
			float w0 = tb->r0 * 0.92f;
			float widths[3] = { w0 * 0.78f, w0 * 1.04f, w0 * 0.72f };
			mob_emit_card_strip(out, pts, widths, 3u, 0.08f,
			                    0.0f, 0.15f, 0.98f,
			                    MOB_BIRD_TAIL, MOB_BIRD_PELVIS, 0.92f,
			                    MOB_MAT_WOOL, MOB_PAL_SECONDARY,
			                    MOB_TILE_FEATHER, (uint8_t)(MOB_SURF_CUTOUT | MOB_SURF_ANISO_V),
			                    0.96f, 0.96f, 0.96f, 0.66f, 0.96f);
		}
	}

	/* 5. Hooded glossy bird eyes (no exposed white sclera ring) */
	{
		const mob_bone_t *hb = &skel.bones[MOB_BIRD_HEAD];
		uint8_t hd_pal = (dna->pattern_type == CREATURE_PATTERN_PATCHED)
		               ? MOB_PAL_SECONDARY : MOB_PAL_PRIMARY;
		float hr = hb->r0;
		float baby_eye = 1.0f + 0.22f * (1.0f - mob_head_smoothstep(0.02f, 0.35f, age));
		float eye_r = hr * 0.175f * baby_eye;
		float is_owl = (dna->species == CREATURE_SPECIES_OWL) ? 1.0f : 0.0f;
		float eye_x = hr * mob_lerpf(0.60f, 0.42f, is_owl);
		float eye_y = mob_lerpf(hb->hy, hb->ty, mob_lerpf(0.56f, 0.72f, is_owl));
		float eye_z = hb->hz + hr * 0.16f;
		float eyaw  = mob_lerpf(0.78f, 0.26f, is_owl);
		mob_emit_animal_eye(out, -eye_x, eye_y, eye_z, eye_r, 0xD89A28FFu, MOB_BIRD_HEAD,  eyaw, MOB_MAT_WOOL, hd_pal);
		mob_emit_animal_eye(out,  eye_x, eye_y, eye_z, eye_r, 0xD89A28FFu, MOB_BIRD_HEAD, -eyaw, MOB_MAT_WOOL, hd_pal);
	}

	mob_mesh3d_finalize(out, &skel);
	mob_mesh_apply_value_hierarchy(out, 0u, out->vtx_count, out->min_z, out->max_z);
	for (uint32_t i = 0; i < out->vtx_count; i++) {
		mob_vtx3d_t *v = &out->vtx[i];
		if (v->mat_id == MOB_MAT_WOOL && !(v->surf_flags & MOB_SURF_CUTOUT)) {
			v->surf_flags |= MOB_SURF_FUR_SHELL;
			v->aux1 = (v->bone_idx == MOB_BIRD_HEAD) ? 32u : 56u;
		}
	}
}

/* ============================================================================
 * BIPED Archetype (humans & humanoids — 21-bone articulated rig)
 * ============================================================================ */

static inline void
mob_build_biped_skel(const creature_dna_t *dna, const creature_state_t *st,
                     mob_skel3d_t *out)
{
	float age = mob_clampf(st ? st->age : 0.55f, 0.0f, 1.0f);
	float wt  = mob_clampf(st ? st->weight : 0.60f, 0.0f, 1.0f);
	float base_m = (dna->base_scale > 0.20f) ? dna->base_scale : 1.76f;

	/* Continuous 5-stage Skyrim grounded heroic allometry (baby -> child -> youth -> adult -> elder):
	 *   baby  (0.00..0.14): ~0.42*base_m, ~4.2 heads tall, round belly, large eyes
	 *   child (0.14..0.32): ~0.58..0.74*base_m, ~5.5 heads tall
	 *   youth (0.32..0.50): ~0.82..0.96*base_m, ~6.9 heads tall
	 *   adult (0.50..0.76): 1.00*base_m, ~7.7 heads tall, grounded Nordic shoulders & lean waist
	 *   elder (0.76..1.00): ~0.94*base_m, thoracic kyphosis hunch + forward head */
	float baby  = 1.0f - mob_head_smoothstep(0.02f, 0.28f, age);
	float adult = mob_head_smoothstep(0.08f, 0.52f, age);
	float elder = mob_head_smoothstep(0.74f, 1.00f, age);

	float growth     = mob_lerpf(0.42f, 1.00f, mob_head_smoothstep(0.0f, 0.52f, age))
	                 * (1.0f - 0.06f * elder) * base_m;
	float head_ratio = mob_lerpf(1.66f, 1.00f, mob_head_smoothstep(0.0f, 0.48f, age));
	float bulk       = (0.86f + 0.28f * wt);
	float v_taper    = mob_lerpf(0.20f, mob_clampf(dna->arch.biped.torso_v_taper, 0.0f, 1.0f), adult)
	                 * (1.0f - 0.16f * elder);

	float leg_frac = mob_lerpf(0.46f, 0.525f, dna->arch.biped.leg_length)
	               * mob_lerpf(0.82f, 1.00f, mob_head_smoothstep(0.0f, 0.42f, age));
	float arm_len  = growth * mob_lerpf(0.33f, 0.395f, dna->arch.biped.arm_length)
	               * (1.0f - 0.06f * baby);

	float kyph_y  = elder * 0.042f * growth; /* elder thoracic forward hunch */
	float z_ankle = growth * 0.056f;
	float z_knee  = growth * (leg_frac * 0.54f);
	float z_hip   = growth * leg_frac;
	float z_waist = z_hip + growth * 0.108f;
	float z_chest = z_waist + growth * (0.145f + dna->torso_length * 0.058f) * (1.0f - 0.05f * elder);
	float z_shld  = z_chest + growth * 0.034f;
	float z_neck  = z_shld + growth * (0.042f + dna->neck_length * 0.024f) * (1.0f - 0.18f * baby);

	float hip_r   = growth * (0.070f + dna->hip_width * 0.028f) * bulk * (1.0f + 0.08f * baby);
	float waist_r = hip_r * mob_lerpf(0.90f, 0.76f, v_taper) * (1.0f + 0.18f * baby + 0.06f * elder);
	float chest_r = growth * (0.076f + dna->chest_depth * 0.032f) * bulk * (1.0f - 0.06f * elder);
	float shld_x  = growth * (0.090f + dna->shoulder_width * 0.038f + v_taper * 0.016f)
	              * mob_lerpf(0.76f, 1.00f, adult) * (1.0f - 0.08f * elder);
	float hip_x   = growth * (0.054f + dna->hip_width * 0.022f);
	/* ~7.7 heads tall for grounded Skyrim heroic silhouette */
	float head_r  = growth * (0.052f + dna->head_scale * 0.018f) * head_ratio;
	float neck_r  = head_r * (0.48f + 0.08f * baby);
	float leg_r   = growth * (0.041f + dna->joint_thickness * 0.017f) * bulk * (1.0f + 0.10f * baby);
	float arm_r   = growth * (0.027f + dna->joint_thickness * 0.013f) * bulk * (1.0f + 0.12f * baby);

	out->count = MOB_BIPED_BONE_COUNT;
	mob_bone_t *b = out->bones;

	/* Vertical spine chain: Pelvis -> SpineLo -> Chest -> Neck -> Head */
	b[MOB_BIPED_PELVIS]   = (mob_bone_t){ -1, 0.0f, 0.0f, z_hip - hip_r * 0.30f,
	                                      0.0f, 0.0f, z_waist, hip_r, waist_r };
	b[MOB_BIPED_SPINE_LO] = (mob_bone_t){ MOB_BIPED_PELVIS, 0.0f, 0.0f, z_waist,
	                                      0.0f, 0.01f * growth + kyph_y * 0.45f, z_chest, waist_r, chest_r };
	b[MOB_BIPED_CHEST]    = (mob_bone_t){ MOB_BIPED_SPINE_LO, 0.0f, 0.01f * growth + kyph_y * 0.45f, z_chest,
	                                      0.0f, kyph_y * 0.85f, z_shld, chest_r, chest_r * 0.84f };
	b[MOB_BIPED_NECK]     = (mob_bone_t){ MOB_BIPED_CHEST, 0.0f, -0.006f * growth + kyph_y * 0.80f, z_shld - 0.01f * growth,
	                                      0.0f, -0.002f * growth + kyph_y * 1.15f, z_neck, neck_r * 1.16f, neck_r * 1.08f };
	b[MOB_BIPED_HEAD]     = (mob_bone_t){ MOB_BIPED_NECK, 0.0f, -0.002f * growth + kyph_y * 1.15f, z_neck,
	                                      0.0f, 0.004f * growth + kyph_y * 1.30f, z_neck + head_r * 1.65f, head_r * 0.92f, head_r * 0.86f };

	/* Hair volume / hood / helm cap */
	float hair_r = (dna->arch.biped.hair_style > 0u || dna->arch.biped.headgear > 0u)
	             ? (head_r * (dna->arch.biped.headgear == 2u ? 1.12f : 1.06f)) : 0.0f;
	float hair_drop = (dna->arch.biped.hair_style == 2u)
	                ? (head_r * (0.95f + dna->arch.biped.hair_length * 0.90f))
	                : (head_r * 0.35f);
	b[MOB_BIPED_HAIR] = (mob_bone_t){ MOB_BIPED_HEAD,
	                                  0.0f, -head_r * 0.16f + kyph_y * 1.25f, z_neck + head_r * 1.68f,
	                                  0.0f, -head_r * 0.34f + kyph_y * 1.25f, z_neck + head_r * 1.55f - hair_drop,
	                                  hair_r * 0.92f, hair_r * 0.84f };

	/* Left & Right clavicles -> upper arm -> forearm -> hand (sloped trapezius + natural straight relaxed hang) */
	float elbow_z = z_shld - arm_len * 0.50f;
	float wrist_z = z_shld - arm_len * 0.95f;
	float hand_z  = z_shld - arm_len * 1.11f;
	float elbow_x = shld_x - arm_r * 0.04f;
	float wrist_x = shld_x + arm_r * 0.05f;

	b[MOB_BIPED_CLAVICLE_L] = (mob_bone_t){ MOB_BIPED_CHEST, -shld_x * 0.24f, kyph_y * 0.65f, z_shld - 0.012f * growth,
	                                        -shld_x, kyph_y * 0.65f, z_shld - 0.050f * growth, arm_r * 1.16f, arm_r * 1.04f };
	b[MOB_BIPED_ARM_L_UP]   = (mob_bone_t){ MOB_BIPED_CLAVICLE_L, -shld_x, kyph_y * 0.65f, z_shld - 0.050f * growth,
	                                        -elbow_x, -0.016f * growth + kyph_y * 0.4f, elbow_z, arm_r * 1.04f, arm_r * 0.84f };
	b[MOB_BIPED_ARM_L_LO]   = (mob_bone_t){ MOB_BIPED_ARM_L_UP, -elbow_x, -0.016f * growth + kyph_y * 0.4f, elbow_z,
	                                        -wrist_x,  0.022f * growth + kyph_y * 0.3f, wrist_z, arm_r * 0.84f, arm_r * 0.62f };
	b[MOB_BIPED_HAND_L]     = (mob_bone_t){ MOB_BIPED_ARM_L_LO, -wrist_x,  0.022f * growth + kyph_y * 0.3f, wrist_z,
	                                        -wrist_x,  0.030f * growth + kyph_y * 0.3f, hand_z, arm_r * 0.66f, arm_r * 0.48f };

	b[MOB_BIPED_CLAVICLE_R] = (mob_bone_t){ MOB_BIPED_CHEST,  shld_x * 0.24f, kyph_y * 0.65f, z_shld - 0.012f * growth,
	                                         shld_x, kyph_y * 0.65f, z_shld - 0.050f * growth, arm_r * 1.16f, arm_r * 1.04f };
	b[MOB_BIPED_ARM_R_UP]   = (mob_bone_t){ MOB_BIPED_CLAVICLE_R,  shld_x, kyph_y * 0.65f, z_shld - 0.050f * growth,
	                                         elbow_x, -0.016f * growth + kyph_y * 0.4f, elbow_z, arm_r * 1.04f, arm_r * 0.84f };
	b[MOB_BIPED_ARM_R_LO]   = (mob_bone_t){ MOB_BIPED_ARM_R_UP,  elbow_x, -0.016f * growth + kyph_y * 0.4f, elbow_z,
	                                         wrist_x,  0.022f * growth + kyph_y * 0.3f, wrist_z, arm_r * 0.84f, arm_r * 0.62f };
	b[MOB_BIPED_HAND_R]     = (mob_bone_t){ MOB_BIPED_ARM_R_LO,  wrist_x,  0.022f * growth + kyph_y * 0.3f, wrist_z,
	                                         wrist_x,  0.030f * growth + kyph_y * 0.3f, hand_z, arm_r * 0.66f, arm_r * 0.48f };

	/* Left & Right legs -> forward-pointing boots/feet */
	float foot_len = growth * 0.122f;
	float foot_r   = leg_r * 0.68f;
	b[MOB_BIPED_LEG_L_UP] = (mob_bone_t){ MOB_BIPED_PELVIS, -hip_x, 0.0f, z_hip,
	                                      -hip_x, 0.012f * growth, z_knee, leg_r * 1.30f, leg_r * 0.88f };
	b[MOB_BIPED_LEG_L_LO] = (mob_bone_t){ MOB_BIPED_LEG_L_UP, -hip_x, 0.012f * growth, z_knee,
	                                      -hip_x, -0.006f * growth, z_ankle, leg_r * 0.88f, leg_r * 0.60f };
	b[MOB_BIPED_FOOT_L]   = (mob_bone_t){ MOB_BIPED_LEG_L_LO, -hip_x, -0.018f * growth, foot_r * 0.82f,
	                                      -hip_x, foot_len, foot_r * 0.68f, foot_r * 0.92f, foot_r * 0.72f };

	b[MOB_BIPED_LEG_R_UP] = (mob_bone_t){ MOB_BIPED_PELVIS,  hip_x, 0.0f, z_hip,
	                                       hip_x, 0.012f * growth, z_knee, leg_r * 1.30f, leg_r * 0.88f };
	b[MOB_BIPED_LEG_R_LO] = (mob_bone_t){ MOB_BIPED_LEG_R_UP,  hip_x, 0.012f * growth, z_knee,
	                                       hip_x, -0.006f * growth, z_ankle, leg_r * 0.88f, leg_r * 0.60f };
	b[MOB_BIPED_FOOT_R]   = (mob_bone_t){ MOB_BIPED_LEG_R_LO,  hip_x, -0.018f * growth, foot_r * 0.82f,
	                                       hip_x, foot_len, foot_r * 0.68f, foot_r * 0.92f, foot_r * 0.72f };

	/* Optional back cloak / cape (radius 0 when cloak_len == 0) */
	float cloak_drop = (dna->arch.biped.cloak_len == 2u) ? (growth * 0.58f)
	                 : ((dna->arch.biped.cloak_len == 1u) ? (growth * 0.34f) : 0.0f);
	float cloak_r    = (dna->arch.biped.cloak_len > 0u) ? (shld_x * 0.88f) : 0.0f;
	b[MOB_BIPED_CLOAK] = (mob_bone_t){ MOB_BIPED_CHEST,
	                                   0.0f, -chest_r * 0.92f + kyph_y * 0.5f, z_shld - 0.01f * growth,
	                                   0.0f, -chest_r * 1.38f + kyph_y * 0.2f, z_shld - 0.01f * growth - cloak_drop,
	                                   cloak_r * 0.82f, cloak_r * 1.05f };

	/* Secondary spring bones: 3-stage cloak chain, trailing back hair, and beard */
	float cl_y0 = b[MOB_BIPED_CLOAK].hy, cl_y1 = b[MOB_BIPED_CLOAK].ty;
	float cl_z0 = b[MOB_BIPED_CLOAK].hz, cl_z1 = b[MOB_BIPED_CLOAK].tz;
	b[MOB_BIPED_CLOAK_MID] = (mob_bone_t){ MOB_BIPED_CLOAK,
	                                       0.0f, mob_lerpf(cl_y0, cl_y1, 0.36f), mob_lerpf(cl_z0, cl_z1, 0.36f),
	                                       0.0f, mob_lerpf(cl_y0, cl_y1, 0.72f), mob_lerpf(cl_z0, cl_z1, 0.72f),
	                                       cloak_r * 0.92f, cloak_r * 1.00f };
	b[MOB_BIPED_CLOAK_HEM] = (mob_bone_t){ MOB_BIPED_CLOAK_MID,
	                                       0.0f, mob_lerpf(cl_y0, cl_y1, 0.72f), mob_lerpf(cl_z0, cl_z1, 0.72f),
	                                       0.0f, cl_y1, cl_z1,
	                                       cloak_r * 1.00f, cloak_r * 1.08f };

	float hb_hz = mob_lerpf(b[MOB_BIPED_HEAD].hz, b[MOB_BIPED_HEAD].tz, 0.50f);
	float hb_hy = mob_lerpf(b[MOB_BIPED_HEAD].hy, b[MOB_BIPED_HEAD].ty, 0.50f);
	float hr_ref = b[MOB_BIPED_HEAD].r0;
	b[MOB_BIPED_HAIR_BACK] = (mob_bone_t){ MOB_BIPED_HAIR,
	                                       0.0f, hb_hy - hr_ref * 0.78f, hb_hz + hr_ref * 0.42f,
	                                       0.0f, hb_hy - hr_ref * 1.10f, hb_hz - hr_ref * 1.45f,
	                                       hr_ref * 0.45f, hr_ref * 0.28f };
	b[MOB_BIPED_BEARD]     = (mob_bone_t){ MOB_BIPED_HEAD,
	                                       0.0f, hb_hy + hr_ref * 0.72f, hb_hz - hr_ref * 0.52f,
	                                       0.0f, hb_hy + hr_ref * 0.76f, hb_hz - hr_ref * 1.50f,
	                                       hr_ref * 0.30f, hr_ref * 0.16f };
}

/* Bone-swap callback for mob_sd_mirror_x() mapping right <-> left biped limbs. */
static inline uint8_t
mob_biped_mirror_bone(uint8_t b)
{
	switch (b) {
	case MOB_BIPED_CLAVICLE_R: return MOB_BIPED_CLAVICLE_L;
	case MOB_BIPED_CLAVICLE_L: return MOB_BIPED_CLAVICLE_R;
	case MOB_BIPED_ARM_R_UP:   return MOB_BIPED_ARM_L_UP;
	case MOB_BIPED_ARM_L_UP:   return MOB_BIPED_ARM_R_UP;
	case MOB_BIPED_ARM_R_LO:   return MOB_BIPED_ARM_L_LO;
	case MOB_BIPED_ARM_L_LO:   return MOB_BIPED_ARM_R_LO;
	case MOB_BIPED_HAND_R:     return MOB_BIPED_HAND_L;
	case MOB_BIPED_HAND_L:     return MOB_BIPED_HAND_R;
	case MOB_BIPED_LEG_R_UP:   return MOB_BIPED_LEG_L_UP;
	case MOB_BIPED_LEG_L_UP:   return MOB_BIPED_LEG_R_UP;
	case MOB_BIPED_LEG_R_LO:   return MOB_BIPED_LEG_L_LO;
	case MOB_BIPED_LEG_L_LO:   return MOB_BIPED_LEG_R_LO;
	case MOB_BIPED_FOOT_R:     return MOB_BIPED_FOOT_L;
	case MOB_BIPED_FOOT_L:     return MOB_BIPED_FOOT_R;
	default:                   return b;
	}
}

/* Helper: emit a single sculpted wrought-iron lantern hanging from hand socket. */
static inline void
mob_emit_sculpted_lantern(mob_sd_mesh_t *pm, float lx, float ly, float lz,
                          float s, uint8_t hand_bone)
{
	/* Stepped dome hood + warm amber glass core + beveled base in one clean 6-sided loft */
	static const float hex_u[6] = { 1.0f, 0.5f, -0.5f, -1.0f, -0.5f, 0.5f };
	static const float hex_v[6] = { 0.0f, 0.866f, 0.866f, 0.0f, -0.866f, -0.866f };
	static const uint8_t cr_hex[6] = { 2u, 2u, 2u, 2u, 2u, 2u };
	mob_sd_ring_t lan[7] = {
		/* Base foot */
		{ lx, ly, lz - 0.255f * s, 0.056f * s, 0.056f * s, 0.0f, 0.00f,
		  hand_bone, hand_bone, 1.0f, 2u, MOB_MAT_METAL, MOB_PAL_BAKED, MOB_TILE_TRIM_ARMOR,
		  1.0f, 0.28f, 0.28f, 0.30f, 0.78f, 0.0f, 0.0f },
		{ lx, ly, lz - 0.228f * s, 0.048f * s, 0.048f * s, 0.0f, 0.14f,
		  hand_bone, hand_bone, 1.0f, 2u, MOB_MAT_GLOSS, MOB_PAL_BAKED, MOB_TILE_NONE,
		  1.0f, 1.00f, 0.84f, 0.38f, 1.00f, 0.0f, 0.0f },
		/* Amber glass core */
		{ lx, ly, lz - 0.165f * s, 0.046f * s, 0.046f * s, 0.0f, 0.45f,
		  hand_bone, hand_bone, 1.0f, 0u, MOB_MAT_GLOSS, MOB_PAL_BAKED, MOB_TILE_NONE,
		  1.0f, 1.00f, 0.88f, 0.44f, 1.00f, 0.0f, 0.0f },
		{ lx, ly, lz - 0.102f * s, 0.044f * s, 0.044f * s, 0.0f, 0.72f,
		  hand_bone, hand_bone, 1.0f, 2u, MOB_MAT_METAL, MOB_PAL_BAKED, MOB_TILE_TRIM_ARMOR,
		  1.0f, 0.30f, 0.30f, 0.32f, 0.88f, 0.0f, 0.0f },
		/* Chimney hood */
		{ lx, ly, lz - 0.088f * s, 0.054f * s, 0.054f * s, 0.0f, 0.80f,
		  hand_bone, hand_bone, 1.0f, 2u, MOB_MAT_METAL, MOB_PAL_BAKED, MOB_TILE_TRIM_ARMOR,
		  1.0f, 0.30f, 0.30f, 0.32f, 0.90f, 0.0f, 0.0f },
		{ lx, ly, lz - 0.052f * s, 0.026f * s, 0.026f * s, 0.0f, 0.92f,
		  hand_bone, hand_bone, 1.0f, 1u, MOB_MAT_METAL, MOB_PAL_BAKED, MOB_TILE_TRIM_ARMOR,
		  1.0f, 0.34f, 0.34f, 0.36f, 0.94f, 0.0f, 0.0f },
		{ lx, ly, lz - 0.025f * s, 0.012f * s, 0.012f * s, 0.0f, 1.00f,
		  hand_bone, hand_bone, 1.0f, 2u, MOB_MAT_METAL, MOB_PAL_BAKED, MOB_TILE_TRIM_ARMOR,
		  1.0f, 0.36f, 0.36f, 0.38f, 0.96f, 0.0f, 0.0f }
	};
	mob_sd_add_profile_loft(pm, lan, 7, 6, hex_u, hex_v, cr_hex,
	                        1.0f, 0.0f, 0.0f, 1, 1, 0.12f, 0.25f, NULL, NULL);
}

/* Phase 4 (Skyrim Sculpted): Emit watertight single-mesh sculpted Nordic weapons,
 * curved beveled heater shield, recurve bow, bearded battleaxe, crystal staff,
 * feathered quiver, backpack, and wrought-iron lantern. */
static inline void
mob_emit_biped_props(mob_mesh3d_t *out, const mob_skel3d_t *skel,
                     uint8_t weapon_r, uint8_t weapon_l, float scale_m)
{
	if (!out || !skel || (weapon_r == 0u && weapon_l == 0u)) return;
	float s = mob_clampf(scale_m / 1.76f, 0.45f, 1.35f);
	mob_sd_mesh_t pm;
	mob_sd_init(&pm);

	const mob_bone_t *hr = &skel->bones[MOB_BIPED_HAND_R];
	const mob_bone_t *hl = &skel->bones[MOB_BIPED_HAND_L];
	const mob_bone_t *al = &skel->bones[MOB_BIPED_ARM_L_LO];
	const mob_bone_t *ch = &skel->bones[MOB_BIPED_CHEST];

	float gx = hr->tx, gy = hr->ty, gz = hr->tz;

	/* Right-hand held weapon (weapon_r) */
	if (weapon_r == 1u) {
		/* Nordic Steel Longsword held at heroic 34-deg elevated 3/4 guard so fullered blade gleams in front view */
		static const float dmd_u[6] = { 0.0f,  0.85f,  1.0f,  0.0f, -1.0f, -0.85f };
		static const float dmd_v[6] = { 1.0f,  0.42f,  0.0f, -1.0f,  0.0f,  0.42f };
		static const float blade_u[6] = {  0.00f,  0.58f,  0.58f,  0.00f, -0.58f, -0.58f };
		static const float blade_v[6] = {  1.00f,  0.34f, -0.34f, -1.00f, -0.34f,  0.34f };
		static const uint8_t cr_blade[6] = { 3u, 1u, 1u, 3u, 1u, 1u };
		/* Sword axis T = normalize(0.28, 0.62, 0.733); crossguard axis G = normalize(-0.68, -0.40, 0.614) */
		const float tx = 0.28f, ty = 0.62f, tz = 0.733f;
		const float qx = -0.68f, qy = -0.40f, qz = 0.614f;

		mob_sd_ring_t hilt[6];
		static const float h_l[6]  = { -0.150f, -0.120f, -0.095f, -0.010f, 0.070f, 0.090f };
		static const float h_ru[6] = {  0.016f,  0.025f,  0.014f,  0.015f, 0.017f, 0.019f };
		static const float h_rv[6] = {  0.016f,  0.027f,  0.018f,  0.020f, 0.024f, 0.028f };
		for (int i = 0; i < 6; i++) {
			int is_leather = (i == 2 || i == 3);
			hilt[i] = (mob_sd_ring_t){
				gx + tx * h_l[i] * s, gy + ty * h_l[i] * s, gz + tz * h_l[i] * s,
				h_ru[i] * s, h_rv[i] * s, 0.0f, (float)i / 5.0f,
				MOB_BIPED_HAND_R, MOB_BIPED_HAND_R, 1.0f, (i == 3) ? 0u : 2u,
				is_leather ? MOB_MAT_LEATHER : MOB_MAT_METAL, MOB_PAL_BAKED,
				is_leather ? MOB_TILE_LEATHER : MOB_TILE_METAL, is_leather ? 1.5f : 1.0f,
				is_leather ? 0.31f : 0.76f, is_leather ? 0.21f : 0.66f, is_leather ? 0.14f : 0.42f,
				0.94f, 0.0f, 0.0f
			};
		}
		mob_sd_add_profile_loft(&pm, hilt, 6, 6, dmd_u, dmd_v, NULL,
		                        0.76f, -0.42f, 0.30f, 1, 1, 0.35f, 0.10f, NULL, NULL);

		/* Swept Nordic arched crossguard */
		mob_sd_ring_t guard[5];
		static const float g_s[5] = { -0.125f, -0.062f, 0.000f, 0.062f, 0.125f };
		static const float g_f[5] = {  0.108f,  0.092f, 0.084f, 0.092f, 0.108f };
		static const float g_r[5] = {  0.014f,  0.016f, 0.023f, 0.016f, 0.014f };
		for (int i = 0; i < 5; i++) {
			guard[i] = (mob_sd_ring_t){
				gx + (tx * g_f[i] + qx * g_s[i]) * s,
				gy + (ty * g_f[i] + qy * g_s[i]) * s,
				gz + (tz * g_f[i] + qz * g_s[i]) * s,
				g_r[i] * s, g_r[i] * s, 0.0f, (float)i / 4.0f,
				MOB_BIPED_HAND_R, MOB_BIPED_HAND_R, 1.0f, (i == 0 || i == 4) ? 2u : 0u,
				MOB_MAT_METAL, MOB_PAL_BAKED, MOB_TILE_METAL, 1.0f,
				0.78f, 0.70f, 0.48f, 0.96f, 0.0f, 0.0f
			};
		}
		mob_sd_add_profile_loft(&pm, guard, 5, 6, dmd_u, dmd_v, NULL,
		                        tx, ty, tz, 1, 1, 0.25f, 0.25f, NULL, NULL);

		/* Tapered diamond-section forged Nordic steel blade angled 40-deg so flat gleams toward camera */
		mob_sd_ring_t blade[6];
		static const float b_l[6]  = { 0.086f, 0.250f, 0.500f, 0.740f, 0.875f, 0.955f };
		static const float b_ru[6] = { 0.012f, 0.010f, 0.009f, 0.0075f, 0.0050f, 0.0020f };
		static const float b_rv[6] = { 0.042f, 0.039f, 0.034f, 0.027f, 0.015f, 0.003f };
		for (int i = 0; i < 6; i++) {
			blade[i] = (mob_sd_ring_t){
				gx + tx * b_l[i] * s, gy + ty * b_l[i] * s, gz + tz * b_l[i] * s,
				b_ru[i] * s, b_rv[i] * s, 0.0f, (float)i / 5.0f,
				MOB_BIPED_HAND_R, MOB_BIPED_HAND_R, 1.0f, (i == 0) ? 2u : (i == 5 ? 3u : 0u),
				MOB_MAT_METAL, MOB_PAL_BAKED, MOB_TILE_METAL, 1.6f,
				0.84f + 0.02f * (float)i, 0.87f + 0.02f * (float)i, 0.92f + 0.015f * (float)i,
				0.96f, 0.0f, 0.0f
			};
		}
		mob_sd_add_profile_loft(&pm, blade, 6, 6, blade_u, blade_v, cr_blade,
		                        0.72f, -0.45f, 0.34f, 1, 1, 0.05f, 0.45f, NULL, NULL);
	} else if (weapon_r == 2u) {
		/* Nordic Arcane Staff: gnarled ashwood shaft + iron bands + 3-prong claw + faceted soul gem */
		mob_sd_ring_t shaft[7] = {
			{ gx + 0.02f * s, gy + 0.055f * s, gz - 0.64f * s, 0.017f * s, 0.017f * s, 0.0f, 0.00f,
			  MOB_BIPED_HAND_R, MOB_BIPED_HAND_R, 1.0f, 2u, MOB_MAT_METAL, MOB_PAL_BAKED, MOB_TILE_METAL,
			  1.0f, 0.56f, 0.56f, 0.58f, 0.86f, 0.0f, 0.0f },
			{ gx + 0.02f * s, gy + 0.058f * s, gz - 0.20f * s, 0.018f * s, 0.018f * s, 0.0f, 0.28f,
			  MOB_BIPED_HAND_R, MOB_BIPED_HAND_R, 1.0f, 0u, MOB_MAT_LEATHER, MOB_PAL_BAKED, MOB_TILE_LEATHER,
			  2.0f, 0.36f, 0.24f, 0.14f, 0.90f, 0.0f, 0.0f },
			{ gx + 0.02f * s, gy + 0.062f * s, gz + 0.12f * s, 0.021f * s, 0.021f * s, 0.0f, 0.50f,
			  MOB_BIPED_HAND_R, MOB_BIPED_HAND_R, 1.0f, 1u, MOB_MAT_LEATHER, MOB_PAL_BAKED, MOB_TILE_LEATHER,
			  2.0f, 0.28f, 0.18f, 0.11f, 0.92f, 0.0f, 0.0f },
			{ gx + 0.015f * s, gy + 0.072f * s, gz + 0.58f * s, 0.020f * s, 0.020f * s, 0.0f, 0.74f,
			  MOB_BIPED_HAND_R, MOB_BIPED_HAND_R, 1.0f, 0u, MOB_MAT_LEATHER, MOB_PAL_BAKED, MOB_TILE_LEATHER,
			  2.0f, 0.38f, 0.25f, 0.15f, 0.94f, 0.0f, 0.0f },
			{ gx + 0.022f * s, gy + 0.065f * s, gz + 0.94f * s, 0.024f * s, 0.024f * s, 0.0f, 0.90f,
			  MOB_BIPED_HAND_R, MOB_BIPED_HAND_R, 1.0f, 2u, MOB_MAT_METAL, MOB_PAL_BAKED, MOB_TILE_METAL,
			  1.0f, 0.74f, 0.64f, 0.38f, 0.96f, 0.0f, 0.0f },
			{ gx + 0.022f * s, gy + 0.065f * s, gz + 1.01f * s, 0.044f * s, 0.044f * s, 0.0f, 0.96f,
			  MOB_BIPED_HAND_R, MOB_BIPED_HAND_R, 1.0f, 2u, MOB_MAT_METAL, MOB_PAL_BAKED, MOB_TILE_METAL,
			  1.0f, 0.78f, 0.68f, 0.40f, 0.98f, 0.0f, 0.0f },
			{ gx + 0.022f * s, gy + 0.065f * s, gz + 1.05f * s, 0.032f * s, 0.032f * s, 0.0f, 1.00f,
			  MOB_BIPED_HAND_R, MOB_BIPED_HAND_R, 1.0f, 2u, MOB_MAT_METAL, MOB_PAL_BAKED, MOB_TILE_METAL,
			  1.0f, 0.76f, 0.66f, 0.38f, 0.96f, 0.0f, 0.0f }
		};
		mob_sd_add_profile_loft(&pm, shaft, 7, 6, NULL, NULL, NULL,
		                        1.0f, 0.0f, 0.0f, 1, 1, 0.20f, 0.10f, NULL, NULL);

		/* 3 curved bronze prongs cradling the glowing soul gem */
		for (int p = 0; p < 3; p++) {
			float ang = (float)p * 2.0943951f;
			float ca = cosf(ang), sa = sinf(ang);
			mob_sd_ring_t claw[4] = {
				{ gx + 0.022f * s + ca * 0.032f * s, gy + 0.065f * s + sa * 0.032f * s, gz + 1.01f * s,
				  0.009f * s, 0.009f * s, 0.0f, 0.0f, MOB_BIPED_HAND_R, MOB_BIPED_HAND_R, 1.0f, 1u,
				  MOB_MAT_METAL, MOB_PAL_BAKED, MOB_TILE_METAL, 1.0f, 0.76f, 0.66f, 0.38f, 0.94f, 0.0f, 0.0f },
				{ gx + 0.022f * s + ca * 0.056f * s, gy + 0.065f * s + sa * 0.056f * s, gz + 1.09f * s,
				  0.008f * s, 0.008f * s, 0.0f, 0.4f, MOB_BIPED_HAND_R, MOB_BIPED_HAND_R, 1.0f, 0u,
				  MOB_MAT_METAL, MOB_PAL_BAKED, MOB_TILE_METAL, 1.0f, 0.80f, 0.70f, 0.42f, 0.98f, 0.0f, 0.0f },
				{ gx + 0.022f * s + ca * 0.048f * s, gy + 0.065f * s + sa * 0.048f * s, gz + 1.17f * s,
				  0.006f * s, 0.006f * s, 0.0f, 0.8f, MOB_BIPED_HAND_R, MOB_BIPED_HAND_R, 1.0f, 0u,
				  MOB_MAT_METAL, MOB_PAL_BAKED, MOB_TILE_METAL, 1.0f, 0.82f, 0.72f, 0.44f, 0.98f, 0.0f, 0.0f },
				{ gx + 0.022f * s + ca * 0.028f * s, gy + 0.065f * s + sa * 0.028f * s, gz + 1.22f * s,
				  0.003f * s, 0.003f * s, 0.0f, 1.0f, MOB_BIPED_HAND_R, MOB_BIPED_HAND_R, 1.0f, 2u,
				  MOB_MAT_METAL, MOB_PAL_BAKED, MOB_TILE_METAL, 1.0f, 0.84f, 0.74f, 0.46f, 1.00f, 0.0f, 0.0f }
			};
			mob_sd_add_profile_loft(&pm, claw, 4, 4, NULL, NULL, NULL,
			                        ca, sa, 0.0f, 1, 1, 0.1f, 0.4f, NULL, NULL);
		}
		/* Faceted bipyramidal soul-gem crystal */
		static const uint8_t cr_gem[6] = { 3u, 3u, 3u, 3u, 3u, 3u };
		mob_sd_ring_t gem[3] = {
			{ gx + 0.022f * s, gy + 0.065f * s, gz + 1.05f * s, 0.008f * s, 0.008f * s, 0.0f, 0.0f,
			  MOB_BIPED_HAND_R, MOB_BIPED_HAND_R, 1.0f, 3u, MOB_MAT_GLOSS, MOB_PAL_ACCENT, MOB_TILE_NONE,
			  1.0f, 0.98f, 0.98f, 1.00f, 1.00f, 0.0f, 0.0f },
			{ gx + 0.022f * s, gy + 0.065f * s, gz + 1.13f * s, 0.042f * s, 0.042f * s, 0.0f, 0.5f,
			  MOB_BIPED_HAND_R, MOB_BIPED_HAND_R, 1.0f, 3u, MOB_MAT_GLOSS, MOB_PAL_ACCENT, MOB_TILE_NONE,
			  1.0f, 1.00f, 1.00f, 1.00f, 1.00f, 0.0f, 0.0f },
			{ gx + 0.022f * s, gy + 0.065f * s, gz + 1.24f * s, 0.006f * s, 0.006f * s, 0.0f, 1.0f,
			  MOB_BIPED_HAND_R, MOB_BIPED_HAND_R, 1.0f, 3u, MOB_MAT_GLOSS, MOB_PAL_ACCENT, MOB_TILE_NONE,
			  1.0f, 1.00f, 1.00f, 1.00f, 1.00f, 0.0f, 0.0f }
		};
		mob_sd_add_profile_loft(&pm, gem, 3, 6, NULL, NULL, cr_gem,
		                        1.0f, 0.0f, 0.0f, 1, 1, 0.4f, 0.6f, NULL, NULL);
	} else if (weapon_r == 3u) {
		/* Nordic Recurve Hunting Bow rotated 46-deg + tilted 22-deg so recurve arc & string show clearly */
		static const float k_bz[11] = { -0.60f, -0.52f, -0.40f, -0.24f, -0.10f, 0.00f, 0.10f, 0.24f, 0.40f, 0.52f, 0.60f };
		static const float k_by[11] = { -0.17f, -0.11f, -0.02f,  0.07f,  0.09f, 0.08f, 0.09f, 0.07f, -0.02f, -0.11f, -0.17f };
		static const float k_rx[11] = {  0.008f, 0.012f, 0.015f, 0.017f, 0.017f, 0.019f, 0.017f, 0.017f, 0.015f, 0.012f, 0.008f };
		static const float k_ry[11] = {  0.010f, 0.016f, 0.022f, 0.025f, 0.023f, 0.023f, 0.023f, 0.025f, 0.022f, 0.016f, 0.010f };
		const float cyaw = 0.68f, syaw = 0.73f; /* turn bow arc toward camera */
		const float tilt_x = -0.34f;            /* natural ranger cant across body */
		mob_sd_ring_t bow[11];
		for (int i = 0; i < 11; i++) {
			int is_grip = (i >= 4 && i <= 6);
			int is_tip  = (i == 0 || i == 10);
			float ly = k_by[i] - 0.06f;
			float lz = k_bz[i];
			float wx = gx + (0.02f + syaw * ly + tilt_x * lz) * s;
			float wy = gy + (0.05f + cyaw * ly) * s;
			float wz = gz + (lz * 0.94f) * s;
			bow[i] = (mob_sd_ring_t){
				wx, wy, wz,
				k_rx[i] * s, k_ry[i] * s, 0.0f, (float)i / 10.0f,
				MOB_BIPED_HAND_R, MOB_BIPED_HAND_R, 1.0f, is_tip ? 2u : 0u,
				is_tip ? MOB_MAT_GLOSS : MOB_MAT_LEATHER, MOB_PAL_BAKED,
				is_tip ? MOB_TILE_NONE : MOB_TILE_LEATHER, 1.4f,
				is_grip ? 0.30f : (is_tip ? 0.78f : 0.52f),
				is_grip ? 0.19f : (is_tip ? 0.74f : 0.34f),
				is_grip ? 0.12f : (is_tip ? 0.64f : 0.18f),
				0.94f, 0.0f, 0.0f
			};
		}
		mob_sd_add_profile_loft(&pm, bow, 11, 6, NULL, NULL, NULL,
		                        cyaw, -syaw, 0.0f, 1, 1, 0.35f, 0.35f, NULL, NULL);
		/* Taut hemp bowstring connecting the rotated nock tips */
		float sy_n = -0.17f - 0.06f;
		mob_sd_ring_t str[2] = {
			{ gx + (0.02f + syaw * sy_n + tilt_x * -0.59f) * s, gy + (0.05f + cyaw * sy_n) * s, gz - 0.59f * 0.94f * s,
			  0.0040f * s, 0.0040f * s, 0.0f, 0.0f,
			  MOB_BIPED_HAND_R, MOB_BIPED_HAND_R, 1.0f, 2u, MOB_MAT_CLOTH, MOB_PAL_BAKED, MOB_TILE_NONE,
			  1.0f, 0.86f, 0.82f, 0.72f, 0.94f, 0.0f, 0.0f },
			{ gx + (0.02f + syaw * sy_n + tilt_x *  0.59f) * s, gy + (0.05f + cyaw * sy_n) * s, gz + 0.59f * 0.94f * s,
			  0.0040f * s, 0.0040f * s, 0.0f, 1.0f,
			  MOB_BIPED_HAND_R, MOB_BIPED_HAND_R, 1.0f, 2u, MOB_MAT_CLOTH, MOB_PAL_BAKED, MOB_TILE_NONE,
			  1.0f, 0.86f, 0.82f, 0.72f, 0.94f, 0.0f, 0.0f }
		};
		mob_sd_add_profile_loft(&pm, str, 2, 4, NULL, NULL, NULL,
		                        1.0f, 0.0f, 0.0f, 1, 1, 0.1f, 0.1f, NULL, NULL);
	} else if (weapon_r == 4u) {
		/* Nordic Bearded Battleaxe elevated 38-deg + angled 42-deg so broad crescent axe head reads clearly */
		const float tx = 0.22f, ty = 0.74f, tz = 0.63f; /* haft forward-up axis */
		const float bx = -0.62f, by = 0.58f, bz = -0.53f; /* bearded edge sweep direction (down-front-inward) */
		mob_sd_ring_t haft[6];
		static const float a_l[6]  = { -0.22f, -0.04f, 0.20f, 0.46f, 0.58f, 0.64f };
		static const float a_ru[6] = { 0.018f, 0.017f, 0.018f, 0.024f, 0.025f, 0.013f };
		static const float a_rv[6] = { 0.020f, 0.022f, 0.023f, 0.030f, 0.034f, 0.016f };
		for (int i = 0; i < 6; i++) {
			int is_wood = (i == 1 || i == 2);
			haft[i] = (mob_sd_ring_t){
				gx + tx * a_l[i] * s, gy + ty * a_l[i] * s, gz + tz * a_l[i] * s,
				a_ru[i] * s, a_rv[i] * s, 0.0f, (float)i / 5.0f,
				MOB_BIPED_HAND_R, MOB_BIPED_HAND_R, 1.0f, is_wood ? 0u : 2u,
				is_wood ? MOB_MAT_LEATHER : MOB_MAT_METAL, MOB_PAL_BAKED,
				is_wood ? MOB_TILE_LEATHER : MOB_TILE_METAL, is_wood ? 1.8f : 1.0f,
				is_wood ? 0.38f : 0.62f, is_wood ? 0.25f : 0.58f, is_wood ? 0.16f : 0.52f,
				0.94f, 0.0f, 0.0f
			};
		}
		mob_sd_add_profile_loft(&pm, haft, 6, 6, NULL, NULL, NULL,
		                        0.75f, -0.45f, 0.20f, 1, 1, 0.25f, 0.35f, NULL, NULL);

		/* Sculpted bearded crescent axe blade: iu goes along T (beard->horn), iv goes edge->socket (-B)
		 * Check normal: d_u = +T, d_v = -B -> T x (-B) = (0.22,0.74,0.63)x(0.62,-0.58,0.53) = (+0.76, +0.27, -0.59) outward! */
		const float nx_a = 0.76f, ny_a = 0.27f, nz_a = -0.59f;
		float ax_pts[4 * 5 * 3];
		for (int iv = 0; iv < 4; iv++) {
			float tv = (float)iv / 3.0f; /* 0 = sharp bearded edge (+B), 1 = iron socket (0) */
			float reach = (1.0f - tv) * 0.235f * s;
			float t_lo = (0.44f - 0.15f * (1.0f - tv)) * s;
			float t_hi = (0.58f + 0.08f * (1.0f - tv)) * s;
			float half_th = (0.003f + 0.015f * tv * tv) * s;
			for (int iu = 0; iu < 5; iu++) {
				float tu = (float)iu / 4.0f;
				float arc = sinf(tu * 3.14159265f);
				float t_p = mob_lerpf(t_lo, t_hi, tu);
				float r_p = reach + (1.0f - tv) * 0.042f * s * arc;
				int id = (iv * 5 + iu) * 3;
				ax_pts[id + 0] = gx + tx * t_p + bx * r_p + nx_a * half_th;
				ax_pts[id + 1] = gy + ty * t_p + by * r_p + ny_a * half_th;
				ax_pts[id + 2] = gz + tz * t_p + bz * r_p + nz_a * half_th;
			}
		}
		mob_sd_add_beveled_shell(&pm, ax_pts, 5, 4, 0, 0.022f * s, 3u,
		                         MOB_BIPED_HAND_R, MOB_BIPED_HAND_R, 1.0f,
		                         MOB_MAT_METAL, MOB_PAL_BAKED, MOB_TILE_METAL,
		                         1.2f, 0.80f, 0.84f, 0.90f, 0.98f, 0.96f);
	} else if (weapon_r == 5u) {
		mob_emit_sculpted_lantern(&pm, gx, gy + 0.05f * s, gz, s, MOB_BIPED_HAND_R);
	}

	/* Left-hand / back gear (weapon_l) */
	if (weapon_l == 1u) {
		/* Curved Beveled Nordic Heater Shield angled cleanly on outer dorsal forearm + Forged Steel Boss */
		const float c_sh = 0.820f, s_sh = 0.572f; /* outer normal N = (-c_sh, +s_sh, 0) */
		float sx = al->tx - 0.072f * s;
		float sy = al->ty + 0.068f * s;
		float sz = mob_lerpf(al->hz, hl->tz, 0.56f);
		float sh_pts[5 * 5 * 3];
		/* dP/diu = (-s_sh, -c_sh, 0), dP/div = (0, 0, +1) -> d_u x d_v = (-c_sh, +s_sh, 0) = +N outward! */
		static const float k_w[5] = { 0.045f, 0.130f, 0.175f, 0.184f, 0.170f };
		static const float k_z[5] = { -0.265f, -0.150f, -0.020f, 0.115f, 0.225f };
		for (int iv = 0; iv < 5; iv++) {
			float hw = k_w[iv] * s;
			float zp = sz + k_z[iv] * s;
			for (int iu = 0; iu < 5; iu++) {
				float tu = (float)iu / 4.0f;
				float u_s = 1.0f - 2.0f * tu; /* +1 (front-inner) -> -1 (rear-outer) */
				float dome = (1.0f - u_s * u_s) * 0.050f * s;
				int id = (iv * 5 + iu) * 3;
				sh_pts[id + 0] = sx + u_s * hw * s_sh - c_sh * dome;
				sh_pts[id + 1] = sy + u_s * hw * c_sh + s_sh * dome;
				sh_pts[id + 2] = zp + (iv == 4 ? (1.0f - u_s * u_s) * 0.022f * s : 0.0f);
			}
		}
		mob_sd_add_beveled_shell(&pm, sh_pts, 5, 5, 0, 0.020f * s, 2u,
		                         MOB_BIPED_ARM_L_LO, MOB_BIPED_HAND_L, 0.65f,
		                         MOB_MAT_METAL, MOB_PAL_ACCENT, MOB_TILE_TRIM_ARMOR,
		                         1.0f, 0.94f, 0.94f, 0.94f, 0.98f, 0.72f);
		/* Forged domed central shield boss protruding along +N = (-c_sh, +s_sh, 0) */
		mob_sd_ring_t boss[3] = {
			{ sx - c_sh * 0.044f * s, sy + s_sh * 0.044f * s, sz + 0.015f * s, 0.058f * s, 0.058f * s, 0.0f, 0.0f,
			  MOB_BIPED_ARM_L_LO, MOB_BIPED_HAND_L, 0.65f, 2u, MOB_MAT_METAL, MOB_PAL_BAKED, MOB_TILE_METAL,
			  1.0f, 0.84f, 0.86f, 0.88f, 0.96f, 0.0f, 0.0f },
			{ sx - c_sh * 0.072f * s, sy + s_sh * 0.072f * s, sz + 0.015f * s, 0.036f * s, 0.036f * s, 0.0f, 0.6f,
			  MOB_BIPED_ARM_L_LO, MOB_BIPED_HAND_L, 0.65f, 0u, MOB_MAT_METAL, MOB_PAL_BAKED, MOB_TILE_METAL,
			  1.0f, 0.90f, 0.92f, 0.94f, 1.00f, 0.0f, 0.0f },
			{ sx - c_sh * 0.086f * s, sy + s_sh * 0.086f * s, sz + 0.015f * s, 0.012f * s, 0.012f * s, 0.0f, 1.0f,
			  MOB_BIPED_ARM_L_LO, MOB_BIPED_HAND_L, 0.65f, 1u, MOB_MAT_METAL, MOB_PAL_BAKED, MOB_TILE_METAL,
			  1.0f, 0.94f, 0.96f, 0.98f, 1.00f, 0.0f, 0.0f }
		};
		mob_sd_add_profile_loft(&pm, boss, 3, 6, NULL, NULL, NULL,
		                        s_sh, c_sh, 0.0f, 1, 1, 0.05f, 0.25f, NULL, NULL);
	} else if (weapon_l == 2u) {
		/* Ranger Stitched Leather Quiver + 5 Feathered Arrows */
		float qx = 0.075f * s;
		float qy = ch->hy - ch->r0 * 1.12f;
		float qz = mob_lerpf(ch->hz, ch->tz, 0.44f);
		mob_sd_ring_t quiv[4] = {
			{ qx - 0.05f * s, qy - 0.02f * s, qz - 0.22f * s, 0.032f * s, 0.028f * s, 0.0f, 0.00f,
			  MOB_BIPED_CHEST, MOB_BIPED_SPINE_LO, 0.85f, 2u, MOB_MAT_LEATHER, MOB_PAL_BAKED, MOB_TILE_LEATHER,
			  1.6f, 0.36f, 0.24f, 0.15f, 0.84f, 0.0f, 0.0f },
			{ qx - 0.01f * s, qy - 0.01f * s, qz - 0.04f * s, 0.048f * s, 0.038f * s, 0.0f, 0.44f,
			  MOB_BIPED_CHEST, MOB_BIPED_SPINE_LO, 0.85f, 0u, MOB_MAT_LEATHER, MOB_PAL_BAKED, MOB_TILE_LEATHER,
			  1.6f, 0.42f, 0.28f, 0.18f, 0.92f, 0.0f, 0.0f },
			{ qx + 0.03f * s, qy,             qz + 0.15f * s, 0.056f * s, 0.044f * s, 0.0f, 0.88f,
			  MOB_BIPED_CHEST, MOB_BIPED_SPINE_LO, 0.85f, 2u, MOB_MAT_LEATHER, MOB_PAL_BAKED, MOB_TILE_LEATHER,
			  1.6f, 0.46f, 0.30f, 0.19f, 0.96f, 0.0f, 0.0f },
			{ qx + 0.04f * s, qy,             qz + 0.19f * s, 0.060f * s, 0.046f * s, 0.0f, 1.00f,
			  MOB_BIPED_CHEST, MOB_BIPED_SPINE_LO, 0.85f, 2u, MOB_MAT_LEATHER, MOB_PAL_BAKED, MOB_TILE_LEATHER,
			  1.6f, 0.34f, 0.22f, 0.14f, 0.88f, 0.0f, 0.0f }
		};
		mob_sd_add_profile_loft(&pm, quiv, 4, 8, NULL, NULL, NULL,
		                        1.0f, 0.0f, 0.0f, 1, 1, 0.20f, -0.15f, NULL, NULL);
		for (int a = -2; a <= 2; a++) {
			float ox = (float)a * 0.015f * s;
			float oy = ((a & 1) ? 0.012f : -0.010f) * s;
			mob_sd_ring_t arr[3] = {
				{ qx + 0.03f * s + ox, qy + oy, qz + 0.16f * s, 0.0045f * s, 0.0045f * s, 0.0f, 0.0f,
				  MOB_BIPED_CHEST, MOB_BIPED_CHEST, 1.0f, 0u, MOB_MAT_LEATHER, MOB_PAL_BAKED, MOB_TILE_NONE,
				  1.0f, 0.56f, 0.42f, 0.26f, 0.90f, 0.0f, 0.0f },
				{ qx + 0.055f * s + ox, qy + oy, qz + 0.25f * s, 0.011f * s, 0.011f * s, 0.0f, 0.6f,
				  MOB_BIPED_CHEST, MOB_BIPED_CHEST, 1.0f, 1u, MOB_MAT_CLOTH, MOB_PAL_ACCENT, MOB_TILE_NONE,
				  1.0f, 0.96f, 0.94f, 0.88f, 0.98f, 0.0f, 0.0f },
				{ qx + 0.070f * s + ox, qy + oy, qz + 0.30f * s, 0.005f * s, 0.005f * s, 0.0f, 1.0f,
				  MOB_BIPED_CHEST, MOB_BIPED_CHEST, 1.0f, 2u, MOB_MAT_CLOTH, MOB_PAL_ACCENT, MOB_TILE_NONE,
				  1.0f, 0.96f, 0.94f, 0.88f, 1.00f, 0.0f, 0.0f }
			};
			mob_sd_add_profile_loft(&pm, arr, 3, 4, NULL, NULL, NULL,
			                        1.0f, 0.0f, 0.0f, 1, 1, 0.1f, 0.2f, NULL, NULL);
		}
	} else if (weapon_l == 3u) {
		/* Nordic Traveler Leather Backpack + Flap Lid + Rolled Wool Bedroll */
		float bx = 0.0f;
		float by = ch->hy - ch->r0 * 1.18f;
		float bz = mob_lerpf(ch->hz, ch->tz, 0.36f);
		mob_sd_ring_t pack[4] = {
			{ bx, by, bz - 0.165f * s, 0.135f * s, 0.070f * s, 0.0f, 0.00f,
			  MOB_BIPED_CHEST, MOB_BIPED_SPINE_LO, 0.80f, 2u, MOB_MAT_LEATHER, MOB_PAL_BAKED, MOB_TILE_LEATHER,
			  1.8f, 0.40f, 0.27f, 0.17f, 0.84f, 0.0f, 0.0f },
			{ bx, by - 0.012f * s, bz - 0.02f * s, 0.148f * s, 0.082f * s, 0.0f, 0.45f,
			  MOB_BIPED_CHEST, MOB_BIPED_SPINE_LO, 0.80f, 0u, MOB_MAT_LEATHER, MOB_PAL_BAKED, MOB_TILE_LEATHER,
			  1.8f, 0.46f, 0.32f, 0.20f, 0.94f, 0.0f, 0.0f },
			{ bx, by - 0.008f * s, bz + 0.12f * s, 0.142f * s, 0.076f * s, 0.0f, 0.85f,
			  MOB_BIPED_CHEST, MOB_BIPED_CHEST, 0.90f, 2u, MOB_MAT_LEATHER, MOB_PAL_BAKED, MOB_TILE_LEATHER,
			  1.8f, 0.42f, 0.28f, 0.18f, 0.94f, 0.0f, 0.0f },
			{ bx, by + 0.005f * s, bz + 0.155f * s, 0.126f * s, 0.062f * s, 0.0f, 1.00f,
			  MOB_BIPED_CHEST, MOB_BIPED_CHEST, 0.95f, 2u, MOB_MAT_LEATHER, MOB_PAL_BAKED, MOB_TILE_LEATHER,
			  1.8f, 0.38f, 0.25f, 0.16f, 0.92f, 0.0f, 0.0f }
		};
		mob_sd_add_profile_loft(&pm, pack, 4, 8, NULL, NULL, NULL,
		                        1.0f, 0.0f, 0.0f, 1, 1, 0.15f, 0.15f, NULL, NULL);
		/* Rolled wool bedroll strapped across top */
		mob_sd_ring_t roll[3] = {
			{ bx - 0.165f * s, by - 0.01f * s, bz + 0.195f * s, 0.048f * s, 0.048f * s, 0.0f, 0.0f,
			  MOB_BIPED_CHEST, MOB_BIPED_CHEST, 1.0f, 2u, MOB_MAT_CLOTH, MOB_PAL_ACCENT, MOB_TILE_TRIM_CLOTH,
			  1.4f, 0.90f, 0.88f, 0.84f, 0.90f, 0.0f, 0.0f },
			{ bx,              by - 0.01f * s, bz + 0.198f * s, 0.052f * s, 0.052f * s, 0.0f, 0.5f,
			  MOB_BIPED_CHEST, MOB_BIPED_CHEST, 1.0f, 0u, MOB_MAT_CLOTH, MOB_PAL_ACCENT, MOB_TILE_TRIM_CLOTH,
			  1.4f, 0.92f, 0.90f, 0.86f, 0.96f, 0.0f, 0.0f },
			{ bx + 0.165f * s, by - 0.01f * s, bz + 0.195f * s, 0.048f * s, 0.048f * s, 0.0f, 1.0f,
			  MOB_BIPED_CHEST, MOB_BIPED_CHEST, 1.0f, 2u, MOB_MAT_CLOTH, MOB_PAL_ACCENT, MOB_TILE_TRIM_CLOTH,
			  1.4f, 0.90f, 0.88f, 0.84f, 0.90f, 0.0f, 0.0f }
		};
		mob_sd_add_profile_loft(&pm, roll, 3, 8, NULL, NULL, NULL,
		                        0.0f, 1.0f, 0.0f, 1, 1, 0.15f, 0.15f, NULL, NULL);
	} else if (weapon_l == 4u) {
		mob_emit_sculpted_lantern(&pm, hl->tx, hl->ty + 0.05f * s, hl->tz, s, MOB_BIPED_HAND_L);
	}

	if (pm.quad_count > 0u) {
		mob_sd_subdivide(&pm, 1);
		mob_sd_emit_mesh(&pm, out);
	}
	mob_sd_free(&pm);
}

static inline void
mob_build_biped_mesh(const creature_dna_t *dna, const creature_state_t *st,
                     mob_mesh3d_t *out)
{
	mob_skel3d_t skel;
	mob_build_biped_skel(dna, st, &skel);

	float age = mob_clampf(st ? st->age : 0.55f, 0.0f, 1.0f);
	uint8_t top_mat = (dna->arch.biped.garment_top == 2u) ? MOB_MAT_METAL
	                : ((dna->arch.biped.garment_top == 1u) ? MOB_MAT_LEATHER : MOB_MAT_CLOTH);
	uint8_t bot_mat = MOB_MAT_CLOTH;

	uint8_t top_tile = (top_mat == MOB_MAT_METAL) ? MOB_TILE_METAL
	                 : ((top_mat == MOB_MAT_CLOTH) ? MOB_TILE_CLOTH : MOB_TILE_LEATHER);

	out->vtx_count = 0;
	out->idx_count = 0;

	/* 1. Catmull-Clark Subdivided Anatomical Body (sculpted torso + neck, deltoid arms,
	 *    sculpted palm + opposable thumb + finger blocks, legs + creased leather boots) */
	{
		mob_sd_mesh_t cage;
		mob_sd_init(&cage);

		const mob_bone_t *pel = &skel.bones[MOB_BIPED_PELVIS];
		const mob_bone_t *spl = &skel.bones[MOB_BIPED_SPINE_LO];
		const mob_bone_t *chs = &skel.bones[MOB_BIPED_CHEST];
		const mob_bone_t *nck = &skel.bones[MOB_BIPED_NECK];

		/* Under steel plate armor (garment_top == 2), base torso & arms are a dark quilted arming gambeson
		 * so crisp forged steel plates read with strong material & shadow contrast instead of a metal wetsuit */
		int is_plate_body     = (dna->arch.biped.garment_top == 2u);
		uint8_t body_top_mat  = is_plate_body ? MOB_MAT_LEATHER : top_mat;
		uint8_t body_top_pal  = is_plate_body ? MOB_PAL_BAKED   : MOB_PAL_TERTIARY;
		uint8_t body_top_tile = is_plate_body ? MOB_TILE_LEATHER : top_tile;
		float   body_cr       = is_plate_body ? 0.25f : 1.0f;
		float   body_cg       = is_plate_body ? 0.22f : 1.0f;
		float   body_cb       = is_plate_body ? 0.21f : 1.0f;
		float   body_fit      = is_plate_body ? 0.88f : 1.00f;
		float   pec_bulge     = is_plate_body ? 0.00f : 0.07f;

		/* 1a. Continuous Torso -> Trapezius -> Neck loft (cinched waist, sloped shoulders, slim neck) */
		mob_sd_ring_t torso[10] = {
			/* 0: Pelvic base */
			{ 0.0f, pel->hy, pel->hz,
			  pel->r0 * 1.12f, pel->r0 * 0.80f, 0.0f, 0.00f,
			  MOB_BIPED_PELVIS, MOB_BIPED_PELVIS, 1.0f, 0u,
			  bot_mat, MOB_PAL_ACCENT, MOB_TILE_CLOTH, 2.0f, 1.0f, 1.0f, 1.0f, 0.88f, 0.0f, 0.0f },
			/* 1: Hip fullness */
			{ 0.0f, mob_lerpf(pel->hy, pel->ty, 0.55f), mob_lerpf(pel->hz, pel->tz, 0.55f),
			  pel->r0 * 1.22f, pel->r0 * 0.87f, 0.0f, 0.14f,
			  MOB_BIPED_PELVIS, MOB_BIPED_SPINE_LO, 0.80f, 0u,
			  bot_mat, MOB_PAL_ACCENT, MOB_TILE_CLOTH, 2.0f, 1.0f, 1.0f, 1.0f, 0.94f, 0.0f, 0.0f },
			/* 2: Cinched waist belt crease */
			{ 0.0f, pel->ty, pel->tz,
			  pel->r1 * 1.09f * body_fit, pel->r1 * 0.80f * body_fit, 0.0f, 0.28f,
			  MOB_BIPED_SPINE_LO, MOB_BIPED_PELVIS, 0.65f, 2u,
			  body_top_mat, body_top_pal, body_top_tile, 2.0f, body_cr, body_cg, body_cb, 0.88f, 0.0f, 0.0f },
			/* 3: Mid-abdomen / solar plexus */
			{ 0.0f, mob_lerpf(spl->hy, spl->ty, 0.55f), mob_lerpf(spl->hz, spl->tz, 0.55f),
			  mob_lerpf(spl->r0, spl->r1, 0.55f) * 1.20f * body_fit, mob_lerpf(spl->r0, spl->r1, 0.55f) * 0.82f * body_fit, 0.0f, 0.44f,
			  MOB_BIPED_SPINE_LO, MOB_BIPED_CHEST, 0.65f, 0u,
			  body_top_mat, body_top_pal, body_top_tile, 2.0f, body_cr, body_cg, body_cb, 0.95f, pec_bulge * 0.5f, 0.0f },
			/* 4: Lower ribcage */
			{ 0.0f, chs->hy, chs->hz,
			  chs->r0 * 1.32f * body_fit, chs->r0 * 0.84f * body_fit, 0.0f, 0.58f,
			  MOB_BIPED_CHEST, MOB_BIPED_SPINE_LO, 0.78f, 0u,
			  body_top_mat, body_top_pal, body_top_tile, 2.0f, body_cr, body_cg, body_cb, 0.98f, pec_bulge * 0.85f, 0.03f },
			/* 5: Sculpted pectoral chest peak */
			{ 0.0f, mob_lerpf(chs->hy, chs->ty, 0.55f), mob_lerpf(chs->hz, chs->tz, 0.55f),
			  chs->r0 * 1.28f * body_fit, chs->r0 * 0.84f * body_fit, 0.0f, 0.70f,
			  MOB_BIPED_CHEST, MOB_BIPED_CHEST, 1.0f, 0u,
			  body_top_mat, body_top_pal, body_top_tile, 2.0f, body_cr, body_cg, body_cb, 1.00f, pec_bulge, 0.04f },
			/* 6: Upper chest / sloping collarbone & acromion */
			{ 0.0f, mob_lerpf(chs->hy, chs->ty, 0.88f), mob_lerpf(chs->hz, chs->tz, 0.88f),
			  chs->r1 * 1.06f * body_fit, chs->r1 * 0.74f * body_fit, 0.0f, 0.79f,
			  MOB_BIPED_CHEST, MOB_BIPED_NECK, 0.84f, 1u,
			  body_top_mat, body_top_pal, body_top_tile, 2.0f, body_cr * 0.96f, body_cg * 0.96f, body_cb * 0.96f, 0.96f, 0.02f, 0.0f },
			/* 7: Lower neck root (buried cleanly inside gorget/collar — skin material prevents white collar seam!) */
			{ 0.0f, nck->hy, nck->hz + nck->r0 * 0.22f,
			  nck->r0 * 1.18f, nck->r0 * 1.04f, 0.0f, 0.86f,
			  MOB_BIPED_NECK, MOB_BIPED_CHEST, 0.65f, 0u,
			  MOB_MAT_SKIN, MOB_PAL_PRIMARY, MOB_TILE_SKIN, 1.4f, 1.0f, 1.0f, 1.0f, 0.90f, 0.0f, 0.0f },
			/* 8: Mid neck column (athletic sternocleidomastoid taper) */
			{ 0.0f, mob_lerpf(nck->hy, nck->ty, 0.56f), mob_lerpf(nck->hz, nck->tz, 0.56f),
			  nck->r0 * 1.06f, nck->r0 * 1.00f, 0.0f, 0.93f,
			  MOB_BIPED_NECK, MOB_BIPED_HEAD, 0.72f, 0u,
			  MOB_MAT_SKIN, MOB_PAL_PRIMARY, MOB_TILE_SKIN, 1.4f, 1.0f, 1.0f, 1.0f, 0.94f, 0.0f, 0.0f },
			/* 9: Upper neck seated cleanly inside broadened mandibular base */
			{ 0.0f, nck->ty, nck->tz + nck->r1 * 0.36f,
			  nck->r1 * 1.04f, nck->r1 * 0.98f, 0.0f, 1.00f,
			  MOB_BIPED_HEAD, MOB_BIPED_NECK, 0.72f, 0u,
			  MOB_MAT_SKIN, MOB_PAL_PRIMARY, MOB_TILE_SKIN, 1.4f, 1.0f, 1.0f, 1.0f, 0.95f, 0.0f, 0.0f }
		};
		mob_sd_add_loft8(&cage, torso, 10, 0, 1, 1);

		/* 1b. Left & Right Shoulders, Arms, Forearms & Sculpted Hands (Palm + Thumb + Fingers) */
		for (int side = 0; side < 2; side++) {
			float sx = (side == 0) ? -1.0f : 1.0f;
			uint8_t b_cl = (side == 0) ? MOB_BIPED_CLAVICLE_L : MOB_BIPED_CLAVICLE_R;
			uint8_t b_up = (side == 0) ? MOB_BIPED_ARM_L_UP   : MOB_BIPED_ARM_R_UP;
			uint8_t b_lo = (side == 0) ? MOB_BIPED_ARM_L_LO   : MOB_BIPED_ARM_R_LO;
			uint8_t b_hd = (side == 0) ? MOB_BIPED_HAND_L     : MOB_BIPED_HAND_R;
			const mob_bone_t *cl = &skel.bones[b_cl];
			const mob_bone_t *au = &skel.bones[b_up];
			const mob_bone_t *al = &skel.bones[b_lo];
			const mob_bone_t *ah = &skel.bones[b_hd];

			/* Under plate armor (garment_top == 2), sleeves are dark maille/gambeson (never shiny steel tubes!) */
			uint8_t up_mat  = is_plate_body ? MOB_MAT_LEATHER : top_mat;
			uint8_t up_pal  = is_plate_body ? MOB_PAL_BAKED   : MOB_PAL_TERTIARY;
			uint8_t up_tile = is_plate_body ? MOB_TILE_LEATHER : top_tile;
			float   up_cr   = is_plate_body ? 0.24f : 1.0f;
			float   up_cg   = is_plate_body ? 0.22f : 1.0f;
			float   up_cb   = is_plate_body ? 0.21f : 1.0f;

			uint8_t lo_mat  = (dna->arch.biped.garment_top == 1u) ? MOB_MAT_SKIN : up_mat;
			uint8_t lo_pal  = (dna->arch.biped.garment_top == 1u) ? MOB_PAL_PRIMARY : up_pal;
			uint8_t lo_tile = (dna->arch.biped.garment_top == 1u) ? MOB_TILE_SKIN : up_tile;
			float   lo_cr   = (dna->arch.biped.garment_top == 1u) ? 1.0f : up_cr * 0.94f;
			float   lo_cg   = (dna->arch.biped.garment_top == 1u) ? 1.0f : up_cg * 0.94f;
			float   lo_cb   = (dna->arch.biped.garment_top == 1u) ? 1.0f : up_cb * 0.94f;

			mob_sd_ring_t arm[6] = {
				/* Shoulder root seated deep inside upper ribcage */
				{ mob_lerpf(cl->hx, cl->tx, 0.22f), cl->hy, cl->hz,
				  cl->r0 * 0.92f, cl->r0 * 0.88f, 0.0f, 0.00f,
				  b_cl, MOB_BIPED_CHEST, 0.65f, 0u,
				  up_mat, up_pal, up_tile, 2.0f, up_cr, up_cg, up_cb, 0.92f, 0.0f, 0.0f },
				/* Natural anatomical deltoid contour (no balloon shoulder bump) */
				{ au->hx, au->hy, au->hz,
				  au->r0 * 0.96f, au->r0 * 0.94f, 0.0f, 0.18f,
				  b_up, b_cl, 0.65f, 0u,
				  up_mat, up_pal, up_tile, 2.0f, up_cr, up_cg, up_cb, 0.96f, 0.0f, 0.0f },
				/* Mid bicep */
				{ mob_lerpf(au->hx, au->tx, 0.52f), mob_lerpf(au->hy, au->ty, 0.52f), mob_lerpf(au->hz, au->tz, 0.52f),
				  mob_lerpf(au->r0, au->r1, 0.52f) * 0.95f, mob_lerpf(au->r0, au->r1, 0.52f) * 0.98f, 0.0f, 0.40f,
				  b_up, b_up, 1.0f, 0u,
				  up_mat, up_pal, up_tile, 2.0f, up_cr * 0.98f, up_cg * 0.98f, up_cb * 0.98f, 0.94f, 0.0f, 0.0f },
				/* Elbow joint */
				{ al->hx, al->hy, al->hz,
				  al->r0 * 0.92f, al->r0 * 0.96f, 0.0f, 0.60f,
				  b_lo, b_up, 0.62f, (dna->arch.biped.garment_top == 1u) ? 2u : 0u,
				  lo_mat, lo_pal, lo_tile, 1.8f, lo_cr, lo_cg, lo_cb, 0.92f, 0.0f, 0.0f },
				/* Mid forearm */
				{ mob_lerpf(al->hx, al->tx, 0.56f), mob_lerpf(al->hy, al->ty, 0.56f), mob_lerpf(al->hz, al->tz, 0.56f),
				  mob_lerpf(al->r0, al->r1, 0.56f) * 0.90f, mob_lerpf(al->r0, al->r1, 0.56f) * 0.96f, 0.0f, 0.82f,
				  b_lo, b_lo, 1.0f, 0u,
				  lo_mat, lo_pal, lo_tile, 1.8f, lo_cr, lo_cg, lo_cb, 0.92f, 0.0f, 0.0f },
				/* Wrist cuff crease */
				{ al->tx, al->ty, al->tz,
				  al->r1 * 0.84f, al->r1 * 0.94f, 0.0f, 1.00f,
				  b_hd, b_lo, 0.65f, 2u,
				  lo_mat, lo_pal, lo_tile, 1.8f, lo_cr, lo_cg, lo_cb, 0.90f, 0.0f, 0.0f }
			};
			mob_sd_add_tube8(&cage, arm, 6, 0.0f, 1.0f, 0.0f, 0.30f, 0.15f);

			/* Articulated 5-Digit Hand (contoured palm + 4 curled fingers + opposable thumb) */
			mob_anat_emit_hand(&cage, sx, al, ah, b_lo, b_hd, MOB_TILE_SKIN);
		}

		/* 1c. Left & Right Thighs, Calves, Creased Boot Cuffs & Leather Boot Feet */
		for (int side = 0; side < 2; side++) {
			uint8_t b_up = (side == 0) ? MOB_BIPED_LEG_L_UP : MOB_BIPED_LEG_R_UP;
			uint8_t b_lo = (side == 0) ? MOB_BIPED_LEG_L_LO : MOB_BIPED_LEG_R_LO;
			uint8_t b_ft = (side == 0) ? MOB_BIPED_FOOT_L   : MOB_BIPED_FOOT_R;
			const mob_bone_t *lu = &skel.bones[b_up];
			const mob_bone_t *ll = &skel.bones[b_lo];
			const mob_bone_t *ft = &skel.bones[b_ft];

			mob_sd_ring_t leg[6] = {
				{ lu->hx, lu->hy, lu->hz + lu->r0 * 0.18f,
				  lu->r0 * 0.94f, lu->r0 * 0.88f, 0.0f, 0.00f,
				  b_up, MOB_BIPED_PELVIS, 0.68f, 0u,
				  bot_mat, MOB_PAL_ACCENT, MOB_TILE_CLOTH, 2.0f, 1.0f, 1.0f, 1.0f, 0.90f, 0.0f, 0.0f },
				{ mob_lerpf(lu->hx, lu->tx, 0.50f), mob_lerpf(lu->hy, lu->ty, 0.50f), mob_lerpf(lu->hz, lu->tz, 0.50f),
				  mob_lerpf(lu->r0, lu->r1, 0.50f) * 0.96f, mob_lerpf(lu->r0, lu->r1, 0.50f) * 1.00f, 0.0f, 0.25f,
				  b_up, b_up, 1.0f, 0u,
				  bot_mat, MOB_PAL_ACCENT, MOB_TILE_CLOTH, 2.0f, 1.0f, 1.0f, 1.0f, 0.94f, 0.0f, 0.0f },
				{ ll->hx, ll->hy, ll->hz,
				  ll->r0 * 0.90f, ll->r0 * 0.96f, 0.0f, 0.50f,
				  b_lo, b_up, 0.62f, 0u,
				  bot_mat, MOB_PAL_ACCENT, MOB_TILE_CLOTH, 2.0f, 0.96f, 0.96f, 0.96f, 0.92f, 0.0f, 0.0f },
				{ mob_lerpf(ll->hx, ll->tx, 0.42f), mob_lerpf(ll->hy, ll->ty, 0.42f), mob_lerpf(ll->hz, ll->tz, 0.42f),
				  mob_lerpf(ll->r0, ll->r1, 0.42f) * 1.08f, mob_lerpf(ll->r0, ll->r1, 0.42f) * 1.12f, 0.0f, 0.68f,
				  b_lo, b_lo, 1.0f, 2u,
				  MOB_MAT_LEATHER, MOB_PAL_ACCENT, MOB_TILE_LEATHER, 1.8f, 0.58f, 0.54f, 0.50f, 0.90f, 0.0f, 0.0f },
				{ mob_lerpf(ll->hx, ll->tx, 0.86f), mob_lerpf(ll->hy, ll->ty, 0.86f), mob_lerpf(ll->hz, ll->tz, 0.86f),
				  ll->r1 * 0.90f, ll->r1 * 0.94f, 0.0f, 0.90f,
				  b_lo, b_ft, 0.72f, 0u,
				  MOB_MAT_LEATHER, MOB_PAL_ACCENT, MOB_TILE_LEATHER, 1.8f, 0.56f, 0.52f, 0.48f, 0.88f, 0.0f, 0.0f },
				{ ll->tx, ll->ty, ft->hz,
				  ft->r0 * 0.92f, ft->r0 * 0.92f, 0.0f, 1.00f,
				  b_ft, b_lo, 0.75f, 1u,
				  MOB_MAT_LEATHER, MOB_PAL_ACCENT, MOB_TILE_LEATHER, 1.8f, 0.56f, 0.52f, 0.48f, 0.86f, 0.0f, 0.0f }
			};
			mob_sd_add_tube8(&cage, leg, 6, 1.0f, 0.0f, 0.0f, 0.25f, 0.15f);

			/* Creased Leather Boot Foot planted cleanly at z = 0 */
			mob_sd_ring_t boot[4] = {
				{ ft->hx, ft->hy, ft->hz,
				  ft->r0 * 0.96f, ft->r0 * 0.84f, 0.0f, 0.00f,
				  b_ft, b_lo, 0.82f, 2u,
				  MOB_MAT_LEATHER, MOB_PAL_ACCENT, MOB_TILE_LEATHER, 1.6f, 0.56f, 0.52f, 0.48f, 0.86f, 0.0f, 0.0f },
				{ ft->hx, mob_lerpf(ft->hy, ft->ty, 0.42f), mob_lerpf(ft->hz, ft->tz, 0.42f),
				  ft->r0 * 1.04f, ft->r0 * 0.82f, 0.0f, 0.42f,
				  b_ft, b_ft, 1.0f, 1u,
				  MOB_MAT_LEATHER, MOB_PAL_ACCENT, MOB_TILE_LEATHER, 1.6f, 0.56f, 0.52f, 0.48f, 0.88f, 0.0f, 0.0f },
				{ ft->tx, mob_lerpf(ft->hy, ft->ty, 0.82f), ft->tz,
				  ft->r1 * 1.02f, ft->r1 * 0.74f, 0.0f, 0.82f,
				  b_ft, b_ft, 1.0f, 1u,
				  MOB_MAT_LEATHER, MOB_PAL_ACCENT, MOB_TILE_LEATHER, 1.6f, 0.56f, 0.52f, 0.48f, 0.88f, 0.0f, 0.0f },
				{ ft->tx, ft->ty, ft->tz,
				  ft->r1 * 0.82f, ft->r1 * 0.62f, 0.0f, 1.00f,
				  b_ft, b_ft, 1.0f, 2u,
				  MOB_MAT_LEATHER, MOB_PAL_ACCENT, MOB_TILE_LEATHER, 1.6f, 0.54f, 0.50f, 0.46f, 0.86f, 0.0f, 0.0f }
			};
			mob_sd_add_tube8(&cage, boot, 4, 1.0f, 0.0f, 0.0f, 0.18f, 0.25f);
		}

		mob_anat_sculpt_biped_cage(&cage, &skel, age, st ? st->weight : 0.6f,
		                           dna->arch.biped.torso_v_taper);
		mob_sd_subdivide(&cage, 2);
		mob_sd_emit_mesh(&cage, out);
		mob_sd_free(&cage);
	}

	/* 2. High-Precision Parametric Sculpted Head (Skyrim Nordic facial planes +
	 *    polar 3-zone glossy eyes + contoured ears + proud supraorbital eyebrows) */
	const mob_bone_t *hb = &skel.bones[MOB_BIPED_HEAD];
	float head_r = hb->r0 / 0.92f;
	float hx = hb->hx;
	float hy = mob_lerpf(hb->hy, hb->ty, 0.50f);
	float hz = mob_lerpf(hb->hz, hb->tz, 0.50f);
	mob_emit_biped_head(out, hx, hy, hz, head_r * 0.96f,
	                    &dna->arch.biped.face, age,
	                    MOB_BIPED_HEAD, MOB_BIPED_NECK);

	/* 3. Tailored Layered Garments (Subdivided gear_sd) + Hard-Surface Forged Plate Armor (0-Subdiv plate_sd) */
	{
		const mob_bone_t *pel = &skel.bones[MOB_BIPED_PELVIS];
		const mob_bone_t *chs = &skel.bones[MOB_BIPED_CHEST];
		const mob_bone_t *nck = &skel.bones[MOB_BIPED_NECK];
		const mob_bone_t *lu  = &skel.bones[MOB_BIPED_LEG_L_UP];
		const mob_bone_t *ll  = &skel.bones[MOB_BIPED_LEG_L_LO];
		int is_plate = (dna->arch.biped.garment_top == 2u);

		mob_sd_mesh_t gear_sd;
		mob_sd_init(&gear_sd);
		mob_sd_mesh_t plate_sd;
		mob_sd_init(&plate_sd);

		/* 3a. Tailored Collar / Open V-Neck Tunic Lapel + Linen Undershirt + Shoulder Mantle (non-plate)
		 *     OR Padded Quilted Gambeson Inner Collar + High Standing Forged Steel Gorget (plate) */
		if (is_plate) {
			/* Dark quilted leather/gambeson inner collar framing the neck inside the steel gorget */
			float gam_pts[12 * 2 * 3];
			for (int iv = 0; iv < 2; iv++) {
				float tv = (float)iv;
				float rx = nck->r0 * mob_lerpf(1.22f, 1.12f, tv);
				float ry = nck->r0 * mob_lerpf(1.12f, 1.04f, tv);
				float z0 = mob_lerpf(nck->hz + nck->r0 * 0.20f, nck->hz + nck->r0 * 0.72f, tv);
				for (int iu = 0; iu < 12; iu++) {
					float th = (float)iu * (6.283185307f / 12.0f);
					int id = (iv * 12 + iu) * 3;
					gam_pts[id + 0] = nck->hx + cosf(th) * rx;
					gam_pts[id + 1] = nck->hy + sinf(th) * ry;
					gam_pts[id + 2] = z0;
				}
			}
			mob_sd_add_beveled_shell(&gear_sd, gam_pts, 12, 2, 1, nck->r0 * 0.085f, 1u,
			                         MOB_BIPED_NECK, MOB_BIPED_CHEST, 0.75f,
			                         MOB_MAT_LEATHER, MOB_PAL_BAKED, MOB_TILE_LEATHER,
			                         1.6f, 0.22f, 0.18f, 0.16f, 0.86f, 0.42f);

			/* Hard-surface standing steel gorget seated snugly over sloped trapezius & breastplate top */
			float gor_pts[16 * 3 * 3];
			for (int iv = 0; iv < 3; iv++) {
				float tv = (float)iv * 0.5f;
				float rx = (iv == 0) ? (chs->r1 * 1.14f) : (iv == 1 ? nck->r0 * 1.44f : nck->r0 * 1.20f);
				float ry = (iv == 0) ? (chs->r1 * 0.90f) : (iv == 1 ? nck->r0 * 1.22f : nck->r0 * 1.10f);
				float z0 = mob_lerpf(chs->tz - nck->r0 * 0.26f, nck->hz + nck->r0 * 0.68f, tv);
				for (int iu = 0; iu < 16; iu++) {
					float th = (float)iu * (6.283185307f / 16.0f);
					float v_dip = fmaxf(0.0f, sinf(th));
					int id = (iv * 16 + iu) * 3;
					gor_pts[id + 0] = nck->hx + cosf(th) * rx;
					gor_pts[id + 1] = mob_lerpf(chs->ty, nck->hy, tv) + sinf(th) * ry;
					gor_pts[id + 2] = z0 - nck->r0 * (iv == 0 ? 0.34f : 0.10f) * v_dip * v_dip;
				}
			}
			mob_sd_add_beveled_shell(&plate_sd, gor_pts, 16, 3, 1, nck->r0 * 0.10f, 3u,
			                         MOB_BIPED_CHEST, MOB_BIPED_NECK, 0.74f,
			                         MOB_MAT_METAL, MOB_PAL_TERTIARY, MOB_TILE_TRIM_ARMOR,
			                         1.1f, 0.92f, 0.93f, 0.96f, 0.96f, 0.28f);
		} else {
			/* Open-Front Folded V-Neck Tunic Shawl Collar leaving throat naturally open at +Y */
			float col_pts[13 * 3 * 3];
			for (int iv = 0; iv < 3; iv++) {
				float tv = (float)iv * 0.5f; /* 0 = outer folded lapel -> 1 = raised neck rim */
				float rx = mob_lerpf(nck->r0 * 1.92f, nck->r0 * 1.28f, tv);
				float ry = mob_lerpf(chs->r0 * 0.98f, nck->r0 * 1.18f, tv);
				float z0 = mob_lerpf(chs->tz - nck->r0 * 0.26f, nck->hz + nck->r0 * 0.56f, tv);
				for (int iu = 0; iu < 13; iu++) {
					float tu = (float)iu / 12.0f;
					/* Sweep from front-left lapel (1.88 rad) around back (3*pi/2) to front-right lapel (7.543 rad) */
					float th = mob_lerpf(1.88f, 7.543f, tu);
					float v_front = fmaxf(0.0f, sinf(th));
					float v_notch = v_front * v_front;
					int id = (iv * 13 + iu) * 3;
					col_pts[id + 0] = nck->hx + cosf(th) * rx;
					col_pts[id + 1] = mob_lerpf(chs->ty, nck->hy, tv) + sinf(th) * ry + nck->r0 * 0.14f * v_notch;
					col_pts[id + 2] = z0 - nck->r0 * (0.52f - 0.16f * tv) * v_notch;
				}
			}
			mob_sd_add_beveled_shell(&gear_sd, col_pts, 13, 3, 0, nck->r0 * 0.10f, 2u,
			                         MOB_BIPED_CHEST, MOB_BIPED_NECK, 0.72f,
			                         top_mat, MOB_PAL_TERTIARY,
			                         (top_mat == MOB_MAT_CLOTH) ? MOB_TILE_TRIM_CLOTH : top_tile,
			                         1.3f, 0.80f, 0.78f, 0.76f, 0.94f, 0.44f);

			/* Warm cream linen undershirt V-plastron tucked cleanly inside the open V-collar */
			float lin_pts[5 * 3 * 3];
			for (int iv = 0; iv < 3; iv++) {
				float tv = (float)iv * 0.5f;
				float z_l = mob_lerpf(chs->tz - nck->r0 * 0.46f, nck->hz + nck->r0 * 0.32f, tv);
				float w_l = nck->r0 * mob_lerpf(0.24f, 0.74f, tv);
				float y_l = mob_lerpf(chs->ty + chs->r0 * 0.99f, nck->hy + nck->r0 * 1.18f, tv)
				          + (iv == 1 ? nck->r0 * 0.22f : 0.0f);
				for (int iu = 0; iu < 5; iu++) {
					float u_s = 1.0f - 2.0f * ((float)iu * 0.25f); /* +1 -> -1 => +Y outward */
					int id = (iv * 5 + iu) * 3;
					lin_pts[id + 0] = nck->hx + u_s * w_l;
					lin_pts[id + 1] = y_l + nck->r0 * 0.08f * (1.0f - u_s * u_s);
					lin_pts[id + 2] = z_l;
				}
			}
			mob_sd_add_beveled_shell(&gear_sd, lin_pts, 5, 3, 0, nck->r0 * 0.036f, 1u,
			                         MOB_BIPED_CHEST, MOB_BIPED_NECK, 0.76f,
			                         MOB_MAT_CLOTH, MOB_PAL_BAKED, MOB_TILE_CLOTH,
			                         2.2f, 0.84f, 0.80f, 0.72f, 0.94f, 0.54f);

			/* Open-Front Draped Fur/Wool Shoulder Capelet (wraps back & outer shoulders cleanly above sleeves) */
			if (dna->arch.biped.garment_top == 1u || dna->arch.biped.cloak_len > 0u) {
				float m_pts[11 * 3 * 3];
				for (int iv = 0; iv < 3; iv++) {
					float tv = (float)iv * 0.5f; /* 0 = draped outer hem -> 1 = collar root */
					float rx = mob_lerpf(chs->r0 * 1.66f, nck->r0 * 1.46f, tv);
					float ry = mob_lerpf(chs->r0 * 1.12f, nck->r0 * 1.24f, tv);
					float z_m = mob_lerpf(chs->tz - chs->r0 * 0.72f, nck->hz + nck->r0 * 0.46f, tv);
					for (int iu = 0; iu < 11; iu++) {
						/* Swept back from front shoulder seam (2.42 rad) around back (-pi/2) to 7.00 rad */
						float tu = (float)iu / 10.0f;
						float th = mob_lerpf(2.42f, 7.00f, tu);
						float back_f = fmaxf(0.0f, -sinf(th));
						float drop_z = -chs->r0 * 0.46f * back_f * (1.0f - tv);
						int id = (iv * 11 + iu) * 3;
						m_pts[id + 0] = cosf(th) * rx;
						m_pts[id + 1] = mob_lerpf(chs->ty, nck->hy, tv) + sinf(th) * ry;
						m_pts[id + 2] = z_m + drop_z;
					}
				}
				int is_fur_m = (dna->arch.biped.garment_top == 1u);
				mob_sd_add_beveled_shell(&gear_sd, m_pts, 11, 3, 0, chs->r0 * 0.11f, 2u,
				                         MOB_BIPED_CHEST, MOB_BIPED_NECK, 0.84f,
				                         is_fur_m ? MOB_MAT_WOOL : MOB_MAT_CLOTH,
				                         MOB_PAL_BAKED,
				                         is_fur_m ? MOB_TILE_WOOL : MOB_TILE_TRIM_CLOTH,
				                         1.6f,
				                         is_fur_m ? 0.32f : 0.25f,
				                         is_fur_m ? 0.26f : 0.23f,
				                         is_fur_m ? 0.20f : 0.21f,
				                         0.92f, 0.44f);
			}
		}

		/* 3b. Grounded Nordic tunic skirt OR tapered Archmage robe OR dark arming surcoat under plate */
		if (dna->arch.biped.garment_bottom == 1u) {
			float robe_bot = mob_lerpf(ll->tz, ll->hz, 0.24f);
			mob_emit_layered_skirt(out, pel->tx, pel->ty, pel->tz, robe_bot,
			                       pel->r1 * 1.16f, pel->r1 * 0.84f,
			                       pel->r0 * 1.56f, pel->r0 * 1.24f,
			                       0.036f, MOB_BIPED_PELVIS, MOB_BIPED_SPINE_LO,
			                       MOB_MAT_CLOTH, MOB_PAL_ACCENT, 0.96f, 0.96f, 0.96f);
		} else {
			float hem_bot = mob_lerpf(lu->hz, lu->tz, 0.36f);
			uint8_t sk_mat = is_plate ? MOB_MAT_CLOTH : top_mat;
			uint8_t sk_pal = is_plate ? MOB_PAL_BAKED : MOB_PAL_TERTIARY;
			float sk_r = is_plate ? 0.25f : 0.95f;
			float sk_g = is_plate ? 0.22f : 0.95f;
			float sk_b = is_plate ? 0.20f : 0.95f;
			mob_emit_layered_skirt(out, pel->tx, pel->ty, pel->tz, hem_bot,
			                       pel->r1 * 1.14f, pel->r1 * 0.84f,
			                       pel->r0 * 1.40f, pel->r0 * 1.10f,
			                       0.024f, MOB_BIPED_PELVIS, MOB_BIPED_SPINE_LO,
			                       sk_mat, sk_pal, sk_r, sk_g, sk_b);
		}

		/* 3c. Cinched stitched leather waist belt + hard-surface brass buckle + right-hip leather pouch */
		{
			int is_baby_sash = (age < 0.18f);
			float bh = pel->r1 * (is_baby_sash ? 0.15f : 0.22f);
			float b_rx0 = is_plate ? (pel->r1 * 1.25f) : (pel->r1 * 1.16f);
			float b_ry0 = is_plate ? (pel->r1 * 0.92f) : (pel->r1 * 0.85f);
			float b_pts[12 * 3 * 3];
			for (int iv = 0; iv < 3; iv++) {
				float tv = (float)iv * 0.5f;
				float z_b = pel->tz + mob_lerpf(-bh, bh, tv);
				float swell = 1.0f + 0.015f * sinf(tv * 3.1415926f);
				float rx = b_rx0 * swell;
				float ry = b_ry0 * swell;
				for (int iu = 0; iu < 12; iu++) {
					float th = (float)iu * (6.283185307f / 12.0f);
					int id = (iv * 12 + iu) * 3;
					b_pts[id + 0] = pel->tx + cosf(th) * rx;
					b_pts[id + 1] = pel->ty + sinf(th) * ry;
					b_pts[id + 2] = z_b;
				}
			}
			mob_sd_add_beveled_shell(&gear_sd, b_pts, 12, 3, 1, pel->r1 * 0.085f, 2u,
			                         MOB_BIPED_PELVIS, MOB_BIPED_SPINE_LO, 0.68f,
			                         is_baby_sash ? MOB_MAT_CLOTH : MOB_MAT_LEATHER,
			                         MOB_PAL_BAKED,
			                         is_baby_sash ? MOB_TILE_CLOTH : MOB_TILE_LEATHER,
			                         1.4f, 0.34f, 0.24f, 0.16f, 0.92f, 0.44f);

			if (!is_baby_sash) {
				/* Crisp non-subdivided forged brass buckle frame on +Y waist */
				float bk_pts[4 * 3 * 3];
				float bkx = bh * 1.18f, bkz = bh * 1.12f;
				float bky = pel->ty + b_ry0 * 1.05f;
				for (int iv = 0; iv < 3; iv++) {
					float vz = ((float)iv - 1.0f) * bkz;
					for (int iu = 0; iu < 4; iu++) {
						float u_s = 1.0f - 2.0f * ((float)iu / 3.0f);
						int id = (iv * 4 + iu) * 3;
						bk_pts[id + 0] = pel->tx + u_s * bkx;
						bk_pts[id + 1] = bky + bh * 0.18f * (1.0f - u_s * u_s);
						bk_pts[id + 2] = pel->tz + vz;
					}
				}
				mob_sd_add_beveled_shell(&plate_sd, bk_pts, 4, 3, 0, bh * 0.30f, 3u,
				                         MOB_BIPED_PELVIS, MOB_BIPED_SPINE_LO, 0.68f,
				                         MOB_MAT_METAL, MOB_PAL_BAKED, MOB_TILE_METAL,
				                         0.6f, 0.84f, 0.68f, 0.34f, 0.98f, 0.36f);

				/* Stitched leather hip pouch slung on the right-front belt to break waist symmetry */
				float pch_ang = 0.68f;
				float px0 = pel->tx + cosf(pch_ang) * (b_rx0 + bh * 0.65f);
				float py0 = pel->ty + sinf(pch_ang) * (b_ry0 + bh * 0.55f);
				float pz0 = pel->tz - bh * 1.15f;
				mob_sd_ring_t pouch[3] = {
					{ px0, py0, pz0 - bh * 1.15f, bh * 0.92f, bh * 0.56f, 0.0f, 0.0f,
					  MOB_BIPED_PELVIS, MOB_BIPED_SPINE_LO, 0.88f, 1u,
					  MOB_MAT_LEATHER, MOB_PAL_BAKED, MOB_TILE_LEATHER, 1.5f, 0.42f, 0.28f, 0.18f, 0.86f, 0.0f, 0.0f },
					{ px0, py0, pz0,              bh * 1.06f, bh * 0.66f, 0.0f, 0.5f,
					  MOB_BIPED_PELVIS, MOB_BIPED_SPINE_LO, 0.88f, 0u,
					  MOB_MAT_LEATHER, MOB_PAL_BAKED, MOB_TILE_LEATHER, 1.5f, 0.48f, 0.33f, 0.21f, 0.94f, 0.0f, 0.0f },
					{ px0, py0, pz0 + bh * 0.95f, bh * 0.90f, bh * 0.50f, 0.0f, 1.0f,
					  MOB_BIPED_PELVIS, MOB_BIPED_SPINE_LO, 0.88f, 2u,
					  MOB_MAT_LEATHER, MOB_PAL_BAKED, MOB_TILE_LEATHER, 1.5f, 0.36f, 0.24f, 0.15f, 0.90f, 0.0f, 0.0f }
				};
				mob_sd_add_profile_loft(&gear_sd, pouch, 3, 6, NULL, NULL, NULL,
				                        -sinf(pch_ang), cosf(pch_ang), 0.0f, 1, 1, 0.12f, 0.12f, NULL, NULL);
			}
		}

		/* 3d. Hard-Surface Multi-Piece Forged Plate Armor (0-Subdiv plate_sd: sharp facets + dark shadow gaps) */
		if (is_plate) {
			float z_waist_p = pel->tz;
			float z_mid_p   = mob_lerpf(pel->tz, chs->tz, 0.42f);
			float z_hi_p    = chs->tz + chs->r1 * 0.04f;

			/* 3d-i. Upper Forged Steel Breastplate (6 smooth vertical rings, central sagittal keel, crisp lower V-edge) */
			{
				static const float k_bp_rx[6] = { 1.32f, 1.40f, 1.45f, 1.44f, 1.33f, 1.18f };
				static const float k_bp_ry[6] = { 0.92f, 0.97f, 1.01f, 1.00f, 0.92f, 0.82f };
				float bp_pts[16 * 6 * 3];
				for (int iv = 0; iv < 6; iv++) {
					float tv = (float)iv / 5.0f;
					float r_ref = (iv == 5) ? chs->r1 : mob_lerpf(chs->r0, chs->r1, tv * tv);
					float rx = r_ref * k_bp_rx[iv];
					float ry = r_ref * k_bp_ry[iv];
					float zc = mob_lerpf(z_mid_p, z_hi_p, tv);
					float yc = mob_lerpf(pel->ty, chs->ty, 0.42f + 0.58f * tv);
					float keel_w = (iv == 5) ? 0.35f : (iv == 4 ? 0.72f : 1.0f);
					for (int iu = 0; iu < 16; iu++) {
						float th = (float)iu * (6.283185307f / 16.0f);
						float st_f = fmaxf(0.0f, sinf(th));
						/* Crisp medieval central sternum ridge (triangular peak at th=pi/2) */
						float keel_p = chs->r0 * (0.095f * (1.0f - fabsf(cosf(th))) * st_f * keel_w);
						float z_v = (iv == 0) ? (-chs->r0 * 0.16f * st_f * st_f)
						          : ((iv == 5) ? (-chs->r1 * 0.20f * st_f * st_f) : 0.0f);
						int id = (iv * 16 + iu) * 3;
						bp_pts[id + 0] = cosf(th) * rx;
						bp_pts[id + 1] = yc + sinf(th) * ry + keel_p;
						bp_pts[id + 2] = zc + z_v;
					}
				}
				mob_sd_add_beveled_shell(&plate_sd, bp_pts, 16, 6, 1, chs->r0 * 0.068f, 3u,
				                         MOB_BIPED_CHEST, MOB_BIPED_SPINE_LO, 0.88f,
				                         MOB_MAT_METAL, MOB_PAL_TERTIARY, MOB_TILE_METAL,
				                         1.4f, 0.96f, 0.97f, 1.00f, 0.98f, 0.28f);
			}

			/* 3d-ii. Lower Overlapping Plackart (tucked cleanly beneath upper breastplate edge down to waist) */
			{
				float pl_pts[16 * 3 * 3];
				for (int iv = 0; iv < 3; iv++) {
					float tv = (float)iv * 0.5f;
					float rx = mob_lerpf(pel->r1 * 1.24f, chs->r0 * 1.28f, tv);
					float ry = mob_lerpf(pel->r1 * 0.90f, chs->r0 * 0.90f, tv);
					float zc = mob_lerpf(z_waist_p, z_mid_p + chs->r0 * 0.08f, tv);
					float yc = mob_lerpf(pel->ty, chs->ty, tv * 0.45f);
					for (int iu = 0; iu < 16; iu++) {
						float th = (float)iu * (6.283185307f / 16.0f);
						float st_f = fmaxf(0.0f, sinf(th));
						float keel_p = chs->r0 * 0.060f * (1.0f - fabsf(cosf(th))) * st_f;
						int id = (iv * 16 + iu) * 3;
						pl_pts[id + 0] = cosf(th) * rx;
						pl_pts[id + 1] = yc + sinf(th) * ry + keel_p;
						pl_pts[id + 2] = zc + (iv == 2 ? chs->r0 * 0.06f * st_f * st_f : 0.0f);
					}
				}
				mob_sd_add_beveled_shell(&plate_sd, pl_pts, 16, 3, 1, chs->r0 * 0.056f, 3u,
				                         MOB_BIPED_SPINE_LO, MOB_BIPED_CHEST, 0.72f,
				                         MOB_MAT_METAL, MOB_PAL_TERTIARY, MOB_TILE_TRIM_ARMOR,
				                         1.0f, 0.88f, 0.89f, 0.92f, 0.94f, 0.28f);
			}

			/* 3d-iii. 3-Lame Articulated Stepped Waist Fauld (overlapping horizontal hoops with shadow steps) */
			for (int fl = 0; fl < 3; fl++) {
				float f_pts[16 * 2 * 3];
				float z_top_f = z_waist_p - pel->r1 * (0.04f + (float)fl * 0.22f);
				float z_bot_f = z_top_f - pel->r1 * 0.25f;
				float rx_top  = pel->r1 * (1.24f + (float)fl * 0.09f);
				float rx_bot  = pel->r1 * (1.35f + (float)fl * 0.11f);
				float ry_top  = pel->r1 * (0.91f + (float)fl * 0.07f);
				float ry_bot  = pel->r1 * (1.00f + (float)fl * 0.08f);
				for (int iv = 0; iv < 2; iv++) {
					float tv = (float)iv;
					float rx = mob_lerpf(rx_bot, rx_top, tv);
					float ry = mob_lerpf(ry_bot, ry_top, tv);
					float zp = mob_lerpf(z_bot_f, z_top_f, tv);
					for (int iu = 0; iu < 16; iu++) {
						float th = (float)iu * (6.283185307f / 16.0f);
						float st_f = fmaxf(0.0f, sinf(th));
						int id = (iv * 16 + iu) * 3;
						f_pts[id + 0] = pel->tx + cosf(th) * rx;
						f_pts[id + 1] = pel->ty + sinf(th) * ry;
						f_pts[id + 2] = zp - pel->r1 * 0.08f * st_f * st_f;
					}
				}
				float ftone = 0.92f - 0.04f * (float)fl;
				mob_sd_add_beveled_shell(&plate_sd, f_pts, 16, 2, 1, pel->r1 * 0.065f, 3u,
				                         MOB_BIPED_PELVIS, MOB_BIPED_SPINE_LO, 0.78f,
				                         MOB_MAT_METAL, MOB_PAL_TERTIARY, MOB_TILE_TRIM_ARMOR,
				                         1.2f, ftone, ftone * 1.01f, ftone * 1.03f, 0.94f, 0.26f);
			}

			/* 3d-iv. Crossed Flat Stitched Leather Baldrick Harness wrapping over shoulders + Forged Brass Buckle */
			static const float strap_u[4] = { 1.0f,  1.0f, -1.0f, -1.0f };
			static const float strap_v[4] = { -1.0f, 1.0f,  1.0f, -1.0f };
			static const uint8_t strap_cr[4] = { 3u, 3u, 3u, 3u };
			for (int st_dir = -1; st_dir <= 1; st_dir += 2) {
				float sd_f = (float)st_dir;
				mob_sd_ring_t strap[6];
				for (int s = 0; s < 6; s++) {
					float t = (float)s / 5.0f;
					float t_front = mob_clampf(t / 0.80f, 0.0f, 1.0f);
					float sx_p = sd_f * mob_lerpf(-pel->r1 * 1.04f, chs->r1 * 0.76f, t_front);
					float sz_p = mob_lerpf(pel->tz + chs->r0 * 0.02f, chs->tz + chs->r1 * 0.06f, t_front);
					float sy_c = mob_lerpf(pel->ty, chs->ty, t_front);
					float rx_s = mob_lerpf(pel->r1 * 1.24f, chs->r0 * 1.42f, sinf(t_front * 2.2f + 0.25f));
					float ry_s = mob_lerpf(pel->r1 * 0.92f, chs->r0 * 1.00f, sinf(t_front * 2.2f + 0.25f));
					float nx_f = mob_clampf(sx_p / (rx_s + 1e-4f), -0.94f, 0.94f);
					float keel_s = chs->r0 * 0.082f * (1.0f - fabsf(nx_f));
					float sy_p = sy_c + sqrtf(mob_clampf(1.0f - nx_f * nx_f, 0.05f, 1.0f)) * ry_s + keel_s + chs->r0 * (st_dir > 0 ? 0.024f : 0.014f);
					if (s == 5) {
						/* Tuck strap cleanly over top of trapezius toward upper back */
						sy_p = chs->ty - chs->r1 * 0.35f;
						sz_p = chs->tz + chs->r1 * 0.04f;
					} else if (s == 4) {
						sy_p = chs->ty + chs->r1 * 0.54f;
						sz_p = chs->tz + chs->r1 * 0.07f;
					}
					strap[s] = (mob_sd_ring_t){
						sx_p, sy_p, sz_p,
						chs->r0 * 0.016f, chs->r0 * 0.095f, 0.0f, t,
						MOB_BIPED_CHEST, MOB_BIPED_SPINE_LO, mob_lerpf(0.25f, 0.95f, t_front), 2u,
						MOB_MAT_LEATHER, MOB_PAL_BAKED, MOB_TILE_LEATHER, 1.8f,
						0.36f, 0.22f, 0.13f, 0.92f, 0.0f, 0.0f
					};
				}
				mob_sd_add_profile_loft(&plate_sd, strap, 6, 4, strap_u, strap_v, strap_cr,
				                        0.0f, 1.0f, 0.0f, 1, 1, 0.02f, 0.02f, NULL, NULL);
			}
			/* Central Forged Brass Harness Buckle at Sternum Crossing */
			{
				float cb_z = mob_lerpf(pel->tz, chs->tz, 0.56f);
				float cb_y = mob_lerpf(pel->ty, chs->ty, 0.56f) + chs->r0 * 1.11f;
				float cbx  = chs->r0 * 0.16f, cbz = chs->r0 * 0.14f;
				float cb_pts[4 * 3 * 3];
				for (int iv = 0; iv < 3; iv++) {
					float vz = ((float)iv - 1.0f) * cbz;
					for (int iu = 0; iu < 4; iu++) {
						float u_s = 1.0f - 2.0f * ((float)iu / 3.0f);
						int id = (iv * 4 + iu) * 3;
						cb_pts[id + 0] = u_s * cbx;
						cb_pts[id + 1] = cb_y + chs->r0 * 0.028f * (1.0f - u_s * u_s);
						cb_pts[id + 2] = cb_z + vz;
					}
				}
				mob_sd_add_beveled_shell(&plate_sd, cb_pts, 4, 3, 0, chs->r0 * 0.032f, 3u,
				                         MOB_BIPED_CHEST, MOB_BIPED_CHEST, 1.0f,
				                         MOB_MAT_METAL, MOB_PAL_BAKED, MOB_TILE_METAL,
				                         0.6f, 0.86f, 0.70f, 0.34f, 0.98f, 0.34f);
			}

			/* 3d-v. 2-Lame Articulated Front-Hip Tasset Plates hanging beneath fauld over dark arming coat */
			for (int side = 0; side < 2; side++) {
				uint8_t b_lg = (side == 0) ? MOB_BIPED_LEG_L_UP : MOB_BIPED_LEG_R_UP;
				float sx = (side == 0) ? -1.0f : 1.0f;
				float z_t0 = pel->tz - pel->r1 * 0.62f;
				float z_t2 = mob_lerpf(lu->hz, lu->tz, 0.42f);
				for (int tl = 0; tl < 2; tl++) {
					float z_top = mob_lerpf(z_t0, z_t2, (float)tl * 0.46f);
					float z_bot = mob_lerpf(z_t0, z_t2, (float)(tl + 1) * 0.50f);
					float t_pts[5 * 2 * 3];
					for (int iv = 0; iv < 2; iv++) {
						float tv = (float)iv;
						float zp = mob_lerpf(z_bot, z_top, tv);
						float rx_t = pel->r0 * (1.42f + 0.06f * (float)tl + 0.05f * (1.0f - tv));
						float ry_t = pel->r0 * (1.12f + 0.05f * (float)tl + 0.04f * (1.0f - tv));
						for (int iu = 0; iu < 5; iu++) {
							float tu = (float)iu * 0.25f;
							float ang = (side == 0)
							          ? mob_lerpf(1.76f, 2.74f, tu)
							          : mob_lerpf(0.40f, 1.38f, tu);
							int id = (iv * 5 + iu) * 3;
							t_pts[id + 0] = pel->tx + cosf(ang) * rx_t + sx * pel->r0 * 0.02f;
							t_pts[id + 1] = pel->ty + sinf(ang) * ry_t;
							t_pts[id + 2] = zp;
						}
					}
					float tt = 0.92f - 0.05f * (float)tl;
					mob_sd_add_beveled_shell(&plate_sd, t_pts, 5, 2, 0, pel->r1 * 0.060f, 3u,
					                         MOB_BIPED_PELVIS, b_lg, 0.58f,
					                         MOB_MAT_METAL, MOB_PAL_TERTIARY, MOB_TILE_TRIM_ARMOR,
					                         1.0f, tt, tt * 1.01f, tt * 1.03f, 0.95f, 0.28f);
				}
			}

			/* 3d-vi. 3-Lame Articulated Overlapping Deltoid Pauldrons + Elbow Couters + Angled Vambraces */
			for (int side = 0; side < 2; side++) {
				uint8_t b_cl = (side == 0) ? MOB_BIPED_CLAVICLE_L : MOB_BIPED_CLAVICLE_R;
				uint8_t b_up = (side == 0) ? MOB_BIPED_ARM_L_UP   : MOB_BIPED_ARM_R_UP;
				uint8_t b_lo = (side == 0) ? MOB_BIPED_ARM_L_LO   : MOB_BIPED_ARM_R_LO;
				const mob_bone_t *cl = &skel.bones[b_cl];
				const mob_bone_t *au = &skel.bones[b_up];
				const mob_bone_t *al = &skel.bones[b_lo];
				float sx = (side == 0) ? -1.0f : 1.0f;
				float pr = au->r0 * 1.32f;

				/* 3 cascading overlapping domed steel lames wrapping smoothly over the deltoid */
				static const float k_pt0[3] = { 0.00f, 0.16f, 0.34f };
				static const float k_pt1[3] = { 0.24f, 0.42f, 0.58f };
				static const float k_prm[3] = { 1.06f, 0.98f, 0.90f };
				static const float k_pof[3] = { 0.12f, 0.10f, 0.08f };
				for (int lame = 0; lame < 3; lame++) {
					float p_pts[6 * 3 * 3];
					for (int iv = 0; iv < 3; iv++) {
						float tv = (float)iv * 0.5f;
						float ts = mob_lerpf(k_pt0[lame], k_pt1[lame], tv);
						float cx_c = (lame == 0 && iv == 0)
						           ? (cl->tx - sx * pr * 0.18f)
						           : (mob_lerpf(au->hx, au->tx, ts) + sx * pr * k_pof[lame]);
						float cy = mob_lerpf(au->hy, au->ty, ts);
						float cz = (lame == 0 && iv == 0)
						         ? (cl->tz + pr * 0.36f)
						         : (mob_lerpf(au->hz, au->tz, ts) + (lame == 0 ? pr * 0.14f : 0.0f));
						float r_dom = pr * k_prm[lame] * mob_lerpf(0.86f, 0.98f, tv);
						for (int iu = 0; iu < 6; iu++) {
							float tu = (float)iu * 0.20f;
							float ang = (side == 0 ? 1.0f : -1.0f) * mob_lerpf(-1.32f, 1.32f, tu);
							int id = (iv * 6 + iu) * 3;
							p_pts[id + 0] = cx_c + sx * cosf(ang) * r_dom * (lame == 0 && iv == 0 ? 0.52f : 0.88f);
							p_pts[id + 1] = cy + sinf(ang) * r_dom * 0.94f;
							p_pts[id + 2] = cz + cosf(ang) * pr * 0.10f * (1.0f - 0.50f * tv);
						}
					}
					float tone = 0.98f - 0.05f * (float)lame;
					mob_sd_add_beveled_shell(&plate_sd, p_pts, 6, 3, 0, pr * 0.085f, 3u,
					                         (lame == 0) ? b_cl : b_up,
					                         (lame == 0) ? b_up : b_cl,
					                         (lame == 0) ? 0.65f : 0.88f,
					                         MOB_MAT_METAL, MOB_PAL_TERTIARY, MOB_TILE_TRIM_ARMOR,
					                         1.0f, tone, tone * 1.01f, tone * 1.03f, 0.98f, 0.26f);
				}

				/* Crisp Forged Steel Elbow Couter (snug domed cup seated flush around outer/rear elbow joint) */
				{
					float cr_e = al->r0 * 1.02f;
					float c_pts[5 * 3 * 3];
					for (int iv = 0; iv < 3; iv++) {
						float tv = (float)iv * 0.5f;
						float z_e = al->hz + mob_lerpf(-cr_e * 0.48f, cr_e * 0.48f, tv);
						float bulge = 1.0f + 0.10f * sinf(tv * 3.1415926f);
						for (int iu = 0; iu < 5; iu++) {
							float tu = (float)iu * 0.25f;
							float ang = (side == 0 ? 1.0f : -1.0f) * mob_lerpf(-1.38f, 1.38f, tu);
							int id = (iv * 5 + iu) * 3;
							c_pts[id + 0] = al->hx + sx * cr_e * (0.04f + 0.86f * cosf(ang)) * bulge;
							c_pts[id + 1] = al->hy - cr_e * 0.10f + sinf(ang) * cr_e * 0.92f;
							c_pts[id + 2] = z_e;
						}
					}
					mob_sd_add_beveled_shell(&plate_sd, c_pts, 5, 3, 0, cr_e * 0.095f, 3u,
					                         b_lo, b_up, 0.62f,
					                         MOB_MAT_METAL, MOB_PAL_TERTIARY, MOB_TILE_TRIM_ARMOR,
					                         1.0f, 0.94f, 0.95f, 0.98f, 0.96f, 0.28f);
				}

				/* Hard-surface Steel Vambrace (iv=0 wrist -> iv=2 upper forearm, raised outer ridge) */
				{
					float v_pts[10 * 3 * 3];
					for (int iv = 0; iv < 3; iv++) {
						float tb = mob_lerpf(0.92f, 0.32f, (float)iv * 0.5f);
						float cx = mob_lerpf(al->hx, al->tx, tb);
						float cy = mob_lerpf(al->hy, al->ty, tb);
						float cz = mob_lerpf(al->hz, al->tz, tb);
						float rr = mob_lerpf(al->r0, al->r1, tb) * 1.12f;
						for (int iu = 0; iu < 10; iu++) {
							float th = (float)iu * (6.283185307f / 10.0f);
							float outer_r = fmaxf(0.0f, cosf(th) * sx);
							float ridge = rr * 0.16f * outer_r * outer_r;
							int id = (iv * 10 + iu) * 3;
							v_pts[id + 0] = cx + cosf(th) * (rr * 0.96f + ridge);
							v_pts[id + 1] = cy + sinf(th) * rr * 1.04f;
							v_pts[id + 2] = cz;
						}
					}
					mob_sd_add_beveled_shell(&plate_sd, v_pts, 10, 3, 1, al->r1 * 0.11f, 3u,
					                         b_lo, b_lo, 1.0f,
					                         MOB_MAT_METAL, MOB_PAL_TERTIARY, MOB_TILE_TRIM_ARMOR,
					                         1.0f, 0.94f, 0.95f, 0.98f, 0.96f, 0.28f);
				}
			}
		} else if (dna->arch.biped.garment_top == 1u) {
			/* Stitched leather forearm bracers for ranger / warrior builds */
			for (int side = 0; side < 2; side++) {
				uint8_t b_lo = (side == 0) ? MOB_BIPED_ARM_L_LO : MOB_BIPED_ARM_R_LO;
				const mob_bone_t *al = &skel.bones[b_lo];
				float v_pts[8 * 3 * 3];
				for (int iv = 0; iv < 3; iv++) {
					float tb = mob_lerpf(0.90f, 0.42f, (float)iv * 0.5f);
					float cx = mob_lerpf(al->hx, al->tx, tb);
					float cy = mob_lerpf(al->hy, al->ty, tb);
					float cz = mob_lerpf(al->hz, al->tz, tb);
					float rr = mob_lerpf(al->r0, al->r1, tb) * 1.08f;
					for (int iu = 0; iu < 8; iu++) {
						float th = (float)iu * (6.283185307f / 8.0f);
						int id = (iv * 8 + iu) * 3;
						v_pts[id + 0] = cx + cosf(th) * rr * 0.96f;
						v_pts[id + 1] = cy + sinf(th) * rr * 1.04f;
						v_pts[id + 2] = cz;
					}
				}
				mob_sd_add_beveled_shell(&gear_sd, v_pts, 8, 3, 1, al->r1 * 0.10f, 2u,
				                         b_lo, b_lo, 1.0f,
				                         MOB_MAT_LEATHER, MOB_PAL_TERTIARY, MOB_TILE_LEATHER,
				                         1.4f, 0.84f, 0.78f, 0.72f, 0.94f, 0.56f);
			}
		}

		/* 3e. Folded leather boot cuffs at calf top (skip bulky cuffs on infants) */
		if (age >= 0.16f) {
			for (int side = 0; side < 2; side++) {
				uint8_t b_lo = (side == 0) ? MOB_BIPED_LEG_L_LO : MOB_BIPED_LEG_R_LO;
				const mob_bone_t *cl = &skel.bones[b_lo];
				float cf_pts[8 * 3 * 3];
				for (int iv = 0; iv < 3; iv++) {
					float tb = mob_lerpf(0.62f, 0.44f, (float)iv * 0.5f);
					float cx = mob_lerpf(cl->hx, cl->tx, tb);
					float cy = mob_lerpf(cl->hy, cl->ty, tb);
					float cz = mob_lerpf(cl->hz, cl->tz, tb);
					float rr = mob_lerpf(cl->r0, cl->r1, tb) * mob_lerpf(1.06f, 1.15f, (float)iv * 0.5f);
					for (int iu = 0; iu < 8; iu++) {
						float th = (float)iu * (6.283185307f / 8.0f);
						int id = (iv * 8 + iu) * 3;
						cf_pts[id + 0] = cx + cosf(th) * rr * 1.02f;
						cf_pts[id + 1] = cy + sinf(th) * rr * 1.06f;
						cf_pts[id + 2] = cz;
					}
				}
				mob_sd_add_beveled_shell(&gear_sd, cf_pts, 8, 3, 1, cl->r0 * 0.10f, 2u,
				                         b_lo, b_lo, 1.0f,
				                         MOB_MAT_LEATHER, MOB_PAL_ACCENT, MOB_TILE_LEATHER,
				                         1.5f, 0.56f, 0.52f, 0.48f, 0.90f, 0.52f);
			}
		}

		if (gear_sd.quad_count > 0u) {
			mob_sd_subdivide(&gear_sd, 1);
			mob_sd_emit_mesh(&gear_sd, out);
		}
		mob_sd_free(&gear_sd);

		/* Emit hard-surface plate armor with ZERO subdivision passes so edges stay crisp & forged */
		if (plate_sd.quad_count > 0u)
			mob_sd_emit_mesh(&plate_sd, out);
		mob_sd_free(&plate_sd);

		/* 3f. Multi-strip folded draped cloak (when cloak_len > 0) */
		if (dna->arch.biped.cloak_len > 0u) {
			const mob_bone_t *clb = &skel.bones[MOB_BIPED_CLOAK];
			float w_top = clb->r0 * 1.15f;
			float w_bot = clb->r1 * 1.48f;
			float thick = head_r * 0.14f;
			float fold  = head_r * 0.24f;
			mob_emit_draped_cloak(out, clb->hz, clb->tz, clb->hy, clb->ty,
			                      w_top, w_bot, thick, fold,
			                      MOB_BIPED_CLOAK, MOB_BIPED_CLOAK_MID,
			                      MOB_BIPED_CLOAK_HEM, MOB_BIPED_CHEST,
			                      MOB_PAL_ACCENT, 0.90f, 0.90f, 0.90f);
		}
	}

	/* 4. Open-Faced Skyrim Headgear (Nordic Spangenhelm / Archmage Cowl) + Sculpted Hair & Beard */
	{
		float R = head_r;
		float baby_f = mob_head_smoothstep(0.32f, 0.04f, age);
		float hs_z = 1.15f - 0.10f * baby_f;

		mob_sd_mesh_t head_sd;
		mob_sd_init(&head_sd);
		uint32_t aniso_quad0 = 0u;

		if (dna->arch.biped.headgear == 2u) {
			/* 4a. Open-faced Nordic Steel Spangenhelm: 12-sided forged steel cranial dome
			 *     (crease=3u on brow rim so cap_start never shrinks) + cheekplates + spangen crest */
			mob_sd_ring_t bowl[4] = {
				{ hx, hy - R * 0.03f, hz + R * 0.24f,
				  R * 1.07f, R * 1.18f, 0.0f, 0.00f,
				  MOB_BIPED_HAIR, MOB_BIPED_HEAD, 0.92f, 3u,
				  MOB_MAT_METAL, MOB_PAL_BAKED, MOB_TILE_METAL, 0.65f, 0.74f, 0.78f, 0.84f, 0.96f, 0.0f, 0.0f },
				{ hx, hy - R * 0.06f, hz + R * 0.50f,
				  R * 1.08f, R * 1.19f, 0.0f, 0.30f,
				  MOB_BIPED_HAIR, MOB_BIPED_HEAD, 0.94f, 1u,
				  MOB_MAT_METAL, MOB_PAL_BAKED, MOB_TILE_METAL, 0.65f, 0.78f, 0.82f, 0.88f, 0.98f, 0.0f, 0.0f },
				{ hx, hy - R * 0.09f, hz + R * (0.88f * hs_z),
				  R * 0.96f, R * 1.08f, 0.0f, 0.70f,
				  MOB_BIPED_HAIR, MOB_BIPED_HEAD, 0.95f, 0u,
				  MOB_MAT_METAL, MOB_PAL_BAKED, MOB_TILE_METAL, 0.65f, 0.82f, 0.86f, 0.92f, 1.00f, 0.0f, 0.0f },
				{ hx, hy - R * 0.11f, hz + R * (1.14f * hs_z),
				  R * 0.54f, R * 0.62f, 0.0f, 1.00f,
				  MOB_BIPED_HAIR, MOB_BIPED_HEAD, 0.96f, 0u,
				  MOB_MAT_METAL, MOB_PAL_BAKED, MOB_TILE_METAL, 0.65f, 0.84f, 0.88f, 0.94f, 1.00f, 0.0f, 0.0f }
			};
			mob_sd_add_profile_loft(&head_sd, bowl, 4, 12, NULL, NULL, NULL,
			                        1.0f, 0.0f, 0.0f, 1, 1, 0.0f, 0.28f, NULL, NULL);

			/* Cheekplates & nape guard leaving wide 100-deg open front window for eyes/nose/beard */
			float ck_pts[9 * 4 * 3];
			for (int iv = 0; iv < 4; iv++) {
				float tv = (float)iv / 3.0f;
				float z_c = hz + R * mob_lerpf(-0.36f, 0.28f, tv);
				float rx  = R * mob_lerpf(0.95f, 1.05f, tv);
				float ry  = R * mob_lerpf(1.04f, 1.15f, tv);
				for (int iu = 0; iu < 9; iu++) {
					float tu = (float)iu / 8.0f;
					float u_ang = mob_lerpf(0.90f, 6.283185307f - 0.90f, tu);
					int id = (iv * 9 + iu) * 3;
					ck_pts[id + 0] = hx - sinf(u_ang) * rx;
					ck_pts[id + 1] = hy - R * 0.04f + cosf(u_ang) * ry;
					ck_pts[id + 2] = z_c;
				}
			}
			mob_sd_add_beveled_shell(&head_sd, ck_pts, 9, 4, 0, R * 0.070f, 2u,
			                         MOB_BIPED_HAIR, MOB_BIPED_HEAD, 0.92f,
			                         MOB_MAT_METAL, MOB_PAL_BAKED, MOB_TILE_METAL,
			                         0.65f, 0.72f, 0.76f, 0.82f, 0.96f, 0.66f);

			/* Forged bronze-trimmed steel nasal bar + central spangen crest */
			static const uint8_t cr4[4] = { 2u, 2u, 2u, 2u };
			mob_sd_ring_t crest[6] = {
				{ hx, hy + R * 1.14f, hz + R * 0.05f, R * 0.052f, R * 0.042f, 0.0f, 0.00f,
				  MOB_BIPED_HAIR, MOB_BIPED_HEAD, 0.95f, 2u,
				  MOB_MAT_METAL, MOB_PAL_BAKED, MOB_TILE_METAL, 0.6f, 0.90f, 0.86f, 0.76f, 0.96f, 0.0f, 0.0f },
				{ hx, hy + R * 1.16f, hz + R * 0.34f, R * 0.072f, R * 0.052f, 0.0f, 0.20f,
				  MOB_BIPED_HAIR, MOB_BIPED_HEAD, 0.95f, 1u,
				  MOB_MAT_METAL, MOB_PAL_BAKED, MOB_TILE_METAL, 0.6f, 0.92f, 0.88f, 0.78f, 0.98f, 0.0f, 0.0f },
				{ hx, hy + R * 0.82f, hz + R * (0.90f * hs_z), R * 0.080f, R * 0.060f, 0.0f, 0.45f,
				  MOB_BIPED_HAIR, MOB_BIPED_HEAD, 0.95f, 0u,
				  MOB_MAT_METAL, MOB_PAL_BAKED, MOB_TILE_METAL, 0.6f, 0.94f, 0.90f, 0.80f, 1.00f, 0.0f, 0.0f },
				{ hx, hy - R * 0.08f, hz + R * (1.20f * hs_z), R * 0.085f, R * 0.065f, 0.0f, 0.65f,
				  MOB_BIPED_HAIR, MOB_BIPED_HEAD, 0.95f, 0u,
				  MOB_MAT_METAL, MOB_PAL_BAKED, MOB_TILE_METAL, 0.6f, 0.94f, 0.90f, 0.80f, 1.00f, 0.0f, 0.0f },
				{ hx, hy - R * 0.94f, hz + R * (0.86f * hs_z), R * 0.078f, R * 0.058f, 0.0f, 0.84f,
				  MOB_BIPED_HAIR, MOB_BIPED_HEAD, 0.95f, 0u,
				  MOB_MAT_METAL, MOB_PAL_BAKED, MOB_TILE_METAL, 0.6f, 0.92f, 0.88f, 0.78f, 0.98f, 0.0f, 0.0f },
				{ hx, hy - R * 1.24f, hz + R * 0.24f, R * 0.062f, R * 0.045f, 0.0f, 1.00f,
				  MOB_BIPED_HAIR, MOB_BIPED_HEAD, 0.95f, 2u,
				  MOB_MAT_METAL, MOB_PAL_BAKED, MOB_TILE_METAL, 0.6f, 0.90f, 0.86f, 0.76f, 0.96f, 0.0f, 0.0f }
			};
			mob_sd_add_profile_loft(&head_sd, crest, 6, 4, NULL, NULL, cr4,
			                        1.0f, 0.0f, 0.0f, 1, 1, 0.25f, 0.25f, NULL, NULL);
			aniso_quad0 = head_sd.quad_count;
		} else if (dna->arch.biped.headgear == 1u) {
			/* 4b. Open-faced Draped Archmage Cowl / Hood (horseshoe arch: -X -> +Z -> +X,
			 *     iv=0 rear pointed hood tail -> iv=4 rolled brow opening framing open face) */
			static const float k_hy[5]  = { -1.38f, -1.08f, -0.22f,  0.38f,  0.86f };
			static const float k_hrx[5] = {  0.18f,  1.00f,  1.10f,  1.08f,  1.00f };
			static const float k_hrz[5] = {  0.18f,  1.12f,  1.26f,  1.22f,  0.78f };
			static const float k_hz0[5] = { -0.10f,  0.04f,  0.06f,  0.06f, -0.04f };
			float hd_pts[9 * 5 * 3];
			for (int iv = 0; iv < 5; iv++) {
				for (int iu = 0; iu < 9; iu++) {
					float ang = mob_lerpf(-2.18f, 2.18f, (float)iu / 8.0f);
					float sx_u = sinf(ang), cz_u = cosf(ang);
					float y_rim = (iv == 4) ? (hy + R * (0.42f + 0.50f * fmaxf(0.0f, cosf(ang * 0.72f))))
					                        : (hy + R * k_hy[iv]);
					float peak = (iv == 4 && fabsf(ang) < 0.8f) ? (-R * 0.06f * cosf(ang * 1.9f)) : 0.0f;
					int id = (iv * 9 + iu) * 3;
					hd_pts[id + 0] = hx + sx_u * R * k_hrx[iv];
					hd_pts[id + 1] = y_rim;
					hd_pts[id + 2] = hz + R * k_hz0[iv] + cz_u * R * (k_hrz[iv] * (hs_z / 1.15f)) + peak;
				}
			}
			mob_sd_add_beveled_shell(&head_sd, hd_pts, 9, 5, 0, R * 0.088f, 2u,
			                         MOB_BIPED_HAIR, MOB_BIPED_HEAD, 0.90f,
			                         MOB_MAT_CLOTH, MOB_PAL_ACCENT, MOB_TILE_CLOTH,
			                         1.6f, 0.95f, 0.95f, 0.95f, 0.96f, 0.58f);
			aniso_quad0 = head_sd.quad_count;
		} else if (dna->arch.biped.hair_style > 0u) {
			/* 4c. Exact Cranial-Ellipsoid Parted Hair + Skull-Hugging Temple/Forehead Locks
			 *     Derived mathematically from mob_emit_biped_head's skull radii so hair
			 *     NEVER balloons into a mushroom cap or overhangs the temples. */
			float baby_h = mob_head_smoothstep(0.05f, 0.28f, age);
			float R_h    = R * 0.96f;
			float sk_rx  = R_h * (0.81f + 0.08f * (1.0f - baby_h));
			float sk_ry  = R_h * (0.98f + 0.03f * (1.0f - baby_h));
			float sk_rz  = R_h * (1.16f - 0.10f * (1.0f - baby_h));
			float cy_h   = hy - R * 0.048f; /* accounts for occipital fullness at -Y */

			/* Organic 12-point parted crown cross-section (T=+Z, U=+X, V=+Y forehead) */
			float h_prof_u[12], h_prof_v[12];
			for (int k = 0; k < 12; k++) {
				float th = (float)k * (6.283185307f / 12.0f);
				float front_ang = atan2f(cosf(th), sinf(th)); /* 0 at forehead +Y, +pi/2 at +X */
				float dp = front_ang - 0.34f; /* natural left-of-center side part */
				float part_dip = 0.052f * expf(-dp * dp * 8.0f);
				float wave_swell = 0.064f * expf(-(dp + 0.52f) * (dp + 0.52f) * 2.6f)
				                 + 0.048f * expf(-(dp - 0.48f) * (dp - 0.48f) * 3.2f)
				                 + 0.022f * cosf(th * 3.0f - 0.5f);
				float rad_m = 1.0f + (wave_swell - part_dip) * baby_h;
				h_prof_u[k] = cosf(th) * rad_m;
				h_prof_v[k] = sinf(th) * rad_m;
			}

			/* 5 skull-coupled hair rings with flush hairline root tuck (zero horizontal skullcap ledge) */
			static const float k_zn[5]  = { 0.44f, 0.58f, 0.72f, 0.86f, 0.96f };
			static const float k_pad[5] = { 0.004f, 0.044f, 0.068f, 0.066f, 0.044f };
			static const float k_vv[5]  = { 0.76f, 0.62f, 0.48f, 0.36f, 0.24f };
			mob_sd_ring_t hcrown[5];
			for (int ri = 0; ri < 5; ri++) {
				float zn  = k_zn[ri];
				float ef  = sqrtf(mob_clampf(1.0f - zn * zn, 0.04f, 1.0f));
				float pad = R * k_pad[ri] * mob_lerpf(0.55f, 1.0f, baby_h);
				float occ_pad = (ri >= 1 && ri <= 3) ? (R * 0.044f) : ((ri == 0) ? (R * 0.010f) : (R * 0.020f));
				float y_back  = (ri == 0) ? (R * 0.042f) : (R * 0.014f * (float)ri);
				hcrown[ri] = (mob_sd_ring_t){
					hx, cy_h - y_back, hz + zn * sk_rz + pad * 0.52f,
					sk_rx * ef + pad,
					sk_ry * ef + pad + occ_pad,
					0.0f, k_vv[ri],
					MOB_BIPED_HAIR, MOB_BIPED_HEAD, 0.92f + 0.01f * (float)ri, 0u,
					MOB_MAT_HAIR, MOB_PAL_SECONDARY, MOB_TILE_HAIR_LOCK, 0.92f,
					0.96f, 0.96f, 0.96f, 0.94f + 0.012f * (float)ri, 0.0f, 0.0f
				};
			}
			mob_sd_add_profile_loft(&head_sd, hcrown, 5, 12, h_prof_u, h_prof_v, NULL,
			                        1.0f, 0.0f, 0.0f, 1, 1, 0.0f, 0.16f, NULL, NULL);

			/* Seamless occipital nape & behind-ear hair curtain tucked smoothly into hcrown (zero step/notch) */
			float hc_pts[9 * 3 * 3];
			for (int iv = 0; iv < 3; iv++) {
				float tv = (float)iv * 0.5f;
				float zn = mob_lerpf(-0.44f * mob_lerpf(0.50f, 1.0f, baby_h), 0.58f, tv);
				float ef = sqrtf(mob_clampf(1.0f - zn * zn, 0.12f, 1.0f));
				float pad = R * mob_lerpf(0.026f, 0.056f, tv) * mob_lerpf(0.55f, 1.0f, baby_h);
				float rx  = sk_rx * ef + pad;
				float ry  = sk_ry * ef + pad + R * mob_lerpf(0.028f, 0.044f, tv);
				/* Stay cleanly behind temples/ears (ang=0 is front +Y; 1.50..1.08 rad hugs behind temple) */
				float u_op = mob_lerpf(1.50f, 1.08f, tv);
				for (int iu = 0; iu < 9; iu++) {
					float tu = (float)iu / 8.0f;
					float u_ang = mob_lerpf(u_op, 6.283185307f - u_op, tu);
					int id = (iv * 9 + iu) * 3;
					hc_pts[id + 0] = hx - sinf(u_ang) * rx;
					hc_pts[id + 1] = cy_h + cosf(u_ang) * ry;
					hc_pts[id + 2] = hz + zn * sk_rz;
				}
			}
			mob_sd_add_beveled_shell(&head_sd, hc_pts, 9, 3, 0,
			                         R * mob_lerpf(0.016f, 0.024f, baby_h), 1u,
			                         MOB_BIPED_HAIR, MOB_BIPED_HEAD, 0.90f,
			                         MOB_MAT_HAIR, MOB_PAL_SECONDARY, MOB_TILE_HAIR_LOCK,
			                         0.92f, 0.95f, 0.95f, 0.95f, 0.94f, 0.66f);

			/* Enable Kajiya-Kay anisotropic sheen on strand-aligned locks, bangs & beard */
			aniso_quad0 = head_sd.quad_count;

			/* Overlapping sculpted forehead-swept bangs & style-specific layered hair locks */
			int is_long = (dna->arch.biped.hair_style >= 2u);
			float hlen = is_long
			           ? (R * (0.85f + dna->arch.biped.hair_length * 1.15f) * mob_lerpf(0.30f, 1.0f, baby_h))
			           : (R * (0.34f + dna->arch.biped.hair_length * 0.28f) * mob_lerpf(0.30f, 1.0f, baby_h));
			if (age >= 0.14f) {
				static const float ribbon_u[6] = { 1.0f, 0.58f, -0.58f, -1.0f, -0.58f, 0.58f };
				static const float ribbon_v[6] = { 0.0f, 0.42f,  0.42f,  0.0f, -0.42f, -0.42f };
				static const uint8_t rib_cr[6] = { 1u, 0u, 0u, 1u, 0u, 0u };
				/* Ultra-flat tangential shingle ribbon for skull-hugging forehead/temple waves */
				static const float flat_u[6]   = { 0.34f, 0.22f, -0.22f, -0.34f, -0.22f, 0.22f };
				static const float flat_v[6]   = { 0.0f,  0.94f,  0.94f,  0.0f,  -0.94f, -0.94f };

				/* 6 Overlapping Skull-Hugging Swept Forehead/Temple Shingle Locks originating
				 * from the left-of-center part (ang=+0.32), sweeping smoothly along the upper
				 * forehead hairline down into the temples (never crossing the eyes or floating) */
				static const float k_b_dir[6]  = { -1.0f, -1.0f, -1.0f, +1.0f, +1.0f, +1.0f };
				static const float k_b_span[6] = {  0.64f, 0.98f, 1.32f, 0.54f, 0.86f, 1.18f };
				static const float k_b_zn1[6]  = {  0.42f, 0.34f, 0.22f, 0.44f, 0.35f, 0.22f };
				static const float k_b_w[6]    = {  0.22f, 0.24f, 0.22f, 0.20f, 0.22f, 0.20f };
				for (int bi = 0; bi < 6; bi++) {
					float dir   = k_b_dir[bi];
					float span  = k_b_span[bi];
					float zn_0  = 0.84f - 0.03f * (float)(bi % 3);
					float zn_1  = k_b_zn1[bi];
					float shade = 0.92f + 0.05f * (float)(bi & 1);
					float ang_m = 0.30f + dir * span * 0.55f;
					mob_sd_ring_t bg[5];
					for (int s = 0; s < 5; s++) {
						float t   = (float)s * 0.25f;
						float ang = 0.30f + dir * span * powf(t, 0.92f);
						float sa  = sinf(ang), ca = cosf(ang);
						float zn  = mob_lerpf(zn_0, zn_1, t * (0.72f + 0.28f * t));
						float ef  = sqrtf(mob_clampf(1.0f - zn * zn, 0.08f, 1.0f));
						/* Blend seamlessly out of hcrown across the forehead hairline */
						float pad = R * (0.042f + 0.018f * sinf(t * 3.1415926f));
						float rx  = sk_rx * ef + pad;
						float ry  = sk_ry * ef + pad;
						float w_t = R * k_b_w[bi] * mob_lerpf(1.16f, 0.54f, t);
						bg[s] = (mob_sd_ring_t){
							hx + sa * rx,
							cy_h + ca * ry,
							hz + zn * sk_rz,
							R * mob_lerpf(0.038f, 0.018f, t),
							w_t,
							0.0f, mob_lerpf(0.18f, 0.88f, t),
							MOB_BIPED_HAIR, MOB_BIPED_HEAD, 0.94f, 0u,
							MOB_MAT_HAIR, MOB_PAL_SECONDARY, MOB_TILE_HAIR_LOCK, 0.92f,
							shade, shade, shade, mob_lerpf(0.86f, 0.98f, t), 0.0f, 0.0f
						};
					}
					mob_sd_add_profile_loft(&head_sd, bg, 5, 6, flat_u, flat_v, rib_cr,
					                        sinf(ang_m), cosf(ang_m), 0.25f, 1, 1, 0.10f, 0.20f, NULL, NULL);
				}

				/* Layered back & behind-ear flowing locks (strictly behind temples so ZERO jaw icicles) */
				int n_solid = is_long ? 11 : 7;
				float ang_max = is_long ? 1.52f : 1.04f;
				for (int li = 0; li < n_solid; li++) {
					float u = (n_solid > 1) ? ((float)li / (float)(n_solid - 1)) : 0.5f;
					float ang = mob_lerpf(-ang_max, ang_max, u);
					float ca = cosf(ang), sa = sinf(ang);
					float side_f = mob_head_smoothstep(0.80f, ang_max, fabsf(ang));
					float drop = hlen * mob_lerpf(1.0f, is_long ? 0.78f : 0.42f, side_f)
					           * (0.93f + 0.07f * cosf((float)li * 1.9f));
					float shade = 0.91f + 0.06f * (float)(li & 1);
					uint8_t hb0 = (is_long && fabsf(ang) <= 1.20f) ? MOB_BIPED_HAIR_BACK : MOB_BIPED_HAIR;
					uint8_t hb1 = (is_long && fabsf(ang) <= 1.20f) ? MOB_BIPED_HAIR : MOB_BIPED_HEAD;
					mob_sd_ring_t lk[5];
					for (int s = 0; s < 5; s++) {
						float t = (float)s * 0.25f;
						float z_s = hz + sk_rz * mob_lerpf(0.82f, 0.58f, side_f) - drop * (t * t * 0.45f + t * 0.55f);
						float zn_s = mob_clampf((z_s - hz) / sk_rz, -0.85f, 0.92f);
						float ef_s = sqrtf(mob_clampf(1.0f - zn_s * zn_s, 0.18f, 1.0f));
						float drape_r = is_long ? mob_lerpf(ef_s, 0.88f, t * t * 0.65f) : ef_s;
						float pad_s = R * mob_lerpf(0.048f, is_long ? 0.065f : 0.020f, t);
						lk[s] = (mob_sd_ring_t){
							hx + sa * (sk_rx * drape_r + pad_s),
							cy_h - ca * (sk_ry * drape_r + pad_s + R * 0.045f),
							z_s,
							R * mob_lerpf(0.24f, is_long ? 0.11f : 0.08f, t),
							R * mob_lerpf(0.070f, 0.032f, t),
							0.0f, mob_lerpf(0.22f, 0.88f, t),
							hb0, hb1, mob_lerpf(0.95f, 0.78f, t), 0u,
							MOB_MAT_HAIR, MOB_PAL_SECONDARY, MOB_TILE_HAIR_LOCK, 0.92f,
							shade, shade, shade, mob_lerpf(0.86f, 0.98f, t), 0.0f, 0.0f
						};
					}
					mob_sd_add_profile_loft(&head_sd, lk, 5, 6, ribbon_u, ribbon_v, rib_cr,
					                        ca, sa, 0.0f, 1, 1, 0.16f, 0.28f, NULL, NULL);
				}
			}

			/* Regal forged gold circlet for hair_style == 3 */
			if (dna->arch.biped.hair_style == 3u) {
				static const uint8_t cr4[4] = { 2u, 2u, 2u, 2u };
				mob_sd_ring_t circ[7];
				for (int k = 0; k < 7; k++) {
					float ang = -2.35f + (float)k * (4.70f / 6.0f);
					circ[k] = (mob_sd_ring_t){
						hx + sinf(ang) * R * 0.86f,
						hy + cosf(ang) * R * 0.98f - R * 0.05f,
						hz + R * (0.48f + 0.08f * cosf(ang * 2.0f)),
						R * 0.052f, R * 0.038f, 0.0f, (float)k / 6.0f,
						MOB_BIPED_HAIR, MOB_BIPED_HEAD, 0.96f, 0u,
						MOB_MAT_METAL, MOB_PAL_BAKED, MOB_TILE_METAL, 0.6f,
						0.92f, 0.76f, 0.34f, 0.98f, 0.0f, 0.0f
					};
				}
				mob_sd_add_profile_loft(&head_sd, circ, 7, 4, NULL, NULL, cr4,
				                        0.0f, 0.0f, 1.0f, 1, 1, 0.25f, 0.25f, NULL, NULL);
			}
		}

		/* 4d. Full Jaw-Wrapping Skyrim Nordic Beard + Sweeping Mustache (adult+ only) */
		if (dna->arch.biped.beard_style > 0u && age > 0.48f) {
			float b_age = mob_head_smoothstep(0.48f, 0.57f, age);
			float b_len = ((dna->arch.biped.beard_style == 2u) ? (R * 0.96f) : (R * 0.32f)) * b_age;
			uint8_t bb0 = (dna->arch.biped.beard_style == 2u) ? MOB_BIPED_BEARD : MOB_BIPED_HEAD;
			uint8_t bb1 = (dna->arch.biped.beard_style == 2u) ? MOB_BIPED_HEAD  : MOB_BIPED_BEARD;

			/* Continuous sideburn-to-chin-to-sideburn beard shell wrapping closely around jaw */
			float bd_pts[7 * 4 * 3];
			for (int iv = 0; iv < 4; iv++) {
				float tv = (float)iv / 3.0f; /* 0 = tip -> 1 = cheek/jawline */
				float u_span = mob_lerpf((dna->arch.biped.beard_style == 2u) ? 0.62f : 0.78f, 1.32f, tv);
				for (int iu = 0; iu < 7; iu++) {
					float u_s = 1.0f - 2.0f * ((float)iu / 6.0f); /* +1 -> -1 */
					float ang = u_s * u_span;
					float flute = 0.032f * cosf(u_s * 9.42f) * (1.0f - tv);
					float rx = R * (mob_lerpf(0.50f, 0.83f, tv) + flute);
					float ry = R * (mob_lerpf(0.80f, 0.96f, tv) + flute);
					float z_top = hz + R * (-0.52f + 0.50f * u_s * u_s);
					float z_bot = hz - R * 0.76f - b_len * 0.86f * (1.0f - 0.38f * u_s * u_s);
					int id = (iv * 7 + iu) * 3;
					bd_pts[id + 0] = hx + sinf(ang) * rx;
					bd_pts[id + 1] = hy - R * 0.02f + cosf(ang) * ry;
					bd_pts[id + 2] = mob_lerpf(z_bot, z_top, tv);
				}
			}
			mob_sd_add_beveled_shell(&head_sd, bd_pts, 7, 4, 0, R * 0.105f, 1u,
			                         bb0, bb1, 0.80f,
			                         MOB_MAT_HAIR, MOB_PAL_SECONDARY, MOB_TILE_HAIR_LOCK,
			                         0.90f, 0.94f, 0.94f, 0.94f, 0.95f, 0.68f);

			/* 5 overlapping sculpted lower beard locks giving natural tapered Nordic strand silhouette */
			{
				static const float br_u[6] = { 1.0f, 0.58f, -0.58f, -1.0f, -0.58f, 0.58f };
				static const float br_v[6] = { 0.0f, 0.44f,  0.44f,  0.0f, -0.44f, -0.44f };
				int n_bl = (dna->arch.biped.beard_style == 2u) ? 5 : 3;
				for (int bi = 0; bi < n_bl; bi++) {
					float u = (n_bl > 1) ? (-1.0f + 2.0f * (float)bi / (float)(n_bl - 1)) : 0.0f;
					float ang = u * ((dna->arch.biped.beard_style == 2u) ? 0.56f : 0.46f);
					float ca = cosf(ang), sa = sinf(ang);
					float l_drop = b_len * (1.12f - 0.24f * u * u) * (0.94f + 0.06f * cosf((float)bi * 2.1f));
					float shade = 0.90f + 0.07f * (float)(bi & 1);
					mob_sd_ring_t blk[4];
					for (int s = 0; s < 4; s++) {
						float t = (float)s / 3.0f;
						float rx_b = R * mob_lerpf(0.68f, 0.44f, t);
						float ry_b = R * mob_lerpf(0.88f, 0.72f, t);
						blk[s] = (mob_sd_ring_t){
							hx + sa * rx_b,
							hy - R * 0.02f + ca * ry_b + R * 0.04f * sinf(t * 3.1415926f),
							hz - R * 0.66f - l_drop * t,
							R * mob_lerpf(0.085f, 0.028f, t),
							R * mob_lerpf(0.165f, 0.052f, t),
							0.0f, mob_lerpf(0.25f, 0.92f, t),
							bb0, bb1, mob_lerpf(0.85f, 0.98f, t), 0u,
							MOB_MAT_HAIR, MOB_PAL_SECONDARY, MOB_TILE_HAIR_LOCK, 0.90f,
							shade, shade, shade, mob_lerpf(0.86f, 0.98f, t), 0.0f, 0.0f
						};
					}
					mob_sd_add_profile_loft(&head_sd, blk, 4, 6, br_u, br_v, NULL,
					                        sa, ca, 0.0f, 1, 1, 0.14f, 0.30f, NULL, NULL);
				}
			}

			/* Unified 7-ring Nordic mustache sweeping continuously across upper lip into cheek beard */
			static const float m_prof_u[6] = { 1.0f, 0.55f, -0.55f, -1.0f, -0.55f, 0.55f };
			static const float m_prof_v[6] = { 0.0f, 0.55f,  0.55f,  0.0f, -0.55f, -0.55f };
			mob_sd_ring_t must[7];
			for (int k = 0; k < 7; k++) {
				float u = ((float)k - 3.0f) / 3.0f; /* -1 .. +1 */
				float au_f = fabsf(u);
				float thick = R * (0.098f + 0.018f * (1.0f - au_f) - 0.028f * au_f * au_f);
				if (k == 3) thick *= 0.86f;
				must[k] = (mob_sd_ring_t){
					hx + u * R * 0.44f,
					hy + R * (0.98f - 0.22f * u * u),
					hz - R * (0.34f + 0.20f * u * u),
					thick * 1.12f, thick * 0.86f, 0.0f, mob_lerpf(0.25f, 0.85f, au_f),
					MOB_BIPED_HEAD, bb0, 0.92f, 0u,
					MOB_MAT_HAIR, MOB_PAL_SECONDARY, MOB_TILE_HAIR_LOCK, 0.90f,
					0.96f, 0.96f, 0.96f, 0.94f, 0.0f, 0.0f
				};
			}
			mob_sd_add_profile_loft(&head_sd, must, 7, 6, m_prof_u, m_prof_v, NULL,
			                        0.0f, 1.0f, 0.0f, 1, 1, 0.25f, 0.25f, NULL, NULL);
		}

		if (head_sd.quad_count > 0u) {
			/* Tag strand-aligned lock & beard vertices BEFORE subdivision so surf_flags propagate cleanly */
			for (uint32_t qi = aniso_quad0; qi < head_sd.quad_count; qi++) {
				if (head_sd.quads[qi].mat_id == MOB_MAT_HAIR) {
					for (int k = 0; k < 4; k++)
						head_sd.vtx[head_sd.quads[qi].v[k]].surf_flags |= MOB_SURF_ANISO_V;
				}
			}
			mob_sd_subdivide(&head_sd, 1);
			mob_sd_emit_mesh(&head_sd, out);
		}
		mob_sd_free(&head_sd);

		/* 4e. Skull-hugging anisotropic alpha-cutout back hair cards behind solid locks */
		if (dna->arch.biped.headgear == 0u && dna->arch.biped.hair_style > 0u) {
			float baby_h = mob_head_smoothstep(0.05f, 0.28f, age);
			int is_long_c = (dna->arch.biped.hair_style >= 2u);
			float hlen = is_long_c
			           ? (R * (0.64f + dna->arch.biped.hair_length * 1.38f) * mob_lerpf(0.35f, 1.0f, baby_h))
			           : (R * (0.38f + dna->arch.biped.hair_length * 0.22f) * mob_lerpf(0.45f, 1.0f, baby_h));
			if (dna->arch.biped.hair_style == 2u) hlen *= 1.15f;
			int n_locks = is_long_c ? 8 : 7;
			float ang_lim = is_long_c ? 0.78f : 0.34f;
			for (int li = 0; li < n_locks; li++) {
				float u = (n_locks > 1) ? ((float)li / (float)(n_locks - 1)) : 0.5f;
				float ang = mob_lerpf(-ang_lim, ang_lim, u);
				float ca = cosf(ang), sa = sinf(ang);
				float drop = hlen * (is_long_c ? 0.88f : 0.48f) * (0.90f + 0.10f * sinf((float)li * 2.1f));
				float pts[5][3], widths[5];
				for (int s = 0; s < 5; s++) {
					float t = (float)s * 0.25f;
					float rx_out = R * (is_long_c ? mob_lerpf(0.64f, 0.72f, t) : mob_lerpf(0.54f, 0.48f, t));
					float ry_out = R * (is_long_c ? mob_lerpf(0.84f, 0.94f, t) : mob_lerpf(0.80f, 0.72f, t));
					pts[s][0] = hx + sa * rx_out;
					pts[s][1] = hy - R * 0.10f - ca * ry_out;
					pts[s][2] = hz + R * ((is_long_c ? 0.48f : 0.52f) * hs_z) - drop * (t * t * 0.45f + t * 0.55f);
					widths[s] = R * mob_lerpf(is_long_c ? 0.24f : 0.18f, is_long_c ? 0.16f : 0.08f, t) * mob_lerpf(0.55f, 1.0f, baby_h);
				}
				float shade = 0.94f + 0.05f * (float)(li & 1);
				uint8_t hb0 = (fabsf(ang) <= 1.10f) ? MOB_BIPED_HAIR_BACK : MOB_BIPED_HAIR;
				uint8_t hb1 = (fabsf(ang) <= 1.10f) ? MOB_BIPED_HAIR : MOB_BIPED_HEAD;
				mob_emit_card_strip(out, pts, widths, 5u, 0.12f,
				                    sa, -ca, 0.08f,
				                    hb0, hb1, 0.80f,
				                    MOB_MAT_HAIR, MOB_PAL_SECONDARY,
				                    MOB_TILE_HAIR_CARD,
				                    (uint8_t)(MOB_SURF_CUTOUT | MOB_SURF_ANISO_V),
				                    shade, shade, shade, 0.64f, 0.95f);
			}
		}

		if (dna->arch.biped.beard_style > 0u && age > 0.48f) {
			float b_age = mob_head_smoothstep(0.48f, 0.57f, age);
			float b_len = ((dna->arch.biped.beard_style == 2u) ? (R * 0.96f) : (R * 0.32f)) * b_age;
			uint8_t bb0 = (dna->arch.biped.beard_style == 2u) ? MOB_BIPED_BEARD : MOB_BIPED_HEAD;
			uint8_t bb1 = (dna->arch.biped.beard_style == 2u) ? MOB_BIPED_HEAD  : MOB_BIPED_BEARD;
			for (int bi = -1; bi <= 1; bi++) {
				float u = (float)bi;
				float sx = u * R * 0.36f;
				float len_i = b_len * (1.02f - 0.18f * fabsf(u));
				float bpts[4][3] = {
					{ hx + sx * 1.10f, hy + R * (0.84f - 0.12f * fabsf(u)), hz - R * 0.52f },
					{ hx + sx * 0.96f, hy + R * (0.90f - 0.10f * fabsf(u)), hz - R * 0.66f - len_i * 0.30f },
					{ hx + sx * 0.74f, hy + R * (0.88f - 0.08f * fabsf(u)), hz - R * 0.74f - len_i * 0.68f },
					{ hx + sx * 0.50f, hy + R * (0.82f - 0.06f * fabsf(u)), hz - R * 0.78f - len_i * 1.02f }
				};
				float bw[4] = { R * 0.32f, R * 0.34f, R * 0.28f, R * 0.14f };
				mob_emit_card_strip(out, bpts, bw, 4u, 0.10f,
				                    u * 0.38f, 0.92f, -0.04f,
				                    bb0, bb1, 0.82f,
				                    MOB_MAT_HAIR, MOB_PAL_SECONDARY,
				                    MOB_TILE_HAIR_CARD,
				                    (uint8_t)(MOB_SURF_CUTOUT | MOB_SURF_ANISO_V),
				                    0.95f, 0.95f, 0.95f, 0.64f, 0.94f);
			}
		}
	}

	/* 5. Pure-C Procedural Held Props & Back Gear */
	mob_emit_biped_props(out, &skel, dna->arch.biped.weapon_r, dna->arch.biped.weapon_l,
	                     dna->base_scale > 0.1f ? dna->base_scale : 1.72f);

	mob_mesh3d_finalize(out, &skel);
	mob_mesh_apply_value_hierarchy(out, 0u, out->vtx_count, out->min_z, out->max_z);
}

/* ============================================================================
 * QUAD_CARNIVORE Archetype (Wolf, Fox, Bear, Cat — digitigrade/plantigrade + padded paws)
 * ============================================================================ */

static inline void
mob_build_carnivore_skel(const creature_dna_t *dna, const creature_state_t *st,
                         mob_skel3d_t *out)
{
	float age    = mob_clampf(st ? st->age : 0.55f, 0.0f, 1.0f);
	float wt     = mob_clampf(st ? st->weight : 0.6f, 0.0f, 1.0f);
	float coat   = (st && st->coat_state) ? 0.25f : dna->coat_density;
	float base_m = (dna->base_scale > 0.05f) ? dna->base_scale : 0.85f;

	float baby        = 1.0f - mob_head_smoothstep(0.02f, 0.30f, age);
	float elder       = mob_head_smoothstep(0.72f, 1.00f, age);
	float mat_t       = mob_head_smoothstep(0.00f, 0.52f, age);
	float growth      = mob_lerpf(0.42f, 1.00f, mat_t) * (1.0f - 0.02f * elder) * base_m;
	float head_ratio  = mob_lerpf(1.38f, 0.96f, mob_head_smoothstep(0.00f, 0.54f, age));
	float snout_ratio = mob_lerpf(0.66f, 1.02f, mob_head_smoothstep(0.04f, 0.55f, age));
	float leg_allom   = 1.0f + 0.14f * baby - 0.03f * elder;
	float swayback    = elder * 0.040f * growth;
	float hunch       = elder * 0.045f;

	int is_bear = (dna->species == CREATURE_SPECIES_BEAR);
	int is_cat  = (dna->species == CREATURE_SPECIES_CAT);
	int is_fox  = (dna->species == CREATURE_SPECIES_FOX);

	/* Proportions: athletic cursorial wolf/fox/cat vs heavy muscular plantigrade bear */
	float leg_h     = (is_bear ? (0.34f + dna->limb_length * 0.30f)
	                           : (0.38f + dna->limb_length * 0.36f)) * growth * leg_allom;
	float torso_len = (is_bear ? (0.62f + dna->torso_length * 0.52f)
	                           : (0.60f + dna->torso_length * 0.50f)) * growth * (1.0f - 0.10f * baby);
	float chest_r   = (0.17f + dna->chest_depth * 0.14f + coat * 0.045f) * growth
	                * (0.86f + 0.24f * wt) * (1.0f - 0.10f * baby) * (is_bear ? 1.12f : 0.96f);
	float belly_r   = (0.16f + dna->arch.quad.belly_roundness * 0.16f + coat * 0.045f) * growth
	                * (0.82f + 0.32f * wt) * (1.0f + 0.06f * elder) * (is_bear ? 1.12f : 0.84f);
	float hip_r     = (0.16f + dna->hip_width * 0.13f + coat * 0.040f) * growth
	                * (is_bear ? 1.10f : 0.94f);

	/* Level athletic canine/feline back; broad rounded ursine shoulder rise across mid+chest */
	float z_hip   = leg_h + hip_r * (is_bear ? 0.50f : 0.56f);
	float z_chest = leg_h + chest_r * (is_bear ? 0.62f : 0.54f) - hunch * 0.08f * growth;
	float z_mid   = is_bear ? (mob_lerpf(z_hip, z_chest, 0.56f) - swayback)
	                        : ((z_hip + z_chest) * 0.50f + 0.012f * growth - swayback);

	out->count = MOB_UNGULATE_BONE_COUNT;
	mob_bone_t *b = out->bones;

	b[MOB_BONE_PELVIS]    = (mob_bone_t){ -1, 0.0f, -torso_len * 0.46f, z_hip,
	                                      0.0f, -torso_len * 0.12f, z_mid, hip_r, belly_r };
	b[MOB_BONE_SPINE_MID] = (mob_bone_t){ MOB_BONE_PELVIS, 0.0f, -torso_len * 0.12f, z_mid,
	                                      0.0f,  torso_len * 0.18f, z_chest, belly_r, chest_r };
	b[MOB_BONE_CHEST]     = (mob_bone_t){ MOB_BONE_SPINE_MID, 0.0f, torso_len * 0.18f, z_chest,
	                                      0.0f,  torso_len * 0.46f, z_chest + (is_bear ? 0.025f : 0.015f) * growth,
	                                      chest_r, chest_r * (is_bear ? 0.90f : 0.84f) };

	/* Muscular forward-carried predator neck (low heavy grizzly carriage, proud forward lupine ruff) */
	float neck_l    = (0.14f + dna->neck_length * 0.28f) * growth * (is_bear ? 1.18f : (is_cat ? 0.96f : 1.12f));
	float neck_rise = is_bear ? 0.08f : (0.36f + dna->arch.quad.neck_arch * 0.20f);
	float neck_fwd  = is_bear ? 0.92f : 0.82f;
	float neck_y    = torso_len * 0.44f + neck_l * neck_fwd;
	float neck_z    = z_chest + (is_bear ? 0.015f : 0.020f) * growth + neck_l * neck_rise - hunch * 0.12f * growth;
	float neck_r    = chest_r * (is_bear ? 0.74f : 0.64f);
	b[MOB_BONE_NECK] = (mob_bone_t){ MOB_BONE_CHEST, 0.0f, torso_len * 0.42f, z_chest + 0.015f * growth,
	                                 0.0f, neck_y, neck_z, neck_r, neck_r * (is_bear ? 0.86f : 0.80f) };

	/* Broad predator skull (1.25x-1.35x ungulate ratio) + boxy canine/ursine muzzle with crisp forehead stop */
	float head_r    = (0.125f + dna->head_scale * 0.085f) * growth * head_ratio * (is_bear ? 1.24f : 1.16f);
	float head_l    = head_r * (is_bear ? 1.12f : (is_cat ? 1.05f : 1.22f));
	float head_drop = head_l * (is_bear ? 0.16f : 0.14f);
	float head_fwd  = head_l * 0.96f;
	b[MOB_BONE_HEAD] = (mob_bone_t){ MOB_BONE_NECK, 0.0f, neck_y - head_r * 0.16f, neck_z,
	                                 0.0f, neck_y + head_fwd, neck_z - head_drop, head_r, head_r * (is_bear ? 0.86f : 0.78f) };

	float snout_l = head_r * (is_bear ? 0.74f : (is_cat ? 0.46f : (is_fox ? 0.94f : 0.86f))) * snout_ratio;
	float snt_r0  = head_r * (is_bear ? 0.76f : (is_cat ? 0.64f : (is_fox ? 0.58f : 0.66f)));
	float snt_r1  = head_r * (is_bear ? 0.58f : (is_cat ? 0.48f : (is_fox ? 0.42f : 0.50f)));
	float snt_hy  = neck_y + head_fwd * 0.82f;
	float snt_hz  = neck_z - head_drop * 0.82f - head_r * 0.12f;
	b[MOB_BONE_SNOUT] = (mob_bone_t){ MOB_BONE_HEAD, 0.0f, snt_hy, snt_hz,
	                                  0.0f, snt_hy + snout_l, snt_hz - snout_l * 0.14f, snt_r0, snt_r1 };

	/* Upright predator ears (zero horns) */
	float ear_l  = head_r * (is_bear ? 0.38f : (0.74f + 0.28f * dna->arch.quad.ear_size));
	float ear_bx = head_r * (is_bear ? 0.64f : 0.50f);
	float ear_by = neck_y + head_fwd * 0.16f;
	float ear_bz = neck_z + head_r * 0.64f;
	b[MOB_BONE_EAR_L] = (mob_bone_t){ MOB_BONE_HEAD,
	                                  -ear_bx, ear_by, ear_bz,
	                                  -ear_bx - ear_l * (is_bear ? 0.28f : 0.22f), ear_by + ear_l * 0.20f,
	                                   ear_bz + ear_l, head_r * (is_bear ? 0.26f : 0.32f), head_r * (is_bear ? 0.18f : 0.07f) };
	b[MOB_BONE_EAR_R] = (mob_bone_t){ MOB_BONE_HEAD,
	                                   ear_bx, ear_by, ear_bz,
	                                   ear_bx + ear_l * (is_bear ? 0.28f : 0.22f), ear_by + ear_l * 0.20f,
	                                   ear_bz + ear_l, head_r * (is_bear ? 0.26f : 0.32f), head_r * (is_bear ? 0.18f : 0.07f) };

	b[MOB_BONE_HORN_L] = (mob_bone_t){ MOB_BONE_HEAD, 0.0f, ear_by, ear_bz, 0.0f, ear_by, ear_bz, 0.0f, 0.0f };
	b[MOB_BONE_HORN_R] = (mob_bone_t){ MOB_BONE_HEAD, 0.0f, ear_by, ear_bz, 0.0f, ear_by, ear_bz, 0.0f, 0.0f };

	/* Long bushy drooping wolf/fox/cat tail vs stubby bear tail */
	float tail_l    = is_bear ? (0.12f * growth) : ((0.34f + dna->arch.quad.tail_length * 0.28f) * growth);
	float tail_back = is_bear ? 0.55f : 0.74f;
	float tail_drop = is_bear ? 0.65f : 0.66f;
	b[MOB_BONE_TAIL] = (mob_bone_t){ MOB_BONE_PELVIS, 0.0f, -torso_len * 0.45f, z_hip + hip_r * 0.16f,
	                                 0.0f, -torso_len * 0.45f - tail_l * tail_back,
	                                 z_hip + hip_r * 0.16f - tail_l * tail_drop,
	                                 hip_r * (is_bear ? 0.30f : 0.34f), hip_r * (is_bear ? 0.20f : 0.24f) };

	/* 4 Muscular Predator Legs (angled elbow forelegs; true digitigrade hock on wolf/fox/cat, heavy plantigrade on bear) */
	float sx     = (0.075f + dna->shoulder_width * 0.115f) * growth * (is_bear ? 1.06f : 0.90f);
	float hx     = (0.075f + dna->hip_width * 0.110f) * growth * (is_bear ? 1.04f : 0.90f);
	float leg_r  = (0.038f + dna->joint_thickness * 0.036f) * growth * (is_bear ? 1.24f : 1.18f);
	float paw_r  = leg_r * (is_bear ? 1.06f : 0.90f);
	float elbow_z = leg_h * (is_bear ? 0.46f : 0.48f);
	float hock_z  = leg_h * (is_bear ? 0.42f : 0.36f);
	float paw_z   = paw_r * 0.56f;

	float fl_hy = torso_len * 0.30f;
	float fl_ky = torso_len * (is_bear ? 0.28f : 0.22f);
	float fl_ty = torso_len * (is_bear ? 0.29f : 0.29f);
	float bl_hy = -torso_len * 0.32f;
	float bl_ky = bl_hy - (is_bear ? 0.025f : 0.130f) * growth;
	float bl_ty = bl_ky + (is_bear ? 0.025f : 0.055f) * growth;

	b[MOB_BONE_LEG_FL_UP] = (mob_bone_t){ MOB_BONE_CHEST, -sx, fl_hy, z_chest - chest_r * 0.18f,
	                                      -sx, fl_ky, elbow_z, leg_r * (is_bear ? 1.54f : 1.44f), leg_r * 0.96f };
	b[MOB_BONE_LEG_FL_LO] = (mob_bone_t){ MOB_BONE_LEG_FL_UP, -sx, fl_ky, elbow_z,
	                                      -sx, fl_ty, paw_z, leg_r * 0.96f, paw_r };
	b[MOB_BONE_LEG_FR_UP] = (mob_bone_t){ MOB_BONE_CHEST,  sx, fl_hy, z_chest - chest_r * 0.18f,
	                                       sx, fl_ky, elbow_z, leg_r * (is_bear ? 1.54f : 1.44f), leg_r * 0.96f };
	b[MOB_BONE_LEG_FR_LO] = (mob_bone_t){ MOB_BONE_LEG_FR_UP,  sx, fl_ky, elbow_z,
	                                       sx, fl_ty, paw_z, leg_r * 0.96f, paw_r };

	b[MOB_BONE_LEG_BL_UP] = (mob_bone_t){ MOB_BONE_PELVIS, -hx, bl_hy, z_hip - hip_r * 0.16f,
	                                      -hx, bl_ky, hock_z, leg_r * (is_bear ? 1.62f : 1.56f), leg_r * 0.96f };
	b[MOB_BONE_LEG_BL_LO] = (mob_bone_t){ MOB_BONE_LEG_BL_UP, -hx, bl_ky, hock_z,
	                                      -hx, bl_ty, paw_z, leg_r * 0.96f, paw_r };
	b[MOB_BONE_LEG_BR_UP] = (mob_bone_t){ MOB_BONE_PELVIS,  hx, bl_hy, z_hip - hip_r * 0.16f,
	                                       hx, bl_ky, hock_z, leg_r * (is_bear ? 1.62f : 1.56f), leg_r * 0.96f };
	b[MOB_BONE_LEG_BR_LO] = (mob_bone_t){ MOB_BONE_LEG_BR_UP,  hx, bl_ky, hock_z,
	                                       hx, bl_ty, paw_z, leg_r * 0.96f, paw_r };

	b[MOB_UNGULATE_MANE] = (mob_bone_t){ MOB_BONE_NECK,
	                                     0.0f, mob_lerpf(b[MOB_BONE_NECK].hy, b[MOB_BONE_NECK].ty, 0.5f),
	                                     mob_lerpf(b[MOB_BONE_NECK].hz, b[MOB_BONE_NECK].tz, 0.5f) + neck_r * 0.75f,
	                                     0.0f, mob_lerpf(b[MOB_BONE_NECK].hy, b[MOB_BONE_NECK].ty, 0.4f),
	                                     mob_lerpf(b[MOB_BONE_NECK].hz, b[MOB_BONE_NECK].tz, 0.4f),
	                                     neck_r * 0.4f, neck_r * 0.2f };
	b[MOB_UNGULATE_TAIL_TIP] = (mob_bone_t){ MOB_BONE_TAIL,
	                                         0.0f, mob_lerpf(b[MOB_BONE_TAIL].hy, b[MOB_BONE_TAIL].ty, 0.55f),
	                                         mob_lerpf(b[MOB_BONE_TAIL].hz, b[MOB_BONE_TAIL].tz, 0.55f),
	                                         0.0f, b[MOB_BONE_TAIL].ty, b[MOB_BONE_TAIL].tz - tail_l * 0.25f,
	                                         hip_r * 0.24f, hip_r * 0.12f };
}

static inline void
mob_build_carnivore_mesh(const creature_dna_t *dna, const creature_state_t *st,
                         mob_mesh3d_t *out)
{
	mob_skel3d_t skel;
	mob_build_carnivore_skel(dna, st, &skel);

	float age = mob_clampf(st ? st->age : 0.55f, 0.0f, 1.0f);
	float coat = (st && st->coat_state) ? 0.25f : dna->coat_density;
	int is_bear = (dna->species == CREATURE_SPECIES_BEAR);
	int is_cat  = (dna->species == CREATURE_SPECIES_CAT);
	uint8_t body_mat = (coat > 0.62f) ? MOB_MAT_WOOL : MOB_MAT_CLOTH;
	uint8_t body_tile = MOB_TILE_COAT;

	out->vtx_count = 0;
	out->idx_count = 0;

	/* 1. Catmull-Clark Anatomical Predatory Body:
	 *    Species-authentic 10-point cross-sections (narrow deep cursorial wolf/fox/cat vs massive wide bear),
	 *    level canine back / broad ursine shoulder mound, furred boxy muzzle + jaw, and furred 7-ring legs */
	{
		mob_sd_mesh_t cage;
		mob_sd_init(&cage);

		const mob_bone_t *pel = &skel.bones[MOB_BONE_PELVIS];
		const mob_bone_t *mid = &skel.bones[MOB_BONE_SPINE_MID];
		const mob_bone_t *chs = &skel.bones[MOB_BONE_CHEST];
		const mob_bone_t *nck = &skel.bones[MOB_BONE_NECK];
		const mob_bone_t *hd  = &skel.bones[MOB_BONE_HEAD];
		const mob_bone_t *snt = &skel.bones[MOB_BONE_SNOUT];
		float waist_mul = is_bear ? 1.04f : 0.80f;
		float ruff_mul  = is_bear ? 1.12f : (is_cat ? 1.04f : 1.16f);

		/* 10-point cross-sections (ref=(1,0,0), T≈+Y => U=+X, +V=-Z belly, -V=+Z spine) */
		static const float wolf_u[10] = {  0.78f,  0.68f,  0.40f,  0.00f, -0.40f, -0.68f, -0.78f, -0.66f,  0.00f,  0.66f };
		static const float wolf_v[10] = {  0.04f,  0.64f,  0.98f,  1.12f,  0.98f,  0.64f,  0.04f, -0.60f, -0.98f, -0.60f };
		static const float bear_u[10] = {  1.04f,  0.92f,  0.56f,  0.00f, -0.56f, -0.92f, -1.04f, -0.90f,  0.00f,  0.90f };
		static const float bear_v[10] = {  0.06f,  0.66f,  0.96f,  1.06f,  0.96f,  0.66f,  0.06f, -0.62f, -1.04f, -0.62f };
		static const uint8_t pred_cr[10] = { 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 1u, 0u };
		const float *pu = is_bear ? bear_u : wolf_u;
		const float *pv = is_bear ? bear_v : wolf_v;

		uint8_t muz_pal = is_bear ? MOB_PAL_TERTIARY : MOB_PAL_VENTRAL_BASE;
		mob_sd_ring_t spine[12] = {
			/* 0: Haunch / Croup rear (tapered & domed on bear so rump rounds naturally instead of a brick cliff) */
			{ pel->hx, pel->hy - pel->r0 * (is_bear ? 0.34f : 0.24f), pel->hz - (is_bear ? pel->r0 * 0.14f : 0.0f),
			  pel->r0 * (is_bear ? 0.62f : 0.78f), pel->r0 * (is_bear ? 0.66f : 0.84f), 0.0f, 0.00f,
			  MOB_BONE_PELVIS, MOB_BONE_PELVIS, 1.0f, 0u,
			  body_mat, MOB_PAL_PRIMARY, body_tile, 2.2f, 1.0f, 1.0f, 1.0f, 0.94f, -0.04f, 0.0f },
			/* 1: Muscular croup / pelvis peak */
			{ pel->hx, mob_lerpf(pel->hy, pel->ty, 0.35f), pel->hz + pel->r0 * 0.05f,
			  pel->r0 * (is_bear ? 1.08f : 0.96f), pel->r0 * (is_bear ? 1.12f : 0.98f), 0.0f, 0.14f,
			  MOB_BONE_PELVIS, MOB_BONE_SPINE_MID, 0.78f, 0u,
			  body_mat, MOB_PAL_PRIMARY, body_tile, 2.2f, 1.0f, 1.0f, 1.0f, 0.98f, -0.04f, -0.04f },
			/* 2: Tucked athletic lupine loin vs heavy ursine barrel */
			{ mid->hx, mob_lerpf(mid->hy, mid->ty, 0.40f), mid->hz + mid->r0 * (is_bear ? 0.04f : 0.08f),
			  mid->r0 * 0.90f * waist_mul, mid->r0 * 0.96f * waist_mul, 0.0f, 0.30f,
			  MOB_BONE_SPINE_MID, MOB_BONE_PELVIS, 0.72f, 0u,
			  body_mat, MOB_PAL_VENTRAL_BASE, body_tile, 2.2f, 1.0f, 1.0f, 1.0f, 1.00f,
			  is_bear ? 0.02f : -0.10f, is_bear ? 0.02f : 0.08f },
			/* 3: Deep thoracic ribcage + sternum keel */
			{ chs->hx, mob_lerpf(chs->hy, chs->ty, 0.35f), chs->hz + chs->r0 * (is_bear ? 0.04f : -0.02f),
			  chs->r0 * (is_bear ? 1.06f : 0.94f), chs->r0 * (is_bear ? 1.14f : 1.12f), 0.0f, 0.45f,
			  MOB_BONE_CHEST, MOB_BONE_SPINE_MID, 0.72f, 0u,
			  body_mat, MOB_PAL_VENTRAL_BASE, body_tile, 2.2f, 1.0f, 1.0f, 1.0f, 1.00f, 0.08f, 0.10f },
			/* 4: Level wolf withers vs broad rounded ursine shoulder mound */
			{ chs->tx, chs->ty, chs->tz + chs->r1 * (is_bear ? 0.12f : 0.02f),
			  chs->r1 * (is_bear ? 1.06f : 0.94f), chs->r1 * (is_bear ? 1.16f : 1.02f), 0.0f, 0.56f,
			  MOB_BONE_CHEST, MOB_BONE_NECK, 0.70f, 0u,
			  body_mat, MOB_PAL_VENTRAL_BASE, body_tile, 2.2f, 1.0f, 1.0f, 1.0f, 0.98f,
			  is_bear ? 0.06f : 0.06f, 0.08f },
			/* 5: Thick muscular neck ruff seamlessly bridging chest -> neck */
			{ nck->hx, mob_lerpf(nck->hy, nck->ty, 0.28f), mob_lerpf(nck->hz, nck->tz, 0.28f),
			  nck->r0 * (is_bear ? 1.08f : 1.08f), nck->r0 * (is_bear ? 1.12f : 1.14f), 0.0f, 0.65f,
			  MOB_BONE_NECK, MOB_BONE_CHEST, 0.68f, 0u,
			  body_mat, MOB_PAL_VENTRAL_BASE, body_tile, 2.2f, 1.0f, 1.0f, 1.0f, 0.96f, 0.06f, 0.06f },
			/* 6: Upper neck */
			{ mob_lerpf(nck->hx, nck->tx, 0.76f), mob_lerpf(nck->hy, nck->ty, 0.76f), mob_lerpf(nck->hz, nck->tz, 0.76f),
			  nck->r1 * (is_bear ? 1.02f : 1.00f), nck->r1 * (is_bear ? 1.04f : 1.04f), 0.0f, 0.74f,
			  MOB_BONE_NECK, MOB_BONE_HEAD, 0.68f, 0u,
			  body_mat, MOB_PAL_PRIMARY, body_tile, 2.0f, 1.0f, 1.0f, 1.0f, 0.96f, 0.04f, 0.04f },
			/* 7: Cranium / Lupine cheek ruff / Ursine broad jowls */
			{ hd->hx, mob_lerpf(hd->hy, hd->ty, 0.20f), mob_lerpf(hd->hz, hd->tz, 0.20f) + hd->r0 * 0.08f,
			  hd->r0 * ruff_mul, hd->r0 * 1.00f, 0.0f, 0.82f,
			  MOB_BONE_HEAD, MOB_BONE_NECK, 0.88f, 0u,
			  body_mat, MOB_PAL_PRIMARY, body_tile, 1.8f, 1.0f, 1.0f, 1.0f, 0.98f, 0.06f, 0.02f },
			/* 8: Supraorbital brow / broad zygomatic arch */
			{ hd->hx, mob_lerpf(hd->hy, hd->ty, 0.60f), mob_lerpf(hd->hz, hd->tz, 0.60f) + hd->r0 * 0.10f,
			  hd->r0 * (is_bear ? 1.02f : 0.94f), hd->r0 * 0.94f, 0.0f, 0.88f,
			  MOB_BONE_HEAD, MOB_BONE_HEAD, 1.0f, 0u,
			  body_mat, MOB_PAL_PRIMARY, body_tile, 1.8f, 1.0f, 1.0f, 1.0f, 0.98f, 0.02f, 0.06f },
			/* 9: Crisp nasal stop / furred upper maxilla bridge */
			{ snt->hx, snt->hy, snt->hz + snt->r0 * 0.08f,
			  snt->r0 * (is_bear ? 0.92f : (is_cat ? 0.84f : 0.82f)),
			  snt->r0 * (is_bear ? 0.84f : 0.76f), 0.0f, 0.93f,
			  MOB_BONE_SNOUT, MOB_BONE_HEAD, 0.76f, 1u,
			  body_mat, muz_pal, body_tile, 1.8f, 0.98f, 0.97f, 0.96f, 0.96f, -0.04f, 0.0f },
			/* 10: Mid furred boxy muzzle */
			{ snt->hx, mob_lerpf(snt->hy, snt->ty, 0.56f), mob_lerpf(snt->hz, snt->tz, 0.56f) + snt->r0 * 0.06f,
			  mob_lerpf(snt->r0, snt->r1, 0.56f) * (is_bear ? 0.88f : (is_cat ? 0.80f : 0.78f)),
			  mob_lerpf(snt->r0, snt->r1, 0.56f) * (is_bear ? 0.80f : 0.72f), 0.0f, 0.97f,
			  MOB_BONE_SNOUT, MOB_BONE_SNOUT, 1.0f, 0u,
			  body_mat, muz_pal, body_tile, 1.8f, 0.96f, 0.95f, 0.94f, 0.95f, -0.02f, 0.0f },
			/* 11: Blunt boxy upper muzzle tip */
			{ snt->tx, snt->ty, snt->tz + snt->r1 * 0.04f,
			  snt->r1 * (is_bear ? 0.84f : (is_cat ? 0.74f : 0.76f)),
			  snt->r1 * (is_bear ? 0.74f : 0.68f), 0.0f, 1.00f,
			  MOB_BONE_SNOUT, MOB_BONE_SNOUT, 1.0f, 1u,
			  body_mat, muz_pal, body_tile, 1.8f, 0.92f, 0.91f, 0.90f, 0.91f, 0.0f, 0.0f }
		};
		mob_sd_add_profile_loft(&cage, spine, 12, 10, pu, pv, pred_cr,
		                        1.0f, 0.0f, 0.0f, 1, 1, is_bear ? 0.54f : 0.40f, 0.14f, NULL, NULL);

		/* Sculpted separate furred Lower Mandible / Jaw (strong chin & mouth cleft in side profile) */
		{
			float jw = snt->r0 * (is_bear ? 0.82f : (is_cat ? 0.68f : 0.68f));
			mob_sd_ring_t jaw[4] = {
				{ hd->hx, mob_lerpf(hd->hy, hd->ty, 0.30f), mob_lerpf(hd->hz, hd->tz, 0.30f) - hd->r0 * 0.42f,
				  hd->r0 * (is_bear ? 0.74f : 0.62f), hd->r0 * 0.38f, 0.0f, 0.00f,
				  MOB_BONE_HEAD, MOB_BONE_NECK, 0.90f, 0u,
				  body_mat, MOB_PAL_VENTRAL_BASE, body_tile, 1.8f, 0.90f, 0.89f, 0.88f, 0.86f, 0.0f, 0.0f },
				{ snt->hx, snt->hy + (snt->ty - snt->hy) * 0.08f, snt->hz - snt->r0 * 0.44f,
				  jw * 0.94f, snt->r0 * 0.36f, 0.0f, 0.38f,
				  MOB_BONE_SNOUT, MOB_BONE_HEAD, 0.72f, 0u,
				  body_mat, muz_pal, body_tile, 1.8f, 0.92f, 0.91f, 0.90f, 0.88f, 0.0f, 0.0f },
				{ snt->hx, mob_lerpf(snt->hy, snt->ty, 0.56f), mob_lerpf(snt->hz, snt->tz, 0.56f) - snt->r0 * 0.38f,
				  mob_lerpf(jw, snt->r1 * 0.64f, 0.55f), snt->r1 * 0.36f, 0.0f, 0.76f,
				  MOB_BONE_SNOUT, MOB_BONE_SNOUT, 1.0f, 0u,
				  body_mat, muz_pal, body_tile, 1.8f, 0.90f, 0.89f, 0.88f, 0.88f, 0.0f, 0.0f },
				{ snt->tx, snt->ty - snt->r1 * 0.10f, snt->tz - snt->r1 * 0.34f,
				  snt->r1 * (is_bear ? 0.64f : 0.52f), snt->r1 * 0.28f, 0.0f, 1.00f,
				  MOB_BONE_SNOUT, MOB_BONE_SNOUT, 1.0f, 1u,
				  body_mat, muz_pal, body_tile, 1.8f, 0.86f, 0.85f, 0.84f, 0.86f, 0.0f, 0.0f }
			};
			mob_sd_add_profile_loft(&cage, jaw, 4, 6, NULL, NULL, NULL,
			                        1.0f, 0.0f, 0.0f, 1, 1, 0.18f, 0.16f, NULL, NULL);
		}

		/* 4 Articulated 7-Ring Muscular Furred Predator Legs */
		static const uint8_t leg_up[4] = {
			MOB_BONE_LEG_FL_UP, MOB_BONE_LEG_FR_UP, MOB_BONE_LEG_BL_UP, MOB_BONE_LEG_BR_UP
		};
		static const uint8_t leg_lo[4] = {
			MOB_BONE_LEG_FL_LO, MOB_BONE_LEG_FR_LO, MOB_BONE_LEG_BL_LO, MOB_BONE_LEG_BR_LO
		};
		static const uint8_t leg_rt[4] = {
			MOB_BONE_CHEST, MOB_BONE_CHEST, MOB_BONE_PELVIS, MOB_BONE_PELVIS
		};
		uint8_t paw_pal = (dna->species == CREATURE_SPECIES_WOLF)
		                ? MOB_PAL_TERTIARY
		                : ((dna->pattern_type == CREATURE_PATTERN_BLAZE_SOCKS)
		                   ? MOB_PAL_SECONDARY : MOB_PAL_PRIMARY);
		for (int li = 0; li < 4; li++) {
			const mob_bone_t *ub = &skel.bones[leg_up[li]];
			const mob_bone_t *lb = &skel.bones[leg_lo[li]];
			int is_hind = (li >= 2);
			float med_x = (ub->hx < 0.0f) ? (ub->r0 * 0.26f) : (-ub->r0 * 0.26f);
			float m1_y_off = is_hind ? (ub->r0 * (is_bear ? 0.24f : 0.34f)) : (-ub->r0 * 0.24f);
			float j_y_off  = is_hind ? (-lb->r0 * (is_bear ? 0.16f : 0.32f)) : (lb->r0 * 0.06f);
			mob_sd_ring_t leg[7] = {
				/* 0: Muscular scapula / gluteal haunch root */
				{ ub->hx + med_x, ub->hy + (is_hind ? ub->r0 * 0.10f : -ub->r0 * 0.08f), ub->hz + ub->r0 * 0.56f,
				  ub->r0 * (is_bear ? 1.40f : 1.26f), ub->r0 * (is_bear ? 1.62f : (is_hind ? 1.72f : 1.54f)), 0.0f, 0.00f,
				  leg_up[li], leg_rt[li], 0.52f, 0u,
				  body_mat, MOB_PAL_PRIMARY, body_tile, 2.0f, 1.0f, 1.0f, 1.0f, 0.92f, 0.0f, 0.0f },
				/* 1: Elbow point (fore) / forward stifle bulge (hind) */
				{ mob_lerpf(ub->hx, ub->tx, 0.38f) + med_x * 0.35f,
				  mob_lerpf(ub->hy, ub->ty, 0.38f) + m1_y_off,
				  mob_lerpf(ub->hz, ub->tz, 0.38f),
				  mob_lerpf(ub->r0, ub->r1, 0.38f) * (is_bear ? 1.20f : 1.04f),
				  mob_lerpf(ub->r0, ub->r1, 0.38f) * (is_hind ? 1.46f : 1.30f), 0.0f, 0.18f,
				  leg_up[li], leg_up[li], 1.0f, 1u,
				  body_mat, MOB_PAL_PRIMARY, body_tile, 2.0f, 0.98f, 0.98f, 0.98f, 0.92f, 0.0f, 0.0f },
				/* 2: Muscular forearm / taut Achilles gaskin */
				{ mob_lerpf(ub->hx, ub->tx, 0.72f),
				  mob_lerpf(ub->hy, ub->ty, 0.72f) + (is_hind ? -ub->r1 * 0.10f : 0.0f),
				  mob_lerpf(ub->hz, ub->tz, 0.72f),
				  mob_lerpf(ub->r0, ub->r1, 0.72f) * (is_bear ? 1.12f : 0.92f),
				  mob_lerpf(ub->r0, ub->r1, 0.72f) * (is_bear ? 1.20f : (is_hind ? 1.18f : 1.04f)), 0.0f, 0.38f,
				  leg_up[li], leg_lo[li], 0.80f, 0u,
				  body_mat, MOB_PAL_PRIMARY, body_tile, 2.0f, 0.96f, 0.96f, 0.96f, 0.90f, 0.0f, 0.0f },
				/* 3: Creased carpus / sharp backward digitigrade hind hock */
				{ lb->hx, lb->hy + j_y_off, lb->hz,
				  lb->r0 * (is_bear ? 1.10f : 0.94f), lb->r0 * (is_hind ? 1.18f : 1.02f), 0.0f, 0.54f,
				  leg_lo[li], leg_up[li], 0.62f, 1u,
				  body_mat, paw_pal, body_tile, 2.0f, 0.94f, 0.94f, 0.94f, 0.88f, 0.0f, 0.0f },
				/* 4: Sturdy metacarpal / metatarsal cannon */
				{ mob_lerpf(lb->hx, lb->tx, 0.46f),
				  mob_lerpf(lb->hy, lb->ty, 0.46f),
				  mob_lerpf(lb->hz, lb->tz, 0.46f),
				  mob_lerpf(lb->r0, lb->r1, 0.46f) * (is_bear ? 1.06f : 0.86f),
				  mob_lerpf(lb->r0, lb->r1, 0.46f) * (is_bear ? 1.10f : 0.94f), 0.0f, 0.72f,
				  leg_lo[li], leg_lo[li], 1.0f, 0u,
				  body_mat, paw_pal, body_tile, 2.0f, 0.93f, 0.93f, 0.93f, 0.87f, 0.0f, 0.0f },
				/* 5: Wrist / ankle joint just above paw */
				{ mob_lerpf(lb->hx, lb->tx, 0.82f),
				  mob_lerpf(lb->hy, lb->ty, 0.82f) + lb->r1 * 0.08f,
				  mob_lerpf(lb->hz, lb->tz, 0.82f),
				  lb->r1 * (is_bear ? 1.10f : 0.92f), lb->r1 * (is_bear ? 1.16f : 1.00f), 0.0f, 0.88f,
				  leg_lo[li], leg_lo[li], 1.0f, 1u,
				  body_mat, paw_pal, body_tile, 2.0f, 0.91f, 0.91f, 0.91f, 0.85f, 0.0f, 0.0f },
				/* 6: Broad splayed paw cushion */
				{ lb->tx, lb->ty + lb->r1 * (is_bear ? 0.28f : 0.36f), lb->tz + lb->r1 * 0.14f,
				  lb->r1 * (is_bear ? 1.32f : 1.12f), lb->r1 * (is_bear ? 1.48f : 1.32f), 0.0f, 1.00f,
				  leg_lo[li], leg_lo[li], 1.0f, 1u,
				  body_mat, paw_pal, body_tile, 1.8f, 0.90f, 0.90f, 0.90f, 0.84f, 0.0f, 0.0f }
			};
			mob_sd_add_tube8(&cage, leg, 7, 1.0f, 0.0f, 0.0f, 0.18f, 0.12f);
		}

		mob_sd_subdivide(&cage, 2);
		mob_sd_emit_mesh(&cage, out);
		mob_sd_free(&cage);
	}

	/* 2. Multi-toe Padded Paws + Dark Glossy Claws (zero hooves) */
	{
		static const uint8_t lo_legs[4] = {
			MOB_BONE_LEG_FL_LO, MOB_BONE_LEG_FR_LO, MOB_BONE_LEG_BL_LO, MOB_BONE_LEG_BR_LO
		};
		uint8_t toe_pal = (dna->species == CREATURE_SPECIES_WOLF)
		                ? MOB_PAL_TERTIARY
		                : ((dna->pattern_type == CREATURE_PATTERN_BLAZE_SOCKS)
		                   ? MOB_PAL_SECONDARY : MOB_PAL_PRIMARY);
		for (int li = 0; li < 4; li++) {
			const mob_bone_t *lb = &skel.bones[lo_legs[li]];
			float pr = lb->r1 * (is_bear ? 1.24f : 1.05f);
			float px = lb->tx;
			float py = lb->ty + pr * (is_bear ? 0.18f : 0.30f);
			float pz = lb->tz + pr * 0.18f;
			for (int t = -1; t <= 1; t++) {
				float tx = px + (float)t * pr * 0.38f;
				float ty = py + pr * (0.52f - 0.10f * fabsf((float)t));
				uint32_t v0 = out->vtx_count;
				mob_emit_sphere(out, tx, ty, pz, pr * 0.28f, lo_legs[li], body_mat, 6u,
				                0.86f, 0.85f, 0.84f, 1.0f, 0.56f, 0.86f);
				for (uint32_t vi = v0; vi < out->vtx_count; vi++) {
					out->vtx[vi].pal_slot = toe_pal;
					out->vtx[vi].uv_tile  = body_tile;
				}
				mob_bone_t claw = {
					.parent = (int8_t)lo_legs[li],
					.hx = tx, .hy = ty + pr * 0.18f, .hz = pz + pr * 0.02f,
					.tx = tx, .ty = ty + pr * 0.54f, .tz = pz - pr * 0.12f,
					.r0 = pr * (is_bear ? 0.15f : 0.11f), .r1 = pr * 0.025f
				};
				mob_capsule_desc_t cd = {
					.bone_idx = lo_legs[li], .bone_idx2 = lo_legs[li], .mat_id = MOB_MAT_GLOSS,
					.pal_slot = MOB_PAL_BAKED, .sides = 5u, .cap_scale = 0.45f,
					.scale_u = 0.8f, .scale_v = 1.0f, .r = 0.14f, .g = 0.13f, .b = 0.12f, .a = 1.0f,
					.ao_lo = 0.50f, .ao_hi = 0.82f
				};
				mob_emit_bone_capsule_ex(out, &claw, &cd);
			}
		}
	}

	/* 3. Upright Pointed Furred Ears (wolf/fox/cat) or Compact Rounded Ursine Ears (bear) */
	{
		const mob_bone_t *hb = &skel.bones[MOB_BONE_HEAD];
		float hr = hb->r0;
		float hl = hb->ty - hb->hy;
		for (int s = -1; s <= 1; s += 2) {
			float ex = (float)s * hr * (is_bear ? 0.62f : 0.48f);
			float ey = hb->hy + hl * 0.22f;
			float ez = mob_lerpf(hb->hz, hb->tz, 0.22f) + hr * (is_bear ? 0.66f : 0.68f);
			float eh = hr * (is_bear ? 0.38f : (0.72f + 0.28f * dna->arch.quad.ear_size));
			mob_bone_t ear = {
				.parent = MOB_BONE_HEAD,
				.hx = ex, .hy = ey, .hz = ez,
				.tx = ex + (float)s * eh * (is_bear ? 0.28f : 0.20f),
				.ty = ey + eh * 0.22f, .tz = ez + eh,
				.r0 = hr * (is_bear ? 0.26f : 0.30f), .r1 = hr * (is_bear ? 0.18f : 0.065f)
			};
			mob_capsule_desc_t ed = {
				.bone_idx = MOB_BONE_HEAD, .bone_idx2 = MOB_BONE_HEAD,
				.mat_id = body_mat, .pal_slot = MOB_PAL_SECONDARY,
				.sides = 7u, .cap_scale = 0.38f, .scale_u = 1.0f, .scale_v = is_bear ? 0.44f : 0.54f,
				.r = 1.0f, .g = 1.0f, .b = 1.0f, .a = 1.0f,
				.inner_r = 0.86f, .inner_g = 0.72f, .inner_b = 0.68f, .inner_mix = 0.45f,
				.ao_lo = 0.62f, .ao_hi = 0.94f
			};
			mob_emit_bone_capsule_ex(out, &ear, &ed);
		}
	}

	/* 4. Hooded Predatory Eyes + Sculpted 3D Wet Rhinarium (no ball nose) */
	{
		const mob_bone_t *hb = &skel.bones[MOB_BONE_HEAD];
		const mob_bone_t *sb = &skel.bones[MOB_BONE_SNOUT];
		float hr = hb->r0;
		float hl = hb->ty - hb->hy;
		float baby_eye = 1.0f + 0.18f * (1.0f - mob_head_smoothstep(0.02f, 0.35f, age));
		float eye_r = hr * (is_bear ? 0.125f : 0.135f) * baby_eye;
		uint32_t ecol = is_bear ? 0x5A361EFFu
		              : (is_cat ? 0x98C63AFFu : 0xD89A28FFu);
		float ex = hr * (is_bear ? 0.50f : 0.44f);
		float ey = hb->hy + hl * (is_bear ? 0.66f : 0.62f);
		float ez = mob_lerpf(hb->hz, hb->tz, 0.60f) + hr * 0.24f;
		mob_emit_animal_eye(out, -ex, ey, ez, eye_r, ecol, MOB_BONE_HEAD,  0.34f, body_mat, MOB_PAL_PRIMARY);
		mob_emit_animal_eye(out,  ex, ey, ez, eye_r, ecol, MOB_BONE_HEAD, -0.34f, body_mat, MOB_PAL_PRIMARY);

		/* Sculpted 6-sided flattened wet black rhinarium (broad bear pad / sleek canine T-pad / feline triangle) */
		mob_sd_mesh_t nose_sd;
		mob_sd_init(&nose_sd);
		static const float rh_u[6] = {  1.00f,  0.62f, -0.62f, -1.00f, -0.74f,  0.74f };
		static const float rh_v[6] = { -0.18f,  0.72f,  0.72f, -0.18f, -0.82f, -0.82f };
		float nr = sb->r1 * (is_bear ? 0.48f : (is_cat ? 0.30f : 0.40f));
		float nw = nr * (is_bear ? 1.24f : (is_cat ? 1.08f : 1.14f));
		float nh = nr * (is_bear ? 0.86f : 0.80f);
		float nz = sb->tz + sb->r1 * 0.14f;
		mob_sd_ring_t rh[3] = {
			{ sb->tx, sb->ty - nr * 0.24f, nz + nr * 0.06f,
			  nw * 0.78f, nh * 0.78f, 0.0f, 0.00f,
			  MOB_BONE_SNOUT, MOB_BONE_SNOUT, 1.0f, 0u,
			  MOB_MAT_GLOSS, MOB_PAL_BAKED, MOB_TILE_COAT, 1.0f, 0.07f, 0.065f, 0.07f, 0.86f, 0.0f, 0.0f },
			{ sb->tx, sb->ty + nr * 0.24f, nz + nr * 0.04f,
			  nw * 1.00f, nh * 0.96f, 0.0f, 0.55f,
			  MOB_BONE_SNOUT, MOB_BONE_SNOUT, 1.0f, 1u,
			  MOB_MAT_GLOSS, MOB_PAL_BAKED, MOB_TILE_COAT, 1.0f, 0.055f, 0.05f, 0.055f, 0.92f, 0.0f, 0.0f },
			{ sb->tx, sb->ty + nr * 0.50f, nz - nr * 0.04f,
			  nw * 0.72f, nh * 0.68f, 0.0f, 1.00f,
			  MOB_BONE_SNOUT, MOB_BONE_SNOUT, 1.0f, 1u,
			  MOB_MAT_GLOSS, MOB_PAL_BAKED, MOB_TILE_COAT, 1.0f, 0.045f, 0.042f, 0.048f, 0.96f, 0.0f, 0.0f }
		};
		mob_sd_add_profile_loft(&nose_sd, rh, 3, 6, rh_u, rh_v, NULL,
		                        1.0f, 0.0f, 0.0f, 1, 1, 0.12f, 0.10f, NULL, NULL);
		mob_sd_subdivide(&nose_sd, 1);
		mob_sd_emit_mesh(&nose_sd, out);
		mob_sd_free(&nose_sd);
	}

	/* 5. Bushy Drooping Wolf/Fox Brush Tail (or compact rounded Bear tail) */
	{
		const mob_bone_t *tb = &skel.bones[MOB_BONE_TAIL];
		float pts[7][3], rads[7];
		int npts = is_bear ? 5 : 7;
		for (int s = 0; s < npts; s++) {
			float t = (float)s / (float)(npts - 1);
			pts[s][0] = tb->hx;
			if (is_bear) {
				pts[s][1] = mob_lerpf(tb->hy, tb->ty, t);
				pts[s][2] = mob_lerpf(tb->hz, tb->tz, t) + sinf(t * 3.14159f) * tb->r0 * 0.18f;
				rads[s]   = tb->r0 * mob_lerpf(1.05f, 0.55f, t);
			} else {
				/* Graceful straight diagonal canine brush sweeping cleanly from croup to hock */
				pts[s][1] = mob_lerpf(tb->hy, tb->ty, t);
				pts[s][2] = mob_lerpf(tb->hz, tb->tz, t * (0.86f + 0.14f * t));
				float plume = 0.66f + 0.68f * sinf(t * 2.55f);
				rads[s]   = tb->r0 * plume * (1.0f - 0.50f * t * t * t);
			}
		}
		mob_emit_curved_strand(out, pts, rads, (uint32_t)npts, 8u, 1.0f, 1.0f,
		                       MOB_BONE_TAIL, MOB_BONE_PELVIS, 0.85f,
		                       body_mat, MOB_PAL_PRIMARY, 1.0f, 1.0f, 1.0f, 0.64f, 0.98f);
	}

	mob_mesh3d_finalize(out, &skel);
	mob_mesh_apply_value_hierarchy(out, 0u, out->vtx_count, out->min_z, out->max_z);
	if (coat > 0.45f) {
		for (uint32_t i = 0; i < out->vtx_count; i++) {
			mob_vtx3d_t *v = &out->vtx[i];
			if (v->mat_id == MOB_MAT_WOOL && !(v->surf_flags & MOB_SURF_CUTOUT)) {
				uint8_t fw = is_bear ? 185u : 115u;
				if (v->bone_idx == MOB_BONE_NECK)       fw = is_bear ? 215u : 185u;
				else if (v->bone_idx == MOB_BONE_CHEST) fw = is_bear ? 210u : 165u;
				else if (v->bone_idx == MOB_BONE_TAIL)  fw = is_bear ? 145u : 220u;
				else if (v->bone_idx == MOB_BONE_LEG_FL_UP || v->bone_idx == MOB_BONE_LEG_FR_UP ||
				         v->bone_idx == MOB_BONE_LEG_BL_UP || v->bone_idx == MOB_BONE_LEG_BR_UP)
					fw = is_bear ? 135u : 75u;
				else if (v->bone_idx == MOB_BONE_LEG_FL_LO || v->bone_idx == MOB_BONE_LEG_FR_LO ||
				         v->bone_idx == MOB_BONE_LEG_BL_LO || v->bone_idx == MOB_BONE_LEG_BR_LO)
					fw = is_bear ? 75u : 32u;
				else if (v->bone_idx == MOB_BONE_HEAD)  fw = is_bear ? 55u : 38u;
				else if (v->bone_idx == MOB_BONE_SNOUT) fw = 0u;
				if (fw > 0u) {
					v->surf_flags |= (MOB_SURF_FUR_SHELL | MOB_SURF_FUR_COMBED);
					v->aux1 = fw;
				}
			}
		}
	}
}

/* Unified archetype-dispatched procedural 3D creature mesh builder. */
static inline void
mob_build_mesh(const creature_dna_t *dna, const creature_state_t *st,
               mob_mesh3d_t *out)
{
	if (!dna || !out) return;
	switch (dna->archetype) {
	case CREATURE_ARCH_PISCINE:
		mob_build_piscine_mesh(dna, st, out);
		break;
	case CREATURE_ARCH_AVIAN:
		mob_build_avian_mesh(dna, st, out);
		break;
	case CREATURE_ARCH_BIPED:
		mob_build_biped_mesh(dna, st, out);
		break;
	case CREATURE_ARCH_QUAD_CARNIVORE:
		mob_build_carnivore_mesh(dna, st, out);
		break;
	case CREATURE_ARCH_QUAD_UNGULATE:
	default:
		mob_build_ungulate_mesh(dna, st, out);
		break;
	}
}

#endif /* !ND_MOB_MESH3D_H */
