# Génère les schémas électroniques de l'adaptation ESP32 de l'affiche LED
import schemdraw
import schemdraw.elements as elm
from schemdraw.elements import IcPin

schemdraw.config(fontsize=11, lw=1.4)
OUT = '/home/claude/schema_v3/'
HT = '#b30000'   # couleur zone haute tension
BT = '#0b5394'   # couleur zone basse tension


def w(d, p1, p2, shape='-', color=None):
    """Fil entre deux points."""
    kw = {'color': color} if color else {}
    return d.add(elm.Wire(shape, **kw).at(p1).to(p2))


# ---------------------------------------------------------------- 1. ALIMENTATION
with schemdraw.Drawing(file=OUT + 'schema_1_alimentation.svg', show=False) as d:
    d.config(unit=2.5)
    d += elm.Label().at((6, 3.2)).label('1 - ENTRÉE SECTEUR ET ALIMENTATIONS', fontsize=15, halign='left')
    d += elm.Label().at((6, 2.4)).label('Tout ce qui est en ROUGE est relié au 230 V : ne jamais toucher sous tension',
                                        fontsize=10, color=HT, halign='left')

    Ltop = d.add(elm.Dot(open=True).at((0, 0)).label('L\n230 V~', 'left', color=HT))
    d += (F1 := elm.Fuse().right().at((0, 0)).label('F1  fusible 500 mA 250 V\n(5TR, soudé)', color=HT).color(HT))
    d += elm.Line().right(3).color(HT)
    A = d.add(elm.Dot().color(HT))
    Nb = d.add(elm.Dot(open=True).at((0, -7)).label('N', 'left', color=HT))
    d += elm.Line().right().to((A.center[0], -7)).color(HT)
    B = d.add(elm.Dot().color(HT))
    d += elm.ResistorVar().at(A.center).down().to(B.center).color(HT)
    d += elm.Label().at((A.center[0]+0.9, -3.5)).label('RV1\nvaristance\n10D471K', halign='left', fontsize=10, color=HT)

    # rails
    xs = {'pm05': 13, 'pm12': 23, 'br': 38}
    w(d, A.center, (xs['br'] - 3, 0), color=HT)
    w(d, B.center, (xs['br'] - 3, -7), color=HT)

    def module(x, name, label, outs, col_out):
        ic = elm.Ic(pins=[IcPin('~', side='left', anchorname='AC1', pos=0.75),
                          IcPin('~', side='left', anchorname='AC2', pos=0.25),
                          IcPin(outs[0], side='right', anchorname='P', pos=0.75),
                          IcPin(outs[1], side='right', anchorname='M', pos=0.25)],
                    size=(2.6, 3.6)).theta(0).at((x, -5.3))
        d.add(ic)
        d.add(elm.Label().at((ic.center[0] if hasattr(ic,'center') else x+1.3, -1.1)).label(label, fontsize=10))
        d.add(elm.Wire('|-', color=HT).at((x - 3.0, 0)).to(ic.AC1))
        d.add(elm.Dot().at((x - 3.0, 0)).color(HT))
        d.add(elm.Wire('|-', color=HT).at((x - 3.0, -7)).to(ic.AC2))
        d.add(elm.Dot().at((x - 3.0, -7)).color(HT))
        return ic

    pm05 = module(xs['pm05'], 'PM05', 'U1  HLK-5M05\n(isolé 3 kV)\n230 V~ → 5 V 1 A', ('+Vo', '-Vo'), BT)
    d += elm.Line().at(pm05.P).right(2).color(BT)
    d += elm.Dot(open=True).label('BT_5VR\n(vers D5, page 2)', 'right', color=BT)
    d += elm.Line().at(pm05.M).right(2).color(BT)
    d += elm.Dot(open=True).label('BT_GND', 'right', color=BT)

    pm12 = module(xs['pm12'], 'PM12', 'U2  HLK-PM12\n230 V~ → 12 V 0,25 A\n(sortie reliée à HV−)', ('+Vo', '-Vo'), HT)
    d += elm.Line().at(pm12.P).right(3).color(HT)
    p12 = d.add(elm.Dot().color(HT))
    d += elm.Line().right(1).color(HT)
    d += elm.Dot(open=True).label('HS_P12 (+12 V)', 'right', color=HT)
    d += elm.Line().at(pm12.M).right(3).color(HT)
    m12 = d.add(elm.Dot().color(HT))
    d += elm.Line().right(1).color(HT)
    d += elm.Dot(open=True).label('HS_HVM (HV−)', 'right', color=HT)
    d += elm.Capacitor(polar=True).at(p12.center).down().to(m12.center).color(HT).label('C2\n100 µF\n25 V', 'left', ofst=0.1)

    br = module(xs['br'], 'BR', 'D1…D4  pont de 4 diodes\nM7 (1000 V 1 A, SMA)', ('+', '−'), HT)
    d += elm.Line().at(br.P).right(2.5).color(HT)
    d += elm.Dot(open=True).label('HT_HVP = HV+ (≈ 325 V crête,\nNON filtré)', 'right', color=HT)
    d += elm.Line().at(br.M).right(2.5).color(HT)
    d += elm.Dot(open=True).label('HS_HVM (HV−)', 'right', color=HT)

    d += elm.Label().at((6, -9.5)).label(
        'Notes :  • PAS de condensateur de filtrage sur HV+ : on garde une tension redressée "brute" comme le montage d\'origine.\n'
        '            • HV− (moins du pont) et le −Vo du HLK-PM12 sont reliés : c\'est la masse de la partie haute tension.\n'
        '            • BT_GND n\'est JAMAIS relié à HV− : l\'isolation passe uniquement par U1 (HLK-5M05) et les photocoupleurs TLP250H (fente de 1,8 mm dans le PCB).',
        fontsize=9.5, halign='left', valign='top')

# ---------------------------------------------------------------- 2. COMMANDE BASSE TENSION
with schemdraw.Drawing(file=OUT + 'schema_2_commande_BT.svg', show=False) as d:
    d.config(unit=2.5)
    d += elm.Label().at((-12, 17.5)).label('2 - COMMANDE (BASSE TENSION, isolée du secteur) - 14 zones', fontsize=15, halign='left', color=BT)
    gp = [16, 17, 18, 19, 21, 22, 23, 25, 26, 27, 32, 33, 4, 14]
    esp_pins = [IcPin('GPIO13', side='left', anchorname='G13', pos=0.2),
                IcPin('GND', side='left', anchorname='GND', pos=0.5),
                IcPin('5V', side='left', anchorname='VIN', pos=0.85)]
    esp_pins += [IcPin(f'GPIO{g}', side='right', anchorname=f'G{g}') for g in gp]
    esp = d.add(elm.Ic(pins=esp_pins, size=(4, 15), pinspacing=1.0, edgepadH=0.6).theta(0).at((0, 0)))
    d += elm.Label().at((2, 15.9)).label('ESP32 DevKitC (enfichée sur J4 + J3, ou J4 + J5)', fontsize=10)
    for i, g in enumerate(gp):
        p = getattr(esp, f'G{g}')
        d += elm.Line().at(p).right(1).color(BT)
        d += elm.Resistor().right().label(f'R1{i+1:02d}  150 Ω', fontsize=9, color=BT).color(BT)
        d += elm.Line().right(1).color(BT)
        d += elm.Dot(open=True).label(f'broche 2 (anode) de U1{i+1:02d} = TLP250H zone Z{i+1}', 'right', fontsize=9.5, color=BT)
    y5 = esp.VIN[1]
    d += elm.Dot(open=True).at((-12, y5)).label('BT_5VR\n(HLK-5M05 +Vo)', 'left', color=BT)
    d += elm.Schottky().right().label('D5  SS14', color=BT).color(BT)
    v5 = d.add(elm.Dot().color(BT))
    w(d, v5.center, esp.VIN, '-', BT)
    d += elm.Capacitor(polar=True).at(v5.center).down(2.2).color(BT)
    d += elm.Label().at((v5.center[0]+0.5, v5.center[1]-1.1)).label('C1 100 µF 25 V', fontsize=9.5, halign='left', color=BT)
    d += elm.Ground().color(BT)
    d += elm.Line().at(esp.GND).left(2).color(BT)
    d += elm.Ground().color(BT)
    d += elm.Label().at((esp.GND[0] - 2.0, esp.GND[1] + 0.5)).label('BT_GND (HLK −Vo)', fontsize=8.5, color=BT)
    d += elm.Line().at(esp.G13).left(5).color(BT)
    d += elm.Button().down().color(BT)
    d += elm.Ground().color(BT)
    d += elm.Label().at((esp.G13[0] - 5.6, esp.G13[1] - 1.3)).label('bouton externe\nsur bornier J2', fontsize=9.5, color=BT, halign='right')
    d += elm.Label().at((-12, -7.5)).label(
        'Notes :  • Broche 3 (cathode) de chaque TLP250H reliée à BT_GND. Courant LED ≈ (3,3 − 1,6) / 150 ≈ 11 mA.\n'
        '            • D5 empêche le 5 V de l\'USB de remonter dans le HLK-5M05 quand l\'ESP32 est programmé en USB.\n'
        '            • J4 = rangée commune ; J3 à 25,4 mm (DevKitC officielle) ou J5 à 22,86 mm (clones étroits).',
        fontsize=9.5, halign='left', valign='top')

# ---------------------------------------------------------------- 3. UN CANAL (x8)
with schemdraw.Drawing(file=OUT + 'schema_3_canal_x8.svg', show=False) as d:
    d.config(unit=2.5)
    RAIL = -7.0
    d += elm.Label().at((-9, 11.5)).label('3 - UN CANAL DE ZONE  (14 fois sur la carte, Z1…Z14)', fontsize=15, halign='left')
    opto = d.add(elm.Ic(pins=[IcPin('K', pin='3', side='left', anchorname='K', pos=0.3),
                              IcPin('A', pin='2', side='left', anchorname='A', pos=0.7),
                              IcPin('Vo', pin='6+7', side='right', anchorname='VO', pos=0.5),
                              IcPin('Vcc', pin='8', side='top', anchorname='VCC', pos=0.7),
                              IcPin('GND', pin='5', side='bottom', anchorname='GND', pos=0.7)],
                         size=(3, 4)).theta(0).at((0, 0)))
    cx = opto.center[0]
    d += elm.Label().at((cx - 1.8, opto.center[1] + 3.0)).label('U101…U114  TLP250H', fontsize=10, halign='right')
    d += elm.Line().at((cx, 9.5)).to((cx, RAIL - 1.5)).linestyle('--').color('gray')
    d += elm.Label().at((cx, 10.0)).label('◄ BASSE TENSION   |   HAUTE TENSION (230 V) ►', fontsize=10)
    # BT
    d += elm.Line().at(opto.A).left(1).color(BT)
    d += elm.Resistor().left().label('R1xx  150 Ω', color=BT).color(BT)
    d += elm.Dot(open=True).label('GPIO (ESP32)', 'left', color=BT)
    d += elm.Line().at(opto.K).left(4).color(BT)
    d += elm.Dot(open=True).label('BT_GND', 'left', color=BT)
    # alim driver
    d += elm.Line().at(opto.VCC).up(1.5).color(HT)
    vc = d.add(elm.Dot().color(HT))
    d += elm.Line().up(1).color(HT)
    d += elm.Dot(open=True).label('HS_P12 (+12 V)', 'left', color=HT)
    d += elm.Line().at(vc.center).right(3).color(HT)
    d += elm.Capacitor().down(1.6).color(HT)
    d += elm.Dot(open=True).label('HS_HVM (HV−)', 'bottom', color=HT)
    d += elm.Label().at((vc.center[0] + 3.5, vc.center[1] - 0.8)).label('C3xx 100 nF', fontsize=9, halign='left', color=HT)
    d += elm.Line().at(opto.GND).down().to((opto.GND[0], RAIL)).color(HT)
    # grille
    d += elm.Line().at(opto.VO).right(1).color(HT)
    d += elm.Resistor().right().label('R2xx  4,7 kΩ', color=HT).color(HT)
    g = d.add(elm.Dot().color(HT))
    d += elm.Line().right(8).color(HT)
    q1 = d.add(elm.NFet().anchor('gate').right().color(HT))
    d += elm.Label().at((q1.center[0] + 1.0, q1.center[1])).label('Q1xx  MOSFET N 600 V\nFQD2N60CTM (TO-252)', fontsize=10, halign='left', color=HT)
    d += elm.Resistor().at(g.center).down().to((g.center[0], RAIL)).color(HT)
    d += elm.Label().at((g.center[0] - 0.5, (g.center[1] + RAIL) / 2)).label('R3xx\n100 kΩ', fontsize=10, halign='right', color=HT)
    # source / Rs
    d += elm.Line().at(q1.source).down(1.5).color(HT)
    s = d.add(elm.Dot().color(HT))
    d += elm.Resistor().down().to((s.center[0], RAIL)).color(HT)
    d += elm.Label().at((s.center[0] + 0.6, (s.center[1] + RAIL) / 2)).label('R5xx = Rs\n68 Ω (≈9,5 mA)', fontsize=10, halign='left', color=HT)
    d += elm.Resistor().at(s.center).left(3.0).color(HT)
    d += elm.Label().at((s.center[0] - 1.5, s.center[1] - 0.6)).label('R4xx 1 kΩ', fontsize=9.5, color=HT)
    q2 = d.add(elm.BjtNpn(circle=True).reverse().flip().anchor('base').color(HT))
    print('Q2 C', q2.collector, 'E', q2.emitter)
    d += elm.Label().at((q2.center[0] - 0.9, q2.center[1] - 0.2)).label('Q2xx\nMMBT3904', fontsize=9.5, halign='right', color=HT)
    d += elm.Line().at(q2.collector).up().to((q2.collector[0], g.center[1])).color(HT)
    d += elm.Dot().at((q2.collector[0], g.center[1])).color(HT)
    d += elm.Line().at(q2.emitter).down().to((q2.emitter[0], RAIL)).color(HT)
    # rail
    d += elm.Line().at((opto.GND[0], RAIL)).to((s.center[0] + 2.5, RAIL)).color(HT)
    for xx in (g.center[0], q2.emitter[0], s.center[0]):
        d += elm.Dot().at((xx, RAIL)).color(HT)
    d += elm.Dot(open=True).at((s.center[0] + 2.5, RAIL)).label('HS_HVM (HV−)', 'right', color=HT)
    # drain -> chaîne -> HV+
    dx, dy = q1.drain
    top = dy + 7.5
    d += elm.Dot(open=True).at((dx, top)).color(HT).label('bornier COM = HV+ commun', 'right', color=HT)
    d += elm.Line().down(0.5).color(HT)
    d += elm.LED().down(2.5).color('#b38600')
    d += elm.Label().at((dx + 1.0, top - 1.8)).label('chaîne(s) LED de la zone x\n(n LED en série, k chaînes en parallèle)', fontsize=9.5, halign='left', color='#8a6800')
    d += elm.Line().down(0.4).color(HT)
    d += elm.Dot(open=True).color(HT)
    d += elm.Label().at((dx + 0.5, top - 3.4)).label('bornier Zx (retour de la chaîne)', fontsize=9.5, halign='left', color=HT)
    d += elm.Resistor().down().to((dx, dy + 0.3)).color(HT)
    d += elm.Label().at((dx + 0.6, (top - 3.4 + dy) / 2)).label('R6xx + R7xx\n2 × 2512 1 W en série\n(ballast : valeur selon\nla zone, voir page 4)', fontsize=9.5, halign='left', color=HT)
    d += elm.Line().down().to((dx, dy)).color(HT)
    d += elm.Label().at((-9, RAIL - 2.2)).label(
        'Fonctionnement :  GPIO à 1 → LED du TLP250H allumée → Vo = 12 V → Q1 conduit.   (xx = zone 01…14)\n'
        'Q2 + Rs forment un LIMITEUR DE COURANT : dès que Rs × I ≈ 0,65 V, Q2 tire la grille vers le bas.  I ≈ 0,65 V / Rs  (≈ 9,5 mA par chaîne avec 68 Ω).\n'
        'Le PWM de l\'ESP32 (jusqu\'à ~20 kHz grâce au TLP250) fait varier la luminosité de la zone.\n'
        'La chaleur (tension secteur − tension de la chaîne) × I est partagée entre R6xx+R7xx (≤ 0,55 W chacune) et Q1xx (cuivre 2 faces).',
        fontsize=9.5, halign='left', valign='top')
print('ok')
