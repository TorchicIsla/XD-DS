{
const VER='0.5.9',BLD='';
const SINCE=''; /* the build puts here the last good build its notes start after (what's new is this build's), or '' */
/* Pokémon XD or Pokémon XG (the game says which): each keeps its own achievements, places, trades and made faces */
const ED=(()=>{try{return localStorage.getItem('xded')==='xg'?'xg':'xd'}catch(e){return 'xd'}})(),K=k=>ED==='xg'?k+'_xg':k,FD=ED==='xg'?'faces_xg/':'faces/',KEEPN=ED==='xg'?'achxg':'ach';
function edition(ed){if(ed!=='xg'&&ed!=='xd'||ed===ED)return false;try{localStorage.setItem('xded',ed);if(localStorage.getItem('xded')!==ed)return false}catch(e){return false}location.reload();return true}
const NOTES=null; /* the build puts this version's release notes here (CHANGELOG-dual-screen.md) */
/* page errors: kept for SAVE A REPORT, and a small red mark on the ball */
const PERR=[];const perr=m=>{if(PERR.length<30)PERR.push(new Date().toLocaleTimeString()+' '+m);const b=document.getElementById('ball');if(b)b.classList.add('err')};
addEventListener('error',e=>perr((e.message||'error')+' @'+(e.lineno||0)));addEventListener('unhandledrejection',e=>perr('promise: '+(e.reason&&e.reason.message||e.reason)));
const esc=s=>String(s??'').replace(/[&<>"']/g,c=>({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;',"'":'&#39;'}[c]));
const TY={Normal:'#9a9a70',Fire:'#e8762a',Water:'#4f7fe0',Grass:'#5fb03e',Electric:'#e0b800',Bug:'#8fa018',Dark:'#5a4a40',Flying:'#8a78d8',Poison:'#9a3a9a',Psychic:'#e8487a',Ground:'#c8a850',Ghost:'#6a5a98',Ice:'#5ac8c8',Shadow:'#4a1e88',Fighting:'#b8402e',Rock:'#b8a038',Steel:'#a8a8c0',Dragon:'#6a40e8','???':'#68a090'};
/* 1.0: a type's key for the XD MENUS look's own type pills (ui/xdt_<key>.png, from the game's battle): '' for none */
const TYK=new Set(['normal','fire','water','grass','electric','bug','dark','flying','poison','psychic','ground','ghost','ice','fighting','rock','steel','dragon']);
const tyk=t=>{t=String(t||'').toLowerCase();return TYK.has(t)?t:t==='???'?'unknown':''};
const tyc=t=>{t=String(t||'').toLowerCase();for(const k in TY)if(k.toLowerCase()===t)return TY[k];return '#555'};
const ST={psn:['PSN','poison','#9a3fb8'],brn:['BRN','burn','#d9542c'],par:['PAR','paralysis','#c9a414'],slp:['SLP','sleep','#5d6b86'],frz:['FRZ','freeze','#3aa6d8'],fnt:['FNT','fainted','#444']};
const LONG={poison:'psn',bad_poison:'psn',burn:'brn',paralysis:'par',sleep:'slp',freeze:'frz',fainted:'fnt'};
let PIECES=false,sel=0;
const SUB=(()=>{try{return JSON.parse(localStorage.getItem('xdsub')||'{}')}catch(e){return{}}})(),subSave=()=>{try{localStorage.setItem('xdsub',JSON.stringify(SUB))}catch(e){}};
/* sample in the shape of the extended party.json the patched game will write */
const data=window.XDSample||{in_battle:false,area:'',sub:'',party:[],shadows:[],items:[],areas:[],tips:[],dexinfo:{},memo:[]};
const $=id=>document.getElementById(id);
const pct=(a,b)=>b?Math.max(0,Math.min(100,a/b*100)):0;
const hc=p=>p<=20?'r':p<=50?'y':'';
const gen=g=>g==='m'?'<span class="bl">♂</span>':g==='f'?'<span class="pk">♀</span>':'';
const pic=m=>`<span class="lt">${esc((m.name||'?')[0])}</span>`+(m.pic?`<img src="${esc(m.pic)}" alt="" onerror="this.remove()">`:'');
/* XD's box icon of a species row (three frames, animated); fb: the picture shown until the icon file is there */
/* ICOK: icons already shown once. A redrawn grid shows them straight away, without the face picture flashing in while the
   new <img> loads (that flash was the glitch when the Memo redrew). */
const ICOK=new Set();
function icok(img){ICOK.add(img.getAttribute('src'));img.closest('.bx').classList.add('ok')}
const bicon=(row,sh,fb)=>{if(!row)return '';const u=`${FD}${row}_icon${sh?'_shiny':''}.png`,ok=ICOK.has(u);
 return `<span class="bx${ok?' ok':''}">${fb&&!ok?`<img class="fb" src="${esc(fb)}" alt="" onerror="this.remove()">`:''}<span class="bi"><img src="${u}" alt="" style="animation-delay:-${Date.now()%(document.body.classList.contains('bounce')?880:660)}ms" onload="icok(this)" onerror="this.parentNode.remove()"></span></span>`};
const row=(t,v)=>`<div class="r"><div class="tag">${t}</div><div class="val tx">${v}</div></div>`;
const memo=(t,body,cls='')=>`<div class="memo ${cls}"><div class="tab tx">${t}</div><div class="box">${body}</div></div>`;
/* opts.js: the engine's options (More Shadow Pokémon, level cap, split, Fairy, Pokédex size, randomizer, XG). Off: nothing changes on the page. */
let OPTS={shadows:83,base:83,more:0,mt:0,cap:0,split:0,fairy:0,dex:386,rando:0,xg:0};
window.XDOpts=o=>{if(!o)return;if(o.ed&&edition(o.ed))return;const k=JSON.stringify(o);if(k===JSON.stringify(OPTS))return;OPTS=Object.assign({},OPTS,o);document.body.classList.toggle('bounce',!!OPTS.bounce);if(!(OPTS.shadows>0))OPTS.shadows=83;
 if(OPTS.fairy&&!TY.Fairy)TY.Fairy='#e48bd0';const p=PAGES[cur];party();if(p==='ph')home();if(p==='p8')tipsPage();if(p==='p3')dex();if(p==='p7')achv();if(p==='p6'&&!BASK)battle()};
let ptab=SUB.pt||'moves';
const catTag=c=>OPTS.split&&c!=null?`<span class="ty cat c${c}">${['STATUS','PHYS','SPEC'][c]||''}</span>`:'';
const capped=m=>OPTS.cap>0&&m.level>=OPTS.cap;
/* STATS tab: the stat, its bar, IV and EV; the nature's raised stat in red ▲, lowered in blue ▼ (game order HP Atk Def SpA SpD Spe) */
/* LETTERS tab (0.5.7, Unown around Orre): the 26 letters caught around Orre, this Unown's letter, the ones somewhere in the
   area you are in (the game's own place names, as where.js gives them), and a hint for the letter you tap; ! and ? come at 26 */
const UL='ABCDEFGHIJKLMNOPQRSTUVWXYZ!?';let uSel='';
function lettersTab(m){const u=data.unown||{},sp=u.spots||[],mask=u.mask|0,got={},at={};
 sp.forEach((x,i)=>{at[x[0]]=x[1];if((mask>>i)&1)got[x[0]]=1});
 const n=Object.keys(got).length,here=l=>!got[l]&&at[l]&&PLACE&&pn(at[l])===pn(PLACE),me=UL[m.letter]||'';
 if(!uSel||!UL.includes(uSel))uSel=[...UL].find(here)||[...UL].find(l=>at[l]&&!got[l])||me||'A';
 const tile=l=>{const lk=(l==='!'||l==='?')&&n<26,cls=[got[l]?'f':here(l)?'h':'',lk?'lk':'',l===me?'me':'',l===uSel?'sel':''].join(' ');
  return `<button class="ul ${cls}" data-ul="${l==='?'?'q':l==='!'?'x':l}">${l}</button>`};
 const L=uSel,lk=(L==='!'||L==='?');
 const hint=lk?(n<26?['Not yet','Comes as a Mystery Gift once you have all 26 letters.']:['Mystery Gift','Look for it on the companion\'s Mystery Gift.']):
  got[L]?['Caught',`Found in ${at[L]||'Orre'}.`]:at[L]?[`Somewhere in ${at[L]}`,here(L)?'You\'re in this area now: look around!':'Go there and look around.']:['—',''];
 return `<div class="urh"><b>UNOWN REPORT</b><span>${n} / 26 found${n<26?' · ! and ? at 26':''}</span></div><div class="ubar"><i style="width:${n/26*100}%"></i></div>
 <div class="ugrid">${[...UL].map(tile).join('')}</div>
 <div class="ulook"><span class="ubig ${got[L]?'f':''}">${L}</span><div><small>WHERE TO LOOK</small><b>${esc(hint[0])}</b><span>${esc(hint[1])}</span></div>
 <div class="uleg"><span><i class="f"></i>Found</span><span><i class="me"></i>This Unown</span><span><i class="h"></i>In this area</span></div></div>`}
function statsTab(m){const N=['HP','ATTACK','DEFENSE','SP. ATK','SP. DEF','SPEED'];
 return `<div class="sth tx"><span></span><span></span><span>STAT</span><span>IV</span><span>EV</span></div>`+N.map((n,i)=>{const c=i===m.nu?'up':i===m.nd?'dn':'';
  return `<div class="mv tx stl ${c}"><span>${n}${c==='up'?' ▲':c==='dn'?' ▼':''}</span><span class="sb"><i style="width:${Math.min(100,(m.stats[i]||0)/2.55)}%"></i></span><span>${m.stats[i]??'--'}</span><span>${m.iv?m.iv[i]:'--'}</span><span>${m.ev?m.ev[i]:'--'}</span></div>`}).join('');}
/* the party as six cards with XD's box icons (layout B); a card opens the summary below (moves, stats, the 3D model) */
let PVIEW='one'; /* 0.5.8: the six-card view is gone (user: it doesn't make sense to have); the party opens on a summary */
