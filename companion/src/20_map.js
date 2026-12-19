/* 0.5.9: fast travel (travel.js; companion_act.txt asks the game) and the POKé SPOTS view (spots.js) */
let TRV=null,SPOTS=null,mapSpots=false,ACTN=0;
window.XDTravel=o=>{if(!o)return;const res=o.res&&ACTN&&o.res.n===ACTN?o.res:null;if(res){ACTN=0;toast2(res.msg,3500)}
 const k=JSON.stringify(Object.assign({},o,{res:null}));if(TRV&&k===JSON.stringify(Object.assign({},TRV,{res:null})))return;TRV=o;
 const ohk=window._hk;window._hk=TRV?o.hard+'/'+o.hardok:'';if(PAGES[cur]==='p1'&&!mapAll)map();if(PAGES[cur]==='p4')gen3();if(PAGES[cur]==='p5'&&ohk!==window._hk)settings()};
window.XDSpots=o=>{if(!o)return;const k=JSON.stringify(o);if(SPOTS&&k===JSON.stringify(SPOTS))return;SPOTS=o;if(PAGES[cur]==='p1'&&mapSpots)map()};
function act(cmd){ACTN=Date.now();try{window.XDNative&&XDNative.act&&XDNative.act(cmd+','+ACTN)}catch(_){}toast2('Asking the game…',1500)}
/* the world-map place shown on MAP: its floor from orre.js, unlocked or not from travel.js */
/* 0.5.9: Challenge mode (travel.js: hard -1 no save, 0 Original, 1 Hard, 2 was Hard; hardok: Hard can still be chosen) */
let HARDTAP=0;
function hardRow(gh){const h=TRV?TRV.hard:-1,okH=TRV&&TRV.hardok;
 const note=h<0?'Load your save to choose.':h===1?'On for this save. Can be turned off later, but not back on.':h===2?'Turned off on this save: it can\'t come back.':okH?'Pick it on a new save, before its first battle. Can be turned off later, but not back on.':'Only on a new save, before its first battle.';
 return `${gh('DIFFICULTY')}<div class="setr"><div>Challenge mode<small>Trainers 2 levels higher at the start, up to 5 by the end (Shadow Pokémon up to 3). Smarter battle choices. Bosses hold items.<br><span style="color:#ffd84a">${esc(note)}</span></small></div><div class="seg3"><button class="${h===1?'':'on'}" data-hard="0"${h===1?'':' disabled'}>ORIGINAL</button><button class="${h===1?'on':''}" data-hard="1"${okH?'':' disabled'}>CHALLENGE</button></div></div>`}
function ftBtn(place){if(!TRV)return '';if(!ORRE||!(TRV.places||[]).length)return '<button class="ftb lock" data-fthint="1">✈ OPEN THE WORLD MAP ONCE</button>';const q=ORRE.find(x=>x.name&&pn(x.name)===pn(place));if(!q)return '';
 const t=(TRV.places||[]).find(x=>x.floor===q.floor);if(!t)return '';
 return t.ok?`<button class="ftb" data-ft="${q.floor}">✈ FAST TRAVEL</button>`:'<button class="ftb lock" disabled>🔒 NOT ON THE WORLD MAP YET</button>'}
function spotsView(){const ar=`<div class="ar"><button data-all="1">ALL PLACES</button><button class="spots on" data-spots="1">POKé SPOTS</button>${places().map(a=>`<button data-place="${esc(a)}" class="${VISITED.some(v=>norm(v)===norm(a))?'v':''}">${esc(a.toUpperCase())}</button>`).join('')}</div>`;
 const face=r=>`<span class="pf big"><span class="lt">${esc((nameOf(r)||'?')[0])}</span><img src="${FD}${r}_small.png" alt="" onerror="this.remove()"></span>`;
 const snacks=n=>`<div class="snk">${Array.from({length:10},(_,i)=>`<i class="${i<n?'':'gone'}"></i>`).join('')}</div>`;
 const num=n=>Number(n).toLocaleString('en-US');
 const card=(x,label)=>{if(!x)return `<div class="memo"><div class="tab tx">${label}</div><div class="box"><div class="none">Waiting for the game…</div></div></div>`;
  let body;
  if(x.row){const left=Math.max(0,(x.num-1)*x.rate+Math.max(0,x.rate-x.eaten)),all=Math.max(1,x.num*x.rate);
   body=`${face(x.row)}<div class="who tx">${esc((nameOf(x.row)||'Visitor').toUpperCase())}</div><div class="lv tx">${x.lo?`Lv ${x.lo}${x.hi>x.lo?'–'+x.hi:''}`:''}${x.ago>=0?`${x.lo?' · ':''}arrived ${x.ago<1?'just now':x.ago<60?x.ago+' min ago':Math.floor(x.ago/60)+' h ago'}`:''}</div>
   ${snacks(x.num)}<div class="spl tx"><b>${x.num}</b> Poké Snack${x.num===1?'':'s'} left</div><div class="lvb"><i style="width:${Math.min(100,left/all*100)}%"></i></div>
   <div class="spl tx">Leaves in about <b>${num(left)}</b> steps<small>${x.num<=2?'Go soon: it\'s nearly done eating':`One snack every ${num(x.rate)} steps it stays`}</small></div>`}
  else if(!x.num)body=`${snacks(0)}<div class="none"><div>No Poké Snacks here.</div><div class="spl">Put some out to bring a Pokémon.</div></div>`;
  else{const a=Math.max(0,SPOTS.a-x.steps),b=Math.max(0,SPOTS.b-x.steps);
   body=`${snacks(x.num)}<div class="spl tx"><b>${x.num}</b> Poké Snack${x.num===1?'':'s'} out</div><div class="none"><div>No visitor yet.</div><div class="spl">${a>0?`One may come after <b>${num(a)}</b> more steps, and one surely comes by <b>${num(b)}</b>.`:`One may come any step now, and surely within <b>${num(b)}</b>.`}</div></div>`}
  return `<div class="memo"><div class="tab tx">${label}</div><div class="box">${body}</div></div>`};
 const sp=SPOTS&&SPOTS.spots||[];
 $('p1').innerHTML=`<div class="here"><div class="pin2"></div><div><h2 class="tx">POKé SPOTS</h2><p class="tx">Who is at each spot, and for how long</p></div></div>
 <div class="spg">${card(sp[0],'ROCK')}${card(sp[1],'OASIS')}${card(sp[2],'CAVE')}</div>
 <div class="spnote tx">Duking's P★DA message still tells you when one arrives. The game counts steps, wherever you walk.</div>${ar}`}
try{VISITED=JSON.parse(localStorage.getItem(K('xdvisited'))||'[]')}catch(e){}
const norm=t=>String(t||'').trim().toLowerCase();
const pn=t=>norm(t).replace(/[éè]/g,'e').replace(/[^a-z0-9]+/g,' ').trim();
function placeMatch(a,place){const x=pn(a),p=pn(place);return !!p&&(x===p||x.startsWith(p+' ')||p.startsWith(x+' '))}
let ITEMS=null;window.XDItems=o=>{if(!o||!o.items)return;const k=JSON.stringify(o.items);if(ITEMS&&k===JSON.stringify(ITEMS))return;ITEMS=o.items;if(PAGES[cur]==='p1')map();if(PAGES[cur]==='ph')home()};
function itemsAt(place){return (ITEMS||[]).filter(i=>placeMatch(i[0],place))}
function places(){const out=[];const main=t=>String(t||'').split(',')[0].trim();if(DEX)for(const k in DEX)for(const w of DEX[k].ws){const m=main(w[1]);if(m&&!out.some(x=>norm(x)===norm(m)))out.push(m)}
 for(const v of VISITED){const m=main(v);if(m&&!out.some(x=>norm(x)===norm(m)))out.push(m)}return out}
function shadowsAt(place){const out=[];if(!DEX)return out;for(const k in DEX){const d=DEX[k];for(const w of d.ws){if(!placeMatch(w[1],place))continue;
 const id=+k,rec=PUR&&PUR.snag?PUR.snag.filter(x=>x[0]===id):null,s=rec&&rec.length?(rec.some(x=>x[2])?'snag':rec.some(x=>x[1])||SEEN.has(id)?'seen':'no'):CAUGHT.has(id)?'snag':SEEN.has(id)?'seen':'no';out.push({id,who:w[0],lv:w[2],s,at:w[1],name:s==='no'?'?????':d.name})}}return out}
/* 0.5.9: the world map's own photo of a place (art/place_<id>.png, from the player's disc), by its name */
/* checked against the disc's world map table (common_rel: each place's icon model and room) and the photos themselves:
   1FBA is Outskirt Stand (its train), not Snagem; 1FB1 and 1FB4 (a "?" picture) are not matched to a place yet */
const PHOTO=[['pyrite','1FB6'],['phenac','1FB5'],['agate','1FB7'],['gateon','1FB9'],['outskirt','1FBA'],['snagem','1FBB'],['kaminko','1FBC'],['libra','1FAD'],['realgam','1FAE'],['hq lab','1FB8'],['cipher lab','1FAB'],['mt. battle','1FAC'],['key lair','1FAF'],['rock pok','1FB0'],['oasis pok','1FB2'],['cave pok','1FB3']];
const photoOf=p=>{const n=norm(p);const f=PHOTO.find(x=>n.includes(x[0]));return f?'art/place_'+f[1]+'.png':''};
let mapCard='';
function mapCardHtml(){if(!mapCard)return '';const p=mapCard,ph=photoOf(p),on=norm(p)===norm(PLACE),v=VISITED.some(x=>norm(x)===norm(p));
 return `<div class="mcard">${ph?`<img src="${ph}" alt="" onerror="this.remove()">`:''}<button class="mx" data-mclose="1">✕</button><div class="mc9"><div class="tx mt9">${esc(p.toUpperCase())}</div><div class="ms9">${on?'You are here':v?'Visited':'Not visited yet'}</div><div class="mb9"><button class="mo9" data-mopen="${esc(p)}">OPEN</button>${on?'':ftBtn(p)}</div></div></div>`}
function map(){
 if(mapAll){$('p1').innerHTML=`<div class="here"><div class="pin2"></div><div><h2 class="tx">ORRE</h2><p class="tx">Every place · red: you are here · yellow: visited</p></div><button class="livechip off" id="golive">MY AREA</button></div>
  <div class="frame" style="height:800px;position:relative;overflow:hidden">${mapCardHtml()}<div class="orre2 zoomable">${orreDots(true)||'<span style="position:absolute;inset:0;display:grid;place-items:center;color:#888;font:700 26px var(--f);text-align:center;padding:40px">Open the world map in the game once: the places are read while it is on screen.</span>'}</div></div>
  ${ORRE&&!OMAP?`<details style="margin-top:8px;font:600 16px monospace;color:#9f9"><summary style="font:700 18px var(--f);color:#5fe3ff">Raw map data (for checking)</summary><div style="max-height:300px;overflow:auto;white-space:pre-wrap;word-break:break-all;background:#000;padding:10px;border-radius:8px">${esc(ORRERAW)}\n${ORRE.slice(0,40).map(q=>`${q.i} floor ${q.floor} cam ${q.cam} sel ${q.sel} flag ${q.flag} | ${q.name} | ${q.place||''} | ${(q.p||[]).join(', ')}`).map(esc).join('\n')}</div></details>`:''}
  <div class="tx" style="font:600 16px var(--f);color:#5fe3ff;margin-top:6px">Pinch to zoom, drag to move, double-tap to reset.</div>`;requestAnimationFrame(()=>{zoomApply();declutter()});return}
 if(mapSpots){spotsView();return}
 const place=viewPlace||PLACE||(data.area||'');
 if(!place&&!DEX){$('p1').innerHTML=`<div class="memo" style="height:300px"><div class="tab tx">MAP</div><div class="box tx" style="font:600 28px/1.5 var(--f)">Waiting for the game's data…</div></div>`;return}
 const shAll=DEX?shadowsAt(place):data.shadows.map(x=>({id:0,who:'',lv:0,s:x[1]==='snag'?'snag':x[1]==='seen'?'seen':'no',name:x[0]}));
 /* the area's parts ("PHENAC CITY, STADIUM" -> STADIUM): from its Shadow Pokemon and item boxes */
 const subOf=a=>{const x=String(a||''),p=pn(place),q=pn(x);if(!q||q===p)return '';const c=x.indexOf(',');return c>0?x.slice(c+1).trim():x};
 const itAll=itemsAt(place),subs=[...new Set([...shAll.map(x=>subOf(x.at)),...itAll.map(i=>subOf(i[0]))].filter(Boolean))];
 if(viewSub&&!subs.includes(viewSub))viewSub='';
 const inSub=a=>!viewSub||subOf(a)===viewSub;
 const sh=shAll.filter(x=>inSub(x.at)),itSel=itAll.filter(i=>inSub(i[0]));
 const sn=sh.filter(x=>x.s==='snag').length;
 const live=!viewPlace;
 const banner=photoOf(place);$('p1').innerHTML=`<div class="here ${banner?'pc':''}">${banner?`<img src="${banner}" alt="" onerror="this.parentNode.classList.remove('pc');this.remove()">`:''}<div class="pin2"></div><div><h2 class="tx">${esc(place.toUpperCase()||'—')}</h2><p class="tx">${live?'You are here':'Looking ahead'}</p></div><div class="ftw">${live?'':ftBtn(place)}<button class="livechip ${live?'':'off'}" id="golive">${live?'● LIVE':'BACK TO LIVE'}</button></div></div>
<div class="tx" style="font:800 22px var(--f);margin:0 0 16px">SHADOWS ${sn}/${sh.length} SNAGGED<div class="pb"><i style="width:${sh.length?sn/sh.length*100:0}%;background:linear-gradient(#c48cff,#7a2cd6)"></i></div></div>
 ${subs.length?`<div class="subt"><button data-sub="" class="${viewSub?'':'on'}">ALL</button>${subs.map(x=>`<button data-sub="${esc(x)}" class="${viewSub===x?'on':''}">${esc(x.toUpperCase())}</button>`).join('')}</div>`:''}
 <div class="two" style="height:${subs.length?548:600}px"><div class="memo list"><div class="tab tx">SHADOW POKéMON HERE</div><div class="box">${sh.length?sh.map(x=>`<div class="sp tx" ${x.id?`data-n="${x.id}"`:''}><span class="sf ${x.s==='no'?'unk':''}">${x.id?`<img src="${FD}${x.id}_small.png" alt="" onerror="this.remove()">`:'?'}</span><div>${esc(x.name)}<small>${esc(x.who)}${x.lv?` · Lv ${x.lv}`:''}${!viewSub&&subOf(x.at)?` · ${esc(subOf(x.at))}`:''}</small></div><span class="mk ${x.s==='snag'?'sn':x.s==='seen'?'sn2':'no'}" style="margin-left:auto">${x.s==='snag'?'SNAGGED':x.s==='seen'?'SEEN':'NOT MET'}</span></div>`).join(''):'<div class="tx" style="font:600 26px/1.5 var(--f);color:#888">No Shadow Pokémon here.</div>'}</div></div>
 <div class="memo list"><div class="tab tx">ITEMS HERE</div><div class="box tx">${(()=>{const it=itSel;if(!ITEMS)return '<div style="font:600 26px/1.5 var(--f);color:#888">Reading the item boxes…</div>';if(!it.length)return '<div style="font:600 26px/1.5 var(--f);color:#888">No item boxes here.</div>';
 const left=it.filter(i=>!i[3]).length;return `<div class="isum">${left} of ${it.length} still to find</div>`+it.slice().sort((a,b)=>a[3]-b[3]).map(i=>`<div class="itm ${i[3]?'got':''}"><span class="ib">${i[3]?'✓':'◆'}</span><span>${esc(i[1])}${i[2]>1?` ×${i[2]}`:''}</span>${!viewSub&&subOf(i[0])?`<small>${esc(subOf(i[0]))}</small>`:''}</div>`).join('')})()}</div></div></div>
 <div class="ar"><button data-all="1">ALL PLACES</button><button class="spots" data-spots="1">POKé SPOTS</button>${places().map(a=>`<button data-place="${esc(a)}" class="${norm(a)===norm(place)?'on':VISITED.some(v=>norm(v)===norm(a))?'v':''}">${esc(a.toUpperCase())}</button>`).join('')}</div>`;
 requestAnimationFrame(roomMapDraw);
}
$('p1').onclick=e=>{if(e.target.closest('.zoomable')&&(dragDist>14||pinch))return; /* a drag or pinch on the map is not a tap */if(e.target.closest('[data-all]')){mapAll=true;mapSpots=false;mapCard='';map();return}
 if(e.target.closest('[data-mclose]')){mapCard='';map();return}const mo=e.target.closest('[data-mopen]');if(mo){const p=mo.dataset.mopen;mapCard='';mapSpots=false;viewPlace=norm(p)===norm(PLACE)?null:p;mapAll=false;viewSub='';map();return}
 if(mapAll){const mp=e.target.closest('.zoomable [data-place]');if(mp){mapCard=mp.dataset.place;map();return}}
 if(e.target.closest('[data-spots]')){mapSpots=true;mapAll=false;map();return}
 if(e.target.closest('[data-fthint]')){toast2('Fast travel learns its places from the game: open the world map once (leave any town), then come back here.',4500);return}
 const ft=e.target.closest('[data-ft]');if(ft){if(TRV&&TRV.why){toast2(TRV.why,3500);return}act('travel '+ft.dataset.ft);return}const sb=e.target.closest('[data-sub]');if(sb){viewSub=sb.dataset.sub;map();return}const b=e.target.closest('[data-place]');if(b){mapSpots=false;viewPlace=norm(b.dataset.place)===norm(PLACE)?null:b.dataset.place;mapAll=false;viewSub='';map();return}
 if(e.target.closest('#golive')){viewPlace=null;mapAll=false;mapSpots=false;map();return}const r=e.target.closest('[data-n]');if(r&&findEntry(+r.dataset.n)){entry(+r.dataset.n)}};
$('p1').addEventListener('dblclick',()=>{});
const TIPS=['Walk with Shadow Pokémon in your party: every step opens their hearts a little.','Call to a Shadow Pokémon in battle when it slips into Hyper Mode to bring it back.','Shadow Pokémon gain experience while their hearts are closed, and get it all at once when purified.','Snag a Shadow Pokémon before its trainer\u2019s other Pokémon if your Poké Balls are running low.','The Strategy Memo fills in as you meet Pokémon: check the National view for the gaps.'];
let tipN=0,PUR=null;window.XDPurify=o=>{if(!o)return;const nb=m=>{if(m&&m.shadow!==undefined&&m.heart_max>0){m.heart=m.heart/m.heart_max*5;m.heart_max=0}};for(const x of o.stages||[])nb(x.shadow);for(const m of o.boxes||[])nb(m);const k=JSON.stringify(o);if(PUR&&k===JSON.stringify(PUR))return;PUR=o;if(PAGES[cur]==='p2')purify()};
