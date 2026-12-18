import sim, json, numpy as np, optim as O
plan = {'Kebab 1': 0, 'Kebab 2': 1, 'Kebab 3': 2, 'Kebab 4': 3, 'Contour 1': 4, 'Plaques': 6, 'Cadre bleu': 8, 'Texte DONER': 9,
        'Broche + 2 décos': 10, 'Texte KEBAB': 11, 'Contour 2': 12, 'Contour 3': 13}
prec = {'Kebab 1': 0, 'Kebab 2': 1, 'Kebab 3': 2, 'Kebab 4': 3, 'Contour 1': 4, 'Texte DONER': 6, 'Texte KEBAB': 8, 'Broche + 2 décos': 9,
        'Cadre bleu': 10, 'Plaques': 11, 'Contour 2': 12, 'Contour 3': 13}
# jeux de tensions de LED (à ~10 mA) : (Vf, n) -> IS recalculé
JEUX = {'nominal (orange/rouge 2,0 V, bleu/vert 2,9 V)': {'orange': 2.0, 'rouge': 2.0, 'bleu': 2.9, 'vert': 2.9},
        'réaliste (rouge 1,95, orange 2,05, vert 3,0, bleu 3,1 V)': {'orange': 2.05, 'rouge': 1.95, 'bleu': 3.1, 'vert': 3.0},
        'pessimiste (rouge 2,1, orange 2,2, vert 3,2, bleu 3,3 V)': {'orange': 2.2, 'rouge': 2.1, 'bleu': 3.3, 'vert': 3.2}}
res = {}
for nomj, vf in JEUX.items():
    for c, v in vf.items():
        n = 2.0 if c in ('orange', 'rouge') else 2.5
        sim.LED[c] = (n, 0.01 / np.exp(v / (n * 0.02585)))
    ref = {e: O.run2(O.ELEM[e], *O.BAL[O.REF[e]], 230)['imoy'] for e in O.REF}
    ref['Broche + 2 décos'] = O.run2([(50, 'orange')], *O.BAL[9], 230)['imoy']
    res[nomj] = {}
    print('==', nomj)
    for nomp, p in (('nouveau plan', plan), ('plan précédent', prec)):
        rows = []
        for e, k in sorted(p.items(), key=lambda x: x[1]):
            a = O.run2(O.ELEM[e], *O.BAL[k], 230); b = O.run2(O.ELEM[e], *O.BAL[k], 207); c2 = O.run2(O.ELEM[e], *O.BAL[k], 253)
            rows.append(dict(z=k + 1, e=e, r=a['imoy'] / ref[e], r207=b['imoy'] / ref[e], cond207=b['cond'], pq1=c2['pq1'], pr=c2['pr'], ch=a['ch']))
        res[nomj][nomp] = rows
        print(' ', nomp, ' '.join('Z%d %s %.0f%%' % (r['z'], r['e'][:8], 100 * r['r']) for r in rows), '| pire %.0f%% | Q1max %.2f Rmax %.2f' % (
            100 * min(r['r'] for r in rows), max(r['pq1'] for r in rows), max(r['pr'] for r in rows)))
json.dump(res, open('plan2.json', 'w'), indent=1)
