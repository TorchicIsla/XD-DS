function mgShell(){const el=$('pd');let b=$('mgb');
 /* 0.5.9.1: no row of minigame tabs any more (it took a band of the screen): ◀ BACK in the top bar goes back to the cards */
 if(!b){el.innerHTML=`<div class="mg8"><div class="mgbody" id="mgb"></div></div>`;b=$('mgb')}
 mgBack();return b}
function mgBack(){document.body.classList.toggle('mgsub',PAGES[cur]==='pd'&&MG!=='home'&&!(MG==='con'&&typeof CON!=='undefined'&&['live','done'].includes(CON.phase)))}
function minigames(){if(MG==='dc')daycare();else if(MG==='pal')stepPal();else if(MG==='con')contests();else if(MG==='home')mgHome(mgShell());else fishing()}
/* Fishing (0.5.9.1: as the Gen 3 games): the spot follows the place you are in (where.js). CAST, wait, and when "Oh! A bite!"
   shows press A on the controller or REEL in time; pressing too early reels in nothing. Magikarp needs one bite hooked,
   the others two in a row, a rare one three (Ruby and Sapphire's Super Rod). Hooked, the page asks the game
   (companion_fish.txt "nat,level,spot,nonce") and a wild battle with it starts in the game once you stand in the field:
   catch it with your own balls. While a line is out, the controller's A is the page's (XDNative.fishA). Timers run only
   while you fish on this tab. */
/* each fish: [No., lowest, highest, rare, story lowest, story highest]. The levels follow the story (0.5.9): next to the
   story's next boss (fish.js boss), as the game's kFish; the plain levels only when the game can't read the story */
const FSPOTS=[
 {k:'gateon',name:'Gateon Port',w:'THE PIER',b:'OFTEN',sc:'port',f:[[129,10,18,0,-14,-8],[72,12,20,0,-12,-6],[320,16,24,0,-12,-6],[170,15,22,0,-12,-6],[370,14,22,0,-12,-6],[222,18,24,1,-8,-4],[211,14,22,0,-12,-6,1]]},
 {k:'agate',name:'Agate Village',w:'THE STREAM',b:'OFTEN',sc:'river',f:[[129,10,18,0,-14,-8],[118,14,22,0,-12,-6],[60,12,20,0,-12,-6],[183,14,22,0,-12,-6],[339,16,24,0,-12,-6],[349,15,20,1,-8,-4],[79,14,22,0,-12,-6,1]]},
 {k:'phenac',name:'Phenac City',w:'THE FOUNTAIN',b:'SOMETIMES',sc:'fount',f:[[129,10,18,0,-14,-8],[54,14,22,0,-12,-6],[270,12,20,0,-12,-6],[283,12,20,0,-12,-6],[118,16,24,0,-12,-6],[120,18,24,1,-8,-4]]},
 {k:'hq',name:'Pokémon HQ Lab',w:'THE BEACH',b:'OFTEN',sc:'port',f:[[129,10,18,0,-14,-8],[72,12,20,0,-12,-6],[98,14,22,0,-12,-6],[90,16,24,0,-12,-6],[116,15,23,0,-12,-6],[131,25,30,1,-8,-4],[223,14,22,0,-12,-6,1]]},
 {k:'citadark',name:'Citadark Isle',w:'THE DARK SEA',b:'SOMETIMES',sc:'dark',f:[[73,35,42,0,-6,-2],[319,36,44,0,-6,-2],[130,38,45,0,-6,-2],[171,36,42,0,-6,-2],[321,38,45,0,-6,-2],[230,38,44,1,-4,0]]}];
/* a spot's fish now: the 7th 1 only with Complete Pokédex (fish.js complete) */
const fishOf=s=>s?s.f.filter(f=>!f[6]||(FISHO&&FISHO.complete)):[];
const fLv=f=>{const b=FISHO&&FISHO.boss|0;if(b<=0)return[f[1],f[2]];const lo=Math.min(100,Math.max(2,b+f[4]));return[lo,Math.min(100,Math.max(lo,b+f[5]))]};
const FNAME={129:'Magikarp',72:'Tentacool',320:'Wailmer',170:'Chinchou',370:'Luvdisc',222:'Corsola',118:'Goldeen',60:'Poliwag',183:'Marill',339:'Barboach',349:'Feebas',54:'Psyduck',270:'Lotad',283:'Surskit',120:'Staryu',98:'Krabby',90:'Shellder',116:'Horsea',131:'Lapras',73:'Tentacruel',319:'Sharpedo',130:'Gyarados',171:'Lanturn',321:'Wailord',230:'Kingdra'};
let FISHO=null,FST='idle',FCUR=null,FN=0,FMSG='',FLOG=false,FT=0;
const FLS=(()=>{try{const o=JSON.parse(localStorage.getItem(K('xdfish'))||'{}');return{got:o.got||{},total:o.total|0}}catch(e){return{got:{},total:0}}})();
const fSave=()=>{try{localStorage.setItem(K('xdfish'),JSON.stringify(FLS))}catch(e){}};
const FROWS={};
const fRow=n=>{if(FROWS[n])return FROWS[n];if(!DEX)return 0;for(const k in DEX)if(DEX[k].n===n)return FROWS[n]=+k;return 0};
const fName=n=>{const r=fRow(n);return(r&&nameOf(r))||FNAME[n]||('No.'+n)};
const fType=n=>{const r=fRow(n),t=r&&DEX&&DEX[r]&&DEX[r].t;return Array.isArray(t)&&t.length?t:['Water']};
const fSpot=()=>{const p=norm(PLACE||data.area||'').normalize('NFD').replace(/[̀-ͯ]/g,'');return FSPOTS.find(s=>p.includes(s.k))||null};
const fc=(n,sil,px=64)=>{const r=fRow(n);return `<span class="fcir" style="--c:${px}px">${sil||!r?'<b>?</b>':bicon(r,false,FD+r+'_small.png')}</span>`};
/* 0.5.9.1: as in the main series, a line is only cast facing water (fish.js water: 1 yes, 0 no, -1 can't tell) */
const fDry=()=>SET.fishwater!=='off'&&!!(FISHO&&FISHO.water===0);  // 1.0: on unless turned off (⚙ ▸ MINIGAMES ▸ Cast only facing water): the game now knows each fishing town's water from its map (fishing_water_grids.inc); a room it has none for says it can't tell (-1), and casting is allowed there
const fRes=()=>FISHO&&FISHO.res&&FN&&FISHO.res.n===FN?FISHO.res:null;
/* the controller's A belongs to the page while a line is out (the app gives it back by itself after a few seconds unless asked again) */
const fNat=()=>{try{window.XDNative&&XDNative.fishA&&XDNative.fishA(FST==='wait'||FST==='bite')}catch(_){}};
/* 0.5.9.1: the game's side of it: the hero's rod and pose (cast, bite, hook, stop) */
const fFx=w=>{try{window.XDNative&&XDNative.fishFx&&XDNative.fishFx(w)}catch(_){}};
window.XDFish=o=>{if(!o)return;const k=JSON.stringify(o);if(k===JSON.stringify(FISHO))return;FISHO=o;if(fRes()&&FST==='sent'){FST='kept';if(fRes().ok&&FCUR){FLS.got[FCUR.n]=(FLS.got[FCUR.n]|0)+1;FLS.total++;fSave()}}/* found once its battle starts (not before: the battle shows what it is) */if(PAGES[cur]==='pd'&&MG==='fish'&&!['wait','bite'].includes(FST))fishing()};
function fStop(){clearTimeout(FT);FT=0;if(FST==='wait'||FST==='bite'){FST='idle';fFx('stop')}fNat()}
/* which fish this cast is: a rare one now and then; how many bites it takes to hook */
function fPick(s){const si=FSPOTS.indexOf(s),rare=fishOf(s).filter(f=>f[3]),norm2=fishOf(s).filter(f=>!f[3]);
 const f=rare.length&&Math.random()<.06?rare[0]:norm2[Math.floor(Math.random()*norm2.length)];
 const L=fLv(f);return{n:f[0],lv:L[0]+Math.floor(Math.random()*(L[1]-L[0]+1)),rare:!!f[3],spot:s.name,si,need:f[0]===129?1:f[3]?3:2,got:0}}
function fCast(){const s=fSpot();if(!s||fDry())return;fStop();FCUR=fPick(s);FST='wait';FMSG='';fNat();fFx('cast');fishing();FT=setTimeout(fBite,1800+Math.random()*3600)}
function fBite(){if(FST!=='wait')return;if(!fSpot()){fStop();fishing();return}FST='bite';fNat();fFx('bite');fishing();
 FT=setTimeout(()=>{if(FST==='bite'){FST='lost';FMSG=FCUR.got?'The Pokémon got away…':'It got away… Press A as soon as it bites!';fNat();fFx('stop');fishing()}},FCUR.got?900:1200)}
/* A or REEL: too early reels in nothing; on a bite it is one more bite hooked, and the last one hooks it */
function fReel(){if(FST==='wait'){clearTimeout(FT);FST='lost';FMSG='Not even a nibble… Wait for "Oh! A bite!", then press A.';fNat();fFx('stop');fishing();return}
 if(FST!=='bite')return;clearTimeout(FT);FCUR.got++;
 if(FCUR.got<FCUR.need){FST='wait';fNat();fFx('cast');fishing();FT=setTimeout(fBite,500+Math.random()*1300);return}
 FST='sent';FN=Date.now();fNat();fFx('hook');
 try{window.XDNative&&XDNative.fish&&XDNative.fish(FCUR.n+','+FCUR.lv+','+FCUR.si+','+FN)}catch(_){}fishing()}
function fishing(){const el=mgShell();
 const on=!FISHO||FISHO.on,s=fSpot(),res=fRes();
 const ty=n=>fType(n).map(t=>`<span class="ty" data-t="${tyk(t)}" style="background:${tyc(t)}">${esc(String(t).toUpperCase())}</span>`).join('');
 const list=sp=>`<div class="fdl">${fishOf(sp).map(f=>{const g=FLS.got[f[0]]|0;return g?`<div class="fr">${fc(f[0])}<div><div class="nm tx">${esc(fName(f[0]))}</div><div class="sub">${ty(f[0])}<span class="lv tx"><i>✓</i> Lv ${fLv(f).join('–')}</span></div></div></div>`:`<div class="fr no ${f[3]?'rare':''}">${fc(f[0],1)}<div><div class="nm">${f[3]?'?????':'-----'}</div><div class="sub"><span class="lv">${f[3]?'RARE · SOMETIMES BITES':'NOT HOOKED YET'}</span></div></div></div>`}).join('')}</div>`;
 const found=sp=>fishOf(sp).filter(f=>FLS.got[f[0]]).length;
 const logList=`<div class="fdl">${FSPOTS.map(sp=>`<div class="fr ${s===sp?'here':''}"><span class="fcir" style="--c:64px"><b style="color:#ffd84a">${found(sp)}</b></span><div><div class="nm tx">${esc(sp.name)}</div><div class="sub"><span class="lv tx">${found(sp)} OF ${sp.f.length} FOUND · ${sp.w}</span></div></div></div>`).join('')}</div>`;
 const bite=FST==='bite',wait=FST==='wait',hooked=FST==='sent'||FST==='kept',line=wait||bite||hooked;
 const bx=hooked?'62%':'58%',by=hooked?'60%':'56%',sc=s?s.sc:'port';
 const dots=FCUR&&(wait||bite)&&FCUR.need>1?`<span class="tx" style="font:700 30px var(--f);letter-spacing:6px">${'●'.repeat(FCUR.got)}<span style="color:#666">${'●'.repeat(FCUR.need-FCUR.got)}</span></span>`:'';
 const scene=`<div class="sea ${sc==='port'?'':sc} ${s?'':'off'} ${wait?'wait':''} ${bite?'bite':''}"><i class="sun"></i><i class="cl" style="left:8%;top:9%;width:90px"></i><i class="cl" style="left:30%;top:5%;width:60px;opacity:.7"></i><i class="cl" style="left:80%;top:15%;width:70px;opacity:.8"></i>
  <i class="land"></i>${s&&s.k==='gateon'?'<i class="lh"></i><i class="lhl"></i>':''}<i class="spec"></i>
  <i class="wv" style="left:6%;top:47%;width:70px"></i><i class="wv" style="left:34%;top:44%;width:90px"></i><i class="wv" style="left:76%;top:52%;width:60px"></i><i class="wv" style="left:70%;top:72%;width:90px"></i><i class="wv" style="left:46%;top:84%;width:70px"></i>
  <i class="pier"></i>
  <svg viewBox="0 0 100 100" preserveAspectRatio="none"><path d="M10 96 L36 50" stroke="#1a1c22" stroke-width="1.4" stroke-linecap="round"/>${line?`<path d="M36 50 Q${hooked?'52 52':'48 40'} ${parseFloat(bx)} ${parseFloat(by)}" fill="none" stroke="rgba(255,255,255,.9)" stroke-width=".35"/>`:''}</svg>
  ${hooked||bite?`<i class="shd" style="left:${bx};top:calc(${by} + 10px)"></i><i class="rg" style="left:${bx};top:${by};width:150px;height:150px;opacity:.35"></i><i class="rg" style="left:${bx};top:${by};width:95px;height:95px;opacity:.6"></i>`:''}
  ${line?`<i class="rg" style="left:${bx};top:${by};width:46px;height:46px"></i><i class="bob" style="left:${bx};top:${by}"></i>`:''}
  ${bite?'<div class="xdmsg tx">Oh! A bite!</div>':hooked?'<div class="xdmsg tx">A Pokémon\'s on the hook!</div>':s&&fDry()&&!line?'<div class="xdmsg tx">Face the water to fish.</div>':!s?'<div class="xdmsg tx">No fishing here. Try the water at Gateon Port, Agate, Phenac, the HQ Lab or Citadark Isle.</div>':''}</div>`;
 if(!on){el.innerHTML=`<div class="fi8">${memo('FISHING',`<div class="cmsg" style="color:#888">Fishing is off on Pokémon XG.</div>`)}</div>`;return}
 const mid=`<div class="mid"><div class="frame info"><div class="hd tx"><span class="lv" style="font-family:var(--f);font-size:22px;letter-spacing:1px">SPOT</span><span>${s?esc(s.name):'<span style="color:#888">No water here</span>'}</span></div>${scene}</div>
  <div class="rows">${(wait||bite)&&FCUR&&FCUR.need>1?row('HOOK',dots):row('WATER',s?s.w:'<span style="color:#888">NONE</span>')}${row('BITES',s?s.b:'<span style="color:#888">--</span>')}${row('FOUND',s?`${found(s)} <small>OF ${fishOf(s).length}</small>`:'<span style="color:#888">--</span>')}${row('HOOKED',FLS.total)}</div></div>`;
 const tip=wait?(FCUR&&FCUR.got?'<div class="cmsg tx">Keep it up! Wait for the next bite…</div>':'<div class="cmsg tx">Wait for a bite, then press <span class="hl">A</span> (or <span class="hl">REEL</span>) right away!</div>')
  :bite?'<div class="cmsg tx">Press <span class="hl">A</span> now!</div>'
  :FST==='sent'?`<div class="cmsg tx">${esc(FISHO&&FISHO.wait||'The battle starts in your game…')}<br><small>Stand still in the field for a moment.</small></div>`
  :FST==='kept'&&res?`<div class="cmsg tx ${res.ok?'':'no'}">${esc(res.msg)}</div>`
  :FST==='lost'?`<div class="cmsg tx no">${esc(FMSG)}</div>`:'';
 const memo2=FLOG||!s?memo('FISH LOG',(FST==='lost'?tip:'')+logList,'moves'):memo(hooked?'ON THE HOOK!':wait||bite?'FISHING':`FOUND HERE &nbsp;${found(s)}/${fishOf(s).length}`,tip+list(s),'moves');
 const btn=wait||bite?`<div class="dcb"><button class="r reel ${bite?'go':''}" data-fa="reel">REEL ● (A)</button><button data-fa="free">STOP</button></div>`
  :`<div class="dcb"><button class="r" data-fa="cast" ${s&&FST!=='sent'&&!fDry()?'':'disabled'}>CAST ▶</button><button data-fa="log" ${s?'':'disabled'}>${FLOG?'FOUND HERE':'FISH LOG'}</button></div>`;
 el.innerHTML=`<div class="fi8">${mid}${memo2}${btn}</div>`}
/* ---- 0.5.8: the Day Care (daycare.js; companion_daycare.txt asks the game) ---- */
let DC=null,DCN=0,DCSEND=false;
window.XDDaycare=o=>{if(!o)return;const k=JSON.stringify(o);if(k===JSON.stringify(DC))return;DC=o;const rb=document.querySelector('#rail [data-go="pd"]');if(rb)rb.classList.toggle('dot',!!(o.egg||(o.hatch||[]).some(e=>e.steps>=e.need)));/* an egg to take, or one ready to hatch */if(PAGES[cur]==='pd')daycare()};
/* 0.5.9.1: the yard's time of day, by this device's clock: morning, day, evening, night */
const dcTod=()=>{const h=new Date().getHours();return h>=5&&h<8?'tm':h>=8&&h<17?'td':h>=17&&h<20?'te':'tn'};
const dcYard=()=>`${dcTod()==='tn'?'<i class="stars"></i>':''}<i class="mesa"></i><i class="fence"></i><i class="patch"></i><i class="cac c1"></i><i class="cac c2"></i><i class="rk r1"></i><i class="rk r2"></i>`;
let DCTOD=dcTod();setInterval(()=>{const t=dcTod();if(t===DCTOD)return;DCTOD=t;if(PAGES[cur]==='pd'&&(MG==='home'||MG==='dc'))minigames()},60000);
function dcAsk(cmd){DCN=Date.now();try{window.XDNative&&XDNative.daycare&&XDNative.daycare(cmd+','+DCN)}catch(_){}daycare()}
function daycare(){if(MG!=='dc')return;const el=mgShell();
 if(!DC){el.innerHTML=`<div class="dc8"><div class="memo"><div class="tab tx">DAY CARE</div><div class="box tx" style="font:600 26px/1.5 var(--f);color:#888">${SET.daycare===false?'The Day Care is off (⚙ ▸ ENHANCED).':'Waiting for the game…'}</div></div></div>`;return}
 const nm=r=>r?(nameOf(r)||('No.'+r)):'';const P=DC.p||[];
 /* 0.5.9.1: Emerald's animated sprites when picked (⚙ ▸ MINIGAMES ▸ Day Care pictures) and the ROM gave them, else XD's own */
 const dcEm=r=>!!(GART&&GART.sprites)&&SET.dcpic!=='xd'&&emRow(r);
 const par=(m,side)=>m?`<div class="par" style="${side}:31%">${dcEm(m.row)?`<div class="spr2" style="width:120px;height:120px"><img src="gbaart/front/${m.row}.png" alt=""></div>`:bicon(m.row,false,FD+m.row+'_small.png')}<span>${esc(nm(m.row).toUpperCase())} <span style="color:#ffd84a">Lv${m.lv}</span> ${m.sex===0?'<span class="bl">♂</span>':m.sex===1?'<span class="pk">♀</span>':''}</span></div>`:`<div class="par" style="${side}:31%;opacity:.6"><span style="width:84px;height:84px;border:3px dashed rgba(255,255,255,.5);border-radius:14px;display:block"></span><span>EMPTY</span></div>`;
 /* 0.5.9.1: the Day Care holds a new egg (DC.egg) until TAKE EGG; the hatchery (DC.hatch) keeps up to 6, each hatching as you walk */
 const eg=DC.egg,H=DC.hatch||[],MAXH=DC.hmax||6,ready=H.filter(e=>e.steps>=e.need).length,full=H.length>=MAXH;
 const slot=k=>{const e=H[k];if(!e)return `<div class="hs8 empty"><i></i><span>EMPTY</span></div>`;const r=e.steps>=e.need,pc=Math.min(100,e.steps/e.need*100);
  return `<div class="hs8 ${r?'rdy':''}"><div class="egg8s ${r?'ready':''}"></div><b class="tx">${r?'READY!':esc(nm(e.row).toUpperCase())}</b><div class="bar"><i style="width:${pc}%"></i></div><small>${r?'tap HATCH':(e.need-e.steps)+' steps'}</small></div>`};
 const along=P.length<2?'Leave two Pokémon here to see if they get along':DC.chance>=70?'Very well: an egg comes quite often':DC.chance>=50?'Pretty well: an egg every few hundred steps, now and then':DC.chance>=20?'Not very well: an egg only once in a while':'They don\'t get along: no eggs';
 const res=DC.res&&DCN&&DC.res.n===DCN?DC.res:null,busy=DCN&&!res;
 const sendable=data.party.map((m,i)=>({m,i})).filter(o=>!o.m.shadow&&o.m.name!=='EGG');
 el.innerHTML=`<div class="dc8"><div class="rmw" style="flex:1"><div class="rmh"><span class="lab8" style="background:linear-gradient(180deg,#5bbf6a,#1f7a3a)">DAY CARE</span><b class="tx">${P.length?P.map(m=>esc(nm(m.row))).join(' + '):'Nobody yet'}</b><span style="margin-left:auto;font:700 16px var(--f);color:#9aa3b8">${DC.walked|0} steps walked</span></div>
  <div class="yard ${dcTod()}">${dcYard()}${par(P[0],'left')}${par(P[1],'right')}${P.length===2&&DC.chance?'<div class="heart8">♥</div>':''}${eg?'<div class="egg8 ready"></div>':''}</div>
  <div class="kv8" style="margin-top:14px"><div class="k">GETTING ALONG</div><div class="v">${along}</div><div class="k">THE EGG</div><div class="v">${eg?(full?'The Day Care has an egg for you, but the hatchery is full: hatch one first.':'The Day Care has an egg for you! <b style="color:#ffd84a">TAKE EGG</b> puts it in the hatchery.'):'No egg yet: walk around with them here'}</div></div></div>
  ${res?`<div class="dcres ${res.ok?'':'no'}">${esc(res.msg)}</div>`:busy?`<div class="dcres">${esc(DC.wait||'Sending it to your game…')}</div>`:''}
  <div class="rmw hatch8"><div class="rmh"><span class="lab8" style="background:linear-gradient(180deg,#e0a43a,#a8621a)">HATCHERY</span><b class="tx">${H.length} of ${MAXH} eggs</b><span style="margin-left:auto;font:700 16px var(--f);color:#9aa3b8">${DC.warm?'<span style="color:#ff9a4a">Flame Body: twice as fast</span>':'they hatch as you walk'}</span></div>
   <div class="hrow8">${[0,1,2,3,4,5].slice(0,MAXH).map(slot).join('')}</div></div>
  <div class="dcb"><button class="r" data-dc="egg" ${eg&&!full?'':'disabled'}>TAKE EGG</button><button class="r" data-dc="hatch" ${ready?'':'disabled'}>HATCH${ready>1?' ×'+ready:''} ▶</button><button data-dc="take" ${P.length?'':'disabled'}>TAKE BACK</button><button data-dcsend="1" ${P.length<2?'':'disabled'}>${DCSEND?'CLOSE ▴':'SEND ONE…'}</button></div>
  ${DCSEND?`<div class="rmw" style="padding:14px"><div class="rmh" style="margin-bottom:10px"><span class="lab8" style="background:linear-gradient(180deg,#3d7fd6,#1d4a8c)">SEND FROM YOUR PARTY</span></div><div class="dcs">${data.party.map((m,i)=>`<button data-dc="send ${i}" ${!m.shadow&&m.name!=='EGG'&&data.party.length>1?'':'disabled'}><span class="f">${bicon(m.row,m.shiny,m.pic)||pic(m)}</span>${esc(m.name)}<small>Lv${m.level}</small></button>`).join('')}</div><div style="font:600 15px var(--f);color:#9aa3b8;margin-top:8px">Shadow Pokémon and eggs can't stay. Keep at least one Pokémon with you.</div></div>`:''}</div>`}
/* ---- 0.6.0: the MINIGAMES home, ORRE WALKER and CONTESTS ----
   gbaart.js (written by the app when the player picks their Emerald ROM in ⚙ ▸ DATA) says whether the Emerald sprites and
   the contest data (contestdata.js) are there; CONTESTS stay locked without them, and Orre Walker falls back to XD's own box
   icons. steppal.js / contest.js come from the game (stream_overlay.cpp). */
let GART=null,CD=null,PAL=null,PALN=0,PALPICK=false,PALWALK=0,PALWT=0,CONG=null;
const CATS=['COOL','BEAUTY','CUTE','SMART','TOUGH'],CATC=['#e8483c','#3d8fe0','#f07ab0','#4bb85a','#e8b23c'],RANKS=['NORMAL','SUPER','HYPER','MASTER'];
const PALITEMS={2:'Ultra Ball',3:'Great Ball',4:'Poké Ball',13:'Potion',14:'Antidote',15:'Burn Heal',17:'Awakening',18:'Parlyz Heal',22:'Super Potion',68:'Rare Candy',69:'PP Up',103:'TinyMushroom',106:'Pearl',108:'Stardust',109:'Star Piece',110:'Nugget',138:'Leppa Berry',139:'Oran Berry',141:'Lum Berry',142:'Sitrus Berry'};
window.XDGbaArt=o=>{if(!o)return;const was=GART&&GART.t;GART=o;if(o.contest&&o.t!==was)load('contestdata.js','cdf');if(o.fx&&o.t!==was)load('contestfx.js','cfxf');if(PAGES[cur]==='pd')minigames();if(PAGES[cur]==='p5')settings()};
/* 0.5.9: each move's animation from the player's Emerald (how long it runs, in frames, sets the appeal's pace) */
let CFX=null;window.XDContestFx=o=>{if(o)CFX=o};
/* the contest's pace: Emerald's (each Pokémon comes on, its move plays for as long as it does in Emerald, then the hearts) or
   Fast (one quick step each, as before) */
let CONFAST=(()=>{try{return localStorage.getItem('xdconfast')==='1'}catch(e){return false}})();
window.XDContestData=o=>{if(!o||!o.moves)return;CD=o;if(PAGES[cur]==='pd'&&(MG==='con'||MG==='home')&&CON.phase==='lobby')minigames()};
const emRow=r=>r>0&&r<412&&!(r>=252&&r<=276);
const palEm=()=>!!(GART&&GART.sprites)&&SET.palpic!=='xd';
/* a Pokémon that moves: Emerald's front sprite (two frames) or XD's box icon (three frames) */
function mgSpr(row,sh,px,still){if(palEm()&&emRow(row))return `<div class="spr2 ${still?'still':''}" style="width:${px}px;height:${px}px"><img src="gbaart/front/${row}${sh?'s':''}.png" alt=""></div>`;
 return `<div class="spr3 ${still?'still':''}" style="width:${px}px;height:${px}px"><img src="${FD}${row}_icon${sh?'_shiny':''}.png" alt=""></div>`}
const conReady=()=>!!(GART&&GART.contest&&CD&&ED!=='xg');
const conLockWhy=()=>ED==='xg'?'Contests are off on Pokémon XG.':GART&&!GART.contest?(GART.note||'Your ROM isn\'t Pokémon Emerald.'):GART&&GART.contest&&!CD?'Reading the contest data…':ENT?'Pick your Emerald ROM again in ⚙ ▸ DATA to add contests.':'Pick one in ⚙ ▸ DATA ▸ GBA ROM.';

/* the home: four cards */
function mgHome(el){
 /* 0.5.9: a div, not a button: the Thor's WebView drew nothing inside a rounded, clipped <button> (the previews showed empty
    even standing still). role=button keeps it in the controller's highlight list. */
 const card=(k,pv,title,sub,lock)=>`<div class="mgc ${lock?'lock':''}" role="button" data-mg="${k}"><span class="pv">${pv}</span><span class="t2"><b>${title}</b><span>${sub}</span></span></div>`;
 const party=PAL&&PAL.party||[],pal=party.find(m=>m.pid===(PAL&&PAL.pid)),walker=pal||party.find(m=>!m.egg);
 const fishPv=`<span class="pvph" style="background-image:url(art/place_1FB9.png)"></span><i class="mbob"></i><em>5 SPOTS · 30 POKéMON</em>`;
 const lock=!conReady();
 /* 0.5.9: Emerald's own stage once the ROM's pictures are in (the crowd, the railing, the judge and the floor's colour, as on
    Hoenn TV); the drawn one before that */
 const rom=!!(GART&&GART.contest&&GART.stage);
 const conPv=`<span class="stg8 ${lock?'gray':''} ${rom?'rom':''}"><i class="cw"></i><i class="rl"></i><i class="fl" ${rom&&GART.floor?`style="background:${esc(GART.floor)}"`:''}></i>${rom?'<img class="jd8" src="gbaart/judge.png" alt="">':''}${['cl','cr'].map(c=>`<i class="cu8 ${c}" ${GART&&GART.contest?'style="background-image:url(gbaart/curtain.png)"':''}></i>`).join('')}</span>${lock?`<span class="lk"><svg width="40" height="40" viewBox="0 0 24 24"><rect x="5" y="11" width="14" height="10" rx="2" fill="#ffd84a"/><path d="M8 11V8a4 4 0 0 1 8 0v3" fill="none" stroke="#ffd84a" stroke-width="2.5"/></svg><b>NEEDS AN EMERALD ROM</b><small>${esc(conLockWhy())}</small></span>`:''}`;
 const wph=photoOf(PLACE||''),wpi=wkPhoto(wph);
 const palPv=`<span class="wk8 walk ${wph?'ph':''} ${wkGround()}">${wpi}<i class="wkh"></i><i class="wkg"></i><i class="wks"></i></span>${walker?`<span class="wkm">${mgSpr(walker.row,walker.sh,140)}</span>`:''}${pal?`<em class="r">${(PAL.steps|0).toLocaleString()} STEPS</em>`:''}`;
 const P=DC&&DC.p||[],dcPv=`<span class="yard ${dcTod()}">${dcYard()}</span>${P[0]?`<img class="f1" src="${FD}${P[0].row}_small.png" alt="">`:''}${P[1]?`<img class="f2" src="${FD}${P[1].row}_small.png" alt="">`:''}${DC&&DC.egg?'<i class="eg"></i>':''}${DC&&DC.egg?'<em>AN EGG FOR YOU!</em>':DC&&(DC.hatch||[]).length?`<em>${DC.hatch.length} IN THE HATCHERY</em>`:`<em>${P.length?P.length+' STAYING':'NOBODY HERE YET'}</em>`}`;
 el.innerHTML=`<div class="mgh"><div class="mghd"><span>PICK A MINIGAME</span><small>Played here while you're in the field</small></div><div class="mgg">
  ${card('fish',fishPv,'FISHING','Cast at the water in five places. Hook one and battle it in your game.')}
  ${card('con',conPv,'CONTESTS','Hoenn\'s contests, live on Hoenn TV. Win ribbons that go back to your GBA game.',lock)}
  ${card('pal',palPv,'ORRE WALKER',pal?`${esc(nameOf(pal.row)||'Your pal')} walks with you, finds items and grows closer.`:'Pick a Pokémon to walk with you. It finds items and grows closer.')}
  ${card('dc',dcPv,'DAY CARE','Leave two Pokémon. Eggs come as you walk, and hatch here.')}</div></div>`}

/* ---- ORRE WALKER ---- */
window.XDStepPal=o=>{if(!o)return;if(PAL&&o.pid&&o.pid===PAL.pid&&o.steps>PAL.steps){PALWALK=Date.now();clearTimeout(PALWT);PALWT=setTimeout(()=>{if(PAGES[cur]==='pd'&&MG==='pal')stepPal()},2600)}
 const k=JSON.stringify(o);if(k===JSON.stringify(PAL))return;PAL=o;if(PAGES[cur]==='pd'&&(MG==='pal'||MG==='home'))minigames()};
function palAsk(cmd){PALN=Date.now();try{window.XDNative&&XDNative.steppal&&XDNative.steppal(cmd+','+PALN)}catch(_){}stepPal()}
/* 0.5.9.1: the ground under your pal: Orre's sand under the place's picture (B of the two tried) */
const wkGround=()=>'gb';
const wkPhoto=ph=>ph?`<i class="wkp"><img src="${ph}" alt="" onerror="const w=this.closest('.wk8');w&&w.classList.remove('ph');this.parentNode.remove()"></i>`:'';
function stepPal(){if(MG!=='pal')return;const el=mgShell();const wph=photoOf(PLACE||''),wpi=wkPhoto(wph);
 if(!PAL){el.innerHTML=`<div class="fi8">${memo('ORRE WALKER','<div class="cmsg" style="color:#888">Waiting for the game…</div>')}</div>`;return}
 const party=(PAL.party||[]).filter(m=>!m.egg),mon=party.find(m=>m.pid===PAL.pid);
 const res=PAL.res&&PALN&&PAL.res.n===PALN?PAL.res:null,busy=PALN&&!res;
 const msg=res?`<div class="cmsg tx ${res.ok?'':'no'}">${esc(res.msg)}</div>`:busy?`<div class="cmsg tx">${esc(PAL.wait||'Sending it to your game…')}</div>`:'';
 const nick=m=>{const p=data.party.find(x=>x.row===m.row&&x.level===m.lv);return p&&p.name?p.name:(nameOf(m.row)||'No.'+m.row).toUpperCase()};
 if(!mon||PALPICK){
  el.innerHTML=`<div class="fi8">${memo(mon?'CHANGE YOUR PAL':'PICK A PAL',`<div class="cmsg tx">Your pal walks with you. Every 128 steps it grows a little closer to you, and every 500 steps it may find something.${mon?'<br><small>A new pal starts its steps from 0.</small>':''}</div>${msg}<div class="pal8">${party.map(m=>`<button data-pal="pick ${m.pid}" class="${m.pid===PAL.pid?'on':''}">${mgSpr(m.row,m.sh,110,true)}<b class="tx">${esc(nick(m))}</b><small>Lv${m.lv}</small></button>`).join('')||'<div class="cmsg" style="color:#888">No Pokémon in your party.</div>'}</div>`,'moves')}
   ${mon?'<div class="dcb"><button data-pal="back">◀ BACK</button></div>':''}</div>`;return}
 const walking=Date.now()-PALWALK<2500,fr=Math.min(255,mon.friend|0);
 const finds=PAL.finds||[];
 el.innerHTML=`<div class="fi8"><div class="mid"><div class="frame info"><div class="hd tx"><span class="lv">Lv${mon.lv}</span><span>${esc(nick(mon))}</span></div>
  <div class="wk8 ${walking?'walk':''} ${wph?'ph':''} ${wkGround()}" style="flex:1;margin:14px;border-radius:12px">${wpi}<i class="wkh"></i><i class="wkg"></i><i class="wks"></i><span class="wkm">${mgSpr(mon.row,mon.sh,200,!walking)}</span>${walking?'':'<span class="wkz tx">Walk in the game and your pal walks too</span>'}</div></div>
  <div class="rows">${row('STEPS',`${(PAL.steps|0).toLocaleString()} <small>TOGETHER</small>`)}${row('CLOSER',`<div class="xp"><i style="width:${fr/255*100}%"></i></div>`)}${row('NEXT FIND',`${PAL.next|0} <small>STEPS</small>`)}${row('PICTURE',palEm()?'EMERALD':'XD ICON')}</div></div>
  ${memo(`FOUND &nbsp;${finds.length}/3`,`${msg}${finds.length?`<div class="fnd8">${finds.map(i=>`<span class="tx">${esc(PALITEMS[i]||('Item '+i))}</span>`).join('')}</div>`:'<div class="cmsg" style="color:#888">Nothing yet. Keep walking!</div>'}`,'moves')}
  <div class="dcb"><button class="r" data-pal="collect" ${finds.length&&!busy?'':'disabled'}>COLLECT ▶</button><button data-pal="change">CHANGE PAL</button><button data-pal="stop">REST</button></div></div>`}

/* ---- CONTESTS ----
   The rules follow the GBA games' contests, simplified: four Pokémon, five appeal rounds. A move's appeal (hearts), its jam
   and its kind of effect come from the ROM's contest tables. A move of the contest's category excites the crowd (five
   lamps: +6 hearts); the two categories opposite it cool them down. A combo (a move that follows its partner) doubles the
   appeal; the same move twice running bores the judge (except moves made to be repeated). The Pokémon's condition for the
   category (from Pokéblocks on the GBA) counts in the first judging. The rivals are made up for each contest. */
let CON={phase:'lobby',sel:-1,cat:0,rank:-1};
window.XDContest=o=>{if(!o)return;const was=JSON.stringify(CONG);CONG=o;
 if(CON.phase==='wait'){if(o.live&&o.pid===CON.pid){conStart();return}if(o.res&&o.res.n===CON.n&&!o.res.ok){CON.phase='lobby';CON.msg=o.res.msg}}
 if(CON.phase==='finish'&&o.res&&o.res.n===CON.n&&!o.live){CON.phase='lobby';CON.msg=o.res.msg}
 /* the game let go of the contest without us (its own way out, or it restarted): take the TV away and say so */
 if((CON.phase==='live'||CON.phase==='done')&&!o.live){CON.phase='lobby';CON.busy=false;CON.msg='The contest stopped in your game (no ribbon).';tv(null)}
 /* the TV never stays up without a contest in the game (also after this page was reloaded mid-contest) */
 if(!o.live&&(CON.tvOn||CON.wasLive)&&CON.phase!=='live'&&CON.phase!=='done')tv(null);
 /* first word from the game after this page (re)started: a contest it still holds, or a begin still waiting for the field,
    belongs to the page that was here before and nobody runs it now, so it is let go (the game goes on, no ribbon) */
 if(!CON.seen){CON.seen=true;if((o.live||o.wait)&&CON.phase==='lobby'){conAsk('cancel');tv(null)}}
 CON.wasLive=!!o.live;
 if(JSON.stringify(o)!==was&&PAGES[cur]==='pd'&&MG==='con'&&CON.phase!=='live')contests()};
/* a contest's timed steps: dropped once that contest is over (stopped with the buttons or STOP, or finished), so a
   round still on its way can't put the TV back on the top screen after the game has gone on */
function conLater(f,ms){const run=CON.run;setTimeout(()=>{if(CON.run===run&&CON.phase==='live')f()},ms)}
function conAsk(cmd){CON.n=Date.now();try{window.XDNative&&XDNative.contest&&XDNative.contest(cmd+','+CON.n)}catch(_){}}
/* 0.5.9: an appeal's cry, played by the game (its own cries; the game's music waits while a contest is on) */
function conCry(row){try{row&&window.XDNative&&XDNative.cry&&XDNative.cry(String(row|0))}catch(_){}}
function tv(s){CON.tvOn=!!s;try{window.XDNative&&XDNative.tv&&XDNative.tv(s?JSON.stringify(s):'off')}catch(_){}}
const cmv=id=>CD&&CD.moves[id]||null,cef=e=>CD&&CD.eff[e]||[0,1,0,''];
const RIVALS=[['LASS','EMMA'],['SCHOOL KID','TED'],['POKéFAN','MARIA'],['BEAUTY','ALEXA'],['COOLTRAINER','JUAN'],['BUG MANIAC','DEV'],['GENTLEMAN','HUGH'],['TUBER','CHIP'],['ARTIST','LEMMY'],['PARASOL LADY','RITA'],['GUITARIST','KAI'],['TRIATHLETE','ISA']];
const RIVALMON=[38,35,25,59,131,196,124,121,184,148,40,125,126,112,214,181,229,232,241,36,3,6,9,65,94,130,143,149,157,160,197,212,248,227,186,199];
function conLobby(el){
 const party=CONG&&CONG.party||[];
 if(CONG&&CONG.live){el.innerHTML=`<div class="fi8">${memo('CONTEST',`<div class="cmsg tx">A contest is holding your game still.<br><small>Stop it here and the game goes on (no ribbon).</small></div>`)}<div class="dcb"><button class="r" data-con="stop">STOP THE CONTEST</button></div></div>`;return}
 if(CON.sel<0||!party.some(m=>m.pid===CON.sel)){const f=party.find(m=>!m.egg&&!m.shadow);CON.sel=f?f.pid:-1}
 const mon=party.find(m=>m.pid===CON.sel),have=mon?mon.rib[CON.cat]|0:0;
 if(CON.rank<0||CON.rank>have)CON.rank=Math.min(have,3);
 const won=mon&&have>CON.rank,open=mon&&CON.rank<=have&&!won;
 const bars=mon?CATS.map((c,i)=>`<div class="cnd"><span style="color:${CATC[i]}">${c}</span><i><b style="width:${Math.min(100,(mon.cond[i]|0)/255*100)}%;background:${CATC[i]}"></b></i><em>${mon.cond[i]|0}</em></div>`).join(''):'';
 const ribs=mon?CATS.map((c,i)=>{const n=mon.rib[i]|0;return n?`<img src="gbaart/ribbon_${1+i*4+n-1}.png" alt="${c} ${RANKS[n-1]}" title="${c} ${RANKS[n-1]}">`:''}).join(''):'';
 const wait=CON.phase==='wait';
 el.innerHTML=`<div class="fi8 con8">
  <div class="cpk">${party.map(m=>`<button data-csel="${m.pid}" class="${m.pid===CON.sel?'on':''}" ${m.egg||m.shadow?'disabled':''}>${mgSpr(m.row,m.sh,84,true)}<small>${m.egg?'EGG':m.shadow?'SHADOW':'Lv'+m.lv}</small></button>`).join('')}</div>
  <div class="ccat">${CATS.map((c,i)=>`<button data-ccat="${i}" class="${i===CON.cat?'on':''}" style="--c:${CATC[i]}">${c}</button>`).join('')}</div>
  <div class="crank">${RANKS.map((r,i)=>{const ok=mon&&i<=have;return `<button data-crank="${i}" class="${i===CON.rank?'on':''}" ${ok?'':'disabled'}>${ok?'':'🔒 '}${r}${mon&&have>i?' ✓':''}</button>`}).join('')}</div>
  <div class="crank cspd"><button data-cspd="0" class="${CONFAST?'':'on'}">EMERALD PACE</button><button data-cspd="1" class="${CONFAST?'on':''}">FAST</button></div>
  ${memo(mon?esc((nameOf(mon.row)||'No.'+mon.row).toUpperCase()):'CONTEST',`${mon?`<div class="cnds">${bars}</div><div class="ribs">${ribs||'<span style="color:#888">No contest ribbons yet</span>'}</div>`:'<div class="cmsg" style="color:#888">No Pokémon can enter (eggs and Shadow Pokémon can\'t).</div>'}
   ${CON.msg?`<div class="cmsg tx">${esc(CON.msg)}</div>`:''}${wait?`<div class="cmsg tx">${esc(CONG&&CONG.wait||'Asking your game…')}</div>`:''}
   <div class="cmsg tx" style="font-size:19px;color:#a9a9b2">${won?'It already won this ribbon. Try the next rank.':CON.rank>0?`Open because it won the ${RANKS[CON.rank-1]} rank.`:'Win Normal rank to open Super, and so on.'} Your game holds still while the contest is on the top screen.</div>`,'moves')}
  <div class="dcb"><button class="r" data-con="enter" ${mon&&open&&!wait&&CONG&&CONG.on?'':'disabled'}>ENTER ▶</button>${wait?'<button data-con="unwait">CANCEL</button>':''}</div></div>`}
function conEnter(){const party=CONG&&CONG.party||[],mon=party.find(m=>m.pid===CON.sel);if(!mon||!CD)return;
 CON.phase='wait';CON.pid=mon.pid;CON.msg='';CON.mon=mon;conAsk('begin '+mon.pid);contests()}
function rivalMoves(cat){const all=[];for(let i=1;i<CD.moves.length&&i<355;i++){const m=CD.moves[i];if(m&&m[4]&&cef(m[1])[1]>=1)all.push(i)}
 const mine=all.filter(i=>CD.moves[i][0]===cat),pick=a=>a[Math.random()*a.length|0],out=new Set();
 while(out.size<2&&mine.length)out.add(pick(mine));while(out.size<4)out.add(pick(all));return [...out]}
function conStart(){const m=CON.mon,c=CON.cat,r=CON.rank;
 const nick=(data.party.find(x=>x.row===m.row&&x.level===m.lv)||{}).name||(nameOf(m.row)||'No.'+m.row).toUpperCase();
 const r1=x=>Math.round((x.cond[c]|0)*.5+((x.cond[(c+1)%5]|0)+(x.cond[(c+4)%5]|0))*.25+(x.sheen|0)*.1);
 const ent=[{me:1,name:nick,trainer:'YOU',row:m.row,sh:m.sh,moves:m.moves.filter(Boolean),hearts:0,r1:r1(m),last:0}];
 const used=new Set([m.row]),rv=[...RIVALS].sort(()=>Math.random()-.5);
 for(let k=0;k<3;k++){let row;do row=RIVALMON[Math.random()*RIVALMON.length|0];while(used.has(row));used.add(row);
  const base=[8,30,55,85][r]+(Math.random()*14|0);
  ent.push({name:(nameOf(row)||'No.'+row).toUpperCase(),trainer:rv[k].join(' '),row,sh:Math.random()<1/64,moves:rivalMoves(c),hearts:0,r1:base,last:0})}
 Object.assign(CON,{run:(CON.run|0)+1,phase:'live',ent,round:0,crowd:0,order:[0,1,2,3].sort(()=>Math.random()-.5),busy:true,log:''});
 conShow({phase:'intro',msg:'',now:-1});contests();
 conLater(()=>{CON.round=1;CON.busy=false;conShow({phase:'appeal',msg:`Round 1! ${ent[CON.order[0]].name} is up first.`,now:-1});contests()},3200)}
function conShow(x){if(CON.phase!=='live'&&CON.phase!=='done')return;CON.tv=Object.assign({vol:CONG&&CONG.vol!=null?CONG.vol:100,floor:GART&&GART.floor||'',cat:CON.cat,rank:CON.rank,round:CON.round,of:5,crowd:CON.crowd,ent:CON.ent.map(e=>({name:e.name,trainer:e.trainer,row:e.row,sh:e.sh,hearts:e.hearts,me:e.me,out:e.out}))},x);tv(CON.tv)}
/* the move a rival picks: what looks best, with some luck (less luck at higher ranks) */
function aiPick(e){let best=0,bs=-1e9;for(const id of e.moves){const d=cmv(id);if(!d)continue;const ef=cef(d[1]);let s=ef[1]+(d[0]===CON.cat?1.5:0)+ef[2]*.5;
  const p=e.last&&cmv(e.last);if(p&&p[2]&&d[3].includes(p[2]))s+=ef[1];if(e.last===id&&d[1]!==3)s-=10;s+=Math.random()*[5,3.5,2,1][CON.rank];if(s>bs){bs=s;best=id}}return best||e.moves[0]}
function conTurn(myMove){if(CON.busy)return;CON.busy=true;const order=CON.order,ent=CON.ent,app=[0,0,0,0],prot=[0,0,0,0],ev=[];
 for(let k=0;k<4;k++){const i=order[k],e=ent[i];
  if(e.out){ev.push({i,msg:`${e.name} can't appeal any more.`,add:null});continue}
  const mv=i===0?myMove:aiPick(e),d0=cmv(mv),d=d0||[-1,0,0,[],''],ef=d0?cef(d[1]):[0,1,0,''],notes=[];
  let h=ef[1];
  if(e.last===mv&&d[1]!==3){h=0;notes.push('The judge looked bored…')}
  const p=e.last&&cmv(e.last);if(h&&p&&p[2]&&d[3].includes(p[2])){h*=2;notes.push('A combo! It went over great.')}
  const off=d[0]<0?-1:(d[0]-CON.cat+5)%5;
  if(off===0){CON.crowd++;if(CON.crowd>=5){h+=6;CON.crowd=0;notes.push('The crowd went wild!')}}
  else if(off===2||off===3){CON.crowd=Math.max(0,CON.crowd-1);notes.push('The crowd lost interest.')}
  if(ef[0]===1)prot[i]=1;
  if(ef[0]===2&&k>0&&ef[2]){const j=order[k-1];if(!ent[j].out){if(prot[j])notes.push(`${ent[j].name} wasn't startled.`);else{app[j]-=ef[2];notes.push(`It startled ${ent[j].name}!`)}}}
  if((ef[0]===3||ef[0]===4)&&k>0&&ef[2]){let n=0;for(let q=0;q<k;q++){const j=order[q];if(!ent[j].out&&!prot[j]){app[j]-=ef[2];n++}}if(n)notes.push('It startled the others!')}
  app[i]+=h;e.last=mv;if(d[1]===2)e.outNext=1;
  ev.push({i,mv,msg:`${e.name}'s ${d[4]||'move'}!`,add:h,note:notes.join(' ')})}
 let t=0,step=1700;const fast=CONFAST;
 const hearts=(x,n)=>{const e=ent[x.i];if(x.add!=null)e.hearts=Math.max(0,e.hearts+x.add);return{phase:'appeal',now:x.i,msg:x.msg,note:x.note,add:x.add,key:CON.round+'.'+n}};
 ev.forEach((x,n)=>{const k=CON.round+'.'+n;
  if(fast){conLater(()=>{if(x.mv)conCry(ent[x.i].row);conShow(Object.assign(hearts(x,n),x.mv?{mv:x.mv,fxk:k,fast:1}:{}));contests()},t);t+=step;return}
  /* Emerald's pace: on it comes (0.7 s), the move with its cry for as long as its animation runs, then the hearts (1.5 s) */
  if(!x.mv){conLater(()=>{conShow(hearts(x,n));contests()},t);t+=1400;return}
  const fx=CFX&&CFX[x.mv],run=Math.max(600,Math.min(4000,(fx?fx[0]:48)*1000/60));
  conLater(()=>{conShow({phase:'appeal',now:x.i,msg:x.msg})},t);
  conLater(()=>{conCry(ent[x.i].row);conShow({phase:'appeal',now:x.i,msg:x.msg,mv:x.mv,fxk:k})},t+700);
  conLater(()=>{conShow(hearts(x,n));contests()},t+700+run);
  t+=700+run+1500});
 t-=step;
 conLater(()=>{for(let i=0;i<4;i++){const e=ent[i];const jam=Math.min(0,app[i]-0);/* the jams already counted as they happened */
   if(e.outNext){e.out=1;e.outNext=0}}
  // the jams: taken off after the round (the hearts shown above were the appeals)
  for(let i=0;i<4;i++){let j=0;for(const x of ev)if(x.i===i&&x.add!=null)j+=x.add;const lost=j-app[i];if(lost>0)ent[i].hearts=Math.max(0,ent[i].hearts-lost)}
  CON.order=[0,1,2,3].sort((a,b)=>app[b]-app[a]||Math.random()-.5);
  if(CON.round>=5){conResults();return}
  CON.round++;CON.busy=false;conShow({phase:'appeal',now:-1,msg:`Round ${CON.round}! ${ent[CON.order[0]].name} goes first.`});contests()},t+step)}
function conResults(){const ent=CON.ent,tot=ent.map(e=>e.r1+e.hearts*10);
 const order=[0,1,2,3].sort((a,b)=>tot[b]-tot[a]||Math.random()-.5),places=order.map((i,k)=>({i,place:k+1,total:tot[i]}));
 const mine=places.find(p=>p.i===0).place;CON.places=places;CON.place=mine;CON.phase='done';CON.busy=false;
 conShow({phase:'results',now:-1,places,ribbon:mine===1?1+CON.cat*4+CON.rank:null,msg:mine===1?`${ent[0].name} won the ${CATS[CON.cat]} ${RANKS[CON.rank]} RANK ribbon!`:`${ent[0].name} came in ${['','1st','2nd','3rd','4th'][mine]}.`});contests()}
function conFinish(stop){if(stop)conAsk('cancel');else conAsk(`end ${CON.pid} ${CON.cat} ${CON.rank} ${CON.place}`);CON.phase=stop?'lobby':'finish';CON.msg=stop?'The contest stopped.':'';tv(null);contests()}
function conLive(el){const me=CON.ent[0],moves=me.moves;
 const mvb=id=>{const d0=cmv(id),d=d0||[-1,0,0,[],'Move '+id],ef=d0?cef(d[1]):[0,1,0,''],p=me.last&&cmv(me.last),combo=p&&p[2]&&d[3].includes(p[2]),rep=me.last===id&&d[1]!==3;
  return `<button class="cmv" data-cmv="${id}" ${CON.busy||me.out?'disabled':''} style="--c:${CATC[d[0]]||'#888'}"><span class="ct">${CATS[d[0]]||'—'}</span><b class="tx">${esc(d[4]||'?')}</b><span class="hh">${'♥'.repeat(ef[1])}${ef[2]?`<i>${'♥'.repeat(ef[2])}</i>`:''}</span><small class="tx">${esc(combo?'Combo ready! ':'')}${esc(rep?'Used last turn: the judge will be bored. ':'')}${esc(ef[3]||'')}</small></button>`};
 const done=CON.phase==='done';
 el.innerHTML=`<div class="fi8 con8"><div class="clh"><span class="lab8" style="background:${CATC[CON.cat]}">${CATS[CON.cat]} · ${RANKS[CON.rank]}</span><b class="tx">${done?'RESULTS':CON.round?`ROUND ${CON.round} OF 5`:'GET READY'}</b><span class="lmp">${[0,1,2,3,4].map(i=>`<i class="${i<CON.crowd?'on':''}"></i>`).join('')}</span></div>
  <div class="cst">${(done?CON.places.map(p=>p.i):[0,1,2,3]).map((i,k)=>{const e=CON.ent[i];return `<div class="${e.me?'me':''}">${done?`<b>${k+1}</b>`:''}${mgSpr(e.row,e.sh,56,true)}<span class="tx">${esc(e.name)}</span><em>♥ ${e.hearts}</em></div>`}).join('')}</div>
  ${done?memo(CON.place===1?'YOU WON!':'RESULTS',`<div class="cmsg tx">${CON.place===1?`${esc(me.name)} won the <span class="hl">${CATS[CON.cat]} ${RANKS[CON.rank]}</span> ribbon!<br><img class="rb8" src="gbaart/ribbon_${1+CON.cat*4+CON.rank}.png" alt="">`:`${esc(me.name)} came in ${['','1st','2nd','3rd','4th'][CON.place]}. Practice your combos and try again!`}</div><div class="cmsg" style="font-size:19px;color:#a9a9b2">${CON.place===1?'FINISH gives the ribbon and lets your game go on. Save in the game to keep it.':'FINISH lets your game go on.'}</div>`,'moves')
   :`<div class="cmvs">${moves.map(mvb).join('')}</div>`}
  <div class="dcb">${done?'<button class="r" data-con="finish">FINISH ▶</button>':''}<button data-con="quit">STOP</button></div></div>`}
function contests(){if(MG!=='con')return;const el=mgShell();
 if(!conReady()){el.innerHTML=`<div class="fi8">${memo('CONTESTS',`<div class="cmsg tx">🔒 Contests need your own Pokémon Emerald ROM.<br><small>${esc(conLockWhy())} It is read once for the contest data and pictures, and not kept.</small></div>`)}<div class="dcb"><button class="r" data-con="rom">CHOOSE ROM</button></div></div>`;return}
 if(CON.phase==='live'||CON.phase==='done')conLive(el);else conLobby(el)}
const fBusy=()=>FST==='sent';
$('mgbk').onclick=()=>{fStop();MG=SUB.mg='home';subSave();minigames()};
$('pd').onclick=e=>{const m=e.target.closest('[data-mg]');if(m){if(MG!==m.dataset.mg){fStop();MG=SUB.mg=m.dataset.mg;subSave();minigames()}return}
 const f=e.target.closest('[data-fa]');if(f){if(f.disabled)return;const a=f.dataset.fa;
  if(a==='cast'){if(fBusy())return;FLOG=false;fCast()}
  else if(a==='free'){fStop();FST='idle';FCUR=null;fishing()}
  else if(a==='log'){if(FST==='kept'||FST==='lost')FST='idle';FLOG=!FLOG;fishing()}
  return}
 const b=e.target.closest('[data-dc]');if(b&&!b.disabled){DCSEND=false;dcAsk(b.dataset.dc);return}if(e.target.closest('[data-dcsend]')){DCSEND=!DCSEND;daycare();return}
 const pl=e.target.closest('[data-pal]');if(pl&&!pl.disabled){const a=pl.dataset.pal;if(a==='change'){PALPICK=true;stepPal()}else if(a==='back'){PALPICK=false;stepPal()}else{if(a.startsWith('pick'))PALPICK=false;palAsk(a)}return}
 const cs=e.target.closest('[data-csel]');if(cs&&!cs.disabled){CON.sel=+cs.dataset.csel;CON.rank=-1;CON.msg='';contests();return}
 const cc=e.target.closest('[data-ccat]');if(cc){CON.cat=+cc.dataset.ccat;CON.rank=-1;CON.msg='';contests();return}
 const cpd=e.target.closest('[data-cspd]');if(cpd){CONFAST=cpd.dataset.cspd==='1';try{localStorage.setItem('xdconfast',CONFAST?'1':'0')}catch(_){}contests();return}
 const cr=e.target.closest('[data-crank]');if(cr&&!cr.disabled){CON.rank=+cr.dataset.crank;contests();return}
 const cm=e.target.closest('[data-cmv]');if(cm&&!cm.disabled){conTurn(+cm.dataset.cmv);contests();return}
 const co=e.target.closest('[data-con]');if(co&&!co.disabled){const a=co.dataset.con;
  if(a==='enter')conEnter();else if(a==='rom'){try{XDNative.gba('rom')}catch(_){}}else if(a==='unwait'){conAsk('cancel');CON.phase='lobby';contests()}
  else if(a==='finish')conFinish(false);else if(a==='quit'){if(Date.now()-(CON.qt||0)>4000){CON.qt=Date.now();toast2('Tap STOP again to stop the contest (no ribbon).',4000);return}conFinish(true)}else if(a==='stop'){conAsk('cancel');tv(null);CON.phase='lobby';contests()}
  return}};
$('pd').addEventListener('pointerdown',e=>{if(!e.target.closest('[data-fa="reel"]'))return;e.preventDefault();fReel()});
document.addEventListener('visibilitychange',()=>{if(document.hidden&&['wait','bite'].includes(FST)){fStop();if(PAGES[cur]==='pd'&&MG==='fish')fishing()}});
/* the tip bar: tips, and every third turn the achievements you are close to */
