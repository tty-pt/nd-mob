/* mob_dna.h — Pure-C procedural creature DNA & state layout.
 *
 * Shared between server-side nd-mob / nd-obj and client-side renderers
 * (external/nd-mob-gl, mods/nd/seven). Zero external dependencies.
 *
 * Data layout invariants:
 *   - Archetype-specific morphology lives in a tagged union (`arch`) selected by
 *     `archetype`, eliminating field overloading across ungulates, fish, birds,
 *     and bipeds/humans.
 *   - 4-channel RGBA8 `palette[4]` is decoupled from static geometry so multiple
 *     individuals of the same build (e.g. humans with different skin/hair/garment
 *     colors or lambs with different fleece tones) share one GPU VBO and render
 *     in a single instanced draw call.
 */

#ifndef ND_MOB_DNA_H
#define ND_MOB_DNA_H

#include <stdint.h>

typedef enum {
	CREATURE_ARCH_QUAD_UNGULATE = 0,
	CREATURE_ARCH_QUAD_CARNIVORE,
	CREATURE_ARCH_AVIAN,
	CREATURE_ARCH_PISCINE,
	CREATURE_ARCH_BIPED,
	CREATURE_ARCH_COUNT
} creature_archetype_t;

typedef enum {
	CREATURE_PATTERN_SOLID = 0,
	CREATURE_PATTERN_SPOTTED,
	CREATURE_PATTERN_PATCHED,
	CREATURE_PATTERN_BLAZE_SOCKS,
	CREATURE_PATTERN_STRIPED,
	CREATURE_PATTERN_SPECKLED
} creature_pattern_t;

typedef enum {
	MOB_PAL_BAKED     = 0, /* Use baked vertex RGB directly (eyes, catchlights, teeth) */
	MOB_PAL_PRIMARY   = 1, /* Primary coat / skin tone (palette[0]) */
	MOB_PAL_SECONDARY = 2, /* Secondary markings / hair / fins (palette[1]) */
	MOB_PAL_TERTIARY  = 3, /* Hooves / horns / beak / top garment (palette[2]) */
	MOB_PAL_ACCENT       = 4, /* Trim / bottom garment / cloak / armor (palette[3]) */
	MOB_PAL_COUNT        = 5,
	/* Slots 16..255 encode live dorsal-to-ventral countershading:
	 *   mix(palette[0], palette[2], (pal_slot - 16) / 239.0) */
	MOB_PAL_VENTRAL_BASE = 16
} mob_pal_slot_t;

typedef enum {
	CREATURE_SPECIES_LAMB = 0,
	CREATURE_SPECIES_SHEEP,
	CREATURE_SPECIES_COW,
	CREATURE_SPECIES_HORSE,
	CREATURE_SPECIES_PIG,
	/* Piscine species (external/nd-mob/data/mobs.dsv) */
	CREATURE_SPECIES_GOLDFISH,
	CREATURE_SPECIES_SALMON,
	CREATURE_SPECIES_TUNA,
	CREATURE_SPECIES_KOIFISH,
	CREATURE_SPECIES_DOLPHIN,
	CREATURE_SPECIES_SHARK,
	CREATURE_SPECIES_MOONFISH,
	CREATURE_SPECIES_RAINBOWFISH,
	/* Avian species (external/nd-mob/data/mobs.dsv) */
	CREATURE_SPECIES_ICEBIRD,
	CREATURE_SPECIES_PARROT,
	CREATURE_SPECIES_SWALLOW,
	CREATURE_SPECIES_WOODPECKER,
	CREATURE_SPECIES_SPARROW,
	CREATURE_SPECIES_OWL,
	/* Biped / humanoid species */
	CREATURE_SPECIES_HUMAN,
	/* Quadruped carnivore species */
	CREATURE_SPECIES_WOLF,
	CREATURE_SPECIES_FOX,
	CREATURE_SPECIES_BEAR,
	CREATURE_SPECIES_CAT,
	CREATURE_SPECIES_COUNT
} creature_species_t;

/* Archetype-specific morphology descriptors (tagged by creature_dna_t.archetype) */
typedef struct {
	float belly_roundness;
	float neck_arch;
	float snout_length;
	float horn_size;
	float horn_curl;
	float ear_size;
	float ear_droop;
	float tail_length;
} creature_quad_genes_t;

typedef struct {
	float body_depth;
	float snout_taper;
	float dorsal_fin;
	float pectoral_span;
	float caudal_length;
	float scale_gloss;
} creature_piscine_genes_t;

typedef struct {
	float breast_depth;
	float beak_length;
	float wingspan;
	float crest_size;
	float tail_fan;
	float plumage_density;
} creature_avian_genes_t;

/* WoW-style parametric facial traits for bipeds/humanoids.
 * Continuous sliders in [0.0, 1.0], centered at 0.50 for neutral human. */
typedef struct {
	float    jaw_width;        /* 0.0 narrow/delicate, 1.0 heavy square jaw */
	float    chin_proj;        /* 0.0 receding, 1.0 strong prominent chin */
	float    cheekbone;        /* 0.0 soft/flat, 1.0 high chiseled zygomatic */
	float    brow_depth;       /* 0.0 smooth/soft, 1.0 heavy overhanging brow */
	float    nose_length;      /* 0.0 short/button, 1.0 long aquiline */
	float    nose_width;       /* 0.0 narrow bridge/wings, 1.0 broad nose */
	float    nose_bridge;      /* 0.0 concave/button, 0.5 straight, 1.0 roman */
	float    eye_size;         /* 0.0 deep/narrow, 1.0 large expressive */
	float    eye_tilt;         /* 0.0 downturned, 0.5 level, 1.0 almond/upturned */
	float    lip_fullness;     /* 0.0 thin, 1.0 full sculpted lips */
	float    ear_point;        /* 0.0 round human, 1.0 pointed elf/orc */
	uint32_t eye_color;        /* RGBA8 iris color */
	uint8_t  brow_style;       /* 0=normal, 1=thick/bushy, 2=arched, 3=furrowed */
	uint8_t  _pad[3];
} creature_face_genes_t;

typedef struct {
	float   torso_v_taper;   /* 0.0 = compact/soft, 1.0 = broad-shouldered */
	float   arm_length;      /* normalized 0.0..1.0 */
	float   leg_length;      /* normalized 0.0..1.0 */
	float   hair_length;     /* 0.0 = cropped/bald, 1.0 = long */
	uint8_t hair_style;      /* 0 = cropped, 1 = medium cap, 2 = long back, 3 = crown */
	uint8_t beard_style;     /* 0 = none, 1 = short, 2 = full */
	uint8_t garment_top;     /* 0 = cloth tunic, 1 = leather vest, 2 = metal cuirass */
	uint8_t garment_bottom;  /* 0 = trousers, 1 = long robe */
	uint8_t headgear;        /* 0 = none, 1 = cloth hood/cap, 2 = metal helm */
	uint8_t cloak_len;       /* 0 = none, 1 = short cape, 2 = long cloak */
	uint8_t weapon_r;        /* 0 = none, 1 = sword, 2 = staff, 3 = bow, 4 = axe, 5 = lantern */
	uint8_t weapon_l;        /* 0 = none, 1 = shield, 2 = quiver, 3 = backpack, 4 = lantern */
	creature_face_genes_t face;
} creature_biped_genes_t;

typedef struct {
	uint8_t archetype;      /* creature_archetype_t */
	uint8_t species;        /* creature_species_t */
	uint8_t pattern_type;   /* creature_pattern_t */
	uint8_t _pad;

	/* Metric scale (adult archetype scale in meters; ~0.72 lamb, ~1.72 human) */
	float base_scale;

	/* Shared core proportions (normalized 0.0..1.0) */
	float torso_length;
	float chest_depth;
	float shoulder_width;
	float hip_width;
	float neck_length;
	float head_scale;
	float limb_length;
	float joint_thickness;
	float coat_density;     /* wool / fur / plumage / surface fuzz */

	/* Tagged archetype-specific genes (selected by `archetype`) */
	union {
		creature_quad_genes_t    quad;
		creature_piscine_genes_t piscine;
		creature_avian_genes_t   avian;
		creature_biped_genes_t   biped;
	} arch;

	/* 4-channel runtime palette (RGBA8: [0]=primary/skin, [1]=secondary/hair,
	 * [2]=tertiary/top-garment/hoof, [3]=accent/bottom-garment/cloak) */
	uint32_t palette[4];
	float    pattern_scale;
	uint32_t seed;
} creature_dna_t;

typedef struct {
	float age;              /* 0.0 (newborn) -> 1.0 (elder) */
	float weight;           /* 0.0 (emaciated) -> 1.0 (well-fed) */
	uint8_t coat_state;     /* 0 = normal, 1 = sheared/molted */
	uint8_t _pad[3];
	uint32_t seed;          /* runtime variation / asymmetry seed */
} creature_state_t;

/* Deterministic 32-bit FNV-1a hash of structural geometry genes ONLY.
 * Explicitly EXCLUDES `palette[]` and `seed` so differently colored individuals
 * of the same structural build share one GPU VBO and render in one draw call. */
static inline uint32_t
creature_fnv1a_u32(uint32_t h, uint32_t v)
{
	for (int i = 0; i < 4; i++) {
		h ^= (v >> (i * 8)) & 0xFFu;
		h *= 16777619u;
	}
	return h;
}

static inline uint32_t
creature_q16(float f)
{
	if (f < -100.0f) f = -100.0f;
	if (f >  100.0f) f =  100.0f;
	int32_t q = (int32_t)(f * 100.0f + (f >= 0.0f ? 0.5f : -0.5f));
	return (uint32_t)q;
}

/* 5-stage ontogeny bucket shared by geometry hashing and GPU species cache:
 *   0 = baby/newborn (<0.14), 1 = child/juvenile (<0.32),
 *   2 = youth/adolescent (<0.50), 3 = prime adult (<0.76), 4 = elder (>=0.76). */
static inline uint32_t
creature_age_bucket(float age)
{
	if (age < 0.14f) return 0u;
	if (age < 0.32f) return 1u;
	if (age < 0.50f) return 2u;
	if (age < 0.76f) return 3u;
	return 4u;
}

static inline creature_face_genes_t
creature_face_default(void)
{
	creature_face_genes_t f = {
		.jaw_width    = 0.50f,
		.chin_proj    = 0.50f,
		.cheekbone    = 0.50f,
		.brow_depth   = 0.48f,
		.nose_length  = 0.50f,
		.nose_width   = 0.48f,
		.nose_bridge  = 0.50f,
		.eye_size     = 0.52f,
		.eye_tilt     = 0.52f,
		.lip_fullness = 0.50f,
		.ear_point    = 0.00f,
		.eye_color    = 0x4A6B82FFu, /* slate steel-blue */
		.brow_style   = 0u,
		._pad         = { 0u, 0u, 0u }
	};
	return f;
}

static inline creature_face_genes_t
creature_face_from_seed(uint32_t seed)
{
	static const uint32_t k_eyes[8] = {
		0x4A6B82FFu, /* steel blue */
		0x3C6B46FFu, /* forest emerald */
		0x5E4026FFu, /* warm hazel brown */
		0x2E2218FFu, /* deep espresso */
		0x7C6834FFu, /* golden amber */
		0x5C7A8EFFu, /* pale ice blue */
		0x68543CFFu, /* bronze hazel */
		0x4C5A68FFu  /* storm gray */
	};
	uint32_t h = creature_fnv1a_u32(2166136261u, seed ^ 0x9E3779B9u);
	float u[11];
	for (int i = 0; i < 11; i++) {
		h = creature_fnv1a_u32(h, (uint32_t)(i + 17));
		u[i] = (float)(h & 0xFFFFu) / 65535.0f;
	}
	creature_face_genes_t f = {
		.jaw_width    = 0.22f + 0.58f * u[0],
		.chin_proj    = 0.25f + 0.55f * u[1],
		.cheekbone    = 0.22f + 0.62f * u[2],
		.brow_depth   = 0.20f + 0.62f * u[3],
		.nose_length  = 0.25f + 0.52f * u[4],
		.nose_width   = 0.24f + 0.56f * u[5],
		.nose_bridge  = 0.20f + 0.65f * u[6],
		.eye_size     = 0.28f + 0.52f * u[7],
		.eye_tilt     = 0.28f + 0.48f * u[8],
		.lip_fullness = 0.25f + 0.55f * u[9],
		.ear_point    = 0.00f,
		.eye_color    = k_eyes[(h >> 16) & 7u],
		.brow_style   = (uint8_t)((h >> 24) & 3u),
		._pad         = { 0u, 0u, 0u }
	};
	return f;
}

static inline uint32_t
creature_dna_geom_hash(const creature_dna_t *d, const creature_state_t *st)
{
	if (!d) return 0u;
	uint32_t h = 2166136261u;
	h = creature_fnv1a_u32(h, ((uint32_t)d->archetype << 24) |
	                          ((uint32_t)d->species << 16) |
	                          ((uint32_t)d->pattern_type << 8) |
	                          (st ? (uint32_t)st->coat_state : 0u));
	/* Quantized 5-stage age & 3-stage weight buckets */
	float age = st ? st->age : 0.6f;
	uint32_t ab = creature_age_bucket(age);
	float wt = st ? st->weight : 0.6f;
	uint32_t wb = (wt < 0.35f) ? 0u : ((wt < 0.75f) ? 1u : 2u);
	h = creature_fnv1a_u32(h, (ab << 8) | wb);

	h = creature_fnv1a_u32(h, creature_q16(d->base_scale));
	h = creature_fnv1a_u32(h, creature_q16(d->torso_length));
	h = creature_fnv1a_u32(h, creature_q16(d->chest_depth));
	h = creature_fnv1a_u32(h, creature_q16(d->shoulder_width));
	h = creature_fnv1a_u32(h, creature_q16(d->hip_width));
	h = creature_fnv1a_u32(h, creature_q16(d->neck_length));
	h = creature_fnv1a_u32(h, creature_q16(d->head_scale));
	h = creature_fnv1a_u32(h, creature_q16(d->limb_length));
	h = creature_fnv1a_u32(h, creature_q16(d->joint_thickness));
	h = creature_fnv1a_u32(h, creature_q16(d->coat_density));

	switch (d->archetype) {
	case CREATURE_ARCH_PISCINE:
		h = creature_fnv1a_u32(h, creature_q16(d->arch.piscine.body_depth));
		h = creature_fnv1a_u32(h, creature_q16(d->arch.piscine.snout_taper));
		h = creature_fnv1a_u32(h, creature_q16(d->arch.piscine.dorsal_fin));
		h = creature_fnv1a_u32(h, creature_q16(d->arch.piscine.pectoral_span));
		h = creature_fnv1a_u32(h, creature_q16(d->arch.piscine.caudal_length));
		h = creature_fnv1a_u32(h, creature_q16(d->arch.piscine.scale_gloss));
		break;
	case CREATURE_ARCH_AVIAN:
		h = creature_fnv1a_u32(h, creature_q16(d->arch.avian.breast_depth));
		h = creature_fnv1a_u32(h, creature_q16(d->arch.avian.beak_length));
		h = creature_fnv1a_u32(h, creature_q16(d->arch.avian.wingspan));
		h = creature_fnv1a_u32(h, creature_q16(d->arch.avian.crest_size));
		h = creature_fnv1a_u32(h, creature_q16(d->arch.avian.tail_fan));
		h = creature_fnv1a_u32(h, creature_q16(d->arch.avian.plumage_density));
		break;
	case CREATURE_ARCH_BIPED: {
		const creature_face_genes_t *fc = &d->arch.biped.face;
		h = creature_fnv1a_u32(h, creature_q16(d->arch.biped.torso_v_taper));
		h = creature_fnv1a_u32(h, creature_q16(d->arch.biped.arm_length));
		h = creature_fnv1a_u32(h, creature_q16(d->arch.biped.leg_length));
		h = creature_fnv1a_u32(h, creature_q16(d->arch.biped.hair_length));
		h = creature_fnv1a_u32(h, ((uint32_t)d->arch.biped.hair_style << 24) |
		                          ((uint32_t)d->arch.biped.beard_style << 16) |
		                          ((uint32_t)d->arch.biped.garment_top << 8) |
		                          (uint32_t)d->arch.biped.garment_bottom);
		h = creature_fnv1a_u32(h, ((uint32_t)d->arch.biped.headgear << 24) |
		                          ((uint32_t)d->arch.biped.cloak_len << 16) |
		                          ((uint32_t)d->arch.biped.weapon_r << 8) |
		                          (uint32_t)d->arch.biped.weapon_l);
		h = creature_fnv1a_u32(h, (uint32_t)fc->brow_style);
		h = creature_fnv1a_u32(h, creature_q16(fc->jaw_width));
		h = creature_fnv1a_u32(h, creature_q16(fc->chin_proj));
		h = creature_fnv1a_u32(h, creature_q16(fc->cheekbone));
		h = creature_fnv1a_u32(h, creature_q16(fc->brow_depth));
		h = creature_fnv1a_u32(h, creature_q16(fc->nose_length));
		h = creature_fnv1a_u32(h, creature_q16(fc->nose_width));
		h = creature_fnv1a_u32(h, creature_q16(fc->nose_bridge));
		h = creature_fnv1a_u32(h, creature_q16(fc->eye_size));
		h = creature_fnv1a_u32(h, creature_q16(fc->eye_tilt));
		h = creature_fnv1a_u32(h, creature_q16(fc->lip_fullness));
		h = creature_fnv1a_u32(h, creature_q16(fc->ear_point));
		h = creature_fnv1a_u32(h, fc->eye_color);
		break;
	}
	case CREATURE_ARCH_QUAD_UNGULATE:
	case CREATURE_ARCH_QUAD_CARNIVORE:
	default:
		h = creature_fnv1a_u32(h, creature_q16(d->arch.quad.belly_roundness));
		h = creature_fnv1a_u32(h, creature_q16(d->arch.quad.neck_arch));
		h = creature_fnv1a_u32(h, creature_q16(d->arch.quad.snout_length));
		h = creature_fnv1a_u32(h, creature_q16(d->arch.quad.horn_size));
		h = creature_fnv1a_u32(h, creature_q16(d->arch.quad.horn_curl));
		h = creature_fnv1a_u32(h, creature_q16(d->arch.quad.ear_size));
		h = creature_fnv1a_u32(h, creature_q16(d->arch.quad.ear_droop));
		h = creature_fnv1a_u32(h, creature_q16(d->arch.quad.tail_length));
		break;
	}
	return h;
}

static inline creature_dna_t
creature_dna_lamb_default(uint32_t seed)
{
	creature_dna_t d = {
		.archetype = CREATURE_ARCH_QUAD_UNGULATE,
		.species = CREATURE_SPECIES_LAMB,
		.pattern_type = CREATURE_PATTERN_PATCHED,
		.base_scale = 0.72f,
		.torso_length = 0.42f,
		.chest_depth = 0.48f,
		.shoulder_width = 0.42f,
		.hip_width = 0.44f,
		.neck_length = 0.34f,
		.head_scale = 0.58f,
		.limb_length = 0.42f,
		.joint_thickness = 0.42f,
		.coat_density = 0.90f,
		.arch.quad = {
			.belly_roundness = 0.65f,
			.neck_arch = 0.35f,
			.snout_length = 0.32f,
			.horn_size = 0.18f,
			.horn_curl = 0.65f,
			.ear_size = 0.58f,
			.ear_droop = 0.68f,
			.tail_length = 0.28f,
		},
		.palette = {
			0xF6F2EAFFu, /* [0] warm fleece white */
			0x383330FFu, /* [1] dark face / ears / lower-leg wool */
			0x262320FFu, /* [2] dark hoof / horn */
			0x68544CFFu, /* [3] warm inner-ear / accent */
		},
		.pattern_scale = 1.0f,
		.seed = seed,
	};
	return d;
}

static inline creature_dna_t
creature_dna_human_default(uint32_t seed)
{
	creature_dna_t d = {
		.archetype = CREATURE_ARCH_BIPED,
		.species = CREATURE_SPECIES_HUMAN,
		.pattern_type = CREATURE_PATTERN_SOLID,
		.base_scale = 1.72f,
		.torso_length = 0.52f,
		.chest_depth = 0.46f,
		.shoulder_width = 0.54f,
		.hip_width = 0.46f,
		.neck_length = 0.42f,
		.head_scale = 0.50f,
		.limb_length = 0.52f,
		.joint_thickness = 0.46f,
		.coat_density = 0.10f,
		.arch.biped = {
			.torso_v_taper = 0.55f,
			.arm_length = 0.52f,
			.leg_length = 0.52f,
			.hair_length = 0.35f,
			.hair_style = 1u,
			.beard_style = 0u,
			.garment_top = 0u,
			.garment_bottom = 0u,
			.headgear = 0u,
			.cloak_len = 0u,
		},
		.palette = {
			0xD8A886FFu, /* [0] skin tone */
			0x3D2A1EFFu, /* [1] hair / brow / beard */
			0x4A6E8AFFu, /* [2] top garment (tunic / cuirass) */
			0x3E3832FFu, /* [3] bottom garment / cloak / boots base */
		},
		.pattern_scale = 1.0f,
		.seed = seed,
	};
	d.arch.biped.face = creature_face_default();
	if (seed != 0u) {
		static const uint32_t k_skin[6] = {
			0xF2C9ACFFu, 0xE2B492FFu, 0xD8A886FFu,
			0xBC845CFFu, 0x945F3CFFu, 0x6B4228FFu
		};
		static const uint32_t k_hair[6] = {
			0x1E1816FFu, 0x3D2A1EFFu, 0x6B4628FFu,
			0xA67C46FFu, 0x8F3A22FFu, 0x7E7C78FFu
		};
		static const uint32_t k_top[6] = {
			0x4A6E8AFFu, 0x8E3B32FFu, 0x3E6B48FFu,
			0x7A5E36FFu, 0x5B4B7AFFu, 0x968E80FFu
		};
		static const uint32_t k_bot[4] = {
			0x3E3832FFu, 0x2F3640FFu, 0x4A3A2CFFu, 0x344238FFu
		};
		uint32_t h = creature_fnv1a_u32(2166136261u, seed);
		d.palette[0] = k_skin[h % 6u];
		d.palette[1] = k_hair[(h >> 5) % 6u];
		d.palette[2] = k_top[(h >> 10) % 6u];
		d.palette[3] = k_bot[(h >> 15) % 4u];
	}
	return d;
}

static inline creature_dna_t
creature_dna_for_species(uint8_t species, uint32_t seed)
{
	creature_dna_t d = creature_dna_lamb_default(seed);
	d.species = species;
	switch (species) {
	case CREATURE_SPECIES_LAMB:
		return d;
	case CREATURE_SPECIES_SHEEP:
		d.base_scale = 0.84f;
		d.arch.quad.horn_size = 0.48f;
		d.coat_density = 0.96f;
		return d;
	case CREATURE_SPECIES_COW:
		d.pattern_type = CREATURE_PATTERN_SPOTTED;
		d.base_scale = 1.38f;
		d.torso_length = 0.68f;
		d.chest_depth = 0.64f;
		d.shoulder_width = 0.58f;
		d.hip_width = 0.62f;
		d.neck_length = 0.42f;
		d.head_scale = 0.55f;
		d.limb_length = 0.52f;
		d.joint_thickness = 0.58f;
		d.coat_density = 0.16f;
		d.arch.quad.belly_roundness = 0.70f;
		d.arch.quad.snout_length = 0.58f;
		d.arch.quad.horn_size = 0.52f;
		d.arch.quad.horn_curl = 0.22f;
		d.arch.quad.ear_size = 0.50f;
		d.arch.quad.ear_droop = 0.35f;
		d.arch.quad.tail_length = 0.75f;
		d.palette[0] = 0xEFECE6FFu;
		d.palette[1] = 0x3B2F28FFu;
		d.palette[2] = 0x2A2420FFu;
		d.palette[3] = 0xD8A8A0FFu;
		return d;
	case CREATURE_SPECIES_HORSE:
		d.pattern_type = CREATURE_PATTERN_BLAZE_SOCKS;
		d.base_scale = 1.54f;
		d.torso_length = 0.72f;
		d.chest_depth = 0.54f;
		d.shoulder_width = 0.44f;
		d.hip_width = 0.48f;
		d.neck_length = 0.82f;
		d.head_scale = 0.48f;
		d.limb_length = 0.86f;
		d.joint_thickness = 0.34f;
		d.coat_density = 0.14f;
		d.arch.quad.belly_roundness = 0.36f;
		d.arch.quad.neck_arch = 0.65f;
		d.arch.quad.snout_length = 0.74f;
		d.arch.quad.horn_size = 0.0f;
		d.arch.quad.ear_size = 0.42f;
		d.arch.quad.ear_droop = 0.05f;
		d.arch.quad.tail_length = 0.88f;
		d.palette[0] = 0x7A4728FFu;
		d.palette[1] = 0x2D1C14FFu;
		d.palette[2] = 0x1E1A18FFu;
		d.palette[3] = 0xE6DDD2FFu;
		return d;
	case CREATURE_SPECIES_PIG:
		d.pattern_type = CREATURE_PATTERN_SOLID;
		d.base_scale = 0.78f;
		d.torso_length = 0.56f;
		d.chest_depth = 0.62f;
		d.shoulder_width = 0.54f;
		d.hip_width = 0.56f;
		d.neck_length = 0.18f;
		d.head_scale = 0.56f;
		d.limb_length = 0.24f;
		d.joint_thickness = 0.52f;
		d.coat_density = 0.08f;
		d.arch.quad.belly_roundness = 0.88f;
		d.arch.quad.snout_length = 0.54f;
		d.arch.quad.horn_size = 0.0f;
		d.arch.quad.ear_size = 0.56f;
		d.arch.quad.ear_droop = 0.55f;
		d.arch.quad.tail_length = 0.22f;
		d.palette[0] = 0xE2A298FFu;
		d.palette[1] = 0xC47C74FFu;
		d.palette[2] = 0x4A3A36FFu;
		d.palette[3] = 0xF0B8B0FFu;
		return d;

	/* ---- Piscine species ---- */
	case CREATURE_SPECIES_GOLDFISH:
		d.archetype = CREATURE_ARCH_PISCINE;
		d.pattern_type = CREATURE_PATTERN_SOLID;
		d.base_scale = 0.14f;
		d.torso_length = 0.40f;
		d.chest_depth = 0.72f;
		d.shoulder_width = 0.52f;
		d.coat_density = 0.85f;
		d.arch.piscine = (creature_piscine_genes_t){
			.body_depth = 0.72f, .snout_taper = 0.25f, .dorsal_fin = 0.58f,
			.pectoral_span = 0.62f, .caudal_length = 0.85f, .scale_gloss = 0.85f,
		};
		d.palette[0] = 0xF57C1EFFu;
		d.palette[1] = 0xFFD068FFu;
		d.palette[2] = 0xFFE8B0FFu;
		d.palette[3] = 0xF89838FFu;
		return d;
	case CREATURE_SPECIES_SALMON:
		d.archetype = CREATURE_ARCH_PISCINE;
		d.pattern_type = CREATURE_PATTERN_STRIPED;
		d.base_scale = 0.72f;
		d.torso_length = 0.72f;
		d.chest_depth = 0.46f;
		d.shoulder_width = 0.38f;
		d.coat_density = 0.80f;
		d.arch.piscine = (creature_piscine_genes_t){
			.body_depth = 0.46f, .snout_taper = 0.45f, .dorsal_fin = 0.42f,
			.pectoral_span = 0.45f, .caudal_length = 0.56f, .scale_gloss = 0.80f,
		};
		d.palette[0] = 0x46727EFFu;
		d.palette[1] = 0xD66C5CFFu;
		d.palette[2] = 0xD2DCE0FFu;
		d.palette[3] = 0x90AEB8FFu;
		return d;
	case CREATURE_SPECIES_TUNA:
		d.archetype = CREATURE_ARCH_PISCINE;
		d.pattern_type = CREATURE_PATTERN_SOLID;
		d.base_scale = 1.35f;
		d.torso_length = 0.76f;
		d.chest_depth = 0.58f;
		d.shoulder_width = 0.48f;
		d.coat_density = 0.90f;
		d.arch.piscine = (creature_piscine_genes_t){
			.body_depth = 0.58f, .snout_taper = 0.48f, .dorsal_fin = 0.55f,
			.pectoral_span = 0.52f, .caudal_length = 0.72f, .scale_gloss = 0.90f,
		};
		d.palette[0] = 0x264A72FFu;
		d.palette[1] = 0x8CA4B8FFu;
		d.palette[2] = 0xDDE6EEFFu;
		d.palette[3] = 0x4E7298FFu;
		return d;
	case CREATURE_SPECIES_KOIFISH:
		d.archetype = CREATURE_ARCH_PISCINE;
		d.pattern_type = CREATURE_PATTERN_PATCHED;
		d.base_scale = 0.58f;
		d.torso_length = 0.58f;
		d.chest_depth = 0.56f;
		d.shoulder_width = 0.48f;
		d.coat_density = 0.85f;
		d.arch.piscine = (creature_piscine_genes_t){
			.body_depth = 0.56f, .snout_taper = 0.34f, .dorsal_fin = 0.52f,
			.pectoral_span = 0.68f, .caudal_length = 0.76f, .scale_gloss = 0.85f,
		};
		d.palette[0] = 0xF8F4ECFFu;
		d.palette[1] = 0xE03A24FFu;
		d.palette[2] = 0xF6B042FFu;
		d.palette[3] = 0x2A2828FFu;
		return d;
	case CREATURE_SPECIES_DOLPHIN:
		d.archetype = CREATURE_ARCH_PISCINE;
		d.pattern_type = CREATURE_PATTERN_SOLID;
		d.base_scale = 2.05f;
		d.torso_length = 0.86f;
		d.chest_depth = 0.46f;
		d.shoulder_width = 0.42f;
		d.coat_density = 0.25f;
		d.arch.piscine = (creature_piscine_genes_t){
			.body_depth = 0.46f, .snout_taper = 0.82f, .dorsal_fin = 0.68f,
			.pectoral_span = 0.64f, .caudal_length = 0.68f, .scale_gloss = 0.25f,
		};
		d.palette[0] = 0x6A8298FFu;
		d.palette[1] = 0x4E6478FFu;
		d.palette[2] = 0xDCE4ECFFu;
		d.palette[3] = 0x8CA2B8FFu;
		return d;
	case CREATURE_SPECIES_SHARK:
		d.archetype = CREATURE_ARCH_PISCINE;
		d.pattern_type = CREATURE_PATTERN_SOLID;
		d.base_scale = 2.75f;
		d.torso_length = 0.92f;
		d.chest_depth = 0.48f;
		d.shoulder_width = 0.46f;
		d.coat_density = 0.30f;
		d.arch.piscine = (creature_piscine_genes_t){
			.body_depth = 0.48f, .snout_taper = 0.72f, .dorsal_fin = 0.98f,
			.pectoral_span = 0.84f, .caudal_length = 0.86f, .scale_gloss = 0.30f,
		};
		d.palette[0] = 0x525E6AFFu;
		d.palette[1] = 0x3A444EFFu;
		d.palette[2] = 0xCFD8DEFFu;
		d.palette[3] = 0x707C86FFu;
		return d;
	case CREATURE_SPECIES_MOONFISH:
		d.archetype = CREATURE_ARCH_PISCINE;
		d.pattern_type = CREATURE_PATTERN_SPOTTED;
		d.base_scale = 0.86f;
		d.torso_length = 0.28f;
		d.chest_depth = 0.98f;
		d.shoulder_width = 0.28f;
		d.coat_density = 0.92f;
		d.arch.piscine = (creature_piscine_genes_t){
			.body_depth = 0.98f, .snout_taper = 0.22f, .dorsal_fin = 0.72f,
			.pectoral_span = 0.70f, .caudal_length = 0.58f, .scale_gloss = 0.92f,
		};
		d.palette[0] = 0x9CB2D4FFu;
		d.palette[1] = 0xE06E68FFu;
		d.palette[2] = 0xE6EEFAFFu;
		d.palette[3] = 0xC8D8ECFFu;
		return d;
	case CREATURE_SPECIES_RAINBOWFISH:
		d.archetype = CREATURE_ARCH_PISCINE;
		d.pattern_type = CREATURE_PATTERN_STRIPED;
		d.base_scale = 0.13f;
		d.torso_length = 0.50f;
		d.chest_depth = 0.62f;
		d.shoulder_width = 0.36f;
		d.coat_density = 0.95f;
		d.arch.piscine = (creature_piscine_genes_t){
			.body_depth = 0.62f, .snout_taper = 0.28f, .dorsal_fin = 0.64f,
			.pectoral_span = 0.56f, .caudal_length = 0.66f, .scale_gloss = 0.95f,
		};
		d.palette[0] = 0x2EC4D6FFu;
		d.palette[1] = 0xF45B69FFu;
		d.palette[2] = 0xF9D648FFu;
		d.palette[3] = 0x7CF0A8FFu;
		return d;

	/* ---- Avian species ---- */
	case CREATURE_SPECIES_ICEBIRD:
		d.archetype = CREATURE_ARCH_AVIAN;
		d.pattern_type = CREATURE_PATTERN_PATCHED;
		d.base_scale = 0.64f;
		d.torso_length = 0.56f;
		d.chest_depth = 0.54f;
		d.neck_length = 0.42f;
		d.head_scale = 0.52f;
		d.limb_length = 0.82f;
		d.coat_density = 0.85f;
		d.arch.avian = (creature_avian_genes_t){
			.breast_depth = 0.54f, .beak_length = 0.52f, .wingspan = 0.82f,
			.crest_size = 0.68f, .tail_fan = 0.78f, .plumage_density = 0.85f,
		};
		d.palette[0] = 0xD8EEFAFFu;
		d.palette[1] = 0x4E96D8FFu;
		d.palette[2] = 0x2A4868FFu;
		d.palette[3] = 0xA8D4F0FFu;
		return d;
	case CREATURE_SPECIES_PARROT:
		d.archetype = CREATURE_ARCH_AVIAN;
		d.pattern_type = CREATURE_PATTERN_PATCHED;
		d.base_scale = 0.36f;
		d.torso_length = 0.48f;
		d.chest_depth = 0.62f;
		d.neck_length = 0.28f;
		d.head_scale = 0.64f;
		d.limb_length = 0.68f;
		d.coat_density = 0.80f;
		d.arch.avian = (creature_avian_genes_t){
			.breast_depth = 0.62f, .beak_length = 0.44f, .wingspan = 0.68f,
			.crest_size = 0.42f, .tail_fan = 0.92f, .plumage_density = 0.80f,
		};
		d.palette[0] = 0x2CA84EFFu;
		d.palette[1] = 0xE2342CFFu;
		d.palette[2] = 0xF2BE2CFFu;
		d.palette[3] = 0x2674C8FFu;
		return d;
	case CREATURE_SPECIES_SWALLOW:
		d.archetype = CREATURE_ARCH_AVIAN;
		d.pattern_type = CREATURE_PATTERN_BLAZE_SOCKS;
		d.base_scale = 0.17f;
		d.torso_length = 0.58f;
		d.chest_depth = 0.42f;
		d.neck_length = 0.24f;
		d.head_scale = 0.50f;
		d.limb_length = 0.88f;
		d.coat_density = 0.72f;
		d.arch.avian = (creature_avian_genes_t){
			.breast_depth = 0.42f, .beak_length = 0.34f, .wingspan = 0.88f,
			.crest_size = 0.0f, .tail_fan = 0.88f, .plumage_density = 0.72f,
		};
		d.palette[0] = 0x243B64FFu;
		d.palette[1] = 0xC65432FFu;
		d.palette[2] = 0xEAE4D8FFu;
		d.palette[3] = 0x3A5480FFu;
		return d;
	case CREATURE_SPECIES_WOODPECKER:
		d.archetype = CREATURE_ARCH_AVIAN;
		d.pattern_type = CREATURE_PATTERN_PATCHED;
		d.base_scale = 0.23f;
		d.torso_length = 0.54f;
		d.chest_depth = 0.50f;
		d.neck_length = 0.36f;
		d.head_scale = 0.56f;
		d.limb_length = 0.62f;
		d.coat_density = 0.76f;
		d.arch.avian = (creature_avian_genes_t){
			.breast_depth = 0.50f, .beak_length = 0.86f, .wingspan = 0.62f,
			.crest_size = 0.76f, .tail_fan = 0.62f, .plumage_density = 0.76f,
		};
		d.palette[0] = 0x26282CFFu;
		d.palette[1] = 0xD82828FFu;
		d.palette[2] = 0xEFECE6FFu;
		d.palette[3] = 0x484A50FFu;
		return d;
	case CREATURE_SPECIES_SPARROW:
		d.archetype = CREATURE_ARCH_AVIAN;
		d.pattern_type = CREATURE_PATTERN_SPECKLED;
		d.base_scale = 0.14f;
		d.torso_length = 0.42f;
		d.chest_depth = 0.68f;
		d.neck_length = 0.22f;
		d.head_scale = 0.62f;
		d.limb_length = 0.54f;
		d.coat_density = 0.82f;
		d.arch.avian = (creature_avian_genes_t){
			.breast_depth = 0.68f, .beak_length = 0.30f, .wingspan = 0.54f,
			.crest_size = 0.0f, .tail_fan = 0.54f, .plumage_density = 0.82f,
		};
		d.palette[0] = 0x8A6448FFu;
		d.palette[1] = 0x563D2CFFu;
		d.palette[2] = 0xD8C6AEFFu;
		d.palette[3] = 0xA48264FFu;
		return d;
	case CREATURE_SPECIES_OWL:
		d.archetype = CREATURE_ARCH_AVIAN;
		d.pattern_type = CREATURE_PATTERN_SPECKLED;
		d.base_scale = 0.62f;
		d.torso_length = 0.50f;
		d.chest_depth = 0.78f;
		d.neck_length = 0.20f;
		d.head_scale = 0.78f;
		d.limb_length = 0.86f;
		d.coat_density = 0.94f;
		d.arch.avian = (creature_avian_genes_t){
			.breast_depth = 0.78f, .beak_length = 0.32f, .wingspan = 0.86f,
			.crest_size = 0.60f, .tail_fan = 0.50f, .plumage_density = 0.94f,
		};
		d.palette[0] = 0x7A624AFFu;
		d.palette[1] = 0x463628FFu;
		d.palette[2] = 0xE6DAC4FFu;
		d.palette[3] = 0x9C8468FFu;
		return d;

	/* ---- Biped / humanoid species ---- */
	case CREATURE_SPECIES_HUMAN:
		return creature_dna_human_default(seed);

	/* ---- Quadruped carnivore species ---- */
	case CREATURE_SPECIES_WOLF:
		d.archetype = CREATURE_ARCH_QUAD_CARNIVORE;
		d.pattern_type = CREATURE_PATTERN_BLAZE_SOCKS;
		d.base_scale = 0.72f;
		d.torso_length = 0.62f;
		d.chest_depth = 0.64f;
		d.shoulder_width = 0.56f;
		d.hip_width = 0.44f;
		d.neck_length = 0.42f;
		d.head_scale = 0.54f;
		d.limb_length = 0.64f;
		d.joint_thickness = 0.42f;
		d.coat_density = 0.78f;
		d.arch.quad = (creature_quad_genes_t){
			.belly_roundness = 0.34f, .neck_arch = 0.40f, .snout_length = 0.72f,
			.horn_size = 0.0f, .horn_curl = 0.0f,
			.ear_size = 0.62f, .ear_droop = 0.05f, .tail_length = 0.72f,
		};
		d.palette[0] = 0x62666BFFu; /* timber wolf slate-ash */
		d.palette[1] = 0x3A3D42FFu; /* dark dorsal saddle & ear tips */
		d.palette[2] = 0xCFC9BEFFu; /* pale chest ruff & muzzle undercoat */
		d.palette[3] = 0x262422FFu; /* dark claws & nose */
		return d;
	case CREATURE_SPECIES_FOX:
		d.archetype = CREATURE_ARCH_QUAD_CARNIVORE;
		d.pattern_type = CREATURE_PATTERN_BLAZE_SOCKS;
		d.base_scale = 0.37f;
		d.torso_length = 0.58f;
		d.chest_depth = 0.46f;
		d.shoulder_width = 0.42f;
		d.hip_width = 0.38f;
		d.neck_length = 0.38f;
		d.head_scale = 0.52f;
		d.limb_length = 0.52f;
		d.joint_thickness = 0.32f;
		d.coat_density = 0.82f;
		d.arch.quad = (creature_quad_genes_t){
			.belly_roundness = 0.30f, .neck_arch = 0.35f, .snout_length = 0.78f,
			.horn_size = 0.0f, .horn_curl = 0.0f,
			.ear_size = 0.78f, .ear_droop = 0.02f, .tail_length = 0.92f,
		};
		d.palette[0] = 0xBA4E22FFu; /* russet fox red */
		d.palette[1] = 0x2A231EFFu; /* black socks & ear backs */
		d.palette[2] = 0xEFE8DCFFu; /* white throat ruff & tail tip */
		d.palette[3] = 0x1E1A18FFu;
		return d;
	case CREATURE_SPECIES_BEAR:
		d.archetype = CREATURE_ARCH_QUAD_CARNIVORE;
		d.pattern_type = CREATURE_PATTERN_SOLID;
		d.base_scale = 1.08f;
		d.torso_length = 0.68f;
		d.chest_depth = 0.88f;
		d.shoulder_width = 0.84f;
		d.hip_width = 0.72f;
		d.neck_length = 0.28f;
		d.head_scale = 0.68f;
		d.limb_length = 0.54f;
		d.joint_thickness = 0.76f;
		d.coat_density = 0.86f;
		d.arch.quad = (creature_quad_genes_t){
			.belly_roundness = 0.76f, .neck_arch = 0.55f, .snout_length = 0.56f,
			.horn_size = 0.0f, .horn_curl = 0.0f,
			.ear_size = 0.36f, .ear_droop = 0.05f, .tail_length = 0.14f,
		};
		d.palette[0] = 0x4E3728FFu; /* dark Nordic brown bear */
		d.palette[1] = 0x35241AFFu; /* deep umber limbs */
		d.palette[2] = 0x7A5C46FFu; /* lighter muzzle & chest */
		d.palette[3] = 0x1E1916FFu;
		return d;
	case CREATURE_SPECIES_CAT:
		d.archetype = CREATURE_ARCH_QUAD_CARNIVORE;
		d.pattern_type = CREATURE_PATTERN_STRIPED;
		d.base_scale = 0.27f;
		d.torso_length = 0.62f;
		d.chest_depth = 0.44f;
		d.shoulder_width = 0.40f;
		d.hip_width = 0.38f;
		d.neck_length = 0.34f;
		d.head_scale = 0.56f;
		d.limb_length = 0.50f;
		d.joint_thickness = 0.30f;
		d.coat_density = 0.55f;
		d.arch.quad = (creature_quad_genes_t){
			.belly_roundness = 0.32f, .neck_arch = 0.32f, .snout_length = 0.32f,
			.horn_size = 0.0f, .horn_curl = 0.0f,
			.ear_size = 0.64f, .ear_droop = 0.02f, .tail_length = 0.88f,
		};
		d.palette[0] = 0x9A8468FFu; /* tawny sabre/tabby coat */
		d.palette[1] = 0x423528FFu; /* dark dorsal stripes */
		d.palette[2] = 0xDED4C2FFu; /* cream chest & paws */
		d.palette[3] = 0x2A2420FFu;
		return d;

	default:
		return d;
	}
}

static inline int
creature_ascii_ci_contains(const char *haystack, const char *needle)
{
	if (!haystack || !needle || !needle[0]) return 0;
	for (const char *h = haystack; *h; h++) {
		const char *a = h;
		const char *b = needle;
		while (*a && *b) {
			char ca = (*a >= 'A' && *a <= 'Z') ? (char)(*a + ('a' - 'A')) : *a;
			char cb = (*b >= 'A' && *b <= 'Z') ? (char)(*b + ('a' - 'A')) : *b;
			if (ca != cb) break;
			a++;
			b++;
		}
		if (!*b) return 1;
	}
	return 0;
}

/* Resolve an entity name or art token into procedural DNA.
 * Returns 1 if matched a known species, 0 if fell back to lamb/default. */
static inline int
creature_dna_from_name(const char *name, uint32_t seed,
                       creature_dna_t *dna_out, creature_state_t *st_out)
{
	static const struct { const char *key; uint8_t species; float age; } lut[] = {
		{ "rainbowfish", CREATURE_SPECIES_RAINBOWFISH, 0.55f },
		{ "goldfish",    CREATURE_SPECIES_GOLDFISH,    0.55f },
		{ "moonfish",    CREATURE_SPECIES_MOONFISH,    0.60f },
		{ "koifish",     CREATURE_SPECIES_KOIFISH,     0.60f },
		{ "koi",         CREATURE_SPECIES_KOIFISH,     0.60f },
		{ "salmon",      CREATURE_SPECIES_SALMON,      0.60f },
		{ "tuna",        CREATURE_SPECIES_TUNA,        0.65f },
		{ "dolphin",     CREATURE_SPECIES_DOLPHIN,     0.65f },
		{ "shark",       CREATURE_SPECIES_SHARK,       0.70f },
		{ "fish",        CREATURE_SPECIES_SALMON,      0.55f },
		{ "woodpecker",  CREATURE_SPECIES_WOODPECKER,  0.55f },
		{ "icebird",     CREATURE_SPECIES_ICEBIRD,     0.60f },
		{ "parrot",      CREATURE_SPECIES_PARROT,      0.55f },
		{ "swallow",     CREATURE_SPECIES_SWALLOW,     0.55f },
		{ "sparrow",     CREATURE_SPECIES_SPARROW,     0.50f },
		{ "owl",         CREATURE_SPECIES_OWL,         0.65f },
		{ "bird",        CREATURE_SPECIES_SPARROW,     0.55f },
		{ "human",       CREATURE_SPECIES_HUMAN,       0.55f },
		{ "villager",    CREATURE_SPECIES_HUMAN,       0.55f },
		{ "person",      CREATURE_SPECIES_HUMAN,       0.55f },
		{ "sheep",       CREATURE_SPECIES_SHEEP,       0.65f },
		{ "lamb",        CREATURE_SPECIES_LAMB,        0.15f },
		{ "cow",         CREATURE_SPECIES_COW,         0.65f },
		{ "horse",       CREATURE_SPECIES_HORSE,       0.65f },
		{ "pig",         CREATURE_SPECIES_PIG,         0.55f },
		{ "wolf",        CREATURE_SPECIES_WOLF,        0.60f },
		{ "hound",       CREATURE_SPECIES_WOLF,        0.60f },
		{ "fox",         CREATURE_SPECIES_FOX,         0.55f },
		{ "bear",        CREATURE_SPECIES_BEAR,        0.65f },
		{ "cat",         CREATURE_SPECIES_CAT,         0.55f },
		{ "panther",     CREATURE_SPECIES_CAT,         0.65f },
	};

	uint8_t sp = CREATURE_SPECIES_LAMB;
	float age = 0.15f;
	int matched = 0;
	if (name && name[0]) {
		for (uint32_t i = 0; i < (uint32_t)(sizeof(lut) / sizeof(lut[0])); i++) {
			if (creature_ascii_ci_contains(name, lut[i].key)) {
				sp = lut[i].species;
				age = lut[i].age;
				matched = 1;
				break;
			}
		}
	}
	if (dna_out) {
		*dna_out = creature_dna_for_species(sp, seed);
		if (sp == CREATURE_SPECIES_CAT && name && creature_ascii_ci_contains(name, "panther")) {
			dna_out->base_scale = 0.66f;
			dna_out->pattern_type = CREATURE_PATTERN_SOLID;
			dna_out->palette[0] = 0x262428FFu;
			dna_out->palette[1] = 0x161418FFu;
			dna_out->palette[2] = 0x3E3B42FFu;
			dna_out->palette[3] = 0x141214FFu;
		}
	}
	if (st_out) {
		st_out->age = age;
		st_out->weight = 0.60f;
		st_out->coat_state = 0;
		st_out->_pad[0] = st_out->_pad[1] = st_out->_pad[2] = 0;
		st_out->seed = seed;
	}
	return matched;
}

/* Non-fragile entity resolution:
 *   1. Inspect explicit `art` asset path first (e.g. "entity/owl/1.jpeg", "entity/human/1.jpeg").
 *   2. Only fall back to `name` substring matching for non-player creatures (`!is_player`),
 *      so a player named "Sparrow" or "Shark" never accidentally renders as an animal.
 * Returns 1 if explicitly matched, 0 if fell back to default lamb DNA. */
static inline int
creature_dna_resolve_entity(const char *art, const char *name, int is_player,
                            uint32_t seed, creature_dna_t *dna_out,
                            creature_state_t *st_out)
{
	if (art && art[0]) {
		if (creature_dna_from_name(art, seed, dna_out, st_out))
			return 1;
	}
	if (!is_player && name && name[0]) {
		if (creature_dna_from_name(name, seed, dna_out, st_out))
			return 1;
	}
	if (dna_out) *dna_out = creature_dna_lamb_default(seed);
	if (st_out) {
		st_out->age = is_player ? 0.15f : 0.60f;
		st_out->weight = 0.65f;
		st_out->coat_state = 0;
		st_out->_pad[0] = st_out->_pad[1] = st_out->_pad[2] = 0;
		st_out->seed = seed;
	}
	return 0;
}

#endif /* !ND_MOB_DNA_H */
