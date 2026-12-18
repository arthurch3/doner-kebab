#!/usr/bin/python3
# Génère BOM et CPL au format JLCPCB depuis le PCB final
import pcbnew, json, csv, collections

b = pcbnew.LoadBoard('/home/claude/pcb3/kicad/affiche_led_esp32.kicad_pcb')
meta = json.load(open('/home/claude/pcb3/meta.json'))
info = {p['ref']: p for p in meta['parts']}
OUT = '/home/claude/pcb3/jlc/'
import os
os.makedirs(OUT, exist_ok=True)

rows = []
for fp in b.GetFootprints():
    ref = fp.GetReference()
    p = info.get(ref)
    if not p or not p['asm']:
        continue
    smd = all(pad.GetAttribute() == pcbnew.PAD_ATTRIB_SMD for pad in fp.Pads())
    if smd:
        x, y = pcbnew.ToMM(fp.GetPosition().x), pcbnew.ToMM(fp.GetPosition().y)
    else:   # composants traversants : centre des pastilles
        xs = [pcbnew.ToMM(pd.GetPosition().x) for pd in fp.Pads()]
        ys = [pcbnew.ToMM(pd.GetPosition().y) for pd in fp.Pads()]
        x, y = (min(xs) + max(xs)) / 2, (min(ys) + max(ys)) / 2
    rot = fp.GetOrientationDegrees() % 360
    rows.append(dict(ref=ref, val=p['val'], fp=p['fp'], lcsc=p['lcsc'], x=x, y=-y, rot=rot, smd=smd))

# CPL : coordonnées en mm, Y vers le haut (comme les Gerber KiCad)
with open(OUT + 'CPL_affiche_led_esp32_v3.csv', 'w', newline='') as f:
    w = csv.writer(f)
    w.writerow(['Designator', 'Mid X', 'Mid Y', 'Layer', 'Rotation'])
    for r in sorted(rows, key=lambda r: r['ref']):
        w.writerow([r['ref'], '%.3fmm' % r['x'], '%.3fmm' % r['y'], 'Top', '%g' % r['rot']])

# BOM groupée
grp = collections.OrderedDict()
for r in sorted(rows, key=lambda r: (r['lcsc'], r['ref'])):
    val = {'C474881': 'KF301-5.0-2P', 'C474882': 'KF301-5.0-3P', 'C24688': '5TR 500mA 250V'}.get(r['lcsc'], r['val'])
    k = (val, r['fp'], r['lcsc'])
    grp.setdefault(k, []).append(r['ref'])
with open(OUT + 'BOM_affiche_led_esp32_v3.csv', 'w', newline='') as f:
    w = csv.writer(f)
    w.writerow(['Comment', 'Designator', 'Footprint', 'LCSC Part #'])
    for (val, fpn, lcsc), refs in grp.items():
        w.writerow([val, ','.join(sorted(refs, key=lambda s: (len(s), s))), fpn, lcsc])
print(len(rows), 'composants assemblés,', len(grp), 'lignes de BOM')
for (val, fpn, lcsc), refs in grp.items():
    print('%-16s %-4d %-10s %s' % (val, len(refs), lcsc, fpn))
