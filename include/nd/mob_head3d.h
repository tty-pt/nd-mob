/* mob_head3d.h — Pure-C parametric sculpted humanoid head generator.
 *
 * Generates a watertight, outward-wound CCW humanoid head with WoW-style
 * facial trait morphing (creature_face_genes_t) and continuous baby -> elder
 * craniofacial aging:
 *   - 32x24 sculpted cranial/facial manifold (cranium, temples, brow ridge,
 *     recessed orbital sockets + eyelid rims, cheekbones, sculpted nose with
 *     bridge/tip/alar wings/nostril creases, philtrum, sculpted lips + mouth
 *     crease, mandible/jawline, chin, baby cheek fullness <-> elder gauntness)
 *   - Sculpted left & right contoured ears with ear_point morph (human -> elf/orc)
 *   - Polar 3-zone glossy eyeballs (shaded sclera, DNA eye_color iris + limbal
 *     ring, jet-black pupil) seated inside carved orbital sockets
 *   - Sculpted hair-material eyebrows (normal / thick / arched / furrowed)
 *
 * Coordinate convention (meters): +X right, +Y forward (face), +Z up (crown).
 * Designed to be included after mob_vtx3d_t / mob_mesh3d_t / mob_clampf.
 */

#ifndef ND_MOB_HEAD3D_H
#define ND_MOB_HEAD3D_H

#include <math.h>
#include <stdint.h>

static inline float
mob_head_gauss2(float dx, float dz, float sx, float sz)
{
	float ux = dx / sx;
	float uz = dz / sz;
	return expf(-0.5f * (ux * ux + uz * uz));
}

static inline float
mob_head_smoothstep(float e0, float e1, float x)
{
	float t = mob_clampf((x - e0) / (e1 - e0), 0.0f, 1.0f);
	return t * t * (3.0f - 2.0f * t);
}

/* Recompute smooth area-weighted outward normals over a vertex/index sub-range. */
static inline void
mob_head_recompute_normals(mob_mesh3d_t *m, uint32_t v_start, uint32_t v_end,
                           uint32_t i_start, uint32_t i_end)
{
	for (uint32_t v = v_start; v < v_end; v++) {
		m->vtx[v].nx = 0.0f;
		m->vtx[v].ny = 0.0f;
		m->vtx[v].nz = 0.0f;
	}
	for (uint32_t i = i_start; i + 2u < i_end; i += 3u) {
		uint32_t i0 = m->idx[i + 0u];
		uint32_t i1 = m->idx[i + 1u];
		uint32_t i2 = m->idx[i + 2u];
		const mob_vtx3d_t *a = &m->vtx[i0];
		const mob_vtx3d_t *b = &m->vtx[i1];
		const mob_vtx3d_t *c = &m->vtx[i2];
		float e1x = b->x - a->x, e1y = b->y - a->y, e1z = b->z - a->z;
		float e2x = c->x - a->x, e2y = c->y - a->y, e2z = c->z - a->z;
		float nx = e1y * e2z - e1z * e2y;
		float ny = e1z * e2x - e1x * e2z;
		float nz = e1x * e2y - e1y * e2x;
		m->vtx[i0].nx += nx; m->vtx[i0].ny += ny; m->vtx[i0].nz += nz;
		m->vtx[i1].nx += nx; m->vtx[i1].ny += ny; m->vtx[i1].nz += nz;
		m->vtx[i2].nx += nx; m->vtx[i2].ny += ny; m->vtx[i2].nz += nz;
	}
	for (uint32_t v = v_start; v < v_end; v++) {
		float nx = m->vtx[v].nx, ny = m->vtx[v].ny, nz = m->vtx[v].nz;
		float len = sqrtf(nx * nx + ny * ny + nz * nz);
		if (len > 1e-8f) {
			m->vtx[v].nx = nx / len;
			m->vtx[v].ny = ny / len;
			m->vtx[v].nz = nz / len;
		} else {
			m->vtx[v].nx = 0.0f;
			m->vtx[v].ny = 1.0f;
			m->vtx[v].nz = 0.0f;
		}
	}
}

/* Emit a closed, outward-wound CCW polar sphere whose north pole points along +Y
 * (forward gaze axis), painted into 3 anatomical zones:
 *   - Pupil (jet black glossy center)
 *   - Iris (DNA eye_color with radial fiber variation + darker outer limbal ring)
 *   - Sclera (warm off-white with subtle orbital shading toward the corners) */
static inline void
mob_emit_polar_eye(mob_mesh3d_t *m, float cx, float cy, float cz, float rad,
                   uint32_t eye_color, uint8_t bone_idx, float yaw_out)
{
	if (rad <= 0.0005f) return;
	const uint32_t nu = 12u;
	const uint32_t nv = 8u; /* interior latitude rings */
	uint32_t need_v = 2u + nu * nv;
	uint32_t need_i = (nu * 2u + nu * (nv - 1u) * 2u) * 3u;
	if (m->vtx_count + need_v > m->max_vtx || m->idx_count + need_i > m->max_idx)
		return;

	float ir, ig, ib, ia;
	mob_rgba_u32(eye_color ? eye_color : 0x4A6B82FFu, &ir, &ig, &ib, &ia);
	(void)ia;

	float cyaw = cosf(yaw_out);
	float syaw = sinf(yaw_out);

	uint32_t v_base = m->vtx_count;
	/* Pole 0: rear (-Y local), Pole 1: front pupil (+Y local) */
	uint32_t sp = v_base;
	uint32_t np = v_base + 1u;

	/* Helper orientation: local +Y rotated slightly outward around Z by yaw_out. */
	{
		float lx = 0.0f, ly = -rad, lz = 0.0f;
		float wx = cyaw * lx - syaw * ly;
		float wy = syaw * lx + cyaw * ly;
		float nx = -syaw * (-1.0f), ny = cyaw * (-1.0f);
		m->vtx[sp] = (mob_vtx3d_t){
			cx + wx, cy + wy, cz + lz,
			nx, ny, 0.0f,
			0.62f, 0.60f, 0.58f, 1.0f, 0.58f,
			bone_idx, bone_idx, MOB_MAT_GLOSS, MOB_PAL_BAKED, 1.0f,
			0.5f, 0.96f, MOB_TILE_EYE, 0u, 128u, 0u, 1.0f
		};
		lx = 0.0f; ly = rad; lz = 0.0f;
		wx = cyaw * lx - syaw * ly;
		wy = syaw * lx + cyaw * ly;
		m->vtx[np] = (mob_vtx3d_t){
			cx + wx, cy + wy, cz + lz,
			-syaw, cyaw, 0.0f,
			0.02f, 0.02f, 0.03f, 1.0f, 1.0f,
			bone_idx, bone_idx, MOB_MAT_GLOSS, MOB_PAL_BAKED, 1.0f,
			0.5f, 0.5f, MOB_TILE_EYE, 0u, 128u, 0u, 1.0f
		};
	}

	/* Latitude angles from rear (-pi/2) to front (+pi/2), clustered densely near the iris/pupil. */
	static const float k_phi[8] = {
		-1.10f, -0.45f, 0.15f, 0.62f, 0.90f, 1.08f, 1.24f, 1.38f
	};
	for (uint32_t iv = 0; iv < nv; iv++) {
		float phi = k_phi[iv];
		float cphi = cosf(phi);
		float sphi = sinf(phi); /* +1 at front pupil, -1 at rear */
		/* Angular distance from pupil center (+Y): 0 at pupil -> pi at rear */
		float ang_pupil = 1.5707963f - phi;
		/* Map iris [0..0.64 rad] onto tile radius [0..0.30], sclera onto [0.30..0.46] */
		float uv_r = 0.46f * mob_clampf(ang_pupil / 1.05f, 0.0f, 1.0f);
		for (uint32_t iu = 0; iu < nu; iu++) {
			float th = (float)iu * (6.28318530718f / (float)nu);
			/* Local basis: +Y is pole axis; X = sin(th)*cphi, Z = cos(th)*cphi */
			float dx = sinf(th) * cphi;
			float dy = sphi;
			float dz = cosf(th) * cphi;

			/* Slight corneal dome bulge over iris/pupil */
			float bulge = (sphi > 0.78f) ? (1.0f + 0.05f * (sphi - 0.78f) / 0.22f) : 1.0f;
			float lx = dx * rad * bulge;
			float ly = dy * rad * bulge;
			float lz = dz * rad * bulge;

			float wx = cyaw * lx - syaw * ly;
			float wy = syaw * lx + cyaw * ly;
			float wnx = cyaw * dx - syaw * dy;
			float wny = syaw * dx + cyaw * dy;

			float cr, cg, cb, ao;
			if (sphi > 0.955f) {
				/* Jet-black pupil */
				cr = 0.025f; cg = 0.025f; cb = 0.035f; ao = 1.0f;
			} else if (sphi > 0.80f) {
				/* Iris base tinted by DNA eye_color; Tile 2 supplies radial crypt fibers & limbal ring */
				float u_iris = (sphi - 0.80f) / 0.155f;
				float limbus = mob_head_smoothstep(0.0f, 0.28f, u_iris);
				float inner = mob_head_smoothstep(0.65f, 1.0f, u_iris);
				cr = mob_clampf(ir * (0.72f + 0.28f * limbus) + 0.06f * inner, 0.02f, 0.98f);
				cg = mob_clampf(ig * (0.72f + 0.28f * limbus) + 0.04f * inner, 0.02f, 0.98f);
				cb = mob_clampf(ib * (0.72f + 0.28f * limbus), 0.02f, 0.98f);
				ao = 0.94f + 0.06f * limbus;
			} else {
				/* Sclera: natural off-white, shaded gently under upper eyelid and toward back */
				float lid_sh = 1.0f - 0.18f * mob_clampf(dz, 0.0f, 1.0f);
				float depth_sh = 0.72f + 0.28f * mob_clampf((sphi + 0.5f) / 1.3f, 0.0f, 1.0f);
				float s = lid_sh * depth_sh;
				cr = 0.94f * s;
				cg = 0.91f * s;
				cb = 0.88f * s;
				ao = 0.72f + 0.24f * depth_sh;
			}

			float eu = 0.5f + sinf(th) * uv_r;
			float ev = 0.5f - cosf(th) * uv_r;
			uint32_t vi = v_base + 2u + iv * nu + iu;
			m->vtx[vi] = (mob_vtx3d_t){
				cx + wx, cy + wy, cz + lz,
				wnx, wny, dz,
				cr, cg, cb, 1.0f, ao,
				bone_idx, bone_idx, MOB_MAT_GLOSS, MOB_PAL_BAKED, 1.0f,
				eu, ev, MOB_TILE_EYE, 0u, 128u, 0u, 1.0f
			};
		}
	}
	m->vtx_count = v_base + need_v;

	/* Winding check for local (+X=sin(th)*cphi, +Y=sphi, +Z=cos(th)*cphi):
	 * At th=0, phi=0: p=(0,0,1), dP/dth=(1,0,0), dP/dphi=(0,1,0).
	 * dP/dth x dP/dphi = (0,0,1) = +outward!
	 * So quad (a, b, c) and (b, d, c) with b=iu+1, c=iv+1 are OUTWARD CCW! */
	uint32_t i_start = m->idx_count;
	for (uint32_t iu = 0; iu < nu; iu++) {
		uint32_t iu1 = (iu + 1u) % nu;
		/* South cap (rear): (sp, r0[iu1], r0[iu]) -> outward -Y */
		uint32_t r0a = v_base + 2u + iu;
		uint32_t r0b = v_base + 2u + iu1;
		m->idx[m->idx_count++] = (uint16_t)sp;
		m->idx[m->idx_count++] = (uint16_t)r0b;
		m->idx[m->idx_count++] = (uint16_t)r0a;

		/* North cap (pupil): (np, rn[iu], rn[iu1]) -> outward +Y */
		uint32_t rna = v_base + 2u + (nv - 1u) * nu + iu;
		uint32_t rnb = v_base + 2u + (nv - 1u) * nu + iu1;
		m->idx[m->idx_count++] = (uint16_t)np;
		m->idx[m->idx_count++] = (uint16_t)rna;
		m->idx[m->idx_count++] = (uint16_t)rnb;
	}
	for (uint32_t iv = 0; iv + 1u < nv; iv++) {
		for (uint32_t iu = 0; iu < nu; iu++) {
			uint32_t iu1 = (iu + 1u) % nu;
			uint32_t a = v_base + 2u + iv * nu + iu;
			uint32_t b = v_base + 2u + iv * nu + iu1;
			uint32_t c = v_base + 2u + (iv + 1u) * nu + iu;
			uint32_t d = v_base + 2u + (iv + 1u) * nu + iu1;
			m->idx[m->idx_count++] = (uint16_t)a;
			m->idx[m->idx_count++] = (uint16_t)b;
			m->idx[m->idx_count++] = (uint16_t)c;
			m->idx[m->idx_count++] = (uint16_t)b;
			m->idx[m->idx_count++] = (uint16_t)d;
			m->idx[m->idx_count++] = (uint16_t)c;
		}
	}
	(void)i_start;
}

/* Emit a non-human creature eye with full-cornea animal iris (no exposed human white
 * sclera ring) and watertight upper/lower palpebral eyelid folds so eyes sit recessed
 * under orbital skin rather than protruding as bare spheres. */
static inline void
mob_emit_animal_eye(mob_mesh3d_t *m, float cx, float cy, float cz, float rad,
                    uint32_t eye_rgba, uint8_t bone_idx, float yaw_out,
                    uint8_t lid_mat, uint8_t lid_pal)
{
	const uint32_t nu = 12u;
	const uint32_t nv = 7u;
	uint32_t need_v = 2u + nu * nv;
	uint32_t need_i = (nu * 2u + nu * (nv - 1u) * 2u) * 3u;
	if (m->vtx_count + need_v > m->max_vtx || m->idx_count + need_i > m->max_idx)
		return;

	float ir, ig, ib, ia;
	mob_rgba_u32(eye_rgba, &ir, &ig, &ib, &ia);
	(void)ia;

	float cyaw = cosf(yaw_out);
	float syaw = sinf(yaw_out);
	uint32_t v_base = m->vtx_count;
	uint32_t sp = v_base;
	uint32_t np = v_base + 1u;

	{
		float wx = -syaw * (-rad), wy = cyaw * (-rad);
		m->vtx[sp] = (mob_vtx3d_t){
			cx + wx, cy + wy, cz,
			syaw, -cyaw, 0.0f,
			0.14f, 0.12f, 0.11f, 1.0f, 0.55f,
			bone_idx, bone_idx, MOB_MAT_GLOSS, MOB_PAL_BAKED, 1.0f,
			0.5f, 0.96f, MOB_TILE_EYE, 0u, 128u, 0u, 1.0f
		};
		wx = -syaw * rad; wy = cyaw * rad;
		m->vtx[np] = (mob_vtx3d_t){
			cx + wx, cy + wy, cz,
			-syaw, cyaw, 0.0f,
			0.02f, 0.02f, 0.03f, 1.0f, 1.0f,
			bone_idx, bone_idx, MOB_MAT_GLOSS, MOB_PAL_BAKED, 1.0f,
			0.5f, 0.5f, MOB_TILE_EYE, 0u, 128u, 0u, 1.0f
		};
	}

	static const float k_aphi[7] = {
		-0.95f, -0.25f, 0.32f, 0.68f, 0.96f, 1.18f, 1.38f
	};
	for (uint32_t iv = 0; iv < nv; iv++) {
		float phi = k_aphi[iv];
		float cphi = cosf(phi);
		float sphi = sinf(phi);
		float ang_pupil = 1.5707963f - phi;
		/* Animal cornea covers almost the entire palpebral opening: map [0..1.18 rad] onto iris [0..0.30] */
		float uv_r = 0.32f * mob_clampf(ang_pupil / 1.18f, 0.0f, 1.0f);
		for (uint32_t iu = 0; iu < nu; iu++) {
			float th = (float)iu * (6.28318530718f / (float)nu);
			float dx = sinf(th) * cphi;
			float dy = sphi;
			float dz = cosf(th) * cphi;
			float bulge = (sphi > 0.55f) ? (1.0f + 0.05f * (sphi - 0.55f) / 0.45f) : 1.0f;
			float lx = dx * rad * bulge, ly = dy * rad * bulge, lz = dz * rad * bulge;
			float wx = cyaw * lx - syaw * ly;
			float wy = syaw * lx + cyaw * ly;
			float wnx = cyaw * dx - syaw * dy;
			float wny = syaw * dx + cyaw * dy;

			float cr, cg, cb, ao;
			if (sphi > 0.91f) {
				cr = 0.02f; cg = 0.02f; cb = 0.03f; ao = 1.0f;
			} else if (sphi > 0.36f) {
				float u_iris = (sphi - 0.36f) / 0.55f;
				float limbus = mob_head_smoothstep(0.0f, 0.32f, u_iris);
				cr = mob_clampf(ir * (0.42f + 0.58f * limbus), 0.02f, 0.96f);
				cg = mob_clampf(ig * (0.42f + 0.58f * limbus), 0.02f, 0.96f);
				cb = mob_clampf(ib * (0.42f + 0.58f * limbus), 0.02f, 0.96f);
				ao = 0.84f + 0.16f * limbus;
			} else {
				/* Dark pigmented animal palpebral sclera — never bright white */
				cr = 0.16f; cg = 0.13f; cb = 0.12f; ao = 0.62f;
			}
			uint32_t vi = v_base + 2u + iv * nu + iu;
			m->vtx[vi] = (mob_vtx3d_t){
				cx + wx, cy + wy, cz + lz,
				wnx, wny, dz,
				cr, cg, cb, 1.0f, ao,
				bone_idx, bone_idx, MOB_MAT_GLOSS, MOB_PAL_BAKED, 1.0f,
				0.5f + sinf(th) * uv_r, 0.5f - cosf(th) * uv_r,
				MOB_TILE_EYE, 0u, 128u, 0u, 1.0f
			};
		}
	}
	m->vtx_count = v_base + need_v;

	for (uint32_t iu = 0; iu < nu; iu++) {
		uint32_t iu1 = (iu + 1u) % nu;
		m->idx[m->idx_count++] = (uint16_t)sp;
		m->idx[m->idx_count++] = (uint16_t)(v_base + 2u + iu1);
		m->idx[m->idx_count++] = (uint16_t)(v_base + 2u + iu);
		m->idx[m->idx_count++] = (uint16_t)np;
		m->idx[m->idx_count++] = (uint16_t)(v_base + 2u + (nv - 1u) * nu + iu);
		m->idx[m->idx_count++] = (uint16_t)(v_base + 2u + (nv - 1u) * nu + iu1);
	}
	for (uint32_t iv = 0; iv + 1u < nv; iv++) {
		for (uint32_t iu = 0; iu < nu; iu++) {
			uint32_t iu1 = (iu + 1u) % nu;
			uint32_t a = v_base + 2u + iv * nu + iu;
			uint32_t b = v_base + 2u + iv * nu + iu1;
			uint32_t c = v_base + 2u + (iv + 1u) * nu + iu;
			uint32_t d = v_base + 2u + (iv + 1u) * nu + iu1;
			m->idx[m->idx_count++] = (uint16_t)a;
			m->idx[m->idx_count++] = (uint16_t)b;
			m->idx[m->idx_count++] = (uint16_t)c;
			m->idx[m->idx_count++] = (uint16_t)b;
			m->idx[m->idx_count++] = (uint16_t)d;
			m->idx[m->idx_count++] = (uint16_t)c;
		}
	}

	/* Sculpted upper & lower palpebral eyelid arches (closed 5-seg x 6-ring tubes) */
	for (int lid = 0; lid < 2; lid++) {
		const uint32_t lsegs = 5u, lring = 6u;
		uint32_t lv_need = 2u + lsegs * lring;
		uint32_t li_need = (lring * 2u + (lsegs - 1u) * lring * 2u) * 3u;
		if (m->vtx_count + lv_need > m->max_vtx || m->idx_count + li_need > m->max_idx)
			break;
		float z_sign = (lid == 0) ? 1.0f : -1.0f;
		float lid_r  = rad * ((lid == 0) ? 0.34f : 0.24f);
		uint32_t lb  = m->vtx_count;
		uint32_t li0 = m->idx_count;
		uint8_t ltile = (lid_mat == MOB_MAT_WOOL) ? MOB_TILE_WOOL : MOB_TILE_COAT;

		float c0x = 0.0f, c0y = 0.0f, c0z = 0.0f;
		float c1x = 0.0f, c1y = 0.0f, c1z = 0.0f;
		for (uint32_t s = 0; s < lsegs; s++) {
			float u = (float)s / (float)(lsegs - 1u);
			float ang = (u - 0.5f) * 2.15f; /* sweeps from posterior canthus to anterior canthus */
			float lx = sinf(ang) * rad * 0.96f;
			float ly = cosf(ang) * rad * 0.88f;
			float lz = z_sign * rad * ((lid == 0 ? 0.64f : 0.62f) * cosf(ang * 0.72f));
			float wx = cx + cyaw * lx - syaw * ly;
			float wy = cy + syaw * lx + cyaw * ly;
			float wz = cz + lz;
			float taper = 0.55f + 0.45f * sinf(u * 3.1415926f);
			float tx = cosf(ang), ty = -sinf(ang);
			float wtx = cyaw * tx - syaw * ty;
			float wty = syaw * tx + cyaw * ty;
			if (s == 0u) {
				c0x = wx - wtx * lid_r * 0.35f;
				c0y = wy - wty * lid_r * 0.35f;
				c0z = wz;
			}
			if (s + 1u == lsegs) {
				c1x = wx + wtx * lid_r * 0.35f;
				c1y = wy + wty * lid_r * 0.35f;
				c1z = wz;
			}
			/* Basis perpendicular to tangent in XY + Z */
			float ux = -wty, uy = wtx;
			for (uint32_t k = 0; k < lring; k++) {
				float th = (float)k * (6.28318530718f / (float)lring);
				float cs = cosf(th), sn = sinf(th);
				float px = wx + ux * (cs * lid_r * taper);
				float py = wy + uy * (cs * lid_r * taper);
				float pz = wz + sn * lid_r * 0.82f * taper;
				float shade = (cs > 0.0f && sn * z_sign < 0.0f) ? 0.72f : 0.94f;
				m->vtx[lb + 2u + s * lring + k] = (mob_vtx3d_t){
					px, py, pz,
					0.0f, 0.0f, 1.0f,
					shade, shade * 0.98f, shade * 0.97f, 1.0f, 0.80f,
					bone_idx, bone_idx, lid_mat, lid_pal, 1.0f,
					u, (float)k / (float)lring, ltile, 0u, 128u, 0u, 1.0f
				};
			}
		}
		m->vtx[lb] = (mob_vtx3d_t){
			c0x, c0y, c0z, 0.0f, -1.0f, 0.0f,
			0.86f, 0.84f, 0.83f, 1.0f, 0.74f,
			bone_idx, bone_idx, lid_mat, lid_pal, 1.0f,
			0.0f, 0.5f, ltile, 0u, 128u, 0u, 1.0f
		};
		m->vtx[lb + 1u] = (mob_vtx3d_t){
			c1x, c1y, c1z, 0.0f, 1.0f, 0.0f,
			0.86f, 0.84f, 0.83f, 1.0f, 0.74f,
			bone_idx, bone_idx, lid_mat, lid_pal, 1.0f,
			1.0f, 0.5f, ltile, 0u, 128u, 0u, 1.0f
		};
		m->vtx_count = lb + lv_need;

		/* Check tangent T x U x Z: T=(wtx, wty, 0), U=(-wty, wtx, 0), V=(0,0,1).
		 * dP/dk at th=0 is (0,0,+1)=+V; dP/ds is +T. (+V) x (+T) = (-wty, wtx, 0) = +U (outward)!
		 * Wait: (a, b, c) has edges (b-a)=+dP/dk=+V and (c-a)=+dP/ds=+T -> (b-a)x(c-a) = +V x +T = +U! */
		for (uint32_t k = 0; k < lring; k++) {
			uint32_t k1 = (k + 1u) % lring;
			m->idx[m->idx_count++] = (uint16_t)lb;
			m->idx[m->idx_count++] = (uint16_t)(lb + 2u + k1);
			m->idx[m->idx_count++] = (uint16_t)(lb + 2u + k);
			m->idx[m->idx_count++] = (uint16_t)(lb + 1u);
			m->idx[m->idx_count++] = (uint16_t)(lb + 2u + (lsegs - 1u) * lring + k);
			m->idx[m->idx_count++] = (uint16_t)(lb + 2u + (lsegs - 1u) * lring + k1);
		}
		for (uint32_t s = 0; s + 1u < lsegs; s++) {
			for (uint32_t k = 0; k < lring; k++) {
				uint32_t k1 = (k + 1u) % lring;
				uint32_t a = lb + 2u + s * lring + k;
				uint32_t b = lb + 2u + s * lring + k1;
				uint32_t c = lb + 2u + (s + 1u) * lring + k;
				uint32_t d = lb + 2u + (s + 1u) * lring + k1;
				m->idx[m->idx_count++] = (uint16_t)a;
				m->idx[m->idx_count++] = (uint16_t)b;
				m->idx[m->idx_count++] = (uint16_t)c;
				m->idx[m->idx_count++] = (uint16_t)b;
				m->idx[m->idx_count++] = (uint16_t)d;
				m->idx[m->idx_count++] = (uint16_t)c;
			}
		}
		mob_head_recompute_normals(m, lb, m->vtx_count, li0, m->idx_count);
	}
}


/* Emit a sculpted humanoid ear (watertight closed deformed sphere) with optional
 * elf/orc ear_point morph [0..1] and subtle concha cavity darkening. */
static inline void
mob_emit_human_ear(mob_mesh3d_t *m, float hx, float hy, float hz, float R,
                   float side, float ear_point, float age, uint8_t bone_idx)
{
	const uint32_t nu = 10u;
	const uint32_t nv = 6u;
	uint32_t need_v = 2u + nu * nv;
	uint32_t need_i = (nu * 2u + nu * (nv - 1u) * 2u) * 3u;
	if (m->vtx_count + need_v > m->max_vtx || m->idx_count + need_i > m->max_idx)
		return;

	float pt = mob_clampf(ear_point, 0.0f, 1.0f);
	float elder = mob_head_smoothstep(0.62f, 1.0f, age);
	/* Ear sits tucked snugly against slimmer cranial temporal bone at eye/nose level */
	float ex = hx + side * R * 0.78f;
	float ey = hy - R * 0.08f;
	float ez = hz - R * 0.03f;

	float ear_t = R * 0.086f;                         /* slim anatomical pinna thickness (X) */
	float ear_w = R * (0.17f + 0.10f * pt);           /* front-back width (Y) */
	float ear_h = R * (0.28f + 0.05f * elder + 0.08f * pt); /* height (Z) */

	uint32_t v_base = m->vtx_count;
	uint32_t i_start = m->idx_count;
	uint32_t sp = v_base;
	uint32_t np = v_base + 1u;

	/* Place poles at bottom lobe (-Z) and top helix (+Z) */
	m->vtx[sp] = (mob_vtx3d_t){
		ex + side * ear_t * 0.12f, ey + ear_w * 0.10f, ez - ear_h * 0.90f,
		0.0f, 0.0f, -1.0f,
		0.98f, 0.90f, 0.88f, 1.0f, 0.74f,
		bone_idx, bone_idx, MOB_MAT_SKIN, MOB_PAL_PRIMARY, 1.0f,
		0.5f, 0.0f, MOB_TILE_SKIN, 0u, 128u, 0u, 1.0f
	};
	m->vtx[np] = (mob_vtx3d_t){
		ex + side * (ear_t * 0.30f + R * 0.28f * pt),
		ey - ear_w * (0.35f + 0.85f * pt),
		ez + ear_h * (0.95f + 0.55f * pt),
		0.0f, 0.0f, 1.0f,
		0.98f, 0.91f, 0.89f, 1.0f, 0.92f,
		bone_idx, bone_idx, MOB_MAT_SKIN, MOB_PAL_PRIMARY, 1.0f,
		0.5f, 1.0f, MOB_TILE_SKIN, 0u, 128u, 0u, 1.0f
	};

	for (uint32_t iv = 0; iv < nv; iv++) {
		float v = (float)(iv + 1u) / (float)(nv + 1u); /* 0..1 bottom->top */
		float phi = -1.5707963f + v * 3.1415926f;
		float cphi = cosf(phi);
		float sphi = sinf(phi);
		for (uint32_t iu = 0; iu < nu; iu++) {
			float th = (float)iu * (6.28318530718f / (float)nu);
			float sx = sinf(th) * cphi; /* +1 = outer (+side), -1 = inner */
			float sy = cosf(th) * cphi; /* +1 = front, -1 = back */
			float sz = sphi;

			/* Flare outer helix gently backward and pull top tip outward/upward for pointed ears */
			float out_flare = mob_clampf(-sy, 0.0f, 1.0f) * 0.28f + mob_clampf(sz, 0.0f, 1.0f) * 0.20f;
			float tip = mob_head_smoothstep(0.25f, 1.0f, sz) * pt;
			/* Deep concave concha hollow on the front-outer middle of the ear */
			float concha = mob_head_gauss2(sy - 0.14f, sz + 0.05f, 0.48f, 0.50f)
			             * mob_clampf(sx * side, 0.0f, 1.0f);
			/* Taper lower earlobe slightly narrower than upper helix */
			float lobe_w = 0.84f + 0.22f * mob_clampf(sz * 0.5f + 0.5f, 0.0f, 1.0f);

			float px = ex + sx * ear_t + side * (out_flare * ear_t * 0.95f + tip * R * 0.28f - concha * ear_t * 0.70f);
			float py = ey + sy * ear_w * lobe_w - tip * R * 0.32f - mob_clampf(sz, 0.0f, 1.0f) * ear_w * 0.20f;
			float pz = ez + sz * ear_h + tip * R * 0.22f;

			float ao = mob_clampf(0.90f - 0.44f * concha - 0.16f * mob_clampf(-sx * side, 0.0f, 1.0f),
			                      0.40f, 0.96f);
			/* Subtle warm cartilage blush */
			float cr = 1.00f;
			float cg = 0.92f - 0.05f * concha;
			float cb = 0.90f - 0.06f * concha;

			uint32_t vi = v_base + 2u + iv * nu + iu;
			m->vtx[vi] = (mob_vtx3d_t){
				px, py, pz,
				0.0f, 0.0f, 1.0f,
				cr, cg, cb, 1.0f, ao,
				bone_idx, bone_idx, MOB_MAT_SKIN, MOB_PAL_PRIMARY, 1.0f,
				(float)iu / (float)nu, v, MOB_TILE_SKIN, 0u, 128u, 0u, 1.0f
			};
		}
	}
	m->vtx_count = v_base + need_v;

	/* Standard (+X=sin(th)*cphi, +Y=cos(th)*cphi, +Z=sphi): outward CCW is (a, c, b) + (b, c, d). */
	for (uint32_t iu = 0; iu < nu; iu++) {
		uint32_t iu1 = (iu + 1u) % nu;
		uint32_t r0a = v_base + 2u + iu;
		uint32_t r0b = v_base + 2u + iu1;
		m->idx[m->idx_count++] = (uint16_t)sp;
		m->idx[m->idx_count++] = (uint16_t)r0a;
		m->idx[m->idx_count++] = (uint16_t)r0b;

		uint32_t rna = v_base + 2u + (nv - 1u) * nu + iu;
		uint32_t rnb = v_base + 2u + (nv - 1u) * nu + iu1;
		m->idx[m->idx_count++] = (uint16_t)np;
		m->idx[m->idx_count++] = (uint16_t)rnb;
		m->idx[m->idx_count++] = (uint16_t)rna;
	}
	for (uint32_t iv = 0; iv + 1u < nv; iv++) {
		for (uint32_t iu = 0; iu < nu; iu++) {
			uint32_t iu1 = (iu + 1u) % nu;
			uint32_t a = v_base + 2u + iv * nu + iu;
			uint32_t b = v_base + 2u + iv * nu + iu1;
			uint32_t c = v_base + 2u + (iv + 1u) * nu + iu;
			uint32_t d = v_base + 2u + (iv + 1u) * nu + iu1;
			m->idx[m->idx_count++] = (uint16_t)a;
			m->idx[m->idx_count++] = (uint16_t)c;
			m->idx[m->idx_count++] = (uint16_t)b;
			m->idx[m->idx_count++] = (uint16_t)b;
			m->idx[m->idx_count++] = (uint16_t)c;
			m->idx[m->idx_count++] = (uint16_t)d;
		}
	}
	mob_head_recompute_normals(m, v_base, m->vtx_count, i_start, m->idx_count);
}

/* Emit a sculpted eyebrow arch (closed hair-material ridge following the brow bone). */
static inline void
mob_emit_eyebrow(mob_mesh3d_t *m, float hx, float hy, float hz, float R,
                 float side, const creature_face_genes_t *fc, float age,
                 uint8_t bone_idx)
{
	/* Babies have very soft/subtle brows; adults/elders have fuller expressive brows. */
	float age_vis = mob_head_smoothstep(0.05f, 0.28f, age);
	if (age_vis <= 0.08f) return;

	const uint32_t segs = 6u; /* length segments from inner glabella to outer temple */
	const uint32_t ring = 6u; /* cross-section sides */
	uint32_t need_v = 2u + segs * ring;
	uint32_t need_i = (ring * 2u + (segs - 1u) * ring * 2u) * 3u;
	if (m->vtx_count + need_v > m->max_vtx || m->idx_count + need_i > m->max_idx)
		return;

	float thick_mul = (fc->brow_style == 1u) ? 1.32f
	                : ((fc->brow_style == 2u) ? 0.78f : 1.00f);
	float arch_lift = (fc->brow_style == 2u) ? 0.046f : 0.024f;
	float furrow    = (fc->brow_style == 3u) ? 0.040f : 0.0f;
	float a_cl      = mob_clampf(age, 0.0f, 1.0f);
	float adult_b   = mob_head_smoothstep(0.10f, 0.48f, a_cl);
	float elder_b   = mob_head_smoothstep(0.62f, 1.00f, a_cl);
	float brow_d    = mob_lerpf(0.12f, mob_clampf(fc->brow_depth, 0.0f, 1.0f), adult_b) + 0.12f * elder_b;
	float head_sx_b = 0.81f + 0.08f * (1.0f - adult_b);

	float pts[6][3];
	float rads[6];
	for (uint32_t s = 0; s < segs; s++) {
		float t = (float)s / (float)(segs - 1u); /* 0 = inner glabella, 1 = outer orbital rim */
		float u_x = 0.085f + 0.39f * t;          /* natural span from glabella across orbital rim */
		float x = side * R * u_x;
		/* Natural brow arch peaking around t=0.62 and gently descending to outer tail */
		float peak = sinf(powf(t, 0.72f) * 3.1415926f);
		float arch = peak * (arch_lift + 0.022f) - (1.0f - t) * furrow;
		float z = R * (0.194f + 0.026f * (fc->eye_tilt - 0.5f) * t - 0.024f * t * t + arch);
		float brow_ridge = (0.055f + 0.088f * brow_d) * expf(-0.5f * ((u_x - 0.24f) / 0.22f) * ((u_x - 0.24f) / 0.22f));
		float xn_b = u_x / head_sx_b;
		float skull_y = sqrtf(mob_clampf(1.0f - xn_b * xn_b - 0.045f, 0.20f, 1.0f)) * 0.96f;
		float y = R * (skull_y + brow_ridge - 0.036f - 0.028f * t * t);
		pts[s][0] = hx + x;
		pts[s][1] = hy + y;
		pts[s][2] = hz + z;
		/* Natural tapered brow profile: soft medial head, crisp slender lateral tail */
		float profile = 0.34f + 0.62f * sinf(0.28f + t * 2.35f) * (1.0f - 0.38f * t);
		rads[s] = R * 0.026f * thick_mul * age_vis * profile;
	}

	uint32_t v_base = m->vtx_count;
	uint32_t i_start = m->idx_count;
	uint32_t sp = v_base;
	uint32_t np = v_base + 1u;

	m->vtx[sp] = (mob_vtx3d_t){
		pts[0][0] - side * rads[0] * 0.6f, pts[0][1], pts[0][2],
		-side, 0.0f, 0.0f,
		0.88f, 0.88f, 0.88f, 1.0f, 0.78f,
		bone_idx, bone_idx, MOB_MAT_HAIR, MOB_PAL_SECONDARY, 1.0f,
		0.5f, 0.0f, MOB_TILE_HAIR_LOCK, MOB_SURF_ANISO_V, 128u, 0u, 1.0f
	};
	m->vtx[np] = (mob_vtx3d_t){
		pts[segs - 1u][0] + side * rads[segs - 1u] * 0.6f, pts[segs - 1u][1], pts[segs - 1u][2],
		side, 0.0f, 0.0f,
		0.88f, 0.88f, 0.88f, 1.0f, 0.82f,
		bone_idx, bone_idx, MOB_MAT_HAIR, MOB_PAL_SECONDARY, 1.0f,
		0.5f, 1.0f, MOB_TILE_HAIR_LOCK, MOB_SURF_ANISO_V, 128u, 0u, 1.0f
	};

	for (uint32_t s = 0; s < segs; s++) {
		uint32_t s0 = (s > 0u) ? (s - 1u) : 0u;
		uint32_t s1 = (s + 1u < segs) ? (s + 1u) : (segs - 1u);
		float tx = pts[s1][0] - pts[s0][0];
		float ty = pts[s1][1] - pts[s0][1];
		float tz = pts[s1][2] - pts[s0][2];
		float tl = sqrtf(tx * tx + ty * ty + tz * tz);
		if (tl > 1e-6f) { tx /= tl; ty /= tl; tz /= tl; }
		else { tx = side; ty = 0.0f; tz = 0.0f; }

		/* Build orthonormal frame (u, v) perpendicular to tangent T */
		/* u = normalize(T x +Z) */
		float ux = ty, uy = -tx, uz = 0.0f;
		float ul = sqrtf(ux * ux + uy * uy + uz * uz);
		if (ul > 1e-6f) { ux /= ul; uy /= ul; }
		else { ux = 0.0f; uy = 1.0f; uz = 0.0f; }
		/* v = T x u -> guaranteed right-handed (u, v, T): u x v = T */
		float vx = ty * uz - tz * uy;
		float vy = tz * ux - tx * uz;
		float vz = tx * uy - ty * ux;

		float r_fwd = rads[s] * 0.78f;
		float r_up  = rads[s] * 0.92f;
		for (uint32_t k = 0; k < ring; k++) {
			float ang = (float)k * (6.28318530718f / (float)ring);
			float ca = cosf(ang), sa = sinf(ang);
			float px = pts[s][0] + ux * (ca * r_fwd) + vx * (sa * r_up);
			float py = pts[s][1] + uy * (ca * r_fwd) + vy * (sa * r_up);
			float pz = pts[s][2] + uz * (ca * r_fwd) + vz * (sa * r_up);
			uint32_t vi = v_base + 2u + s * ring + k;
			m->vtx[vi] = (mob_vtx3d_t){
				px, py, pz,
				0.0f, 1.0f, 0.0f,
				0.90f, 0.90f, 0.90f, 1.0f, 0.84f,
				bone_idx, bone_idx, MOB_MAT_HAIR, MOB_PAL_SECONDARY, 1.0f,
				(float)k / (float)ring, (float)s / (float)(segs - 1u),
				MOB_TILE_HAIR_LOCK, MOB_SURF_ANISO_V, 128u, 0u, 1.0f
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

/* Helper: add a quad to the half-head cage reading per-vertex continuous UVs
 * so every topological vertex emits with a single unique (u, v) -> zero UV seam splits. */
static inline void
mob_head_add_quad(mob_sd_mesh_t *sd, const float *vu, const float *vv,
                  uint16_t v0, uint16_t v1, uint16_t v2, uint16_t v3,
                  const uint8_t cr[4], float ao_bias)
{
	float qu[4] = { vu[v0], vu[v1], vu[v2], vu[v3] };
	float qv[4] = { vv[v0], vv[v1], vv[v2], vv[v3] };
	mob_sd_add_quad(sd, v0, v1, v2, v3, qu, qv, cr,
	                MOB_MAT_SKIN, MOB_PAL_PRIMARY, MOB_TILE_FACE, 1.0f, ao_bias);
}

/* Helper: add a vertex to the half-head cage and record its canonical (u, v). */
static inline uint16_t
mob_head_add_vtx(mob_sd_mesh_t *sd, float *vu, float *vv, uint32_t uv_cap,
                 float x, float y, float z,
                 float u, float v,
                 float r, float g, float b,
                 uint8_t b0, uint8_t b1, float bw,
                 uint8_t surf_flags, uint8_t aux0)
{
	uint16_t idx = mob_sd_add_vtx_ex(sd, x, y, z, b0, b1, bw, r, g, b, surf_flags, aux0);
	if (idx < uv_cap) {
		vu[idx] = u;
		vv[idx] = v;
	}
	return idx;
}

/* Emit a complete Skyrim-grade concentric edge-loop humanoid head:
 *   - 100% quad half-head control cage (180 quads) with true concentric almond
 *     eyelid loops (orbital rim -> lid fold -> lash margin -> recessed socket)
 *     and concentric orbicularis oris lip loops (vermilion -> cushion -> slit)
 *   - Seamless X-mirror via mob_sd_mirror_x() -> 360 quads -> 1-pass Catmull-Clark
 *     subdivision (1,440 quads, 0 UV seam splits, strictly index-level watertight)
 *   - UV-locked facial loops matching MOB_TILE_FACE landmarks with <0.005 drift
 *   - Polar 3-zone glossy eyeballs seated cleanly inside carved eyelid pockets
 *   - Contoured ears (MOB_TILE_SKIN) + sculpted eyebrows (MOB_TILE_HAIR_LOCK) */
static inline void
mob_emit_biped_head(mob_mesh3d_t *m, float hx, float hy, float hz, float R,
                    const creature_face_genes_t *fc, float age,
                    uint8_t head_bone, uint8_t neck_bone)
{
	if (!m || R <= 0.005f) return;
	creature_face_genes_t def_fc = creature_face_default();
	if (!fc) fc = &def_fc;

	float a = mob_clampf(age, 0.0f, 1.0f);
	float baby  = 1.0f - mob_head_smoothstep(0.02f, 0.30f, a);
	float adult = mob_head_smoothstep(0.10f, 0.48f, a);
	float elder = mob_head_smoothstep(0.62f, 1.00f, a);

	/* Effective Skyrim facial trait sliders blended by ontogeny */
	float jaw_w   = mob_lerpf(0.30f, mob_clampf(fc->jaw_width,   0.0f, 1.0f), adult);
	float chin_p  = mob_lerpf(0.20f, mob_clampf(fc->chin_proj,   0.0f, 1.0f), adult);
	float cheek_h = mob_lerpf(0.25f, mob_clampf(fc->cheekbone,   0.0f, 1.0f), adult);
	float brow_d  = mob_lerpf(0.12f, mob_clampf(fc->brow_depth,  0.0f, 1.0f), adult) + 0.12f * elder;
	float nose_l  = mob_lerpf(0.16f, mob_clampf(fc->nose_length, 0.0f, 1.0f), adult) + 0.08f * elder;
	float nose_w  = mob_lerpf(0.42f, mob_clampf(fc->nose_width,  0.0f, 1.0f), adult) + 0.06f * elder;
	float nose_br = mob_lerpf(0.18f, mob_clampf(fc->nose_bridge, 0.0f, 1.0f), adult);
	float eye_sz  = mob_clampf(fc->eye_size,     0.0f, 1.0f) + 0.24f * baby - 0.08f * elder;
	float eye_tl  = mob_clampf(fc->eye_tilt,     0.0f, 1.0f);
	float lip_f   = mob_clampf(fc->lip_fullness, 0.0f, 1.0f) - 0.14f * elder;

	/* Cranial envelope (classic Loomis proportions: sculpted oval adult skull, rounder baby skull) */
	float head_sx = R * (0.81f + 0.08f * baby);
	float head_sy = R * (0.98f + 0.03f * baby);
	float head_sz = R * (1.16f - 0.10f * baby);

	/* Canonical eye center in head-local coordinates (Loomis midline rule, shared with polar eyes) */
	float eye_u_z  = 0.045f - 0.055f * baby;
	float eye_r    = R * (0.104f + 0.022f * eye_sz);
	float eye_cx   = R * 0.282f;
	float eye_cy   = R * 0.774f;
	float eye_cz   = eye_u_z * head_sz;
	float tilt_rad = (eye_tl - 0.5f) * 0.30f;
	float ctilt = cosf(tilt_rad), stilt = sinf(tilt_rad);

	/* Canonical nose & mouth Z landmarks in unit-sphere sz space */
	float nose_top_z = eye_u_z + 0.058f;
	float nose_tip_z = eye_u_z - (0.235f + 0.080f * nose_l);
	float mouth_z    = nose_tip_z - (0.162f - 0.026f * baby);
	float chin_z     = mouth_z - (0.232f + 0.028f * adult);

	/* Half-head structured quad grid: NC=10 cols (front midline -> back midline), NR=13 rows */
	enum { NC = 10, NR = 13, UV_CAP = 512 };
	/* Non-uniform azimuth angles (radians from +Y toward +X then -Y) aligned with facial planes */
	static const float k_az[NC + 1] = {
		0.000f, /* c=0: front midline */
		0.175f, /* c=1: philtrum ridge / nostril / inner nose */
		0.365f, /* c=2: mouth corner / alar crease / inner canthus */
		0.610f, /* c=3: eye center / mid-cheek */
		0.885f, /* c=4: outer canthus / zygomatic prominence */
		1.205f, /* c=5: temple / zygomatic arch / gonial jaw angle */
		1.580f, /* c=6: pre-auricular */
		1.960f, /* c=7: mastoid / behind ear */
		2.350f, /* c=8: lateral occiput */
		2.745f, /* c=9: posterior occiput */
		3.14159265f /* c=10: back midline */
	};
	/* Non-uniform latitude elevation sz in [-1..+1] aligned with anatomical horizontal loops */
	static const float k_sz[NR + 1] = {
		-0.915f, /* r=0: neck insertion / skull base */
		-0.775f, /* r=1: submental shelf / under-jaw */
		-0.595f, /* r=2: chin / mandibular ridge (mouth patch bottom) */
		-0.445f, /* r=3: lower mouth / lower cheek */
		-0.335f, /* r=4: mouth level / mid-cheek hollow */
		-0.220f, /* r=5: subnasale / philtrum top (mouth patch top) */
		-0.115f, /* r=6: nasal tip / cheekbone prominence */
		-0.025f, /* r=7: lower orbital rim / nasal bridge (eye patch bottom) */
		 0.068f, /* r=8: mid-eye / nasion / temple */
		 0.180f, /* r=9: upper orbital rim / brow ridge (eye patch top) */
		 0.365f, /* r=10: lower forehead / frontal boss */
		 0.585f, /* r=11: upper forehead / hairline */
		 0.785f, /* r=12: anterior parietal */
		 0.925f  /* r=13: crown ring */
	};

	mob_sd_mesh_t sd;
	mob_sd_init(&sd);
	if (mob_sd_reserve(&sd, 480u, 420u) != 0)
		return;

	float vu[UV_CAP];
	float vv[UV_CAP];
	memset(vu, 0, sizeof(vu));
	memset(vv, 0, sizeof(vv));

	uint16_t grid[NR + 1][NC + 1];

	/* 1. Populate half-head base grid vertices with sculpted Loomis/Asaro planes */
	for (int r = 0; r <= NR; r++) {
		/* Shift facial-band row elevations gently with baby/nose_l morphs */
		float sz = k_sz[r];
		if (r >= 2 && r <= 9) {
			/* Keep mouth/nose/eye rows cleanly aligned with ontogeny */
			if (r == 2) sz = mob_lerpf(sz, chin_z + 0.05f, 0.55f);
			else if (r == 3) sz = mob_lerpf(sz, mouth_z - 0.085f, 0.65f);
			else if (r == 4) sz = mob_lerpf(sz, mouth_z, 0.75f);
			else if (r == 5) sz = mob_lerpf(sz, nose_tip_z - 0.055f, 0.75f);
			else if (r == 6) sz = mob_lerpf(sz, nose_tip_z + 0.025f, 0.75f);
			else if (r == 7) sz = mob_lerpf(sz, eye_u_z - 0.095f, 0.65f);
			else if (r == 8) sz = mob_lerpf(sz, eye_u_z, 0.85f);
			else if (r == 9) sz = mob_lerpf(sz, eye_u_z + 0.135f, 0.65f);
		}
		float cphi = sqrtf(mob_clampf(1.0f - sz * sz, 0.0001f, 1.0f));

		for (int c = 0; c <= NC; c++) {
			float az = k_az[c];
			float sx = (c == 0 || c == NC) ? 0.0f : (sinf(az) * cphi);
			float sy = cosf(az) * cphi;
			float front = mob_head_smoothstep(-0.10f, 0.45f, sy);
			float face_mask = mob_head_smoothstep(0.15f, 0.62f, sy);

			/* Base cranial & mandibular envelope */
			float px = sx * head_sx;
			float py = sy * head_sy;
			float pz = sz * head_sz;

			/* Occiput fullness & clean nape taper into neck */
			if (sy < 0.0f) {
				float back = -sy;
				float occ = mob_head_gauss2(sx, sz - 0.14f, 0.72f, 0.55f);
				py -= R * 0.17f * occ * back;
				float nape = mob_head_smoothstep(-0.12f, -0.82f, sz) * back;
				px *= (1.0f - 0.36f * nape);
				py += R * 0.38f * nape;
			}

			/* Loomis/Asaro planar jaw & sculpted mandibular corner (firm jawline, balanced chin) */
			float lower = mob_head_smoothstep(0.06f, -0.78f, sz);
			float jaw_taper = (0.17f - 0.16f * (jaw_w - 0.5f)) * lower * front;
			px *= (1.0f - jaw_taper);
			float gonial = mob_head_gauss2(sx - 0.48f, sz + 0.44f, 0.23f, 0.21f) * front;
			px += R * (0.042f + 0.105f * jaw_w) * gonial;
			py -= R * 0.036f * gonial;
			/* Convex maxillary dental cylinder under nose/mouth so lips sit proud rather than recessed */
			float muzzle_cyl = mob_head_gauss2(sx, sz - (mouth_z + 0.03f), 0.26f, 0.17f) * face_mask;
			py += R * (0.046f + 0.020f * adult) * muzzle_cyl;
			/* Flatten lateral cheek plane so face reads with chiseled planes instead of round puffiness */
			py -= R * 0.046f * face_mask * mob_head_gauss2(sx - 0.36f, sz + 0.04f, 0.26f, 0.44f);

			/* Planar temple flattening above zygomatic arch (classic Loomis side plane) */
			float temple = mob_head_gauss2(sx - 0.70f, sz - 0.26f, 0.19f, 0.23f)
			             * mob_head_smoothstep(-0.15f, 0.45f, sy);
			px -= R * (0.058f + 0.045f * adult + 0.025f * elder) * temple;

			/* Forehead slope (more vertical/round for baby, noble angular slope for adult) */
			float forehead = mob_head_gauss2(sx, sz - 0.52f, 0.50f, 0.26f) * front;
			py += R * (0.055f * baby - 0.022f * adult) * forehead;

			/* Supraorbital brow ridge + glabella notch */
			float brow_z = eye_u_z + 0.155f;
			float brow_band = mob_head_gauss2(sx - 0.26f, sz - brow_z, 0.26f, 0.095f) * face_mask;
			float glabella  = mob_head_gauss2(sx, sz - (brow_z - 0.04f), 0.10f, 0.08f) * face_mask;
			py += R * (0.082f + 0.118f * brow_d) * brow_band;
			py -= R * 0.036f * glabella;

			/* Malar cheekbone prominence & clean buccal hollow vs baby roundness */
			float malar = mob_head_gauss2(sx - 0.47f, sz - (eye_u_z - 0.16f), 0.19f, 0.13f) * front;
			float cheek_boost = 0.028f + 0.078f * cheek_h;
			px += R * cheek_boost * 0.58f * malar;
			py += R * cheek_boost * 0.85f * malar;

			float sub_cheek = mob_head_gauss2(sx - 0.42f, sz + 0.32f, 0.20f, 0.16f) * front;
			float cheek_fat = 0.105f * baby - (0.050f * cheek_h + 0.044f * elder);
			px += R * cheek_fat * sub_cheek;
			py += R * (0.055f * baby - 0.034f * adult - 0.028f * elder) * sub_cheek;

			/* Sculpted Nordic Nose (straight noble dorsal bridge, steep sidewalls, refined tip & alar wings) */
			float nose_w_u = 0.068f + 0.042f * nose_w;
			float nose_t = mob_clampf((nose_top_z - sz) / (nose_top_z - nose_tip_z + 1e-4f), 0.0f, 1.0f);
			float nose_span = mob_head_smoothstep(nose_top_z + 0.07f, nose_top_z - 0.02f, sz)
			                * mob_head_smoothstep(nose_tip_z - 0.07f, nose_tip_z + 0.02f, sz);
			float hump = sinf(nose_t * 3.1415926f) * (nose_br - 0.42f) * 0.095f;
			float bridge_w = nose_w_u * (0.58f + 0.34f * nose_t);
			float nose_ridge = expf(-0.5f * (sx * sx) / (bridge_w * bridge_w)) * nose_span * face_mask;
			float nose_proj  = (0.096f + 0.155f * nose_t + hump) * (0.54f + 0.46f * adult);
			py += R * nose_proj * nose_ridge;

			/* Specific anatomical grid-point accents for crisp 3-plane sculpted nose (balanced bridge & tip) */
			if (c == 0 && r == 6) {
				/* Refined sculpted nasal tip (no pinched beak) */
				py += R * (0.084f + 0.040f * nose_l - 0.034f * baby);
				pz -= R * (0.008f + 0.012f * (nose_br - 0.40f));
			} else if (c == 1 && (r == 7 || r == 8)) {
				/* Narrow bony nasal sidewall crease beside dorsal bridge */
				px *= 0.56f;
				py += R * (0.036f + 0.028f * (nose_br - 0.35f));
			} else if (c == 1 && r == 6) {
				/* Natural alar wing fullness */
				px = px * 0.78f + R * (0.020f + 0.024f * nose_w);
				py += R * (0.056f + 0.028f * nose_w);
			} else if (c == 1 && r == 5) {
				/* Nostril recess under alar wing */
				px *= 0.84f;
				py -= R * 0.024f;
				pz += R * 0.014f;
			} else if (c == 0 && r == 5) {
				/* Columella / subnasale */
				py += R * 0.046f;
			} else if (c == 0 && r == 7) {
				/* Straight noble nasal bridge ridge */
				py += R * (0.094f + 0.054f * (nose_br - 0.35f));
			} else if (c == 0 && r == 8) {
				/* Subtle nasion notch between eyes */
				py -= R * 0.014f;
			}

			/* Sculpted Chin prominence (r=2, c=0..2) with firm mental tubercle breadth */
			float chin_ball = mob_head_gauss2(sx, sz - chin_z, 0.28f + 0.09f * jaw_w, 0.14f) * face_mask;
			py += R * (0.072f + 0.095f * chin_p) * chin_ball;
			pz -= R * (0.014f + 0.022f * chin_p) * chin_ball;
			if (r == 2 && c == 0) {
				/* Subtle mentolabial cleft separating lower lip from chin button */
				py -= R * (0.018f * adult);
			}
			if (r == 2 && c == 1) {
				/* Broad mental tubercle plane so chin reads grounded, not pointy */
				px += R * (0.042f + 0.028f * jaw_w);
				py += R * 0.028f;
			}
			if (r == 1 && c <= 4) {
				/* Clean recessed submental under-jaw shelf tapering smoothly into neck */
				px *= (0.94f + 0.04f * jaw_w);
				py -= R * 0.044f;
				pz += R * 0.024f;
			}
			if (r == 0 && c >= 1 && c <= 6) {
				/* Match skull-base neck insertion ring cleanly to sternocleidomastoid cylinder */
				px *= 0.98f;
				py *= 0.94f;
			}
			if (elder > 0.01f && r == 2 && c >= 2 && c <= 4) {
				/* Subtle elder jowl weight */
				pz -= R * 0.032f * elder;
				py += R * 0.014f * elder;
			}

			/* Subtle per-vertex facial warmth modulation (blush + shadow) */
			float blush = mob_clampf(malar * (0.24f + 0.42f * baby), 0.0f, 1.0f);
			float cr = 1.00f;
			float cg = 1.00f - 0.045f * blush;
			float cb = 1.00f - 0.055f * blush;
			if (c == 1 && r == 5) { cr = 0.78f; cg = 0.72f; cb = 0.70f; } /* nostril cavity */

			/* Canonical UV from UN-MORPHED base direction -> zero texture drift! */
			float bu_cphi = sqrtf(mob_clampf(1.0f - k_sz[r] * k_sz[r], 0.0001f, 1.0f));
			float bsx = (c == 0 || c == NC) ? 0.0f : (sinf(k_az[c]) * bu_cphi);
			float bsy = cosf(k_az[c]) * bu_cphi;
			float bsz = k_sz[r];
			float u_v, v_v;
			mob_head_dir_to_uv(bsx, bsy, bsz, &u_v, &v_v);
			if (c == 0 || c == NC) u_v = 0.5f;
			/* Lock nose tip and nostril directly to MOB_TILE_FACE landmarks */
			if (c == 0 && r == 6) { u_v = 0.500f; v_v = 0.558f; }
			else if (c == 1 && r == 5) { u_v = 0.519f; v_v = 0.568f; }
			else if (c == 0 && r == 5) { u_v = 0.500f; v_v = 0.576f; }

			/* Smooth skinning blend near skull base / neck */
			float neck_t = mob_head_smoothstep(-0.62f, -0.95f, sz);
			uint8_t b2 = (neck_t > 0.02f) ? neck_bone : head_bone;
			float bw = 1.0f - 0.45f * neck_t;

			if (c == 0 || c == NC) px = 0.0f;
			grid[r][c] = mob_head_add_vtx(&sd, vu, vv, UV_CAP,
			                              px, py, pz, u_v, v_v,
			                              cr, cg, cb,
			                              head_bone, b2, bw, 0u, 128u);
		}
	}

	/* 2. Emit base grid quads, skipping the Eye patch (c=2..3, r=7..8) and Mouth patch (c=0..1, r=2..4) */
	for (int r = 0; r < NR; r++) {
		for (int c = 0; c < NC; c++) {
			if (c >= 2 && c <= 3 && r >= 7 && r <= 8) continue; /* concentric eye patch */
			if (c >= 0 && c <= 1 && r >= 2 && r <= 4) continue; /* concentric mouth patch */
			uint8_t cr[4] = { 0u, 0u, 0u, 0u };
			/* Semi-sharp dorsal nose ridge & jawline definition */
			if (c == 0 && (r == 6 || r == 7)) cr[0] = 1u; /* edge (r,0)->(r+1,0) along nose bridge */
			if (r == 1 && c >= 2 && c <= 5)  cr[1] = 1u; /* subtle Asaro mandibular ridge at r=2 */
			float ao_b = (r == 0) ? 0.80f : ((r == 1 && c <= 3) ? 0.86f : 1.0f);
			mob_head_add_quad(&sd, vu, vv,
			                  grid[r][c], grid[r + 1][c], grid[r + 1][c + 1], grid[r][c + 1],
			                  cr, ao_b);
		}
	}

	/* 3. Close top crown (r=NR) and bottom skull base (r=0) with 8-quad seam-free caps */
	{
		uint16_t top_m[NC - 2]; /* NC-3 = 7 interior midline verts at indices 1..7 */
		uint16_t bot_m[NC - 2];
		for (int k = 1; k <= NC - 3; k++) {
			float t = (float)k / (float)(NC - 2); /* 0..1 front->back */
			float az_m = t * 3.14159265f;
			float my = cosf(az_m) * head_sy * 0.42f;
			float tz = head_sz * (1.01f - 0.03f * fabsf(t - 0.45f));
			float bz = -head_sz * 0.94f;
			float tu, tv, bu, bv;
			mob_head_dir_to_uv(0.0f, cosf(az_m) * 0.35f,  0.94f, &tu, &tv);
			mob_head_dir_to_uv(0.0f, cosf(az_m) * 0.35f, -0.94f, &bu, &bv);
			top_m[k] = mob_head_add_vtx(&sd, vu, vv, UV_CAP,
			                            0.0f, my - R * 0.06f, tz, 0.5f, tv,
			                            1.0f, 1.0f, 1.0f,
			                            head_bone, head_bone, 1.0f, 0u, 128u);
			bot_m[k] = mob_head_add_vtx(&sd, vu, vv, UV_CAP,
			                            0.0f, my - R * 0.04f, bz, 0.5f, bv,
			                            0.94f, 0.92f, 0.91f,
			                            head_bone, neck_bone, 0.55f, 0u, 128u);
		}
		static const uint8_t cr0[4] = { 0u, 0u, 0u, 0u };
		/* Top crown cap (outward +Z CCW): (b0,m1,b2,b1), (m[q],m[q+1],b[q+2],b[q+1]), (m7,b10,b9,b8) */
		mob_head_add_quad(&sd, vu, vv, grid[NR][0], top_m[1], grid[NR][2], grid[NR][1], cr0, 1.0f);
		for (int q = 1; q <= NC - 4; q++) {
			mob_head_add_quad(&sd, vu, vv, top_m[q], top_m[q + 1],
			                  grid[NR][q + 2], grid[NR][q + 1], cr0, 1.0f);
		}
		mob_head_add_quad(&sd, vu, vv, top_m[NC - 3], grid[NR][NC],
		                  grid[NR][NC - 1], grid[NR][NC - 2], cr0, 1.0f);

		/* Bottom skull cap (outward -Z CCW): (b0,b1,b2,m1), (m[q],b[q+1],b[q+2],m[q+1]), (m7,b8,b9,b10) */
		mob_head_add_quad(&sd, vu, vv, grid[0][0], grid[0][1], grid[0][2], bot_m[1], cr0, 0.72f);
		for (int q = 1; q <= NC - 4; q++) {
			mob_head_add_quad(&sd, vu, vv, bot_m[q], grid[0][q + 1],
			                  grid[0][q + 2], bot_m[q + 1], cr0, 0.72f);
		}
		mob_head_add_quad(&sd, vu, vv, bot_m[NC - 3], grid[0][NC - 2],
		                  grid[0][NC - 1], grid[0][NC], cr0, 0.72f);
	}

	/* 4. Concentric Almond Eyelid Loops replacing grid cells c=2..3, r=7..8
	 *    Perimeter loop order (matching surrounding grid edges):
	 *      0:(2,7) lo-in, 1:(3,7) lo-mid, 2:(4,7) lo-out, 3:(4,8) outer canthus,
	 *      4:(4,9) up-out, 5:(3,9) up-mid, 6:(2,9) up-in, 7:(2,8) inner canthus */
	{
		uint16_t e_r0[8] = {
			grid[7][2], grid[7][3], grid[7][4], grid[8][4],
			grid[9][4], grid[9][3], grid[9][2], grid[8][2]
		};
		/* Almond angular coordinates around the eye center (sx_dir, sz_dir) */
		static const float k_ex[8] = { -0.68f,  0.00f,  0.68f,  1.00f,  0.68f,  0.00f, -0.68f, -1.00f };
		static const float k_ez[8] = { -0.74f, -1.00f, -0.72f,  0.04f,  0.76f,  1.00f,  0.74f, -0.04f };
		/* Blink weights: upper lid margin drops (-1.0), lower lid rises slightly (+0.26), corners fixed (0) */
		static const float k_blink[8] = { 0.18f, 0.28f, 0.18f, 0.00f, -0.72f, -1.00f, -0.72f, 0.00f };

		uint16_t e_r1[8], e_r2[8], e_r3[8];
		float r_shell = eye_r * 1.32f; /* Catmull-Clark cage shell -> smooth limit clears cornea > 1.01*eye_r */

		for (int k = 0; k < 8; k++) {
			float ax0 = k_ex[k];
			float az0 = k_ez[k];
			/* Apply eye_tilt rotation */
			float rx = ax0 * ctilt - az0 * stilt;
			float rz = ax0 * stilt + az0 * ctilt;
			float is_up = (az0 > 0.1f) ? 1.0f : 0.0f;
			float is_lo = (az0 < -0.1f) ? 1.0f : 0.0f;

			/* Ring 1: Recessed supratarsal lid crease tucked cleanly under the brow ridge */
			float dx1 = rx * eye_r * 1.54f;
			float dz1 = rz * eye_r * (is_up > 0.5f ? 0.98f : (is_lo > 0.5f ? 0.88f : 0.72f));
			float y1_dome = sqrtf(mob_clampf(r_shell * r_shell * 2.02f - dx1 * dx1 * 0.42f - dz1 * dz1 * 0.42f,
			                                 0.00001f, 1.0f));
			float py1 = eye_cy + y1_dome * 0.58f + R * (0.002f * is_up + (0.016f + 0.014f * elder) * is_lo);
			float px1 = eye_cx + dx1;
			float pz1 = eye_cz + dz1;
			float u1  = 0.604f + ax0 * 0.036f;
			float v1  = 0.482f - az0 * 0.025f;
			uint8_t fl1 = (fabsf(k_blink[k]) > 0.5f) ? MOB_SURF_BLINK : 0u;
			uint8_t au1 = (uint8_t)(128 + (int)(k_blink[k] * 44.0f));
			float cr1 = is_up > 0.5f ? 0.86f : 0.96f;
			float cg1 = is_up > 0.5f ? 0.80f : 0.93f;
			float cb1 = is_up > 0.5f ? 0.78f : 0.91f;
			e_r1[k] = mob_head_add_vtx(&sd, vu, vv, UV_CAP,
			                           px1, py1, pz1, u1, v1,
			                           cr1, cg1, cb1,
			                           head_bone, head_bone, 1.0f, fl1, au1);

			/* Ring 2: Calm hooded Nordic almond lash margin resting gently across upper iris rim */
			float dx2 = rx * eye_r * 1.24f;
			float dz2 = rz * eye_r * (is_up > 0.5f ? 0.40f : (is_lo > 0.5f ? 0.49f : 0.35f));
			float d2_sq = dx2 * dx2 + dz2 * dz2;
			float y2_off = (d2_sq < r_shell * r_shell)
			             ? sqrtf(r_shell * r_shell - d2_sq)
			             : (0.36f * eye_r);
			float px2 = eye_cx + dx2;
			float py2 = eye_cy + y2_off + R * (0.036f * is_up + 0.018f * is_lo);
			float pz2 = eye_cz + dz2;
			/* Pin directly onto MOB_TILE_FACE lash lines: center=(0.604, 0.482), up=-0.014, lo=+0.016 */
			float u2  = 0.604f + ax0 * 0.026f;
			float v2  = 0.482f - az0 * (is_up > 0.5f ? 0.014f : 0.016f);
			uint8_t fl2 = (fabsf(k_blink[k]) > 0.05f) ? MOB_SURF_BLINK : 0u;
			int q2 = 128 + (int)(k_blink[k] * 120.0f);
			uint8_t au2 = (uint8_t)(q2 < 0 ? 0 : (q2 > 255 ? 255 : q2));
			float lr = is_up > 0.5f ? 0.52f : 0.80f;
			float lg = is_up > 0.5f ? 0.45f : 0.74f;
			float lb_c = is_up > 0.5f ? 0.42f : 0.72f;
			e_r2[k] = mob_head_add_vtx(&sd, vu, vv, UV_CAP,
			                           px2, py2, pz2, u2, v2,
			                           lr, lg, lb_c,
			                           head_bone, head_bone, 1.0f, fl2, au2);

			/* Ring 3: Anatomical conjunctival fornix wrapping OUTSIDE eyeball equator behind lid margin */
			float px3 = eye_cx + rx * eye_r * 1.24f;
			float py3 = eye_cy - eye_r * 0.24f;
			float pz3 = eye_cz + rz * eye_r * 1.22f;
			float u3  = 0.604f + ax0 * 0.012f;
			float v3  = 0.482f - az0 * 0.008f;
			e_r3[k] = mob_head_add_vtx(&sd, vu, vv, UV_CAP,
			                           px3, py3, pz3, u3, v3,
			                           0.52f, 0.45f, 0.43f,
			                           head_bone, head_bone, 1.0f, 0u, 128u);
		}

		static const uint8_t cr0[4] = { 0u, 0u, 0u, 0u };
		static const uint8_t cr_lid[4] = { 0u, 0u, 3u, 0u }; /* edge 2: rB[k]->rB[k+1] crisp lash rim */
		for (int k = 0; k < 8; k++) {
			int k1 = (k + 1) & 7;
			mob_head_add_quad(&sd, vu, vv, e_r0[k1], e_r0[k], e_r1[k], e_r1[k1], cr0,    0.90f);
			mob_head_add_quad(&sd, vu, vv, e_r1[k1], e_r1[k], e_r2[k], e_r2[k1], cr_lid, 0.80f);
			mob_head_add_quad(&sd, vu, vv, e_r2[k1], e_r2[k], e_r3[k], e_r3[k1], cr0,    0.60f);
		}
		/* Close inner eye socket behind eyeball with 3 clean outward-wound quads */
		mob_head_add_quad(&sd, vu, vv, e_r3[2], e_r3[1], e_r3[0], e_r3[7], cr0, 0.56f);
		mob_head_add_quad(&sd, vu, vv, e_r3[3], e_r3[2], e_r3[7], e_r3[6], cr0, 0.56f);
		mob_head_add_quad(&sd, vu, vv, e_r3[4], e_r3[3], e_r3[6], e_r3[5], cr0, 0.56f);
	}

	/* 5. Concentric Orbicularis Oris Mouth / Lip Loops replacing grid cells c=0..1, r=2..4
	 *    Open half-perimeter mp[0..7]:
	 *      0:(0,2) chin sulcus (x=0), 1:(1,2), 2:(2,2), 3:(2,3) lo-corner,
	 *      4:(2,4) up-corner, 5:(2,5), 6:(1,5) alar/philtrum, 7:(0,5) philtrum (x=0) */
	{
		uint16_t m_r0[8] = {
			grid[2][0], grid[2][1], grid[2][2], grid[3][2],
			grid[4][2], grid[5][2], grid[5][1], grid[5][0]
		};
		float mouth_cz = mouth_z * head_sz;
		float mouth_w  = R * (0.192f + 0.036f * (jaw_w - 0.5f) - 0.028f * baby);
		float lip_h    = R * (0.040f + 0.022f * lip_f);
		/* Base mouth Y curve proud on the anterior maxillary dental cylinder (never recessed!) */
		float mouth_y0 = head_sy * sqrtf(mob_clampf(1.0f - mouth_z * mouth_z, 0.1f, 1.0f))
		               + R * (0.010f + 0.018f * adult);

		/* Normalized lip curve offsets for k=0..7:
		 *   0..3 = lower lip (midline -> corner), 4..7 = upper lip (corner -> midline) */
		static const float k_mx[8]  = { 0.00f, 0.42f, 0.80f, 1.00f, 1.00f, 0.78f, 0.36f, 0.00f };
		static const float k_mz1[8] = { -1.14f, -1.00f, -0.64f, -0.10f, 0.10f, 0.66f, 1.06f, 0.80f }; /* crisp Cupid's bow dip at k=7 */
		static const float k_mz2[8] = { -0.16f, -0.13f, -0.07f, -0.02f, 0.02f, 0.07f, 0.13f, 0.11f };

		uint16_t m_r1[8], m_r2[8];
		for (int k = 0; k < 8; k++) {
			float xf = k_mx[k];
			float is_up_lip = (k >= 4) ? 1.0f : 0.0f;
			float is_corner = (k == 3 || k == 4) ? 1.0f : 0.0f;
			float arch_back = xf * xf * R * 0.105f;

			/* Ring 1: Outer vermilion border (sunlit lower lip cushion, crisply angled upper lip) */
			float px1 = (k == 0 || k == 7) ? 0.0f : (xf * mouth_w * 1.06f);
			float pz1 = mouth_cz + k_mz1[k] * lip_h;
			float lip_bulge = (1.0f - xf * xf * 0.64f) * R * (0.048f + 0.034f * lip_f)
			                * (is_up_lip > 0.5f ? 0.94f : 1.14f);
			float py1 = mouth_y0 - arch_back + lip_bulge - R * 0.016f * is_corner;
			/* UV-locked to MOB_TILE_FACE lip vermilion border */
			float u1  = 0.500f + xf * 0.052f;
			float v1  = 0.615f - k_mz1[k] * 0.0115f;
			float lr1 = (is_up_lip > 0.5f ? 0.96f : 1.00f) - 0.05f * is_corner;
			float lg1 = (is_up_lip > 0.5f ? 0.88f : 0.92f) - 0.05f * is_corner;
			float lb1 = (is_up_lip > 0.5f ? 0.87f : 0.91f) - 0.04f * is_corner;
			m_r1[k] = mob_head_add_vtx(&sd, vu, vv, UV_CAP,
			                           px1, py1, pz1, u1, v1,
			                           lr1, lg1, lb1,
			                           head_bone, head_bone, 1.0f, 0u, 128u);

			/* Ring 2: Inner lip parting crease (deepened commissures, clean mouth line) */
			float px2 = (k == 0 || k == 7) ? 0.0f : (xf * mouth_w * 0.94f);
			float pz2 = mouth_cz + k_mz2[k] * lip_h;
			float py2 = mouth_y0 - arch_back + lip_bulge * 0.44f - R * (0.018f + 0.012f * is_corner);
			/* UV-locked to MOB_TILE_FACE mouth parting crease (0.500, 0.615) */
			float u2  = 0.500f + xf * 0.048f;
			float v2  = 0.615f - k_mz2[k] * 0.005f;
			m_r2[k] = mob_head_add_vtx(&sd, vu, vv, UV_CAP,
			                           px2, py2, pz2, u2, v2,
			                           0.88f, 0.78f, 0.76f,
			                           head_bone, head_bone, 1.0f, 0u, 128u);
		}

		static const uint8_t cr0[4] = { 0u, 0u, 0u, 0u };
		static const uint8_t cr_lip[4] = { 0u, 0u, 1u, 0u }; /* edge 2: vermilion ridge */
		for (int k = 0; k < 7; k++) {
			mob_head_add_quad(&sd, vu, vv, m_r0[k + 1], m_r0[k], m_r1[k], m_r1[k + 1], cr_lip, 0.96f);
			mob_head_add_quad(&sd, vu, vv, m_r1[k + 1], m_r1[k], m_r2[k], m_r2[k + 1], cr0,    0.88f);
		}
		/* Close mouth parting line cleanly into midline x=0 with 3 outward quads */
		mob_head_add_quad(&sd, vu, vv, m_r2[1], m_r2[0], m_r2[7], m_r2[6], cr0, 0.64f);
		mob_head_add_quad(&sd, vu, vv, m_r2[2], m_r2[1], m_r2[6], m_r2[5], cr0, 0.64f);
		mob_head_add_quad(&sd, vu, vv, m_r2[3], m_r2[2], m_r2[5], m_r2[4], cr0, 0.64f);
	}

	/* 6. Mirror seamlessly across x = 0 (welding midline, mirroring MOB_TILE_FACE U -> 1-U) */
	if (mob_sd_mirror_x(&sd, 1e-4f, NULL, 1) != 0) {
		mob_sd_free(&sd);
		return;
	}

	/* 7. Translate into head center (hx, hy, hz) and run 1-pass Catmull-Clark subdivision */
	for (uint32_t i = 0; i < sd.vtx_count; i++) {
		sd.vtx[i].x += hx;
		sd.vtx[i].y += hy;
		sd.vtx[i].z += hz;
	}

	(void)mob_sd_subdivide_once(&sd);
	(void)mob_sd_emit_mesh(&sd, m);
	mob_sd_free(&sd);

	/* 8. Seat polar 3-zone glossy eyeballs cleanly inside the carved almond eyelid pockets */
	mob_emit_polar_eye(m, hx - eye_cx, hy + eye_cy, hz + eye_cz, eye_r,
	                   fc->eye_color, head_bone,  0.07f);
	mob_emit_polar_eye(m, hx + eye_cx, hy + eye_cy, hz + eye_cz, eye_r,
	                   fc->eye_color, head_bone, -0.07f);

	/* 9. Contoured left & right ears (human round -> elf/orc pointed) */
	mob_emit_human_ear(m, hx, hy, hz, R, -1.0f, fc->ear_point, a, head_bone);
	mob_emit_human_ear(m, hx, hy, hz, R,  1.0f, fc->ear_point, a, head_bone);

	/* 10. Sculpted eyebrows over the brow ridge */
	mob_emit_eyebrow(m, hx, hy, hz, R, -1.0f, fc, a, head_bone);
	mob_emit_eyebrow(m, hx, hy, hz, R,  1.0f, fc, a, head_bone);
}

#endif /* !ND_MOB_HEAD3D_H */
