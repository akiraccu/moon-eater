"""Fighter modelling library. Blender space: metres, +X = character's left, -Y = front, +Z = up."""
import bpy, bmesh, math, json, random
import numpy as np
from mathutils import Vector, Matrix, Quaternion
from mathutils.bvhtree import BVHTree
from mathutils.kdtree import KDTree

V = lambda *a: np.array(a, float)
def unit(v):
    v = np.asarray(v, float); n = np.linalg.norm(v, axis=-1, keepdims=True); return v / np.maximum(n, 1e-9)
def lerp(a, b, t): return a + (b - a) * t
def sstep(a, b, x):
    t = np.clip((np.asarray(x, float) - a) / (b - a), 0, 1); return t * t * (3 - 2 * t)

class Fighter:
    def __init__(self, seed=1):
        bpy.ops.wm.open_mainfile(filepath="K:/art/data/manny.blend")
        self.rng = np.random.default_rng(seed); random.seed(seed)
        self.arm = bpy.data.objects["root"]
        self.src = next(o for o in bpy.data.objects if o.type == 'MESH')
        me = self.src.data
        n = len(me.vertices)
        co = np.empty(n * 3); me.vertices.foreach_get("co", co); co = co.reshape(-1, 3)
        M = np.array(self.src.matrix_world); self.bco = co @ M[:3, :3].T + M[:3, 3]
        no = np.empty(n * 3); me.vertices.foreach_get("normal", no); self.bno = unit(no.reshape(-1, 3))
        self.bfaces = [tuple(p.vertices) for p in me.polygons]
        names = [g.name for g in self.src.vertex_groups]
        self.bw = [{names[g.group]: g.weight for g in v.groups if g.weight > 0.004} for v in me.vertices]
        self.bvh = BVHTree.FromPolygons([tuple(c) for c in self.bco], self.bfaces)
        self.kd = KDTree(n)
        for i, c in enumerate(self.bco): self.kd.insert(c, i)
        self.kd.balance()
        AW = self.arm.matrix_world
        self.bone = {b.name: np.array((AW @ b.matrix_local).translation) for b in self.arm.data.bones}
        # weld map (the mesh is split on seams) so shells stay closed
        self.co, self.fa, self.uv, self.mt, self.wt, self.cr, self.sm = [], [], [], [], [], [], []
        self.nv = 0
        self.mats = []
        self.newbones = []       # (name, parent, head, tail)

    # ---- raw add -------------------------------------------------------------------------
    def mat(self, name):
        if name not in self.mats: self.mats.append(name)
        return self.mats.index(name)
    def add(self, co, faces, mat, weights, uv=None, smooth=True, wear=0.0):
        """co Nx3; faces list of index tuples; weights = dict | list of dict; uv = per-vertex Nx2"""
        co = np.asarray(co, float); n = len(co)
        if isinstance(weights, dict): weights = [weights] * n
        if uv is None: uv = np.stack([co[:, 0] + co[:, 1], co[:, 2]], 1)
        m = self.mat(mat)
        self.co.append(co); self.wt.extend(weights); self.uv.append(np.asarray(uv, float))
        self.cr.append(np.full(n, wear, float) if np.isscalar(wear) else np.asarray(wear, float))
        for f in faces: self.fa.append(tuple(i + self.nv for i in f)); self.mt.append(m); self.sm.append(smooth)
        self.nv += n

    # ---- weights --------------------------------------------------------------------------
    def body_w(self, p, k=6, only=None):
        acc = {}; tot = 0
        for c, i, d in self.kd.find_n(Vector(p), k):
            w = 1 / (d + 0.004); tot += w
            for b, x in self.bw[i].items():
                if only and not any(b.startswith(o) for o in only): continue
                acc[b] = acc.get(b, 0) + x * w
        return norm_w(acc)
    def chain_w(self, p, chain_grid, heads):
        pass

    # ---- body-following shell ----------------------------------------------------------------
    def shell(self, bones, off, mat, thr=0.5, smooth_it=6, zmin=-9, zmax=9, fold=0.0, fold_f=30, keep=None, uvs=6.0, wear=0.0, stretch=None):
        sel = np.array([sum(w for b, w in bw.items() if any(b.startswith(x) for x in bones)) > thr for bw in self.bw])
        sel &= (self.bco[:, 2] > zmin) & (self.bco[:, 2] < zmax)
        if keep is not None: sel &= keep(self.bco)
        faces = [f for f in self.bfaces if all(sel[i] for i in f)]
        # weld by position
        used = sorted({i for f in faces for i in f}); key = {}; remap = {}; pts = []; nrm = []; ws = []
        for i in used:
            k = tuple(np.round(self.bco[i], 4))
            if k not in key: key[k] = len(pts); pts.append(self.bco[i].copy()); nrm.append(self.bno[i].copy()); ws.append(self.bw[i])
            else: nrm[key[k]] = nrm[key[k]] + self.bno[i]
            remap[i] = key[k]
        pts = np.array(pts); nrm = unit(np.array(nrm))
        fs = []; seen = set()
        for f in faces:
            g = tuple(dict.fromkeys(remap[i] for i in f))
            if len(g) >= 3 and tuple(sorted(g)) not in seen: fs.append(g); seen.add(tuple(sorted(g)))
        n = len(pts); nb = [set() for _ in range(n)]
        for f in fs:
            for a, b in zip(f, f[1:] + f[:1]): nb[a].add(b); nb[b].add(a)
        src = np.concatenate([np.full(len(s), i) for i, s in enumerate(nb)]) if n else np.zeros(0, int)
        dst = np.concatenate([np.fromiter(s, int) for s in nb if len(s)]) if n else np.zeros(0, int)
        deg = np.maximum(np.bincount(src, minlength=n), 1)[:, None]
        o = off(pts) if callable(off) else np.full(n, off)
        P = pts + nrm * o[:, None]
        for _ in range(smooth_it):
            L = np.zeros_like(P); np.add.at(L, src, P[dst]); P = lerp(P, L / deg, 0.55)
            d = np.einsum('ij,ij->i', P - pts, nrm); P += nrm * np.maximum(o * 0.8 - d, 0)[:, None]
        N = nrm
        if fold:
            s = np.sin(P[:, 2] * fold_f * 3 + 6 * np.sin(P[:, 0] * fold_f * .6) + 4 * np.sin(P[:, 1] * fold_f * .8)) + .6 * np.sin(P[:, 2] * fold_f * 6.1 + P[:, 0] * 40)
            P += N * (s * fold)[:, None]
        if stretch: P = stretch(P)
        self.add(P, fs, mat, ws, uv=np.stack([(np.arctan2(P[:, 0], -P[:, 1])) * .16 * uvs, P[:, 2] * uvs], 1), wear=wear)
        return P

    # ---- lofts -------------------------------------------------------------------------------
    def loft(self, rings, mat, wfn, closed=True, thick=0.0, uvscale=6.0, smooth=True, wear=0.0, cut=None, cap=False):
        """rings: R x S x 3. thick>0 makes a double-sided slab. cut(r,s)->True drops a quad (tatters)."""
        R = np.asarray(rings, float); nr, ns, _ = R.shape
        seg = np.linalg.norm(np.diff(np.concatenate([R, R[:, :1]], 1) if closed else R, axis=1), axis=2).mean(0)
        u = np.concatenate([[0], np.cumsum(seg)])[:ns]; v = np.concatenate([[0], np.cumsum(np.linalg.norm(np.diff(R, axis=0), axis=2).mean(1))])
        uv = np.stack(np.meshgrid(u, v), -1).reshape(-1, 2) * uvscale
        P = R.reshape(-1, 3); idx = lambda r, s: r * ns + (s % ns)
        flip = False
        if closed:
            cen = R.mean(1); acc = 0.0
            for r in range(nr - 1):
                a, b, c_ = R[r], np.roll(R[r], -1, 0), R[r + 1]; acc += float(np.einsum('ij,ij->', np.cross(b - a, c_ - a), a - cen[r]))
            flip = acc < 0
        q = []
        for r in range(nr - 1):
            for s in range(ns if closed else ns - 1):
                if cut and cut(r, s): continue
                f = (idx(r, s), idx(r, s + 1), idx(r + 1, s + 1), idx(r + 1, s)); q.append(f[::-1] if flip else f)
        W = [wfn(p, i // ns, i % ns) for i, p in enumerate(P)] if callable(wfn) else [wfn] * len(P)
        wr = np.array([wear(i // ns, i % ns) for i in range(len(P))]) if callable(wear) else np.full(len(P), wear)
        if thick <= 0:
            fs = list(q)
            if cap:
                a, b = tuple(idx(0, s) for s in range(ns)), tuple(idx(nr - 1, s) for s in range(ns)); fs += [a, b[::-1]] if flip else [a[::-1], b]
            self.add(P, fs, mat, W, uv, smooth, wr); return
        N = np.zeros_like(P)
        for f in q:
            a, b, c, d = (P[i] for i in f); m = np.cross(c - a, d - b)
            for i in f: N[i] += m
        N = unit(N); P2 = P + N * thick if True else P
        n = len(P); edges = {}
        for f in q:
            for a, b in zip(f, f[1:] + f[:1]): edges[(a, b)] = edges.get((a, b), 0) + 1
        fs = [tuple(i + n for i in f) for f in q] + [f[::-1] for f in q]
        fs += [(a, b, b + n, a + n)[::-1] for (a, b) in edges if (b, a) not in edges]
        self.add(np.concatenate([P, P2]), fs, mat, W + W, np.concatenate([uv, uv]), smooth, np.concatenate([wr, wr]))

    def tube(self, path, rad, mat, wfn, ns=8, flat=1.0, uvscale=6.0, up=None, wear=0.0):
        path = np.asarray(path, float); rad = np.broadcast_to(rad, len(path)); rings = []
        T = unit(np.gradient(path, axis=0)); u = np.asarray(up, float) if up is not None else V(0.13, 0.31, 0.94)
        for i, p in enumerate(path):
            a = unit(np.cross(T[i], u)); b = np.cross(a, T[i])
            th = np.linspace(0, 2 * np.pi, ns, endpoint=False)
            rings.append(p + rad[i] * (np.cos(th)[:, None] * a + np.sin(th)[:, None] * b * flat))
        self.loft(np.array(rings), mat, wfn, True, 0, uvscale, True, wear, cap=True)

    def plate(self, center, right, up, w, h, mat, weights, curve=0.0, thick=0.006, nx=9, ny=4, bulge=0.0, taper=1.0, wear_edge=1.0, uvscale=6.0):
        """curved rectangular plate; curve = bend angle (rad) around `up`."""
        right, up = unit(right), unit(up); nrm = np.cross(right, up); g = []
        for j in range(ny):
            v = j / (ny - 1) - .5; ww = w * lerp(1, taper, .5 - v); r = []
            for i in range(nx):
                s = i / (nx - 1) - .5
                if abs(curve) > 1e-4: R = ww / curve; x = math.sin(s * curve) * R; z = (math.cos(s * curve) - math.cos(curve / 2)) * R
                else: x, z = s * ww, 0
                r.append(center + right * x + up * v * h + nrm * (z + bulge * (.25 - v * v) * 4))
            g.append(r)
        e = lambda r, s: wear_edge if (r in (0, ny - 1) or s in (0, nx - 1)) else 0.1
        self.loft(np.array(g)[::-1], mat, weights, False, thick, uvscale, False, e)

    # ---- radial body probe -------------------------------------------------------------------
    def body_r(self, z, th, cx=0.0, cy=0.0, dflt=.1):
        d = Vector((math.sin(th), -math.cos(th), 0)); o = Vector((cx, cy, z)) + d * .6
        # march from outside in: torso only (ignore arms by limiting the start radius)
        best = dflt; o = Vector((cx, cy, z)) + d * .30
        h = self.bvh.ray_cast(o, -d, .30)
        if h[0] is not None: best = (h[0] - Vector((cx, cy, z))).dot(d)
        return max(best, .02)

    # ---- cloth chains ------------------------------------------------------------------------
    def chain(self, name, parent, pts):
        """bones name_0..n along pts; returns names"""
        out = []
        for j in range(len(pts) - 1):
            n = f"{name}_{j}"; self.newbones.append((n, parent if j == 0 else out[-1], np.array(pts[j]), np.array(pts[j + 1]))); out.append(n)
        return out

    # ---- finish -------------------------------------------------------------------------------
    def build(self, name, colors, body_mat=None, ao_rays=28, ao_dist=.35):
        co = np.concatenate(self.co); uv = np.concatenate(self.uv); wear = np.concatenate(self.cr)
        me = bpy.data.meshes.new(name); me.from_pydata([tuple(c) for c in co], [], self.fa); me.update()
        me.polygons.foreach_set("material_index", self.mt); me.polygons.foreach_set("use_smooth", self.sm)
        for m in self.mats:
            mm = bpy.data.materials.new(m); mm.use_nodes = True; c = colors.get(m, ((.5, .5, .5), .7, 0))
            b = next(x for x in mm.node_tree.nodes if x.type == "BSDF_PRINCIPLED")
            vc = mm.node_tree.nodes.new("ShaderNodeVertexColor"); vc.layer_name = "Col"
            sep = mm.node_tree.nodes.new("ShaderNodeSeparateColor"); mul = mm.node_tree.nodes.new("ShaderNodeMix"); mul.data_type = 'RGBA'; mul.blend_type = 'MULTIPLY'
            lk = mm.node_tree.links.new; lk(vc.outputs[0], sep.inputs[0])
            fac = [s for s in mul.inputs if s.name == 'Factor'][0]; fac.default_value = 1
            A = [s for s in mul.inputs if s.name == 'A' and s.type == 'RGBA'][0]; B = [s for s in mul.inputs if s.name == 'B' and s.type == 'RGBA'][0]
            A.default_value = (*c[0], 1); lk(sep.outputs[0], B); lk([s for s in mul.outputs if s.type == 'RGBA'][0], b.inputs["Base Color"])
            b.inputs["Roughness"].default_value = c[1]; b.inputs["Metallic"].default_value = c[2]
            if len(c) > 3: b.inputs["Emission Color"].default_value = (*c[3], 1); b.inputs["Emission Strength"].default_value = c[4]
            me.materials.append(mm)
        li = np.empty(len(me.loops), int); me.loops.foreach_get("vertex_index", li)
        ul = me.uv_layers.new(name="UVMap"); ul.data.foreach_set("uv", uv[li].ravel())
        bm = bmesh.new(); bm.from_mesh(me); bmesh.ops.recalc_face_normals(bm, faces=[f for f in bm.faces if False]); bm.to_mesh(me); bm.free(); me.update()
        # ambient occlusion baked to vertex colour R, wear in G, height gradient (dirt) in B
        no = np.empty(len(co) * 3); me.vertices.foreach_get("normal", no); no = no.reshape(-1, 3)
        bvh = BVHTree.FromPolygons([tuple(c) for c in co], self.fa)
        rr = self.rng.normal(size=(ao_rays, 3)); rr = unit(rr); ao = np.ones(len(co))
        for i, (p, n) in enumerate(zip(co, no)):
            if not n.any(): continue
            h = 0; o = Vector(p + n * .004)
            for r in rr:
                d = r if r @ n > 0 else -r
                t = bvh.ray_cast(o, Vector(d), ao_dist)
                if t[0] is not None: h += 1 - t[3] / ao_dist
            ao[i] = 1 - h / ao_rays
        ao = np.clip(ao, 0, 1) ** 1.3
        soft = np.zeros(len(co), bool)
        for f, m in zip(self.fa, self.mt):
            if self.mats[m] in ('hair', 'rope', 'scarf'): soft[list(f)] = True
        ao[soft] = .45 + .55 * ao[soft]
        col = np.stack([ao, wear, np.clip(co[:, 2] / 1.8, 0, 1), np.ones(len(co))], 1)
        ca = me.color_attributes.new("Col", 'BYTE_COLOR', 'CORNER'); ca.data.foreach_set("color", col[li].ravel())
        ob = bpy.data.objects.new(name, me); bpy.context.scene.collection.objects.link(ob)
        # bones
        for sd in 'rl':
            h = self.bone['hand_' + sd]; self.newbones.append(('wpn_' + sd, 'hand_' + sd, h, h + V(0, 0, .08)))
        bpy.context.view_layer.objects.active = self.arm; self.arm.select_set(True); bpy.ops.object.mode_set(mode='EDIT')
        eb = self.arm.data.edit_bones; IW = np.array(self.arm.matrix_world.inverted())
        tf = lambda p: Vector(IW[:3, :3] @ p + IW[:3, 3])
        for n, par, h, t in self.newbones:
            b = eb.new(n); b.head = tf(h); b.tail = tf(t); b.roll = 0; b.parent = eb.get(par); b.use_deform = True
            if b.parent is None: print("NOPARENT", n, par)
        bpy.ops.object.mode_set(mode='OBJECT')
        # weights
        bad = [i for i, w in enumerate(self.wt) if not w or sum(w.values()) <= 0]          # FALLBACK: copy the nearest weighted vertex
        if bad:
            P_ = np.array(co); ok = np.array([i for i in range(len(self.wt)) if self.wt[i] and sum(self.wt[i].values()) > 0])
            for i in bad: self.wt[i] = dict(self.wt[int(ok[np.argmin(((P_[ok] - P_[i]) ** 2).sum(1))])])
        groups = {}
        for i, w in enumerate(self.wt):
            w = sorted(norm_w(w).items(), key=lambda x: -x[1])[:8]; s = sum(x for _, x in w) or 1
            for b, x in w: groups.setdefault(b, []).append((i, x / s))
        valid = {b.name for b in self.arm.data.bones}
        for b, l in groups.items():
            if b not in valid: print("BADBONE", b, len(l)); continue
            g = ob.vertex_groups.new(name=b)
            for i, x in l: g.add([i], x, 'REPLACE')
        un = sum(1 for w in self.wt if not w); print("VERTS", len(co), "FACES", len(self.fa), "UNWEIGHTED", un, "BONES+", len(self.newbones))
        bpy.data.objects.remove(self.src, do_unlink=True)
        ob.parent = self.arm; ob.matrix_world = Matrix.Identity(4); md = ob.modifiers.new("Armature", 'ARMATURE'); md.object = self.arm
        self.ob = ob; return ob

def norm_w(w):
    s = sum(w.values()); return {k: v / s for k, v in w.items()} if s > 0 else w
def mixw(a, b, t):
    o = {k: v * (1 - t) for k, v in a.items()}
    for k, v in b.items(): o[k] = o.get(k, 0) + v * t
    return {k: v for k, v in o.items() if v > 1e-4}

def curtain(F, name, parent, fn, nch, nseg, ns, nr, mat, th0, th1, top_w, closed=False, thick=.004, tatter=0.0, uvscale=6.0, wear=0.0, sub_bones=None):
    """Hanging cloth. fn(u, v)->xyz with u along width [0..1], v down [0..1]. nch bone chains, nseg bones each."""
    ch = []
    for c in range(nch):
        u = (c + .5) / nch if closed else c / max(nch - 1, 1)
        ch.append(F.chain(f"{name}_{c}", parent, [fn(u, v) for v in np.linspace(0, 1, nseg + 1)]))
    us = np.linspace(0, 1, ns, endpoint=not closed); vs = np.linspace(0, 1, nr)
    rings = np.array([[fn(u, v) for u in us] for v in vs])
    def w(p, r, s):
        u, v = us[s % ns], vs[r]
        x = (u * nch - .5) if closed else u * max(nch - 1, 1)
        a = math.floor(x); f = x - a; a0 = a % nch if closed else min(max(a, 0), nch - 1); a1 = (a + 1) % nch if closed else min(a0 + 1, nch - 1)
        y = max(v * nseg - .5, 0) if v * nseg > .5 else 0; j = min(int(y), nseg - 1); g = y - j; j1 = min(j + 1, nseg - 1)
        o = {}
        for cc, cw in ((a0, 1 - f), (a1, f)):
            for jj, jw in ((j, 1 - g), (j1, g)):
                b = ch[cc][jj]; o[b] = o.get(b, 0) + cw * jw
        t = 1 - sstep(0, .5 / nseg, v); base = top_w(p) if callable(top_w) else top_w
        return norm_w(mixw(o, base, float(t)))
    rng = F.rng; cut = None
    if tatter > 0:
        k = max(ns // 5, 3); xs = np.linspace(0, 1, k); big = np.interp(us, xs, rng.random(k) ** 1.5)
        spike = np.interp(us, np.linspace(0, 1, ns // 2 + 1), rng.random(ns // 2 + 1) ** 2.2)
        depth = tatter * (.68 * big + .42 * spike)
        if closed: e = np.clip(np.minimum(us, 1 - us) * 12, 0, 1); depth = depth * e + tatter * .2 * (1 - e)
        vv = lambda r, s: vs[r] * (1 - depth[s] * sstep(.15, 1, vs[r]))
        rings = np.array([[fn(us[s], vv(r, s)) for s in range(ns)] for r in range(nr)])
        slit = {int(x): rng.uniform(.62, .85) for x in rng.integers(2, ns - 3, max(1, int(ns * tatter * .22)))}
        cut = lambda r, s: s in slit and vs[r] > slit[s]
        w0 = w
        def w(p, r, s):
            v = vv(r, s % ns); r2 = int(round(v * (nr - 1))); return w0(p, r2, s)
    F.loft(rings, mat, w, closed, thick, uvscale, True, (lambda r, s: float(vs[r] ** 4)) if wear == 0 else wear, cut)
    return ch

def setup_render(target_z=.95, size=900, cam=(0, -4.2, 1.05), key=(2.5, -3, 3.5)):
    sc = bpy.context.scene; sc.render.engine = 'BLENDER_EEVEE'; sc.render.resolution_x = sc.render.resolution_y = size
    sc.render.film_transparent = False
    w = bpy.data.worlds.new("w"); sc.world = w; w.use_nodes = True
    bg = next(n for n in w.node_tree.nodes if n.type == 'BACKGROUND'); bg.inputs[0].default_value = (.055, .065, .085, 1); bg.inputs[1].default_value = 1.0
    c = bpy.data.objects.new("cam", bpy.data.cameras.new("cam")); sc.collection.objects.link(c); sc.camera = c; c.data.lens = 70
    for n, p, e, col in (("k", key, 260, (1, .95, .88)), ("r", (-2.5, 2.6, 3), 420, (.6, .75, 1)), ("f", (-3, -2.5, 1.2), 60, (.7, .8, 1))):
        l = bpy.data.lights.new(n, 'AREA'); l.energy = e; l.size = 1.5; l.color = col; o = bpy.data.objects.new(n, l); o.location = p
        o.rotation_euler = (Vector((0, 0, 1)) - Vector(p)).to_track_quat('-Z', 'Y').to_euler(); sc.collection.objects.link(o)
    return c
def shoot(c, path, frm, at=(0, 0, .95), lens=70):
    c.data.lens = lens; c.location = frm; c.rotation_euler = (Vector(at) - Vector(frm)).to_track_quat('-Z', 'Y').to_euler()
    bpy.context.scene.render.filepath = path; bpy.ops.render.render(write_still=True)

def export(F, name):
    ob = F.ob; arm = F.arm
    bpy.ops.wm.save_as_mainfile(filepath=f"K:/art/data/{name}.blend")
    e = bpy.data.objects.get("SKM_Manny_Simple")
    for o in bpy.data.objects: o.select_set(False)
    ob.select_set(True); arm.select_set(True); bpy.context.view_layer.objects.active = arm
    bpy.ops.export_scene.fbx(filepath=f"K:/art/data/{name}.fbx", use_selection=True, object_types={'ARMATURE', 'MESH'}, add_leaf_bones=False, bake_anim=False,
        primary_bone_axis='Y', secondary_bone_axis='X', mesh_smooth_type='FACE', use_tspace=False, colors_type='LINEAR', use_armature_deform_only=False)
    par = {b.name: (b.parent.name if b.parent else None) for b in arm.data.bones}
    AW = arm.matrix_world; d = {}
    for b in arm.data.bones:
        M = AW @ b.matrix_local; q = M.to_quaternion(); p = M.translation; d[b.name] = dict(p=par[b.name], t=[p.x * 100, -p.y * 100, p.z * 100], q=[-q.x, q.y, -q.z, q.w])
    json.dump(d, open(f"K:/art/data/{name}_bones.json", "w"))
