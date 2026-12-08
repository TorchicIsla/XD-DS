function almost(){const out=[];for(const x of (typeof ACH!=='undefined'?ACH:[])){if(AGOT[x.id]||(x.when&&!x.when()))continue;let v=null;try{v=x.src()}catch(e){}const n=aneed(x);
  if(v===null||n<=1||n>=999||v>=n)continue;const left=n-v;if(left<=Math.max(2,Math.ceil(n*.15)))out.push([left,x.t])}
 return out.sort((a,b)=>a[0]-b[0]).slice(0,2)}
function tipHtml(){const gr=giftReady();if(gr.length)return '<b class="giftt">🎁 GIFT</b>A Mystery Gift is waiting: REWARDS ▸ SPECIAL';const rl=mails().filter(r=>r.live);if(rl.length&&tipN%2===0)return '<b class="rumor">RUMOR</b><i class="tt2">'+esc(RUMOR[rl[0].id].tip)+'</i><span style="color:#c9b3ff;white-space:nowrap">✉ P★DA MAIL</span>';const a=tipN%3===2?almost():[];if(a.length)return '<b class="almost">ALMOST</b>'+a.map(x=>`${x[0]} more for <span style="color:#ffd84a">${esc(x[1])}</span>`).join(' · ');return '<b>TIP</b>'+esc(TIPS[tipN%TIPS.length])}
setInterval(()=>{tipN++;if(PAGES[cur]==='ph'){const t=document.querySelector('#ph .tipbar');if(t)t.innerHTML=tipHtml()}},12000);
function tips(){$('p2').innerHTML=data.tips.length?data.tips.map(t=>memo(esc(t[0]),`<span class="tx">${esc(t[1])}</span>`,'tip')).join(''):memo('TIPS','<div class="tx" style="font:600 28px/1.5 var(--f);color:#888">Tips for each area come in a later build.</div>','tip')}
/* ---- Strategy Memo: met order, or National 1-386 with silhouettes ---- */
let memoG4=false,DEX=null,memoFilter=SUB.mf||'all',memoMode=SUB.mm||'nat',memoQ='',memoType='',memoEm=false,memoKP=false,SEEN=new Set(),CAUGHT=new Set();
const nameOf=id=>DEX&&DEX[id]?DEX[id].name:'';
