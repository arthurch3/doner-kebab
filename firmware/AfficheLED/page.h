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
<title>Döner Kebab</title><link rel="apple-touch-icon" href="/apple-touch-icon.png"><link rel="icon" type="image/png" href="/apple-touch-icon.png"><meta name="apple-mobile-web-app-title" content="Döner Kebab"><meta name="apple-mobile-web-app-capable" content="yes"><meta name="apple-mobile-web-app-status-bar-style" content="black"><meta name="theme-color" content="#101216"><link rel="stylesheet" href="/style.css"><style>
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
<title>Réglages - Affiche LED</title><link rel="apple-touch-icon" href="/apple-touch-icon.png"><link rel="stylesheet" href="/style.css"><style>
.z{border-top:1px solid var(--l);padding:10px 0}.z:first-of-type{border:0}
.zt{display:flex;align-items:center;gap:8px}.zt b{min-width:42px}.zt input{flex:1;min-width:0}
.z .l>span{min-width:70px}.bar{height:5px;border-radius:3px;background:var(--l);overflow:hidden}.bar i{display:block;height:100%;background:var(--a);width:0}
progress{width:100%;height:16px}
</style></head><body><main>
<header><span class="dot" id="dot"></span><h1>Réglages</h1><a href="/">← Commande</a></header>
<div class="c"><h2>Pondération des zones</h2>
<small>Réglez le <b>maximum</b> de chaque zone pour égaliser les luminosités, et le <b>minimum</b> pour qu'une zone faiblement allumée reste visible.
« Tester » allume la zone seule pendant 20 s ; « Comparer » allume tout en fixe.</small>
<p style="display:flex;gap:8px;flex-wrap:wrap"><button onclick="fixe()">Comparer : tout allumé</button><button onclick="s('solo',-1)">Arrêter le test</button></p>
<div id="zones"></div></div>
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
fetch('/api/effets').then(r=>r.json()).then(e=>{E=e;E.forEach(x=>$('dem').add(new Option(x.n,x.id)));lire();setInterval(lire,1000)});
</script></body></html>)HTML";
