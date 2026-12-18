import sim, json, itertools, numpy as np
from scipy.optimize import linear_sum_assignment
B = json.load(open('/home/claude/ballast.json'))
CANAUX = [k for k in range(14) if k not in (5, 7)]          # Z6, Z8 hors service
BAL = {k: (B[k][3], B[k][4]) for k in range(14)}

def run2(chains, ra, rb, V):
    net = sim.netlist(10, 'orange', ra, rb, V, 1.0); lines = []; models = []; prev = 'hvp'
    for k, (n, c) in enumerate(chains):
        nn, IS = sim.LED[c]; nxt = 't' if k == len(chains) - 1 else f'x{k}'
        lines.append(f'DL{k} {prev} {nxt} DS{k}'); models.append(f'.model DS{k} D(IS={IS} N={nn*n} RS={10*n} CJO=5p)'); prev = nxt
    net = net.replace('DLED hvp t DSTR', '\n'.join(lines)).replace('.model DSTR', '\n'.join(models) + '\n.model DSTRX')
    ng = sim.ng; ng.destroy(); ng.load_circuit(net)
    try: ng.run()
    except Exception: pass
    a = ng.plot(None, ng.last_plot); t = np.real(np.asarray(a['time']._data)); dt = np.gradient(t); T = t[-1] - t[0]
    v = lambda s: np.real(np.asarray(a[s]._data)); i = (v('t') - v('z')) / (ra + rb); avg = lambda x: float(np.sum(x * dt) / T)
    return dict(imoy=avg(i) * 1e3, cond=avg((i > 0.5e-3) * 1.0) * 100, pq1=avg((v('z') - v('s')) * i),
                pr=max(avg((v('t') - v('m')) * i), avg((v('m') - v('z')) * i)),
                ch=avg((v('t') - v('s')) * i) + avg((v('s') - v('hvm')) * i))

ELEM = {'Kebab 1': [(15, 'orange')], 'Kebab 2': [(18, 'orange')], 'Kebab 3': [(18, 'orange')], 'Kebab 4': [(15, 'orange')],
        'Contour 1': [(15, 'bleu')], 'Contour 2': [(15, 'bleu')], 'Contour 3': [(16, 'bleu')],
        'Texte DONER': [(70, 'orange')], 'Texte KEBAB': [(70, 'rouge')], 'Cadre bleu': [(64, 'bleu')], 'Plaques': [(54, 'rouge')],
        'Broche + 2 décos': [(50, 'orange'), (8, 'rouge'), (18, 'vert')]}
# référence : chaque élément sur son canal d'origine (conception à 14 canaux)
REF = {'Kebab 1': 0, 'Kebab 2': 1, 'Kebab 3': 2, 'Kebab 4': 3, 'Contour 1': 4, 'Contour 2': 5, 'Contour 3': 6, 'Texte DONER': 7,
       'Texte KEBAB': 8, 'Cadre bleu': 10, 'Plaques': 11}
bals = sorted(set(BAL[k] for k in CANAUX) | set(BAL[k] for k in REF.values()))
M = {}
for e, ch in ELEM.items():
    for b in bals:
        M[(e, b)] = {V: run2(ch, b[0], b[1], V) for V in (207, 230)}
ref = {e: M[(e, BAL[REF[e]])][230]['imoy'] for e in REF}
ref['Broche + 2 décos'] = run2([(50, 'orange')], *BAL[9], 230)['imoy']      # broche seule sur son canal d'origine
noms = list(ELEM)
# coût : maximiser le pire rapport (à 230 V puis 207 V), puis la somme -> on minimise -log(rapport)
best = None
for seuil in np.linspace(1.0, 0.3, 71):
    C = np.zeros((len(noms), len(CANAUX)))
    for i, e in enumerate(noms):
        for j, k in enumerate(CANAUX):
            r = min(M[(e, BAL[k])][230]['imoy'] / ref[e], 1.2)
            r207 = M[(e, BAL[k])][207]['imoy'] / ref[e]
            C[i, j] = -np.log(max(r, 1e-3)) - 0.3 * np.log(max(r207, 1e-3)) + (1e6 if r < seuil else 0)
    ri, cj = linear_sum_assignment(C)
    if C[ri, cj].sum() < 1e5:
        best = (seuil, ri, cj); break
seuil, ri, cj = best
out = []
for i, j in zip(ri, cj):
    e = noms[i]; k = CANAUX[j]; r = M[(e, BAL[k])]
    out.append(dict(z=k + 1, e=e, bal=BAL[k], i230=r[230]['imoy'], i207=r[207]['imoy'], ref=ref[e], cond207=r[207]['cond'],
                    pq1=r[230]['pq1'], pr=r[230]['pr'], ch=r[230]['ch']))
out.sort(key=lambda d: d['z'])
print('pire rapport garanti >= %.2f' % seuil)
for d in out:
    print('Z%-3d %-18s %5.1fk  I230 %.1f mA (ref %.1f -> %3.0f%%)  I207 %.1f  cond207 %.0f%%  Q1 %.2f R %.2f' % (
        d['z'], d['e'], (d['bal'][0] + d['bal'][1]) / 1000, d['i230'], d['ref'], 100 * d['i230'] / d['ref'], d['i207'], d['cond207'], d['pq1'], d['pr']))
# comparaison : plan précédent (broche+décos sur Z10, DONER Z7, contours Z5/Z13/Z14)
prec = {'Kebab 1': 0, 'Kebab 2': 1, 'Kebab 3': 2, 'Kebab 4': 3, 'Contour 1': 4, 'Texte DONER': 6, 'Texte KEBAB': 8, 'Broche + 2 décos': 9,
        'Cadre bleu': 10, 'Plaques': 11, 'Contour 2': 12, 'Contour 3': 13}
print('--- plan précédent')
for e, k in sorted(prec.items(), key=lambda x: x[1]):
    r = M[(e, BAL[k])][230]['imoy']; print('Z%-3d %-18s %3.0f%%' % (k + 1, e, 100 * r / ref[e]))
json.dump(dict(plan=out, ref=ref), open('plan_optim.json', 'w'), indent=1, default=float)
