// ============================================================================
//  page.h  -  interface web : page principale (/) et page des réglages (/reglages)
// ============================================================================
#pragma once

// styles communs aux deux pages (servis à /style.css)
const char CSS_COMMUN[] PROGMEM = R"CSS(
:root{--f:#101216;--c:#1b1e25;--l:#2a2f3a;--t:#eef0f4;--m:#9aa3b2;--a:#f2b33d;--v:#3ddc6a}
*{box-sizing:border-box}body{margin:0;background:var(--f);color:var(--t);font:16px/1.4 system-ui,sans-serif}
main{max-width:640px;margin:auto;padding:14px}
header{display:flex;align-items:center;gap:10px;margin:2px 0 12px}header h1{font-size:22px;margin:0;flex:1}
.dot{width:10px;height:10px;border-radius:50%;background:#555}.dot.ok{background:var(--v)}
.c{background:var(--c);border-radius:14px;padding:14px;margin-bottom:12px}
h2{font-size:15px;color:var(--m);font-weight:600;margin:0 0 10px}
.l{display:flex;align-items:center;gap:10px;margin:8px 0}.l>span{min-width:110px;color:var(--m)}
input[type=range]{flex:1;accent-color:var(--a);height:30px;min-width:0}
select{max-width:100%;min-width:0;flex:1}
button,select,input[type=time],input[type=text],input[type=number]{background:var(--l);color:var(--t);border:0;border-radius:10px;padding:10px 12px;font-size:16px;min-height:44px}
button{cursor:pointer}button:active{filter:brightness(1.3)}.on{background:var(--a)!important;color:#1d1400;font-weight:600}
.v{min-width:46px;text-align:right;color:var(--m);font-style:normal;font-variant-numeric:tabular-nums}
small,a{color:var(--m)}footer{display:flex;flex-wrap:wrap;gap:6px 16px;font-size:13px;color:var(--m);margin:6px 2px 30px}
)CSS";

const char PAGE_INDEX[] PROGMEM = R"HTML(<!DOCTYPE html><html lang="fr"><head>
<meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>Affiche LED</title><link rel="stylesheet" href="/style.css"><style>
#pw{display:block;width:100%;min-height:110px;font-size:30px;font-weight:700;border-radius:18px;letter-spacing:.02em;background:#2b2f39;color:var(--m)}
#pw.on{background:var(--a);color:#1d1400;box-shadow:0 0 40px rgba(242,179,61,.35)}
.fx{display:grid;grid-template-columns:repeat(auto-fill,minmax(150px,1fr));gap:8px}
.an{grid-template-columns:minmax(0,1fr)}.an button{min-height:56px;font-size:17px;text-align:left;padding-left:16px}
.ap{display:flex;gap:6px;flex-wrap:wrap;margin-top:2px}.ap span{display:flex;align-items:center;gap:5px;font-size:12px;color:var(--m)}
.ap i{width:14px;height:14px;border-radius:50%;background:var(--a)}
</style></head><body><main>
<header><span class="dot" id="dot"></span><h1>Affiche LED</h1><a href="/reglages">Réglages</a></header>
<button id="pw" onclick="s('power',S.power?0:1)">…</button>
<div class="c" style="margin-top:12px"><div class="l"><span>Luminosité générale</span><input type="range" min="0" max="255" id="master" oninput="s('master',this.value)"><i class="v" id="mv"></i></div>
<div class="ap" id="ap"></div></div>
<div class="c"><h2>Animations</h2><div class="fx an" id="an"></div></div>
<div class="c"><h2>Effets</h2><div class="fx" id="fx"></div>
<div class="l"><span>Vitesse</span><input type="range" min="1" max="100" id="vitesse" oninput="s('vitesse',this.value)"><i class="v" id="vv"></i></div>
<div class="l" id="pl"><span id="pn">Réglage</span><input type="range" min="0" max="255" id="param" oninput="s('param',this.value)"><i class="v" id="pv"></i></div></div>
<footer><span id="info"></span><a href="/reglages">Réglages et mise à jour</a></footer>
</main><script>
let S={},E=[],T={},occupe=0;const $=i=>document.getElementById(i);
const vit=v=>'×'+(Math.pow(2,(v-50)/25)).toFixed(2).replace(/\.?0+$/,'');
function s(k,v){occupe=Date.now();if(k=='power')S.power=+v;
 clearTimeout(T[k]);T[k]=setTimeout(()=>fetch('/api/set?'+k+'='+encodeURIComponent(v)).then(r=>r.json()).then(maj).catch(()=>{}),60);
 if(k=='master')$('mv').textContent=Math.round(v/2.55)+' %';if(k=='vitesse')$('vv').textContent=vit(v);if(k=='param')$('pv').textContent=Math.round(v/2.55)+' %';
 if(k=='power')majPw();}
function majPw(){$('pw').textContent=S.power?'ALLUMÉE':'ÉTEINTE';$('pw').className=S.power?'on':''}
function maj(d){S=d;$('dot').className='dot ok';majPw();
 const libre=id=>document.activeElement!==$(id)&&Date.now()-occupe>800;
 if(libre('master')){$('master').value=d.master;$('mv').textContent=Math.round(d.master/2.55)+' %'}
 E.forEach(e=>$('e'+e.id).className=e.id==d.effet?'on':'');
 if(libre('vitesse')){$('vitesse').value=d.vitesse;$('vv').textContent=vit(d.vitesse)}
 const ef=E.find(e=>e.id==d.effet),r=ef&&ef.r;$('pl').style.display=r?'':'none';if(r)$('pn').textContent=r;
 if(libre('param')){$('param').value=d.param;$('pv').textContent=Math.round(d.param/2.55)+' %'}
 const A=$('ap');if(!A.children.length)A.innerHTML=d.zones.map((z,i)=>z.u?`<span><i id="qi${i}"></i><em id="qn${i}" style="font-style:normal"></em></span>`:'').join('');
 d.zones.forEach((z,i)=>{if(!z.u)return;$('qn'+i).textContent=z.n;$('qi'+i).style.opacity=.12+.88*z.l/100});
 $('info').textContent='v'+d.ver+' · '+d.ip+' · chaleur '+d.ch+' W'+(d.red<100?' (limitée à '+d.red+' %)':'');}
function lire(){fetch('/api/etat').then(r=>r.json()).then(maj).catch(()=>{$('dot').className='dot'})}
fetch('/api/effets').then(r=>r.json()).then(e=>{E=e;
 const b=x=>`<button id="e${x.id}" onclick="s('effet',${x.id})"></button>`;
 $('an').innerHTML=E.map(x=>x.a?b(x):'').join('');$('fx').innerHTML=E.map(x=>x.a?'':b(x)).join('');
 E.forEach(x=>$('e'+x.id).textContent=x.n);lire();setInterval(lire,800)});
</script></body></html>)HTML";

const char PAGE_REGLAGES[] PROGMEM = R"HTML(<!DOCTYPE html><html lang="fr"><head>
<meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>Réglages - Affiche LED</title><link rel="stylesheet" href="/style.css"><style>
.z{border-top:1px solid var(--l);padding:10px 0}.z:first-of-type{border:0}
.zt{display:flex;align-items:center;gap:8px}.zt b{min-width:42px}.zt input{flex:1;min-width:0}
.z .l>span{min-width:70px}.bar{height:5px;border-radius:3px;background:var(--l);overflow:hidden}.bar i{display:block;height:100%;background:var(--a);width:0}
progress{width:100%;height:16px}
.row{display:flex;gap:8px;flex-wrap:wrap}.bl{display:flex;align-items:center;gap:8px;border-top:1px solid var(--l);padding:8px 0}
.bl:first-child{border:0}.bl>span{flex:1;min-width:0}.bl input{width:90px}
.act{background:var(--f);border-radius:12px;padding:10px;margin:8px 0}.ah{display:flex;gap:6px;align-items:center;flex-wrap:wrap}
.ah b{min-width:26px;color:var(--m)}.ah select{flex:0 1 auto}.ah input{width:76px}.ah .sp{flex:1}
.ah button,.chips button{min-height:36px;padding:6px 10px;font-size:14px}.chips{display:flex;flex-wrap:wrap;gap:5px;margin:8px 0}
.chips .g{background:#3a3150}.pi{flex-wrap:wrap}.pi>span{flex-basis:100%}.l input[type=number]{width:110px;flex:none}
.ah select,.ah input,.tm input{min-height:38px;padding:6px 8px}.ah input{width:62px}.ah button{padding:6px 9px}.tm{display:flex;gap:8px;align-items:center;flex-wrap:wrap;color:var(--m);font-size:14px}.tm input{width:70px}
</style></head><body><main>
<header><span class="dot" id="dot"></span><h1>Réglages</h1><a href="/">← Commande</a></header>
<div class="c"><h2>Pondération des zones</h2>
<small>Réglez le <b>maximum</b> de chaque zone pour égaliser les luminosités, et le <b>minimum</b> pour qu'une zone faiblement allumée reste visible.
« Tester » allume la zone seule pendant 20 s ; « Comparer » allume tout en fixe.</small>
<p style="display:flex;gap:8px;flex-wrap:wrap"><button onclick="fixe()">Comparer : tout allumé</button><button onclick="s('solo',-1)">Arrêter le test</button></p>
<div id="zones"></div></div>
<div class="c"><h2>Animations personnalisées</h2>
<small>Une animation = une suite d'actions jouées dans l'ordre : allumer ou éteindre une ou plusieurs zones, avec une durée de fondu (0 = immédiat), puis un temps d'attente avant l'action suivante (0 = en même temps que la suivante). La séquence recommence à chaque cycle, tout éteint au départ.</small>
<div id="pl"></div><p class="row"><button onclick="edit(-1)">+ Nouvelle animation</button></p>
<div id="ed" hidden><h2 id="et"></h2>
<div class="l"><span>Nom</span><input type="text" id="en" maxlength="27" style="flex:1;min-width:0"></div>
<div id="ea"></div><p class="row"><button onclick="ajout()">+ Ajouter une action</button></p>
<small id="dd"></small>
<div class="l"><span>Cycle (s)</span><input type="number" id="ec" min="0" step="0.1" placeholder="auto" oninput="duree()"></div>
<div class="l"><span>En boucle (s)</span><input type="number" id="eb" min="0" step="0.5" placeholder="1 cycle"></div>
<small>Cycle vide = durée de la séquence. Mode boucle vide = un cycle, 0 = pas dans la boucle.</small>
<p class="row"><button class="on" onclick="sauve(1)">Enregistrer et lancer</button><button onclick="sauve(0)">Enregistrer</button><button onclick="$('ed').hidden=true">Fermer</button></p>
<p id="em"></p></div></div>
<div class="c"><h2>Mode boucle : durée des animations intégrées</h2>
<small>Temps de jeu de chaque animation avant de passer à la suivante, en secondes. Vide = un cycle complet ; 0 = pas dans la boucle. Les animations personnalisées passent après, avec la durée choisie dans leur éditeur.</small>
<div id="bl"></div></div>
<div class="c"><h2>Fonctionnement</h2>
<div class="l"><span>Au démarrage</span><select id="dem" onchange="s('demarrage',this.value)"></select></div>
<div class="l"><span>Limite chaleur</span><input type="range" min="0" max="20" id="lim" oninput="s('lim',this.value)"><i class="v" id="lv"></i></div>
<small id="ch"></small>
<div class="l"><span>Programmation</span><button id="prog" onclick="s('prog',S.prog?0:1)">…</button></div>
<div class="l"><span>Allumage</span><input type="time" id="on" onchange="s('on',this.value)"></div>
<div class="l"><span>Extinction</span><input type="time" id="off" onchange="s('off',this.value)"></div>
<small id="heure"></small></div>
<div class="c"><h2>Mise à jour du programme</h2>
<small>Dans l'IDE Arduino : <b>Croquis &gt; Exporter les binaires compilés</b>, puis choisissez le fichier <b>AfficheLED.ino.bin</b>.</small>
<p><input type="file" id="f" accept=".bin"></p><p><button class="on" onclick="envoi()">Envoyer le programme</button></p>
<progress id="p" max="100" value="0"></progress><p id="m"></p></div>
<footer><span id="info"></span><a href="#" onclick="if(confirm('Redémarrer l\'ESP32 ?'))fetch('/restart');return false">Redémarrer</a></footer>
</main><script>
let S={},E=[],T={},occupe=0;const $=i=>document.getElementById(i);
const hm=m=>String(Math.floor(m/60)).padStart(2,'0')+':'+String(m%60).padStart(2,'0');
const pc=v=>Math.round(v/2.55)+' %';
function s(k,v){occupe=Date.now();if(k=='prog')S.prog=+v;
 clearTimeout(T[k]);T[k]=setTimeout(()=>fetch('/api/set?'+k+'='+encodeURIComponent(v)).then(r=>r.json()).then(maj).catch(()=>{}),60);
 if(k=='lim')$('lv').textContent=+v?v+' W':'aucune';}
function fixe(){const e=E.find(e=>e.n=='Fixe');if(e)s('effet',e.id)}
function maj(d){S=d;$('dot').className='dot ok';
 const act=document.activeElement,libre=id=>act!==$(id)&&Date.now()-occupe>800;
 const Z=$('zones');if(!Z.children.length)Z.innerHTML=d.zones.map((z,i)=>z.u?`<div class="z"><div class="zt"><b>Z${i+1}</b>
  <input type="text" id="n${i}" maxlength="16" onchange="s('n${i}',this.value)"><button id="o${i}" onclick="s('z${i}o',S.zones[${i}].o?0:1)"></button><button onclick="s('solo',${i})">Tester</button></div>
  <div class="l"><span>Maximum</span><input type="range" min="0" max="255" id="x${i}" oninput="s('z${i}x',this.value);$('xv${i}').textContent=pc(this.value)"><i class="v" id="xv${i}"></i></div>
  <div class="l"><span>Minimum</span><input type="range" min="0" max="128" id="m${i}" oninput="s('z${i}n',this.value);$('mv${i}').textContent=pc(this.value)"><i class="v" id="mv${i}"></i></div>
  <div class="bar"><i id="l${i}"></i></div></div>`:'').join('');
 d.zones.forEach((z,i)=>{if(!z.u)return;if(act!==$('n'+i))$('n'+i).value=z.n;
  $('o'+i).textContent=z.o?'Active':'Désactivée';$('o'+i).className=z.o?'on':'';$('l'+i).style.width=z.l+'%';
  if(libre('x'+i)){$('x'+i).value=z.mx;$('xv'+i).textContent=pc(z.mx)}if(libre('m'+i)){$('m'+i).value=z.mn;$('mv'+i).textContent=pc(z.mn)}});
 if(act!==$('dem'))$('dem').value=d.demarrage;
 if(libre('lim')){$('lim').value=d.lim;$('lv').textContent=d.lim?d.lim+' W':'aucune'}
 $('ch').textContent='Chaleur sur la carte : '+d.ch+' W'+(d.red<100?' · luminosité réduite à '+d.red+' %':'');
 $('prog').textContent=d.prog?'ACTIVE':'inactive';$('prog').className=d.prog?'on':'';
 if(act!==$('on'))$('on').value=hm(d.on);if(act!==$('off'))$('off').value=hm(d.off);
 $('heure').textContent=d.heure?'Heure de l\'affiche : '+d.heure:'Heure indisponible (pas d\'Internet)';
 $('info').textContent='v'+d.ver+' · '+d.ip+' · Wi-Fi '+d.rssi+' dBm';}
function envoi(){const f=$('f').files[0];if(!f){$('m').textContent='Choisissez d\'abord un fichier .bin';return}
 const x=new XMLHttpRequest(),fd=new FormData();fd.append('firmware',f);
 x.upload.onprogress=e=>$('p').value=e.loaded/e.total*100;
 x.onload=()=>{$('m').textContent=x.status==200?'Terminé : redémarrage… la page revient dans 15 s.':'Échec : '+x.responseText;if(x.status==200)setTimeout(()=>location.reload(),15000)};
 x.onerror=()=>$('m').textContent='Échec de l\'envoi';x.open('POST','/update');x.send(fd);$('m').textContent='Envoi…'}
function lire(){fetch('/api/etat').then(r=>r.json()).then(maj).catch(()=>{$('dot').className='dot'})}
// ---- animations personnalisées et mode boucle
let A=[],ES=-1;
const sec=ms=>String(Math.round(ms/10)/100).replace('.',',');
const lsec=v=>Math.round(parseFloat(String(v).replace(',','.'))*1000)||0;
const enc=v=>v===''?1:(lsec(v)<=0?0:Math.max(500,lsec(v)));
const dec=b=>b==1?'':(b==0?'0':sec(b).replace(',','.'));
function post(u,o){return fetch(u,{method:'POST',body:new URLSearchParams(o)}).then(r=>{
 if(r.status==401)throw 'Identifiez-vous : rechargez la page.';if(!r.ok)return r.text().then(t=>{throw t});return r.json()})}
function chargeE(){return fetch('/api/effets').then(r=>r.json()).then(e=>{E=e;const D=$('dem');D.innerHTML='';
 E.forEach(x=>D.add(new Option(x.n,x.id)));if(S.demarrage!=null)D.value=S.demarrage;
 $('bl').innerHTML=E.filter(x=>x.a&&!x.p&&x.id).map(x=>`<div class="bl"><span>${esc(x.n)}</span>
  <input type="number" min="0" step="0.5" value="${dec(x.b)}" placeholder="${sec(x.c)}" onchange="boucle(${x.id},this)"><small>s</small></div>`).join('');
 const P=E.filter(x=>x.p);$('pl').innerHTML=P.length?P.map(x=>`<div class="bl pi"><span>${esc(x.n)}<br><small>cycle ${sec(x.c)} s · boucle : ${x.b==0?'non':x.b==1?'1 cycle':sec(x.b)+' s'}</small></span>
  <button onclick="s('effet',${x.id})">▶</button><button onclick="edit(${x.s},0)">Modifier</button><button onclick="edit(${x.s},1)">Copier</button><button onclick="suppr(${x.s},'${esc(x.n).replace(/'/g,'')}')">✕</button></div>`).join(''):'<small>Aucune pour l\'instant.</small>';})}
const esc=t=>String(t).replace(/[&<>"]/g,c=>({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;'}[c]));
function boucle(id,el){post('/api/boucle',{id,b:enc(el.value)}).then(chargeE).catch(e=>alert(e))}
function suppr(k,n){if(confirm('Supprimer « '+n+' » ?'))post('/api/perso',{s:k,del:1}).then(()=>{$('ed').hidden=true;chargeE()}).catch(e=>alert(e))}
function edit(k,copie){$('em').textContent='';
 const ouvre=(d)=>{ES=copie?-1:k;A=d.a.map(a=>({z:a[0],v:a[1],f:a[2],w:a[3]}));$('en').value=d.n+(copie?' (copie)':'');
  $('ec').value=d.c?sec(d.c).replace(',','.'):'';$('eb').value=dec(d.b);$('et').textContent=ES<0?'Nouvelle animation':'Modifier l\'animation';
  rendu();$('ed').hidden=false;$('ed').scrollIntoView({behavior:'smooth'})};
 if(k<0)ouvre({n:'',c:0,b:1,a:[[0,100,500,1000]]});
 else fetch('/api/perso?s='+k).then(r=>r.json()).then(ouvre)}
const UT=()=>S.zones.map((z,i)=>z.u?i:-1).filter(i=>i>=0);
const GR=[['Broche',15],['Contours',112],['Tout',-1]];
function rendu(){$('ea').innerHTML=A.map((a,i)=>`<div class="act"><div class="ah"><b>${i+1}</b>
 <select onchange="A[${i}].v=this.value=='1'?100:0;rendu()"><option value="1"${a.v?' selected':''}>Allumer</option><option value="0"${a.v?'':' selected'}>Éteindre</option></select>
 ${a.v?`<input type="number" min="1" max="100" value="${a.v}" onchange="A[${i}].v=Math.min(100,Math.max(1,+this.value||100))"><small>%</small>`:''}<span class="sp"></span>
 <button onclick="bouge(${i},-1)">↑</button><button onclick="bouge(${i},1)">↓</button><button onclick="A.splice(${i}+1,0,{...A[${i}]});rendu()">⧉</button><button onclick="A.splice(${i},1);rendu()">✕</button></div>
 <div class="chips">${UT().map(z=>`<button class="${a.z>>z&1?'on':''}" onclick="A[${i}].z^=${1<<z};rendu()">${esc(S.zones[z].n)}</button>`).join('')}
 ${GR.map(g=>`<button class="g" onclick="groupe(${i},${g[1]})">${g[0]}</button>`).join('')}</div>
 <div class="tm">Fondu <input type="number" min="0" step="0.05" value="${sec(a.f).replace(',','.')}" onchange="A[${i}].f=Math.min(65000,lsec(this.value));duree()"> s · attente <input type="number" min="0" step="0.05" value="${sec(a.w).replace(',','.')}" onchange="A[${i}].w=Math.min(65000,lsec(this.value));duree()"> s</div></div>`).join('');duree()}
function groupe(i,m){if(m<0)m=UT().reduce((x,z)=>x|1<<z,0);A[i].z=(A[i].z&m)==m?A[i].z&~m:A[i].z|m;rendu()}
function bouge(i,d){const j=i+d;if(j<0||j>=A.length)return;[A[i],A[j]]=[A[j],A[i]];rendu()}
function ajout(){const p=A[A.length-1];A.push({z:0,v:100,f:p?p.f:250,w:p?p.w:300});rendu()}
function duree(){let t=0,f=0;A.forEach(a=>{f=Math.max(f,t+a.f);t+=a.w});const d=Math.max(t,f),c=lsec($('ec').value);
 $('dd').textContent='Durée de la séquence : '+sec(d)+' s · '+A.length+'/40 actions'+(c&&c<d?' — attention : le cycle coupe la fin de la séquence':'')}
function sauve(lancer){if(A.length>40){$('em').textContent='40 actions au maximum';return}
 const o={s:ES,n:$('en').value,c:lsec($('ec').value),b:enc($('eb').value),a:A.map(a=>[a.z,a.v,a.f,a.w].join(',')).join(';')};
 if(lancer)o.lancer=1;$('em').textContent='Enregistrement…';
 post('/api/perso',o).then(r=>{ES=r.s;$('em').textContent='Enregistrée'+(lancer?' et lancée sur l\'enseigne.':'.');$('et').textContent='Modifier l\'animation';chargeE()}).catch(e=>$('em').textContent=e)}
fetch('/api/etat').then(r=>r.json()).then(d=>{maj(d);return chargeE()}).then(()=>setInterval(lire,1000));
</script></body></html>)HTML";
