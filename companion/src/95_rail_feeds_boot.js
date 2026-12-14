function closeDex(){$('dexs').classList.remove('on');document.body.classList.remove('sum');$('title').textContent=TITLES[cur];$('hb').classList.toggle('on',cur!==0)}
/* search: the bottom screen gets no on-screen keyboard, so the page has its own letter pad */
/* the type filter: an in-page list (a <select> opens a system popup, which a second-screen window cannot show: it closed the app) */
var memoTP=false;
$('p3').addEventListener('click',e=>{if(e.target.closest('#dty')){memoTP=!memoTP;memoKP=false;dex();return}const ty=e.target.closest('[data-ty]');if(ty){memoType=ty.dataset.ty;memoTP=false;dex();return}if(e.target.closest('#dq')){memoKP=!memoKP;memoTP=false;dex();return}const k=e.target.closest('[data-k]');if(!k)return;const v=k.dataset.k;
 if(v==='done'){memoKP=false;dex();return}const was=!!memoQ;memoQ=v==='bs'?memoQ.slice(0,-1):v==='clr'?'':(memoQ+v).slice(0,12);
 if(!!memoQ!==was||v==='clr'){dex();return}$('dq').innerHTML=memoQ?esc(memoQ):'<i>Search by name or number</i>';dexGrid()});
$('p3').onclick=e=>{const f=e.target.closest('.chip2');if(f){if(f.dataset.em)memoEm=!memoEm;else if(f.dataset.g4)memoG4=!memoG4;else if(f.dataset.m)memoMode=SUB.mm=f.dataset.m;else memoFilter=SUB.mf=f.dataset.f;subSave();dex();return}const t=e.target.closest('.ent');if(t)entry(+t.dataset.n)};
const PAGES=['ph','p0','p1','p2','p3','p4','p5','p6','p7','p8','pd','pm'],TITLES=['POKéMON XD','PARTY','MAP','PURIFY','STRATEGY MEMO','GEN 3 TRADE','SETTINGS','BATTLE','REWARDS','TIPS','MINIGAMES','MORE'];let cur=0;
function batbUpd(){const b=$('batb');if(b)b.classList.toggle('on',!!(BAT&&BAT.on)&&PAGES[cur]!=='p6')}
/* 0.6.0: MORE holds the pages that left the rail; its dot is lit while any of theirs is (their rail buttons stay, hidden, so
   whatever lights a dot still does) */
const INMORE=['p3','pd','p4','p8'],MOREINFO={p3:['DEX','Every Pokémon: where to find it, moves, entries'],pd:['MINIGAMES','Fishing, Contests, Orre Walker, Day Care'],p4:['TRADE','Gen 3 trades with your GBA game'],p8:['TIPS','How things work, by topic']};
function morePage(){const el=$('pm');el.innerHTML=`<div class="more9"><div class="sub">EVERYTHING ELSE IN XD: DS</div><div class="g">${INMORE.map(k=>{const b=document.querySelector(`#rail [data-go="${k}"]`),[n,d]=MOREINFO[k];
 return `<button class="t" data-mgo="${k}">${b?b.querySelector('svg').outerHTML:''}<div><b>${n}</b><span>${d}</span></div>${b&&b.classList.contains('dot')?'<span class="n">NEW</span>':''}</button>`}).join('')}</div></div>`}
function moreDot(){const m=document.querySelector('#rail [data-go="pm"]');if(!m)return;const on=INMORE.some(k=>{const b=document.querySelector(`#rail [data-go="${k}"]`);return b&&b.classList.contains('dot')});if(m.classList.contains('dot')!==on)m.classList.toggle('dot',on);if(PAGES[cur]==='pm')morePage()}
new MutationObserver(moreDot).observe($('rail'),{subtree:true,attributes:true,attributeFilter:['class']});
$('pm').addEventListener('click',e=>{const t=e.target.closest('[data-mgo]');if(t)show(PAGES.indexOf(t.dataset.mgo))});
function show(i){closeDex();kset(null);cur=(i+PAGES.length)%PAGES.length;document.body.classList.remove('mgsub');bview(PAGES[cur]==='p6');$('title').textContent=TITLES[cur];if(PAGES[cur]==='ph')home();if(PAGES[cur]==='p4')gen3();if(PAGES[cur]==='p5')settings();if(PAGES[cur]==='p6')battle();if(PAGES[cur]==='p7')achv();if(PAGES[cur]==='p8')tipsPage();fStop();if(PAGES[cur]==='pd'){if(typeof CON==='undefined'||!['live','done','wait'].includes(CON.phase))MG='home';minigames()}if(PAGES[cur]==='p0')party();document.querySelectorAll('#rail [data-go]').forEach(b=>b.classList.toggle('on',b.dataset.go===PAGES[cur]||(b.dataset.go==='pm'&&INMORE.includes(PAGES[cur]))));if(PAGES[cur]==='pm')morePage();$('troph').classList.toggle('off',cur!==0);batbUpd();mailUpdate();$('gear').classList.toggle('off',PAGES[cur]==='p5');if(PAGES[cur]==='p2')purify();if(PAGES[cur]==='p1'){ZM.z=1;ZM.x=0;ZM.y=0;map()}if(PAGES[cur]==='p3')dex();$('hb').classList.toggle('on',cur!==0);
 document.querySelectorAll('.pg').forEach(b=>b.setAttribute('aria-selected',+b.dataset.p===cur));
 document.querySelectorAll('.panel').forEach(p=>p.classList.toggle('on',p.id===PAGES[cur]));
 try{localStorage.setItem('xdpage',cur)}catch(e){}}
document.querySelectorAll('.pg').forEach(b=>b.onclick=()=>show(+b.dataset.p));
$('pl').onclick=()=>show(cur-1);$('pr').onclick=()=>show(cur+1);$('hb').onclick=()=>show(0);$('batb').onclick=()=>show(7);$('gear').onclick=()=>show(6);$('troph').onclick=()=>show(8);$('mailb').onclick=()=>mailSheet();
$('rail').onclick=e=>{const b=e.target.closest('[data-go]');if(b)show(PAGES.indexOf(b.dataset.go))};
$('p0').onclick=e=>{const c=e.target.closest('[data-pcard]');if(c){sel=+c.dataset.pcard;PVIEW='one';party();return}if(e.target.closest('[data-pback]')){PVIEW='grid';party();return}const ul=e.target.closest('[data-ul]');if(ul){const v=ul.dataset.ul;uSel=v==='q'?'?':v==='x'?'!':v;party();return}const t=e.target.closest('[data-ptab]');if(t){ptab=SUB.pt=t.dataset.ptab;subSave();party();return}const s=e.target.closest('.slot');if(s){sel=+s.dataset.i;party()}};
/* controller shortcuts from the app (Select held + B / L / R; XdActivity.java) */
window.XDKey=k=>{if(k==='fa'){fReel();return}/* 0.5.9.1: the controller's A while a fishing line is out */if(k==='on'||k==='off'){$('stage').classList.toggle('ctlon',k==='on');return}if(k==='up'||k==='dn'||k==='lt'||k==='rt'){devKey(k);kmove(k);return}
 if(k==='a'){if(KF&&document.contains(KF)){const x=KF;x.click();setTimeout(()=>{if(!document.contains(x))KF=null},0)}else kmove('dn');return}
 if(k==='b'&&$('stage').querySelector('.sheet')){sheet(null);return}
 if(k==='b'){if($('dexs').classList.contains('on')){closeDex();return}
  if(document.body.classList.contains('mgsub')&&!['wait','bite'].includes(FST)){$('mgbk').click();return}/* 0.5.9.1: B in a minigame goes back to the cards (not while a fishing line is out) */
  if(PAGES[cur]==='p6'&&BASK){BASK=null;battle();return}if(PAGES[cur]==='p6'&&BV!=='top'){BV='top';battle();return}
  if(PAGES[cur]==='p3'&&memoKP){memoKP=false;dex();return}
  if(PAGES[cur]==='p4'&&G3C){G3C=false;gen3();return}if(PAGES[cur]==='p4'&&G3I){G3I=null;gen3();return}if(INMORE.includes(PAGES[cur])){show(PAGES.indexOf('pm'));return}if(cur!==0)show(0);return}
 if(k==='l'||k==='r')show(cur+(k==='r'?1:-1))};
addEventListener('keydown',e=>{if(e.key==='Escape'||e.key==='b')closeDex();if(e.key==='Enter'&&e.target.dataset&&e.target.dataset.n)entry(+e.target.dataset.n);if(e.key==='q')show(cur-1);if(e.key==='e')show(cur+1);if(cur===0&&(e.key==='ArrowLeft'||e.key==='ArrowRight')){sel=(sel+(e.key==='ArrowRight'?1:-1)+data.party.length)%data.party.length;party()}});
const fit=()=>{const s=Math.min(innerWidth/1240,innerHeight/1080);$('stage').style.transform=`scale(${s})`;$('stage').style.margin=`${(1080*s-1080)/2}px ${(1240*s-1240)/2}px`};
addEventListener('resize',fit);fit();
party();map();purify();dex();home();
/* live: party.js from the game, window.XDParty({...}), the same feed the stream overlay pages read */
let PARTYK='';window.XDParty=d=>{if(!d||!d.party)return;if(d.ed&&edition(d.ed))return;const pk=JSON.stringify(d);if(pk===PARTYK)return;PARTYK=pk;$('stage').classList.add('live');data.in_battle=!!d.in_battle;
 data.party=d.party.map(m=>{const ex=(typeof m.exp==='number'&&m.exp_next>m.exp_level_start)?Math.max(0,Math.min(1,(m.exp-m.exp_level_start)/(m.exp_next-m.exp_level_start))):-1;
  return {name:m.egg?'EGG':(m.nickname||m.name||'?'),g:m.gender==='male'?'m':m.gender==='female'?'f':'',level:m.level,hp:m.hp,max_hp:m.max_hp,
   status:m.hp<=0&&!m.egg?'fnt':(LONG[m.status]||''),shadow:!!m.shadow,heart:m.heart_max>0?m.heart/m.heart_max*5:0,exp:ex,item:m.item||'',
   row:m.species_id||0,slot:(m.slot||1)-1,on_field:!!m.on_field,pic:m.still||m.small||m.face||(m.species_id?`${FD}${m.species_id}_small.png`:''),types:m.types||null,moves:m.moves||null,nature:m.nature||'',met:m.met||'',shiny:!!m.shiny,ab:m.ability||'',hid:!!m.hidden_ability,iv:m.ivs||null,ev:m.evs||null,stats:m.stats||null,nu:m.nat_up??-1,nd:m.nat_down??-1,letter:m.letter??-1}});
 data.unown=d.unown||null;
 party();if(PAGES[cur]==='ph')home();if(PAGES[cur]==='p2')purify();if(PAGES[cur]==='p6'&&!BASK)battle()};
/* dex.js (every species, once), memo.js (your Strategy Memo), status.js: written by the game for the companion */
window.XDDex=d=>{if(!d||!d.species||d.species.length<50)return;DEX={};for(const sp of d.species)DEX[sp.i]=sp;dexLoaded=true;for(const e of data.memo)if(DEX[e.id])e.name=DEX[e.id].name;dex();map();if($('dexs').classList.contains('on'))closeDex()};
let memoKey='';window.XDMemo=m=>{if(!m||!m.order)return;const mk=JSON.stringify([m.order,m.caught,m.seen]);if(mk===memoKey&&data.memo.length)return;memoKey=mk;const caught=new Set(m.caught||[]);SEEN=new Set(m.seen||m.order);CAUGHT=caught;
 data.memo=m.order.map((id,k)=>({n:k+1,id,name:nameOf(id)||('No.'+id),s:caught.has(id)?(DEX&&DEX[id]&&DEX[id].sh?'snag':'caught'):'seen',pic:`${FD}${id}_small.png`}));dex();if(PAGES[cur]==='p1')map();if(PAGES[cur]==='ph')home()};
window.XDWhere=w=>{if(!w||!w.place||w.place===PLACE)return;PLACE=w.place;if(!VISITED.some(v=>norm(v)===norm(PLACE))){VISITED.push(PLACE);try{localStorage.setItem(K('xdvisited'),JSON.stringify(VISITED))}catch(e){}}map();if(PAGES[cur]==='ph')home();if(PAGES[cur]==='pd'&&MG==='fish'){if(FST==='wait'&&!fSpot())fStop();if(!['wait','bite','hook'].includes(FST))fishing()}};
let STATUS=null;window.XDStatus=x=>{STATUS=x};
let dexLoaded=false;
/* 0.5.9 (logs, OPTIMIZATION_ROADMAP stage 1): once a minute the page tells the log what it costs: feed files reloaded,
   animations running (each keeps the bottom screen redrawing 60 times a second), long tasks (over 50 ms), its script
   memory and how many elements it has. Only counting: nothing changes how the page works. */
let LOADS=0,LONGT=0,LONGMS=0;try{new PerformanceObserver(l=>{for(const e of l.getEntries()){LONGT++;LONGMS+=e.duration}}).observe({entryTypes:['longtask']})}catch(_){}
setInterval(()=>{try{if(!window.XDNative||!XDNative.stats)return;const an=document.getAnimations?document.getAnimations().filter(a=>a.playState==='running').length:-1;const m=performance.memory;
 XDNative.stats(`${document.hidden?'hidden':'shown'}, page ${PAGES[cur]||'?'}: ${LOADS} feed reloads, ${an} animations running, ${LONGT} long tasks (${Math.round(LONGMS)} ms), script memory ${m&&Number.isFinite(m.usedJSHeapSize)?Math.round(m.usedJSHeapSize/1048576):'?'} MB, ${document.getElementsByTagName('*').length} elements`);LOADS=LONGT=LONGMS=0}catch(_){}},60000);
const load=(f,id)=>{LOADS++;const o=$(id);if(o)o.remove();const sc=document.createElement('script');sc.id=id;sc.src=f+'?t='+Date.now();document.head.append(sc)};
/* 0.5.9 (OPTIMIZATION_ROADMAP stage 2): reload a feed only when it changed. The game writes feeds.js several times a
   second: each feed file's change stamp (its time and size). A feed whose stamp moved is reloaded at once; one that
   didn't is still reloaded every 15 s, as a safety net. With no fresh feeds.js (an older game, or the browser preview)
   everything works as before: party every 1 s, battle every 0.7/1.4 s, the rest every 3 s. */
let FEEDS=null,FEEDT=0;const FSEEN={},FLAST={},FREG={};
const fresh=()=>FEEDS&&Date.now()-FEEDT<5000;
const feed=(f,id)=>{FREG[f]=id;if(fresh()){const st=FEEDS[f];if(st===undefined)return;if(st===FSEEN[f]&&Date.now()-(FLAST[f]||0)<60000)return;FSEEN[f]=st}FLAST[f]=Date.now();load(f,id)};
window.XDFeeds=m=>{if(!m||typeof m!=='object')return;const was=fresh();FEEDS=m;FEEDT=Date.now();if(!was||document.hidden)return;
 for(const f in FREG)if(m[f]!==undefined&&m[f]!==FSEEN[f]){if(f==='dex.js'&&dexLoaded)continue;feed(f,FREG[f])}};
if(location.protocol!=='https:'){
 feed('party.js','feed');let pt=0;setInterval(()=>{if(!document.hidden&&(!SET.lite||++pt%2===0))feed('party.js','feed')},1000);
 load('entries.js','entf');load('keep_'+KEEPN+'.js','keepf');setTimeout(()=>{if(!KEPT){KEPT=true;keepAch()}},8000);
 const slow=()=>{feed('rom.js','romf');feed('datause.js','dusef');feed('datafile.js','dfilef');if(!dexLoaded)feed('dex.js','dexf');feed('memo.js','memof');feed('status.js','statf');feed('models.js','modf');feed('where.js','wheref');feed('orre.js','orref');feed('orre_map.js','omapf');feed('items.js','itemsf');feed('gba.js','gbaf');feed('purify.js','purf');feed('story.js','storyf');feed('premake.js','pref');feed('slot.js','slotf');feed('daycare.js','dcf');feed('fish.js','fishf');feed('wild.js','wildf');feed('gbaart.js','gartf');feed('steppal.js','palf');feed('contest.js','conf');feed('travel.js','trvf');feed('spots.js','spotf');feed('rewards.js','rewf');feed('kit.js','kitf');if(KIT&&KIT.on){feed('survey.js','survf');feed('maps.js','mapsf');if(!KITEMS)load('kit_items.js','kitif')}feed('opts.js','optf')};
/* battery: battle.js every 0.7 s around battles, otherwise every 1.4 s; the slow files pause while the screen is hidden */
let bt=0;setInterval(()=>{bt++;if(document.hidden)return;if(data.in_battle||(BAT&&BAT.on)||bt%2===0)feed('battle.js','batf')},700);slow();let st3=0;setInterval(()=>{if(!document.hidden&&(!SET.lite||++st3%2===0))slow()},3000);
 /* 0.5.9.1: the list of changed files every 1 s (every 0.5 s in a battle, every 2 s with Lighter companion), and every file again only once a minute when it says nothing changed: about 70 reloads a minute instead of 230 (Thor, Dec 9) */
 let ft=0;setInterval(()=>{ft++;if(document.hidden)return;if(data.in_battle||(BAT&&BAT.on)||ft%(SET.lite?4:2)===0)load('feeds.js','feedsf')},500);
 /* 0.5.9.1: while a contest is being opened or closed, its answer straight from contest.js every second (the game is held then,
    and the once-a-minute reload made the contest look frozen on opening) */
 setInterval(()=>{if(!document.hidden&&typeof CON!=='undefined'&&(CON.phase==='wait'||CON.phase==='finish'))load('contest.js','conf')},1000);
 /* 0.5.9.1: fishing: fish.js often while the page is open, so CAST follows whether he faces the water */
 setInterval(()=>{if(!document.hidden&&PAGES[cur]==='pd'&&typeof MG!=='undefined'&&MG==='fish')load('fish.js','fishf')},700);
}
function statusText(){return 'Companion status (tap the ball 3 times to close)\npage: companion-22 · v'+VER+(BLD?' build '+BLD:'')+'\n\n'+(STATUS?JSON.stringify(STATUS,null,1):'status.js not written yet')+'\n\ndex: '+(dexLoaded?Object.keys(DEX).length+' species, '+Object.values(DEX).filter(d=>d.n>=1&&d.n<=386&&!(d.mv||[]).length).length+' without level-up moves':'not loaded')+'\nentries: '+(ENT?Object.keys(ENT).length+' (Emerald ROM)':ROMST&&!ROMST.ok?'ROM refused: '+ROMST.msg:'none')+(MAPS&&MAPS.text?'\n\n==== map unown rooms ====\n'+MAPS.text:'')+(SURVEY&&SURVEY.text?'\n\n==== room survey ====\n'+SURVEY.text:'')+'\nmemo: '+data.memo.length+' entries\npieces: '+PIECES+'\npage errors: '+(PERR.length?'\n '+PERR.join('\n '):'none')}
let taps=0;$('ball').onclick=()=>{if(++taps<3)return setTimeout(()=>taps=0,900);taps=0;const p=$('stat');
 if(p.classList.toggle('on')){p.innerHTML='<button class="rep" data-rep="1">SAVE A REPORT</button>';p.append(document.createTextNode(statusText()))}};
$('stat').addEventListener('click',e=>{if(!e.target.closest('[data-rep]'))return;let extra='';try{extra='\n\nsettings: '+JSON.stringify(SET)+'\nachievements: '+Object.keys(AGOT).length+'\nbattle: '+JSON.stringify(BAT||null).slice(0,3000)+'\ngba: '+(GBA?JSON.stringify({game:GBA.game,err:GBA.err||'',res:GBA.res||null}):'none')}catch(x){}
 try{window.XDNative&&XDNative.report?XDNative.report(statusText()+extra):alert('Not available here.')}catch(x){perr('report: '+x.message)}});
const pi=new Image();pi.onload=()=>{PIECES=true;$('stage').classList.add('pieces');party()};pi.src='ui/hp2.png';
/* 1.0: the game's own type and status pills, for the XD MENUS look (made from the disc with the other pieces) */
const xi=new Image();xi.onload=()=>document.body.classList.add('xdart');xi.src='ui/xdt_fire.png';
/* text that is wider than its box: shrink it (to 72%), then for value fields wrap to two lines; nothing is cut off */
const FIT='.val,.slot b,.ent b,.mini2 .nm2 .n,.nx3 b,.cfm .pc b,.pl,.bside .t,.bc .lab,.chs,.g3k b,.g3nm,.g3r>div,.g3save>div,.hd,.evo .e,.bv,.setr>div';
const over=el=>el.scrollWidth>el.clientWidth+1||el.scrollHeight>el.clientHeight+1;
function fitOne(el){el.style.fontSize='';el.classList.remove('fitw');if(!el.clientWidth||!over(el))return;
 const base=parseFloat(getComputedStyle(el).fontSize),min=Math.round(base*.72);
 el.style.fontSize=Math.max(min,Math.floor(base*el.clientWidth/el.scrollWidth))+'px';
 for(let k=parseFloat(el.style.fontSize)-1;k>=min&&over(el);k--)el.style.fontSize=k+'px';
 if(!over(el))return;
 if(el.matches('.val,.bv,.g3r>div,.setr>div,.mini2 .nm2 .n')){el.classList.add('fitw');for(let k=min;k>=Math.round(base*.5)&&over(el);k--)el.style.fontSize=k+'px'}
 else for(let k=min-1;k>=Math.round(base*.55)&&over(el);k--)el.style.fontSize=k+'px'}
/* a list with more below: faded bottom and a ▾ (kept up to date as it scrolls) */
function moreOne(el){const more=el.scrollHeight>el.clientHeight+4&&el.scrollTop+el.clientHeight<el.scrollHeight-4;el.classList.toggle('more',more);
 const host=el.parentElement;if(!host)return;let i=host.querySelector(':scope>.morei');if(more&&!i){host.classList.add('scrl');i=document.createElement('span');i.className='morei';i.textContent='▾';host.appendChild(i)}else if(!more&&i)i.remove()}
function moreMarks(){for(const el of $('stage').querySelectorAll('.panel.on .box,.panel.on .alist,.panel.on .rwcol,.sheet .body'))if(getComputedStyle(el).overflowY!=='visible')moreOne(el)}
document.addEventListener('scroll',e=>{const el=e.target;if(el&&el.classList&&(el.matches('.box,.alist,.rwcol,.body')))moreOne(el)},true);
/* a list keeps its place: when a game update redraws a page, each list goes back to where it was scrolled */
const SCR={},SCRSEL=new Set();
function scrRoot(el){return el.closest('.panel,.sheet,#dexs,#stat')}
function scrKey(el,root){let k='',e=el;while(e&&e!==root){const p=e.parentElement;k='/'+e.tagName+[...e.classList].filter(c=>!/^(more|scrl|on|fitw)$/.test(c)).map(c=>'.'+c).join('')+(p?':'+[...p.children].indexOf(e):'')+k;e=p}
 const h=[...root.querySelectorAll('h2,.lab8,.mtabs .on,.on[data-tab],.on[data-ac],.on[data-ptab],.on[data-msub]')].slice(0,3).map(x=>x.textContent.trim().slice(0,30)).join('~');
 return (root.id||root.className.split(' ')[0])+'|'+h+k}
document.addEventListener('scroll',e=>{const el=e.target;if(!el||!el.classList||el._scrSet)return;const root=scrRoot(el);if(!root)return;
 SCR[scrKey(el,root)]=el.scrollTop;el._kept=true;SCRSEL.add(el.tagName+[...el.classList].filter(c=>!/^(more|scrl|on|fitw)$/.test(c)).map(c=>'.'+CSS.escape(c)).join(''))},true);
function scrKeep(){if(!SCRSEL.size)return;for(const el of $('stage').querySelectorAll([...SCRSEL].join(','))){if(el._kept)continue;el._kept=true;const root=scrRoot(el);if(!root)continue;
 const v=SCR[scrKey(el,root)];if(v>0&&el.scrollTop===0){el._scrSet=true;el.scrollTop=v;el._kept=el.scrollTop>=v-1;requestAnimationFrame(()=>{el._scrSet=false})}}}
/* a new filter or search shows a different list: that one starts at the top */
document.addEventListener('click',e=>{if(!e.target.closest||!e.target.closest('.chip2,[data-m],[data-f],[data-k],#dq'))return;const root=scrRoot(e.target);if(!root)return;const pre=(root.id||root.className.split(' ')[0])+'|';for(const k in SCR)if(k.startsWith(pre))delete SCR[k]},true);
let fitQ=0;const fitMO=new MutationObserver(()=>fitSoon()),fitOn=()=>fitMO.observe($('stage'),{childList:true,subtree:true,characterData:true,attributes:true,attributeFilter:['class']});
const fitAll=()=>{fitQ=0;fitMO.disconnect();for(const el of $('stage').querySelectorAll(FIT))fitOne(el);scrKeep();moreMarks();fitOn()}; /* our own changes don't count */
const fitSoon=()=>{if(!fitQ)fitQ=requestAnimationFrame(fitAll)};fitOn();
if(document.fonts)document.fonts.ready.then(fitSoon);
let start=0;try{start=+localStorage.getItem('xdpage')||0}catch(e){}show(start);applyLook();
try{const seen=localStorage.getItem('xdseen'),old=localStorage.getItem('xdset')||localStorage.getItem(K('xdach'));if(seen!==VER){if(old&&NOTES)setTimeout(()=>sheet('new'),1500);else localStorage.setItem('xdseen',VER)}}catch(e){}
}
