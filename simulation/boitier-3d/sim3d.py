"""Simulation géométrique : carte assemblée dans le boîtier v3, presse-étoupes PG et trajets des fils.
Coordonnées boîtier : x vers la droite, y = 0 à la paroi avant (côté borniers Z8-Z14), z = 0 sous le fond."""
import json, math

# ---------------- boîtier (mêmes valeurs que boitier_v3.scad) ----------------
paroi, fond, rail, ent = 2.5, 2.5, 5.0, 6.0
jeu = 8.5 + rail
JY = jeu + 10
CX, CY, CEP = 138.0, 186.5, 1.6
ext_x, ext_y = CX + 2 * jeu + 2 * paroi, CY + 2 * JY + 2 * paroi
ext_z = fond + 33.5
Zb = fond + ent + CEP                      # dessus de la carte
LEVRE_Z = ext_z - 4                        # bas de la lèvre du couvercle, contre les parois
X = lambda px: paroi + jeu + px
Y = lambda py: paroi + JY + (CY - py)
D_FIL = 2.3                                # Ø extérieur d'un fil 0,5 mm² H05V-K
R_MIN = 4 * D_FIL                          # rayon de courbure conseillé (4 × Ø) ≈ 9 mm
R_ABS = 2 * D_FIL                          # en dessous : le fil force sur la borne

# ---------------- presse-étoupes PG (nylon, cotes courantes du commerce) ----------------
#        filetage Ø, longueur filetée, écrou sur plats, épaisseur écrou, saillie extérieure, serrage
PG = {7: (12.5, 8, 16.5, 5, 22, (3, 6.5)), 9: (15.2, 8, 19, 5, 23, (4, 8)), 11: (18.6, 8, 22.5, 5, 25, (5, 10)),
      13.5: (20.4, 9, 26.0, 6, 26, (6, 12)), 16: (22.5, 10, 27, 6, 28, (10, 14)), 19: (24.3, 10, 30, 6, 30, (12, 15))}

# ---------------- composants : boîtes englobantes des empreintes KiCad + hauteurs ----------------
HAUT = {'TerminalBlock': 10.5, 'HLK-5M': 18.0, 'HLK-PM': 15.0, 'RV_Disc': 16.0, 'Fuseholder': 8.5, 'CP_Elec': 7.7,
        'PinSocket': 8.5, 'TO-252': 2.4, 'R_2512': 0.7, 'SMDIP': 4.4, 'SOT-23': 1.1, 'R_0805': 0.6, 'C_0805': 0.9, 'D_SMA': 2.3}
SRC = json.load(open('/home/claude/sim/composants.json'))
comp = []
for c in SRC:
    if c['fp'].startswith('MountingHole') or c['ref'] == 'J5':
        continue
    h = next(v for k, v in HAUT.items() if k in c['fp'])
    comp.append(dict(ref=c['ref'], fp=c['fp'], x0=X(c['x0']), x1=X(c['x1']), y0=Y(c['y1']), y1=Y(c['y0']), z0=Zb, z1=Zb + h))
comp.append(dict(ref='ESP32', fp='DevKitC', x0=X(66.0), x1=X(122.0), y0=Y(108.2), y1=Y(80.2),
                 z0=Zb + 8.5 + 2.5, z1=Zb + 8.5 + 2.5 + 1.6 + 3.2))
carte = dict(ref='carte + rails', x0=X(-rail), x1=X(CX + rail), y0=Y(CY + rail), y1=Y(-rail), z0=fond + ent, z1=Zb)

# ---------------- entrées de fil des borniers (face tournée vers le bord de la carte) ----------------
NOMS = {'J101': ['Z1', 'COM', 'Z2'], 'J103': ['Z3', 'COM', 'Z4'], 'J105': ['Z5', 'COM', 'Z6'], 'J107': ['Z7', 'COM'],
        'J108': ['Z8', 'COM', 'Z9'], 'J110': ['Z10', 'COM', 'Z11'], 'J112': ['Z12', 'COM', 'Z13'], 'J114': ['Z14', 'COM'],
        'J1': ['L', 'N']}
entrees = {}
for c in SRC:
    if c['ref'] in NOMS:
        xs = sorted(p[1] for p in c['pads'])
        haut = c['y0'] < 50                                  # rangée du haut = côté paroi arrière
        ye = Y(c['y0']) if haut else Y(c['y1'])
        for lab, px in zip(NOMS[c['ref']], xs):
            entrees[(c['ref'], lab)] = (X(px), ye, Zb + 4.0)
BAS = [k for k in entrees if k[0] in ('J108', 'J110', 'J112', 'J114')]
HAUTS = [k for k in entrees if k[0] in ('J101', 'J103', 'J105', 'J107')]

COLONNES = [(paroi + 4, paroi + 4), (ext_x - paroi - 4, paroi + 4), (paroi + 4, ext_y - paroi - 4), (ext_x - paroi - 4, ext_y - paroi - 4)]
OBST = [dict(ref='colonne de vis', x0=cx - 4, x1=cx + 4, y0=cy - 4, y1=cy + 4, z0=0, z1=ext_z) for cx, cy in COLONNES]
OBST += [dict(ref='pontet', x0=paroi, x1=paroi + 6, y0=y - 5, y1=y + 5, z0=fond + 12.5, z1=fond + 28.5) for y in (30, 82, 120, 158)]
OBST += [dict(ref='pontet', x0=x - 3.75, x1=x + 3.75, y0=ext_y - paroi - 6, y1=ext_y - paroi, z0=fond + 12.5, z1=fond + 28.5) for x in (50, 84, 105.5, 126.5)]
OBST += comp + [carte]


def gap_box(a, b):
    """distance entre deux boîtes (0 si elles se touchent)"""
    d = [max(b['x0'] - a['x1'], a['x0'] - b['x1'], 0), max(b['y0'] - a['y1'], a['y0'] - b['y1'], 0),
         max(b['z0'] - a['z1'], a['z0'] - b['z1'], 0)]
    return math.sqrt(sum(v * v for v in d))


def presse_etoupe(nom, cote, x, z, t, autres):
    d, L, af, ep, sail, serr = PG[t]
    rc = af / math.sqrt(3)
    prof = L - paroi                                       # saillie intérieure : filetage + écrou
    yw = paroi if cote == 'avant' else ext_y - paroi
    s = 1 if cote == 'avant' else -1
    ecrou = dict(x0=x - rc, x1=x + rc, z0=z - rc, z1=z + rc, y0=min(yw, yw + s * prof), y1=max(yw, yw + s * prof))
    voisins = []
    for o in OBST + autres:
        g = gap_box(ecrou, o)
        if g < 12:
            voisins.append((round(g, 1), o['ref']))
    voisins.sort()
    return dict(nom=nom, cote=cote, x=x, z=z, pg=t, af=af, rc=round(rc, 1), prof=prof, serrage=serr, sail=sail, ecrou=ecrou,
                sol=round(z - rc - fond, 1), levre=round(ext_z - (z + rc), 1),
                cle=round(min([g for g, r in voisins] + [12]), 1), voisins=voisins[:4])


def r_s(h, dx):
    """rayon d'un coude en S (deux arcs égaux) qui décale le fil de dx sur une profondeur h"""
    if dx < 0.5:
        return float('inf')
    return (h * h + dx * dx) / (4 * dx) if dx < h else h / 2


def r_max(dx, h, rc):
    """plus grand rayon de courbure possible pour un fil qui sort du presse-étoupe (axe +y) et entre dans une borne
    décalée de dx, avec h = profondeur libre entre l'écrou et la face du bornier, rc = rayon de l'écrou.
    Deux façons : un S direct dans la profondeur h, ou bien coude → longe l'écrou → redescend vers la paroi
    une fois l'écrou dépassé → coude vers la borne (le couloir entre paroi et bornier fait h + saillie)."""
    best = r_s(h, dx)
    face = h                                     # repère : y = 0 à la sortie de l'écrou
    for i in range(1, 400):
        R = i * 0.05
        if R > h - D_FIL / 2:
            break
        delta = 2 * R - (h - D_FIL / 2)          # descente nécessaire vers la paroi
        if delta <= 0:
            ok = 2 * R <= dx + 1e-9
        else:
            if delta > R * 2 + (PROF_ECROU):     # on ne peut pas descendre plus bas que la paroi
                continue
            ls = math.sqrt(max(delta * (4 * R - delta), 0))
            ok = max(R, rc + D_FIL / 2) + ls + R <= dx
        if ok and R > best if best != float('inf') else False:
            best = R
    return best


PROF_ECROU = 6.0


def dist_box(p, o):
    d = [max(o['x0'] - p[0], p[0] - o['x1'], 0), max(o['y0'] - p[1], p[1] - o['y1'], 0), max(o['z0'] - p[2], p[2] - o['z1'], 0)]
    return math.sqrt(sum(v * v for v in d))


def jeu_chemin(pts, rayon, exclure):
    """plus petite distance entre le fil (ou le faisceau) et un obstacle, le long du trajet"""
    best = (99.0, '')
    for a, b in zip(pts, pts[1:]):
        n = max(2, int(math.dist(a, b) / 1.5))
        for i in range(n + 1):
            t = i / n
            p = [a[j] + (b[j] - a[j]) * t for j in range(3)]
            for o in OBST:
                if o['ref'] in exclure or o['ref'] == 'pontet':
                    continue
                d = dist_box(p, o) - rayon
                if d < best[0]:
                    best = (round(d, 1), o['ref'])
    return best


def fils(pe):
    out = []
    for p in pe:
        yw = paroi if p['cote'] == 'avant' else ext_y - paroi
        s = 1 if p['cote'] == 'avant' else -1
        ys = yw + s * p['prof']
        cibles = [('J1', 'L'), ('J1', 'N')] if p['nom'] == 'secteur' else BAS if p['nom'] == 'Z8-Z14' else HAUTS
        xs_rangee = [entrees[k][0] for k in cibles]
        for k in cibles:
            ex, ey, ez = entrees[k]
            prof_libre = abs(ey - ys) - D_FIL            # profondeur utile entre l'écrou et la face du bornier
            alley = abs(ey - yw)                         # couloir entre la paroi et la face des borniers
            dx = abs(ex - p['x'])
            if p['nom'] == 'Z1-Z7':
                # faisceau Ø 10 : couloir de la paroi gauche puis de la paroi arrière, au-dessus des borniers,
                # puis chaque fil descend contre la paroi et entre dans sa borne (un coude vertical → horizontal)
                yb = ext_y - paroi - 11                     # axe du faisceau, appuyé contre les pontets
                zb = fond + 23.5
                pts = [(p['x'], ys, p['z']), (p['x'], ys + 10, p['z'] + 3), (paroi + 11, paroi + 30, zb),
                       (paroi + 11, yb - 14, zb), (paroi + 25, yb, zb), (ex, yb, zb), (ex, ext_y - paroi - 3, zb - 4),
                       (ex, ext_y - paroi - 3, ez + 4), (ex, ey, ez)]
                R = min(alley - 3 - D_FIL / 2, zb - ez - 4)
                jeu_f = jeu_chemin(pts[:6], 5.0, set())
            elif True:
                # presse-étoupe en face de la rangée de borniers : coude en S dans la profondeur libre
                ym = ys + s * (prof_libre + D_FIL) / 2
                pts = [(p['x'], ys, p['z']), (p['x'], ym, (p['z'] + ez) / 2), (ex, ym, ez), (ex, ey, ez)]
                R = r_max(dx, prof_libre + D_FIL, p['rc'])
                jeu_f = jeu_chemin(pts[1:3], D_FIL / 2, {k[0]})
            else:
                # presse-étoupe à côté de la rangée : les fils longent la paroi, puis un seul coude vers leur borne
                ym = yw + s * (alley - min(alley - D_FIL - 1, 10))
                pts = [(p['x'], ys, p['z']), (p['x'] - math.copysign(8, p['x'] - ex), ym, (p['z'] + ez) / 2), (ex + math.copysign(min(dx, 9), p['x'] - ex), ym, ez), (ex, ym + s * 2, ez), (ex, ey, ez)]
                R = min(abs(ey - ym), dx)
                jeu_f = jeu_chemin(pts[1:3], D_FIL / 2, {k[0]})
            out.append(dict(pe=p['nom'], borne=f"{k[0]} {k[1]}", R=round(R, 1), prof=round(prof_libre, 1), pts=pts, jeu=jeu_f,
                            longueur=round(sum(math.dist(a, b) for a, b in zip(pts, pts[1:])))))
    return out


def scenario(nom, defs):
    pe = []
    for n, cote, x, z, t in defs:
        pe.append(presse_etoupe(n, cote, x, z, t, [dict(ref='presse-étoupe ' + q['nom'], **q['ecrou']) for q in pe]))
    # deuxième passe pour que chaque presse-étoupe voie les autres
    pe = [presse_etoupe(n, cote, x, z, t, [dict(ref='presse-étoupe ' + q['nom'], **q['ecrou']) for q in pe if q['nom'] != n])
          for n, cote, x, z, t in defs]
    return dict(nom=nom, pe=pe, fils=fils(pe))


def defs_actuel():
    return [('secteur', 'arriere', paroi + jeu + 14, fond + 10, 7),
            ('Z1-Z7', 'avant', paroi + jeu + 18, fond + 14.5, 13.5),
            ('Z8-Z14', 'avant', paroi + jeu + 86, fond + 14.5, 13.5)]


def defs_propose(pgf=13.5, x2=68.0, x1=31.0):
    zc = fond + 33.5 / 2
    return [('secteur', 'arriere', X(14.5), zc, 7),
            ('Z1-Z7', 'avant', x1, zc, pgf),
            ('Z8-Z14', 'avant', x2, zc, pgf)]


if __name__ == '__main__':
    import sys
    for nom, d in (('actuel', defs_actuel()), ('gauche', defs_propose()), ('droite', defs_propose(x2=143.0))):
        A = scenario(nom, d)
        print('=====', nom)
        for p in A['pe']:
            print(p['nom'], 'x', round(p['x'], 1), 'sol', p['sol'], 'levre', p['levre'], 'cle', p['cle'], p['voisins'][:3])
        for f in A['fils']:
            if f['pe'] != 'Z1-Z7':
                print(' ', f['pe'], f['borne'], 'R', f['R'], 'prof', f['prof'], 'jeu', f['jeu'])
