/* 0.5.9: legality tags (a guide, not a full checker). The game sends "lg" (ok, orre, chk) and "lw" (why); a Pokémon tagged
   LEGAL also has its moves checked here against what its family can learn (level-up, TM/HM, XD's tutors and, with a GBA ROM
   in settings, egg moves and Emerald's tutors). Without a ROM an unknown move is let through: it may be an egg move. */
const LGT={ok:['LEGAL','lgok'],orre:['XD: DS ONLY','lgor'],chk:['CHECK','lgck']};
const LGWHY={ok:'Passes legality checkers, as far as this check can tell.',orre:'Works in your GBA game, but legality checkers will flag it: the original XD never had it.',chk:'Something about it doesn’t match a real Pokémon.'};
const mvKey=t=>String(t||'').toLowerCase().replace(/[^a-z0-9]/g,'');
function lgOf(m){if(!m||!m.lg)return null;let lg=m.lg,lw=m.lw||'';
 if(lg==='ok'&&!/^Snagged/.test(lw)&&DEX&&DEX[m.sp]&&(m.mv||[]).length){const can=new Set();let x=m.sp,g=0;
  while(DEX[x]&&g++<6){const d=DEX[x];(d.mv||[]).forEach(v=>can.add(mvKey(v[1])));(d.tm||[]).forEach(v=>can.add(mvKey(v[1])));(d.tu||[]).forEach(v=>can.add(mvKey(v[1])));
   if(ENTX){const n=natNo(x);[...((ENTX.egg||{})[n]||[]),...((ENTX.tut||{})[n]||[])].forEach(id=>{const e=ENTX.mv&&ENTX.mv[id];if(e)can.add(mvKey(e[0]))})}
   if(!d.from||d.from===x)break;x=d.from}
  if(ENTX){const bad=(m.mv||[]).find(v=>String(v[1]).toUpperCase()!=='SHADOW'&&!can.has(mvKey(v[0])));if(bad){lg='chk';lw=`Knows ${bad[0]}, which it can’t learn`}}}
 return {lg,lw}}
const lgTag=m=>{const L=lgOf(m);return L?`<span class="lgt ${LGT[L.lg][1]}">${LGT[L.lg][0]}</span>`:''};
function g3row(m,side){const id=side+':'+m.w,picked=(side==='x'?G3.px:G3.pg)===m.w,can=!!m.ok;
 const sub=`${m.egg?'Egg':'Lv '+m.lv}${m.nick?` · ${esc(m.nick)}`:''}${m.why?` · ${esc(m.why)}`:''}`;
 return `<button class="g3r ${picked?'pick':''} ${can?'':'no'}" data-g3i="${id}"><span class="fc"><span class="lt">${esc((m.n||'?')[0])}</span>${m.sp?`<img src="${FD}${m.sp}_small.png" alt="" onerror="this.remove()">`:''}</span><div>${esc(m.egg?'EGG':m.n)}${lgTag(m)}<small>${sub}${(()=>{const L=lgOf(m);return L&&L.lw&&!m.why?` · ${esc(L.lw)}`:''})()}</small></div>${picked?'<span class="mk" style="background:#ffd84a;color:#111">PICKED</span>':''}</button>`}
function g3cell(m,side,k){if(!m)return '<span class="g3c e"></span>';const picked=(side==='x'?G3.px:G3.pg)===m.w;
 return `<button class="g3c ${picked?'pk':''} ${m.ok?'':'no'}" data-g3p="${side}:${m.w}"><span class="lt">${esc((m.n||'?')[0])}</span>${m.sp?`<img src="${FD}${m.sp}_small.png" alt="" onerror="this.remove()">`:''}<i>${m.egg?'EGG':m.lv}</i></button>`}
function g3list(side){const isX=side==='x',mode=isX?G3.xs:G3.gs,box=isX?G3.xb:G3.gb;const all=isX?(mode==='party'?GBA.xp:GBA.xb):(mode==='party'?GBA.gp:GBA.gb);
 const boxes=isX?(GBA.boxes||8):14;const list=(all||[]).filter(m=>mode==='party'||m.w.startsWith('b'+box+'s'));
 const tabs=`<div class="g3tabs"><button class="${mode==='party'?'on':''}" data-g3t="${side}:party">PARTY</button><button class="${mode==='box'?'on':''}" data-g3t="${side}:box">BOXES</button>${mode==='box'?`<button data-g3t="${side}:prev">◀</button><span class="g3bn">BOX ${box+1} · ${list.length}/30</span><button data-g3t="${side}:next">▶</button>`:''}</div>`;
 if(mode==='party')return tabs+(list.length?list.map(m=>g3row(m,side)).join(''):'<div class="tx" style="color:#888;font:600 22px var(--f);padding:10px">No Pokémon.</div>');
 const at={};for(const m of list){const q=m.w.match(/s(\d+)$/);if(q)at[+q[1]]=m}
 const pw=isX?G3.px:G3.pg,pm=pw?g3mon(side,pw):null;
 const strip=pm?`<div class="g3sel"><span class="ic">${m0(pm)}</span><div>Lv ${pm.lv} ${esc(pm.nick||pm.n)}<small>${/^b/.test(pm.w)?'BOX '+(+pm.w.match(/^b(\d+)/)[1]+1)+' · '+(+pm.w.match(/s(\d+)$/)[1]+1):'PARTY'} · tap it again for INFO</small></div><span class="mk">PICKED</span></div>`:'<div class="g3sel none">Tap a Pokémon to pick it.</div>';
 return tabs+`<div class="g3grid">${Array.from({length:30},(_,k)=>g3cell(at[k],side,k)).join('')}</div>`+strip}
const m0=m=>`<span class="lt">${esc((m.n||'?')[0])}</span>${m.sp?`<img src="${FD}${m.sp}_small.png" alt="" onerror="this.remove()">`:''}`;
function g3mon(side,w){const L=side==='x'?[...(GBA.xp||[]),...(GBA.xb||[])]:[...(GBA.gp||[]),...(GBA.gb||[])];return L.find(m=>m.w===w)}
/* a GBA Pokémon's ribbons (its ribbon bits) with the descriptions from the Emerald ROM, when there is one */
function ribbons(m){const r=m.rib>>>0;if(!r)return '';const R=ENTX&&ENTX.rib,out=[];
 for(let c=0;c<5;c++){const v=r>>>(c*3)&7;for(let k=1;k<=Math.min(v,4);k++)out.push([1+c*4+k-1,'c'])}
 [[15,0,''],[16,21,''],[17,22,''],[18,23,'b'],[19,24,'b']].forEach(([bit,i,cl])=>{if(r>>>bit&1)out.push([i,cl])});
 let gifts=0;for(let b=20;b<27;b++)gifts+=r>>>b&1;
 if(!R)return `<div class="sec" style="margin-top:12px">RIBBONS</div><div class="tx" style="color:#a9a9b2;font:600 18px var(--f)">${out.length+gifts} ribbon${out.length+gifts>1?'s':''}. Add your Emerald ROM in ⚙ to see what they are.</div>`;
 return `<div class="sec" style="margin-top:12px">RIBBONS <span class="gba">FROM YOUR ROM</span></div><div class="rib">${out.map(([i,cl])=>`<span><i class="${cl}"></i>${esc(R[i][0]+' '+R[i][1])}</span>`).join('')}${gifts?`<span><i class="b"></i>${gifts} gift ribbon${gifts>1?'s':''} from events</span>`:''}</div>`}
function g3info(){const [side,w]=G3I.split(':'),m=g3mon(side,w);if(!m)return '';if(m.sp)wantModel(m.sp);const d=DEX&&DEX[m.sp];
 const types=d?[...new Set((d.t||[]).map(t=>String(t).toUpperCase()))]:[];const ab=d&&d.ab?(d.ab[m.ab2?1:0]||d.ab[0]):'';
 const can=!!m.ok,picked=(side==='x'?G3.px:G3.pg)===w;const SN2=['HP','ATK','DEF','SP.ATK','SP.DEF','SPEED'];
 const row=(k,v)=>`<div class="g3k"><span>${k}</span><b>${v}</b></div>`;
 return `<div class="g3i"><div class="t">POKéMON INFO<span>${side==='x'?'YOUR XD GAME':esc((GBA.game||'GBA').toUpperCase())}</span></div><div class="b">
  <div class="g3top2"><span class="g3face">${m.sp?modelBox(m.sp,{name:m.n,pic:`${FD}${m.sp}_small.png`}):''}</span>
  <div style="flex:1"><div class="g3nm">Lv${m.lv} ${esc(m.nick||m.n)}${m.shiny?' <span style="color:#ffd84a">★</span>':''}</div>
  ${row('NAME',esc(m.n))}${row('TYPE',types.map(t=>`<span class="ty" data-t="${tyk(t)}" style="background:${tyc(t)}">${esc(t)}</span>`).join(' ')||'—')}${row('OT',esc(m.ot||'—'))}${row('ID No.',m.id!==undefined?String(m.id).padStart(5,'0'):'—')}${row('ITEM',esc(m.item||'NONE'))}${row('ABILITY',esc(ab||'—'))}</div></div>
  <div class="g3two"><div>${(m.st||[]).map((v,k)=>`<div class="g3s"><span>${SN2[k]}</span><b>${v}</b><small>IV ${m.iv?m.iv[k]:'?'}</small></div>`).join('')}</div>
  <div>${(m.mv||[]).map(x=>`<div class="g3m"><b>${esc(x[0])}</b><span class="ty" data-t="${tyk(x[1])}" style="background:${tyc(x[1])}">${esc(String(x[1]).toUpperCase())}</span><span class="pp">${x[2]}/${x[3]}</span></div>`).join('')||'<span style="color:#888">—</span>'}</div></div>
  ${(()=>{const L=lgOf(m);return L?`<div class="g3k"><span>LEGALITY</span><b class="${LGT[L.lg][1]}t">${LGT[L.lg][0]}</b></div><div class="g3nat" style="margin-top:6px">${esc(L.lw)}. <span class="${LGT[L.lg][1]}t">${LGWHY[L.lg]}</span></div>`:''})()}
  <div class="g3nat"><b style="color:#ff5c5c">${esc((m.nat||'').toUpperCase())}</b> nature.${m.why?` <span style="color:#ffb35c">${esc(m.why)}.</span>`:''}</div>
  ${ribbons(m)}
  <div class="g3yn">${can?`<button class="g3go" data-g3="${G3I}">${picked?'UNPICK':'PICK FOR TRADE'}</button>`:''}<button class="g3exp" data-g3c="1">CLOSE</button></div></div></div>`}
function gen3(){const el=$('p4');if(!el)return;
 /* 0.5.9: trading opens after the first visit to Gateon Port (travel.js says; the game refuses a trade before it too) */
 if(TRV&&!TRV.gateon){el.innerHTML=`<div class="memo" style="height:100%"><div class="tab tx">GEN 3 TRADE</div><div class="box"><div class="tlock"><div class="ic">🔒</div><h3 class="tx">TRADING OPENS AT GATEON PORT</h3><p class="tx">Visit Gateon Port once and trading with Ruby, Sapphire, Emerald, FireRed and LeafGreen opens here, long before the story ends.</p><div class="tst">Gateon Port: not visited yet</div></div></div></div>`;return}
 const native=!!window.XDNative&&!!window.XDNative.gba;
 if(!GBA||!GBA.have||GBA.err&&!GBA.gp){el.innerHTML=`<div style="display:block"><div class="g3top"><div class="g3save"><span class="gb"></span><div>${GBA&&GBA.have?'This save can\'t be read':'No GBA save picked'}<small class="${GBA&&GBA.err?'err':''}">${GBA&&GBA.err?esc(GBA.err):'Ruby, Sapphire, Emerald, FireRed or LeafGreen (.sav from your GBA emulator)'}</small></div></div><button class="g3btn" data-g3a="pick">CHOOSE SAVE</button></div>
  <div class="memo" style="height:600px"><div class="tab tx">HOW IT WORKS</div><div class="box tx" style="font:600 24px/1.55 var(--f);color:#ccc">1. Choose your GBA save (it is copied; your file isn't touched).<br>2. Pick one of your Pokémon and one from the GBA party.<br>3. Stand still in the field and tap TRADE THESE TWO.<br>4. Save your XD game to keep it, then SAVE GBA COPY to put the traded GBA save back on your phone.<br><br><span style="color:#888">The GBA save is backed up before every trade. Not saving XD undoes the XD side.</span></div></div></div>`;return}
 const ready=G3.px&&G3.pg&&!G3.n;
 const note=G3.n?(GBA.wait?esc(GBA.wait):'Trading…'):G3.msg?esc(G3.msg):G3.px&&G3.pg?'Both picked. Stand still in the field, then trade.':'Pick one Pokémon on each side.';
 el.innerHTML=`<div style="display:block"><div class="g3top"><div class="g3save"><span class="gb"></span><div>${esc((GBA.game||'GBA').toUpperCase())}${GBA.trainer?' · '+esc(GBA.trainer):''}<small>${esc(GBA.file||'')}</small></div></div><button class="g3btn" data-g3a="pick">CHOOSE SAVE</button></div>
 <div class="g3cols"><div class="memo"><div class="tab tx">YOUR XD GAME</div><div class="box">${g3list('x')}</div></div><div class="g3mid">⇄</div><div class="memo"><div class="tab tx">${esc((GBA.game||'GBA').toUpperCase())}</div><div class="box">${g3list('g')}</div></div></div>
 <div class="g3foot"><div class="g3note ${G3.n?'':G3.cls}">${note}</div><button class="g3exp" data-g3a="export" ${G3.done?'style="box-shadow:inset 0 0 0 3px #ffd84a"':''}>SAVE GBA COPY</button>${G3.n?'<button class="g3exp" data-g3a="cancel">CANCEL</button>':`<button class="g3go" data-g3a="trade" ${ready&&native?'':'disabled'}>TRADE THESE TWO</button>`}</div>${G3I?g3info():''}${G3C&&ready?g3confirm():''}</div>`}
const g3where=w=>/^b/.test(w)?'BOX '+(+w.match(/^b(\d+)/)[1]+1)+' · '+(+w.match(/s(\d+)$/)[1]+1):'party';
function g3confirm(){const x=g3mon('x',G3.px),g=g3mon('g',G3.pg);if(!x||!g)return '';const gm=(GBA.game||'GBA'),nm=m=>m.nick&&m.nick!==m.n?`${m.nick} (${m.n})`:m.n;
 const card=(m,sub)=>`<div class="pc"><div class="f">${m0(m)}</div><b class="tx">${esc(nm(m))} Lv ${m.lv}</b><small>${sub}</small></div>`;
 return `<div class="cfm"><h2>TRADE THESE TWO?</h2><div class="two">${card(x,'Your XD game · '+g3where(G3.px))}<div class="ar">⇄</div>${card(g,esc(gm)+(GBA.trainer?' · '+esc(GBA.trainer):'')+' · '+g3where(G3.pg))}</div>
 <div class="what tx">${esc(x.nick||x.n)} goes to <b>${esc(gm)}, ${g3where(G3.pg).replace('party','the party')}</b>. ${esc(g.nick||g.n)} joins your <b>XD ${g3where(G3.px)==='party'?'party':g3where(G3.px)}</b>.<br>Your ${esc(gm)} save is backed up first. Stand still in the field.</div>${(()=>{const L=lgOf(x);return L&&L.lg!=='ok'?`<div class="what tx lgwarn">${esc(x.nick||x.n)} is <b>${LGT[L.lg][0]}</b> (${esc(L.lw.replace(/^\w/,c=>c.toLowerCase()))}). It works in ${esc(gm)}, but legality checkers ${L.lg==='orre'?'will':'may'} flag it.</div>`:''})()}
 <div class="yn"><button data-g3a="no">NO</button><button class="y" data-g3a="yes">YES, TRADE</button></div></div>`}
$('p4').addEventListener('click',e=>{if(e.target.closest('[data-g3c]')){G3I=null;gen3();return}
 const pc=e.target.closest('[data-g3p]');if(pc){const [side,w]=pc.dataset.g3p.split(':'),m=g3mon(side,w),cur2=side==='x'?G3.px:G3.pg;
  if(!m||!m.ok||cur2===w){G3I=pc.dataset.g3p;gen3();return}if(side==='x')G3.px=w;else G3.pg=w;G3.msg='';G3.cls='';gen3();return}const inf=e.target.closest('[data-g3i]');if(inf){G3I=inf.dataset.g3i;gen3();return}
 const t=e.target.closest('[data-g3t]'),r=e.target.closest('[data-g3]'),a=e.target.closest('[data-g3a]');
 if(t){const [side,what]=t.dataset.g3t.split(':');const k=side==='x'?'x':'g',max=side==='x'?(GBA.boxes||8):14;
  if(what==='party'||what==='box')G3[k+'s']=what;else G3[k+'b']=(G3[k+'b']+(what==='next'?1:-1)+max)%max;gen3();return}
 if(r){const [side,w]=r.dataset.g3.split(':');if(side==='x')G3.px=G3.px===w?'':w;else G3.pg=G3.pg===w?'':w;G3.msg='';G3.cls='';G3I=null;gen3();return}
 if(!a)return;const act=a.dataset.g3a;
 if(act==='pick'||act==='export'){try{window.XDNative&&XDNative.gba(act)}catch(_){}return}
 if(act==='cancel'&&G3.n){try{XDNative.trade(`0,0,9,${G3.n}`)}catch(_){G3.n=0;gen3()}return}
 if(act==='no'){G3C=false;gen3();return}
 if(act==='trade'&&G3.px&&G3.pg){G3C=true;gen3();return}
 if(act==='yes'&&G3.px&&G3.pg){G3C=false;const m=G3.px.match(/^b(\d+)s(\d+)$/),xb=m?+m[1]:-1,xs=m?+m[2]:+G3.px.slice(1),gq=G3.pg.match(/^b(\d+)s(\d+)$/),gs=gq?100+(+gq[1])*30+(+gq[2]):+G3.pg.slice(1);G3.n=Date.now()%1e12;G3.msg='';G3.done=false;
  try{XDNative.trade(`${xb},${xs},${gs},${G3.n}`)}catch(_){G3.n=0}gen3()}});
/* ---- companion settings (kept on the phone; the game side gets them through companion_settings.txt) ---- */
const SET=(()=>{let o={};try{o=JSON.parse(localStorage.getItem('xdset')||'{}')}catch(e){}return Object.assign({premake:false,autoplay:false,tips:true,hidebm:true,nospoil:true,slot:false,bsign:true,big:false,lite:false,icon:'Feathers',legends:true,daycare:true,pdamail:true,shinyoff:false,odds512:false,palpic:'emerald',ctlbtn:'sel',ctltap:false,devui:false},o)})();
