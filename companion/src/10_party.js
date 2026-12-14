function party(){if(PVIEW==='grid')return partyGrid();partyOne()}
function partyGrid(){const P=data.party||[];
 const cards=P.map((x,i)=>{const p=pct(x.hp,x.max_hp),st=ST[x.status];
  return `<button class="ptc ${x.shadow?'sh':''} ${x.hp<=0?'ft':''} ${data.in_battle&&x.on_field?'live':''}" data-pcard="${i}" aria-selected="${i===sel}"><div class="ptst">${bicon(x.row,x.shiny,x.pic)}</div>
  <div class="ptr1"><b>${esc(x.name)}${x.shiny?'<span class="ptsy">★</span>':''}</b><small>Lv${x.level}</small></div><div class="pthp"><i class="fill ${hc(p)}" style="width:${p}%"></i></div>
  <div class="ptr2"><div class="ptty">${(x.types||[]).map(t=>`<span style="background:${tyc(t)}">${esc(String(t).toUpperCase())}</span>`).join('')}${x.shadow?'<span class="ptsb">SHADOW</span>':''}</div><span>${x.hp<=0?'FAINTED':st?st[0]:'OK'}</span></div></button>`}).join('')
  +Array.from({length:Math.max(0,6-P.length)},()=>'<div class="ptempty"></div>').join('');
 $('p0').innerHTML=`<div class="ptgrid">${cards}</div><div class="ptnote tx">${P.length?'Tap a Pokémon for its summary: moves, stats and the 3D model.':'Waiting for the game…'}</div>`}
function partyOne(){
 const P=data.party;if(sel>=P.length)sel=0;const m=P[sel]||{};
 const strip=P.map((x,i)=>{const p=pct(x.hp,x.max_hp);return `<button class="slot ${x.shadow?'sh':''} ${x.hp<=0?'ft':''} ${data.in_battle&&x.on_field?'live':''}" data-i="${i}" aria-selected="${i===sel}">
  <span class="fc">${pic(x)}</span><b class="tx">${esc(x.name)}</b><small>Lv${x.level}</small><span class="mini"><i class="fill ${hc(p)}" style="width:${p}%"></i></span></button>`}).join('')
  +Array.from({length:6-P.length},()=>'<div class="empty"></div>').join('');
 const p=pct(m.hp,m.max_hp),st=ST[m.status];
 const types=m.types?m.types.map(t=>`<span class="ty" data-t="${tyk(t)}" style="background:${tyc(t)}">${esc(t.toUpperCase())}</span>`).join(''):'<span style="color:#888">—</span>';
 const gauge=m.shadow?row('HEART',`<div class="gauge">${bars(m.heart)}</div>`)
  :m.exp>=0?row('EXP',`<div class="xp"><i style="width:${m.exp*100}%"></i></div>`):'';
 const mv=m.moves?m.moves.concat(Array(4).fill(null)).slice(0,4).map(x=>x&&!Array.isArray(x)?[x.name,x.type,x.pp,x.max_pp,x.cat]:x).map(x=>x?`<div class="mv tx"><span>${esc(x[0])}</span><span class="tys"><span class="ty" data-t="${tyk(x[1])}" style="background:${tyc(x[1])||'#555'}">${esc((x[1]||'').toUpperCase())}</span>${catTag(x[4])}</span><span class="pp">${x[2]==null?'--':x[2]+'/'+x[3]}</span></div>`:'<div class="mv" style="color:#555">-----</div>').join('')
  :'<div class="mv" style="color:#888">No move data from the game yet.</div>';
 const line=m.nature?`<div class="mv tx" style="border:0"><span><span class="hl">${esc(m.nature.toUpperCase())}</span> nature${m.met?`, <span class="hl">${esc(m.met.toUpperCase())}</span> (met)`:''}.</span></div>`:'';
 $('p0').innerHTML=`<div class="strip">${strip}</div>
 <div class="mid"><div class="frame info"><div class="hd tx"><span class="lv">Lv${m.level??''}</span><span>${esc(m.name)}</span>${gen(m.g)}${m.shiny?'<span class="shy">★</span>':''}${capped(m)?`<span class="capc">CAP ${OPTS.cap}</span>`:''}</div><div class="pic">${modelBox(m.row,m)}</div></div>
 <div class="rows">${row('HP',`<div class="hpw"><div class="hpl">HP</div><div class="trk"><div class="fill ${hc(p)}" style="width:${p}%"></div></div><span class="nums">${m.hp}/${m.max_hp}</span></div>`)}
 ${row('TYPE',types)}
 ${row('STATUS',st?`<span class="st" style="background-image:url(ui/st_${st[1]}.png)"></span><span class="ty stt" data-s="${st[1]}" style="background:${st[2]}">${st[0]}</span>`:'<span style="color:#888">OK</span>')}
 ${m.ab?row('ABILITY',esc(m.ab.toUpperCase())+(m.hid?'<span class="hidc">HIDDEN</span>':'')):''}
 ${row('ITEM',m.item?esc(m.item.toUpperCase()):'<span style="color:#888">NONE</span>')}
 ${gauge}</div></div>
 ${m.stats&&!m.shadow?(()=>{const lt=m.row===201&&data.unown?[['letters','LETTERS']]:[];const pt=ptab==='letters'&&!lt.length?'moves':ptab;return `<div class="ptw"><div class="mtabs">${[['moves','MOVES'],['stats','STATS'],...lt].map(t=>`<button class="${pt===t[0]?'on':''}" data-ptab="${t[0]}">${t[1]}</button>`).join('')}</div>${memo('',pt==='stats'?statsTab(m):pt==='letters'?lettersTab(m):mv+line,'moves mtabbed')}</div>`})():memo(m.shadow?'SHADOW MOVES':'MOVES',mv+line,'moves')}`;
 $('p0').querySelector('.memo').style.height='360px';$('p0').querySelector('.memo').style.marginTop='22px';
}
/* ---- Map: the room you are in (where.js), Shadow Pokemon of that place from the Pokedex data ---- */
let PLACE='',viewPlace=null,VISITED=[],mapAll=false,viewSub='';
