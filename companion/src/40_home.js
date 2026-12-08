/* Home's Orre map: the whole region, zoomed in on you until you move it; tap a place to open it on MAP */
function worldMapHtml(){return `<div class="rmap wmap"><div class="orre2 zoomable">${orreDots(true)||'<span class="rmw8">Open the world map in the game once: the places are read while it is on screen.</span>'}</div><div class="rmz"><button data-wz="in">+</button><button data-wz="out">−</button><button data-wz="me">◎</button></div></div>`}
function zoomMe(){const q=document.querySelector('.panel.on .zoomable .osq'),d=q&&q.querySelector('.dot.on');ZM.z=1;ZM.x=0;ZM.y=0;if(!d)return;ZM.z=2.2;ZM.x=(q.offsetWidth/2-d.offsetLeft)*ZM.z;ZM.y=(q.offsetHeight/2-d.offsetTop)*ZM.z}
function zoomApply(){const q=document.querySelector('.panel.on .zoomable .osq');if(!q)return;const f=q.parentElement,W=f.clientWidth,H=f.clientHeight,w=q.offsetWidth,h=q.offsetHeight;
 ZM.z=Math.min(4,Math.max(1,ZM.z));const mx=Math.max(0,(w*ZM.z-W)/2),my=Math.max(0,(h*ZM.z-H)/2);ZM.x=Math.min(mx,Math.max(-mx,ZM.x));ZM.y=Math.min(my,Math.max(-my,ZM.y));
 q.style.setProperty('--z',ZM.z);q.style.setProperty('--tx',ZM.x+'px');q.style.setProperty('--ty',ZM.y+'px')}
function declutter(){const q=document.querySelector('.panel.on .zoomable .osq');if(!q)return;const QW=q.offsetWidth;
 const put=[...q.querySelectorAll('.dot')].map(d=>({x:d.offsetLeft-9,y:d.offsetTop-9,w:18,h:18}));
 const ptr=q.querySelector('.optr');if(ptr)put.push({x:ptr.offsetLeft-32,y:ptr.offsetTop-70,w:64,h:70});
 for(const l of [...q.querySelectorAll('.lbl')].sort((a,b)=>a.offsetTop-b.offsetTop)){l.style.marginTop='0px';l.style.marginLeft='0px';const w=l.offsetWidth,h=l.offsetHeight,up=l.classList.contains('up');
  const x0=l.offsetLeft-w/2,y0=up?l.offsetTop-h-10:l.offsetTop+10;
  /* under the dot, then beside it, then above, then further down */
  const tries=[[0,0],[w/2+14,-h/2-10],[-w/2-14,-h/2-10],[0,-h-24],[0,h],[w/2+14,-h/2-10+h],[-w/2-14,-h/2-10+h],[0,2*h],[0,-2*h-24]];
  let pick=null;
  for(const [dx,dy] of tries){let x=x0+dx;x=Math.min(QW-4-w,Math.max(4,x));const y=y0+dy;if(!put.some(r=>x<r.x+r.w&&r.x<x+w&&y<r.y+r.h&&r.y<y+h)){pick=[x-x0,dy];break}}
  if(!pick){const x=Math.min(QW-4-w,Math.max(4,x0));pick=[x-x0,0]}
  l.style.marginLeft=`calc(${pick[0]}px / var(--z,1))`;l.style.marginTop=`calc(${pick[1]}px / var(--z,1))`;put.push({x:x0+pick[0],y:y0+pick[1],w,h})}}
const PTRS=new Map();let pinch=null,lastTap=0,dragDist=0;
function stageScale(){return parseFloat(($('stage').style.transform.match(/scale\(([^)]+)\)/)||[0,1])[1])||1}
document.addEventListener('pointerdown',e=>{const f=e.target.closest('.zoomable');if(!f)return;ZMOVED=true;if(!PTRS.size)dragDist=0;PTRS.set(e.pointerId,{x:e.clientX,y:e.clientY});
 if(PTRS.size===1){const now=performance.now();if(now-lastTap<300){ZM.z=1;ZM.x=0;ZM.y=0;zoomApply()}lastTap=now}
 if(PTRS.size===2){const [a,b]=[...PTRS.values()];pinch={d:Math.hypot(a.x-b.x,a.y-b.y),z:ZM.z}}});
document.addEventListener('pointermove',e=>{if(!PTRS.has(e.pointerId))return;const p=PTRS.get(e.pointerId),s=stageScale();
 dragDist+=Math.abs(e.clientX-p.x)+Math.abs(e.clientY-p.y);
 if(PTRS.size===1){ZM.x+=(e.clientX-p.x)/s;ZM.y+=(e.clientY-p.y)/s}
 p.x=e.clientX;p.y=e.clientY;
 if(PTRS.size===2&&pinch){const [a,b]=[...PTRS.values()];const d=Math.hypot(a.x-b.x,a.y-b.y);const nz=Math.min(4,Math.max(1,pinch.z*d/Math.max(1,pinch.d)));ZM.x*=nz/ZM.z;ZM.y*=nz/ZM.z;ZM.z=nz}
 zoomApply()});
const ptrUp=e=>{PTRS.delete(e.pointerId);if(PTRS.size<2)pinch=null};document.addEventListener('pointerup',ptrUp);document.addEventListener('pointercancel',ptrUp);
let OMAP=null;window.XDOrreMap=m=>{if(!m||!m.pts||(OMAP&&OMAP.v===m.v))return;OMAP=m;if(PAGES[cur]==='ph')home();if(PAGES[cur]==='p1')map()};
function orreDots(withLabels){
 if(OMAP&&ORRE){const by={};for(const q of ORRE)by[q.i]=q;
  const cl=v=>Math.min(0.97,Math.max(0.03,v));const dots=OMAP.pts.filter(p=>by[p[0]]).map(p=>{const q=by[p[0]],off=p[1]<0||p[1]>1||p[2]<0||p[2]>1,nm=(q.place||q.name)+(off?' ➜':''),L=cl(p[1])*100,T=cl(p[2])*100,on=norm(nm)===norm(PLACE),v=VISITED.some(x=>norm(x)===norm(nm));
   return `<span class="dot ${on?'on':v?'v':''}" data-place="${esc(nm.replace(' ➜',''))}" style="left:${L}%;top:${T}%"></span>${on?`<img class="optr" src="orre_pointer.png?v=${OMAP.v}" alt="" style="left:${L}%;top:${T}%" onerror="this.replaceWith(Object.assign(document.createElement('span'),{className:'ptr',style:this.style.cssText}))">`:''}${withLabels?`<span class="lbl${off&&T>50?' up':''}" data-place="${esc(nm.replace(' ➜',''))}" style="left:${L}%;top:${T}%">${esc(nm)}</span>`:''}`}).join('');
  return `<div class="osq" style="--a:${OMAP.a||1}"><img class="omap" src="orre_map.png?v=${OMAP.v}" alt="">${dots}</div>`}
 const P=(ORRE||[]).filter(x=>x.p&&(x.place||x.name));if(!P.length)return '';
 let x0=1e9,x1=-1e9,z0=1e9,z1=-1e9;for(const q of P){x0=Math.min(x0,q.p[0]);x1=Math.max(x1,q.p[0]);z0=Math.min(z0,q.p[2]);z1=Math.max(z1,q.p[2])}
 const W=(x1-x0)||1,H=(z1-z0)||1;
 return P.map(q=>{const L=8+84*(q.p[0]-x0)/W,T=10+78*(q.p[2]-z0)/H,on=norm(q.name)===norm(PLACE)||(q.place&&norm(q.place)===norm(PLACE)),v=VISITED.some(x=>norm(x)===norm(q.name)||(q.place&&norm(x)===norm(q.place)));
  return `<span class="dot ${on?'on':v?'v':''}" data-place="${esc(q.place||q.name)}" style="left:${L}%;top:${T}%"></span>${on?`<span class="ptr" style="left:${L}%;top:${T}%"></span>`:''}${withLabels?`<span class="lbl" data-place="${esc(q.place||q.name)}" style="left:${L}%;top:${T}%">${esc(q.place||q.name)}</span>`:''}`}).join('');
}
function home(){
 const P=data.party,sl=Array.from({length:6},(_,i)=>{const m=P[i];if(!m)return '<div class="mini2 empty2"></div>';const p=pct(m.hp,m.max_hp);
  return `<button class="mini2 ${m.shadow?'sh':''} ${m.hp<=0?'ft':''}" data-slot="${i}"><span class="fc">${pic(m)}</span><div class="nm2 tx"><span class="n" style="font-size:${[20,20,20,20,20,20,20,20,17,15,13.5][Math.min(10,String(m.name||'').length)]}px">${esc(m.name)}</span><span class="lv2">Lv${m.level}${capped(m)?' <span style="color:#ff6b6b">· CAP</span>':''}</span><div class="hp"><i class="fill ${hc(p)}" style="width:${p}%"></i></div></div></button>`}).join('');
 const place=PLACE||data.area||'';const sh=place?shadowsAt(place):[];const sn=sh.filter(x=>x.s==='snag').length;
 const caught=[...CAUGHT],seenN=SEEN.size||data.memo.length;
 let rest=[];try{rest=national().filter(e=>!CAUGHT.has(e.id)).map(e=>e.id)}catch(e){}
 const mos=Array.from({length:18},(_,k)=>{const id=caught[k],sid=rest[k-caught.length];return id?`<span><img src="${FD}${id}_small.png" alt="" onerror="this.remove()"></span>`:`<span class="s">${sid?`<img src="${FD}${sid}_small.png" alt="" onerror="this.remove()">`:''}</span>`}).join('');
 const shp=P.filter(m=>m.shadow).slice(0,3);
 const S=storyNext(),nxt=!STORY?'':S.nx?(S.nx[1]?'Go to '+S.nx[1]:'Keep following the story'):'The story is done';
 const shutHere=place?itemsAt(place).filter(i=>!i[3]).length:0,trades=+(localStorage.getItem(K('xdtrades'))||0);
 const ph0=shp.slice().sort((a,b)=>a.heart-b.heart)[0];
 const dcN=DC&&DC.n?DC.n:0,dcEgg=DC&&DC.egg;
 $('ph').innerHTML=`<div class="h8"><div class="pc8">${sl}</div><div class="rmw"><div class="rmh"><span class="lab8">YOU ARE HERE</span><b class="tx">${esc(place||'—')}</b></div>${worldMapHtml()}
  <div class="rmf"><div><b>${sn}/${sh.length}</b>Shadows here</div><div data-go="10"><b>${dcEgg?'EGG':dcN}</b>${dcEgg?'at the Day Care':'at the Day Care'}</div><div><b>${VISITED.length}</b>Places visited</div></div>
  ${SET.tips?`<div class="tipbar tx" style="position:relative;left:auto;right:auto;bottom:auto;margin-top:12px">${tipHtml()}</div>`:''}</div></div>`;
 requestAnimationFrame(()=>{if(!ZMOVED)zoomMe();zoomApply();declutter()});
}
$('ph').onclick=e=>{const wz=e.target.closest('[data-wz]');if(wz){const k=wz.dataset.wz;if(k==='me'){ZMOVED=false;zoomMe()}else{ZMOVED=true;const nz=Math.min(4,Math.max(1,ZM.z*(k==='in'?1.4:1/1.4)));ZM.x*=nz/ZM.z;ZM.y*=nz/ZM.z;ZM.z=nz}zoomApply();return}
 if(e.target.closest('.zoomable')){if(dragDist>14||pinch)return;const pl=e.target.closest('[data-place]');if(pl){mapSpots=false;viewPlace=norm(pl.dataset.place)===norm(PLACE)?null:pl.dataset.place;mapAll=false;viewSub='';show(PAGES.indexOf('p1'))}return}
 if(e.target.closest('[data-next]')){show(9);return}if(e.target.closest('.tipbar')){const tb=e.target.closest('.tipbar');if(tb.querySelector('.giftt')){ACAT=SUB.ac='REWARDS';subSave();show(8)}else if(tb.querySelector('.rumor'))mailSheet();else if(tb.querySelector('.almost'))show(8);else show(9);return}const s=e.target.closest('[data-slot]');if(s){sel=+s.dataset.slot;PVIEW='one';show(1);return}
 if(e.target.closest('#yah')){mapSpots=false;viewPlace=null;mapAll=false;show(2);return}
 const g=e.target.closest('[data-go]');if(g&&!g.closest('#rail')){if(g.dataset.all)mapAll=true;show(+g.dataset.go)}};

/* ---- 0.5.8: the room map (rooms/<id>.js from the game: a grid of ground / wall / height read from the room's collision data;
   here.js: where the player is). Drawn once per room, then the view follows the player. ---- */
let RM=null,RMROOM='',RMC=null,HERE=null,RMZ=1,RMFIT=false;
const RMSAND=new Set(['64','65','77','A3','A4','A5','A9','AA','AB','AC','AD','5A','5B','5C','2E','39','3A','3B','3C','3D']);
function roomMapHtml(h){return `<div class="rmap"${h?` style="flex:none;height:${h}px"`:''}><canvas></canvas><div class="rmz"><button data-rz="in">+</button><button data-rz="out">−</button><button data-rz="fit">⤢</button></div>${RMC?'':`<div class="rmw8">${HERE?'Drawing this room\'s map…<br>stand still for a moment.':'Waiting for the game…'}</div>`}</div>`}
function loadRoom(id){const o=document.getElementById('rmf');if(o)o.remove();const sc=document.createElement('script');sc.id='rmf';sc.src='rooms/'+id+'.js?t='+Date.now();sc.onerror=()=>{setTimeout(()=>{if(RMROOM===id&&!RM)loadRoom(id)},4000)};document.head.append(sc)}
window.XDHere=o=>{if(!o||!o.room)return;HERE=o;if(o.room!==RMROOM){RMROOM=o.room;RM=null;RMC=null;loadRoom(o.room);if(PAGES[cur]==='ph')home();if(PAGES[cur]==='p1')map()}roomMapDraw()};
window.XDRoomMap=o=>{if(!o||o.room!==RMROOM||!o.g)return;const bin=Uint8Array.from(atob(o.g),c=>c.charCodeAt(0));
 const ds=new DecompressionStream('deflate');new Response(new Blob([bin]).stream().pipeThrough(ds)).arrayBuffer().then(buf=>{if(o.room!==RMROOM)return;RM=Object.assign({},o,{grid:new Uint8Array(buf)});roomRender();
  if(PAGES[cur]==='ph')home();else if(PAGES[cur]==='p1')map();else roomMapDraw()}).catch(e=>perr('room map: '+e.message))};
function roomRender(){const m=RM,S=4,nx=m.nx,nz=m.nz,g=m.grid;const c=document.createElement('canvas');c.width=nx*S;c.height=nz*S;const x=c.getContext('2d');
 const sand=RMSAND.has(m.room),P=sand?[[200,176,132],[226,206,160],[244,234,206]]:[[48,104,66],[104,146,76],[188,176,118]];
 const H=v=>v>=2?v-128:null;let lo=1e9,hi=-1e9;for(const v of g)if(v>=2){lo=Math.min(lo,v-128);hi=Math.max(hi,v-128)}if(hi<=lo)hi=lo+1;
 const at=(i,j)=>i<0||j<0||i>=nx||j>=nz?0:g[j*nx+i];
 const img=x.createImageData(nx*S,nz*S),d=img.data;
 for(let j=0;j<nz;j++)for(let i=0;i<nx;i++){const v=at(i,j);if(!v)continue;let h=H(v);if(h===null){/* a wall: the ground's colour under it */for(const [a,b] of [[1,0],[-1,0],[0,1],[0,-1]]){const w=at(i+a,j+b);if(w>=2){h=w-128;break}}if(h===null)h=lo}
  const t=Math.min(1,Math.max(0,(h-lo)/(hi-lo)));const c0=t<.5?P[0]:P[1],c1=t<.5?P[1]:P[2],u=t<.5?t*2:(t-.5)*2;let col=c0.map((q,k)=>q+(c1[k]-q)*u);
  const up=H(at(i-1,j+1)),dn=H(at(i+1,j-1));let sh=1;if(up!==null&&up>h+4)sh=.62;else if(dn!==null&&dn>h+4)sh=1.16;else if(up!==null)sh=1-Math.max(-.12,Math.min(.12,(up-h)*.03));
  col=col.map(q=>Math.min(255,q*sh*(0.97+Math.random()*.06)));
  const Y=(nz-1-j)*S;for(let yy=0;yy<S;yy++)for(let xx=0;xx<S;xx++){const p=((Y+yy)*nx*S+i*S+xx)*4;d[p]=col[0];d[p+1]=col[1];d[p+2]=col[2];d[p+3]=255}}
 x.putImageData(img,0,0);
 /* walls: joined strokes between wall cells close to each other (the scan has gaps along them), a shadow first */
 const W=[];for(let j=0;j<nz;j++)for(let i=0;i<nx;i++)if(g[j*nx+i]===1)W.push([i,j]);
 const grid=new Map();for(const w of W)grid.set(w[0]+','+w[1],w);
 x.lineCap='round';const R=4;
 for(const pass of [0,1]){x.strokeStyle=pass?(sand?'#f6f0e2':'#ece8d6'):'rgba(0,0,0,.35)';x.lineWidth=S*1.1;const o=pass?0:S*1.2;x.beginPath();
  for(const [i,j] of W)for(let a=0;a<=R;a++)for(let b=-R;b<=R;b++){if(a===0&&b<=0)continue;if(a*a+b*b>R*R+.3)continue;if(!grid.has((i+a)+','+(j+b)))continue;
   x.moveTo((i+.5)*S+o,(nz-1-j+.5)*S+o);x.lineTo((i+a+.5)*S+o,(nz-1-j-b+.5)*S+o)}
  for(const [i,j] of W){x.moveTo((i+.5)*S+o+.1,(nz-1-j+.5)*S+o);x.lineTo((i+.5)*S+o,(nz-1-j+.5)*S+o)}x.stroke()}
 /* doors */
 for(const e of m.e||[]){const X=(e[0]-m.x0)/m.cell*S,Y=(nz-(e[1]-m.z0)/m.cell)*S;x.fillStyle='rgba(0,0,0,.4)';x.beginPath();x.arc(X+2,Y+2,15,0,7);x.fill();x.fillStyle='#ffd246';x.strokeStyle='#462d00';x.lineWidth=3;x.beginPath();x.arc(X,Y,13,0,7);x.fill();x.stroke();x.fillStyle='#462d00';x.fillRect(X-5,Y-8,10,14)}
 RMC=c}
function roomMapDraw(){for(const box of document.querySelectorAll('.rmap')){const cv=box.querySelector('canvas');if(!cv)continue;const W=box.clientWidth,Hh=box.clientHeight;if(!W||!Hh)continue;
  if(cv.width!==W||cv.height!==Hh){cv.width=W;cv.height=Hh}const x=cv.getContext('2d');x.clearRect(0,0,W,Hh);if(!RMC||!RM)continue;const w8=box.querySelector('.rmw8');if(w8)w8.remove();
  const S=4,fit=Math.min(W/RMC.width,Hh/RMC.height),z=RMFIT?fit:Math.max(fit,RMZ);
  let cx=RMC.width/2,cy=RMC.height/2;if(HERE&&HERE.room===RM.room&&!RMFIT){cx=(HERE.x-RM.x0)/RM.cell*S;cy=(RM.nz-(HERE.z-RM.z0)/RM.cell)*S}
  const vw=W/z,vh=Hh/z;let sx=cx-vw/2,sy=cy-vh/2;if(vw<RMC.width)sx=Math.min(Math.max(0,sx),RMC.width-vw);else sx=(RMC.width-vw)/2;if(vh<RMC.height)sy=Math.min(Math.max(0,sy),RMC.height-vh);else sy=(RMC.height-vh)/2;
  x.imageSmoothingEnabled=true;x.drawImage(RMC,sx,sy,vw,vh,0,0,W,Hh);
  if(HERE&&HERE.room===RM.room){const X=((HERE.x-RM.x0)/RM.cell*S-sx)*z,Y=((RM.nz-(HERE.z-RM.z0)/RM.cell)*S-sy)*z,a=HERE.a;
   x.fillStyle='rgba(255,80,70,.35)';x.beginPath();x.moveTo(X,Y);x.arc(X,Y,64,a-Math.PI/2-.55,a-Math.PI/2+.55);x.closePath();x.fill();
   x.fillStyle='rgba(255,80,70,.3)';x.beginPath();x.arc(X,Y,22,0,7);x.fill();x.fillStyle='#ff4a44';x.strokeStyle='#fff';x.lineWidth=4;x.beginPath();x.arc(X,Y,13,0,7);x.fill();x.stroke()}}}
addEventListener('resize',()=>requestAnimationFrame(roomMapDraw));
$('stage').addEventListener('click',e=>{const b=e.target.closest('[data-rz]');if(!b)return;e.stopPropagation();const k=b.dataset.rz;if(k==='fit')RMFIT=!RMFIT;else{RMFIT=false;RMZ=Math.min(4,Math.max(.5,RMZ*(k==='in'?1.4:1/1.4)))}roomMapDraw()},true);
/* ---- 0.5.9: MINIGAMES: FISHING | DAY CARE (one rail button, the Day Care inside it unchanged) ---- */
let MG=['fish','dc','pal','con','home'].includes(SUB.mg)?SUB.mg:'home';
