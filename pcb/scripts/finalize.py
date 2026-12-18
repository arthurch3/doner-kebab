#!/usr/bin/python3
# Ajoute pistes/vias/zones/sérigraphie, règles d'isolation, puis sauvegarde le projet KiCad final
import pcbnew, json, os, shutil

OUT = '/home/claude/pcb3/kicad/'
os.makedirs(OUT, exist_ok=True)
NAME = 'affiche_led_esp32'
MM = pcbnew.FromMM
V = lambda x, y: pcbnew.VECTOR2I(MM(x), MM(y))

board = pcbnew.LoadBoard('/home/claude/pcb3/affiche_led_placed.kicad_pcb')
meta = json.load(open('/home/claude/pcb3/meta.json'))
R = json.load(open('/home/claude/pcb3/routes.json'))
nets = {n.GetNetname(): n for n in board.GetNetsByName().values()} if False else None
netinfo = board.GetNetInfo()


def N(name):
    return board.FindNet(name)


LAY = [pcbnew.F_Cu, pcbnew.B_Cu]
for name, l, pts, w in R['tracks']:
    for a, b in zip(pts, pts[1:]):
        t = pcbnew.PCB_TRACK(board)
        t.SetStart(V(*a))
        t.SetEnd(V(*b))
        t.SetWidth(MM(w))
        t.SetLayer(LAY[l])
        t.SetNet(N(name))
        board.Add(t)
for name, x, y in R['vias']:
    v = pcbnew.PCB_VIA(board)
    v.SetPosition(V(x, y))
    v.SetWidth(MM(0.8))
    v.SetDrill(MM(0.4))
    v.SetNet(N(name))
    board.Add(v)

# ------------------------------------------------------------------ zones (plans) en face arrière
def zone(netname, pts, layer=pcbnew.B_Cu, clearance=0.3, prio=0):
    z = pcbnew.ZONE(board)
    z.SetLayer(layer)
    z.SetNet(N(netname))
    ol = z.Outline()
    ol.NewOutline()
    for x, y in pts:
        ol.Append(MM(x), MM(y))
    z.SetLocalClearance(MM(clearance))
    z.SetMinThickness(MM(0.3))
    z.SetPadConnection(pcbnew.ZONE_CONNECTION_THERMAL)
    z.SetThermalReliefGap(MM(0.5))
    z.SetThermalReliefSpokeWidth(MM(0.5))
    z.SetAssignedPriority(prio)
    z.SetIslandRemovalMode(pcbnew.ISLAND_REMOVAL_MODE_ALWAYS)
    board.Add(z)
    return z


BW, BH, YT, YB, XB = meta['BW'], meta['BH'], meta['YT'], meta['YB'], meta['XB']
S = YT + YB
# plan HS_HVM (face arrière) : tout le pourtour HT, en évitant l'îlot BT et les trous de fixation
zone('HS_HVM', [(9.5, 0.5), (BW - 9.5, 0.5), (BW - 9.5, 9.5), (BW - 0.5, 9.5), (BW - 0.5, YT - 3.1), (XB - 3.1, YT - 3.1),
                (XB - 3.1, YB + 3.1), (BW - 0.5, YB + 3.1), (BW - 0.5, BH - 9.5), (BW - 9.5, BH - 9.5), (BW - 9.5, BH - 0.5),
                (9.5, BH - 0.5), (9.5, BH - 9.5), (0.5, BH - 9.5), (0.5, 9.5), (9.5, 9.5)], clearance=1.8)
# masse BT dans l'îlot, avec une encoche sans cuivre sous l'antenne de l'ESP32 (extrémité est de la DevKit)
zone('BT_GND', [(XB + 3.1, YT + 3.1), (BW - 0.5, YT + 3.1), (BW - 0.5, YB - 3.1), (XB + 3.1, YB - 3.1)])
for lay in (pcbnew.F_Cu, pcbnew.B_Cu):
    k = pcbnew.ZONE(board)
    k.SetIsRuleArea(True)
    k.SetDoNotAllowCopperPour(True)
    k.SetDoNotAllowTracks(False)
    k.SetDoNotAllowVias(False)
    k.SetDoNotAllowPads(False)
    k.SetDoNotAllowFootprints(False)
    k.SetLayer(lay)
    ol = k.Outline()
    ol.NewOutline()
    for x, y in [(116.5, 84.5), (126, 84.5), (126, 104), (116.5, 104)]:
        ol.Append(MM(x), MM(y))
    board.Add(k)

# surfaces de cuivre "dissipateur" sous chaque MOSFET (drain), deux faces + vias thermiques
XC = [52 + 10.5 * i for i in range(7)]
for bank in (0, 1):
    for i, xc in enumerate(XC):
        k = 7 * bank + i + 1
        f = (lambda y: S - y) if bank else (lambda y: y)
        y0, y1 = sorted((f(23.6), f(37.0)))
        pts = [(xc - 3.9, y0), (xc + 3.9, y0), (xc + 3.9, y1), (xc - 3.9, y1)]
        zone('HT_Z%d' % k, pts, layer=pcbnew.F_Cu, clearance=1.6, prio=1)
        zone('HT_Z%d' % k, pts, layer=pcbnew.B_Cu, clearance=1.6, prio=2)
        for vx in (-1.6, 0, 1.6):
            for vy in (30.4, 33.2):
                v = pcbnew.PCB_VIA(board)
                v.SetPosition(V(xc + vx, f(vy)))
                v.SetWidth(MM(0.8))
                v.SetDrill(MM(0.4))
                v.SetNet(N('HT_Z%d' % k))
                board.Add(v)

# ------------------------------------------------------------------ sérigraphie
def txt(s, x, y, size=1.5, layer=pcbnew.F_SilkS, bold=False, rot=0):
    t = pcbnew.PCB_TEXT(board)
    t.SetText(s)
    t.SetPosition(V(x, y))
    t.SetLayer(layer)
    t.SetTextSize(V(size, size))
    t.SetTextThickness(MM(size * (0.2 if bold else 0.15)))
    t.SetTextAngleDegrees(rot)
    if layer == pcbnew.B_SilkS:
        t.SetMirrored(True)
    board.Add(t)


for bank in (0, 1):
    yl = 1.15 if bank == 0 else BH - 1.15
    for p in range(3):
        k1 = 7 * bank + 2 * p + 1
        xm = (XC[2 * p] + XC[2 * p + 1]) / 2
        txt('Z%d   COM   Z%d' % (k1, k1 + 1), xm, yl, 1.0, bold=True)
    txt('Z%d  COM' % (7 * bank + 7), XC[6] + 2.75, yl, 1.0, bold=True)
txt('L  230V~  N', 14.5, 1.15, 1.0, bold=True)
txt('DANGER 230V', 20, 54, 2.0, bold=True)
txt('ne pas toucher', 20, 57.5, 1.2)
txt('sous tension', 20, 59.5, 1.2)
txt('DANGER 230V', 22, 172, 2.0, bold=True)
txt('DANGER 230V - NE PAS TOUCHER SOUS TENSION', 88, 42, 1.8, layer=pcbnew.B_SilkS, bold=True)
txt('DANGER 230V - NE PAS TOUCHER SOUS TENSION', 88, 144.5, 1.8, layer=pcbnew.B_SilkS, bold=True)
txt('Affiche LED ESP32 v3 - 14 zones - face arriere', 88, 93, 1.5, layer=pcbnew.B_SilkS)
txt('ISOLATION 6 mm', 31, YT - 0.0, 1.0)
txt('ISOLATION 6 mm', 31, YB, 1.0)
txt('BASSE TENSION', 50.5, 112.0, 1.0)
txt('BOUTON', 132.5, 80.5, 1.1)
txt('ESP32 DevKitC : J3+J4 (25,4 mm)', 93, 91.0, 1.1)
txt('clones : J5+J4 (22,86 mm)', 93, 93.0, 1.1)
txt('<- USB', 66, 101.5, 1.1, rot=90)
txt('ANTENNE', 121, 94, 1.0, rot=90)
txt('AFFICHE LED ESP32  v3.0  14 zones', 92, 63.0 - 0.0, 1.3, layer=pcbnew.B_SilkS, bold=True)
txt('rangee haut : Z1-Z7 (kebab + contour)', 92, 47, 1.3, layer=pcbnew.B_SilkS)
txt('rangee bas : Z8-Z14 (zones fixes)', 92, 139.5, 1.3, layer=pcbnew.B_SilkS)

# ------------------------------------------------------------------ réglages de conception
for fp in board.GetFootprints():
    r = fp.GetReference()
    if (r.startswith('U1') and len(r) == 4) or (r.startswith('J1') and len(r) == 4) or r in ('J5',) or (r[0] in 'RQC' and len(r) == 4):
        fp.Reference().SetVisible(False)
ds = board.GetDesignSettings()
ds.m_TrackMinWidth = MM(0.2)
ds.m_ViasMinSize = MM(0.6)
ds.m_MinThroughDrill = MM(0.3)
ds.m_MinClearance = MM(0.2)
ds.m_CopperEdgeClearance = MM(0.4)
ds.m_HoleClearance = MM(0.25)

filler = pcbnew.ZONE_FILLER(board)
filler.Fill(board.Zones())

pcb = OUT + NAME + '.kicad_pcb'
pcbnew.SaveBoard(pcb, board)
# projet minimal + règles d'isolation
if not os.path.exists(OUT + NAME + '.kicad_pro'):
    json.dump({"board": {"design_settings": {}}, "meta": {"filename": NAME + ".kicad_pro", "version": 1}},
              open(OUT + NAME + '.kicad_pro', 'w'))
open(OUT + NAME + '.kicad_dru', 'w').write('''(version 1)
# Isolation renforcée entre basse tension (BT_*) et tout ce qui est relié au secteur (HS_*, HT_*)
(rule "isolation_BT_HT"
  (condition "A.NetName == 'BT_*' && (B.NetName == 'HT_*' || B.NetName == 'HS_*')")
  (constraint clearance (min 6mm)))
# Distance entre conducteurs à potentiels secteur différents (325 V crête)
(rule "secteur"
  (condition "A.NetName == 'HT_*' && A.NetName != B.NetName")
  (constraint clearance (min 1.5mm)))
(rule "rayons_thermiques"
  (constraint min_resolved_spokes 1))
''')
print('OK', pcb)
