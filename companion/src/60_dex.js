function national(){if(!DEX)return[];const by={};for(const k in DEX){const d=DEX[k];if(d.n>=1&&d.n<=Math.max(386,OPTS.dex|0)&&!(d.n in by))by[d.n]=+k}
 return Object.keys(by).map(Number).sort((a,b)=>a-b).map(n=>{const id=by[n],s=CAUGHT.has(id)?(DEX[id].sh?'snag':'caught'):SEEN.has(id)?'seen':'unk';
  return {n,id,s,name:s==='unk'?'?????':DEX[id].name,pic:`${FD}${id}_small.png`}})}
function currentList(){return memoMode==='nat'?national():data.memo}
function findEntry(id){return currentList().find(x=>x.id===id)||data.memo.find(x=>x.id===id)||national().find(x=>x.id===id)}
function dex(){
 const L=data.memo,c=L.filter(e=>e.s!=='seen').length,n=L.filter(e=>e.s==='snag').length;
 const T=['NORMAL','FIRE','WATER','GRASS','ELECTRIC','ICE','FIGHTING','POISON','GROUND','FLYING','PSYCHIC','BUG','ROCK','GHOST','DRAGON','DARK','STEEL'].concat(OPTS.fairy?['FAIRY']:[]);
 const g4=(OPTS.dex|0)>386;if(!g4)memoG4=false;
 const em=!!(ENTX&&ENTX.wild);if(!em)memoEm=false;
 $('p3').innerHTML=`<div class="dsearch"><button class="dq ${memoKP?'on':''}" id="dq">${memoQ?esc(memoQ):'<i>Search by name or number</i>'}</button>${memoQ?'<button class="dqx" data-k="clr">✕</button>':''}<span id="dqn"></span></div>
 <div class="two" style="grid-template-columns:repeat(3,minmax(0,1fr));margin-bottom:14px">${row('SEEN',L.length)}${row('CAUGHT',c)}${row('SNAGGED',n)}</div>
 <div class="chips ${em||g4?'tight':''}">${[['nat','NATIONAL'],['met','MET']].map(f=>`<button class="chip2 ${memoMode===f[0]?'on':''}" data-m="${f[0]}">${f[1]}</button>`).join('')}<span style="width:14px"></span>${[['all','ALL'],['caught','CAUGHT'],['snag','SNAGGED']].map(f=>`<button class="chip2 ${memoFilter===f[0]?'on':''}" data-f="${f[0]}">${f[1]}</button>`).join('')}${em?`<button class="chip2 ${memoEm?'on':''}" data-em="1">EMERALD</button>`:''}${g4?`<button class="chip2 ${memoG4?'on':''}" data-g4="1">GEN 4+</button>`:''}<button class="tysel ${memoType?'on':''}" id="dty" style="${memoType?'background:'+tyc(memoType):''}">${memoType||'TYPE'} ▾</button></div>
 ${memoTP&&!memoKP?`<div class="kp kpt">${['',...T].map(t=>`<button data-ty="${t}" style="${t?'background:'+tyc(t):''}">${t||'ALL'}</button>`).join('')}</div>`:''}${memoKP?`<div class="kp">${[...'ABCDEFGHIJKLMNOPQRSTUVWXYZ'].map(c=>`<button data-k="${c}">${c}</button>`).join('')}${[...'0123456789.-'].map(c=>`<button data-k="${c}">${c}</button>`).join('')}<button data-k="bs">⌫</button><button class="w4" data-k="clr">CLEAR</button><button class="w5" data-k=" ">SPACE</button><button class="w4 y" data-k="done">DONE</button></div>`:''}
 <div class="frame" id="dgrid" style="height:${memoKP||memoTP?478:672}px;padding:14px;overflow:auto"></div>`;dexGrid()}
function dexGrid(){const g=$('dgrid');if(!g)return;const q=memoQ.trim().toLowerCase();
 const list=currentList().filter(e=>(memoFilter==='all'||(memoFilter==='caught'?(e.s==='caught'||e.s==='snag'):e.s==='snag'))
  &&(!q||(e.s!=='unk'&&String(e.name).toLowerCase().includes(q))||String(e.n)===q.replace(/^0+/,'')||String(e.n).padStart(3,'0')===q)
  &&(!memoType||(e.s!=='unk'&&DEX&&DEX[e.id]&&(DEX[e.id].t||[]).some(t=>String(t).toUpperCase()===memoType)))
  &&(!memoEm||(ENTX&&ENTX.wild&&(ENTX.wild[natNo(e.id)]||[]).length))&&(!memoG4||e.n>386));
 const qn=$('dqn');if(qn)qn.textContent=q||memoType||memoEm?list.length+' found':memoG4&&list.length?`${list.length} · No.${list[0].n}–${list[list.length-1].n}`:'';
 g.innerHTML=`${list.length?`<div class="grid">${list.map(e=>`<div class="ent ${e.s} tx" data-n="${e.id}" role="button" tabindex="0"><span class="ic">${e.id?pic({name:e.name})+bicon(e.id,false,e.pic):pic(e)}</span>${e.s==='unk'?'':'<span class="mark"></span>'}<small>No.${String(e.n).padStart(3,'0')}</small><b>${esc(e.name)}</b></div>`).join('')}</div>`:`<div class="tx" style="padding:30px;font:700 28px var(--f);color:#888">${memoMode==='nat'&&!DEX?"Waiting for the game's data…":q||memoType||memoEm||memoG4?'Nothing matches.':'Nothing here yet.'}</div>`}`;
}
const SN=['HP','ATTACK','DEFENSE','SP. ATK','SP. DEF','SPEED'],SC=['#ff5959','#f5ac78','#fae078','#9db7f5','#a7db8d','#fa92b2'];
function info(id){ /* sample entries, or the live species from dex.js */
 if(!DEX)return data.dexinfo[id]||null;const d=DEX[id];if(!d)return null;
 let root=id,guard=0;while(DEX[root]&&DEX[root].from&&DEX[DEX[root].from]&&guard++<5)root=DEX[root].from;
 const evo=[[DEX[root]?DEX[root].name:d.name,'',root]],walk=(x,k)=>{if(k>4||!DEX[x])return;for(const e of DEX[x].ev){evo.push([e[1],e[2],e[0]]);walk(e[0],k+1)}};walk(root,0);
 const found=d.ws.length?`Shadow · ${d.ws[0][0]}`:d.wp.length?`Poké Spot · ${d.wp[0][0]}`:'';
 return {name:d.name,types:[...new Set((d.t||[]).map(t=>String(t).toUpperCase()))],ability:d.ab.join(' / '),found,stats:d.b,evo,moves:d.mv,tm:d.tm||[],tu:d.tu||[],cat:d.cat,e:d.e,ws:d.ws,wp:d.wp};
}
let ENT=null,ENTX=null,ROMST=null,entT=0,MSUB=SUB.ms||'lv';window.XDEntries=o=>{if(o&&o.e){ENT=o.e;ENTX=o;if(ROMPOP&&o.game){const t=ROMPOP;ROMPOP=0;try{localStorage.setItem('xdromseen',t)}catch(e){}setTimeout(()=>romSheet(o.game),1500)}if(PAGES[cur]==='p3')dex();if($('dexs').classList.contains('on'))entry(entryId);if(PAGES[cur]==='p5')settings()}};
let DUSE=null,DFILE=null;window.XDDataUse=o=>{if(!o)return;const k=JSON.stringify(o);if(k===JSON.stringify(DUSE))return;DUSE=o;if(PAGES[cur]==='p5')settings()};
window.XDDataFile=o=>{if(!o||(DFILE&&DFILE.t===o.t))return;DFILE=o;if(PAGES[cur]==='p5')settings()};
/* 0.5.9: a GBA ROM just picked shows what it unlocked ("EMERALD ADDED!"), once, when its entries are in. A pick already
   there when the page opens (rom.js from before) shows nothing. */
let ROMPOP=0;const ROMSEEN=()=>{try{return +localStorage.getItem('xdromseen')||0}catch(e){return 0}};
window.XDRom=o=>{if(!o)return;const was=ROMST&&ROMST.t;ROMST=o;if(o.ok&&o.t!==was)load('entries.js','entf');
 if(o.ok&&o.t!==ROMSEEN()){if(was==null&&!ROMSEEN()){try{localStorage.setItem('xdromseen',o.t)}catch(e){}}else ROMPOP=o.t}if(PAGES[cur]==='p5')settings()};
const entOf=id=>{const n=DEX&&DEX[id]?DEX[id].n:id;return ENT&&ENT[n]||null};
/* ---- MOVES and WHERE tabs: the disc's moves (level-up, TM/HM, tutors) and, with the Emerald ROM, egg moves, Emerald
   tutors and where it's found in Emerald (GBA tag) ---- */
const GTYPES=['NORMAL','FIGHTING','FLYING','POISON','GROUND','ROCK','BUG','GHOST','STEEL','???','FIRE','WATER','GRASS','ELECTRIC','PSYCHIC','ICE','DRAGON','DARK'];
const tcase=t=>String(t||'').toLowerCase().replace(/(^|[\s\-.(])([a-zé])/g,(m,a,b)=>a+b.toUpperCase());
const natNo=id=>DEX&&DEX[id]?DEX[id].n:id;
function mrow(how,name,type,pow,gba){const T=String(type||'').toUpperCase();
 return `<div class="ml tx"><span class="h">${how}</span><span>${esc(name)}${gba?'<i class="gbat">GBA</i>':''}</span><span class="ty" data-t="${tyk(T)}" style="background:${tyc(T)}">${esc(T)}</span><span class="p">${pow>1?pow:'—'}</span></div>`}
function gmv(m){const x=ENTX&&ENTX.mv&&ENTX.mv[m];return x?[tcase(x[0]),GTYPES[x[1]]||'',x[2]]:null}
function movesTab(id,d){const n=natNo(id),eg=ENTX&&ENTX.egg?ENTX.egg[n]||[]:null,tu=ENTX&&ENTX.tut?ENTX.tut[n]||[]:null;
 const segs=[['lv','LEVEL-UP'],['tm','TM / HM'],['egg','EGG',1],['tu','TUTOR',1]];
 const seg=`<div class="seg">${segs.map(x=>`<button class="${MSUB===x[0]?'on':''} ${x[2]?'em':''}" data-msub="${x[0]}">${x[1]}</button>`).join('')}</div>`;
 const none=t=>`<div class="tx" style="color:#888;font:600 19px var(--f);padding:8px 0">${t}</div>`,rom='Add a Pokémon GBA ROM in ⚙ settings to see these.';
 let body='';
 if(MSUB==='lv')body=(d.moves||[]).map(m=>mrow('Lv '+m[0],m[1],m[2],m[3])).join('')||none('—');
 else if(MSUB==='tm')body=(d.tm||[]).slice().sort((a,b)=>a[0]-b[0]).map(m=>mrow(m[0]>100&&m[0]<=108?'HM'+String(m[0]-100).padStart(2,'0'):'TM'+String(m[0]).padStart(2,'0'),m[1],m[2],m[3])).join('')||none('Learns no TMs or HMs.');
 else if(MSUB==='egg')body=eg===null?none(rom):eg.length?eg.map(m=>{const x=gmv(m);return x?mrow('EGG',x[0],x[1],x[2]):''}).join('')+'<div class="hint2">Breed it in Emerald with a parent that knows the move, then trade it over.</div>':none('No egg moves.');
 else{const xd=(d.tu||[]).map(m=>mrow('XD',m[1],m[2],m[3])).join(''),em=tu===null?none(rom):tu.map(m=>{const x=gmv(m);return x?mrow('EMERALD',x[0],x[1],x[2]):''}).join('');body=(xd+em)||none('No move tutors.')}
 return seg+body}
/* 0.5.9: the rest of ORRE DS's places for WHERE: wild grass and overworld Pokémon (wild.js), fishing (FSPOTS), the legendaries
   (RUMOR), Mystery Gifts (GIFT), achievement rewards, the Day Care's eggs and evolving. Levels "now": next to the story's next boss */
let WILD=null;window.XDWild=o=>{if(!o)return;const k=JSON.stringify(o);if(WILD&&k===JSON.stringify(WILD))return;WILD=o;if($('dexs').classList.contains('on')&&entryTab==='where')entry(entryId)};
const REWMON={213:'visit10',147:'colo3',98:'dock',118:'item10',246:'win200'};
/* what each GBA game brings (the guests mirror kSlotGames in stream_overlay.cpp, by Pokédex number; rare ones count too) */
const GBAG={Ruby:{c:'#ff4a5a',d:'#a8121e',g:'rgba(255,60,70,.28)',v:[327,263,255,190,307,265,311,270,191,193,72,320,313,325,198,202,74,290]},
 Sapphire:{c:'#4a8cff',d:'#1a4ab8',g:'rgba(60,120,255,.28)',v:[206,225,203,278,258,298,222,211,360,314,351,92,109,95]},
 Emerald:{c:'#3ee08a',d:'#178a4a',g:'rgba(40,220,120,.25)',v:[331,324,185,161,252,370,366,200,215,163]},
 FireRed:{c:'#ff5a3c',d:'#b8241a',g:'rgba(255,80,50,.28)',v:[4,209,39,43,25,1,79,172,35,63,238,174,132]},
 LeafGreen:{c:'#8ee04a',d:'#4a9a1a',g:'rgba(140,220,70,.25)',v:[352,234,241,29,357,223,339,129,7,358,235,173,66,312]}};
function romSheet(game){const G=GBAG[game];if(!G)return;const st=$('stage');let el=st.querySelector('.sheet');if(el)el.remove();
 const em=game==='Emerald',fo=Object.keys(FOSSILS).find(n=>FOSSILS[n][1]===game),ic=n=>{const r=fRow(+n);return r?`<img src="${FD}${r}_small.png" alt="" onerror="this.remove()">`:''};
 const U=(h,p,ics)=>`<div class="ru"><b>✓ ${h}</b><p>${p}</p>${ics?`<div class="ics">${ics}</div>`:''}</div>`;
 let b='';
 if(em&&GART&&GART.contest)b+=U('CONTESTS','Hoenn TV is open in MINIGAMES: five categories, four ranks, real ribbons that trade back'+(GART.fx?', and every move\'s own effect':'')+'.');
 b+=U('POKé SPOT VISITORS',`${game}'s Pokémon now visit the Poké Spots (two a day at each) once you've dealt with the trouble at the lab${SET.slot?'':', with the GBA slot setting on in ⚙'}.`,G.v.map(ic).join(''));
 b+=U('POKéDEX',em&&GART&&GART.sprites?`Emerald's own entries and sprites in DEX, for all 386.`:`${game}'s own Pokédex entries in DEX.`);
 if(em&&GART&&GART.sprites)b+=U('ORRE WALKER','Your pal walks with Emerald\'s animated sprites.');
 if(fo)b+=U('LINK REWARD',`Trade with ${game} for the ${FOSSILS[fo][0].toUpperCase()}. Kaminko revives it.`,ic(fo));
 if(!em)b+=U('ALSO WITH EMERALD','Contests and the Walker\'s sprites come from an Emerald ROM.');
 st.insertAdjacentHTML('beforeend',`<div class="sheet romadd" style="--gc:${G.c};--gd:${G.d};--gg:${G.g}"><div class="ttl"><div class="k">GBA GAME ADDED</div><h2>${game.toUpperCase()} ADDED!</h2><div class="s">HERE'S WHAT YOU UNLOCKED</div></div><div class="body">${b}</div><div class="yn"><button class="y" data-shok="1">GREAT!</button></div></div>`)}
const FOSSILS={138:['Helix Fossil','FireRed'],140:['Dome Fossil','LeafGreen'],345:['Root Fossil','Ruby'],347:['Claw Fossil','Sapphire'],142:['Old Amber','Emerald']};
const lvNow=(story,lo,hi,m)=>{const b=WILD&&WILD.boss|0;if(!story||b<=0)return[m[1],m[2]];const a=Math.min(100,Math.max(2,b+lo));return[a,Math.min(100,Math.max(a,b+hi))]};
const lvTxt=L=>`Lv ${L[0]}${L[1]!==L[0]?'–'+L[1]:''} now`;
function whereMore(id,d,n){
 const B=(t,x)=>`<div><b>${t}</b> ${x}</div>`,out=[],after=WILD&&WILD.after;
 const wild=(list,on,tag)=>{if(!WILD||!on)return;const at=[];let L=null,rare=0,late=0,night=0;
  for(const p of list||[])for(const m of p[4])if(m[0]===n&&(!m[5]||WILD.con)){at.push(p[0]);L=L||lvNow(p[1],p[2],p[3],m);rare|=m[4];late|=m[3];night|=m[6]|0}
  if(at.length)out.push(B(tag,`${esc(at.join(', '))}${late&&!after?' · after the story':` · ${lvTxt(L)}`}${rare?' · rare':''}${night?' · at night':''}`))};
 wild(WILD&&WILD.g,WILD&&WILD.gon,'WILD GRASS');wild(WILD&&WILD.o,WILD&&WILD.oon,'OVERWORLD');
 if(FISHO&&FISHO.on){const at=[];let f0=null;for(const s of FSPOTS)for(const f of fishOf(s))if(f[0]===n){at.push(s.name);f0=f0||f}
  if(at.length)out.push(B('FISHING',`${esc(at.join(', '))} · ${lvTxt(fLv(f0))}${f0[3]?' · rare':''}`))}
 const lk=String(d.name||'').toLowerCase().replace(/[^a-z]/g,''),lg=RUMOR[lk];if(lg)out.push(B('LEGENDARY',`${esc(lg.where)} · ${esc(lg.hint)}`));
 const gf=GIFT[lk];if(gf)out.push(B('GIFT',`Mystery Gift · ${esc(gf.why)}`));
 const fo=FOSSILS[n];if(fo)out.push(B('FOSSIL',`${fo[0]} · the ${fo[1]} Link reward, then Kaminko revives it at his manor${WILD&&WILD.con?' (Complete Pokédex: after the story he has every fossil for you)':''}`));
 const ra=REWMON[n]&&ACH.find(a=>a.id===REWMON[n]);if(ra)out.push(B('REWARD',`${esc(ra.t)} · ${esc(typeof ra.d==='function'?ra.d():ra.d)}`));
 if(DEX&&d.evo&&d.evo.length>1&&d.evo[0][2]===id&&!lg&&!gf&&n!==298&&n!==360)out.push(B('EGG',`Day Care: leave ${esc(d.evo.slice(1).map(x=>x[0]).filter((x,k,a)=>a.indexOf(x)===k).join(' or '))}${n===32||n===29?' (Nidoran♀ eggs are either one)':''}`));
 const fr=DEX&&DEX[id]&&DEX[id].from;if(fr&&DEX[fr]){const e=(DEX[fr].ev||[]).find(e=>e[0]===id);out.push(B('EVOLVES',`from ${esc(DEX[fr].name)}${e&&e[2]?` (${esc(e[2])})`:''}`))}
 return out.join('')}
function whereTab(id,d){const n=natNo(id),w=ENTX&&ENTX.wild?ENTX.wild[n]||[]:null;
 const orre=`${(d.ws||[]).map(w=>`<div><b>SHADOW</b> ${esc(w[0])} · ${esc(w[1])}${w[2]?` · Lv${w[2]}`:''}</div>`).join('')}${(d.wp||[]).map(w=>`<div><b>POKé SPOT</b> ${esc(w[0])}${w[1]?` · ${esc(w[1])}`:''}</div>`).join('')}${slotSpot(n)>=0?`<div><b>POKé SPOT</b> ${SPOTN[slotSpot(n)]} · ${isJohto(n)?'visiting from Johto until you catch it (5%)':esc(SLOT.game||'GBA game')+' in the slot (today, 5%)'}</div>`:''}${whereMore(id,d,n)}`;
 const em=w===null?'':w.length?w.map(x=>`<div class="wl"><span>${esc(tcase(x[0]))}</span><small>${esc(x[1])} · Lv ${x[2]}${x[3]!==x[2]?'–'+x[3]:''} · ${x[4]}%</small></div>`).join(''):'<div style="color:#888">Not found in the wild in Emerald.</div>';
 return `<div class="where tx"><div class="sec">IN ORRE</div>${orre||'<span style="color:#888">Nothing listed.</span>'}${w===null?'':`<div class="sec">IN EMERALD <span class="gba">FROM YOUR ROM</span></div>${em}`}</div>`}
let entryTab='moves',entryId=0;const WANT=new Set();
function wantModel(row){if(!row)return;if(WANT.has(row)){if(typeof row!=='string')return;WANT.delete(row)}WANT.add(row);try{window.XDNative&&XDNative.want([...WANT].slice(-40).join(','))}catch(e){}} /* 25 = a still pose, i25 = its idle loop, s25 = its turn */
function entry(id){
 const e=findEntry(id);if(!e)return;if(id!==entryId)entryTab=SUB.et&&(SUB.et!=='entry'||entOf(id))?SUB.et:entOf(id)?'entry':'moves';entryId=id;const unk=e.s==='unk';const d=info(id);
 wantModel(id);
 const st=e.s==='snag'?'<span class="mk sn" style="margin:0">SNAGGED</span>':e.s==='caught'?'<span class="mk ok" style="margin:0">CAUGHT</span>':e.s==='seen'?'<span class="mk sn2" style="margin:0">SEEN</span>':'<span class="mk no" style="margin:0">NOT SEEN</span>';
 const tabs=`<div class="mtabs">${[['moves','MOVES'],['where','WHERE'],['entry','ENTRY']].map(t=>`<button class="${entryTab===t[0]?'on':''}" data-tab="${t[0]}">${t[1]}</button>`).join('')}</div>`;
 const right=!d?'':entryTab==='moves'?memo('MOVES',movesTab(id,d),'mtabbed')
  :entryTab==='where'?memo('WHERE',whereTab(id,d),'mtabbed')
  :(()=>{const x=entOf(id),cat=x?x[0]:(d.cat||''),txt=x?x[3]:(d.e||''),hw=x?`<div class="hw">HEIGHT <b>${(x[1]/10).toFixed(1)} m</b> · WEIGHT <b>${(x[2]/10).toFixed(1)} kg</b></div>`:'';
   return memo(esc(cat.toUpperCase()||'ENTRY'),`<div class="where tx">${txt?esc(txt):`<span style="color:#888">${ENT?'No entry for this one.':'Add a Pokémon GBA ROM in ⚙ settings to see Pokédex entries.'}</span>`}${hw}</div>`,'mtabbed')})();
 const body=!d?`<div class="memo" style="height:500px;margin-top:14px"><div class="tab tx">DATA</div><div class="box tx" style="font:600 28px/1.5 var(--f)">Waiting for the game's data…</div></div>`
 :`<div class="dbot"><div style="display:flex;flex-direction:column;gap:14px;min-height:0">
   ${memo('BASE STATS',d.stats.map((v,k)=>`<div class="bs tx"><span>${SN[k]}</span><b>${v}</b><div class="t"><i style="width:${Math.min(100,v/1.6)}%;background:${SC[k]}"></i></div></div>`).join(''),'mstat')}
   ${memo('EVOLUTION',d.evo.length>1?`<div class="evo tx">${d.evo.map((x,k)=>(k===1?'<span>▶</span>':'')+`<span class="e ${x[0]===d.name?'me':''}" ${x[2]&&x[2]!==entryId?`data-evo="${x[2]}"`:''}>${esc(unk&&x[0]===d.name?'?????':x[0])}${x[1]?` <small>${esc(x[1])}</small>`:''}</span>`).join('')}</div>`:'<div class="evo tx" style="color:#888">Does not evolve.</div>','mevo')}
  </div><div style="position:relative;min-height:0">${right}${tabs}</div></div>`;
 $('dexs').innerHTML=`<!-- 0.5.9.1: no BACK of its own: the top bar's ◀ BACK (and B) close it -->
 <div class="dtop"><div class="frame info"><div class="hd tx"><span class="lv">No.${String(e.n).padStart(3,'0')}</span><span>${esc(e.name)}</span></div><div class="pic">${modelBox(id,e)}</div></div>
 <div class="rows">${row('TYPE',d?d.types.map(t=>`<span class="ty" data-t="${tyk(t)}" style="background:${tyc(t)}">${esc(t.toUpperCase())}</span>`).join(''):'—')}${row('ABILITY',d?esc(d.ability):'—')}${row('MEMO',st)}${row('FOUND',d&&d.found?esc(d.found):'—')}</div></div>${body}`;
 $('dexs').classList.add('on');document.body.classList.add('sum');$('title').textContent='POKéMON DATA';$('hb').classList.add('on');
 $('dexs').querySelectorAll('.dbot .memo.mtabbed').forEach(m=>m.style.height='100%');
 
}
$('dexs').addEventListener('click',e=>{const v=e.target.closest('[data-evo]');if(v){entry(+v.dataset.evo);return}const t=e.target.closest('[data-tab]');if(t){entryTab=SUB.et=t.dataset.tab;subSave();entry(entryId);return}const ms=e.target.closest('[data-msub]');if(ms){MSUB=SUB.ms=ms.dataset.msub;subSave();entry(entryId)}});
/* ---- 3D models: idle loop and turntable strips the game draws into faces/ (models.js says which are ready) ---- */
let MODELS={};const IMGS={};
function strip(row,kind){const k=row+'_'+kind;if(!IMGS[k]){const im=new Image();im.src=`${FD}${k}.png?v=${(MODELS[row]&&MODELS[row][kind]||[]).join('_')}`;IMGS[k]=im}return IMGS[k]}
const MVR={};function mst(row){if(!MVR[row]){MVR[row]={mode:'still',paused:true,spin:0,t0:0,pt:0,vel:0,want:''};if(SET.autoplay){MVR[row].want='idle';wantModel('i'+row)}}return MVR[row]}
function playLabel(row){const st=mst(row);return st.want==='idle'?'… LOADING':st.mode==='idle'&&!st.paused?'❚❚ PAUSE':'▶ PLAY'}
function modelBox(row,m){
 const M=row&&MODELS[row];
 if(M&&(M.still||M.idle))return `<div class="mv3" data-row="${row}"><span class="floor"></span><canvas></canvas><div class="hint tx">${M.spin?'◀ DRAG TO TURN ▶':mst(row).want==='spin'?'GETTING THE TURN READY…':'◀ DRAG TO TURN ▶'}</div><div class="ctl"><button data-act="play">${playLabel(row)}</button><button data-act="reset">⟲</button></div></div>`;
 return pic(m)+(row&&location.protocol!=='https:'?'<div class="mv3" style="pointer-events:none"><div class="wait">3D model on its way…</div></div>':'');
}
window.XDModels=m=>{const before=JSON.stringify(MODELS);MODELS=m||{};if(JSON.stringify(MODELS)===before)return;for(const k in IMGS)delete IMGS[k];
 if($('dexs').classList.contains('on'))entry(entryId);else if(PAGES[cur]==='p0')party();else if(PAGES[cur]==='ph')home()};
/* 0.6.0 heat: the models' drawing loop runs only while a model is on screen (it ran every frame, 60 times a second, for good);
   a change to the page that adds a model starts it again */
let FDRUN=false;
/* 1.0: only the models you can see: a hidden page keeps its model in the page (the party page is drawn again on every party
   change, the Pokédex entry stays after it closes), and the loop ran on for good with every page */
const shownModels=()=>[...document.querySelectorAll('.mv3[data-row]')].filter(b=>b.offsetParent!==null);
function frameKick(){if(!FDRUN&&!document.hidden&&document.querySelector('.mv3[data-row]')&&shownModels().length){FDRUN=true;requestAnimationFrame(frameDraw)}}
new MutationObserver(frameKick).observe($('stage'),{childList:true,subtree:true,attributes:true,attributeFilter:['class']});  // pages are shown by their class
function frameDraw(t){
 const boxes=shownModels();if(!boxes.length||document.hidden){FDRUN=false;return}
 for(const box of boxes){
  const row=+box.dataset.row,st=mst(row),M=MODELS[row]||{};
  if(st.want==='idle'&&M.idle){st.want='';st.mode='idle';st.paused=false;st.t0=t;const b=box.querySelector('[data-act=play]');if(b)b.textContent=playLabel(row)}
  if(st.want==='spin'&&M.spin){st.want='';const h=box.querySelector('.hint');if(h)h.textContent='◀ DRAG TO TURN ▶'}
  let kind=st.mode;if(kind==='still'&&!M.still)kind='idle';if(kind==='spin'&&!M.spin)kind=M.still?'still':'idle';
  const meta=M[kind];if(!meta)continue;const [n,fps,w,h]=meta,im=strip(row,kind);if(!im.complete||!im.naturalWidth)continue;
  if(kind!==st.mode&&st.mode!=='spin'&&kind==='idle'&&st.mode==='still'){st.paused=true;st.pt=0}
  const cv=box.querySelector('canvas'),W=cv.clientWidth,H=cv.clientHeight;if(cv.width!==W||cv.height!==H){cv.width=W;cv.height=H}
  if(kind==='spin'&&!drag&&st.vel){st.spin=((st.spin+st.vel)%n+n)%n;st.vel*=0.92;if(Math.abs(st.vel)<0.01)st.vel=0}
  let f=kind==='still'?0:kind==='spin'?st.spin:(st.paused?st.pt:((t-st.t0)/1000*fps)%n);if(kind==='idle'&&!st.paused)st.pt=f;
  const i=Math.floor(f)%n,k=(i+1)%n,a=f-Math.floor(f);
  let sc=Math.min(W/w,H/h)*0.92,x=(W-w*sc)/2,y=(H-h*sc)/2;
  /* the loop lined up with the still pose: its first frame drawn the size and place the still pose is (no jump) */
  const S=M.still;if(kind==='idle'&&S&&S.length>=8&&meta.length>=8&&meta[6]>0&&meta[7]>0){const ss=Math.min(W/S[2],H/S[3])*0.92,sx=(W-S[2]*ss)/2,sy=(H-S[3]*ss)/2;
   const k2=Math.min(S[6]*ss/meta[6],S[7]*ss/meta[7]);if(k2>0&&isFinite(k2)){sc=k2;x=sx+(S[4]+S[6]/2)*ss-(meta[4]+meta[6]/2)*sc;y=sy+(S[5]+S[7])*ss-(meta[5]+meta[7])*sc}}
  /* 0.5.9.1: the still pose breathes a little (it looked frozen; costs nothing: no new pictures from the game) */
  if(kind==='still'){const b=1+0.014*Math.sin(t/650);y+=h*sc*(1-b);sc*=b;x-=w*sc*(b-1)/(2*b)}
  const dw=w*sc,dh=h*sc,ctx=cv.getContext('2d');ctx.clearRect(0,0,W,H);
  ctx.globalAlpha=1;ctx.drawImage(im,i*w,0,w,h,x,y,dw,dh);if(a>0.02){ctx.globalAlpha=a;ctx.drawImage(im,k*w,0,w,h,x,y,dw,dh);ctx.globalAlpha=1}
 }
 requestAnimationFrame(frameDraw);
}
frameKick();document.addEventListener('visibilitychange',frameKick);
$('stage').addEventListener('click',e=>{const b=e.target.closest('.mv3 [data-act]');if(!b)return;e.stopPropagation();const box=b.closest('.mv3'),row=+box.dataset.row,st=mst(row),M=MODELS[row]||{};
 if(b.dataset.act==='reset'){st.mode='still';st.paused=true;st.pt=0;st.spin=0;st.vel=0;if(st.want==='idle')st.want=''}
 else if(!M.idle){st.want=st.want==='idle'?'':'idle';if(st.want)wantModel('i'+row)}
 else if(st.mode!=='idle'){st.mode='idle';st.paused=false;st.t0=performance.now()-st.pt*1000/(M.idle[1]||30)}
 else{st.paused=!st.paused;if(!st.paused)st.t0=performance.now()-st.pt*1000/(M.idle[1]||30)}
 b.closest('.ctl').querySelector('[data-act=play]').textContent=playLabel(row)},true);
let drag=null;
$('stage').addEventListener('pointerdown',e=>{const box=e.target.closest('.mv3[data-row]');if(!box||e.target.closest('[data-act]'))return;const row=+box.dataset.row,st=mst(row);
 if(!MODELS[row]||!MODELS[row].spin){if(st.want!=='spin'){st.want=st.want||'spin';wantModel('s'+row);const h=box.querySelector('.hint');if(h)h.textContent='GETTING THE TURN READY…'}return}st.mode='spin';st.vel=0;drag={box,st,x:e.clientX,start:st.spin,n:MODELS[row].spin[0]};box.setPointerCapture(e.pointerId)});
$('stage').addEventListener('pointermove',e=>{if(!drag)return;const s=parseFloat(($('stage').style.transform.match(/scale\(([^)]+)\)/)||[0,1])[1])||1;
 const step=(e.clientX-drag.x)/s/(672/drag.n),now=performance.now(),prev=drag.st.spin;drag.st.spin=((drag.start-step)%drag.n+drag.n)%drag.n;
 let dv=drag.st.spin-prev;if(dv>drag.n/2)dv-=drag.n;if(dv<-drag.n/2)dv+=drag.n;drag.st.vel=dv*Math.min(1,16/Math.max(1,now-(drag.t||now)));drag.t=now});
addEventListener('pointerup',()=>{drag=null});
/* ---- Gen 3 trade (companion_gba.cpp does the work in the game) ---- */
let G3I=null,G3C=false;let GBA=null;const G3={xs:'party',xb:0,gs:'party',gb:0,px:'',pg:'',n:0,msg:'',cls:''};
window.XDGba=o=>{if(!o)return;GBA=o;if(o.res&&G3.n&&o.res.n===G3.n){G3.n=0;G3.msg=o.res.msg;G3.cls=o.res.ok?'ok':'bad';if(o.res.ok){G3.px='';G3.pg='';G3.done=true;try{localStorage.setItem(K('xdtrades'),String(+(localStorage.getItem(K('xdtrades'))||0)+1));/* 0.5.9: a trade with the game in the GBA slot links it (its fossil) */const sg=SLOT&&SLOT.game;if(sg&&String(GBA.game||'').includes(sg))localStorage.setItem(K('xdlink_'+sg),String(+(localStorage.getItem(K('xdlink_'+sg))||0)+1))}catch(e){}}}
 if(PAGES[cur]==='p4'&&!$('dexs').classList.contains('on'))gen3()};
