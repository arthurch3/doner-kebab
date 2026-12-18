import json, math, sys
import sim3d as S

def scad_scene(sc, fichier, coupe=None):
    L = ['use </home/claude/sim3d/boite_sim.scad>', 'include </home/claude/sim3d/boite_sim.scad>', '$fn=28;']
    L.append('color([0.36,0.36,0.42]) base();')
    b = S.carte
    L.append(f'color([0.05,0.45,0.22]) translate([{b["x0"]},{b["y0"]},{b["z0"]}]) cube([{b["x1"]-b["x0"]},{b["y1"]-b["y0"]},{b["z1"]-b["z0"]}]);')
    for c in S.comp:
        fp = c['fp']
        col = ('[0.15,0.45,0.95]' if 'Terminal' in fp else '[0.08,0.08,0.09]' if 'HLK' in fp else '[0.1,0.15,0.45]' if c['ref'] == 'ESP32'
               else '[0.85,0.75,0.2]' if 'RV' in fp else '[0.7,0.7,0.7]' if 'Fuse' in fp else '[0.2,0.2,0.2]' if 'PinSocket' in fp else '[0.25,0.25,0.28]')
        L.append(f'color({col}) translate([{c["x0"]:.2f},{c["y0"]:.2f},{c["z0"]:.2f}]) cube([{c["x1"]-c["x0"]:.2f},{c["y1"]-c["y0"]:.2f},{c["z1"]-c["z0"]:.2f}]);')
    for p in sc['pe']:
        d, Lf, af, ep, sail, serr = S.PG[p['pg']]
        yw = S.paroi if p['cote'] == 'avant' else S.ext_y - S.paroi
        s = 1 if p['cote'] == 'avant' else -1
        rot = -90 if p['cote'] == 'avant' else 90
        # filetage + écrou à l'intérieur, corps et dôme à l'extérieur
        L.append(f'color([0.12,0.12,0.12]) translate([{p["x"]},{yw},{p["z"]}]) rotate([{rot},0,0]) {{'
                 f' cylinder(d={d},h={p["prof"]}); translate([0,0,{p["prof"]-ep}]) rotate([0,0,30]) cylinder(d={af/math.cos(math.pi/6):.2f},h={ep},$fn=6);'
                 f' translate([0,0,-{S.paroi}]) mirror([0,0,1]) {{ rotate([0,0,30]) cylinder(d={af/math.cos(math.pi/6):.2f},h=6,$fn=6); translate([0,0,6]) cylinder(d1={af*0.95},d2={af*0.7},h={sail-6}); }} }}')
    cols = {'secteur': '[0.55,0.32,0.12]', 'Z1-Z7': '[1.0,0.55,0.1]', 'Z8-Z14': '[0.95,0.2,0.2]'}
    for f in sc['fils']:
        pts = f['pts']
        r = 1.15
        segs = ' '.join(f'hull(){{translate([{a[0]:.2f},{a[1]:.2f},{a[2]:.2f}]) sphere(r={r}); translate([{b[0]:.2f},{b[1]:.2f},{b[2]:.2f}]) sphere(r={r});}}' for a, b in zip(pts, pts[1:]))
        L.append(f'color({cols[f["pe"]]}) {{ {segs} }}')
    # faisceau Z1-Z7 (gaine Ø 10) sur sa partie commune
    f = next(x for x in sc['fils'] if x['pe'] == 'Z1-Z7')
    pts = f['pts'][:5]
    segs = ' '.join(f'hull(){{translate([{a[0]:.2f},{a[1]:.2f},{a[2]:.2f}]) sphere(r=5); translate([{b[0]:.2f},{b[1]:.2f},{b[2]:.2f}]) sphere(r=5);}}' for a, b in zip(pts, pts[1:]))
    L.append(f'color([0.1,0.1,0.1,0.55]) {{ {segs} }}')
    if coupe:
        L = L[:3] + ['difference(){ union(){'] + L[3:] + ['}', coupe, '}']
    open(fichier, 'w').write('\n'.join(L))

if __name__ == '__main__':
    sc = S.scenario(sys.argv[1], S.defs_propose() if sys.argv[1] == 'gauche' else S.defs_actuel())
    scad_scene(sc, sys.argv[2])
