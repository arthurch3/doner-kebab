import json, matplotlib
matplotlib.use('Agg')
import matplotlib.pyplot as plt
B=json.load(open('/home/claude/ballast.json'))
gp=[16,17,18,19,21,22,23,25,26,27,32,33,4,14]
orig=['A (animée)']*4+['B (animée)']*3+['C (fixe)']*7
col=['orange']*4+['bleu']*3+['orange','rouge','orange','bleu','rouge','rouge','vert']
k=lambda v:('%gk'%(v/1000)).replace('.',',')
rows=[]
for i,(n,N,Vs,a,b,pq,pr,d) in enumerate(B):
    n=n.replace('Deco','Déco')
    rows.append(['Z%d'%(i+1),n,orig[i],'%d %s'%(N,col[i]),'%d V'%Vs,'GPIO%d'%gp[i],'R6%02d = %s'%(i+1,k(a)),'R7%02d = %s'%(i+1,k(b)),('%.2f W'%pq).replace('.',',')])
fig=plt.figure(figsize=(11.69,8.27))
fig.text(0.04,0.94,'4 - LES 14 ZONES : câblage, GPIO et résistances ballast (carte v3)',fontsize=16,weight='bold')
W=[0.06,0.16,0.10,0.10,0.09,0.08,0.11,0.11,0.11]
t=plt.table(cellText=rows,colLabels=['Bornier','Zone','Origine','LEDs (estim.)','Tension','ESP32','Ballast 1','Ballast 2','Q1 max (253 V)'],
            colWidths=W,cellLoc='center',loc='upper center',bbox=[0.04,0.27,0.92,0.62])
t.auto_set_font_size(False); t.set_fontsize(9.5)
for (r,c),cell in t.get_celld().items():
    if r==0: cell.set_facecolor('#dde4f0'); cell.set_text_props(weight='bold')
    elif r<=7: cell.set_facecolor('#fff7e6')
    if c==1 and r>0: cell.set_text_props(ha='left'); cell._loc='left'
plt.axis('off')
fig.text(0.04,0.22,
"• Rangée du HAUT de la carte : Z1-Z7 (zones animées, anciennes cartes A et B).  Rangée du BAS : Z8-Z14 (zones fixes, ancien bloc C).\n"
"• Tensions de chaîne estimées (≈ 2 V par LED orange/rouge, ≈ 2,9 V par LED bleue/verte). Le ballast est choisi pour que la chaîne s'allume\n"
"   au moins ~45 % de chaque demi-alternance même à 207 V, sans dépasser ≈ 0,55 W par résistance 2512 à 253 V.\n"
"• Courant par zone ≈ 9,5 mA (Rs = 68 Ω). Chaleur totale sur la carte ≈ 16,5 W si les 14 zones sont à 100 % : boîtier ventilé obligatoire.\n"
"• Si une zone éclaire nettement moins que les autres, sa chaîne est plus longue que prévu : mesurer sa tension avant de changer R6xx/R7xx.",
fontsize=9.5,va='top')
fig.savefig('schema_4_zones.svg')
