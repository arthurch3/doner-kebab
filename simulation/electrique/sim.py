import json, numpy as np, logging
logging.disable(logging.WARNING)
from PySpice.Spice.NgSpice.Shared import NgSpiceShared
NgSpiceShared.LIBRARY_PATH = '/usr/lib/x86_64-linux-gnu/libngspice.so.0'
ng = NgSpiceShared.new_instance()

B = json.load(open('/home/claude/ballast.json'))
COUL = ['orange']*4 + ['bleu']*3 + ['orange', 'rouge', 'orange', 'bleu', 'rouge', 'rouge', 'vert']
# modèles LED (≈ 10 mA) : rouge/orange ≈ 2,0 V, bleu/vert ≈ 2,9 V ; n = coefficient d'émission
LED = {'orange': (2.0, 1.6e-19), 'rouge': (2.0, 1.6e-19), 'bleu': (2.5, 3.0e-22), 'vert': (2.5, 3.0e-22)}

def netlist(nled, coul, ra, rb, vrms, duty, fpwm=2000):
    n, IS = LED[coul]
    vpk = vrms * 2 ** 0.5
    if duty >= 1:   pwm = 'VG gp 0 DC 3.3'
    elif duty <= 0: pwm = 'VG gp 0 DC 0'
    else:
        T = 1.0 / fpwm
        pwm = f'VG gp 0 PULSE(0 3.3 0 1u 1u {duty*T - 2e-6:.9g} {T:.9g})'
    return f"""* canal affiche LED
VAC l n SIN(0 {vpk:.3f} 50)
RL l 0 100Meg
RN n 0 100Meg
* fusible 500 mA (résistance à froid) + pont M7
RF l lf 0.5
D1 lf hvp DM7
D2 n hvp DM7
D3 hvm lf DM7
D4 hvm n DM7
* chaîne de LEDs (nled en série) + ballast R6 + R7
DLED hvp t DSTR
R6 t m {ra}
R7 m z {rb}
* MOSFET FQD2N60C
M1 z g s s FQD
R5 s hvm 68
R4 s b 1k
Q2 g b hvm Q3904
R3 g hvm 100k
R2 vo g 4.7k
* alimentation 12 V isolée (HLK-PM12) référencée à HV-
VP12 p12 hvm DC 12
* TLP250H : LED d'entrée (GPIO 3,3 V + 150 ohm) et sortie push-pull ~ 10 ohm
{pwm}
R1 gp a 150
DTLP a a2 DLTLP
VSENSE a2 0 DC 0
BTLP vx hvm V = V(p12,hvm) * (I(VSENSE) > 2m ? 1 : 0)
RTLP vx vo 10
.model DM7 D(IS=7n RS=0.04 N=1.7 BV=1000 CJO=15p)
.model DSTR D(IS={IS} N={n*nled} RS={10*nled} CJO=5p)
.model DLTLP D(IS=1e-18 N=1.8 RS=3)
.model Q3904 NPN(IS=6.734f XTI=3 EG=1.11 VAF=74.03 BF=416.4 NE=1.259 ISE=6.734f IKF=66.78m XTB=1.5 BR=.7371 NC=2 ISC=0 IKR=0 RC=1 CJC=3.638p MJC=.3085 VJC=.75 FC=.5 CJE=4.493p MJE=.2593 VJE=.75 TR=239.5n TF=301.2p ITF=.4 VTF=4 XTF=2 RB=10)
.model FQD VDMOS(Vto=4 Kp=0.6 Rd=3.5 Rs=0.3 Rg=5 Cgdmax=20p Cgdmin=2p Cgs=230p Cjo=25p Is=1e-9 Rb=0.1)
.options reltol=1e-3 abstol=1e-9 vntol=1e-5 method=gear
.tran 4u 60m 20m 4u
.end
"""

def run(nled, coul, ra, rb, vrms, duty):
    ng.destroy()
    ng.load_circuit(netlist(nled, coul, ra, rb, vrms, duty))
    try:
        ng.run()          # PySpice signale à tort une erreur (messages informatifs sur stderr)
    except Exception:
        pass
    a = ng.plot(None, ng.last_plot)
    assert np.asarray(a['time']._data).size > 1000, 'simulation vide'
    t = np.real(np.asarray(a['time']._data))
    def v(nm): return np.real(np.asarray(a[nm]._data))
    vhvp, vt, vm, vz, vs, vhvm = v('hvp'), v('t'), v('m'), v('z'), v('s'), v('hvm')
    vl, vn = v('l'), v('n')
    i = (vs - vhvm) / 68.0 + 0.0  # courant via Rs (+ petit courant de base négligé)
    i = (vt - vz) / (ra + rb)       # courant dans la chaîne (exact)
    # moyenne temporelle pondérée (pas non constant)
    dt = np.gradient(t); T = t[-1] - t[0]
    avg = lambda x: float(np.sum(x * dt) / T)
    p_q1 = avg((vz - vs) * i)
    p_r = avg((vt - vz) * i)
    p_r6 = avg((vt - vm) * i); p_r7 = avg((vm - vz) * i)
    p_led = avg((vhvp - vt) * i)
    p_rs = avg((vs - vhvm) * i)
    imoy = avg(i)
    cond = avg((i > 0.5e-3).astype(float))
    ipk = float(np.max(i))
    vac = vl - vn
    return dict(t=t, i=i, vac=vac, vds=vz - vs, hvp=vhvp - vhvm,
                res=dict(imoy=imoy * 1e3, ipk=ipk * 1e3, cond=cond * 100, pq1=p_q1, pr6=p_r6, pr7=p_r7,
                         pled=p_led, prs=p_rs, chaleur=p_q1 + p_r + p_rs))

if __name__ == '__main__':
    out = {'zones': [], 'formes': {}, 'pwm': {}}
    for k, (nom, nled, vs, ra, rb, *_) in enumerate(B):
        zr = dict(z=k + 1, nom=nom, nled=nled, coul=COUL[k], ra=ra, rb=rb)
        for V in (207, 230, 253):
            r = run(nled, COUL[k], ra, rb, V, 1.0)
            zr[str(V)] = {kk: round(vv, 4) for kk, vv in r['res'].items()}
            if V == 230:
                # formes d'onde sur 1 période (20 ms), ~400 points
                t = r['t']; m = (t >= 40e-3) & (t <= 60e-3)
                idx = np.linspace(0, m.sum() - 1, 400).astype(int)
                tt = t[m][idx]
                out['formes'][str(k + 1)] = dict(t=[round((x - 40e-3) * 1e3, 3) for x in tt],
                                                 vac=[round(x, 1) for x in r['vac'][m][idx]],
                                                 hvp=[round(x, 1) for x in r['hvp'][m][idx]],
                                                 i=[round(x * 1e3, 3) for x in r['i'][m][idx]],
                                                 vds=[round(x, 1) for x in r['vds'][m][idx]])
        print(k + 1, nom, {V: (zr[str(V)]['imoy'], zr[str(V)]['cond'], zr[str(V)]['pq1'], zr[str(V)]['chaleur']) for V in ('207', '230', '253')}, flush=True)
        out['zones'].append(zr)
    json.dump(out, open('resultats_spice.json', 'w'))
