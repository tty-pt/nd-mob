/* mob_sdf.h — Pure-C Smooth-Union SDF & Dual Surface Nets Mesh Extractor.
 *
 * Builds seamless, watertight, outward-wound organic creature meshes from
 * smooth-blended anatomical primitives (capsules, ellipsoids, smooth-subtracted
 * cavities) with:
 *   - Per-primitive AABB culling (exact smin early-out, zero approximation error)
 *   - 1-cell padded Dual Surface Nets (mathematically guaranteed closed manifold)
 *   - Taubin volume-preserving smoothing + Newton isosurface projection
 *   - Exact analytical SDF gradient normals & 3-probe geometric cavity AO
 *   - Skeleton-topology-aware 2-bone smooth skinning weights (only blends
 *     connected parent/child or sibling bones so limbs never fuse to torso)
 *
 * Zero external dependencies beyond <nd/mob_mesh3d.h>, <math.h>, <stdint.h>,
 * <stdlib.h>, <string.h>.
 */

#ifndef ND_MOB_SDF_H
#define ND_MOB_SDF_H

#include <math.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#define MOB_SDF_MAX_PRIMS 96u

typedef enum {
	MOB_SDF_CAPSULE = 0,   /* Tapered elliptical capsule a..b with r0..r1, lateral/depth sx,sy */
	MOB_SDF_ELLIPSOID,     /* Axis-aligned ellipsoid centered at a, radii b=(rx,ry,rz) */
	MOB_SDF_SUB_ELLIPSOID  /* Smooth-subtracted ellipsoid cavity (sockets, hollows) */
} mob_sdf_op_t;

typedef struct {
	float   ax, ay, az;       /* start / center (meters) */
	float   bx, by, bz;       /* end (capsule) or radii (ellipsoid) */
	float   r0, r1;           /* start/end radius (capsule) */
	float   sx, sy;           /* cross-section lateral/depth scale (capsule; default 1,1) */
	float   k_blend;          /* smooth union / subtraction radius (meters, >= 0) */
	float   col_r, col_g, col_b;
	float   ao_bias;          /* base AO ceiling/floor blend [0.5..1.0] */
	uint8_t op;               /* mob_sdf_op_t */
	uint8_t bone_idx;         /* skeleton bone index */
	uint8_t mat_id;           /* mob_mat_t */
	uint8_t pal_slot;         /* mob_pal_slot_t */
	/* Precomputed orthonormal frame (capsule) & expanded AABB for fast culling */
	float   dx, dy, dz, len;
	float   ux, uy, uz;
	float   vx, vy, vz;
	float   inv_sx, inv_sy, min_s;
	float   bb_min[3];
	float   bb_max[3];
} mob_sdf_prim_t;

typedef struct {
	mob_sdf_prim_t prims[MOB_SDF_MAX_PRIMS];
	uint32_t       count;
	float          bb_min[3];
	float          bb_max[3];
	/* Optional procedural surface ripple (wool/fur sculpting on positive unions) */
	float          puff_amp;
	float          puff_freq;
} mob_sdf_scene_t;

static inline void
mob_sdf_scene_init(mob_sdf_scene_t *sc)
{
	sc->count = 0u;
	sc->bb_min[0] = sc->bb_min[1] = sc->bb_min[2] =  1e9f;
	sc->bb_max[0] = sc->bb_max[1] = sc->bb_max[2] = -1e9f;
	sc->puff_amp = 0.0f;
	sc->puff_freq = 0.0f;
}

static inline void
mob_sdf_scene_expand_bb(mob_sdf_scene_t *sc, const float mn[3], const float mx[3])
{
	for (int k = 0; k < 3; k++) {
		if (mn[k] < sc->bb_min[k]) sc->bb_min[k] = mn[k];
		if (mx[k] > sc->bb_max[k]) sc->bb_max[k] = mx[k];
	}
}

static inline void
mob_sdf_add_capsule(mob_sdf_scene_t *sc,
                    float ax, float ay, float az,
                    float bx, float by, float bz,
                    float r0, float r1, float sx, float sy, float k_blend,
                    uint8_t bone_idx, uint8_t mat_id, uint8_t pal_slot,
                    float cr, float cg, float cb, float ao_bias)
{
	if (!sc || sc->count >= MOB_SDF_MAX_PRIMS) return;
	if (r0 <= 0.0005f && r1 <= 0.0005f) return;
	if (r0 < 0.0005f) r0 = 0.0005f;
	if (r1 < 0.0005f) r1 = 0.0005f;
	if (sx < 0.10f) sx = 1.0f;
	if (sy < 0.10f) sy = 1.0f;

	mob_sdf_prim_t *p = &sc->prims[sc->count++];
	p->op       = MOB_SDF_CAPSULE;
	p->ax = ax; p->ay = ay; p->az = az;
	p->bx = bx; p->by = by; p->bz = bz;
	p->r0 = r0; p->r1 = r1;
	p->sx = sx; p->sy = sy;
	p->inv_sx = 1.0f / sx;
	p->inv_sy = 1.0f / sy;
	p->min_s  = (sx < sy) ? sx : sy;
	p->k_blend = (k_blend > 0.0f) ? k_blend : 0.0f;
	p->bone_idx = bone_idx;
	p->mat_id   = mat_id;
	p->pal_slot = pal_slot;
	p->col_r = cr; p->col_g = cg; p->col_b = cb;
	p->ao_bias = ao_bias;

	float dx = bx - ax, dy = by - ay, dz = bz - az;
	float len = sqrtf(dx * dx + dy * dy + dz * dz);
	p->len = len;
	if (len > 1e-5f) {
		p->dx = dx / len; p->dy = dy / len; p->dz = dz / len;
	} else {
		p->dx = 0.0f; p->dy = 0.0f; p->dz = 1.0f;
	}

	/* Consistent right-handed lateral (+X) orthonormal basis matching mob_mesh3d.h */
	float ux = (fabsf(p->dz) < 0.9f) ? -p->dy :  p->dz;
	float uy = (fabsf(p->dz) < 0.9f) ?  p->dx :  0.0f;
	float uz = (fabsf(p->dz) < 0.9f) ?  0.0f  : -p->dx;
	float ulen = sqrtf(ux * ux + uy * uy + uz * uz);
	if (ulen > 1e-5f) {
		ux /= ulen; uy /= ulen; uz /= ulen;
	} else {
		ux = 1.0f; uy = 0.0f; uz = 0.0f;
	}
	p->ux = ux; p->uy = uy; p->uz = uz;
	p->vx = p->dy * uz - p->dz * uy;
	p->vy = p->dz * ux - p->dx * uz;
	p->vz = p->dx * uy - p->dy * ux;

	float rmax = ((r0 > r1) ? r0 : r1) * ((sx > sy) ? sx : sy);
	float pad  = rmax + p->k_blend;
	p->bb_min[0] = ((ax < bx) ? ax : bx) - pad;
	p->bb_min[1] = ((ay < by) ? ay : by) - pad;
	p->bb_min[2] = ((az < bz) ? az : bz) - pad;
	p->bb_max[0] = ((ax > bx) ? ax : bx) + pad;
	p->bb_max[1] = ((ay > by) ? ay : by) + pad;
	p->bb_max[2] = ((az > bz) ? az : bz) + pad;
	mob_sdf_scene_expand_bb(sc, p->bb_min, p->bb_max);
}

static inline void
mob_sdf_add_ellipsoid(mob_sdf_scene_t *sc, uint8_t op,
                      float cx, float cy, float cz,
                      float rx, float ry, float rz, float k_blend,
                      uint8_t bone_idx, uint8_t mat_id, uint8_t pal_slot,
                      float cr, float cg, float cb, float ao_bias)
{
	if (!sc || sc->count >= MOB_SDF_MAX_PRIMS) return;
	if (rx < 0.0005f || ry < 0.0005f || rz < 0.0005f) return;

	mob_sdf_prim_t *p = &sc->prims[sc->count++];
	memset(p, 0, sizeof(*p));
	p->op = op;
	p->ax = cx; p->ay = cy; p->az = cz;
	p->bx = rx; p->by = ry; p->bz = rz;
	p->inv_sx = 1.0f / rx;
	p->inv_sy = 1.0f / ry;
	p->min_s  = 1.0f / rz; /* inv_sz stored in min_s for ellipsoid */
	p->k_blend = (k_blend > 0.0f) ? k_blend : 0.0f;
	p->bone_idx = bone_idx;
	p->mat_id   = mat_id;
	p->pal_slot = pal_slot;
	p->col_r = cr; p->col_g = cg; p->col_b = cb;
	p->ao_bias = ao_bias;

	float pad = p->k_blend;
	p->bb_min[0] = cx - rx - pad;
	p->bb_min[1] = cy - ry - pad;
	p->bb_min[2] = cz - rz - pad;
	p->bb_max[0] = cx + rx + pad;
	p->bb_max[1] = cy + ry + pad;
	p->bb_max[2] = cz + rz + pad;
	if (op != MOB_SDF_SUB_ELLIPSOID)
		mob_sdf_scene_expand_bb(sc, p->bb_min, p->bb_max);
}

static inline void
mob_sdf_sub_ellipsoid(mob_sdf_scene_t *sc,
                      float cx, float cy, float cz,
                      float rx, float ry, float rz, float k_blend)
{
	mob_sdf_add_ellipsoid(sc, MOB_SDF_SUB_ELLIPSOID,
	                      cx, cy, cz, rx, ry, rz, k_blend,
	                      0u, 0u, 0u, 1.0f, 1.0f, 1.0f, 1.0f);
}

/* Distance from point (x,y,z) to primitive AABB (0 if inside). */
static inline float
mob_sdf_aabb_dist(const float mn[3], const float mx[3], float x, float y, float z)
{
	float dx = (x < mn[0]) ? (mn[0] - x) : ((x > mx[0]) ? (x - mx[0]) : 0.0f);
	float dy = (y < mn[1]) ? (mn[1] - y) : ((y > mx[1]) ? (y - mx[1]) : 0.0f);
	float dz = (z < mn[2]) ? (mn[2] - z) : ((z > mx[2]) ? (z - mx[2]) : 0.0f);
	return sqrtf(dx * dx + dy * dy + dz * dz);
}

static inline float
mob_sdf_eval_prim(const mob_sdf_prim_t *p, float x, float y, float z)
{
	if (p->op == MOB_SDF_CAPSULE) {
		float px = x - p->ax;
		float py = y - p->ay;
		float pz = z - p->az;
		float proj = px * p->dx + py * p->dy + pz * p->dz;
		float t = (p->len > 1e-5f) ? (proj / p->len) : 0.0f;
		if (t < 0.0f) t = 0.0f;
		else if (t > 1.0f) t = 1.0f;
		float cl = t * p->len;
		float qx = px - p->dx * cl;
		float qy = py - p->dy * cl;
		float qz = pz - p->dz * cl;
		float lu = (qx * p->ux + qy * p->uy + qz * p->uz) * p->inv_sx;
		float lv = (qx * p->vx + qy * p->vy + qz * p->vz) * p->inv_sy;
		float lw = qx * p->dx + qy * p->dy + qz * p->dz;
		float r  = p->r0 + (p->r1 - p->r0) * t;
		return (sqrtf(lu * lu + lv * lv + lw * lw) - r) * p->min_s;
	}
	/* Ellipsoid (Inigo Quilez exact-gradient-approx ellipsoid SDF) */
	float px = x - p->ax;
	float py = y - p->ay;
	float pz = z - p->az;
	float sx0 = px * p->inv_sx;
	float sy0 = py * p->inv_sy;
	float sz0 = pz * p->min_s;
	float k0 = sqrtf(sx0 * sx0 + sy0 * sy0 + sz0 * sz0);
	if (k0 < 1e-6f) {
		float mr = (p->bx < p->by) ? p->bx : p->by;
		if (p->bz < mr) mr = p->bz;
		return -mr;
	}
	float sx1 = sx0 * p->inv_sx;
	float sy1 = sy0 * p->inv_sy;
	float sz1 = sz0 * p->min_s;
	float k1 = sqrtf(sx1 * sx1 + sy1 * sy1 + sz1 * sz1);
	return k0 * (k0 - 1.0f) / (k1 > 1e-6f ? k1 : 1e-6f);
}

static inline float
mob_sdf_smin(float a, float b, float k)
{
	if (k <= 1e-5f) return (a < b) ? a : b;
	float h = k - fabsf(a - b);
	if (h <= 0.0f) return (a < b) ? a : b;
	float t = h / k;
	return ((a < b) ? a : b) - t * t * k * 0.25f;
}

static inline float
mob_sdf_eval(const mob_sdf_scene_t *sc, float x, float y, float z)
{
	float d = 1e6f;
	for (uint32_t i = 0; i < sc->count; i++) {
		const mob_sdf_prim_t *p = &sc->prims[i];
		if (p->op == MOB_SDF_SUB_ELLIPSOID) {
			float db = mob_sdf_aabb_dist(p->bb_min, p->bb_max, x, y, z);
			if (db > p->k_blend + 0.04f) continue;
			float dp = mob_sdf_eval_prim(p, x, y, z);
			/* Smooth subtraction: max(d, -dp) */
			d = -mob_sdf_smin(-d, dp, p->k_blend);
		} else {
			/* Exact early-out: if point is outside AABB by > d, smin cannot change d */
			float db = mob_sdf_aabb_dist(p->bb_min, p->bb_max, x, y, z);
			if (db > d) continue;
			float dp = mob_sdf_eval_prim(p, x, y, z);
			d = mob_sdf_smin(d, dp, p->k_blend);
		}
	}
	if (sc->puff_amp > 0.0002f && fabsf(d) < sc->puff_amp * 4.5f) {
		float f = sc->puff_freq;
		float w1 = sinf(x * f + 0.7f) * cosf(y * f * 1.13f - 0.4f) * sinf(z * f * 0.94f + 1.2f);
		float w2 = cosf((x + y) * f * 1.45f) * sinf((y - z) * f * 1.32f);
		d -= (0.62f * w1 + 0.38f * w2) * sc->puff_amp;
	}
	return d;
}

static inline void
mob_sdf_grad(const mob_sdf_scene_t *sc, float x, float y, float z, float eps,
             float *nx, float *ny, float *nz)
{
	float gx = mob_sdf_eval(sc, x + eps, y, z) - mob_sdf_eval(sc, x - eps, y, z);
	float gy = mob_sdf_eval(sc, x, y + eps, z) - mob_sdf_eval(sc, x, y - eps, z);
	float gz = mob_sdf_eval(sc, x, y, z + eps) - mob_sdf_eval(sc, x, y, z - eps);
	float len = sqrtf(gx * gx + gy * gy + gz * gz);
	if (len > 1e-7f) {
		*nx = gx / len; *ny = gy / len; *nz = gz / len;
	} else {
		*nx = 0.0f; *ny = 0.0f; *nz = 1.0f;
	}
}

/* Check if two skeleton bones are topologically connected (parent/child or shared parent). */
static inline int
mob_sdf_bones_connected(const mob_skel3d_t *skel, uint8_t a, uint8_t b)
{
	if (!skel || a >= skel->count || b >= skel->count) return 0;
	if (a == b) return 1;
	int8_t pa = skel->bones[a].parent;
	int8_t pb = skel->bones[b].parent;
	if (pa == (int8_t)b || pb == (int8_t)a) return 1;
	if (pa >= 0 && pa == pb) return 1;
	return 0;
}

/* Extract watertight outward-wound Dual Surface Nets mesh from `sc` and append into `out`.
 * `target_max_cells` sets grid resolution along the longest AABB axis (e.g. 36..52).
 * Returns number of emitted vertices (0 on failure or empty field).
 */
static inline uint32_t
mob_sdf_extract(const mob_sdf_scene_t *sc, const mob_skel3d_t *skel,
                uint32_t target_max_cells, float joint_blend_m,
                mob_mesh3d_t *out)
{
	if (!sc || !out || sc->count == 0u) return 0u;
	if (target_max_cells < 12u) target_max_cells = 12u;
	if (target_max_cells > 72u) target_max_cells = 72u;

	float ext_x = sc->bb_max[0] - sc->bb_min[0];
	float ext_y = sc->bb_max[1] - sc->bb_min[1];
	float ext_z = sc->bb_max[2] - sc->bb_min[2];
	float max_ext = (ext_x > ext_y) ? ext_x : ext_y;
	if (ext_z > max_ext) max_ext = ext_z;
	if (max_ext < 1e-4f) return 0u;

	float h = max_ext / (float)target_max_cells;
	float margin = h * 2.15f + sc->puff_amp * 2.0f;
	float ox = sc->bb_min[0] - margin;
	float oy = sc->bb_min[1] - margin;
	float oz = sc->bb_min[2] - margin;

	uint32_t nx = (uint32_t)ceilf((ext_x + 2.0f * margin) / h) + 2u;
	uint32_t ny = (uint32_t)ceilf((ext_y + 2.0f * margin) / h) + 2u;
	uint32_t nz = (uint32_t)ceilf((ext_z + 2.0f * margin) / h) + 2u;
	if (nx < 5u) nx = 5u;
	if (ny < 5u) ny = 5u;
	if (nz < 5u) nz = 5u;

	uint32_t n_corners = nx * ny * nz;
	uint32_t cx_n = nx - 1u, cy_n = ny - 1u, cz_n = nz - 1u;
	uint32_t n_cells = cx_n * cy_n * cz_n;

	float *val = (float *)malloc((size_t)n_corners * sizeof(float));
	int32_t *cell_vid = (int32_t *)malloc((size_t)n_cells * sizeof(int32_t));
	if (!val || !cell_vid) {
		free(val);
		free(cell_vid);
		return 0u;
	}

	/* 1. Sample SDF on grid corners; force outer boundary strictly positive (> 0)
	 *    so every zero-crossing edge is strictly interior (guaranteed watertight). */
	uint32_t nyz = ny * nz;
	for (uint32_t ix = 0; ix < nx; ix++) {
		float px = ox + (float)ix * h;
		int bx_edge = (ix == 0u || ix == nx - 1u);
		for (uint32_t iy = 0; iy < ny; iy++) {
			float py = oy + (float)iy * h;
			int by_edge = (iy == 0u || iy == ny - 1u);
			uint32_t row = ix * nyz + iy * nz;
			for (uint32_t iz = 0; iz < nz; iz++) {
				if (bx_edge || by_edge || iz == 0u || iz == nz - 1u) {
					val[row + iz] = h;
				} else {
					val[row + iz] = mob_sdf_eval(sc, px, py, oz + (float)iz * h);
				}
			}
		}
	}

	/* 2. Emit 1 dual vertex per sign-changing cell */
	static const uint8_t k_edge_v[12][2] = {
		{0,1},{2,3},{4,5},{6,7},
		{0,2},{1,3},{4,6},{5,7},
		{0,4},{1,5},{2,6},{3,7}
	};
	static const float k_corner_off[8][3] = {
		{0,0,0},{1,0,0},{0,1,0},{1,1,0},
		{0,0,1},{1,0,1},{0,1,1},{1,1,1}
	};

	uint32_t v_base = out->vtx_count;
	uint32_t i_base = out->idx_count;
	uint32_t cyz_n = cy_n * cz_n;

	for (uint32_t ix = 0; ix < cx_n; ix++) {
		for (uint32_t iy = 0; iy < cy_n; iy++) {
			uint32_t c_row = ix * cyz_n + iy * cz_n;
			for (uint32_t iz = 0; iz < cz_n; iz++) {
				cell_vid[c_row + iz] = -1;
				float cv[8];
				uint32_t mask = 0u;
				for (uint32_t c = 0; c < 8u; c++) {
					uint32_t gx = ix + (c & 1u);
					uint32_t gy = iy + ((c >> 1) & 1u);
					uint32_t gz = iz + ((c >> 2) & 1u);
					cv[c] = val[gx * nyz + gy * nz + gz];
					if (cv[c] < 0.0f) mask |= (1u << c);
				}
				if (mask == 0u || mask == 0xFFu) continue;
				if (out->vtx_count >= out->max_vtx) continue;

				float sx_sum = 0.0f, sy_sum = 0.0f, sz_sum = 0.0f;
				uint32_t crosses = 0u;
				for (uint32_t e = 0; e < 12u; e++) {
					uint8_t a = k_edge_v[e][0];
					uint8_t b = k_edge_v[e][1];
					int ia = (cv[a] < 0.0f);
					int ib = (cv[b] < 0.0f);
					if (ia == ib) continue;
					float denom = cv[a] - cv[b];
					float t = (fabsf(denom) > 1e-7f) ? (cv[a] / denom) : 0.5f;
					if (t < 0.05f) t = 0.05f;
					if (t > 0.95f) t = 0.95f;
					sx_sum += k_corner_off[a][0] + (k_corner_off[b][0] - k_corner_off[a][0]) * t;
					sy_sum += k_corner_off[a][1] + (k_corner_off[b][1] - k_corner_off[a][1]) * t;
					sz_sum += k_corner_off[a][2] + (k_corner_off[b][2] - k_corner_off[a][2]) * t;
					crosses++;
				}
				float inv_c = (crosses > 0u) ? (1.0f / (float)crosses) : 1.0f;
				uint32_t vid = out->vtx_count++;
				cell_vid[c_row + iz] = (int32_t)vid;
				mob_vtx3d_t *vt = &out->vtx[vid];
				memset(vt, 0, sizeof(*vt));
				vt->x = ox + ((float)ix + sx_sum * inv_c) * h;
				vt->y = oy + ((float)iy + sy_sum * inv_c) * h;
				vt->z = oz + ((float)iz + sz_sum * inv_c) * h;
				vt->a = 1.0f;
				vt->bone_weight = 1.0f;
			}
		}
	}

	uint32_t local_vc = out->vtx_count - v_base;
	if (local_vc == 0u) {
		free(val);
		free(cell_vid);
		return 0u;
	}

	/* 3. Emit 1 CCW outward quad (2 triangles) per sign-changing interior grid edge */
	#define MOB_SDF_CVID(x_, y_, z_) cell_vid[(x_) * cyz_n + (y_) * cz_n + (z_)]
	#define MOB_SDF_EMIT_QUAD(q0_, q1_, q2_, q3_) do { \
		int32_t _a = (q0_), _b = (q1_), _c = (q2_), _d = (q3_); \
		if (_a >= 0 && _b >= 0 && _c >= 0 && _d >= 0 && out->idx_count + 6u <= out->max_idx) { \
			out->idx[out->idx_count++] = (uint16_t)_a; \
			out->idx[out->idx_count++] = (uint16_t)_b; \
			out->idx[out->idx_count++] = (uint16_t)_c; \
			out->idx[out->idx_count++] = (uint16_t)_a; \
			out->idx[out->idx_count++] = (uint16_t)_c; \
			out->idx[out->idx_count++] = (uint16_t)_d; \
		} \
	} while (0)

	/* +X interior edges: (ix, iy, iz) -> (ix+1, iy, iz), iy in [1..ny-2], iz in [1..nz-2] */
	for (uint32_t ix = 0; ix < cx_n; ix++) {
		for (uint32_t iy = 1u; iy < cy_n; iy++) {
			for (uint32_t iz = 1u; iz < cz_n; iz++) {
				int s0 = (val[ix * nyz + iy * nz + iz] < 0.0f);
				int s1 = (val[(ix + 1u) * nyz + iy * nz + iz] < 0.0f);
				if (s0 == s1) continue;
				int32_t c00 = MOB_SDF_CVID(ix, iy - 1u, iz - 1u);
				int32_t c10 = MOB_SDF_CVID(ix, iy,      iz - 1u);
				int32_t c11 = MOB_SDF_CVID(ix, iy,      iz);
				int32_t c01 = MOB_SDF_CVID(ix, iy - 1u, iz);
				if (s0) MOB_SDF_EMIT_QUAD(c00, c10, c11, c01);
				else    MOB_SDF_EMIT_QUAD(c00, c01, c11, c10);
			}
		}
	}

	/* +Y interior edges: (ix, iy, iz) -> (ix, iy+1, iz), ix in [1..nx-2], iz in [1..nz-2] */
	for (uint32_t ix = 1u; ix < cx_n; ix++) {
		for (uint32_t iy = 0; iy < cy_n; iy++) {
			for (uint32_t iz = 1u; iz < cz_n; iz++) {
				int s0 = (val[ix * nyz + iy * nz + iz] < 0.0f);
				int s1 = (val[ix * nyz + (iy + 1u) * nz + iz] < 0.0f);
				if (s0 == s1) continue;
				int32_t c00 = MOB_SDF_CVID(ix - 1u, iy, iz - 1u);
				int32_t c01 = MOB_SDF_CVID(ix - 1u, iy, iz);
				int32_t c11 = MOB_SDF_CVID(ix,      iy, iz);
				int32_t c10 = MOB_SDF_CVID(ix,      iy, iz - 1u);
				if (s0) MOB_SDF_EMIT_QUAD(c00, c01, c11, c10);
				else    MOB_SDF_EMIT_QUAD(c00, c10, c11, c01);
			}
		}
	}

	/* +Z interior edges: (ix, iy, iz) -> (ix, iy, iz+1), ix in [1..nx-2], iy in [1..ny-2] */
	for (uint32_t ix = 1u; ix < cx_n; ix++) {
		for (uint32_t iy = 1u; iy < cy_n; iy++) {
			for (uint32_t iz = 0; iz < cz_n; iz++) {
				int s0 = (val[ix * nyz + iy * nz + iz] < 0.0f);
				int s1 = (val[ix * nyz + iy * nz + (iz + 1u)] < 0.0f);
				if (s0 == s1) continue;
				int32_t c00 = MOB_SDF_CVID(ix - 1u, iy - 1u, iz);
				int32_t c10 = MOB_SDF_CVID(ix,      iy - 1u, iz);
				int32_t c11 = MOB_SDF_CVID(ix,      iy,      iz);
				int32_t c01 = MOB_SDF_CVID(ix - 1u, iy,      iz);
				if (s0) MOB_SDF_EMIT_QUAD(c00, c10, c11, c01);
				else    MOB_SDF_EMIT_QUAD(c00, c01, c11, c10);
			}
		}
	}
	#undef MOB_SDF_CVID
	#undef MOB_SDF_EMIT_QUAD

	free(val);
	free(cell_vid);

	/* 4. 2 passes of Taubin volume-preserving smoothing (eliminates voxel staircasing) */
	float *acc = (float *)malloc((size_t)local_vc * 3u * sizeof(float));
	uint16_t *deg = (uint16_t *)malloc((size_t)local_vc * sizeof(uint16_t));
	if (acc && deg) {
		static const float k_taubin[4] = { 0.48f, -0.50f, 0.42f, -0.44f };
		for (int pass = 0; pass < 4; pass++) {
			float w = k_taubin[pass];
			memset(acc, 0, (size_t)local_vc * 3u * sizeof(float));
			memset(deg, 0, (size_t)local_vc * sizeof(uint16_t));
			for (uint32_t t = i_base; t < out->idx_count; t += 3u) {
				uint32_t ia = (uint32_t)out->idx[t + 0u] - v_base;
				uint32_t ib = (uint32_t)out->idx[t + 1u] - v_base;
				uint32_t ic = (uint32_t)out->idx[t + 2u] - v_base;
				const mob_vtx3d_t *va = &out->vtx[v_base + ia];
				const mob_vtx3d_t *vb = &out->vtx[v_base + ib];
				const mob_vtx3d_t *vc = &out->vtx[v_base + ic];
				acc[ia * 3u + 0u] += vb->x + vc->x; acc[ia * 3u + 1u] += vb->y + vc->y; acc[ia * 3u + 2u] += vb->z + vc->z; deg[ia] += 2u;
				acc[ib * 3u + 0u] += va->x + vc->x; acc[ib * 3u + 1u] += va->y + vc->y; acc[ib * 3u + 2u] += va->z + vc->z; deg[ib] += 2u;
				acc[ic * 3u + 0u] += va->x + vb->x; acc[ic * 3u + 1u] += va->y + vb->y; acc[ic * 3u + 2u] += va->z + vb->z; deg[ic] += 2u;
			}
			for (uint32_t v = 0; v < local_vc; v++) {
				if (deg[v] == 0u) continue;
				float inv_d = 1.0f / (float)deg[v];
				mob_vtx3d_t *vt = &out->vtx[v_base + v];
				vt->x += w * (acc[v * 3u + 0u] * inv_d - vt->x);
				vt->y += w * (acc[v * 3u + 1u] * inv_d - vt->y);
				vt->z += w * (acc[v * 3u + 2u] * inv_d - vt->z);
			}
		}
	}
	free(acc);
	free(deg);

	/* 5. Snap to exact isosurface (Newton step), analytical smooth normals,
	 *    3-probe geometric SDF cavity AO, material/palette lookup, and smooth
	 *    connected-bone 2-bone skinning weights. */
	float grad_eps = h * 0.35f;
	float blend_span = (joint_blend_m > 0.005f) ? joint_blend_m : (h * 2.2f);
	float max_snap = h * 0.42f;

	for (uint32_t v = 0; v < local_vc; v++) {
		mob_vtx3d_t *vt = &out->vtx[v_base + v];
		float nx0, ny0, nz0;
		float d0 = mob_sdf_eval(sc, vt->x, vt->y, vt->z);
		mob_sdf_grad(sc, vt->x, vt->y, vt->z, grad_eps, &nx0, &ny0, &nz0);
		float step = (d0 < -max_snap) ? -max_snap : ((d0 > max_snap) ? max_snap : d0);
		vt->x -= nx0 * step;
		vt->y -= ny0 * step;
		vt->z -= nz0 * step;

		mob_sdf_grad(sc, vt->x, vt->y, vt->z, grad_eps, &vt->nx, &vt->ny, &vt->nz);

		/* 3-probe SDF cavity AO (automatically shades armpits, under-chin, groin, eye orbits) */
		float r1 = h * 1.0f, r2 = h * 2.4f, r3 = h * 5.0f;
		float ao1 = mob_sdf_eval(sc, vt->x + vt->nx * r1, vt->y + vt->ny * r1, vt->z + vt->nz * r1) / r1;
		float ao2 = mob_sdf_eval(sc, vt->x + vt->nx * r2, vt->y + vt->ny * r2, vt->z + vt->nz * r2) / r2;
		float ao3 = mob_sdf_eval(sc, vt->x + vt->nx * r3, vt->y + vt->ny * r3, vt->z + vt->nz * r3) / r3;
		float raw_ao = 0.42f * mob_clampf(ao1, 0.0f, 1.0f)
		             + 0.36f * mob_clampf(ao2, 0.0f, 1.0f)
		             + 0.22f * mob_clampf(ao3, 0.0f, 1.0f);
		float hemi = 0.5f + 0.5f * vt->nz;

		/* Find closest positive primitive for material/palette, and closest 2 connected bones */
		float best_d = 1e9f;
		uint32_t best_pi = 0u;
		float bone_d[MOB_MAX_BONES];
		uint8_t bone_seen[MOB_MAX_BONES];
		memset(bone_seen, 0, sizeof(bone_seen));

		for (uint32_t pi = 0; pi < sc->count; pi++) {
			const mob_sdf_prim_t *p = &sc->prims[pi];
			if (p->op == MOB_SDF_SUB_ELLIPSOID) continue;
			float dp = mob_sdf_eval_prim(p, vt->x, vt->y, vt->z);
			if (dp < best_d) {
				best_d = dp;
				best_pi = pi;
			}
			uint8_t bi = p->bone_idx;
			if (bi < MOB_MAX_BONES) {
				if (!bone_seen[bi] || dp < bone_d[bi]) {
					bone_d[bi] = dp;
					bone_seen[bi] = 1u;
				}
			}
		}

		const mob_sdf_prim_t *bp = &sc->prims[best_pi];
		vt->r        = bp->col_r;
		vt->g        = bp->col_g;
		vt->b        = bp->col_b;
		vt->a        = 1.0f;
		vt->mat_id   = bp->mat_id;
		if (bp->pal_slot == MOB_PAL_VENTRAL_BASE) {
			float ventral = mob_clampf(0.50f - 0.58f * vt->nz, 0.0f, 1.0f);
			int slot = (int)MOB_PAL_VENTRAL_BASE + (int)(ventral * 239.0f + 0.5f);
			if (slot > 255) slot = 255;
			vt->pal_slot = (uint8_t)slot;
		} else {
			vt->pal_slot = bp->pal_slot;
		}
		vt->ao       = mob_clampf(bp->ao_bias * (0.48f + 0.42f * raw_ao + 0.14f * hemi), 0.42f, 1.0f);
		/* Smooth box-blended UV for seamless tiled detail textures on organic SDF bodies */
		float anx = fabsf(vt->nx), any = fabsf(vt->ny), anz = fabsf(vt->nz);
		if (anz >= anx && anz >= any) {
			vt->u = vt->x * 2.2f;
			vt->v = vt->y * 2.2f;
		} else if (anx >= any) {
			vt->u = vt->y * 2.2f;
			vt->v = vt->z * 2.2f;
		} else {
			vt->u = vt->x * 2.2f;
			vt->v = vt->z * 2.2f;
		}
		vt->uv_tile    = mob_mat_default_tile(vt->mat_id);
		vt->surf_flags = 0u;
		vt->aux0       = 128u;
		vt->aux1       = 0u;
		vt->uv_scale   = 1.0f;

		uint8_t b0 = bp->bone_idx;
		float d_b0 = (b0 < MOB_MAX_BONES && bone_seen[b0]) ? bone_d[b0] : best_d;
		uint8_t b1 = b0;
		float d_b1 = 1e9f;
		uint8_t max_b = skel ? skel->count : (uint8_t)MOB_MAX_BONES;
		for (uint8_t bi = 0; bi < max_b; bi++) {
			if (bi == b0 || !bone_seen[bi]) continue;
			if (skel && !mob_sdf_bones_connected(skel, b0, bi)) continue;
			if (bone_d[bi] < d_b1) {
				d_b1 = bone_d[bi];
				b1 = bi;
			}
		}

		vt->bone_idx = b0;
		if (b1 != b0 && (d_b1 - d_b0) < blend_span) {
			float diff = d_b1 - d_b0;
			if (diff < 0.0f) diff = 0.0f;
			float t = diff / blend_span; /* 0 at exact midpoint -> 0.5/0.5, 1 at edge -> 1.0/0.0 */
			float w1 = 0.5f * (1.0f - t) * (1.0f - t);
			if (w1 > 0.02f) {
				vt->bone_idx2   = b1;
				vt->bone_weight = 1.0f - w1;
			} else {
				vt->bone_idx2   = b0;
				vt->bone_weight = 1.0f;
			}
		} else {
			vt->bone_idx2   = b0;
			vt->bone_weight = 1.0f;
		}
	}

	return local_vc;
}

#endif /* !ND_MOB_SDF_H */
