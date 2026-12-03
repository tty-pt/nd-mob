/* mob_atlas.h — Pure-C deterministic procedural PBR texture atlas generator.
 *
 * Generates two 1024x1024 RGBA8 atlases (4x4 grid of 256x256 tiles with 4px
 * edge-replicated mip gutters) in pure C with zero external assets:
 *   1. Albedo + Alpha atlas:
 *      - RGB: sRGB detail modulation / neutral-mean albedo (multiplied by vertex
 *             color * runtime palette[0..3] in the fragment shader)
 *      - A:   opacity / alpha-cutout mask (255 = solid, 0 = transparent cutout)
 *   2. Normal + Roughness + Cavity atlas:
 *      - RG:  tangent-space normal XY encoded as [0..255] (128 = 0.0)
 *      - B:   roughness delta centered at 128 (<128 smoother, >128 rougher)
 *      - A:   micro-cavity AO / wear highlight (255 = unoccluded, 0 = deep crease)
 *
 * Zero external dependencies beyond <math.h>, <stdint.h>, <string.h>.
 */

#ifndef ND_MOB_ATLAS_H
#define ND_MOB_ATLAS_H

#include <math.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#define MOB_ATLAS_SIZE      2048u
#define MOB_ATLAS_GRID      4u
#define MOB_ATLAS_TILE_PX   512u
#define MOB_ATLAS_PAD_PX    8u
#define MOB_ATLAS_INNER_PX  (MOB_ATLAS_TILE_PX - 2u * MOB_ATLAS_PAD_PX) /* 496 */

/* Vertex surface flags packed into mob_vtx3d_t.surf_flags / nd_mob_gl_vert_t */
#define MOB_SURF_CUTOUT     (1u << 0) /* alpha-cutout card (hair/feather/wool tuft) */
#define MOB_SURF_ANISO_V    (1u << 1) /* Kajiya-Kay anisotropic tangent along UV +V */
#define MOB_SURF_BLINK      (1u << 2) /* orbital eyelid blink zone */
#define MOB_SURF_FUR_SHELL  (1u << 3) /* volumetric extruded fur/wool/plumage shell */
#define MOB_SURF_FUR_COMBED (1u << 4) /* combed directional pelt flow vs curly fleece */
#define MOB_SURF_SPOTTED    (1u << 5) /* per-pixel organic coat spots (pal0 <-> pal1) */

typedef enum {
	MOB_TILE_NONE      = 0,  /* Solid white + flat normal (untextured legacy) */
	MOB_TILE_FACE      = 1,  /* Human face (lashes, lips, blush, nostril AO, wrinkles) */
	MOB_TILE_EYE       = 2,  /* Polar eyeball (pupil, radial iris fibers, limbal ring, sclera) */
	MOB_TILE_HAIR_CARD = 3,  /* Alpha-cutout tapered hair/beard/mane lock card */
	MOB_TILE_FEATHER   = 4,  /* Alpha-cutout bird flight pinion / tail feather card */
	MOB_TILE_CLOTH     = 5,  /* Woven linen + embroidered hem trim */
	MOB_TILE_LEATHER   = 6,  /* Pebbled leather grain + stitched seam & brass rivets */
	MOB_TILE_METAL     = 7,  /* Hammered brushed steel + edge bevel & rivets */
	MOB_TILE_WOOL      = 8,  /* Opaque dense curled fleece surface */
	MOB_TILE_COAT      = 9,  /* Directional quadruped hair coat + subtle dapple */
	MOB_TILE_SCALES    = 10, /* Overlapping iridescent fish scales */
	MOB_TILE_WOOL_CARD  = 11, /* Alpha-cutout fluffy fleece/fur tuft card */
	MOB_TILE_SKIN       = 12, /* Seamless body skin pores & subtle mottling (neck, arms, hands) */
	MOB_TILE_TRIM_CLOTH = 13, /* Nordic woven linen + geometric embroidered border & hem stitching */
	MOB_TILE_TRIM_ARMOR = 14, /* Forged Nordic steel/iron fluted bevel + rivets + worn bright edges */
	MOB_TILE_HAIR_LOCK  = 15, /* Sculpted 3D opaque grooved hair/beard lock strands (root AO -> tip sheen) */
	MOB_TILE_COUNT      = 16
} mob_atlas_tile_t;

static inline float
mob_at_clamp(float x, float lo, float hi)
{
	return x < lo ? lo : (x > hi ? hi : x);
}

static inline float
mob_at_lerp(float a, float b, float t)
{
	return a + (b - a) * t;
}

static inline float
mob_at_smooth(float e0, float e1, float x)
{
	float t = mob_at_clamp((x - e0) / (e1 - e0), 0.0f, 1.0f);
	return t * t * (3.0f - 2.0f * t);
}

static inline float
mob_at_gauss2(float dx, float dy, float sx, float sy)
{
	float ux = dx / sx;
	float uy = dy / sy;
	return expf(-0.5f * (ux * ux + uy * uy));
}

static inline uint8_t
mob_at_u8(float x)
{
	if (x <= 0.0f) return 0u;
	if (x >= 1.0f) return 255u;
	return (uint8_t)(x * 255.0f + 0.5f);
}

static inline float
mob_at_hash2(int x, int y, uint32_t seed)
{
	uint32_t h = (uint32_t)x * 374761393u + (uint32_t)y * 668265263u + seed * 1442695041u;
	h = (h ^ (h >> 13)) * 1274126177u;
	h ^= (h >> 16);
	return (float)(h & 0x00FFFFFFu) * (1.0f / 16777216.0f);
}

/* Tileable value noise on period (px, py) */
static inline float
mob_at_noise_tile(float x, float y, int px, int py, uint32_t seed)
{
	int ix = (int)floorf(x);
	int iy = (int)floorf(y);
	float fx = x - (float)ix;
	float fy = y - (float)iy;
	fx = fx * fx * (3.0f - 2.0f * fx);
	fy = fy * fy * (3.0f - 2.0f * fy);

	int x0 = ((ix % px) + px) % px;
	int y0 = ((iy % py) + py) % py;
	int x1 = (x0 + 1) % px;
	int y1 = (y0 + 1) % py;

	float n00 = mob_at_hash2(x0, y0, seed);
	float n10 = mob_at_hash2(x1, y0, seed);
	float n01 = mob_at_hash2(x0, y1, seed);
	float n11 = mob_at_hash2(x1, y1, seed);
	return mob_at_lerp(mob_at_lerp(n00, n10, fx), mob_at_lerp(n01, n11, fx), fy);
}

static inline float
mob_at_fbm_tile(float u, float v, int freq, uint32_t seed)
{
	float sum = 0.0f;
	float amp = 0.55f;
	float norm = 0.0f;
	int f = freq;
	for (int o = 0; o < 3; o++) {
		sum += amp * mob_at_noise_tile(u * (float)f, v * (float)f, f, f, seed + (uint32_t)o * 31u);
		norm += amp;
		amp *= 0.5f;
		f *= 2;
	}
	return sum / norm;
}

/* Shared front-biased azimuthal head projection (used identically by mob_head3d.h
 * and MOB_TILE_FACE so anatomical landmarks align pixel-for-pixel).
 * Input: unit-sphere direction (sx, sy, sz) with +Y forward (face), +X right, +Z up. */
static inline void
mob_head_dir_to_uv(float sx, float sy, float sz, float *out_u, float *out_v)
{
	float t = sqrtf(mob_at_clamp((1.0f - sy) * 0.5f, 0.0f, 1.0f));
	float r = 0.46f * (1.35f * t - 0.35f * t * t);
	float q = sqrtf(sx * sx + sz * sz);
	if (q > 1e-5f) {
		*out_u = 0.5f + (sx / q) * r;
		*out_v = 0.5f - (sz / q) * r;
	} else {
		*out_u = 0.5f;
		*out_v = 0.5f;
	}
}

/* Evaluate one pixel (u, v in [0..1]) for a given tile into:
 *   albedo[4] (r, g, b, alpha in [0..1])
 *   height    (scalar micro-height for Sobel tangent-space normal derivation)
 *   rough_d   (roughness delta in [-0.5..+0.5], 0 = neutral)
 *   cavity    (micro-AO in [0..1], 1 = unoccluded) */
static inline void
mob_atlas_eval_tile(uint32_t tile, float u, float v,
                    float albedo[4], float *height, float *rough_d, float *cavity)
{
	albedo[0] = 1.0f; albedo[1] = 1.0f; albedo[2] = 1.0f; albedo[3] = 1.0f;
	*height  = 0.5f;
	*rough_d = 0.0f;
	*cavity  = 1.0f;

	switch (tile) {
	case MOB_TILE_NONE:
		return;

	case MOB_TILE_FACE: {
		/* Inverse-projected facial coordinates centered at nose (0.5, 0.5).
		 * Match mob_head_dir_to_uv landmarks:
		 *   Eyes:    sx=+-0.34, sz=+0.06 -> (u=0.5+-0.104, v=0.482)
		 *   Brows:   sx=+-0.30, sz=+0.23 -> (u=0.5+-0.095, v=0.425)
		 *   NoseTip: sx=0.00,   sz=-0.19 -> (u=0.500,      v=0.558)
		 *   Mouth:   sx=0.00,   sz=-0.37 -> (u=0.500,      v=0.616)
		 *   Cheeks:  sx=+-0.46, sz=-0.12 -> (u=0.5+-0.145, v=0.538) */
		float dx = u - 0.5f;
		float dy = v - 0.5f; /* +dy is downward (-Z) */
		float ax = fabsf(dx);
		float r  = sqrtf(dx * dx + dy * dy);
		float face_fade = 1.0f - mob_at_smooth(0.28f, 0.37f, r);

		float pore  = mob_at_fbm_tile(u, v, 32, 101u);
		float mvar  = mob_at_fbm_tile(u, v, 8,  107u);

		/* Three-zone Nordic facial color temperature (subtle, natural, zero eye-corner bleed):
		 *   Upper forehead: warm golden-ochre
		 *   Mid-face (lower cheeks, nose tip): gentle vascular warmth
		 *   Lower jaw / chin: subtly cooler olive-slate */
		float cheek_blush = mob_at_gauss2(ax - 0.136f, dy - 0.062f, 0.044f, 0.032f) * face_fade;
		float nose_warm   = mob_at_gauss2(ax, dy - 0.056f, 0.024f, 0.036f) * face_fade;
		float forehead_w  = mob_at_gauss2(ax, dy + 0.148f, 0.115f, 0.056f) * face_fade;
		float jaw_cool    = mob_at_gauss2(ax, dy - 0.152f, 0.108f, 0.052f) * face_fade;
		float tzone_oil   = mob_at_clamp(mob_at_gauss2(ax, dy - 0.022f, 0.028f, 0.082f)
		                                 + forehead_w * 0.60f, 0.0f, 1.0f) * face_fade;

		/* Crisp upper & lower eyelash / lid crease lines + soft orbital socket shade */
		float ex = ax - 0.104f;
		float ey = dy + 0.018f; /* eye center at v = 0.482 -> dy = -0.018 */
		float arch_u = -0.014f + 0.009f * mob_at_clamp((ex * ex) / (0.040f * 0.040f), 0.0f, 1.5f);
		float lash_up = expf(-0.5f * ((ey - arch_u) * (ey - arch_u)) / (0.0036f * 0.0036f))
		              * expf(-0.5f * (ex * ex) / (0.031f * 0.031f)) * face_fade;
		float lash_lo = expf(-0.5f * ((ey - 0.015f) * (ey - 0.015f)) / (0.0032f * 0.0032f))
		              * expf(-0.5f * (ex * ex) / (0.026f * 0.026f)) * face_fade;
		float lid_fold = expf(-0.5f * ((ey + 0.024f) * (ey + 0.024f)) / (0.0044f * 0.0044f))
		               * expf(-0.5f * (ex * ex) / (0.034f * 0.034f)) * face_fade;
		float orb_sh   = mob_at_gauss2(ex + 0.010f, ey - 0.002f, 0.038f, 0.026f) * face_fade;

		/* Nostril recesses under nose tip */
		float nostril = mob_at_gauss2(ax - 0.018f, dy - 0.068f, 0.0082f, 0.0056f) * face_fade;

		/* Natural vermilion lips (clean Cupid's bow, soft parting line — no dark bar smear) */
		float cupid = 1.0f - 0.30f * expf(-0.5f * (ax * ax) / (0.011f * 0.011f));
		float ulip = mob_at_gauss2(ax, dy - 0.108f, 0.042f, 0.0076f) * cupid * face_fade;
		float llip = mob_at_gauss2(ax, dy - 0.122f, 0.040f, 0.0098f) * face_fade;
		float mouth_line = mob_at_gauss2(ax, dy - 0.115f, 0.042f, 0.0026f) * face_fade;
		float commissure = mob_at_gauss2(ax - 0.041f, dy - 0.115f, 0.0065f, 0.0052f) * face_fade;
		float mento_sh   = mob_at_gauss2(ax, dy - 0.138f, 0.030f, 0.0065f) * face_fade;

		/* Subtle brow shadow hairs & philtrum */
		float brow_sh = mob_at_gauss2(ax - 0.095f, dy + 0.068f, 0.044f, 0.011f) * face_fade;
		float philtrum = mob_at_gauss2(ax, dy - 0.088f, 0.009f, 0.014f) * face_fade;

		/* Forehead lines, crow's feet & nasolabial crease height (amplified for elders in FS) */
		float fh_wrink = sinf((dy + 0.14f) * 195.0f + (mvar - 0.5f) * 2.2f) * 0.5f + 0.5f;
		float fh_mask  = mob_at_gauss2(ax, dy + 0.140f, 0.095f, 0.042f) * face_fade;
		float crow_ang = atan2f(ey, ax - 0.135f);
		float crow_rad = sinf(crow_ang * 14.0f) * 0.5f + 0.5f;
		float crow_mask = mob_at_gauss2(ax - 0.148f, ey, 0.024f, 0.022f) * face_fade;
		float nl_d = ax - (0.040f + 0.045f * mob_at_clamp((dy - 0.06f) / 0.09f, 0.0f, 1.0f));
		float nl_mask = expf(-0.5f * (nl_d * nl_d) / (0.0085f * 0.0085f))
		              * mob_at_smooth(0.052f, 0.078f, dy) * (1.0f - mob_at_smooth(0.128f, 0.156f, dy)) * face_fade;

		/* Three-zone skin modulation (~1.0 away from facial features) */
		float cr = 1.00f + 0.036f * cheek_blush + 0.026f * nose_warm + 0.018f * forehead_w
		         - 0.016f * jaw_cool - 0.062f * orb_sh
		         - 0.02f * ulip + 0.02f * llip + (mvar - 0.5f) * 0.042f * face_fade;
		float cg = 1.00f - 0.052f * cheek_blush - 0.040f * nose_warm + 0.005f * forehead_w
		         - 0.012f * jaw_cool - 0.068f * orb_sh
		         - 0.16f * ulip - 0.13f * llip + (mvar - 0.5f) * 0.034f * face_fade;
		float cb = 1.00f - 0.062f * cheek_blush - 0.050f * nose_warm - 0.028f * forehead_w
		         + 0.005f * jaw_cool - 0.048f * orb_sh
		         - 0.17f * ulip - 0.14f * llip + (mvar - 0.5f) * 0.032f * face_fade;

		/* Clean lash line, nostrils, crisp mouth parting crease & gentle shadows */
		float dark = mob_at_clamp(0.78f * lash_up + 0.34f * lash_lo + 0.62f * nostril
		                        + 0.22f * mouth_line + 0.09f * commissure + 0.19f * lid_fold
		                        + 0.07f * mento_sh + 0.06f * nl_mask + 0.08f * brow_sh,
		                          0.0f, 0.84f);
		cr *= (1.0f - dark);
		cg *= (1.0f - dark * 1.01f);
		cb *= (1.0f - dark * 1.02f);

		albedo[0] = mob_at_clamp(cr, 0.06f, 1.0f);
		albedo[1] = mob_at_clamp(cg, 0.05f, 1.0f);
		albedo[2] = mob_at_clamp(cb, 0.05f, 1.0f);
		albedo[3] = 1.0f;

		/* Height encodes pores + sculpted lip plumpness + creases/wrinkles */
		float h = 0.50f + (pore - 0.5f) * 0.11f * face_fade
		        + 0.16f * (ulip + llip) - 0.18f * mouth_line - 0.10f * commissure
		        - 0.18f * lid_fold - 0.15f * nostril - 0.07f * philtrum - 0.09f * mento_sh
		        - 0.11f * (1.0f - fh_wrink) * fh_mask
		        - 0.09f * (1.0f - crow_rad) * crow_mask
		        - 0.12f * nl_mask;
		*height  = mob_at_clamp(h, 0.0f, 1.0f);
		*rough_d = -0.18f * llip - 0.13f * ulip - 0.09f * tzone_oil
		         + 0.06f * (cheek_blush + jaw_cool) + 0.05f * (pore - 0.5f) * face_fade;
		*cavity  = mob_at_clamp(1.0f - 0.52f * lash_up - 0.28f * lid_fold - 0.16f * orb_sh
		                        - 0.54f * nostril - 0.34f * mouth_line - 0.16f * commissure
		                        - 0.14f * mento_sh - 0.14f * nl_mask,
		                        0.24f, 1.0f);
		return;
	}

	case MOB_TILE_EYE: {
		/* Polar iris texture centered at (0.5, 0.5):
		 *   r < 0.115:       jet-black pupil
		 *   0.115 .. 0.295:  deep natural radial iris fibers + collarette + strong dark limbal ring
		 *   r > 0.295:       warm off-white sclera with orbital depth shading */
		float dx = u - 0.5f;
		float dy = v - 0.5f;
		float r  = sqrtf(dx * dx + dy * dy);
		float ang = atan2f(dy, dx);

		/* Multi-frequency radial iris crypt fibers */
		float ang_n = (ang + 3.14159265f) * (1.0f / 6.28318530f);
		float f1 = mob_at_noise_tile(ang_n * 48.0f, r * 14.0f, 48, 16, 203u);
		float f2 = mob_at_noise_tile(ang_n * 96.0f, r * 24.0f, 96, 24, 211u);
		float fiber = 0.62f * f1 + 0.38f * f2;

		float pupil = 1.0f - mob_at_smooth(0.105f, 0.128f, r);
		float iris_outer = 1.0f - mob_at_smooth(0.272f, 0.300f, r);
		float iris_w = mob_at_clamp(iris_outer - pupil, 0.0f, 1.0f);
		float limbal = mob_at_smooth(0.228f, 0.280f, r) * iris_outer;
		float collarette = mob_at_gauss2(r - 0.158f, 0.0f, 0.022f, 1.0f) * iris_w;

		/* Deep, natural iris luminance (avoids glowing neon doll eyes) */
		float iris_lum = 0.42f + 0.42f * fiber + 0.18f * collarette - 0.44f * limbal;
		float ir_r = mob_at_clamp(iris_lum * (1.0f + 0.10f * collarette), 0.08f, 0.86f);
		float ir_g = mob_at_clamp(iris_lum * (1.0f + 0.05f * collarette), 0.08f, 0.86f);
		float ir_b = mob_at_clamp(iris_lum * (1.0f - 0.03f * collarette), 0.08f, 0.86f);

		/* Warm realistic off-white sclera (never stark chalk-white or red-smudged) */
		float sc_edge = mob_at_smooth(0.30f, 0.44f, r);
		float canthus_warm = mob_at_smooth(0.32f, 0.46f, fabsf(dx)) * (1.0f - mob_at_smooth(0.10f, 0.22f, fabsf(dy)));
		float vein = mob_at_fbm_tile(u, v, 16, 223u);
		float sc_r = 0.94f - 0.14f * sc_edge + 0.01f * canthus_warm;
		float sc_g = 0.92f - 0.16f * sc_edge - 0.025f * canthus_warm - 0.02f * sc_edge * vein;
		float sc_b = 0.89f - 0.18f * sc_edge - 0.030f * canthus_warm - 0.02f * sc_edge * vein;

		float cr = mob_at_lerp(sc_r, ir_r, iris_outer);
		float cg = mob_at_lerp(sc_g, ir_g, iris_outer);
		float cb = mob_at_lerp(sc_b, ir_b, iris_outer);
		cr = mob_at_lerp(cr, 0.020f, pupil);
		cg = mob_at_lerp(cg, 0.020f, pupil);
		cb = mob_at_lerp(cb, 0.024f, pupil);

		albedo[0] = mob_at_clamp(cr, 0.02f, 1.0f);
		albedo[1] = mob_at_clamp(cg, 0.02f, 1.0f);
		albedo[2] = mob_at_clamp(cb, 0.02f, 1.0f);
		albedo[3] = 1.0f;
		*height  = 0.50f + 0.08f * (fiber - 0.5f) * iris_w;
		*rough_d = -0.05f;
		*cavity  = mob_at_clamp(1.0f - 0.24f * sc_edge - 0.30f * limbal, 0.42f, 1.0f);
		return;
	}

	case MOB_TILE_HAIR_CARD: {
		/* Alpha-cutout tapered hair lock card:
		 *   u in [0..1] across lock width; v = 0 root -> v = 1 wispy split tips. */
		float wav = sinf(v * 9.5f + u * 4.0f) * 0.035f * v;
		float uw = mob_at_clamp(u + wav, 0.0f, 1.0f);
		float strand_hi = mob_at_noise_tile(uw * 44.0f, v * 3.0f, 44, 4, 307u);
		float strand_md = mob_at_noise_tile(uw * 18.0f, v * 2.0f, 18, 4, 313u);
		float clump = 0.5f + 0.5f * sinf(uw * 3.14159265f * 5.0f + strand_md * 2.4f);

		/* Tapered lock silhouette + ragged split tips */
		float edge_d = fabsf(u - 0.5f) * 2.0f; /* 0 center, 1 border */
		float width_env = 0.92f * (1.0f - 0.62f * v * v) + 0.12f * (strand_md - 0.5f);
		float tip_cut = 0.62f + 0.36f * (0.55f * strand_hi + 0.45f * clump) * (1.0f - 0.45f * edge_d);
		float a_side = 1.0f - mob_at_smooth(width_env - 0.12f, width_env + 0.04f, edge_d);
		float a_tip  = 1.0f - mob_at_smooth(tip_cut - 0.08f, tip_cut + 0.05f, v);
		/* Subtle interior wispy splits toward tip */
		float gap_mask = mob_at_smooth(0.16f + 0.34f * v, 0.30f + 0.42f * v,
		                               0.55f * strand_hi + 0.45f * clump);
		float alpha = a_side * a_tip * mob_at_lerp(1.0f, gap_mask, mob_at_smooth(0.32f, 0.85f, v));

		/* Root-to-tip shading + individual strand luminance variation */
		float root_ao = mob_at_lerp(0.68f, 1.06f, mob_at_smooth(0.0f, 0.35f, v));
		float lum = root_ao * (0.76f + 0.36f * strand_hi) * (0.88f + 0.18f * clump);

		albedo[0] = mob_at_clamp(lum, 0.25f, 1.0f);
		albedo[1] = mob_at_clamp(lum * 0.99f, 0.25f, 1.0f);
		albedo[2] = mob_at_clamp(lum * 0.97f, 0.25f, 1.0f);
		albedo[3] = mob_at_clamp(alpha, 0.0f, 1.0f);

		*height  = mob_at_clamp(0.30f + 0.50f * strand_hi + 0.20f * clump, 0.0f, 1.0f);
		*rough_d = (0.5f - strand_hi) * 0.16f;
		*cavity  = mob_at_clamp(root_ao * (0.65f + 0.35f * clump), 0.35f, 1.0f);
		return;
	}

	case MOB_TILE_FEATHER: {
		/* Alpha-cutout bird flight pinion / tail feather:
		 *   u = 0.5 central rachis shaft, v = 0 quill base -> 1 rounded tip. */
		float du = u - 0.5f;
		float au = fabsf(du);
		/* Asymmetric aerodynamic vane silhouette */
		float vane_w = 0.44f * sinf(powf(mob_at_clamp(v, 0.0f, 1.0f), 0.72f) * 3.14159265f);
		if (du > 0.0f) vane_w *= 0.86f; /* slightly narrower leading vane */

		/* Angled chevron barbules radiating from central rachis */
		float barb_coord = v * 58.0f - au * 46.0f;
		float barb_wave  = 0.5f + 0.5f * sinf(barb_coord * 6.2831853f);
		float barb_n     = mob_at_noise_tile(u * 24.0f, v * 48.0f, 24, 48, 401u);
		/* Occasional crisp notch split in outer vane */
		float notch = mob_at_gauss2(v - 0.52f, 0.0f, 0.018f, 1.0f) * mob_at_smooth(vane_w * 0.52f, vane_w, au)
		            + mob_at_gauss2(v - 0.74f, 0.0f, 0.016f, 1.0f) * mob_at_smooth(vane_w * 0.56f, vane_w, au);
		float alpha = (1.0f - mob_at_smooth(vane_w - 0.03f, vane_w + 0.02f, au))
		            * mob_at_smooth(0.03f, 0.10f, v)
		            * (1.0f - mob_at_clamp(notch * 1.4f, 0.0f, 1.0f));
		/* Central quill shaft */
		float shaft = 1.0f - mob_at_smooth(0.014f * (1.2f - 0.7f * v), 0.026f * (1.2f - 0.7f * v), au);
		float tip_band = mob_at_smooth(0.76f, 0.96f, v);

		float lum = (0.82f + 0.22f * barb_wave + 0.10f * (barb_n - 0.5f))
		          * (1.0f - 0.22f * tip_band) + 0.14f * shaft;
		albedo[0] = mob_at_clamp(lum, 0.25f, 1.0f);
		albedo[1] = mob_at_clamp(lum, 0.25f, 1.0f);
		albedo[2] = mob_at_clamp(lum, 0.25f, 1.0f);
		albedo[3] = mob_at_clamp(fmaxf(alpha, shaft * mob_at_smooth(0.01f, 0.06f, v) * (1.0f - mob_at_smooth(0.93f, 0.99f, v))), 0.0f, 1.0f);

		*height  = mob_at_clamp(0.42f + 0.26f * barb_wave + 0.30f * shaft, 0.0f, 1.0f);
		*rough_d = -0.10f * shaft + 0.06f * (0.5f - barb_wave);
		*cavity  = mob_at_clamp(0.74f + 0.26f * barb_wave, 0.45f, 1.0f);
		return;
	}

	case MOB_TILE_CLOTH: {
		/* Fine woven medieval wool/linen twill + subtle thread slub (no coarse waffle polka-dots) */
		float diag1 = 0.5f + 0.5f * sinf((u + v * 0.5f) * 6.2831853f * 96.0f);
		float diag2 = 0.5f + 0.5f * sinf((u - v * 0.5f) * 6.2831853f * 96.0f);
		float weave = 0.5f * (diag1 + diag2);
		float slub  = mob_at_fbm_tile(u, v, 14, 503u);
		float micro = mob_at_noise_tile(u * 64.0f, v * 64.0f, 64, 64, 521u);

		/* Subtle embroidered border near bottom hem (v > 0.87) */
		float hem_band = mob_at_smooth(0.86f, 0.885f, v) * (1.0f - mob_at_smooth(0.95f, 0.975f, v));
		float du_rep = fabsf(fmodf(u * 12.0f, 1.0f) - 0.5f);
		float dv_rep = fabsf((v - 0.915f) * 20.0f);
		float diamond = 1.0f - mob_at_smooth(0.28f, 0.36f, du_rep + dv_rep);
		float trim_line = mob_at_gauss2(v - 0.870f, 0.0f, 0.006f, 1.0f)
		                + mob_at_gauss2(v - 0.960f, 0.0f, 0.006f, 1.0f);
		float emb = mob_at_clamp(hem_band * diamond + trim_line * 0.80f, 0.0f, 1.0f);

		float base = 0.90f + 0.14f * (slub - 0.5f) + 0.05f * (micro - 0.5f) + 0.03f * (weave - 0.5f);
		albedo[0] = mob_at_clamp(mob_at_lerp(base, 0.98f, emb * 0.58f), 0.32f, 1.0f);
		albedo[1] = mob_at_clamp(mob_at_lerp(base, 0.92f, emb * 0.58f), 0.32f, 1.0f);
		albedo[2] = mob_at_clamp(mob_at_lerp(base, 0.76f, emb * 0.58f), 0.32f, 1.0f);
		albedo[3] = 1.0f;

		*height  = mob_at_clamp(0.48f + 0.08f * (weave - 0.5f) + 0.16f * (slub - 0.5f)
		                        + 0.08f * (micro - 0.5f) + 0.24f * emb, 0.0f, 1.0f);
		*rough_d = 0.05f - 0.12f * emb + 0.08f * (0.5f - slub);
		*cavity  = mob_at_clamp(0.86f + 0.14f * (slub - 0.5f) + 0.06f * (weave - 0.5f), 0.52f, 1.0f);
		return;
	}

	case MOB_TILE_LEATHER: {
		/* Pebbled organic leather grain + saddle-stitching seam + rubbed edge wear */
		float g1 = mob_at_fbm_tile(u, v, 24, 601u);
		float g2 = mob_at_fbm_tile(u, v, 8,  607u);
		float grain = 0.62f * g1 + 0.38f * g2;
		/* Leather crease/crack lines */
		float crease = 1.0f - fabsf(g2 * 2.0f - 1.0f);

		/* Stitched seam running along v = 0.10 and v = 0.90 + rubbed outer bevel */
		float seam_d = fminf(fabsf(v - 0.10f), fabsf(v - 0.90f));
		float dash = mob_at_smooth(0.32f, 0.50f, 0.5f + 0.5f * sinf(u * 6.2831853f * 28.0f));
		float stitch = (1.0f - mob_at_smooth(0.004f, 0.011f, seam_d)) * dash;
		float groove = 1.0f - mob_at_smooth(0.012f, 0.025f, seam_d);
		float edge_wear = mob_at_gauss2(0.0f, fminf(v, 1.0f - v) - 0.04f, 1.0f, 0.028f)
		                * (0.65f + 0.35f * g2);

		float base = 0.86f + 0.26f * (grain - 0.5f) - 0.18f * groove + 0.11f * edge_wear;
		albedo[0] = mob_at_clamp(mob_at_lerp(base + 0.03f * edge_wear, 1.00f, stitch * 0.76f), 0.22f, 1.0f);
		albedo[1] = mob_at_clamp(mob_at_lerp(base * 0.98f + 0.01f * edge_wear, 0.94f, stitch * 0.76f), 0.22f, 1.0f);
		albedo[2] = mob_at_clamp(mob_at_lerp(base * 0.94f, 0.80f, stitch * 0.76f), 0.22f, 1.0f);
		albedo[3] = 1.0f;

		*height  = mob_at_clamp(0.48f + 0.28f * (grain - 0.5f) + 0.10f * crease
		                        - 0.24f * groove + 0.36f * stitch, 0.0f, 1.0f);
		*rough_d = (0.5f - grain) * 0.24f - 0.12f * edge_wear + 0.14f * groove;
		*cavity  = mob_at_clamp(0.76f + 0.24f * grain - 0.32f * groove, 0.38f, 1.0f);
		return;
	}

	case MOB_TILE_METAL: {
		/* Seamless dark hand-forged Nordic iron: hammered forge-scale pits, fine directional brushing,
		 * subtle diagonal scratches (no border rivet bands that smear when tiled on limbs/weapons) */
		float hammer = mob_at_fbm_tile(u, v, 10, 701u);
		float fine_h = mob_at_fbm_tile(u, v, 24, 703u);
		float pit    = mob_at_smooth(0.28f, 0.62f, 0.65f * hammer + 0.35f * fine_h);
		float brush  = mob_at_noise_tile(u * 56.0f, v * 12.0f, 56, 12, 709u);
		float diag1  = mob_at_noise_tile((u + v) * 38.0f, (u - v) * 6.0f, 38, 6, 719u);
		float diag2  = mob_at_noise_tile((u - v) * 30.0f, (u + v) * 5.0f, 30, 5, 727u);
		float scratch = mob_at_smooth(0.84f, 0.95f, fmaxf(diag1, diag2));

		/* Grounded gunmetal iron midtone (0.48..0.72), never bright silver chrome */
		float lum = 0.48f + 0.22f * pit + 0.09f * (brush - 0.5f) + 0.18f * scratch;
		albedo[0] = mob_at_clamp(lum * 0.98f, 0.20f, 0.88f);
		albedo[1] = mob_at_clamp(lum * 0.99f, 0.20f, 0.88f);
		albedo[2] = mob_at_clamp(lum * 1.02f, 0.20f, 0.88f);
		albedo[3] = 1.0f;

		*height  = mob_at_clamp(0.44f + 0.24f * (hammer - 0.5f) + 0.10f * (fine_h - 0.5f)
		                        + 0.08f * (brush - 0.5f) - 0.18f * scratch, 0.0f, 1.0f);
		*rough_d = 0.08f + (1.0f - pit) * 0.22f - 0.22f * scratch + (0.5f - brush) * 0.12f;
		*cavity  = mob_at_clamp(0.66f + 0.28f * pit, 0.36f, 1.0f);
		return;
	}

	case MOB_TILE_WOOL: {
		/* Dense curled lambswool/sheep fleece locks (opaque surface) */
		float n1 = mob_at_fbm_tile(u, v, 10, 809u);
		float n2 = mob_at_fbm_tile(u + 0.12f * n1, v + 0.12f * n1, 20, 811u);
		float curl = 1.0f - fabsf(n2 * 2.0f - 1.0f);
		float tuft = 0.58f * curl + 0.42f * n1;

		float lum = 0.80f + 0.24f * tuft;
		albedo[0] = mob_at_clamp(lum, 0.45f, 1.0f);
		albedo[1] = mob_at_clamp(lum * 0.99f, 0.45f, 1.0f);
		albedo[2] = mob_at_clamp(lum * 0.96f, 0.45f, 1.0f);
		albedo[3] = 1.0f;

		*height  = mob_at_clamp(tuft, 0.0f, 1.0f);
		*rough_d = (0.5f - curl) * 0.12f;
		*cavity  = mob_at_clamp(0.62f + 0.40f * tuft, 0.40f, 1.0f);
		return;
	}

	case MOB_TILE_COAT: {
		/* Short sleek animal coat hair (horse/cow/ungulate): fine directional hair micro-streaks
		 * aligned along spine/limb flow (V) + subtle organic dapple mottling (ZERO wood-grain sine waves!) */
		float h_coarse = mob_at_noise_tile(u * 44.0f, v * 10.0f, 44, 10, 907u);
		float h_fine   = mob_at_noise_tile(u * 96.0f, v * 20.0f, 96, 20, 919u);
		float hair     = 0.55f * h_coarse + 0.45f * h_fine;
		float dapple   = mob_at_fbm_tile(u, v, 5, 911u);

		float lum = 0.88f + 0.12f * (hair - 0.5f) + 0.14f * (dapple - 0.5f);
		albedo[0] = mob_at_clamp(lum, 0.45f, 1.0f);
		albedo[1] = mob_at_clamp(lum, 0.45f, 1.0f);
		albedo[2] = mob_at_clamp(lum, 0.45f, 1.0f);
		albedo[3] = 1.0f;

		*height  = mob_at_clamp(0.48f + 0.22f * (hair - 0.5f) + 0.06f * (dapple - 0.5f), 0.0f, 1.0f);
		*rough_d = (0.5f - hair) * 0.16f + (0.5f - dapple) * 0.06f;
		*cavity  = mob_at_clamp(0.84f + 0.16f * hair, 0.58f, 1.0f);
		return;
	}

	case MOB_TILE_SCALES: {
		/* Overlapping staggered iridescent fish scales */
		const float cols = 14.0f;
		const float rows = 14.0f;
		float gy = v * rows;
		int row = (int)floorf(gy);
		float fy = gy - (float)row;
		float gx = u * cols + ((row & 1) ? 0.5f : 0.0f);
		float fx = gx - floorf(gx) - 0.5f;
		float d = sqrtf(fx * fx + (fy - 0.15f) * (fy - 0.15f));
		float rim = mob_at_smooth(0.36f, 0.52f, d);
		float dome = 1.0f - mob_at_clamp(d * 1.65f, 0.0f, 1.0f);
		float n = mob_at_noise_tile(u * 14.0f, v * 14.0f, 14, 14, 1009u);

		float lum = 0.82f + 0.24f * dome - 0.16f * rim + 0.08f * (n - 0.5f);
		albedo[0] = mob_at_clamp(lum * (1.0f + 0.04f * dome), 0.35f, 1.0f);
		albedo[1] = mob_at_clamp(lum * (1.0f + 0.02f * dome), 0.35f, 1.0f);
		albedo[2] = mob_at_clamp(lum * (1.0f + 0.05f * rim), 0.35f, 1.0f);
		albedo[3] = 1.0f;

		*height  = mob_at_clamp(0.25f + 0.65f * dome, 0.0f, 1.0f);
		*rough_d = -0.16f * dome + 0.12f * rim;
		*cavity  = mob_at_clamp(0.66f + 0.34f * dome, 0.42f, 1.0f);
		return;
	}

	case MOB_TILE_WOOL_CARD: {
		/* Alpha-cutout fluffy curly wool/fur tuft cluster for silhouette breakup */
		float dx = (u - 0.5f) * 2.0f;
		float dy = (v - 0.5f) * 2.0f;
		float r  = sqrtf(dx * dx + dy * dy);
		float ang = atan2f(dy, dx);
		float lobe = 0.16f * sinf(ang * 5.0f + 0.6f) + 0.09f * sinf(ang * 9.0f - 1.2f);
		float n1 = mob_at_fbm_tile(u, v, 10, 1103u);
		float curl = 1.0f - fabsf(n1 * 2.0f - 1.0f);
		float rad_lim = 0.72f + lobe + 0.14f * (n1 - 0.5f);
		float alpha = 1.0f - mob_at_smooth(rad_lim - 0.14f, rad_lim + 0.06f, r);

		float lum = 0.80f + 0.24f * curl * (1.0f - 0.30f * r);
		albedo[0] = mob_at_clamp(lum, 0.45f, 1.0f);
		albedo[1] = mob_at_clamp(lum * 0.99f, 0.45f, 1.0f);
		albedo[2] = mob_at_clamp(lum * 0.96f, 0.45f, 1.0f);
		albedo[3] = mob_at_clamp(alpha, 0.0f, 1.0f);

		*height  = mob_at_clamp(0.35f + 0.50f * curl * (1.0f - 0.35f * r), 0.0f, 1.0f);
		*rough_d = (0.5f - curl) * 0.14f;
		*cavity  = mob_at_clamp(0.68f + 0.32f * curl, 0.45f, 1.0f);
		return;
	}

	case MOB_TILE_SKIN: {
		/* Seamless body skin: Langer's-line directional dermal pores + warm capillary mottling */
		float pore = mob_at_fbm_tile(u, v, 36, 1201u);
		float langer = mob_at_noise_tile(u * 48.0f, v * 110.0f, 48, 110, 1217u);
		float fine = mob_at_noise_tile(u * 80.0f, v * 80.0f, 80, 80, 1223u);
		float mvar = mob_at_fbm_tile(u, v, 6, 1231u);
		float cr = 1.00f + (mvar - 0.5f) * 0.050f + (pore - 0.5f) * 0.025f;
		float cg = 0.992f + (mvar - 0.5f) * 0.036f + (pore - 0.5f) * 0.020f;
		float cb = 0.985f + (mvar - 0.5f) * 0.030f + (pore - 0.5f) * 0.018f;
		albedo[0] = mob_at_clamp(cr, 0.80f, 1.0f);
		albedo[1] = mob_at_clamp(cg, 0.80f, 1.0f);
		albedo[2] = mob_at_clamp(cb, 0.80f, 1.0f);
		albedo[3] = 1.0f;
		*height  = mob_at_clamp(0.50f + (pore - 0.5f) * 0.14f + (langer - 0.5f) * 0.09f + (fine - 0.5f) * 0.05f, 0.0f, 1.0f);
		*rough_d = (0.5f - pore) * 0.07f + (0.5f - langer) * 0.04f;
		*cavity  = mob_at_clamp(0.92f + (pore - 0.5f) * 0.10f, 0.78f, 1.0f);
		return;
	}

	case MOB_TILE_TRIM_CLOTH: {
		/* U-repeating, V-clamped Skyrim Nordic garment trim:
		 *   v in [0.00..0.14]: top collar seam / dark shadow fold
		 *   v in [0.14..0.76]: heavy slubbed wool/linen herringbone weave with subtle wear
		 *   v in [0.76..0.90]: geometric Nordic diamond embroidery band
		 *   v in [0.90..1.00]: double-stitched hem welt + subtle road grime at bottom */
		float warp = sinf(u * 6.2831853f * 42.0f) * 0.5f + 0.5f;
		float weft = sinf(v * 6.2831853f * 42.0f) * 0.5f + 0.5f;
		float diag = sinf((u * 32.0f + ((int)(u * 16.0f) & 1 ? -v : v) * 32.0f) * 6.2831853f) * 0.5f + 0.5f;
		float weave = 0.50f * (0.5f * warp + 0.5f * weft) + 0.50f * diag;
		float slub  = mob_at_fbm_tile(u, v, 10, 1301u);

		/* Nordic geometric diamond border band (v in 0.77..0.89) */
		float band = mob_at_smooth(0.75f, 0.775f, v) * (1.0f - mob_at_smooth(0.885f, 0.91f, v));
		float bu = fabsf(fmodf(u * 8.0f, 1.0f) - 0.5f) * 2.0f; /* 0..1 */
		float bv = fabsf((v - 0.83f) / 0.055f);
		float diamond = 1.0f - mob_at_smooth(0.45f, 0.62f, bu + bv);
		float border_line = (mob_at_gauss2(0.0f, v - 0.772f, 1.0f, 0.007f) +
		                     mob_at_gauss2(0.0f, v - 0.888f, 1.0f, 0.007f));
		float emb = mob_at_clamp(band * diamond * 0.88f + border_line * 0.74f, 0.0f, 1.0f);

		/* Hem welt + top collar crease + weathered bottom grime */
		float top_seam = mob_at_gauss2(0.0f, v - 0.06f, 1.0f, 0.022f);
		float hem_welt = mob_at_gauss2(0.0f, v - 0.935f, 1.0f, 0.018f);
		float grime = mob_at_smooth(0.82f, 1.0f, v) * (0.55f + 0.45f * slub);

		float lum = 0.86f + (weave - 0.5f) * 0.20f + (slub - 0.5f) * 0.14f
		          - 0.18f * top_seam - 0.22f * grime;
		float cr = lum + 0.20f * emb;
		float cg = lum + 0.15f * emb - 0.03f * grime;
		float cb = lum + 0.05f * emb - 0.06f * grime;

		albedo[0] = mob_at_clamp(cr, 0.30f, 1.0f);
		albedo[1] = mob_at_clamp(cg, 0.30f, 1.0f);
		albedo[2] = mob_at_clamp(cb, 0.30f, 1.0f);
		albedo[3] = 1.0f;

		*height  = mob_at_clamp(0.45f + (weave - 0.5f) * 0.26f + 0.28f * emb
		                        + 0.16f * hem_welt - 0.20f * top_seam, 0.0f, 1.0f);
		*rough_d = 0.09f - 0.15f * emb + 0.10f * grime;
		*cavity  = mob_at_clamp(0.82f + 0.12f * (weave - 0.5f) - 0.28f * top_seam - 0.20f * grime + 0.10f * emb, 0.40f, 1.0f);
		return;
	}

	case MOB_TILE_TRIM_ARMOR: {
		/* U-repeating, V-clamped weathered forged Nordic armor plate:
		 *   Fine hammered steel grain + subtle battle scratches + crisp rolled edge bevels & rivets */
		float hammer = mob_at_fbm_tile(u, v, 24, 1409u);
		float pit    = mob_at_smooth(0.28f, 0.62f, hammer);
		float brush  = mob_at_noise_tile(u * 64.0f, v * 20.0f, 64, 20, 1423u);
		float diag1  = mob_at_noise_tile((u + v) * 38.0f, (u - v) * 6.0f, 38, 6, 1439u);
		float diag2  = mob_at_noise_tile((u - v) * 30.0f, (u + v) * 7.0f, 30, 7, 1451u);
		float scratch = mob_at_smooth(0.84f, 0.95f, fmaxf(diag1, diag2));

		/* Top & bottom rolled armor edge bevels (bright worn steel edge + dark inner crease) */
		float top_rim  = mob_at_gauss2(0.0f, v - 0.050f, 1.0f, 0.022f);
		float bot_rim  = mob_at_gauss2(0.0f, v - 0.950f, 1.0f, 0.022f);
		float rim_glow = mob_at_clamp(top_rim + bot_rim, 0.0f, 1.0f);
		float groove   = mob_at_gauss2(0.0f, v - 0.125f, 1.0f, 0.012f)
		               + mob_at_gauss2(0.0f, v - 0.875f, 1.0f, 0.012f);

		/* Rivets arrayed along u every 1/8th near top & bottom borders */
		float ru = fmodf(u * 8.0f, 1.0f) - 0.5f;
		float rv_t = (v - 0.088f) * 8.0f;
		float rv_b = (v - 0.912f) * 8.0f;
		float rdt = sqrtf(ru * ru + rv_t * rv_t);
		float rdb = sqrtf(ru * ru + rv_b * rv_b);
		float rivet = mob_at_clamp((1.0f - mob_at_smooth(0.11f, 0.21f, rdt)) +
		                           (1.0f - mob_at_smooth(0.11f, 0.21f, rdb)), 0.0f, 1.0f);
		float rivet_ring = mob_at_gauss2(0.0f, rdt - 0.22f, 1.0f, 0.058f)
		                 + mob_at_gauss2(0.0f, rdb - 0.22f, 1.0f, 0.058f);

		/* Subtle forged steel tonal variation without plastic waviness */
		float lum = 0.56f + 0.14f * pit + (brush - 0.5f) * 0.05f
		          + 0.24f * rim_glow + 0.22f * rivet - 0.28f * groove - 0.22f * rivet_ring
		          + 0.16f * scratch;

		albedo[0] = mob_at_clamp(lum * 0.98f, 0.18f, 0.94f);
		albedo[1] = mob_at_clamp(lum * 0.99f, 0.18f, 0.94f);
		albedo[2] = mob_at_clamp(lum * 1.02f, 0.18f, 0.94f);
		albedo[3] = 1.0f;

		*height  = mob_at_clamp(0.48f + (hammer - 0.5f) * 0.032f + 0.20f * rim_glow
		                        + 0.26f * rivet - 0.22f * groove - 0.09f * scratch,
		                        0.0f, 1.0f);
		*rough_d = 0.04f + (1.0f - pit) * 0.14f - 0.24f * rim_glow - 0.20f * rivet - 0.20f * scratch
		         + 0.22f * groove + (0.5f - brush) * 0.08f;
		*cavity  = mob_at_clamp(0.76f + 0.16f * pit - 0.46f * groove - 0.34f * rivet_ring + 0.14f * rim_glow, 0.24f, 1.0f);
		return;
	}

	case MOB_TILE_HAIR_LOCK: {
		/* U-repeating, V-clamped sculpted 3D opaque hair/beard lock strands:
		 *   High-contrast parallel clumped hair fibers along V, darkened root AO (v=0),
		 *   bright mid-shaft specular groove ridges, subtle warm tip sheen (v=1). */
		float flow = (mob_at_noise_tile(u * 4.0f, v * 3.0f, 4, 3, 1511u) - 0.5f) * 0.045f;
		float uu = u + flow;
		float coarse = sinf(uu * 6.2831853f * 10.0f) * 0.5f + 0.5f;
		float med    = mob_at_noise_tile(uu * 36.0f, v * 4.0f, 36, 4, 1523u);
		float fine   = mob_at_noise_tile(uu * 96.0f, v * 6.0f, 96, 6, 1543u);
		float strand = 0.40f * coarse + 0.35f * med + 0.25f * fine;

		float root_ao = 0.58f + 0.42f * mob_at_smooth(0.0f, 0.26f, v);
		float tip_hi  = 1.0f + 0.08f * mob_at_smooth(0.65f, 1.0f, v);
		float lum = (0.74f + 0.34f * strand) * root_ao * tip_hi;

		albedo[0] = mob_at_clamp(lum, 0.32f, 1.0f);
		albedo[1] = mob_at_clamp(lum * 0.99f, 0.30f, 1.0f);
		albedo[2] = mob_at_clamp(lum * 0.97f, 0.28f, 1.0f);
		albedo[3] = 1.0f;

		*height  = mob_at_clamp(0.20f + 0.65f * strand, 0.0f, 1.0f);
		*rough_d = (0.5f - strand) * 0.22f;
		*cavity  = mob_at_clamp((0.62f + 0.38f * strand) * root_ao, 0.35f, 1.0f);
		return;
	}

	default:
		return;
	}
}

#define MOB_ATLAS_TILE_MIP_LEVELS 10u     /* 512 -> 256 -> ... -> 1 */
#define MOB_ATLAS_TILE_MIP_PIXELS 349525u /* sum_{k=0..9} (512>>k)^2 */
#define MOB_ATLAS_TILE_MIP_BYTES  (MOB_ATLAS_TILE_MIP_PIXELS * 4u)

/* Generate a single 512x512 tile (including 8px mip gutters) into strided RGBA8 buffers.
 * hbuf/rbuf/cbuf are caller-provided scratch arrays of MOB_ATLAS_INNER_PX^2 floats. */
static inline void
mob_atlas_generate_tile_strided(uint32_t tile,
                                uint8_t *tile_alb, uint8_t *tile_nrm,
                                uint32_t dst_stride_px,
                                float *hbuf, float *rbuf, float *cbuf)
{
	if (!tile_alb || !tile_nrm || !hbuf || !rbuf || !cbuf || tile >= MOB_TILE_COUNT)
		return;

	float n_strength = (tile == MOB_TILE_FACE)       ? 2.2f
	                 : (tile == MOB_TILE_SKIN)       ? 1.4f
	                 : (tile == MOB_TILE_EYE)        ? 0.9f
	                 : (tile == MOB_TILE_SCALES)     ? 3.2f
	                 : (tile == MOB_TILE_METAL)      ? 2.4f
	                 : (tile == MOB_TILE_TRIM_ARMOR) ? 3.0f
	                 : (tile == MOB_TILE_HAIR_LOCK)  ? 3.2f
	                 : (tile == MOB_TILE_NONE)       ? 0.0f
	                 : 2.8f;

	/* Pass 1: evaluate albedo, height, roughness delta, cavity on inner pixels */
	for (uint32_t y = 0; y < MOB_ATLAS_INNER_PX; y++) {
		float v = ((float)y + 0.5f) / (float)MOB_ATLAS_INNER_PX;
		uint32_t ay = MOB_ATLAS_PAD_PX + y;
		for (uint32_t x = 0; x < MOB_ATLAS_INNER_PX; x++) {
			float u = ((float)x + 0.5f) / (float)MOB_ATLAS_INNER_PX;
			float alb[4], h, rd, cav;
			mob_atlas_eval_tile(tile, u, v, alb, &h, &rd, &cav);

			uint32_t ax = MOB_ATLAS_PAD_PX + x;
			uint32_t aidx = (ay * dst_stride_px + ax) * 4u;
			tile_alb[aidx + 0u] = mob_at_u8(alb[0]);
			tile_alb[aidx + 1u] = mob_at_u8(alb[1]);
			tile_alb[aidx + 2u] = mob_at_u8(alb[2]);
			tile_alb[aidx + 3u] = mob_at_u8(alb[3]);

			uint32_t lidx = y * MOB_ATLAS_INNER_PX + x;
			hbuf[lidx] = h;
			rbuf[lidx] = rd;
			cbuf[lidx] = cav;
		}
	}

	/* Pass 2: derive tangent-space normals from height field */
	int wrap_u = (tile == MOB_TILE_CLOTH      || tile == MOB_TILE_LEATHER    ||
	              tile == MOB_TILE_METAL      || tile == MOB_TILE_WOOL       ||
	              tile == MOB_TILE_COAT       || tile == MOB_TILE_SCALES     ||
	              tile == MOB_TILE_SKIN       || tile == MOB_TILE_TRIM_CLOTH ||
	              tile == MOB_TILE_TRIM_ARMOR || tile == MOB_TILE_HAIR_LOCK);
	int wrap_v = (tile == MOB_TILE_CLOTH   || tile == MOB_TILE_LEATHER ||
	              tile == MOB_TILE_METAL   || tile == MOB_TILE_WOOL    ||
	              tile == MOB_TILE_COAT    || tile == MOB_TILE_SCALES  ||
	              tile == MOB_TILE_SKIN);
	for (uint32_t y = 0; y < MOB_ATLAS_INNER_PX; y++) {
		uint32_t ym = (y > 0u) ? (y - 1u) : (wrap_v ? (MOB_ATLAS_INNER_PX - 1u) : 0u);
		uint32_t yp = (y + 1u < MOB_ATLAS_INNER_PX) ? (y + 1u) : (wrap_v ? 0u : (MOB_ATLAS_INNER_PX - 1u));
		uint32_t ay = MOB_ATLAS_PAD_PX + y;
		for (uint32_t x = 0; x < MOB_ATLAS_INNER_PX; x++) {
			uint32_t xm = (x > 0u) ? (x - 1u) : (wrap_u ? (MOB_ATLAS_INNER_PX - 1u) : 0u);
			uint32_t xp = (x + 1u < MOB_ATLAS_INNER_PX) ? (x + 1u) : (wrap_u ? 0u : (MOB_ATLAS_INNER_PX - 1u));

			float dhx = (hbuf[y * MOB_ATLAS_INNER_PX + xp] - hbuf[y * MOB_ATLAS_INNER_PX + xm]) * n_strength;
			float dhy = (hbuf[yp * MOB_ATLAS_INNER_PX + x] - hbuf[ym * MOB_ATLAS_INNER_PX + x]) * n_strength;
			float nx = -dhx;
			float ny = -dhy;
			float nz = 1.0f;
			float ilen = 1.0f / sqrtf(nx * nx + ny * ny + nz * nz);
			nx *= ilen;
			ny *= ilen;

			uint32_t lidx = y * MOB_ATLAS_INNER_PX + x;
			uint32_t ax = MOB_ATLAS_PAD_PX + x;
			uint32_t nidx = (ay * dst_stride_px + ax) * 4u;
			tile_nrm[nidx + 0u] = mob_at_u8(nx * 0.5f + 0.5f);
			tile_nrm[nidx + 1u] = mob_at_u8(ny * 0.5f + 0.5f);
			tile_nrm[nidx + 2u] = mob_at_u8(mob_at_clamp(0.5f + rbuf[lidx], 0.0f, 1.0f));
			tile_nrm[nidx + 3u] = mob_at_u8(cbuf[lidx]);
		}
	}

	/* Pass 3: replicate mip gutters from inner edges (per-axis clamp or wrap) */
	for (uint32_t py = 0; py < MOB_ATLAS_TILE_PX; py++) {
		uint32_t sy;
		if (py < MOB_ATLAS_PAD_PX) {
			sy = wrap_v ? (MOB_ATLAS_TILE_PX - 2u * MOB_ATLAS_PAD_PX + py)
			            : MOB_ATLAS_PAD_PX;
		} else if (py >= MOB_ATLAS_TILE_PX - MOB_ATLAS_PAD_PX) {
			sy = wrap_v ? (py - MOB_ATLAS_INNER_PX)
			            : (MOB_ATLAS_TILE_PX - MOB_ATLAS_PAD_PX - 1u);
		} else {
			sy = py;
		}
		for (uint32_t px = 0; px < MOB_ATLAS_TILE_PX; px++) {
			if (px >= MOB_ATLAS_PAD_PX && px < MOB_ATLAS_TILE_PX - MOB_ATLAS_PAD_PX &&
			    py >= MOB_ATLAS_PAD_PX && py < MOB_ATLAS_TILE_PX - MOB_ATLAS_PAD_PX)
				continue;
			uint32_t sx;
			if (px < MOB_ATLAS_PAD_PX) {
				sx = wrap_u ? (MOB_ATLAS_TILE_PX - 2u * MOB_ATLAS_PAD_PX + px)
				            : MOB_ATLAS_PAD_PX;
			} else if (px >= MOB_ATLAS_TILE_PX - MOB_ATLAS_PAD_PX) {
				sx = wrap_u ? (px - MOB_ATLAS_INNER_PX)
				            : (MOB_ATLAS_TILE_PX - MOB_ATLAS_PAD_PX - 1u);
			} else {
				sx = px;
			}
			uint32_t dst = (py * dst_stride_px + px) * 4u;
			uint32_t src = (sy * dst_stride_px + sx) * 4u;
			memcpy(&tile_alb[dst], &tile_alb[src], 4u);
			memcpy(&tile_nrm[dst], &tile_nrm[src], 4u);
		}
	}
}

/* Generate a single 512x512 tile into contiguous 512x512 RGBA8 buffers. */
static inline int
mob_atlas_generate_tile(uint32_t tile, uint8_t *tile_albedo_rgba, uint8_t *tile_norm_rgba)
{
	if (!tile_albedo_rgba || !tile_norm_rgba || tile >= MOB_TILE_COUNT)
		return -1;
	size_t tile_floats = (size_t)MOB_ATLAS_INNER_PX * (size_t)MOB_ATLAS_INNER_PX;
	float *hbuf = (float *)malloc(tile_floats * sizeof(float));
	float *rbuf = (float *)malloc(tile_floats * sizeof(float));
	float *cbuf = (float *)malloc(tile_floats * sizeof(float));
	if (!hbuf || !rbuf || !cbuf) {
		free(hbuf);
		free(rbuf);
		free(cbuf);
		return -1;
	}
	mob_atlas_generate_tile_strided(tile, tile_albedo_rgba, tile_norm_rgba,
	                                MOB_ATLAS_TILE_PX, hbuf, rbuf, cbuf);
	free(hbuf);
	free(rbuf);
	free(cbuf);
	return 0;
}

/* Generate both RGBA8 procedural atlases into caller-provided buffers
 * (each buffer must be MOB_ATLAS_SIZE * MOB_ATLAS_SIZE * 4 bytes). */
static inline void
mob_atlas_generate(uint8_t *albedo_rgba, uint8_t *norm_rgba)
{
	if (!albedo_rgba || !norm_rgba)
		return;

	size_t tile_floats = (size_t)MOB_ATLAS_INNER_PX * (size_t)MOB_ATLAS_INNER_PX;
	float *hbuf = (float *)malloc(tile_floats * sizeof(float));
	float *rbuf = (float *)malloc(tile_floats * sizeof(float));
	float *cbuf = (float *)malloc(tile_floats * sizeof(float));
	if (!hbuf || !rbuf || !cbuf) {
		free(hbuf);
		free(rbuf);
		free(cbuf);
		return;
	}

	for (uint32_t tile = 0; tile < MOB_TILE_COUNT; tile++) {
		uint32_t tx = (tile % MOB_ATLAS_GRID) * MOB_ATLAS_TILE_PX;
		uint32_t ty = (tile / MOB_ATLAS_GRID) * MOB_ATLAS_TILE_PX;
		size_t off = ((size_t)ty * (size_t)MOB_ATLAS_SIZE + (size_t)tx) * 4u;
		mob_atlas_generate_tile_strided(tile, &albedo_rgba[off], &norm_rgba[off],
		                                MOB_ATLAS_SIZE, hbuf, rbuf, cbuf);
	}

	free(hbuf);
	free(rbuf);
	free(cbuf);
}

/* Alpha-weighted, coverage-preserving 2x2 albedo mip downsample (prevents transparent
 * hair/feather erosion and black cutout fringe bleeding across mip levels). */
static inline void
mob_atlas_downsample_albedo(const uint8_t *src, uint32_t sw, uint32_t sh, uint8_t *dst)
{
	if (!src || !dst || sw < 2u || sh < 2u) return;
	uint32_t dw = sw >> 1u;
	uint32_t dh = sh >> 1u;
	for (uint32_t y = 0; y < dh; y++) {
		uint32_t sy0 = y * 2u;
		uint32_t sy1 = (sy0 + 1u < sh) ? (sy0 + 1u) : sy0;
		for (uint32_t x = 0; x < dw; x++) {
			uint32_t sx0 = x * 2u;
			uint32_t sx1 = (sx0 + 1u < sw) ? (sx0 + 1u) : sx0;
			const uint8_t *p[4] = {
				&src[(sy0 * sw + sx0) * 4u],
				&src[(sy0 * sw + sx1) * 4u],
				&src[(sy1 * sw + sx0) * 4u],
				&src[(sy1 * sw + sx1) * 4u]
			};
			uint32_t wsum = 0u, rsum = 0u, gsum = 0u, bsum = 0u;
			uint32_t asum = 0u, amax = 0u;
			for (int k = 0; k < 4; k++) {
				uint32_t a = p[k][3];
				asum += a;
				if (a > amax) amax = a;
				uint32_t w = (a > 0u) ? a : 0u;
				wsum += w;
				rsum += (uint32_t)p[k][0] * w;
				gsum += (uint32_t)p[k][1] * w;
				bsum += (uint32_t)p[k][2] * w;
			}
			uint8_t *out = &dst[(y * dw + x) * 4u];
			if (wsum > 0u) {
				out[0] = (uint8_t)((rsum + (wsum >> 1u)) / wsum);
				out[1] = (uint8_t)((gsum + (wsum >> 1u)) / wsum);
				out[2] = (uint8_t)((bsum + (wsum >> 1u)) / wsum);
			} else {
				out[0] = (uint8_t)(((uint32_t)p[0][0] + p[1][0] + p[2][0] + p[3][0] + 2u) >> 2u);
				out[1] = (uint8_t)(((uint32_t)p[0][1] + p[1][1] + p[2][1] + p[3][1] + 2u) >> 2u);
				out[2] = (uint8_t)(((uint32_t)p[0][2] + p[1][2] + p[2][2] + p[3][2] + 2u) >> 2u);
			}
			/* Preserve thin strand coverage (boost partial alpha slightly toward local max) */
			uint32_t aavg = (asum + 2u) >> 2u;
			uint32_t acov = (aavg == 255u) ? 255u : ((aavg * 3u + amax) >> 2u);
			if (acov > 255u) acov = 255u;
			out[3] = (uint8_t)acov;
		}
	}
}

/* Unit-normal-preserving 2x2 tangent-space normal + roughness + cavity mip downsample. */
static inline void
mob_atlas_downsample_norm(const uint8_t *src, uint32_t sw, uint32_t sh, uint8_t *dst)
{
	if (!src || !dst || sw < 2u || sh < 2u) return;
	uint32_t dw = sw >> 1u;
	uint32_t dh = sh >> 1u;
	for (uint32_t y = 0; y < dh; y++) {
		uint32_t sy0 = y * 2u;
		uint32_t sy1 = (sy0 + 1u < sh) ? (sy0 + 1u) : sy0;
		for (uint32_t x = 0; x < dw; x++) {
			uint32_t sx0 = x * 2u;
			uint32_t sx1 = (sx0 + 1u < sw) ? (sx0 + 1u) : sx0;
			const uint8_t *p[4] = {
				&src[(sy0 * sw + sx0) * 4u],
				&src[(sy0 * sw + sx1) * 4u],
				&src[(sy1 * sw + sx0) * 4u],
				&src[(sy1 * sw + sx1) * 4u]
			};
			float nx = 0.0f, ny = 0.0f, nz = 0.0f;
			uint32_t rsum = 0u, csum = 0u;
			for (int k = 0; k < 4; k++) {
				float xk = ((float)p[k][0] / 255.0f) * 2.0f - 1.0f;
				float yk = ((float)p[k][1] / 255.0f) * 2.0f - 1.0f;
				float zk = sqrtf(mob_at_clamp(1.0f - xk * xk - yk * yk, 0.04f, 1.0f));
				nx += xk; ny += yk; nz += zk;
				rsum += p[k][2];
				csum += p[k][3];
			}
			float ilen = 1.0f / sqrtf(nx * nx + ny * ny + nz * nz + 1e-8f);
			nx *= ilen;
			ny *= ilen;
			uint8_t *out = &dst[(y * dw + x) * 4u];
			out[0] = mob_at_u8(nx * 0.5f + 0.5f);
			out[1] = mob_at_u8(ny * 0.5f + 0.5f);
			out[2] = (uint8_t)((rsum + 2u) >> 2u);
			out[3] = (uint8_t)((csum + 2u) >> 2u);
		}
	}
}

/* Bake one 512x512 tile (level 0) and exact 2x2 downsampled mips levels 1..9
 * (256..1) contiguously into alb_mips and nrm_mips (each MOB_ATLAS_TILE_MIP_BYTES).
 * Because every tile is 512x512 on a 4x4 grid, levels 0..9 never cross tile
 * boundaries and are bit-exact with full-atlas downsampling. */
static inline void
mob_atlas_generate_tile_mips(uint32_t tile, uint8_t *alb_mips, uint8_t *nrm_mips)
{
	if (!alb_mips || !nrm_mips || tile >= 16u) return;
	mob_atlas_generate_tile(tile, alb_mips, nrm_mips);
	uint32_t dim = MOB_ATLAS_TILE_PX;
	size_t src_off = 0;
	for (uint32_t lvl = 1u; lvl < MOB_ATLAS_TILE_MIP_LEVELS; lvl++) {
		size_t dst_off = src_off + (size_t)dim * (size_t)dim * 4u;
		mob_atlas_downsample_albedo(alb_mips + src_off, dim, dim, alb_mips + dst_off);
		mob_atlas_downsample_norm(nrm_mips + src_off, dim, dim, nrm_mips + dst_off);
		src_off = dst_off;
		dim >>= 1u;
	}
}

#endif /* ND_MOB_ATLAS_H */
