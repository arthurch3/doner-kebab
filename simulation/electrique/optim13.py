import sim, json, numpy as np, optim as O
from scipy.optimize import linear_sum_assignment
for c, v in {'orange': 2.05, 'rouge': 1.95, 'bleu': 3.1, 'vert': 3.0}.items():       # jeu « réaliste »
    n = 2.0 if c in ('orange', 'rouge') else 2.5
    sim.LED[c] = (n, 0.01 / np.exp(v / (n * 0.02585)))
CAN = [k for k in range(14) if k != 7]                       # Z8 hors service
EL = {'Kebab 1': [(15, 'orange')], 'Kebab 2': [(18, 'orange')], 'Kebab 3': [(18, 'orange')], 'Kebab 4': [(15, 'orange')],
      'Contour 1': [(15, 'bleu')], 'Contour 2': [(15, 'bleu')], 'Contour 3': [(16, 'bleu')], 'Texte DONER': [(70, 'orange')],
      'Texte KEBAB': [(70, 'rouge')], 'Contour broche': [(50, 'orange')], 'Cadre bleu': [(64, 'bleu')], 'Plaques': [(54, 'rouge')],
      'Déco rouge + verte': [(8, 'rouge'), (18, 'vert')]}
ORIG = {'Kebab 1': 0, 'Kebab 2': 1, 'Kebab 3': 2, 'Kebab 4': 3, 'Contour 1': 4, 'Contour 2': 5, 'Contour 3': 6, 'Texte DONER': 7,
        'Texte KEBAB': 8, 'Contour broche': 9, 'Cadre bleu': 10, 'Plaques': 11}
ref = {e: O.run2(EL[e], *O.BAL[ORIG[e]], 230)['imoy'] for e in ORIG}
ref['Déco rouge + verte'] = min(O.run2([(8, 'rouge')], *O.BAL[12], 230)['imoy'], O.run2([(18, 'vert')], *O.BAL[13], 230)['imoy'])
noms = list(EL); M = {}
for e in noms:
    for k in CAN:
        M[(e, k)] = {V: O.run2(EL[e], *O.BAL[k], V) for V in (207, 230, 253)}
C = np.zeros((len(noms), len(CAN)))
for i, e in enumerate(noms):
    for j, k in enumerate(CAN):
        r = min(M[(e, k)][230]['imoy'] / ref[e], 1.0)
        C[i, j] = 1000 * max(0, 0.999 - r) ** 2 + (0.02 if ORIG.get(e) != k else 0)   # pertes au carré + petit coût de déplacement
ri, cj = linear_sum_assignment(C)
plan = sorted([(CAN[j], noms[i]) for i, j in zip(ri, cj)])
out = []
for k, e in plan:
    m = M[(e, k)]
    out.append(dict(z=k + 1, e=e, r=m[230]['imoy'] / ref[e], i=m[230]['imoy'], r207=m[207]['imoy'] / ref[e], q1=m[253]['pq1'], pr=m[253]['pr'], ch=m[230]['ch'],
                    bouge=ORIG.get(e) != k))
    print('Z%-3d %-20s %3.0f%%  (207 V : %3.0f%%)  Q1@253 %.2f W  R@253 %.2f W  chaleur %.2f %s' % (k + 1, e, 100 * out[-1]['r'], 100 * out[-1]['r207'], out[-1]['q1'], out[-1]['pr'], out[-1]['ch'], '  <- déplacé' if out[-1]['bouge'] else ''))
json.dump(out, open('plan13.json', 'w'), indent=1)
