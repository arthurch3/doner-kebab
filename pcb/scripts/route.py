#!/usr/bin/python3
# Routeur sur grille 2 couches avec règles d'isolation (BT / HS / HT) pour la carte Affiche LED
import pcbnew, numpy as np, heapq, json, math, sys, time
from scipy.ndimage import distance_transform_edt

RES = 0.2
meta = json.load(open('/home/claude/pcb3/meta.json'))
BW, BH, YBAR = meta['BW'], meta['BH'], meta['YBAR']
NX, NY = int(round(BW / RES)), int(round(BH / RES))
board = pcbnew.LoadBoard('/home/claude/pcb3/affiche_led_placed.kicad_pcb')
MM = pcbnew.FromMM
TOMM = pcbnew.ToMM

CL = {('BT', 'BT'): 0.25, ('BT', 'HS'): 6.0, ('BT', 'HT'): 6.0, ('HS', 'HS'): 0.25, ('HS', 'HT'): 1.6, ('HT', 'HT'): 1.6}
MARGIN = 0.15
WIDTH = {'BT': 0.3, 'HS': 0.4, 'HT': 0.6}
WIDE = {'HT_L': 0.8, 'HT_N': 0.8, 'HT_LF': 0.8, 'HT_HVP': 0.6, 'BT_5V': 0.6, 'BT_5VR': 0.6, 'BT_GND': 0.5, 'HS_P12': 0.5, 'HS_HVM': 0.5}
VIA_D, VIA_DRILL = 0.8, 0.4
EDGE_CL = {'BT': 0.5, 'HS': 0.5, 'HT': 1.0}
CLASSES = ['BT', 'HS', 'HT']


def cl(a, b):
    return CL.get((a, b), CL.get((b, a)))


def cls_of(name):
    return name[:2] if name[:2] in CLASSES else None


# ------------------------------------------------------------------ rasters
ids = {}            # nom de net -> id
idcls = []          # id -> classe
owner = np.full((2, NY, NX), -1, np.int32)
xs = (np.arange(NX) + 0.5) * RES
ys = (np.arange(NY) + 0.5) * RES
XX, YY = np.meshgrid(xs, ys)


def nid(name, c):
    if name not in ids:
        ids[name] = len(idcls)
        idcls.append(c)
    return ids[name]


# bord de carte + fentes
edge = (XX < 0) | (XX > BW) | (YY < 0) | (YY > BH)
for (x0, y0, x1, y1) in meta['slots']:
    edge |= (XX >= x0) & (XX <= x1) & (YY >= y0) & (YY <= y1)
edge_frame = (XX < RES) | (XX > BW - RES) | (YY < RES) | (YY > BH - RES)
edge_mask = edge | edge_frame
DIST_EDGE = distance_transform_edt(~edge_mask) * RES

pads_of = {}        # net -> liste de pads (dict)
mech = np.zeros((NY, NX), bool)


def cells_rect(x0, y0, x1, y1):
    return (XX >= x0) & (XX <= x1) & (YY >= y0) & (YY <= y1)


nc_count = 0
PADC_PRE = {}
for fp in board.GetFootprints():
    for p in fp.Pads():
        bb = p.GetBoundingBox()
        x0, y0, x1, y1 = TOMM(bb.GetLeft()), TOMM(bb.GetTop()), TOMM(bb.GetRight()), TOMM(bb.GetBottom())
        cx, cy = TOMM(p.GetPosition().x), TOMM(p.GetPosition().y)
        if p.GetAttribute() == pcbnew.PAD_ATTRIB_NPTH or fp.GetReference().startswith('H'):
            # trou de fixation : zone interdite rayon 3.2 mm (tête de vis)
            mech |= (XX - cx) ** 2 + (YY - cy) ** 2 <= 3.4 ** 2
            continue
        if p.GetShape() == pcbnew.PAD_SHAPE_CIRCLE or (p.GetShape() == pcbnew.PAD_SHAPE_OVAL and abs(p.GetSize().x - p.GetSize().y) < 1000):
            r = TOMM(p.GetSize().x) / 2
            m = (XX - cx) ** 2 + (YY - cy) ** 2 <= r * r
        else:
            m = cells_rect(x0, y0, x1, y1)
        if not m.any():
            m = cells_rect(cx - RES, cy - RES, cx + RES, cy + RES)
        layers = [l for l, L in enumerate([pcbnew.F_Cu, pcbnew.B_Cu]) if p.IsOnLayer(L)]
        name = p.GetNetname()
        if not name:
            nc_count += 1
            name = '%s_NC%d' % ('BT' if (cx > meta['XB'] and meta['YT'] < cy < meta['YB']) else 'HS', nc_count)
        c = cls_of(name)
        i = nid(name, c)
        for l in layers:
            owner[l][m] = i
        pads_of.setdefault(name, []).append(dict(ref=fp.GetReference(), num=p.GetNumber(), cx=cx, cy=cy,
                                                 mask=m, layers=layers))
        for a, b in zip(*np.nonzero(m)):
            for l in layers:
                PADC_PRE[(name, l, a, b)] = (cx, cy)
DIST_MECH = distance_transform_edt(~mech) * RES

tracks = []   # (net, layer, [(x,y),...], width)
vias = []     # (net, x, y)


def ij(x, y):
    return min(NY - 1, max(0, int(y / RES))), min(NX - 1, max(0, int(x / RES)))


def disk(r):
    k = int(math.ceil(r / RES))
    off = [(dy, dx) for dy in range(-k, k + 1) for dx in range(-k, k + 1) if (dy * dy + dx * dx) * RES * RES <= r * r + 1e-9]
    return off


# ------------------------------------------------------------------ routage d'un net
def free_mask(name):
    c = cls_of(name)
    i = ids[name]
    w = WIDE.get(name, WIDTH[c])
    free = []
    dist_cls = []
    for l in range(2):
        ok = DIST_EDGE >= EDGE_CL[c] + w / 2 + 0.05
        ok &= DIST_MECH >= 0.6 + w / 2
        dl = {}
        for k in CLASSES:
            m = np.zeros((NY, NX), bool)
            sel = np.array([idcls[j] == k for j in range(len(idcls))])
            o = owner[l]
            valid = o >= 0
            m[valid] = sel[o[valid]]
            m &= o != i
            d = distance_transform_edt(~m) * RES if m.any() else np.full((NY, NX), 1e9)
            dl[k] = d
            ok &= d >= cl(c, k) + w / 2 + (0.35 if 'HT' in (c, k) and cl(c, k) < 5 else MARGIN)
        dist_cls.append(dl)
        free.append(ok)
    # contraintes de région : îlot BT = rectangle (XB..BW) x (YT..YB)
    XB_, YT_, YB_ = meta['XB'], meta['YT'], meta['YB']
    if c == 'BT':
        reg = (XX >= XB_ + 2.4) & (YY >= YT_ + 2.4) & (YY <= YB_ - 2.4)
    else:
        reg = (XX <= XB_ - 2.4) | (YY <= YT_ - 2.4) | (YY >= YB_ + 2.4)
    free = [f & reg for f in free]
    via_ok = np.ones((NY, NX), bool)
    for l in range(2):
        for k in CLASSES:
            via_ok &= dist_cls[l][k] >= cl(c, k) + VIA_D / 2 + (0.35 if 'HT' in (c, k) and cl(c, k) < 5 else MARGIN)
    via_ok &= DIST_EDGE >= EDGE_CL[c] + VIA_D / 2 + 0.1
    via_ok &= DIST_MECH >= 1.0
    via_ok &= reg
    return free, via_ok, w


NB8 = [(-1, 0, 1.0), (1, 0, 1.0), (0, -1, 1.0), (0, 1, 1.0), (-1, -1, 1.414), (-1, 1, 1.414), (1, -1, 1.414), (1, 1, 1.414)]


def astar(sources, targets, free, via_ok, lcost, via_cost):
    """sources/targets : sets de (l,iy,ix). Retourne le chemin [(l,iy,ix)...] de source à cible."""
    tl = np.array([(t[1], t[2]) for t in targets])
    # heuristique : distance à la cible la plus proche (échantillonnée)
    samp = tl[:: max(1, len(tl) // 40)]

    def h(iy, ix):
        d = np.min(np.maximum(np.abs(samp[:, 0] - iy), np.abs(samp[:, 1] - ix)) * 1.0)
        return d

    g = {}
    prev = {}
    pq = []
    for s in sources:
        g[s] = 0.0
        heapq.heappush(pq, (h(s[1], s[2]), 0.0, s))
    tset = targets
    n = 0
    while pq:
        f, gc, s = heapq.heappop(pq)
        if gc > g.get(s, 1e18) + 1e-9:
            continue
        if s in tset:
            path = [s]
            while path[-1] in prev:
                path.append(prev[path[-1]])
            return path[::-1]
        n += 1
        if n > 2_500_000:
            return None
        l, y, x = s
        for dy, dx, c in NB8:
            ny, nx = y + dy, x + dx
            if 0 <= ny < NY and 0 <= nx < NX:
                t = (l, ny, nx)
                if not (free[l][ny, nx] or t in tset or t in sources):
                    continue
                if dy and dx and not (free[l][y, nx] or free[l][ny, x]):
                    continue
                ng = gc + c * lcost[l]
                if ng < g.get(t, 1e18):
                    g[t] = ng
                    prev[t] = s
                    heapq.heappush(pq, (ng + h(ny, nx), ng, t))
        if via_ok[y, x]:
            t = (1 - l, y, x)
            if free[1 - l][y, x] or t in tset or t in sources:
                ng = gc + via_cost
                if ng < g.get(t, 1e18):
                    g[t] = ng
                    prev[t] = s
                    heapq.heappush(pq, (ng + h(y, x), ng, t))
    return None


def simplify(pts):
    out = [pts[0]]
    for i in range(1, len(pts) - 1):
        a, b, c = out[-1], pts[i], pts[i + 1]
        if (b[0] - a[0]) * (c[1] - b[1]) - (b[1] - a[1]) * (c[0] - b[0]) != 0:
            out.append(b)
    out.append(pts[-1])
    return out


PADC = PADC_PRE   # (net,l,iy,ix) -> centre du pad


def commit(name, path, w):
    i = ids[name]
    ends = []
    for e in (path[0], path[-1]):
        ends.append(PADC.get((name,) + e))
    seg = [path[0]]
    for a, b in zip(path, path[1:]):
        if a[0] != b[0]:
            vias.append((name, (a[2] + 0.5) * RES, (a[1] + 0.5) * RES))
            for dy, dx in disk(VIA_D / 2):
                for l in range(2):
                    yy, xx = a[1] + dy, a[2] + dx
                    if 0 <= yy < NY and 0 <= xx < NX:
                        owner[l][yy, xx] = i
            if len(seg) > 1:
                tracks.append((name, seg[0][0], simplify([((p[2] + 0.5) * RES, (p[1] + 0.5) * RES) for p in seg]), w))
            seg = [b]
        else:
            seg.append(b)
    if len(seg) > 1:
        tracks.append((name, seg[0][0], simplify([((p[2] + 0.5) * RES, (p[1] + 0.5) * RES) for p in seg]), w))
    for e, c in zip((path[0], path[-1]), ends):
        if c is not None:
            tracks.append((name, e[0], [((e[2] + 0.5) * RES, (e[1] + 0.5) * RES), c], w))
    off = disk(w / 2)
    for (l, y, x) in path:
        for dy, dx in off:
            yy, xx = y + dy, x + dx
            if 0 <= yy < NY and 0 <= xx < NX:
                owner[l][yy, xx] = i


def pad_cells(p, extra=()):
    s = set()
    yy, xx = np.nonzero(p['mask'])
    for l in p['layers']:
        for a, b in zip(yy, xx):
            s.add((l, a, b))
    return s


def route_net(name):
    pads = pads_of[name]
    if len(pads) < 2:
        return True
    free, via_ok, w = free_mask(name)
    c = cls_of(name)
    lcost = [1.0, 1.25] if name not in ('HS_HVM', 'BT_GND') else [1.3, 1.0]
    # arbre : on part du pad le plus à gauche
    order = sorted(range(len(pads)), key=lambda k: (pads[k]['cx'], pads[k]['cy']))
    tree = pad_cells(pads[order[0]])
    remaining = order[1:]
    while remaining:
        # pad restant le plus proche de l'arbre
        tl = np.array([(t[1], t[2]) for t in tree])
        best = min(remaining, key=lambda k: np.min(np.abs(tl[:, 0] - pads[k]['cy'] / RES) + np.abs(tl[:, 1] - pads[k]['cx'] / RES)))
        tgt = pad_cells(pads[best])
        if tgt & tree:
            remaining.remove(best)
            tree |= tgt
            continue
        path = astar(tree, tgt, free, via_ok, lcost, 12.0)
        if path is None:
            print('  ECHEC', name, '->', pads[best]['ref'], pads[best]['num'])
            return False
        commit(name, path, w)
        tree |= set(path) | tgt
        remaining.remove(best)
    return True


ORDER = ['HT_L', 'HT_N', 'HT_LF', 'HT_HVP'] + ['HT_T%d' % k for k in range(1, 15)] + ['HT_M%d' % k for k in range(1, 15)] + \
        ['HT_Z%d' % k for k in range(1, 15)] + ['HS_P12'] + \
        [n % k for k in range(1, 15) for n in ('HS_G%d', 'HS_S%d', 'HS_B%d', 'HS_VO%d')] + ['HS_HVM'] + \
        ['BT_A%d' % k for k in range(1, 15)] + ['BT_IO%d' % g for g in (25, 26, 27, 32, 33, 14, 4, 16, 17, 18, 19, 21, 22, 23)] + \
        ['BT_IO13', 'BT_5VR', 'BT_5V', 'BT_GND']
if __name__ == '__main__':
    t0 = time.time()
    fails = []
    for n in ORDER:
        if n not in pads_of:
            print('net absent', n)
            continue
        ok = route_net(n)
        print('%-10s %s  (%.1fs)' % (n, 'ok' if ok else 'ECHEC', time.time() - t0), flush=True)
        if not ok:
            fails.append(n)
    json.dump(dict(tracks=tracks, vias=vias, fails=fails), open('/home/claude/pcb3/routes.json', 'w'))
    print('FIN', len(tracks), 'pistes', len(vias), 'vias', 'échecs:', fails)
