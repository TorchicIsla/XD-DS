function bdiff(o){if(!BSNAP)return [];const now=bkeys(o),out=[];for(const k in now){const a=BSNAP[k],b=now[k];if(!a)continue;const d=b[1]-a[1];
  if(b[1]<=0&&a[1]>0)out.push(`${esc(b[0])} <span class="dmg">fainted</span>`);else if(d<0)out.push(`${esc(b[0])} <span class="dmg">−${-d} HP</span>`);else if(d>0)out.push(`${esc(b[0])} <span class="ok">+${d} HP</span>`)}return out}
const TCH={NORMAL:{ROCK:.5,STEEL:.5,GHOST:0},FIRE:{FIRE:.5,WATER:.5,GRASS:2,ICE:2,BUG:2,ROCK:.5,DRAGON:.5,STEEL:2},WATER:{FIRE:2,WATER:.5,GRASS:.5,GROUND:2,ROCK:2,DRAGON:.5},
 ELECTRIC:{WATER:2,ELECTRIC:.5,GRASS:.5,GROUND:0,FLYING:2,DRAGON:.5},GRASS:{FIRE:.5,WATER:2,GRASS:.5,POISON:.5,GROUND:2,FLYING:.5,BUG:.5,ROCK:2,DRAGON:.5,STEEL:.5},
 ICE:{FIRE:.5,WATER:.5,GRASS:2,ICE:.5,GROUND:2,FLYING:2,DRAGON:2,STEEL:.5},FIGHTING:{NORMAL:2,ICE:2,POISON:.5,FLYING:.5,PSYCHIC:.5,BUG:.5,ROCK:2,GHOST:0,DARK:2,STEEL:2},
 POISON:{GRASS:2,POISON:.5,GROUND:.5,ROCK:.5,GHOST:.5,STEEL:0},GROUND:{FIRE:2,ELECTRIC:2,GRASS:.5,POISON:2,FLYING:0,BUG:.5,ROCK:2,STEEL:2},FLYING:{ELECTRIC:.5,GRASS:2,FIGHTING:2,BUG:2,ROCK:.5,STEEL:.5},
 PSYCHIC:{FIGHTING:2,POISON:2,PSYCHIC:.5,DARK:0,STEEL:.5},BUG:{FIRE:.5,GRASS:2,FIGHTING:.5,POISON:.5,FLYING:.5,PSYCHIC:2,GHOST:.5,DARK:2,STEEL:.5},ROCK:{FIRE:2,ICE:2,FIGHTING:.5,GROUND:.5,FLYING:2,BUG:2,STEEL:.5},
 GHOST:{NORMAL:0,PSYCHIC:2,GHOST:2,DARK:.5,STEEL:.5},DRAGON:{DRAGON:2,STEEL:.5},DARK:{FIGHTING:.5,PSYCHIC:2,GHOST:2,DARK:.5,STEEL:.5},STEEL:{FIRE:.5,WATER:.5,ELECTRIC:.5,ICE:2,ROCK:2,STEEL:.5}};
/* modern types (Fairy on): Fairy added, and Steel no longer resists Ghost or Dark */
const TCHM=(()=>{const M={};for(const k in TCH)M[k]=Object.assign({},TCH[k]);delete M.GHOST.STEEL;delete M.DARK.STEEL;
 M.FAIRY={FIRE:.5,FIGHTING:2,POISON:.5,DRAGON:2,DARK:2,STEEL:.5};Object.assign(M.DRAGON,{FAIRY:0});Object.assign(M.FIGHTING,{FAIRY:.5});Object.assign(M.BUG,{FAIRY:.5});
 Object.assign(M.DARK,{FAIRY:.5});Object.assign(M.POISON,{FAIRY:2});Object.assign(M.STEEL,{FAIRY:2});return M})();
function mult(atk,row){const A=String(atk||'').toUpperCase();if(A.includes('SHADOW'))return DEX&&DEX[row]&&DEX[row].sh?.5:2;const d=DEX&&DEX[row];if(!d)return null;
 let m=1;for(const t of [...new Set((d.t||[]).map(x=>String(x).toUpperCase()))]){const C=OPTS.chart&&Object.keys(OPTS.chart).length>5?OPTS.chart:OPTS.fairy?TCHM:TCH,r=(C[A]||{})[t];if(r!==undefined)m*=r}return m}
const STN={0:'',1:'POISONED',2:'BADLY POISONED',3:'PARALYZED',4:'BURNED',5:'FROZEN',6:'ASLEEP'};
window.XDBattle=o=>{if(!o)return;const was=BAT&&BAT.on,ww=BAT&&BAT.wait;
 if(o.on&&ww&&!o.wait)BSNAP=bkeys(BAT); /* the turn started: remember everyone's HP */
 if(o.on&&!ww&&o.wait&&BSNAP){const d=bdiff(o);BLAST=d.length?'Last turn: '+d.join(' · '):'';BSNAP=null;BCHOSE=''}
 if(!o.on){BSNAP=null;BCHOSE='';BLAST=''}
 BAT=o;
 if(o.res&&BN&&o.res.n===BN){BN=0;BMSG=o.res.msg;BCLS=o.res.ok?'ok':'bad';if(o.res.ok)BV='top'}
 if(o.on&&!was){BEFORE=cur;BV='top';BMSG='';show(7)}else if(!o.on&&was){BV='top';BASK=null;show(BEFORE||0)}
 if(PAGES[cur]==='p6'&&!$('dexs').classList.contains('on'))battle();batbUpd()};
function bsend(kind,sel,target,row){const o=BAT||{},P=bteam(o),me=P.find(m=>m.k===row);
 if(kind==='m'&&me){const x=(me.moves||[]).map(mvA)[sel];const f=(o.foes||[])[target];BCHOSE=x?`${esc(me.name)}: <b>${esc(x[0])}</b>${(o.foes||[]).length>1&&f?' on '+esc(bname(f.row)):''}`:''}
 else if(kind==='s'){const m=P.find(t=>t.slot===sel);BCHOSE=m?`Switch to <b>${esc(m.name)}</b>`:''}else BCHOSE='';
 BN=Date.now()%1e12;BMSG='Sending to the game…';BCLS='';try{XDNative.battle(`${kind},${sel},${target|0},${row|0},${BN}`)}catch(e){BN=0;BMSG='Not available here.'}battle()}
function bhp(hp,max,pct){const p=max?Math.max(0,Math.min(100,hp/max*100)):0;return `<div class="bhp"><b>HP</b><div class="tr"><i style="width:${p}%;background:${p>50?'#2ce02c':p>20?'#f5c518':'#ff3b30'}"></i></div><span>${pct?Math.round(p)+'%':hp+'/'+max}</span></div>`}
function bname(row){return DEX&&DEX[row]?DEX[row].name:'#'+row}
const mvA=x=>Array.isArray(x)?x:[x.name,x.type,x.pp,x.max_pp];
/* our side: the battle's own team (battle.js team; k = place + 1, the switch index), else the story party (older data) */
function bteam(o){if(o&&o.team&&o.team.length)return o.team.map(t=>({k:t.k,slot:t.k-1,row:t.row,letter:t.letter??-1,name:t.name||bname(t.row),level:t.lv,hp:t.hp,max_hp:t.max,on_field:!!t.out&&t.hp>0,
  shadow:!!t.shadow,egg:false,cant:!!t.cant,status:STN[t.st]||'',types:DEX&&DEX[t.row]?[...new Set((DEX[t.row].t||[]).map(String))]:[],moves:t.mv||[]}));
 return (data.party||[]).map(m=>Object.assign({},m,{k:(m.slot|0)+1}))}
let BVIEW=null;function bview(on){if(BVIEW===on)return;BVIEW=on;try{window.XDNative&&XDNative.battle&&XDNative.battle(`v,${on?1:0},0,0,0`)}catch(e){}}
function battle(){const el=$('p6');if(!el)return;const o=BAT;
 if(!o||!o.on){el.innerHTML=memo('BATTLE','<div class="tx" style="font:600 26px var(--f);color:#888">Not in a battle. This page opens by itself when one starts.</div>');return}
 const P=bteam(o),mine=P.filter(m=>m.on_field),askRow=o.ask||(o.ours&&o.ours[0])||0;
 const me=P.find(m=>m.on_field&&m.k===askRow)||mine[0];const foes=o.foes||[];
 /* 0.5.8: each Pokémon on the field with its face picture (as on the top screen's HP boxes), types, status; our six as balls */
 const one=mine.length<2&&foes.length<2;
 const brow=(nm,row,lv,tag,hp,max,pct,sub,cls,letter)=>`<div class="bm ${one?'one':''} ${cls||''}">${pface({name:nm,row,letter:letter??-1},'bfc')}<div class="bmi"><div class="t">${esc(nm)} <span class="lv">Lv${lv}</span>${tag}</div>${bhp(hp,max,pct)}<div class="bsub">${sub}</div></div></div>`;
 const tyS=row=>{const t=DEX&&DEX[row]?[...new Set((DEX[row].t||[]).map(String))]:[];return t.map(x=>`<span class="ty" data-t="${tyk(x)}" style="background:${tyc(x)}">${esc(String(x).toUpperCase())}</span>`).join('')};
 const ourBox=mine.map(m=>brow(m.name,m.row,m.level,m.k===askRow&&mine.length>1?'<span class="tag" style="color:#ffd84a;box-shadow:inset 0 0 0 2px #ffd84a">CHOOSING</span>':'',m.hp,m.max_hp,0,`${tyS(m.row)}${m.status?`<span class="st">${esc(m.status.toUpperCase())}</span>`:''}`,'',m.letter)).join('')||'<div class="bm">—</div>';
 const foeBox=foes.map(f=>brow(bname(f.row),f.row,f.lv,f.shadow?'<span class="tag">SHADOW</span>':'',f.hp,f.max,1,`${tyS(f.row)}${STN[f.st]?`<span class="st">${STN[f.st]}</span>`:''}`,f.shadow?'sh':'',f.letter)).join('')||'<div class="bm">—</div>';
 const balls=`<div class="bballs">${[0,1,2,3,4,5].map(i=>{const m=P[i];return `<i class="${!m?'no':m.hp<=0?'out':m.cant||m.egg?'no':''}"></i>`}).join('')}</div>`;
 const sides=BV==='moves'?'':`<div class="bsides"><div class="bside">${balls}${ourBox}</div><div class="bside foe">${foeBox}</div></div>`;
 const ready=o.wait&&!BN&&!o.online,dis=ready?'':'disabled';
 let body='';
 if(BV==='top'){const sh=foes.some(f=>f.shadow);
  body=`<div class="bgrid" style="grid-template-rows:205px 205px 130px">
  <button class="bc" data-b="moves" ${dis}><div class="lab">FIGHT</div><div class="bv">${me?esc((me.moves||[]).map(x=>mvA(x)[0]).join(' · ')):''}</div></button>
  <button class="bc" data-b="team" ${dis}><div class="lab">POKéMON</div><div class="bv">Switch · ${P.filter(m=>!m.on_field&&m.hp>0&&!m.egg&&!m.cant).length} can come in</div></button>
  <button class="bc" data-b="t1" ${dis}><div class="lab">BAG</div><div class="bv">Opens your bag on the top screen</div></button>
  <button class="bc dark" data-b="t1" ${sh&&ready?'':'disabled'}><div class="lab">SNAG</div><div class="bv">${sh?'Opens your Poké Balls on the top screen':'Only against a Shadow Pokémon'}</div></button>
  <button class="bc grey wide" data-b="t3" ${dis}><div class="lab">${o.run?'RUN':'CALL'}</div><div class="bv">${o.run?'Get away from this battle':'Snap a Pokémon out of Hyper Mode'}</div></button></div>`}
 else if(BV==='moves'){const mv=(me&&me.moves||[]).map(mvA);
  body=`<div class="bgrid" style="grid-auto-rows:330px">${[0,1,2,3].map(k=>{const x=mv[k];if(!x)return `<button class="bc grey" disabled><div class="lab">—</div><div class="bv"></div></button>`;
   const sh=String(x[1]).toUpperCase().includes('SHADOW'),status=x[5]===0;const ms=status?[]:foes.map(f=>mult(x[1],f.row)).filter(v=>v!==null);const m=ms.length?Math.max(...ms):null;
   const stat=x[5]===undefined?'':status?`STATUS${x[6]?' · ACC '+x[6]:''}`:`POWER ${x[5]}${x[6]?' · ACC '+x[6]:''}`;
   const e=m===null?['','en']:m===0?['NO EFFECT','er']:m>1?['SUPER EFFECTIVE ×'+m,'eg']:m<1?['NOT VERY EFFECTIVE','eo']:['NORMAL DAMAGE','en'];
   const inner=`<div class="lab" style="height:110px;font-size:50px">${esc(x[0])}</div><div class="bv"><div class="mrow"><span class="tys"><span class="ty" style="background:${sh?'#5a18b0':tyc(x[1])}">${esc(String(x[1]).toUpperCase())}</span>${catTag(x[7])}</span><span class="pp"><small>PP</small>${x[2]}/${x[3]}</span></div>${x[4]?`<div class="mds">${esc(x[4])}</div>`:''}${stat?`<div class="mst">${stat}</div>`:''}`;
   if(foes.length>1){const off=!!dis||x[2]<=0;const tg=foes.slice(0,2).map((f,i)=>{const v=status?null:mult(x[1],f.row),c=v===null?['','']:v===0?['no effect','er']:v>1?['super','eg']:v<1?['not very','eo']:['normal',''];
     return `<button data-mvt="${k},${i}" ${off||f.hp<=0?'disabled':''}>${i?'':'◀ '}${esc(bname(f.row))}${i?' ▶':''}<em class="${c[1]}">${c[0]}</em></button>`}).join('');
    return `<div class="bc ${sh?'dark':''} ${off?'off':''}">${inner}<div class="tg2">${tg}</div></div></div>`}
   return `<button class="bc ${sh?'dark':''}" data-mv="${k}" ${dis||(x[2]<=0?'disabled':'')}>${inner}<div class="eff ${e[1]}">${e[0]}</div></div></button>`}).join('')}</div>
  <div class="bgrid" style="grid-template-columns:1fr;grid-auto-rows:90px"><button class="bc grey" data-b="top"><div class="lab" style="height:100%">◀ BACK</div></button></div>`}
 else if(BV==='team'){
  body=`<div class="bgrid" style="grid-auto-rows:120px">${P.map((m,i)=>{const no=m.on_field||m.hp<=0||m.egg||m.cant;
   return `<button class="bc ${m.shadow?'dark':''}" data-sw="${m.slot!==undefined?m.slot:i}" ${no||!ready?'disabled':''}><div class="lab" style="height:52px;font-size:28px">${esc(m.name)} <span style="font:800 20px var(--f);color:#ffd84a;margin-left:10px;font-style:normal">Lv${m.level}</span><span style="margin-left:auto;font:800 14px var(--f);font-style:normal">${m.on_field?'IN BATTLE':m.hp<=0?'FAINTED':''}</span></div><div class="bv" style="padding:10px 18px">${bhp(m.hp,m.max_hp)}</div></button>`}).join('')}</div>
  <div class="bgrid" style="grid-template-columns:1fr;grid-auto-rows:90px"><button class="bc grey" data-b="top"><div class="lab" style="height:100%">◀ BACK</div></button></div>`}
 if(!o.wait&&!o.online&&BSNAP){const d=bdiff(o);body=`<div class="turnlog tx"><small>THIS TURN · the game is playing it out</small>${BCHOSE?`<div class="tch">${BCHOSE}</div>`:''}${d.length?d.map(x=>`<div>${x}</div>`).join(''):'<div class="tch">Nothing has changed yet.</div>'}</div>`}
 const note=!o.wait?(o.online?'Online battle: use the top screen.':'Waiting for the game…'):BN?BMSG:BLAST?BLAST.replace(/<[^>]+>/g,''):BMSG;
 el.innerHTML=`<div style="display:block;position:relative">${sides}${body}<div class="bnote ${BN?'':BCLS}">${esc(note)}</div>${BASK||''}</div>`}
$('p6').addEventListener('click',e=>{const o=BAT||{},P=bteam(o);
 const y=e.target.closest('[data-yes]'),n=e.target.closest('[data-no]');
 if(n){BASK=null;battle();return}
 if(y){const [k,a,b,r]=y.dataset.yes.split(',');BASK=null;bsend(k,+a,+b,+r);return}
 const b=e.target.closest('[data-b]');if(b){const v=b.dataset.b;
  if(v==='home'){show(0);return}if(v==='t1'||v==='t3'){bsend('t',+v[1],0,0);return}BV=v;BMSG='';battle();return}
 const mvt=e.target.closest('[data-mvt]');if(mvt){const [k,i]=mvt.dataset.mvt.split(',').map(Number),askRow=o.ask||(o.ours&&o.ours[0])||0;bsend('m',k,i,askRow);return}
 const mv=e.target.closest('[data-mv]');if(mv){const askRow=o.ask||(o.ours&&o.ours[0])||0,foes=o.foes||[];
  if(foes.length>1){BASK=`<div class="bask"><div class="t">TARGET</div><div class="b"><div class="q">Use it on which foe?</div><div class="yn">${foes.slice(0,2).map((f,i)=>`<button class="${i?'':'y'}" data-yes="m,${mv.dataset.mv},${i},${askRow}">${esc(bname(f.row))}</button>`).join('')}</div><div class="yn"><button data-no="1">CANCEL</button></div></div></div>`;battle();return}
  bsend('m',+mv.dataset.mv,0,askRow);return}
 const sw=e.target.closest('[data-sw]');if(sw){const m=P.find(x=>x.slot===+sw.dataset.sw)||P[+sw.dataset.sw];const askRow=o.ask||(o.ours&&o.ours[0])||0;
  BASK=`<div class="bask"><div class="t">SWITCH</div><div class="b"><div class="q">Send out ${esc(m.name)}?</div><div class="yn"><button class="y" data-yes="s,${sw.dataset.sw},0,${askRow}">YES</button><button data-no="1">NO</button></div></div></div>`;battle()}});
/* ---- backup and restore: the page's own storage (localStorage keys xd*) as one JSON file, through the app's file picker ---- */
let BKMSG='',BKT=0,BKW=0;
