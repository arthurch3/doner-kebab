#!/usr/bin/python3
# Carte "Affiche LED ESP32" v3 : 14 zones, 2 rangées de 7 canaux, îlot basse tension central
import pcbnew, json

FP = '/usr/share/kicad/footprints/'
MM = pcbnew.FromMM
OUTDIR = '/home/claude/pcb3/'
BW, BH = 138.0, 186.5
YT, YB = 71.5, 115.0          # axes des barrières haute / basse (centre des TLP250H)
XB = 40.0                     # barrière gauche (sous le HLK-5M05)
S = YT + YB                   # symétrie : y_bas = S - y_haut
board = pcbnew.BOARD()
nets, parts = {}, []

ballast = json.load(open('/home/claude/ballast.json'))   # (nom, nLED, Vs, R6a, R6b, ...)
RCODE = {1000: ('1k 1W', 'C31885'), 3300: ('3.3k 1W', 'C31884'), 4700: ('4.7k 1W', 'C33178'),
         6800: ('6.8k 1W', 'C26073'), 10000: ('10k 1W', 'C25718')}


def net(name):
    if name not in nets:
        n = pcbnew.NETINFO_ITEM(board, name)
        board.Add(n)
        nets[name] = n
    return nets[name]


def place(lib, name, ref, val, x, y, rot=0, pads=None, lcsc='', assemble=True):
    m = pcbnew.FootprintLoad(FP + lib + '.pretty', name)
    m.SetReference(ref)
    m.SetValue(val)
    m.SetPosition(pcbnew.VECTOR2I(MM(x), MM(y)))
    m.SetOrientationDegrees(rot)
    board.Add(m)
    if pads:
        for p in m.Pads():
            if p.GetNumber() in pads:
                p.SetNet(net(pads[p.GetNumber()]))
    parts.append(dict(ref=ref, val=val, lcsc=lcsc, fp=name, asm=assemble))
    return m


def padpos(m, num):
    for p in m.Pads():
        if p.GetNumber() == num:
            return pcbnew.ToMM(p.GetPosition().x), pcbnew.ToMM(p.GetPosition().y)


def edge_rect(x0, y0, x1, y1):
    for a, b in [((x0, y0), (x1, y0)), ((x1, y0), (x1, y1)), ((x1, y1), (x0, y1)), ((x0, y1), (x0, y0))]:
        s = pcbnew.PCB_SHAPE(board)
        s.SetShape(pcbnew.SHAPE_T_SEGMENT)
        s.SetStart(pcbnew.VECTOR2I(MM(a[0]), MM(a[1])))
        s.SetEnd(pcbnew.VECTOR2I(MM(b[0]), MM(b[1])))
        s.SetLayer(pcbnew.Edge_Cuts)
        s.SetWidth(MM(0.1))
        board.Add(s)


edge_rect(0, 0, BW, BH)
SLOTS = [(44.0, YT - 0.9, 125.0, YT + 0.9), (44.0, YB - 0.9, 125.0, YB + 0.9), (XB - 0.9, 79.0, XB + 0.9, 103.0)]
for s in SLOTS:
    edge_rect(*s)
for i, (x, y) in enumerate([(4, 4), (BW - 4, 4), (4, BH - 4), (BW - 4, BH - 4)]):
    place('MountingHole', 'MountingHole_3.2mm_M3', 'H%d' % (i + 1), 'M3', x, y, assemble=False)

# ------------------------------------------------------------------ colonne secteur (gauche)
place('TerminalBlock_Phoenix', 'TerminalBlock_Phoenix_MKDS-1,5-2_1x02_P5.00mm_Horizontal', 'J1', 'SECTEUR L N',
      12, 7.5, 0, {'1': 'HT_L', '2': 'HT_N'}, 'C474881')
place('Fuse', 'Fuseholder_TR5_Littelfuse_No560_No460', 'F1', '5TR 500mA 250V', 9, 21, 0, {'1': 'HT_L', '2': 'HT_LF'}, 'C24688')
place('Varistor', 'RV_Disc_D12mm_W4.2mm_P7.5mm', 'RV1', '10D471K', 24, 21, 0, {'1': 'HT_LF', '2': 'HT_N'}, 'C317795')
place('Diode_SMD', 'D_SMA', 'D1', 'M7', 9, 34, 0, {'1': 'HT_HVP', '2': 'HT_LF'}, 'C95872')
place('Diode_SMD', 'D_SMA', 'D2', 'M7', 24, 34, 0, {'1': 'HT_HVP', '2': 'HT_N'}, 'C95872')
place('Diode_SMD', 'D_SMA', 'D3', 'M7', 9, 43, 0, {'1': 'HT_LF', '2': 'HS_HVM'}, 'C95872')
place('Diode_SMD', 'D_SMA', 'D4', 'M7', 24, 43, 0, {'1': 'HT_N', '2': 'HS_HVM'}, 'C95872')
# alimentation 12 V côté HT, verticale dans la colonne gauche, sous l'îlot
pm12 = place('Converter_ACDC', 'Converter_ACDC_Hi-Link_HLK-PMxx', 'U2', 'HLK-PM12', 15, 162, 90,
             {'1': 'HT_LF', '2': 'HT_N', '3': 'HS_HVM', '4': 'HS_P12'}, 'C209905')
place('Capacitor_SMD', 'CP_Elec_6.3x7.7', 'C2', '100uF 25V', 33, 125, 90, {'1': 'HS_P12', '2': 'HS_HVM'}, 'C179802')
# alimentation 5 V isolée, à cheval sur la barrière gauche
u1 = place('Converter_ACDC', 'Converter_ACDC_Hi-Link_HLK-5Mxx', 'U1', 'HLK-5M05', 26, 88, 0,
           {'1': 'HT_LF', '2': 'HT_N', '3': 'BT_GND', '4': 'BT_5VR'}, 'C209907')

# ------------------------------------------------------------------ îlot basse tension
place('Diode_SMD', 'D_SMA', 'D5', 'SS14', 67.5, 94, 90, {'1': 'BT_5V', '2': 'BT_5VR'}, 'C2480')
place('Capacitor_SMD', 'CP_Elec_6.3x7.7', 'C1', '100uF 25V', 131, 104, 90, {'1': 'BT_5V', '2': 'BT_GND'}, 'C179802')
# ESP32 DevKit : antenne à l'est (bord droit), USB à l'ouest. Rangée J2 (haut), J3 (bas), J3 bis à 22,86 mm
J2 = {9: 'BT_IO25', 10: 'BT_IO26', 11: 'BT_IO27', 7: 'BT_IO32', 8: 'BT_IO33', 12: 'BT_IO14', 14: 'BT_GND',
      15: 'BT_IO13', 19: 'BT_5V'}
J3 = {1: 'BT_GND', 2: 'BT_IO23', 3: 'BT_IO22', 6: 'BT_IO21', 7: 'BT_GND', 8: 'BT_IO19', 9: 'BT_IO18',
      11: 'BT_IO17', 12: 'BT_IO16', 13: 'BT_IO4'}
XP1 = 115.72                  # broche 1 (côté antenne)
for ref, yrow, mp in [('J4', 81.5, J2), ('J3', 81.5 + 25.4, J3), ('J5', 81.5 + 22.86, J3)]:
    m = place('Connector_PinSocket_2.54mm', 'PinSocket_1x19_P2.54mm_Vertical', ref, 'ESP32 DevKit', XP1, yrow, 270,
              None, '', False)
    for p in m.Pads():
        n = int(p.GetNumber())
        if n in mp:
            p.SetNet(net(mp[n]))
    if ref == 'J5':
        for g in list(m.GraphicalItems()):
            if g.GetLayer() in (pcbnew.F_CrtYd, pcbnew.B_CrtYd):
                m.Remove(g)
place('TerminalBlock_Phoenix', 'TerminalBlock_Phoenix_MKDS-1,5-2_1x02_P5.00mm_Horizontal', 'J2', 'BOUTON',
      132, 88, 90, {'1': 'BT_IO13', '2': 'BT_GND'}, 'C474881')

# ------------------------------------------------------------------ 14 canaux
GPIO = ['BT_IO16', 'BT_IO17', 'BT_IO18', 'BT_IO19', 'BT_IO21', 'BT_IO22', 'BT_IO23',
        'BT_IO25', 'BT_IO26', 'BT_IO27', 'BT_IO32', 'BT_IO33', 'BT_IO4', 'BT_IO14']
PITCH = 10.5
XC = [52 + PITCH * i for i in range(7)]


def Y(y, bas):
    return S - y if bas else y


for bank in (0, 1):
    bas = bank == 1
    r180 = 180 if bas else 0
    # borniers : paires (1,2) (3,4) (5,6) en 3 points + zone 7 en 2 points
    for p in range(3):
        k1, k2 = 7 * bank + 2 * p + 1, 7 * bank + 2 * p + 2
        xm = (XC[2 * p] + XC[2 * p + 1]) / 2
        if not bas:
            place('TerminalBlock_Phoenix', 'TerminalBlock_Phoenix_MKDS-1,5-3_1x03_P5.00mm_Horizontal', 'J1%02d' % (k1),
                  'Z%d COM Z%d' % (k1, k2), xm - 5, 7.5, 0, {'1': 'HT_T%d' % k1, '2': 'HT_HVP', '3': 'HT_T%d' % k2}, 'C474882')
        else:
            place('TerminalBlock_Phoenix', 'TerminalBlock_Phoenix_MKDS-1,5-3_1x03_P5.00mm_Horizontal', 'J1%02d' % (k1),
                  'Z%d COM Z%d' % (k1, k2), xm + 5, BH - 7.5, 180, {'1': 'HT_T%d' % k2, '2': 'HT_HVP', '3': 'HT_T%d' % k1}, 'C474882')
    k7 = 7 * bank + 7
    if not bas:
        place('TerminalBlock_Phoenix', 'TerminalBlock_Phoenix_MKDS-1,5-2_1x02_P5.00mm_Horizontal', 'J1%02d' % k7,
              'Z%d COM' % k7, XC[6] + 0.25, 7.5, 0, {'1': 'HT_T%d' % k7, '2': 'HT_HVP'}, 'C474881')
    else:
        place('TerminalBlock_Phoenix', 'TerminalBlock_Phoenix_MKDS-1,5-2_1x02_P5.00mm_Horizontal', 'J1%02d' % k7,
              'Z%d COM' % k7, XC[6] + 5.25, BH - 7.5, 180, {'1': 'HT_HVP', '2': 'HT_T%d' % k7}, 'C474881')

    for i, xc in enumerate(XC):
        k = 7 * bank + i + 1
        T, M, Z = 'HT_T%d' % k, 'HT_M%d' % k, 'HT_Z%d' % k
        G, Sx, B, VO, A = 'HS_G%d' % k, 'HS_S%d' % k, 'HS_B%d' % k, 'HS_VO%d' % k, 'BT_A%d' % k
        _, nled, vs, ra, rb = ballast[k - 1][:5]
        va, ca = RCODE[ra]
        vb, cb = RCODE[rb]
        place('Resistor_SMD', 'R_2512_6332Metric', 'R6%02d' % k, va, xc, Y(16.45, bas), 270 if not bas else 90, {'1': T, '2': M}, ca)
        place('Resistor_SMD', 'R_2512_6332Metric', 'R7%02d' % k, vb, xc, Y(24.2, bas), 270 if not bas else 90, {'1': M, '2': Z}, cb)
        place('Package_TO_SOT_SMD', 'TO-252-2', 'Q1%02d' % k, 'FQD2N60CTM', xc, Y(33.0, bas), 90 if not bas else 270,
              {'1': G, '2': Z, '3': Sx}, 'C5386')
        place('Package_TO_SOT_SMD', 'SOT-23', 'Q2%02d' % k, 'MMBT3904', xc - 0.5, Y(47.0, bas), r180, {'1': B, '2': 'HS_HVM', '3': G}, 'C20526')
        place('Resistor_SMD', 'R_0805_2012Metric', 'R5%02d' % k, '68R', xc + 3.7, Y(43.5, bas), 90, {'1': Sx, '2': 'HS_HVM'}, 'C17802')
        place('Resistor_SMD', 'R_0805_2012Metric', 'R4%02d' % k, '1k', xc + 1.9, Y(51.5, bas), 90, {'1': Sx, '2': B}, 'C17513')
        place('Resistor_SMD', 'R_0805_2012Metric', 'R3%02d' % k, '100k', xc - 3.7, Y(43.5, bas), 90, {'1': G, '2': 'HS_HVM'}, 'C149504')
        place('Resistor_SMD', 'R_0805_2012Metric', 'R2%02d' % k, '4.7k', xc - 2.0, Y(57.0, bas), 90, {'1': G, '2': VO}, 'C17673')
        place('Capacitor_SMD', 'C_0805_2012Metric', 'C3%02d' % k, '100nF', xc + 2.6, Y(61.0, bas), 90, {'1': 'HS_P12', '2': 'HS_HVM'}, 'C49678')
        u = place('Package_DIP', 'SMDIP-8_W9.53mm', 'U1%02d' % k, 'TLP250H(TP1,F)', xc, Y(YT, bas), 90 if not bas else 270,
                  {'2': A, '3': 'BT_GND', '5': 'HS_HVM', '6': VO, '7': VO, '8': 'HS_P12'}, 'C3002258')
        # résistance de LED du photocoupleur : sous la DevKit (entre ses rangées), 2 lignes de 7
        place('Resistor_SMD', 'R_0805_2012Metric', 'R1%02d' % k, '150R', 72.0 + 7.0 * i,
              88.0 if not bas else 95.5, 90, {'1': A, '2': GPIO[k - 1]}, 'C17471')
        p1, p8 = padpos(u, '1'), padpos(u, '8')
        if not bas:
            assert p1[1] > YT + 3 and p8[1] < YT - 3, ('TLP haut', k, p1, p8)
        else:
            assert p1[1] < YB - 3 and p8[1] > YB + 3, ('TLP bas', k, p1, p8)

a, c = padpos(u1, '1'), padpos(u1, '4')
assert a[0] < XB - 6 and c[0] > XB + 6, ('HLK-5M05', a, c)
print('PM12', [padpos(pm12, n) for n in '1234'], 'HLK5M', [padpos(u1, n) for n in '1234'])
j4 = [f for f in board.GetFootprints() if f.GetReference() == 'J4'][0]
print('J4 pin1', padpos(j4, '1'), 'pin19', padpos(j4, '19'))
pcbnew.SaveBoard(OUTDIR + 'affiche_led_placed.kicad_pcb', board)
json.dump(dict(parts=parts, slots=SLOTS, BW=BW, BH=BH, YBAR=YT, YT=YT, YB=YB, XB=XB), open(OUTDIR + 'meta.json', 'w'), indent=1)
print('composants', len(parts), 'nets', len(nets))
