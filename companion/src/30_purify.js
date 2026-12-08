/* Unown: its own letter's face (faces/201_L<n>_small.png), else A's */
const fsrc=m=>`${FD}${m.row===201&&m.letter>=0?'201_L'+m.letter:m.row}_small.png`;
function pface(m,cls=''){return `<span class="pf ${cls}"><span class="lt">${esc((m.name||'?')[0])}</span>${m.row?`<img src="${fsrc(m)}" alt="" onerror="${m.row===201&&m.letter>=0?`if(!this.dataset.b){this.dataset.b=1;this.src='${FD}201_small.png'}else `:''}this.remove()">`:''}</span>`}
/* heart gauge: n = closed bars 0-5, fractions drawn as a part-filled bar (the game's gauge drains smoothly) */
function bars(n){return [0,1,2,3,4].map(k=>{const f=Math.max(0,Math.min(1,n-k));return `<i>${f>0?`<b style="width:${Math.round(f*100)}%"></b>`:''}</i>`}).join('')}
const heartTxt=n=>n<=0?'open':Math.round(n*20)+'% closed';
function hearts(n){return `<div class="g5">${bars(n)}</div>`}
/* 0.5.8: the Purify Chamber as nine sets (gold: ready to purify); tap one for its ring. The Shadow Pokémon in the middle is
   shown only (changing it from here needs a safe way into the game's chamber code). */
let PURSEL=-1;
function purify(){
 const st=PUR&&PUR.stages||[];
 if(!st.length){$('p2').innerHTML=`<div class="ph9"><span class="lab8">PURIFY CHAMBER</span></div><div class="memo"><div class="box tx" style="font:600 26px/1.5 var(--f);color:#888">Reading the Purify Chamber…</div></div>`;return}
 if(PURSEL<0||!st[PURSEL]){
  const rdy=(data.party||[]).filter(m=>m.shadow&&m.heart<=0.001&&m.name!=='EGG');
  const banner=rdy.length?`<div class="prdy"><div class="faces">${rdy.slice(0,2).map(m=>pface({name:m.name,row:m.species_id||m.row||0},'big')).join('')}</div><div class="t tx">${rdy.length} IN YOUR PARTY ${rdy.length===1?'IS':'ARE'} READY<small>${esc(rdy.map(m=>m.name).join(' and '))}: ${rdy.length===1?'heart':'hearts'} fully open. The Relic Stone's purification plays right where you stand.</small></div><button class="pnow" data-pnow="1">PURIFY NOW</button></div>`:'';
  $('p2').innerHTML=`<div class="ph9"><span class="lab8">PURIFY CHAMBER</span>${st.length} sets · tap one to see it</div>${banner}<div class="pg9${rdy.length?' short':''}">${st.map((x,i)=>{const sh=x.shadow;if(!sh){const nm=x.normal||[];return `<button class="ps empty" data-pset="${i}"><span class="n9">SET ${i+1}</span>${nm.length?`<span class="nm9">${nm.map(m=>pface(m)).join('')}</span><span style="color:#b9a6e0;font:800 16px var(--f)">no Shadow Pokémon</span>`:'<span style="color:#6a5a88;font:800 18px var(--f)">empty</span>'}</button>`}
   const open=Math.max(0,Math.min(100,(5-sh.heart)/5*100)),ready=sh.heart<=0;
   return `<button class="ps ${ready?'gold':''}" data-pset="${i}"><span class="n9">SET ${i+1}</span>${ready?'<span class="r9">READY</span>':''}${pface(sh,'big')}<b class="tx">${esc(sh.name)}</b><span class="bar9"><i style="width:${open}%"></i></span></button>`}).join('')}</div>`;
  return}
 const x=st[PURSEL],sh=x.shadow,nm=x.normal||[];
 const pos=[['50%','calc(44% - 330px)'],['calc(50% + 260px)','calc(44% - 70px)'],['50%','calc(44% + 200px)'],['calc(50% - 260px)','calc(44% - 70px)']];
 $('p2').innerHTML=`<div class="ph9"><button data-pall="1">◀ SETS</button><span class="lab8">SET ${PURSEL+1}</span>${sh?(sh.heart<=0?'<b style="color:#ffd84a">Ready to purify</b>':`Heart ${heartTxt(sh.heart)}`):'No Shadow Pokémon here'}</div>
 <div class="pa9"><div class="ring"></div>${pos.map((p,k)=>{const m=nm[k];return `<div class="nd" style="left:${p[0]};top:${p[1]}">${m?pface(m,'big')+esc(m.name):'<span style="color:#6a5a88">empty</span>'}</div>`}).join('')}
 <div class="ctr">${sh?pface(sh,'big')+`<div class="tx">${esc(sh.name.toUpperCase())}</div>${hearts(sh.heart)}`:'<span style="color:#6a5a88">no Shadow Pokémon</span>'}</div>
 <div class="ft9"><div>Shadow: ${sh?esc(sh.name)+' · heart '+heartTxt(sh.heart):'—'}</div><div>Around it: ${nm.length} of 4</div></div></div>`}
$('p2').onclick=e=>{if(e.target.closest('[data-pnow]')){act('purify');return}const s9=e.target.closest('[data-pset]');if(s9){PURSEL=+s9.dataset.pset;purify();return}if(e.target.closest('[data-pall]')){PURSEL=-1;purify()}};
let ORRE=null;
let orreKey='',ORRERAW='';window.XDOrre=o=>{if(!o||!o.places||!o.places.length)return;const k=JSON.stringify(o.places);if(k===orreKey)return;orreKey=k;ORRE=o.places;ORRERAW=o.raw||'';if(PAGES[cur]==='ph')home();if(PAGES[cur]==='p1')map()};
const ZM={z:1,x:0,y:0};let ZMOVED=false;
