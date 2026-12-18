import json, numpy as np, sim
d = json.load(open('resultats_spice.json'))
B = sim.B
pw = {}
for k in (1, 11, 13):
    nom, nled, vs, ra, rb = B[k-1][:5]
    rows = []
    for duty in (0.0, 0.1, 0.25, 0.5, 0.75, 1.0):
        r = sim.run(nled, sim.COUL[k-1], ra, rb, 230, duty)['res']
        rows.append(dict(duty=duty, imoy=round(r['imoy'], 3), chaleur=round(r['chaleur'], 3), pled=round(r['pled'], 3)))
        print(k, duty, rows[-1], flush=True)
    pw[str(k)] = rows
# forme d'onde zone 1 à 50 % (zoom 20 ms)
r = sim.run(15, 'orange', 10000, 10000, 230, 0.5)
t = r['t']; m = (t >= 40e-3) & (t <= 60e-3)
idx = np.linspace(0, m.sum() - 1, 1600).astype(int)
d['forme_pwm50'] = dict(t=[round((x-40e-3)*1e3, 4) for x in t[m][idx]], i=[round(x*1e3, 3) for x in r['i'][m][idx]],
                        vac=[round(x, 1) for x in r['vac'][m][idx]])
d['pwm'] = pw
# tension max sur le MOSFET (canal éteint, 253 V) et courant LED du photocoupleur
r0 = sim.run(15, 'orange', 10000, 10000, 253, 0.0)
d['vds_max_off'] = round(float(np.max(r0['vds'])), 1)
print('Vds max eteint', d['vds_max_off'])
json.dump(d, open('resultats_spice.json', 'w'))
