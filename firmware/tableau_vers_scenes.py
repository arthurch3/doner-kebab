# Convertit les lignes du tableau « Animations de l'enseigne » en tableaux C pour scenes.h
import sys, json, collections
Z = {"Tout":"TOUT","Broche (Kebab 1-4)":"BROCHE","Kebab 1":"KEBAB1","Kebab 2":"KEBAB2","Kebab 3":"KEBAB3","Kebab 4":"KEBAB4",
     "Contours (1-3)":"CONTOURS","Contour 1":"CONTOUR1","Contour 2":"CONTOUR2","Contour 3":"CONTOUR3",
     "Contour broche":"CONTOUR_BROCHE","Décos":"DECOS","Texte DONER":"TEXTE_DONER","Texte KEBAB":"TEXTE_KEBAB",
     "Cadre bleu":"CADRE","Plaques":"PLAQUES"}
E = {"ON":"ON","OFF":"OFF","ON-OFF":"ON_OFF","VAGUE":"VAGUE","SCINTILLEMENT":"SCINTILLEMENT","ALTERNANCE":"ALTERNANCE","CLIGNOTEMENT":"CLIGNOTEMENT"}
def num(v):
    if v is None: return 0.0
    if isinstance(v,dict): v = v.get("number", v.get("value"))
    if isinstance(v,dict): v = v.get("number")
    return round(float(v),3)
rows = json.load(open(sys.argv[1]))
anims = collections.OrderedDict()
for r in rows:
    if not r or not r[0] or not r[1] or not r[2]: continue
    anims.setdefault(r[0], []).append(r)
out = []
for n,(nom,lignes) in enumerate(anims.items(), 1):
    out.append(f"const Etape ANIM{n}[] = {{   // {nom}")
    out.append("  // zones                                       effet          début  durée  f.in   f.out  vitesse v.fin")
    for r in lignes:
        zs = " | ".join(Z[z.strip()] for z in r[1].split(","))
        vals = [num(r[i]) for i in (3,4,6,7,8,9)]
        out.append(f"  {{{zs + ',':<46} {E[r[2]] + ',':<14} " + ", ".join(f"{v:g}".ljust(5) for v in vals) + "},")
    out.append("};\n")
out.append("const Scene SCENES[] = {")
for n,nom in enumerate(anims, 1):
    out.append(f'  {{"{nom}", ANIM{n}, sizeof(ANIM{n}) / sizeof(Etape)}},')
out.append("};")
print("\n".join(out))
