/* mob_subdiv.h — Pure-C Catmull-Clark subdivision surface engine with semi-sharp creases.
 *
 * Implements DeRose-Kass-Truong (1998) semi-sharp Catmull-Clark subdivision on
 * watertight quad control cages with per-face-corner UVs (preventing UV seam cracks
 * and wrap-around streaks), 2-bone LBS weight preservation, analytical cavity AO,
 * and clean emission into mob_mesh3d_t.
 *
 * Zero external dependencies; C11 header-only; deterministic; < 1 ms for 2-level
 * subdivision of anatomical creature cages.
 */

#ifndef ND_MOB_MESH3D_H
#include <nd/mob_mesh3d.h>
#endif

#ifndef ND_MOB_SUBDIV_H
#define ND_MOB_SUBDIV_H

#include <math.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
	float   x, y, z;
	float   r, g, b;     /* vertex albedo tint (default 1,1,1) */
	float   bone_w;      /* weight for bone0 (bone1 gets 1 - bone_w) */
	uint8_t bone0;
	uint8_t bone1;
	uint8_t surf_flags;
	uint8_t aux0;
} mob_sd_vtx_t;

typedef struct {
	uint16_t v[4];       /* CCW vertex indices */
	float    u[4];       /* per-corner U (allows seamless 0->1 wrap without splitting topology) */
	float    vv[4];      /* per-corner V */
	uint8_t  crease[4];  /* edge sharpness for v[i] -> v[(i+1)&3]: 0=smooth, 1..3=semi-sharp */
	uint8_t  mat_id;     /* mob_mat_t */
	uint8_t  pal_slot;   /* mob_pal_slot_t */
	uint8_t  uv_tile;    /* mob_atlas_tile_t */
	uint8_t  uv_scale16; /* uv_scale * 16 (16 = 1.0) */
	uint8_t  ao_bias;    /* 0..255 multiplier (255 = 1.0) */
	uint8_t  _pad[3];
} mob_sd_quad_t;

typedef struct {
	mob_sd_vtx_t  *vtx;
	uint32_t       vtx_count;
	uint32_t       vtx_cap;
	mob_sd_quad_t *quads;
	uint32_t       quad_count;
	uint32_t       quad_cap;
} mob_sd_mesh_t;

static inline void
mob_sd_init(mob_sd_mesh_t *m)
{
	memset(m, 0, sizeof(*m));
}

static inline void
mob_sd_free(mob_sd_mesh_t *m)
{
	if (!m) return;
	free(m->vtx);
	free(m->quads);
	memset(m, 0, sizeof(*m));
}

static inline int
mob_sd_reserve(mob_sd_mesh_t *m, uint32_t vcap, uint32_t qcap)
{
	if (vcap > m->vtx_cap) {
		uint32_t nc = m->vtx_cap ? m->vtx_cap * 2u : 256u;
		while (nc < vcap) nc *= 2u;
		mob_sd_vtx_t *nv = (mob_sd_vtx_t *)realloc(m->vtx, (size_t)nc * sizeof(*nv));
		if (!nv) return -1;
		m->vtx = nv;
		m->vtx_cap = nc;
	}
	if (qcap > m->quad_cap) {
		uint32_t nc = m->quad_cap ? m->quad_cap * 2u : 256u;
		while (nc < qcap) nc *= 2u;
		mob_sd_quad_t *nq = (mob_sd_quad_t *)realloc(m->quads, (size_t)nc * sizeof(*nq));
		if (!nq) return -1;
		m->quads = nq;
		m->quad_cap = nc;
	}
	return 0;
}

static inline uint16_t
mob_sd_add_vtx(mob_sd_mesh_t *m, float x, float y, float z,
               uint8_t b0, uint8_t b1, float bw,
               float r, float g, float b)
{
	if (m->vtx_count >= 65534u)
		return 0u;
	if (mob_sd_reserve(m, m->vtx_count + 1u, m->quad_count) != 0)
		return 0u;
	uint16_t idx = (uint16_t)m->vtx_count++;
	mob_sd_vtx_t *v = &m->vtx[idx];
	v->x = x; v->y = y; v->z = z;
	v->r = r; v->g = g; v->b = b;
	v->bone0 = b0;
	v->bone1 = b1;
	v->bone_w = mob_clampf(bw, 0.0f, 1.0f);
	v->surf_flags = 0u;
	v->aux0 = 128u;
	return idx;
}

static inline uint16_t
mob_sd_add_vtx_ex(mob_sd_mesh_t *m, float x, float y, float z,
                  uint8_t b0, uint8_t b1, float bw,
                  float r, float g, float b,
                  uint8_t surf_flags, uint8_t aux0)
{
	uint16_t idx = mob_sd_add_vtx(m, x, y, z, b0, b1, bw, r, g, b);
	if (idx < m->vtx_count) {
		m->vtx[idx].surf_flags = surf_flags;
		m->vtx[idx].aux0 = aux0;
	}
	return idx;
}

static inline int
mob_sd_add_quad(mob_sd_mesh_t *m,
                uint16_t v0, uint16_t v1, uint16_t v2, uint16_t v3,
                const float u4[4], const float vv4[4],
                const uint8_t crease4[4],
                uint8_t mat_id, uint8_t pal_slot, uint8_t uv_tile,
                float uv_scale, float ao_bias)
{
	if (mob_sd_reserve(m, m->vtx_count, m->quad_count + 1u) != 0)
		return -1;
	mob_sd_quad_t *q = &m->quads[m->quad_count++];
	q->v[0] = v0; q->v[1] = v1; q->v[2] = v2; q->v[3] = v3;
	if (u4 && vv4) {
		for (int i = 0; i < 4; i++) { q->u[i] = u4[i]; q->vv[i] = vv4[i]; }
	} else {
		q->u[0] = 0.0f; q->vv[0] = 0.0f;
		q->u[1] = 1.0f; q->vv[1] = 0.0f;
		q->u[2] = 1.0f; q->vv[2] = 1.0f;
		q->u[3] = 0.0f; q->vv[3] = 1.0f;
	}
	if (crease4) {
		for (int i = 0; i < 4; i++) q->crease[i] = crease4[i];
	} else {
		q->crease[0] = q->crease[1] = q->crease[2] = q->crease[3] = 0u;
	}
	q->mat_id     = mat_id;
	q->pal_slot   = pal_slot;
	q->uv_tile    = uv_tile;
	int sc16      = (int)lrintf(mob_clampf(uv_scale, 0.0625f, 15.9f) * 16.0f);
	q->uv_scale16 = (uint8_t)((sc16 < 1) ? 1 : (sc16 > 255 ? 255 : sc16));
	int aob       = (int)lrintf(mob_clampf(ao_bias, 0.0f, 1.0f) * 255.0f);
	q->ao_bias    = (uint8_t)((aob < 0) ? 0 : (aob > 255 ? 255 : aob));
	q->_pad[0] = q->_pad[1] = q->_pad[2] = 0u;
	return 0;
}

/* Blend up to 4 vertices' 2-bone LBS weights down to the dominant 2 bones. */
static inline void
mob_sd_blend_bones(const mob_sd_vtx_t *const *vs, int count,
                   uint8_t *out_b0, uint8_t *out_b1, float *out_w0)
{
	uint8_t bids[8];
	float   bwts[8];
	int     nb = 0;

	for (int i = 0; i < count; i++) {
		uint8_t b_pair[2] = { vs[i]->bone0, vs[i]->bone1 };
		float   w_pair[2] = { vs[i]->bone_w, 1.0f - vs[i]->bone_w };
		for (int p = 0; p < 2; p++) {
			if (w_pair[p] <= 1e-5f) continue;
			int found = -1;
			for (int k = 0; k < nb; k++) {
				if (bids[k] == b_pair[p]) { found = k; break; }
			}
			if (found >= 0) {
				bwts[found] += w_pair[p];
			} else if (nb < 8) {
				bids[nb] = b_pair[p];
				bwts[nb] = w_pair[p];
				nb++;
			}
		}
	}

	if (nb == 0) {
		*out_b0 = vs[0]->bone0;
		*out_b1 = vs[0]->bone1;
		*out_w0 = vs[0]->bone_w;
		return;
	}
	int i0 = 0, i1 = -1;
	for (int k = 1; k < nb; k++) {
		if (bwts[k] > bwts[i0]) { i1 = i0; i0 = k; }
		else if (i1 < 0 || bwts[k] > bwts[i1]) { i1 = k; }
	}
	*out_b0 = bids[i0];
	if (i1 < 0) {
		*out_b1 = bids[i0];
		*out_w0 = 1.0f;
	} else {
		*out_b1 = bids[i1];
		float sum = bwts[i0] + bwts[i1];
		*out_w0 = (sum > 1e-6f) ? (bwts[i0] / sum) : 1.0f;
	}
}

typedef struct {
	uint32_t key;        /* (lo << 16) | hi; 0xFFFFFFFFu = empty */
	uint16_t a, b;
	uint16_t f0, f1;
	uint16_t edge_vtx;
	uint8_t  face_count;
	uint8_t  sharp;
} mob_sd_edge_t;

static inline uint32_t
mob_sd_edge_hash(uint32_t key, uint32_t mask)
{
	uint32_t h = key * 2654435761u;
	return (h ^ (h >> 16)) & mask;
}

static inline int
mob_sd_find_or_add_edge(mob_sd_edge_t *ht, uint32_t mask,
                        uint16_t a, uint16_t b, uint16_t face_idx, uint8_t crease)
{
	uint16_t lo = (a < b) ? a : b;
	uint16_t hi = (a < b) ? b : a;
	uint32_t key = ((uint32_t)lo << 16) | (uint32_t)hi;
	uint32_t slot = mob_sd_edge_hash(key, mask);
	for (;;) {
		if (ht[slot].key == 0xFFFFFFFFu) {
			ht[slot].key        = key;
			ht[slot].a          = lo;
			ht[slot].b          = hi;
			ht[slot].f0         = face_idx;
			ht[slot].f1         = 0xFFFFu;
			ht[slot].edge_vtx   = 0xFFFFu;
			ht[slot].face_count = 1u;
			ht[slot].sharp      = crease;
			return (int)slot;
		}
		if (ht[slot].key == key) {
			if (ht[slot].face_count == 1u)
				ht[slot].f1 = face_idx;
			if (ht[slot].face_count < 255u)
				ht[slot].face_count++;
			if (crease > ht[slot].sharp)
				ht[slot].sharp = crease;
			return (int)slot;
		}
		slot = (slot + 1u) & mask;
	}
}

static inline int
mob_sd_lookup_edge(const mob_sd_edge_t *ht, uint32_t mask, uint16_t a, uint16_t b)
{
	uint16_t lo = (a < b) ? a : b;
	uint16_t hi = (a < b) ? b : a;
	uint32_t key = ((uint32_t)lo << 16) | (uint32_t)hi;
	uint32_t slot = mob_sd_edge_hash(key, mask);
	for (;;) {
		if (ht[slot].key == key) return (int)slot;
		if (ht[slot].key == 0xFFFFFFFFu) return -1;
		slot = (slot + 1u) & mask;
	}
}

/* Perform 1 level of DeRose-Kass-Truong semi-sharp Catmull-Clark subdivision. */
static inline int
mob_sd_subdivide_once(mob_sd_mesh_t *m)
{
	if (!m || m->vtx_count == 0 || m->quad_count == 0)
		return 0;

	uint32_t nv = m->vtx_count;
	uint32_t nq = m->quad_count;

	/* Open-addressed edge table sized >= 4x edges */
	uint32_t ht_cap = 64u;
	while (ht_cap < nq * 8u) ht_cap *= 2u;
	uint32_t ht_mask = ht_cap - 1u;

	mob_sd_edge_t *ht = (mob_sd_edge_t *)malloc((size_t)ht_cap * sizeof(*ht));
	if (!ht) return -1;
	for (uint32_t i = 0; i < ht_cap; i++) ht[i].key = 0xFFFFFFFFu;

	/* Register all edges and count unique edges */
	uint32_t ne = 0;
	for (uint32_t q = 0; q < nq; q++) {
		const mob_sd_quad_t *qd = &m->quads[q];
		for (int e = 0; e < 4; e++) {
			int sl = mob_sd_find_or_add_edge(ht, ht_mask,
				qd->v[e], qd->v[(e + 1) & 3], (uint16_t)q, qd->crease[e]);
			if (ht[sl].edge_vtx == 0xFFFFu) {
				ht[sl].edge_vtx = (uint16_t)(nv + nq + ne);
				ne++;
			}
		}
	}

	uint32_t new_nv = nv + nq + ne;
	uint32_t new_nq = nq * 4u;
	if (new_nv > 65534u) {
		free(ht);
		return -1;
	}

	mob_sd_vtx_t  *out_v = (mob_sd_vtx_t *)calloc(new_nv, sizeof(*out_v));
	mob_sd_quad_t *out_q = (mob_sd_quad_t *)malloc((size_t)new_nq * sizeof(*out_q));
	if (!out_v || !out_q) {
		free(ht); free(out_v); free(out_q);
		return -1;
	}

	/* 1. Compute Face Points F_q at indices [nv .. nv + nq - 1] */
	for (uint32_t q = 0; q < nq; q++) {
		const mob_sd_quad_t *qd = &m->quads[q];
		const mob_sd_vtx_t *vs[4] = {
			&m->vtx[qd->v[0]], &m->vtx[qd->v[1]],
			&m->vtx[qd->v[2]], &m->vtx[qd->v[3]]
		};
		mob_sd_vtx_t *fp = &out_v[nv + q];
		fp->x = 0.25f * (vs[0]->x + vs[1]->x + vs[2]->x + vs[3]->x);
		fp->y = 0.25f * (vs[0]->y + vs[1]->y + vs[2]->y + vs[3]->y);
		fp->z = 0.25f * (vs[0]->z + vs[1]->z + vs[2]->z + vs[3]->z);
		fp->r = 0.25f * (vs[0]->r + vs[1]->r + vs[2]->r + vs[3]->r);
		fp->g = 0.25f * (vs[0]->g + vs[1]->g + vs[2]->g + vs[3]->g);
		fp->b = 0.25f * (vs[0]->b + vs[1]->b + vs[2]->b + vs[3]->b);
		mob_sd_blend_bones(vs, 4, &fp->bone0, &fp->bone1, &fp->bone_w);
		{
			int sum_a = 0;
			uint8_t fl = (uint8_t)((vs[0]->surf_flags | vs[1]->surf_flags | vs[2]->surf_flags | vs[3]->surf_flags) & ~MOB_SURF_BLINK);
			for (int i = 0; i < 4; i++)
				sum_a += (vs[i]->surf_flags & MOB_SURF_BLINK) ? ((int)vs[i]->aux0 - 128) : 0;
			int avg_a = sum_a / 4;
			if (avg_a <= -2 || avg_a >= 2) {
				fl |= MOB_SURF_BLINK;
				int qv = 128 + avg_a;
				fp->aux0 = (uint8_t)(qv < 0 ? 0 : (qv > 255 ? 255 : qv));
			} else {
				fp->aux0 = 128u;
			}
			fp->surf_flags = fl;
		}
	}

	/* 2. Compute Edge Points E_e at indices [nv + nq .. nv + nq + ne - 1]
	 *    and accumulate original-vertex smoothing sums in parallel. */
	typedef struct {
		float    fx, fy, fz;
		float    mx, my, mz;
		float    sx, sy, sz;
		uint16_t nf;
		uint16_t ne;
		uint16_t nsharp;
	} v_acc_t;

	v_acc_t *acc = (v_acc_t *)calloc(nv, sizeof(*acc));
	if (!acc) {
		free(ht); free(out_v); free(out_q);
		return -1;
	}

	for (uint32_t q = 0; q < nq; q++) {
		const mob_sd_quad_t *qd = &m->quads[q];
		const mob_sd_vtx_t  *fp = &out_v[nv + q];
		for (int i = 0; i < 4; i++) {
			v_acc_t *a = &acc[qd->v[i]];
			a->fx += fp->x; a->fy += fp->y; a->fz += fp->z;
			a->nf++;
		}
	}

	for (uint32_t s = 0; s < ht_cap; s++) {
		if (ht[s].key == 0xFFFFFFFFu) continue;
		const mob_sd_edge_t *ed = &ht[s];
		const mob_sd_vtx_t  *va = &m->vtx[ed->a];
		const mob_sd_vtx_t  *vb = &m->vtx[ed->b];
		const mob_sd_vtx_t  *vs2[2] = { va, vb };
		mob_sd_vtx_t *ep = &out_v[ed->edge_vtx];

		float mx = 0.5f * (va->x + vb->x);
		float my = 0.5f * (va->y + vb->y);
		float mz = 0.5f * (va->z + vb->z);

		int is_hard = (ed->face_count < 2u || ed->sharp >= 1u);
		if (is_hard) {
			ep->x = mx; ep->y = my; ep->z = mz;
		} else {
			const mob_sd_vtx_t *f0 = &out_v[nv + ed->f0];
			const mob_sd_vtx_t *f1 = &out_v[nv + ed->f1];
			ep->x = 0.25f * (va->x + vb->x + f0->x + f1->x);
			ep->y = 0.25f * (va->y + vb->y + f0->y + f1->y);
			ep->z = 0.25f * (va->z + vb->z + f0->z + f1->z);
		}
		ep->r = 0.5f * (va->r + vb->r);
		ep->g = 0.5f * (va->g + vb->g);
		ep->b = 0.5f * (va->b + vb->b);
		mob_sd_blend_bones(vs2, 2, &ep->bone0, &ep->bone1, &ep->bone_w);
		{
			uint8_t fl = (uint8_t)((va->surf_flags | vb->surf_flags) & ~MOB_SURF_BLINK);
			int ba = (va->surf_flags & MOB_SURF_BLINK) ? ((int)va->aux0 - 128) : 0;
			int bb = (vb->surf_flags & MOB_SURF_BLINK) ? ((int)vb->aux0 - 128) : 0;
			int avg_a = (ba + bb) / 2;
			if (avg_a <= -2 || avg_a >= 2) {
				fl |= MOB_SURF_BLINK;
				int qv = 128 + avg_a;
				ep->aux0 = (uint8_t)(qv < 0 ? 0 : (qv > 255 ? 255 : qv));
			} else {
				ep->aux0 = 128u;
			}
			ep->surf_flags = fl;
		}

		acc[ed->a].mx += mx; acc[ed->a].my += my; acc[ed->a].mz += mz; acc[ed->a].ne++;
		acc[ed->b].mx += mx; acc[ed->b].my += my; acc[ed->b].mz += mz; acc[ed->b].ne++;
		if (is_hard) {
			acc[ed->a].sx += vb->x; acc[ed->a].sy += vb->y; acc[ed->a].sz += vb->z; acc[ed->a].nsharp++;
			acc[ed->b].sx += va->x; acc[ed->b].sy += va->y; acc[ed->b].sz += va->z; acc[ed->b].nsharp++;
		}
	}

	/* 3. Update Original Vertices V'_i at indices [0 .. nv - 1] */
	for (uint32_t i = 0; i < nv; i++) {
		const mob_sd_vtx_t *ov = &m->vtx[i];
		mob_sd_vtx_t       *dv = &out_v[i];
		*dv = *ov;
		const v_acc_t *a = &acc[i];
		if (a->nf == 0 || a->ne == 0)
			continue;
		if (a->nsharp >= 3u) {
			/* Corner vertex: stays fixed */
		} else if (a->nsharp == 2u) {
			/* Crease / smooth boundary curve: (6*V + S0 + S1) / 8 */
			dv->x = (6.0f * ov->x + a->sx) * 0.125f;
			dv->y = (6.0f * ov->y + a->sy) * 0.125f;
			dv->z = (6.0f * ov->z + a->sz) * 0.125f;
		} else {
			/* Smooth interior Catmull-Clark rule: (F_avg + 2*R_avg + (n - 3)*V) / n */
			float n  = (float)a->nf;
			float inv_f = 1.0f / n;
			float inv_e = 1.0f / (float)a->ne;
			float fx = a->fx * inv_f, fy = a->fy * inv_f, fz = a->fz * inv_f;
			float rx = a->mx * inv_e, ry = a->my * inv_e, rz = a->mz * inv_e;
			dv->x = (fx + 2.0f * rx + (n - 3.0f) * ov->x) * inv_f;
			dv->y = (fy + 2.0f * ry + (n - 3.0f) * ov->y) * inv_f;
			dv->z = (fz + 2.0f * rz + (n - 3.0f) * ov->z) * inv_f;
		}
	}
	free(acc);

	/* 4. Emit 4 child quads per parent quad with bilinear corner UVs & decremented creases */
	for (uint32_t q = 0; q < nq; q++) {
		const mob_sd_quad_t *pq = &m->quads[q];
		uint16_t fv = (uint16_t)(nv + q);
		uint16_t ev[4];
		uint8_t  ec[4];
		for (int e = 0; e < 4; e++) {
			int sl = mob_sd_lookup_edge(ht, ht_mask, pq->v[e], pq->v[(e + 1) & 3]);
			ev[e] = (sl >= 0) ? ht[sl].edge_vtx : pq->v[e];
			uint8_t sh = (sl >= 0) ? ht[sl].sharp : pq->crease[e];
			ec[e] = (sh > 0u) ? (uint8_t)(sh - 1u) : 0u;
		}

		float fc_u = 0.25f * (pq->u[0]  + pq->u[1]  + pq->u[2]  + pq->u[3]);
		float fc_v = 0.25f * (pq->vv[0] + pq->vv[1] + pq->vv[2] + pq->vv[3]);
		float eu[4], evv[4];
		for (int e = 0; e < 4; e++) {
			int en = (e + 1) & 3;
			eu[e]  = 0.5f * (pq->u[e]  + pq->u[en]);
			evv[e] = 0.5f * (pq->vv[e] + pq->vv[en]);
		}

		for (int c = 0; c < 4; c++) {
			int prev = (c + 3) & 3;
			mob_sd_quad_t *cq = &out_q[q * 4u + (uint32_t)c];
			cq->v[0] = pq->v[c];
			cq->v[1] = ev[c];
			cq->v[2] = fv;
			cq->v[3] = ev[prev];

			cq->u[0] = pq->u[c];  cq->vv[0] = pq->vv[c];
			cq->u[1] = eu[c];     cq->vv[1] = evv[c];
			cq->u[2] = fc_u;      cq->vv[2] = fc_v;
			cq->u[3] = eu[prev];  cq->vv[3] = evv[prev];

			cq->crease[0] = ec[c];
			cq->crease[1] = 0u;
			cq->crease[2] = 0u;
			cq->crease[3] = ec[prev];

			cq->mat_id     = pq->mat_id;
			cq->pal_slot   = pq->pal_slot;
			cq->uv_tile    = pq->uv_tile;
			cq->uv_scale16 = pq->uv_scale16;
			cq->ao_bias    = pq->ao_bias;
			cq->_pad[0] = cq->_pad[1] = cq->_pad[2] = 0u;
		}
	}

	free(ht);
	free(m->vtx);
	free(m->quads);
	m->vtx        = out_v;
	m->vtx_count  = new_nv;
	m->vtx_cap    = new_nv;
	m->quads      = out_q;
	m->quad_count = new_nq;
	m->quad_cap   = new_nq;
	return 0;
}

static inline int
mob_sd_subdivide(mob_sd_mesh_t *m, int levels)
{
	for (int i = 0; i < levels; i++) {
		if (mob_sd_subdivide_once(m) != 0)
			return -1;
	}
	return 0;
}

/* Emit subdivided cage into mob_mesh3d_t with smooth area-weighted vertex normals,
 * analytical 1-ring cavity AO, and deduplicated UV/material-aware vertices. */
static inline int
mob_sd_emit_mesh(const mob_sd_mesh_t *m, mob_mesh3d_t *dst)
{
	if (!m || !dst || m->vtx_count == 0 || m->quad_count == 0)
		return 0;

	uint32_t nv = m->vtx_count;
	uint32_t nq = m->quad_count;

	float *nx = (float *)calloc(nv, sizeof(float));
	float *ny = (float *)calloc(nv, sizeof(float));
	float *nz = (float *)calloc(nv, sizeof(float));
	float *nbx = (float *)calloc(nv, sizeof(float));
	float *nby = (float *)calloc(nv, sizeof(float));
	float *nbz = (float *)calloc(nv, sizeof(float));
	uint16_t *nbcnt = (uint16_t *)calloc(nv, sizeof(uint16_t));
	float *vao = (float *)malloc(nv * sizeof(float));
	if (!nx || !ny || !nz || !nbx || !nby || !nbz || !nbcnt || !vao) {
		free(nx); free(ny); free(nz);
		free(nbx); free(nby); free(nbz); free(nbcnt); free(vao);
		return -1;
	}

	/* 1. Accumulate smooth area-weighted normals and 1-ring neighbor centroids */
	for (uint32_t q = 0; q < nq; q++) {
		const mob_sd_quad_t *qd = &m->quads[q];
		const mob_sd_vtx_t *p0 = &m->vtx[qd->v[0]];
		const mob_sd_vtx_t *p1 = &m->vtx[qd->v[1]];
		const mob_sd_vtx_t *p2 = &m->vtx[qd->v[2]];
		const mob_sd_vtx_t *p3 = &m->vtx[qd->v[3]];

		/* Quad diagonal cross product = 2 * signed area normal */
		float d1x = p2->x - p0->x, d1y = p2->y - p0->y, d1z = p2->z - p0->z;
		float d2x = p3->x - p1->x, d2y = p3->y - p1->y, d2z = p3->z - p1->z;
		float fnx = d1y * d2z - d1z * d2y;
		float fny = d1z * d2x - d1x * d2z;
		float fnz = d1x * d2y - d1y * d2x;

		for (int i = 0; i < 4; i++) {
			uint16_t a = qd->v[i];
			uint16_t b = qd->v[(i + 1) & 3];
			nx[a] += fnx; ny[a] += fny; nz[a] += fnz;
			nbx[a] += m->vtx[b].x; nby[a] += m->vtx[b].y; nbz[a] += m->vtx[b].z; nbcnt[a]++;
			nbx[b] += m->vtx[a].x; nby[b] += m->vtx[a].y; nbz[b] += m->vtx[a].z; nbcnt[b]++;
		}
	}

	for (uint32_t i = 0; i < nv; i++) {
		float l = sqrtf(nx[i] * nx[i] + ny[i] * ny[i] + nz[i] * nz[i]);
		if (l > 1e-7f) {
			float inv = 1.0f / l;
			nx[i] *= inv; ny[i] *= inv; nz[i] *= inv;
		} else {
			nx[i] = 0.0f; ny[i] = 0.0f; nz[i] = 1.0f;
		}
		if (nbcnt[i] > 0u) {
			float inv = 1.0f / (float)nbcnt[i];
			float vx = m->vtx[i].x - nbx[i] * inv;
			float vy = m->vtx[i].y - nby[i] * inv;
			float vz = m->vtx[i].z - nbz[i] * inv;
			/* Concavity: dot(V - avg_nbr, N) < 0 in valleys/creases */
			float conc = vx * nx[i] + vy * ny[i] + vz * nz[i];
			float ao = 0.94f + mob_clampf(conc * 18.0f, -0.26f, 0.06f);
			vao[i] = mob_clampf(ao, 0.64f, 1.0f);
		} else {
			vao[i] = 0.94f;
		}
	}

	/* 2. Emit deduplicated vertices per (topo_vtx, quant_uv, mat, pal, tile, scale) */
	typedef struct {
		uint16_t topo;
		int16_t  qu, qv;
		uint8_t  mat_id, pal_slot, uv_tile, uv_scale16;
		uint16_t out_idx;
		uint8_t  used;
	} emit_key_t;

	uint32_t ek_cap = 128u;
	while (ek_cap < nv * 4u) ek_cap *= 2u;
	uint32_t ek_mask = ek_cap - 1u;
	emit_key_t *ek = (emit_key_t *)calloc(ek_cap, sizeof(*ek));
	if (!ek) {
		free(nx); free(ny); free(nz);
		free(nbx); free(nby); free(nbz); free(nbcnt); free(vao);
		return -1;
	}

	for (uint32_t q = 0; q < nq; q++) {
		const mob_sd_quad_t *qd = &m->quads[q];
		uint16_t out_i[4];
		float ao_mul = (float)qd->ao_bias * (1.0f / 255.0f);
		float uv_sc  = (float)qd->uv_scale16 * (1.0f / 16.0f);
		int ok = 1;

		for (int c = 0; c < 4; c++) {
			uint16_t tv = qd->v[c];
			int16_t  qu = (int16_t)lrintf(qd->u[c]  * 4096.0f);
			int16_t  qv = (int16_t)lrintf(qd->vv[c] * 4096.0f);
			uint32_t h = ((uint32_t)tv * 2654435761u) ^ ((uint32_t)(uint16_t)qu * 40503u) ^
			             ((uint32_t)(uint16_t)qv * 12289u) ^ ((uint32_t)qd->mat_id << 8) ^
			             ((uint32_t)qd->pal_slot << 16) ^ ((uint32_t)qd->uv_tile << 24);
			uint32_t sl = (h ^ (h >> 16)) & ek_mask;
			for (;;) {
				if (!ek[sl].used) {
					if (dst->vtx_count >= dst->max_vtx) { ok = 0; break; }
					const mob_sd_vtx_t *sv = &m->vtx[tv];
					uint16_t oi = (uint16_t)dst->vtx_count++;
					mob_vtx3d_t *dv = &dst->vtx[oi];
					memset(dv, 0, sizeof(*dv));
					dv->x = sv->x; dv->y = sv->y; dv->z = sv->z;
					dv->nx = nx[tv]; dv->ny = ny[tv]; dv->nz = nz[tv];
					dv->r = sv->r; dv->g = sv->g; dv->b = sv->b;
					dv->ao = mob_clampf(vao[tv] * ao_mul, 0.42f, 1.0f);
					dv->bone_idx = sv->bone0;
					dv->bone_idx2 = sv->bone1;
					dv->bone_weight = mob_clampf(sv->bone_w, 0.01f, 1.0f);
					dv->mat_id = qd->mat_id;
					if (qd->pal_slot == MOB_PAL_VENTRAL_BASE) {
						float vt = mob_clampf((-nz[tv] - 0.05f) * 1.15f, 0.0f, 1.0f);
						dv->pal_slot = (vt > 0.02f)
						             ? (uint8_t)(MOB_PAL_VENTRAL_BASE + (uint32_t)(vt * 239.0f + 0.5f))
						             : MOB_PAL_PRIMARY;
					} else {
						dv->pal_slot = qd->pal_slot;
					}
					dv->u = qd->u[c];
					dv->v = qd->vv[c];
					dv->uv_tile = qd->uv_tile;
					dv->surf_flags = sv->surf_flags;
					dv->aux0 = sv->aux0;
					dv->aux1 = 0u;
					dv->uv_scale = uv_sc;

					ek[sl].topo       = tv;
					ek[sl].qu         = qu;
					ek[sl].qv         = qv;
					ek[sl].mat_id     = qd->mat_id;
					ek[sl].pal_slot   = qd->pal_slot;
					ek[sl].uv_tile    = qd->uv_tile;
					ek[sl].uv_scale16 = qd->uv_scale16;
					ek[sl].out_idx    = oi;
					ek[sl].used       = 1u;
					out_i[c]          = oi;
					break;
				}
				if (ek[sl].topo == tv && ek[sl].qu == qu && ek[sl].qv == qv &&
				    ek[sl].mat_id == qd->mat_id && ek[sl].pal_slot == qd->pal_slot &&
				    ek[sl].uv_tile == qd->uv_tile && ek[sl].uv_scale16 == qd->uv_scale16) {
					out_i[c] = ek[sl].out_idx;
					break;
				}
				sl = (sl + 1u) & ek_mask;
			}
			if (!ok) break;
		}
		if (!ok || dst->idx_count + 6u > dst->max_idx)
			break;
		/* Split quad into 2 CCW triangles along shorter diagonal for smoother silhouette */
		const mob_sd_vtx_t *p0 = &m->vtx[qd->v[0]];
		const mob_sd_vtx_t *p1 = &m->vtx[qd->v[1]];
		const mob_sd_vtx_t *p2 = &m->vtx[qd->v[2]];
		const mob_sd_vtx_t *p3 = &m->vtx[qd->v[3]];
		float d02 = (p2->x - p0->x) * (p2->x - p0->x) + (p2->y - p0->y) * (p2->y - p0->y) + (p2->z - p0->z) * (p2->z - p0->z);
		float d13 = (p3->x - p1->x) * (p3->x - p1->x) + (p3->y - p1->y) * (p3->y - p1->y) + (p3->z - p1->z) * (p3->z - p1->z);
		if (d02 <= d13) {
			dst->idx[dst->idx_count++] = out_i[0];
			dst->idx[dst->idx_count++] = out_i[1];
			dst->idx[dst->idx_count++] = out_i[2];
			dst->idx[dst->idx_count++] = out_i[0];
			dst->idx[dst->idx_count++] = out_i[2];
			dst->idx[dst->idx_count++] = out_i[3];
		} else {
			dst->idx[dst->idx_count++] = out_i[0];
			dst->idx[dst->idx_count++] = out_i[1];
			dst->idx[dst->idx_count++] = out_i[3];
			dst->idx[dst->idx_count++] = out_i[1];
			dst->idx[dst->idx_count++] = out_i[2];
			dst->idx[dst->idx_count++] = out_i[3];
		}
	}

	free(ek);
	free(nx); free(ny); free(nz);
	free(nbx); free(nby); free(nbz); free(nbcnt); free(vao);
	return 0;
}

/* =========================================================================
 * Parametric Cage Builders (Lofted Anatomical Rings & Creased Shells)
 * ========================================================================= */

typedef struct {
	float   cx, cy, cz;   /* ring center */
	float   rx, ry, rz;   /* radial extents along ring's (right, fwd, up) or (X, Y, Z) */
	float   v_coord;      /* V UV coordinate along loft */
	uint8_t bone0;
	uint8_t bone1;
	float   bone_w;
	uint8_t crease_ring;  /* crease sharpness along this ring's circumferential edges */
	uint8_t mat_id;       /* material for band starting at this ring */
	uint8_t pal_slot;
	uint8_t uv_tile;
	float   uv_scale;
	float   r, g, b;
	float   ao_bias;
	/* Optional asymmetric shaping (positive = bulge forward/dorsal, negative = flatten) */
	float   fwd_asym;     /* extra +Y / -Y asymmetry factor */
	float   chest_pinch;  /* pinch lateral silhouette slightly */
} mob_sd_ring_t;

/* Loft a closed watertight quad tube along rings oriented around an arbitrary axis
 * (axis_mode: 0 = Z-vertical rings in XY plane; 1 = Y-forward rings in XZ plane;
 *  2 = X-lateral rings in YZ plane).
 * Requires n_sides == 8 (standard clean quad-cap topology: 2x2 cap grid or 4-quad cap!). */
static inline int
mob_sd_add_loft8(mob_sd_mesh_t *m, const mob_sd_ring_t *rings, int n_rings,
                 int axis_mode, int cap_start, int cap_end)
{
	if (!m || !rings || n_rings < 2) return -1;
	const int S = 8;

	uint16_t *ring_v = (uint16_t *)malloc((size_t)(n_rings * S) * sizeof(uint16_t));
	if (!ring_v) return -1;

	for (int r = 0; r < n_rings; r++) {
		const mob_sd_ring_t *rg = &rings[r];
		float col_r = (rg->r > 0.0f) ? rg->r : 1.0f;
		float col_g = (rg->g > 0.0f) ? rg->g : 1.0f;
		float col_b = (rg->b > 0.0f) ? rg->b : 1.0f;
		for (int s = 0; s < S; s++) {
			float ang = (float)s * (6.28318530717958647692f / (float)S);
			float ca = cosf(ang);
			float sa = sinf(ang);
			/* Subtle anatomical sculpting modulation */
			float mod = 1.0f + rg->fwd_asym * sa - rg->chest_pinch * (ca * ca * sa);
			float px, py, pz;
			if (axis_mode == 0) {
				/* Vertical (Z-up) ring in XY plane: ang=0 is +X, ang=pi/2 is +Y (front) */
				px = rg->cx + ca * rg->rx * mod;
				py = rg->cy + sa * rg->ry * mod;
				pz = rg->cz;
			} else if (axis_mode == 1) {
				/* Horizontal (Y-forward) ring in XZ plane: ang=0 is +X, ang=pi/2 is +Z (dorsal) */
				px = rg->cx + ca * rg->rx * mod;
				py = rg->cy;
				pz = rg->cz + sa * rg->rz * mod;
			} else {
				/* Lateral (X-outward) ring in YZ plane: ang=0 is +Y (front), ang=pi/2 is +Z (up) */
				px = rg->cx;
				py = rg->cy + ca * rg->ry * mod;
				pz = rg->cz + sa * rg->rz * mod;
			}
			ring_v[r * S + s] = mob_sd_add_vtx(m, px, py, pz,
				rg->bone0, rg->bone1, rg->bone_w, col_r, col_g, col_b);
		}
	}

	/* Detect winding sign once from overall loft progression direction */
	float d_axis_all = (axis_mode == 0) ? (rings[n_rings - 1].cz - rings[0].cz)
	                 : (axis_mode == 1) ? (rings[n_rings - 1].cy - rings[0].cy)
	                                    : (rings[n_rings - 1].cx - rings[0].cx);
	int flip = (axis_mode == 1) ? (d_axis_all >= 0.0f) : (d_axis_all < 0.0f);

	/* Connect adjacent rings with outward-facing CCW quads & continuous per-corner UVs */
	for (int r = 0; r < n_rings - 1; r++) {
		const mob_sd_ring_t *rg = &rings[r];
		const mob_sd_ring_t *rn = &rings[r + 1];
		float ao = (rg->ao_bias > 0.01f) ? rg->ao_bias : 1.0f;
		float sc = (rg->uv_scale > 0.01f) ? rg->uv_scale : 1.0f;

		for (int s = 0; s < S; s++) {
			int sn = (s + 1) % S;
			uint16_t a0 = ring_v[r * S + s];
			uint16_t a1 = ring_v[r * S + sn];
			uint16_t b0 = ring_v[(r + 1) * S + s];
			uint16_t b1 = ring_v[(r + 1) * S + sn];
			float u0 = (float)s / (float)S;
			float u1 = (float)(s + 1) / (float)S;
			float v0 = rg->v_coord;
			float v1 = rn->v_coord;

			if (!flip) {
				float u4[4]  = { u0, u1, u1, u0 };
				float vv4[4] = { v0, v0, v1, v1 };
				uint8_t cr[4] = { rg->crease_ring, 0u, rn->crease_ring, 0u };
				mob_sd_add_quad(m, a0, a1, b1, b0, u4, vv4, cr,
					rg->mat_id, rg->pal_slot, rg->uv_tile, sc, ao);
			} else {
				float u4[4]  = { u0, u0, u1, u1 };
				float vv4[4] = { v0, v1, v1, v0 };
				uint8_t cr[4] = { 0u, rn->crease_ring, 0u, rg->crease_ring };
				mob_sd_add_quad(m, a0, b0, b1, a1, u4, vv4, cr,
					rg->mat_id, rg->pal_slot, rg->uv_tile, sc, ao);
			}
		}
	}

	/* Watertight all-quad end-caps for an 8-gon ring: 1 center vertex + 4 quads around it! */
	if (cap_start) {
		const mob_sd_ring_t *rg = &rings[0];
		float col_r = (rg->r > 0.0f) ? rg->r : 1.0f;
		float col_g = (rg->g > 0.0f) ? rg->g : 1.0f;
		float col_b = (rg->b > 0.0f) ? rg->b : 1.0f;
		uint16_t cv = mob_sd_add_vtx(m, rg->cx, rg->cy, rg->cz,
			rg->bone0, rg->bone1, rg->bone_w, col_r, col_g, col_b);
		float ao = (rg->ao_bias > 0.01f) ? rg->ao_bias : 1.0f;
		float sc = (rg->uv_scale > 0.01f) ? rg->uv_scale : 1.0f;
		for (int k = 0; k < 4; k++) {
			int s0 = k * 2;
			int s1 = s0 + 1;
			int s2 = (s0 + 2) % S;
			uint16_t p0 = ring_v[s0], p1 = ring_v[s1], p2 = ring_v[s2];
			float u4[4]  = { 0.5f, (float)s2 / 8.0f, (float)s1 / 8.0f, (float)s0 / 8.0f };
			float vv4[4] = { rg->v_coord, rg->v_coord, rg->v_coord, rg->v_coord };
			uint8_t cr[4] = { 0u, rg->crease_ring, rg->crease_ring, 0u };
			if (!flip) {
				mob_sd_add_quad(m, cv, p2, p1, p0, u4, vv4, cr,
					rg->mat_id, rg->pal_slot, rg->uv_tile, sc, ao);
			} else {
				float u4f[4] = { 0.5f, (float)s0 / 8.0f, (float)s1 / 8.0f, (float)s2 / 8.0f };
				mob_sd_add_quad(m, cv, p0, p1, p2, u4f, vv4, cr,
					rg->mat_id, rg->pal_slot, rg->uv_tile, sc, ao);
			}
		}
	}

	if (cap_end) {
		const mob_sd_ring_t *rg = &rings[n_rings - 1];
		float col_r = (rg->r > 0.0f) ? rg->r : 1.0f;
		float col_g = (rg->g > 0.0f) ? rg->g : 1.0f;
		float col_b = (rg->b > 0.0f) ? rg->b : 1.0f;
		uint16_t cv = mob_sd_add_vtx(m, rg->cx, rg->cy, rg->cz,
			rg->bone0, rg->bone1, rg->bone_w, col_r, col_g, col_b);
		float ao = (rg->ao_bias > 0.01f) ? rg->ao_bias : 1.0f;
		float sc = (rg->uv_scale > 0.01f) ? rg->uv_scale : 1.0f;
		int base = (n_rings - 1) * S;
		for (int k = 0; k < 4; k++) {
			int s0 = k * 2;
			int s1 = s0 + 1;
			int s2 = (s0 + 2) % S;
			uint16_t p0 = ring_v[base + s0], p1 = ring_v[base + s1], p2 = ring_v[base + s2];
			float vv4[4] = { rg->v_coord, rg->v_coord, rg->v_coord, rg->v_coord };
			uint8_t cr[4] = { 0u, rg->crease_ring, rg->crease_ring, 0u };
			if (!flip) {
				float u4[4] = { 0.5f, (float)s0 / 8.0f, (float)s1 / 8.0f, (float)s2 / 8.0f };
				mob_sd_add_quad(m, cv, p0, p1, p2, u4, vv4, cr,
					rg->mat_id, rg->pal_slot, rg->uv_tile, sc, ao);
			} else {
				float u4f[4] = { 0.5f, (float)s2 / 8.0f, (float)s1 / 8.0f, (float)s0 / 8.0f };
				mob_sd_add_quad(m, cv, p2, p1, p0, u4f, vv4, cr,
					rg->mat_id, rg->pal_slot, rg->uv_tile, sc, ao);
			}
		}
	}

	free(ring_v);
	return 0;
}

/* Add a closed watertight 6-face creased box/shell (subdivides into rounded armor plate,
 * boot cuff, sculpted palm, hoof, or pauldron depending on crease sharpness 0..3). */
static inline int
mob_sd_add_creased_box(mob_sd_mesh_t *m,
                       float cx, float cy, float cz,
                       float hx, float hy, float hz,
                       float taper_top_x, float taper_top_y,
                       uint8_t crease_all,
                       uint8_t b0, uint8_t b1, float bw,
                       uint8_t mat_id, uint8_t pal_slot, uint8_t uv_tile,
                       float uv_scale, float r, float g, float b)
{
	float tx = (taper_top_x > 0.05f) ? taper_top_x : 1.0f;
	float ty = (taper_top_y > 0.05f) ? taper_top_y : 1.0f;
	uint16_t v[8];
	v[0] = mob_sd_add_vtx(m, cx - hx,      cy - hy,      cz - hz, b0, b1, bw, r, g, b);
	v[1] = mob_sd_add_vtx(m, cx + hx,      cy - hy,      cz - hz, b0, b1, bw, r, g, b);
	v[2] = mob_sd_add_vtx(m, cx + hx,      cy + hy,      cz - hz, b0, b1, bw, r, g, b);
	v[3] = mob_sd_add_vtx(m, cx - hx,      cy + hy,      cz - hz, b0, b1, bw, r, g, b);
	v[4] = mob_sd_add_vtx(m, cx - hx * tx, cy - hy * ty, cz + hz, b0, b1, bw, r, g, b);
	v[5] = mob_sd_add_vtx(m, cx + hx * tx, cy - hy * ty, cz + hz, b0, b1, bw, r, g, b);
	v[6] = mob_sd_add_vtx(m, cx + hx * tx, cy + hy * ty, cz + hz, b0, b1, bw, r, g, b);
	v[7] = mob_sd_add_vtx(m, cx - hx * tx, cy + hy * ty, cz + hz, b0, b1, bw, r, g, b);

	static const uint8_t k_faces[6][4] = {
		{ 0, 3, 2, 1 }, /* -Z bottom */
		{ 4, 5, 6, 7 }, /* +Z top    */
		{ 0, 1, 5, 4 }, /* -Y back   */
		{ 2, 3, 7, 6 }, /* +Y front  */
		{ 1, 2, 6, 5 }, /* +X right  */
		{ 3, 0, 4, 7 }  /* -X left   */
	};
	uint8_t cr[4] = { crease_all, crease_all, crease_all, crease_all };
	for (int f = 0; f < 6; f++) {
		if (mob_sd_add_quad(m, v[k_faces[f][0]], v[k_faces[f][1]],
		                    v[k_faces[f][2]], v[k_faces[f][3]],
		                    NULL, NULL, cr, mat_id, pal_slot, uv_tile, uv_scale, 1.0f) != 0)
			return -1;
	}
	return 0;
}

/* Loft a closed watertight 8-sided quad tube along an arbitrary 3D centerline using
 * a twist-free parallel-transport frame (U, V, T) with U x V = T.
 * rx scales along U (lateral), ry scales along V (perpendicular/dorsal).
 * cap_dome_s / cap_dome_e offset cap centers along -T / +T (0 = flat creased cap). */
static inline int
mob_sd_add_tube8(mob_sd_mesh_t *m, const mob_sd_ring_t *rings, int n_rings,
                 float ref_ux, float ref_uy, float ref_uz,
                 float cap_dome_s, float cap_dome_e)
{
	if (!m || !rings || n_rings < 2) return -1;
	const int S = 8;

	uint16_t *ring_v = (uint16_t *)malloc((size_t)(n_rings * S) * sizeof(uint16_t));
	if (!ring_v) return -1;

	/* Initial tangent & orthogonal U */
	float t0x = rings[1].cx - rings[0].cx;
	float t0y = rings[1].cy - rings[0].cy;
	float t0z = rings[1].cz - rings[0].cz;
	float t0l = sqrtf(t0x * t0x + t0y * t0y + t0z * t0z);
	if (t0l > 1e-6f) { t0x /= t0l; t0y /= t0l; t0z /= t0l; }
	else { t0x = 0.0f; t0y = 0.0f; t0z = 1.0f; }

	float ux = ref_ux, uy = ref_uy, uz = ref_uz;
	float du = ux * t0x + uy * t0y + uz * t0z;
	ux -= t0x * du; uy -= t0y * du; uz -= t0z * du;
	float ul = sqrtf(ux * ux + uy * uy + uz * uz);
	if (ul < 1e-5f) {
		if (fabsf(t0z) < 0.85f) { ux = -t0y; uy = t0x; uz = 0.0f; }
		else { ux = 1.0f; uy = 0.0f; uz = -t0x / (fabsf(t0z) > 1e-5f ? t0z : 1.0f); }
		ul = sqrtf(ux * ux + uy * uy + uz * uz);
	}
	if (ul > 1e-6f) { ux /= ul; uy /= ul; uz /= ul; }
	else { ux = 1.0f; uy = 0.0f; uz = 0.0f; }

	float t_start[3] = { t0x, t0y, t0z };
	float t_end[3]   = { t0x, t0y, t0z };

	for (int r = 0; r < n_rings; r++) {
		int r0 = (r > 0) ? (r - 1) : 0;
		int r1 = (r + 1 < n_rings) ? (r + 1) : (n_rings - 1);
		float tx = rings[r1].cx - rings[r0].cx;
		float ty = rings[r1].cy - rings[r0].cy;
		float tz = rings[r1].cz - rings[r0].cz;
		float tl = sqrtf(tx * tx + ty * ty + tz * tz);
		if (tl > 1e-6f) { tx /= tl; ty /= tl; tz /= tl; }
		else { tx = t0x; ty = t0y; tz = t0z; }
		if (r == 0) { t_start[0] = tx; t_start[1] = ty; t_start[2] = tz; }
		if (r == n_rings - 1) { t_end[0] = tx; t_end[1] = ty; t_end[2] = tz; }

		float d_ut = ux * tx + uy * ty + uz * tz;
		ux -= tx * d_ut; uy -= ty * d_ut; uz -= tz * d_ut;
		ul = sqrtf(ux * ux + uy * uy + uz * uz);
		if (ul > 1e-6f) { ux /= ul; uy /= ul; uz /= ul; }
		else { ux = 1.0f; uy = 0.0f; uz = 0.0f; }

		/* V = T x U => U x V = T */
		float vx = ty * uz - tz * uy;
		float vy = tz * ux - tx * uz;
		float vz = tx * uy - ty * ux;

		const mob_sd_ring_t *rg = &rings[r];
		float col_r = (rg->r > 0.0f) ? rg->r : 1.0f;
		float col_g = (rg->g > 0.0f) ? rg->g : 1.0f;
		float col_b = (rg->b > 0.0f) ? rg->b : 1.0f;
		float rx = rg->rx;
		float ry = (rg->ry > 0.0f) ? rg->ry : rg->rz;

		for (int s = 0; s < S; s++) {
			float ang = (float)s * (6.28318530717958647692f / (float)S);
			float ca = cosf(ang), sa = sinf(ang);
			float mod = 1.0f + rg->fwd_asym * sa - rg->chest_pinch * (ca * ca * sa);
			float px = rg->cx + ux * (ca * rx * mod) + vx * (sa * ry * mod);
			float py = rg->cy + uy * (ca * rx * mod) + vy * (sa * ry * mod);
			float pz = rg->cz + uz * (ca * rx * mod) + vz * (sa * ry * mod);
			ring_v[r * S + s] = mob_sd_add_vtx(m, px, py, pz,
				rg->bone0, rg->bone1, rg->bone_w, col_r, col_g, col_b);
		}
	}

	for (int r = 0; r < n_rings - 1; r++) {
		const mob_sd_ring_t *rg = &rings[r];
		const mob_sd_ring_t *rn = &rings[r + 1];
		float ao = (rg->ao_bias > 0.01f) ? rg->ao_bias : 1.0f;
		float sc = (rg->uv_scale > 0.01f) ? rg->uv_scale : 1.0f;
		for (int s = 0; s < S; s++) {
			int sn = (s + 1) % S;
			uint16_t a0 = ring_v[r * S + s];
			uint16_t a1 = ring_v[r * S + sn];
			uint16_t b0 = ring_v[(r + 1) * S + s];
			uint16_t b1 = ring_v[(r + 1) * S + sn];
			float u4[4]  = { (float)s / 8.0f, (float)(s + 1) / 8.0f, (float)(s + 1) / 8.0f, (float)s / 8.0f };
			float vv4[4] = { rg->v_coord, rg->v_coord, rn->v_coord, rn->v_coord };
			uint8_t cr[4] = { rg->crease_ring, 0u, rn->crease_ring, 0u };
			mob_sd_add_quad(m, a0, a1, b1, b0, u4, vv4, cr,
				rg->mat_id, rg->pal_slot, rg->uv_tile, sc, ao);
		}
	}

	/* Start cap (outward -T) */
	{
		const mob_sd_ring_t *rg = &rings[0];
		float col_r = (rg->r > 0.0f) ? rg->r : 1.0f;
		float col_g = (rg->g > 0.0f) ? rg->g : 1.0f;
		float col_b = (rg->b > 0.0f) ? rg->b : 1.0f;
		float r_avg = 0.5f * (rg->rx + ((rg->ry > 0.0f) ? rg->ry : rg->rz));
		float off = cap_dome_s * r_avg;
		uint16_t cv = mob_sd_add_vtx(m,
			rg->cx - t_start[0] * off, rg->cy - t_start[1] * off, rg->cz - t_start[2] * off,
			rg->bone0, rg->bone1, rg->bone_w, col_r, col_g, col_b);
		float ao = (rg->ao_bias > 0.01f) ? rg->ao_bias : 1.0f;
		float sc = (rg->uv_scale > 0.01f) ? rg->uv_scale : 1.0f;
		for (int k = 0; k < 4; k++) {
			int s0 = k * 2, s1 = s0 + 1, s2 = (s0 + 2) % S;
			float u4[4]  = { 0.5f, (float)s2 / 8.0f, (float)s1 / 8.0f, (float)s0 / 8.0f };
			float vv4[4] = { rg->v_coord, rg->v_coord, rg->v_coord, rg->v_coord };
			uint8_t cr[4] = { 0u, rg->crease_ring, rg->crease_ring, 0u };
			mob_sd_add_quad(m, cv, ring_v[s2], ring_v[s1], ring_v[s0],
				u4, vv4, cr, rg->mat_id, rg->pal_slot, rg->uv_tile, sc, ao);
		}
	}

	/* End cap (outward +T) */
	{
		const mob_sd_ring_t *rg = &rings[n_rings - 1];
		float col_r = (rg->r > 0.0f) ? rg->r : 1.0f;
		float col_g = (rg->g > 0.0f) ? rg->g : 1.0f;
		float col_b = (rg->b > 0.0f) ? rg->b : 1.0f;
		float r_avg = 0.5f * (rg->rx + ((rg->ry > 0.0f) ? rg->ry : rg->rz));
		float off = cap_dome_e * r_avg;
		uint16_t cv = mob_sd_add_vtx(m,
			rg->cx + t_end[0] * off, rg->cy + t_end[1] * off, rg->cz + t_end[2] * off,
			rg->bone0, rg->bone1, rg->bone_w, col_r, col_g, col_b);
		float ao = (rg->ao_bias > 0.01f) ? rg->ao_bias : 1.0f;
		float sc = (rg->uv_scale > 0.01f) ? rg->uv_scale : 1.0f;
		int base = (n_rings - 1) * S;
		for (int k = 0; k < 4; k++) {
			int s0 = k * 2, s1 = s0 + 1, s2 = (s0 + 2) % S;
			float u4[4]  = { 0.5f, (float)s0 / 8.0f, (float)s1 / 8.0f, (float)s2 / 8.0f };
			float vv4[4] = { rg->v_coord, rg->v_coord, rg->v_coord, rg->v_coord };
			uint8_t cr[4] = { 0u, rg->crease_ring, rg->crease_ring, 0u };
			mob_sd_add_quad(m, cv, ring_v[base + s0], ring_v[base + s1], ring_v[base + s2],
				u4, vv4, cr, rg->mat_id, rg->pal_slot, rg->uv_tile, sc, ao);
		}
	}

	free(ring_v);
	return 0;
}

/* =========================================================================
 * Milestone 1: Manifold Topology Toolkit (Bridge, Mirror, Profile Loft,
 *              Solid Beveled Shells & Value-Hierarchy Grounding)
 * ========================================================================= */

typedef uint8_t (*mob_sd_bone_swap_fn)(uint8_t bone);

/* Bridge two closed vertex loops of length n into n outward CCW quads.
 * When flip == 0, quad is (a[i], a[i+1], b[i+1], b[i]); when flip != 0, reversed. */
static inline int
mob_sd_bridge_loops(mob_sd_mesh_t *m,
                    const uint16_t *loop_a, const uint16_t *loop_b, int n,
                    int flip, float v0, float v1,
                    uint8_t crease_a, uint8_t crease_b,
                    uint8_t mat_id, uint8_t pal_slot, uint8_t uv_tile,
                    float uv_scale, float ao_bias)
{
	if (!m || !loop_a || !loop_b || n < 3) return -1;
	float sc = (uv_scale > 0.01f) ? uv_scale : 1.0f;
	float ao = (ao_bias > 0.01f) ? ao_bias : 1.0f;
	for (int i = 0; i < n; i++) {
		int in = (i + 1) % n;
		float u0 = (float)i / (float)n;
		float u1 = (float)(i + 1) / (float)n;
		if (!flip) {
			float u4[4]  = { u0, u1, u1, u0 };
			float vv4[4] = { v0, v0, v1, v1 };
			uint8_t cr[4] = { crease_a, 0u, crease_b, 0u };
			if (mob_sd_add_quad(m, loop_a[i], loop_a[in], loop_b[in], loop_b[i],
			                    u4, vv4, cr, mat_id, pal_slot, uv_tile, sc, ao) != 0)
				return -1;
		} else {
			float u4[4]  = { u0, u0, u1, u1 };
			float vv4[4] = { v0, v1, v1, v0 };
			uint8_t cr[4] = { 0u, crease_b, 0u, crease_a };
			if (mob_sd_add_quad(m, loop_a[i], loop_b[i], loop_b[in], loop_a[in],
			                    u4, vv4, cr, mat_id, pal_slot, uv_tile, sc, ao) != 0)
				return -1;
		}
	}
	return 0;
}

/* Mirror a half-cage authored on x >= -eps across the X = 0 symmetry plane.
 * Midline vertices (|x| <= eps) are snapped to x = 0 and shared cleanly (zero seam cracks).
 * Quad winding is reversed so outward CCW normals stay valid; optional bone_swap maps L<->R.
 * When mirror_face_u != 0, quads with uv_tile == MOB_TILE_FACE mirror u -> 1.0 - u. */
static inline int
mob_sd_mirror_x(mob_sd_mesh_t *m, float eps, mob_sd_bone_swap_fn bone_swap,
                int mirror_face_u)
{
	if (!m || m->vtx_count == 0 || m->quad_count == 0)
		return 0;
	uint32_t orig_nv = m->vtx_count;
	uint32_t orig_nq = m->quad_count;
	uint16_t *vmap = (uint16_t *)malloc((size_t)orig_nv * sizeof(uint16_t));
	if (!vmap) return -1;

	for (uint32_t i = 0; i < orig_nv; i++) {
		mob_sd_vtx_t v = m->vtx[i];
		if (fabsf(v.x) <= eps) {
			m->vtx[i].x = 0.0f;
			vmap[i] = (uint16_t)i;
		} else {
			uint8_t b0 = bone_swap ? bone_swap(v.bone0) : v.bone0;
			uint8_t b1 = bone_swap ? bone_swap(v.bone1) : v.bone1;
			vmap[i] = mob_sd_add_vtx_ex(m, -v.x, v.y, v.z,
				b0, b1, v.bone_w, v.r, v.g, v.b, v.surf_flags, v.aux0);
		}
	}

	if (mob_sd_reserve(m, m->vtx_count, orig_nq * 2u) != 0) {
		free(vmap);
		return -1;
	}
	for (uint32_t q = 0; q < orig_nq; q++) {
		mob_sd_quad_t src = m->quads[q];
		/* Reverse winding (0, 3, 2, 1) to preserve outward CCW after X reflection.
		 * Edge mapping: new e0=(v0->v3)=old e3, e1=(v3->v2)=old e2, e2=(v2->v1)=old e1, e3=(v1->v0)=old e0 */
		uint16_t mv[4] = { vmap[src.v[0]], vmap[src.v[3]], vmap[src.v[2]], vmap[src.v[1]] };
		float mu[4]  = { src.u[0],  src.u[3],  src.u[2],  src.u[1] };
		float mvv[4] = { src.vv[0], src.vv[3], src.vv[2], src.vv[1] };
		if (mirror_face_u && src.uv_tile == MOB_TILE_FACE) {
			for (int k = 0; k < 4; k++) mu[k] = 1.0f - mu[k];
		}
		uint8_t mcr[4] = { src.crease[3], src.crease[2], src.crease[1], src.crease[0] };
		float sc = (float)src.uv_scale16 * (1.0f / 16.0f);
		float ao = (float)src.ao_bias * (1.0f / 255.0f);
		if (mob_sd_add_quad(m, mv[0], mv[1], mv[2], mv[3], mu, mvv, mcr,
		                    src.mat_id, src.pal_slot, src.uv_tile, sc, ao) != 0) {
			free(vmap);
			return -1;
		}
	}

	free(vmap);
	return 0;
}

/* Loft an arbitrary N-sided shaped cross-section (n_sides >= 4, even for quad end caps)
 * along a twist-free parallel-transport curve.
 * prof_u[s], prof_v[s] define the normalized cross-section shape in (U, V) plane;
 * if prof_u == NULL or prof_v == NULL, uses standard unit circle.
 * Optional out_start_ring / out_end_ring receive the N vertex indices of the first/last
 * ring when the caller leaves cap_start/cap_end == 0 to weld/bridge into another manifold. */
static inline int
mob_sd_add_profile_loft(mob_sd_mesh_t *m, const mob_sd_ring_t *rings, int n_rings,
                        int n_sides, const float *prof_u, const float *prof_v,
                        const uint8_t *edge_creases,
                        float ref_ux, float ref_uy, float ref_uz,
                        int cap_start, int cap_end,
                        float cap_dome_s, float cap_dome_e,
                        uint16_t *out_start_ring, uint16_t *out_end_ring)
{
	if (!m || !rings || n_rings < 2 || n_sides < 4) return -1;
	uint16_t *ring_v = (uint16_t *)malloc((size_t)(n_rings * n_sides) * sizeof(uint16_t));
	if (!ring_v) return -1;

	float t0x = rings[1].cx - rings[0].cx;
	float t0y = rings[1].cy - rings[0].cy;
	float t0z = rings[1].cz - rings[0].cz;
	float t0l = sqrtf(t0x * t0x + t0y * t0y + t0z * t0z);
	if (t0l > 1e-6f) { t0x /= t0l; t0y /= t0l; t0z /= t0l; }
	else { t0x = 0.0f; t0y = 0.0f; t0z = 1.0f; }

	float ux = ref_ux, uy = ref_uy, uz = ref_uz;
	float du = ux * t0x + uy * t0y + uz * t0z;
	ux -= t0x * du; uy -= t0y * du; uz -= t0z * du;
	float ul = sqrtf(ux * ux + uy * uy + uz * uz);
	if (ul < 1e-5f) {
		if (fabsf(t0z) < 0.85f) { ux = -t0y; uy = t0x; uz = 0.0f; }
		else { ux = 1.0f; uy = 0.0f; uz = -t0x / (fabsf(t0z) > 1e-5f ? t0z : 1.0f); }
		ul = sqrtf(ux * ux + uy * uy + uz * uz);
	}
	if (ul > 1e-6f) { ux /= ul; uy /= ul; uz /= ul; }
	else { ux = 1.0f; uy = 0.0f; uz = 0.0f; }

	float t_start[3] = { t0x, t0y, t0z };
	float t_end[3]   = { t0x, t0y, t0z };

	for (int r = 0; r < n_rings; r++) {
		int r0 = (r > 0) ? (r - 1) : 0;
		int r1 = (r + 1 < n_rings) ? (r + 1) : (n_rings - 1);
		float tx = rings[r1].cx - rings[r0].cx;
		float ty = rings[r1].cy - rings[r0].cy;
		float tz = rings[r1].cz - rings[r0].cz;
		float tl = sqrtf(tx * tx + ty * ty + tz * tz);
		if (tl > 1e-6f) { tx /= tl; ty /= tl; tz /= tl; }
		else { tx = t0x; ty = t0y; tz = t0z; }
		if (r == 0) { t_start[0] = tx; t_start[1] = ty; t_start[2] = tz; }
		if (r == n_rings - 1) { t_end[0] = tx; t_end[1] = ty; t_end[2] = tz; }

		float d_ut = ux * tx + uy * ty + uz * tz;
		ux -= tx * d_ut; uy -= ty * d_ut; uz -= tz * d_ut;
		ul = sqrtf(ux * ux + uy * uy + uz * uz);
		if (ul > 1e-6f) { ux /= ul; uy /= ul; uz /= ul; }
		else { ux = 1.0f; uy = 0.0f; uz = 0.0f; }

		float vx = ty * uz - tz * uy;
		float vy = tz * ux - tx * uz;
		float vz = tx * uy - ty * ux;

		const mob_sd_ring_t *rg = &rings[r];
		float col_r = (rg->r > 0.0f) ? rg->r : 1.0f;
		float col_g = (rg->g > 0.0f) ? rg->g : 1.0f;
		float col_b = (rg->b > 0.0f) ? rg->b : 1.0f;
		float rx = rg->rx;
		float ry = (rg->ry > 0.0f) ? rg->ry : rg->rz;

		for (int s = 0; s < n_sides; s++) {
			float pu, pv;
			if (prof_u && prof_v) {
				pu = prof_u[s];
				pv = prof_v[s];
			} else {
				float ang = (float)s * (6.28318530717958647692f / (float)n_sides);
				pu = cosf(ang);
				pv = sinf(ang);
			}
			float mod = 1.0f + rg->fwd_asym * pv - rg->chest_pinch * (pu * pu * pv);
			float px = rg->cx + ux * (pu * rx * mod) + vx * (pv * ry * mod);
			float py = rg->cy + uy * (pu * rx * mod) + vy * (pv * ry * mod);
			float pz = rg->cz + uz * (pu * rx * mod) + vz * (pv * ry * mod);
			ring_v[r * n_sides + s] = mob_sd_add_vtx(m, px, py, pz,
				rg->bone0, rg->bone1, rg->bone_w, col_r, col_g, col_b);
		}
	}

	for (int r = 0; r < n_rings - 1; r++) {
		const mob_sd_ring_t *rg = &rings[r];
		const mob_sd_ring_t *rn = &rings[r + 1];
		float ao = (rg->ao_bias > 0.01f) ? rg->ao_bias : 1.0f;
		float sc = (rg->uv_scale > 0.01f) ? rg->uv_scale : 1.0f;
		for (int s = 0; s < n_sides; s++) {
			int sn = (s + 1) % n_sides;
			uint8_t lc0 = edge_creases ? edge_creases[s] : 0u;
			uint8_t lc1 = edge_creases ? edge_creases[sn] : 0u;
			float u4[4]  = { (float)s / (float)n_sides, (float)(s + 1) / (float)n_sides,
			                 (float)(s + 1) / (float)n_sides, (float)s / (float)n_sides };
			float vv4[4] = { rg->v_coord, rg->v_coord, rn->v_coord, rn->v_coord };
			uint8_t cr[4] = { rg->crease_ring, lc1, rn->crease_ring, lc0 };
			mob_sd_add_quad(m, ring_v[r * n_sides + s], ring_v[r * n_sides + sn],
			                ring_v[(r + 1) * n_sides + sn], ring_v[(r + 1) * n_sides + s],
			                u4, vv4, cr, rg->mat_id, rg->pal_slot, rg->uv_tile, sc, ao);
		}
	}

	/* Watertight all-quad end caps for 4-gon (single quad) or even >= 6 (center + n/2 quads) */
	if (cap_start) {
		const mob_sd_ring_t *rg = &rings[0];
		float ao = (rg->ao_bias > 0.01f) ? rg->ao_bias : 1.0f;
		float sc = (rg->uv_scale > 0.01f) ? rg->uv_scale : 1.0f;
		if (n_sides == 4) {
			float u4[4] = { 0.0f, 0.0f, 1.0f, 1.0f };
			float vv4[4] = { rg->v_coord, rg->v_coord, rg->v_coord, rg->v_coord };
			uint8_t cr[4] = { rg->crease_ring, rg->crease_ring, rg->crease_ring, rg->crease_ring };
			mob_sd_add_quad(m, ring_v[0], ring_v[3], ring_v[2], ring_v[1],
			                u4, vv4, cr, rg->mat_id, rg->pal_slot, rg->uv_tile, sc, ao);
		} else if ((n_sides & 1) == 0) {
			float col_r = (rg->r > 0.0f) ? rg->r : 1.0f;
			float col_g = (rg->g > 0.0f) ? rg->g : 1.0f;
			float col_b = (rg->b > 0.0f) ? rg->b : 1.0f;
			float r_avg = 0.5f * (rg->rx + ((rg->ry > 0.0f) ? rg->ry : rg->rz));
			float off = cap_dome_s * r_avg;
			uint16_t cv = mob_sd_add_vtx(m,
				rg->cx - t_start[0] * off, rg->cy - t_start[1] * off, rg->cz - t_start[2] * off,
				rg->bone0, rg->bone1, rg->bone_w, col_r, col_g, col_b);
			int nq = n_sides / 2;
			for (int k = 0; k < nq; k++) {
				int s0 = k * 2, s1 = s0 + 1, s2 = (s0 + 2) % n_sides;
				float u4[4] = { 0.5f, (float)s2 / (float)n_sides,
				                (float)s1 / (float)n_sides, (float)s0 / (float)n_sides };
				float vv4[4] = { rg->v_coord, rg->v_coord, rg->v_coord, rg->v_coord };
				uint8_t cr[4] = { 0u, rg->crease_ring, rg->crease_ring, 0u };
				mob_sd_add_quad(m, cv, ring_v[s2], ring_v[s1], ring_v[s0],
				                u4, vv4, cr, rg->mat_id, rg->pal_slot, rg->uv_tile, sc, ao);
			}
		}
	}

	if (cap_end) {
		const mob_sd_ring_t *rg = &rings[n_rings - 1];
		float ao = (rg->ao_bias > 0.01f) ? rg->ao_bias : 1.0f;
		float sc = (rg->uv_scale > 0.01f) ? rg->uv_scale : 1.0f;
		int base = (n_rings - 1) * n_sides;
		if (n_sides == 4) {
			float u4[4] = { 0.0f, 1.0f, 1.0f, 0.0f };
			float vv4[4] = { rg->v_coord, rg->v_coord, rg->v_coord, rg->v_coord };
			uint8_t cr[4] = { rg->crease_ring, rg->crease_ring, rg->crease_ring, rg->crease_ring };
			mob_sd_add_quad(m, ring_v[base + 0], ring_v[base + 1], ring_v[base + 2], ring_v[base + 3],
			                u4, vv4, cr, rg->mat_id, rg->pal_slot, rg->uv_tile, sc, ao);
		} else if ((n_sides & 1) == 0) {
			float col_r = (rg->r > 0.0f) ? rg->r : 1.0f;
			float col_g = (rg->g > 0.0f) ? rg->g : 1.0f;
			float col_b = (rg->b > 0.0f) ? rg->b : 1.0f;
			float r_avg = 0.5f * (rg->rx + ((rg->ry > 0.0f) ? rg->ry : rg->rz));
			float off = cap_dome_e * r_avg;
			uint16_t cv = mob_sd_add_vtx(m,
				rg->cx + t_end[0] * off, rg->cy + t_end[1] * off, rg->cz + t_end[2] * off,
				rg->bone0, rg->bone1, rg->bone_w, col_r, col_g, col_b);
			int nq = n_sides / 2;
			for (int k = 0; k < nq; k++) {
				int s0 = k * 2, s1 = s0 + 1, s2 = (s0 + 2) % n_sides;
				float u4[4] = { 0.5f, (float)s0 / (float)n_sides,
				                (float)s1 / (float)n_sides, (float)s2 / (float)n_sides };
				float vv4[4] = { rg->v_coord, rg->v_coord, rg->v_coord, rg->v_coord };
				uint8_t cr[4] = { 0u, rg->crease_ring, rg->crease_ring, 0u };
				mob_sd_add_quad(m, cv, ring_v[base + s0], ring_v[base + s1], ring_v[base + s2],
				                u4, vv4, cr, rg->mat_id, rg->pal_slot, rg->uv_tile, sc, ao);
			}
		}
	}

	if (out_start_ring) {
		for (int s = 0; s < n_sides; s++) out_start_ring[s] = ring_v[s];
	}
	if (out_end_ring) {
		int base = (n_rings - 1) * n_sides;
		for (int s = 0; s < n_sides; s++) out_end_ring[s] = ring_v[base + s];
	}

	free(ring_v);
	return 0;
}

/* Emit a closed watertight solid thin-walled curved shell from an (nu x nv) outer surface grid.
 * Grid indexing: pts[(iv * nu + iu) * 3 + 0..2].
 * Outer winding: quad (iu, iv) -> (iu+1, iv) -> (iu+1, iv+1) -> (iu, iv+1) must be outward CCW.
 * If wrap_u != 0, wraps closed around U (e.g. collar, belt, breastplate, boot cuff, helm).
 * Inner surface is offset by -thickness along smoothed grid normals and stitched with
 * creased beveled rims (crease_rim). */
static inline int
mob_sd_add_beveled_shell(mob_sd_mesh_t *m,
                         const float *pts, int nu, int nv, int wrap_u,
                         float thickness, uint8_t crease_rim,
                         uint8_t b0, uint8_t b1, float bw,
                         uint8_t mat_id, uint8_t pal_slot, uint8_t uv_tile,
                         float uv_scale, float r, float g, float b,
                         float outer_ao, float inner_ao)
{
	if (!m || !pts || nu < 2 || nv < 2 || thickness <= 1e-5f) return -1;
	int ntot = nu * nv;
	float *nx = (float *)calloc((size_t)ntot, sizeof(float));
	float *ny = (float *)calloc((size_t)ntot, sizeof(float));
	float *nz = (float *)calloc((size_t)ntot, sizeof(float));
	uint16_t *v_out = (uint16_t *)malloc((size_t)ntot * sizeof(uint16_t));
	uint16_t *v_in  = (uint16_t *)malloc((size_t)ntot * sizeof(uint16_t));
	if (!nx || !ny || !nz || !v_out || !v_in) {
		free(nx); free(ny); free(nz); free(v_out); free(v_in);
		return -1;
	}

	int u_quads = wrap_u ? nu : (nu - 1);
	for (int iv = 0; iv < nv - 1; iv++) {
		for (int iu = 0; iu < u_quads; iu++) {
			int iu1 = (iu + 1) % nu;
			int i00 = iv * nu + iu;
			int i10 = iv * nu + iu1;
			int i11 = (iv + 1) * nu + iu1;
			int i01 = (iv + 1) * nu + iu;
			const float *p00 = &pts[i00 * 3];
			const float *p10 = &pts[i10 * 3];
			const float *p11 = &pts[i11 * 3];
			const float *p01 = &pts[i01 * 3];
			float d1x = p11[0] - p00[0], d1y = p11[1] - p00[1], d1z = p11[2] - p00[2];
			float d2x = p01[0] - p10[0], d2y = p01[1] - p10[1], d2z = p01[2] - p10[2];
			float fnx = d1y * d2z - d1z * d2y;
			float fny = d1z * d2x - d1x * d2z;
			float fnz = d1x * d2y - d1y * d2x;
			int ids[4] = { i00, i10, i11, i01 };
			for (int k = 0; k < 4; k++) {
				nx[ids[k]] += fnx; ny[ids[k]] += fny; nz[ids[k]] += fnz;
			}
		}
	}

	for (int i = 0; i < ntot; i++) {
		float l = sqrtf(nx[i] * nx[i] + ny[i] * ny[i] + nz[i] * nz[i]);
		if (l > 1e-7f) { nx[i] /= l; ny[i] /= l; nz[i] /= l; }
		else { nx[i] = 0.0f; ny[i] = 1.0f; nz[i] = 0.0f; }
		const float *p = &pts[i * 3];
		v_out[i] = mob_sd_add_vtx(m, p[0], p[1], p[2], b0, b1, bw, r, g, b);
		v_in[i]  = mob_sd_add_vtx(m, p[0] - nx[i] * thickness,
		                             p[1] - ny[i] * thickness,
		                             p[2] - nz[i] * thickness,
		                             b0, b1, bw, r * 0.80f, g * 0.80f, b * 0.80f);
	}

	float sc = (uv_scale > 0.01f) ? uv_scale : 1.0f;
	float oao = (outer_ao > 0.01f) ? outer_ao : 0.96f;
	float iao = (inner_ao > 0.01f) ? inner_ao : 0.62f;

	/* Outer & inner surfaces */
	for (int iv = 0; iv < nv - 1; iv++) {
		float fv0 = (float)iv / (float)(nv - 1);
		float fv1 = (float)(iv + 1) / (float)(nv - 1);
		for (int iu = 0; iu < u_quads; iu++) {
			int iu1 = (iu + 1) % nu;
			float fu0 = (float)iu / (float)u_quads;
			float fu1 = (float)(iu + 1) / (float)u_quads;
			int i00 = iv * nu + iu;
			int i10 = iv * nu + iu1;
			int i11 = (iv + 1) * nu + iu1;
			int i01 = (iv + 1) * nu + iu;
			uint8_t c_bot = (iv == 0) ? crease_rim : 0u;
			uint8_t c_top = (iv == nv - 2) ? crease_rim : 0u;
			uint8_t c_lft = (!wrap_u && iu == 0) ? crease_rim : 0u;
			uint8_t c_rgt = (!wrap_u && iu == u_quads - 1) ? crease_rim : 0u;
			float u4[4]  = { fu0, fu1, fu1, fu0 };
			float vv4[4] = { fv0, fv0, fv1, fv1 };
			uint8_t cro[4] = { c_bot, c_rgt, c_top, c_lft };
			mob_sd_add_quad(m, v_out[i00], v_out[i10], v_out[i11], v_out[i01],
			                u4, vv4, cro, mat_id, pal_slot, uv_tile, sc, oao);
			float u4i[4]  = { fu0, fu0, fu1, fu1 };
			float vv4i[4] = { fv0, fv1, fv1, fv0 };
			uint8_t cri[4] = { c_lft, c_top, c_rgt, c_bot };
			mob_sd_add_quad(m, v_in[i00], v_in[i01], v_in[i11], v_in[i10],
			                u4i, vv4i, cri, mat_id, pal_slot, uv_tile, sc, iao);
		}
	}

	/* Rim stitch: bottom edge (iv = 0) & top edge (iv = nv - 1) */
	for (int iu = 0; iu < u_quads; iu++) {
		int iu1 = (iu + 1) % nu;
		float fu0 = (float)iu / (float)u_quads;
		float fu1 = (float)(iu + 1) / (float)u_quads;
		/* Bottom rim: (in0, in1, out1, out0) */
		{
			int i0 = iu, i1 = iu1;
			float u4[4] = { fu0, fu1, fu1, fu0 };
			float vv4[4] = { 0.0f, 0.0f, 0.02f, 0.02f };
			uint8_t cr[4] = { crease_rim, 0u, crease_rim, 0u };
			mob_sd_add_quad(m, v_in[i0], v_in[i1], v_out[i1], v_out[i0],
			                u4, vv4, cr, mat_id, pal_slot, uv_tile, sc, oao * 0.92f);
		}
		/* Top rim: (out0, out1, in1, in0) */
		{
			int base = (nv - 1) * nu;
			int i0 = base + iu, i1 = base + iu1;
			float u4[4] = { fu0, fu1, fu1, fu0 };
			float vv4[4] = { 0.98f, 0.98f, 1.0f, 1.0f };
			uint8_t cr[4] = { crease_rim, 0u, crease_rim, 0u };
			mob_sd_add_quad(m, v_out[i0], v_out[i1], v_in[i1], v_in[i0],
			                u4, vv4, cr, mat_id, pal_slot, uv_tile, sc, oao * 0.96f);
		}
	}

	/* Left & right side rims when open along U */
	if (!wrap_u) {
		for (int iv = 0; iv < nv - 1; iv++) {
			float fv0 = (float)iv / (float)(nv - 1);
			float fv1 = (float)(iv + 1) / (float)(nv - 1);
			/* Left edge (iu = 0): (out0, out1, in1, in0) */
			{
				int i0 = iv * nu, i1 = (iv + 1) * nu;
				float u4[4] = { 0.0f, 0.0f, 0.02f, 0.02f };
				float vv4[4] = { fv0, fv1, fv1, fv0 };
				uint8_t cr[4] = { crease_rim, 0u, crease_rim, 0u };
				mob_sd_add_quad(m, v_out[i0], v_out[i1], v_in[i1], v_in[i0],
				                u4, vv4, cr, mat_id, pal_slot, uv_tile, sc, oao * 0.92f);
			}
			/* Right edge (iu = nu - 1): (in0, in1, out1, out0) */
			{
				int i0 = iv * nu + (nu - 1), i1 = (iv + 1) * nu + (nu - 1);
				float u4[4] = { 0.98f, 0.98f, 1.0f, 1.0f };
				float vv4[4] = { fv0, fv1, fv1, fv0 };
				uint8_t cr[4] = { crease_rim, 0u, crease_rim, 0u };
				mob_sd_add_quad(m, v_in[i0], v_in[i1], v_out[i1], v_out[i0],
				                u4, vv4, cr, mat_id, pal_slot, uv_tile, sc, oao * 0.92f);
			}
		}
	}

	free(nx); free(ny); free(nz); free(v_out); free(v_in);
	return 0;
}

/* Apply Skyrim-grounded vertical value hierarchy & metallic bevel wear to emitted vertices
 * in range [v_start .. v_end): darker grounded boots/legs, rich torso, focal chest/head lift. */
static inline void
mob_mesh_apply_value_hierarchy(mob_mesh3d_t *m, uint32_t v_start, uint32_t v_end,
                               float z_lo, float z_hi)
{
	if (!m || v_end <= v_start || z_hi <= z_lo + 1e-4f) return;
	float inv_h = 1.0f / (z_hi - z_lo);
	for (uint32_t i = v_start; i < v_end && i < m->vtx_count; i++) {
		mob_vtx3d_t *v = &m->vtx[i];
		if (v->mat_id == MOB_MAT_GLOSS) continue; /* preserve eyes/crystals */
		float h = mob_clampf((v->z - z_lo) * inv_h, 0.0f, 1.0f);
		/* Grounding curve: 0.80 at boots -> 0.96 mid-torso -> 1.05 shoulders/face */
		float val = 0.80f + 0.25f * (h * h * (3.0f - 2.0f * h));
		/* Subtle top-down directional ambient lift for sculpted readable planes */
		float sky_lift = 0.95f + 0.08f * mob_clampf(v->nz, -1.0f, 1.0f);
		float mul = mob_clampf(val * sky_lift, 0.72f, 1.08f);
		v->r = mob_clampf(v->r * mul, 0.04f, 1.0f);
		v->g = mob_clampf(v->g * mul, 0.04f, 1.0f);
		v->b = mob_clampf(v->b * mul, 0.04f, 1.0f);
		v->ao = mob_clampf(v->ao * (0.86f + 0.16f * h), 0.40f, 1.0f);
	}
}

#endif /* ND_MOB_SUBDIV_H */
