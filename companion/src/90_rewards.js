function storyNext(){const st=STORY&&STORY.steps||[],done=st.filter(x=>x[0]).length;return {st,done,n:st.length||14,nx:st.find(x=>!x[0])}}
/* GBA game in the slot (slot.js): today's two guests at each Poke Spot, from the game whose ROM was picked */
/* 0.5.0: rumors (a legendary at a Poké Spot, told by Duking's P★DA mail) and Mystery Gifts (rewards.js; companion_gift.txt asks the game) */
let REW=null,GIFTN=0,GIFTID='';
const RUMOR={
 regirock:{name:'REGIROCK',where:'Rock Poké Spot',hint:'After the Cipher Key Lair, with a Wailord and a Relicanth of your own in your party',tip:'Strange markings have appeared among the rocks at the Rock Poké Spot! Something ancient may be nearby!',
  mail:'My friend, I\u2019ve stumbled across something quite extraordinary! Strange dotted markings have appeared among the rocks at the Rock Poké Spot! They look almost like some sort of ancient message! I\u2019ve been trying to make sense of them, but I reckon there\u2019s something buried deeper than anyone realizes! Take a good look around, mate. You might just uncover something marvelous!'},
 regice:{name:'REGICE',where:'Cave Poké Spot',hint:'After the Cipher Key Lair, with a Wailord and a Relicanth of your own in your party',tip:'An icy chill has settled over the Cave Poké Spot! There\u2019s something awfully cold hiding inside!',
  mail:'Hey, my friend! I\u2019ve heard something mighty unusual about the Cave Poké Spot! Apparently, the temperature has dropped terribly, and folks are reporting an icy presence deeper inside the cave! Now, that\u2019s a curious thing in a place like Orre! Could there be an ancient Ice-type Pokémon hiding in there? I\u2019d certainly like to find out! Have a look around, mate, and bring plenty of Poké Balls!'},
 registeel:{name:'REGISTEEL',where:'Cipher Key Lair',hint:'After the Cipher Key Lair, with a Wailord and a Relicanth of your own in your party',tip:'Strange metallic noises have been heard deep inside the Cipher Key Lair! Something heavy is moving around!',
  mail:'All right, my friend! I\u2019ve got another curious report for you! There\u2019s been some strange metallic clanging coming from the Cipher Key Lair! Folks say it sounds like something enormous shifting about deep inside! Now, considering the strange markings we\u2019ve been finding, I wonder if this could be connected! You should investigate, mate. I have a feeling we\u2019re getting closer to something extraordinary!'},
 latias:{name:'LATIAS',where:'Phenac City',hint:'After the story, once three ancient Pokémon are caught',tip:'A mysterious red Pokémon has been spotted around Phenac City! It\u2019s quick as a flash!',
  mail:'Hey there, my friend! There\u2019s something rather special happening around Phenac City! A few folks have reported seeing a little red Pokémon darting about, moving so quickly that nobody can get a proper look! Now, that sounds like a fascinating Pokémon to me! I reckon there\u2019s more to this than meets the eye. Have a wander around Phenac, mate, and see if you can spot it!'},
 latios:{name:'LATIOS',where:'Phenac City',hint:'After the story, once three ancient Pokémon are caught',tip:'Another mysterious Pokémon has appeared around Phenac City! This one\u2019s blue, and just as speedy!',
  mail:'All right, my friend! Remember that unusual red Pokémon folks were spotting around Phenac? Well, there\u2019s more! Now people are reporting a blue Pokémon darting around the very same place! Can you believe it? I wonder if the two are related! You\u2019d better head back to Phenac and have another look around, mate. Something tells me there\u2019s quite a pair of discoveries waiting for us!'},
 groudon:{name:'GROUDON',where:'By Kaminko\u2019s house',hint:'Catch a certain swift red Pokémon first',tip:'The ground\u2019s been shaking out by Kaminko\u2019s house! Something BIG must be going on!',
  mail:'All right, my friend! I\u2019ve got quite a discovery for you! The ground around Kaminko\u2019s house keeps rumbling, and it\u2019s hotter than ever out there! One young fellow swears he spotted something enormous and red as lava snoozing right out back! Now, I don\u2019t know about you, but that\u2019s not something you see every day! Just bring along your best Poké Balls!'},
 kyogre:{name:'KYOGRE',where:'Gateon Port',hint:'Catch a certain swift blue Pokémon first',tip:'There\u2019s a mighty storm brewing over Gateon Port! And it just won\u2019t go away!',
  mail:'Hey there, my friend! Something mighty strange is happening at Gateon Port! A storm keeps swirling around the place, and nowhere else! The water\u2019s risen right past the docks, and folks are saying they\u2019ve spotted an enormous blue shape moving beneath the surface! Now, isn\u2019t that something? Keep your eyes peeled! You won\u2019t want to miss this one!'},
 rayquaza:{name:'RAYQUAZA',where:'Realgam Tower',hint:'Catch the Pokémon of the land and of the sea',tip:'Something extraordinary has come crashing down from the sky onto Realgam Tower!',
  mail:'All right, my friend! You\u2019re going to love this one! Last night, something came falling right out of the sky and landed on Realgam Tower! Folks say it\u2019s green, longer than a whole train, and the entire tower\u2019s been humming ever since! I\u2019ve never seen anything like it, and I reckon this one\u2019s no ordinary Orre Pokémon! Bring your best Poké Balls along! What a discovery!'},
 hooh:{name:'HO-OH',where:'Agate Village',hint:'After the story, purify the three legendary birds',tip:'A beautiful rainbow appears over Agate Village every morning! Could it be a sign?',
  mail:'Hey, my friend! Have I got some wonderful news for you! Ever since those three Legendary Birds were set free, a rainbow has been appearing over Agate Village every single morning! And wouldn\u2019t you know it? Someone claims to have spotted a magnificent bird with seven different colors perched high above the village! Now, that\u2019s a sight I\u2019d love to see myself! You\u2019ve done so much for Pokémon already, so I\u2019d say you\u2019ve earned a closer look!'},
 entei:{name:'ENTEI',where:'Pyrite Town',hint:'Catch a certain rainbow-colored bird first',tip:'Something fiery has been spotted racing through Pyrite Town! The locals can hardly believe their eyes!',
  mail:'Hey there, my friend! Pyrite Town\u2019s got quite a story to tell! Several folks have reported seeing a blazing Pokémon racing through the streets! They say it moves like a bolt of fire and disappears before anyone can get close! Now, isn\u2019t that something? I\u2019d wager it\u2019s no ordinary Pokémon! Why don\u2019t you take a look around town, mate? Just be ready for a speedy encounter!'},
 raikou:{name:'RAIKOU',where:'Outskirt Stand',hint:'Catch a certain rainbow-colored bird first',tip:'A tremendous crack of thunder has been heard around Outskirt Stand! Something electric may be nearby!',
  mail:'All right, my friend! There\u2019s been some rather shocking news from Outskirt Stand! Travelers have been talking about strange flashes of lightning and a Pokémon moving faster than the eye can follow! Some reckon they\u2019ve heard thunder even when the skies are clear! Now, that\u2019s worth investigating! Have a good look around the place, mate. You might find something truly electrifying!'},
 suicune:{name:'SUICUNE',where:'Oasis Poké Spot',hint:'Catch a certain rainbow-colored bird first',tip:'The water at the Oasis Poké Spot has turned crystal clear overnight! Something wonderful may have passed through!',
  mail:'All right, my friend! You\u2019ll never guess what\u2019s happened at the Oasis Poké Spot! The water\u2019s turned so clear overnight that you can see right through to the bottom! I\u2019ve never known anything like it! Some folks reckon a very special Pokémon must have passed through there. Now, wouldn\u2019t that be something? Put out some Poké Snacks and take a good look around, mate. There may be more to see than you think!'},
 mewtwo:{name:'MEWTWO',where:'Cipher Lab',hint:'Catch three legendary beasts and purify Lugia',tip:'Something incredibly powerful is lurking inside the Cipher Lab! Even the atmosphere feels different!',
  mail:'Hey there, my friend! I\u2019ve received a rather unsettling report from the Cipher Lab! Apparently, there\u2019s something inside that\u2019s giving everyone the creeps! Folks say the air feels heavy, and that whatever\u2019s hiding in there has an incredible presence! Now, I\u2019ve never been one to shy away from a Pokémon discovery, but I\u2019d certainly take care going in! Bring your best Poké Balls, mate. You may need them!'},
 deoxys:{name:'DEOXYS',where:'Citadark Isle',hint:'Catch every other legendary',tip:'Something strange has been detected on Citadark Isle! A mysterious energy unlike anything Orre has ever seen!',
  mail:'All right, my friend! I\u2019ve saved a particularly strange discovery for you! There\u2019s been word of an unusual energy coming from Citadark Isle, and nobody seems to know what to make of it! Some reckon it might be connected to something that came from beyond our world! Now, that\u2019s a discovery worth investigating! Head over there, mate, and see what\u2019s waiting. I have a feeling this one\u2019s going to be extraordinary!'}};
const GIFT={
 jirachi:{name:'JIRACHI',col:'',types:[['STEEL','#8c8ca8'],['PSYCHIC','#e0407a']],kind:'Wish Pokémon',why:'Win all 100 Mt. Battle battles in one run, after the story'},
 mew:{name:'MEW',col:'pink',types:[['PSYCHIC','#e0407a']],kind:'New Species Pokémon',why:'Catch every Pokémon that Pokémon XD gives'},
 celebi:{name:'CELEBI',col:'green',types:[['PSYCHIC','#e0407a'],['GRASS','#4caf50']],kind:'Time Travel Pokémon',why:'Purify every Shadow Pokémon'},
 wailmer:{name:'WAILMER',col:'',types:[['WATER','#4a8fe0']],kind:'Ball Whale Pokémon',why:'Visit Gateon Port, then receive it there'}};
const GIFTACH={mtb:'jirachi',xddex:'mew',pur83:'celebi'};
const MREAD=(()=>{try{return JSON.parse(localStorage.getItem(K('xdmail'))||'{}')}catch(e){return{}}})();
const mails=()=>REW&&REW.on?(REW.rumors||[]).filter(r=>r.live||(r.caught&&MREAD[r.id])):[];
const unread=()=>mails().filter(r=>r.live&&!MREAD[r.id]).length;
const giftReady=()=>REW&&REW.on?(REW.gifts||[]).filter(g=>g.ready&&!g.got):[];
const giftOf=id=>REW&&REW.gifts?REW.gifts.find(g=>g.id===id):null;
function mailUpdate(){const b=$('mailb');if(!b)return;b.classList.toggle('off',cur!==0||!mails().length);const n=unread();$('mailn').textContent=n||'';$('mailn').style.display=n?'':'none'}
window.XDRewards=o=>{if(!o)return;const k=JSON.stringify(o);if(k===JSON.stringify(REW))return;REW=o;claimCheck();mailUpdate();if(PAGES[cur]==='p7')achv();if(PAGES[cur]==='ph')home();if(GIFTID&&document.querySelector('.sheet.mg'))giftSheet(GIFTID)};
function mailSheet(){const L=mails();if(!L.length)return;const st=$('stage');let el=st.querySelector('.sheet');if(el)el.remove();const n=unread();
 const body=L.map(r=>{const R=RUMOR[r.id];return `<div class="mailhead"><div class="ic">✉</div><div><div class="who">DUKING</div><div class="when">Pyrite Town${r.caught?' · it was caught':''}</div></div></div><p>${esc(R.mail)}</p>${r.caught?'':`<div class="facts"><div class="k">WHERE</div><div class="v">${R.where}</div><div class="k">FIND IT</div><div class="v">Look around: walk up to it, press A</div></div>`}`}).join('<hr class="mhr">');
 st.insertAdjacentHTML('beforeend',`<div class="sheet fit"><h2>P★DA MAIL</h2><div class="sub">RUMOR${L.length>1?'S':''}${n?' · '+n+' NEW':''}</div><div class="body tx">${body}</div><div class="yn"><button data-shok="1">CLOSE</button>${L.some(r=>r.live)?'<button class="y" data-mspot="1">SHOW SPOT</button>':''}</div></div>`);
 for(const r of L)MREAD[r.id]=1;try{localStorage.setItem(K('xdmail'),JSON.stringify(MREAD))}catch(e){}mailUpdate()}
function giftSheet(id){GIFTID=id;const g=giftOf(id),G=GIFT[id];const st=$('stage');let el=st.querySelector('.sheet');if(el)el.remove();if(!g||!G)return;
 const res=REW.res&&GIFTN&&REW.res.n===GIFTN?REW.res:null,busy=GIFTN&&!res;
 const note=res?`<p class="gres ${res.ok?'ok':''}">${esc(res.msg)}</p>`:busy?`<p class="gres">${esc(REW.wait||'Sending it to your game…')}</p>`:g.got?'<p class="gres ok">This save already received it.</p>':'';
 st.insertAdjacentHTML('beforeend',`<div class="sheet mg fit ${G.col}"><h2>MYSTERY GIFT</h2><div class="sub">${id==='wailmer'?(REW&&REW.rumors&&REW.rumors.some(r=>+r.keylair)?'A GIFT FROM DUKING':'A GIFT FROM ???'):'ACHIEVEMENT REWARD'}</div><div class="body tx"><div class="gift"><div class="face">${bicon(g.row,false,FD+g.row+'_small.png')}</div><div><div class="no">No. ${g.nat}</div><div class="nm">${G.name}</div><div class="types">${G.types.map(t=>`<span style="background:${t[1]}">${t[0]}</span>`).join('')}</div><div class="lv">Lv ${g.level} · ${G.kind}</div></div></div><div class="unlock"><b>UNLOCKED BY</b>${esc(G.why)}</div><div class="ginfo">${id==='wailmer'?'<div><b>✦</b>Holds Mystic Water · knows Body Slam</div>':''}<div><b>⇣</b>To your party, or your PC if it's full</div><div><b>1×</b>One per save file</div><div><b>✎</b>Save your game afterwards to keep it</div></div>${note}</div><div class="yn"><button data-shok="1">${res||g.got?'CLOSE':'LATER'}</button>${g.ready&&!g.got&&!busy?`<button class="y" data-gift="${id}">RECEIVE</button>`:''}</div></div>`)}
$('stage').addEventListener('click',e=>{const gb=e.target.closest('[data-gift]');if(gb){GIFTN=Date.now();try{window.XDNative&&XDNative.gift&&XDNative.gift(gb.dataset.gift+','+GIFTN)}catch(_){}giftSheet(gb.dataset.gift);return}
 if(e.target.closest('[data-mspot]')){sheet(null);mapAll=true;mapSpots=false;viewPlace=null;show(2);return}
 const go=e.target.closest('[data-gopen]');if(go){GIFTN=0;giftSheet(go.dataset.gopen);return}
 if(e.target.closest('[data-shok]')){GIFTID='';GIFTN=0}});
function rewardsHtml(){if(!REW)return '<div class="alist rwbox"><p style="color:#888;font:700 20px var(--f)">Waiting for the game…</p></div>';
 if(!REW.on)return '<div class="alist rwbox"><p style="color:#888;font:700 20px var(--f)">Mystery Gifts and rumors are off on Pokémon XG.</p></div>';
 const gc=(REW.gifts||[]).map(g=>{const G=GIFT[g.id],seen=g.ready||g.got,pct=g.need?Math.min(100,g.have/g.need*100):0;
  return `<div class="mg9 ${g.ready&&!g.got?'ready':''} ${g.got?'done':''}"><div class="art">${seen?bicon(g.row,false,FD+g.row+'_small.png'):'<span class="q">?</span>'}</div><div class="tx9"><div class="k9">${g.got?'RECEIVED':g.ready?'READY TO RECEIVE':'MYSTERY GIFT'}</div><h3>${seen?esc(G.name):'???'}${seen&&g.level?` <small>Lv${g.level}</small>`:''}</h3><p>${esc(G.why)}</p>${!seen&&g.need>1?`<div class="bar"><i style="width:${pct}%"></i></div><div class="pc">${g.have} / ${g.need}</div>`:''}</div>${g.ready&&!g.got?`<button class="get" data-gopen="${g.id}">RECEIVE</button>`:g.got?'<span class="ok9">✓</span>':''}</div>`}).join('');
 const rc=(REW.rumors||[]).filter(r=>RUMOR[r.id]).map(r=>{const R=RUMOR[r.id];
  const sub=r.caught?'Caught at its home':r.live?'A letter came in: read ✉ on Home':'';
  return `<div class="rwc ${r.caught?'done':''}"><div class="f">${r.caught?`<img src="${FD}${r.row}_small.png" alt="" onerror="this.remove()">`:'?'}</div><div style="flex:1"><h3>${r.caught?R.name:'???'}${r.caught?'<span class="tag k">CAUGHT</span>':r.live?'<span class="tag r">LETTER</span>':''}</h3><p>${esc(r.caught||r.live?'':R.hint)}</p>${sub?`<div class="pc">${esc(sub)}</div>`:''}</div></div>`}).join('');
 return `<div class="alist sp9"><div class="sh9"><span>MYSTERY GIFTS</span></div><div class="g9">${gc}</div><div class="sh9"><span>POST GAME</span></div><div class="g9">${rc}</div></div>`}
let SLOT=null;const SPOTN=['Rock','Oasis','Cave'];window.XDSlot=o=>{if(!o)return;const k=JSON.stringify(o);if(k===JSON.stringify(SLOT))return;SLOT=o;if(PAGES[cur]==='p5')settings();if(PAGES[cur]==='p8')tipsPage();if($('dexs').classList.contains('on'))entry(entryId)};
const JOHTO=[[152,'c'],[155,'y'],[158,'t']];
const isJohto=n=>JOHTO.some(j=>j[0]===n);
const slotSpot=n=>{if(!SLOT||(!SLOT.on&&!isJohto(n)))return -1;return (SLOT.spots||[]).findIndex(p=>p&&p.includes(n))};
const natName=n=>{if(DEX)for(const k in DEX)if(DEX[k].n===n)return DEX[k].name;return 'No.'+n};
const CHAP=[
 ['Something is wrong at the lab','Your journey starts here. Someone is causing trouble close to home: look around and stop them.'],
 ['Out into Orre','You have a Snag Machine now. Head out, meet the locals and look for strange Pokémon.'],
 ['Following the trail','The people behind the Shadow Pokémon have a hideout somewhere. Track it down.'],
 ['Out in the wild','Odd reports are coming in from the caves and the Poké Spots. Go and see what is going on.'],
 ['The rough part of town','Someone in town knows more than they say. Ask around and stay sharp.'],
 ['The big city','The city has a problem of its own. Find out who is really in charge.'],
 ['A giant machine','A huge machine is causing trouble. Find out who is at the controls.'],
 ['The missing ship','A ship that vanished turns up somewhere unexpected. Get on board.'],
 ['Back where it started','Someone is still lurking close to home. Go back and deal with them.'],
 ['An old gang','A gang of Pokémon thieves has plans of its own. Pay them a visit.'],
 ['The secret base','The trail leads to the organization\'s base. Break in.'],
 ['The island stronghold','You have reached their island fortress. Fight your way through.'],
 ['The inner circle','Their top people stand between you and the leader.'],
 ['The final battle','Only the leader is left.'],
 ['After the story','You have beaten the game. Snag and purify the Shadow Pokémon you missed, and try the Colosseums.']];
function tipsPage(){const el=$('p8');if(!el)return;const {st,done,n,nx}=storyNext();
 const ch=CHAP[Math.min(done,CHAP.length-1)],place=PLACE||data.area||'';
 const next=!STORY?'<span style="color:#888">Waiting for the game…</span>':!nx?'Everything in the story is done.':nx[1]?`Go to <b>${esc(nx[1])}</b>${nx[2]&&!SET.nospoil?` and beat <b>${esc(nx[2])}</b>`:''}.`:'Keep following the story.';
 const track=Array.from({length:n},(_,k)=>`<i class="${k<done?'d':k===done?'n':''}"></i>`).join('');
 const sh=place?shadowsAt(place):[],left=sh.filter(x=>x.s!=='snag'),its=place?itemsAt(place):[],shut=its.filter(i=>!i[3]);
 const row=(c,l,x,sub)=>`<div class="tip2"><span class="bd ${c}">${l}</span><div>${x}${sub?`<div class="sp2">${sub}</div>`:''}</div></div>`;
 const psh=(data.party||[]).filter(m=>m.shadow),pm=psh.slice().sort((a,b)=>a.heart-b.heart)[0];
 const pur=!pm?null:pm.heart<=0?[`${esc(pm.name)}'s heart is fully open. Take it to the Relic Stone to finish.`,'']:[`${esc(pm.name)}'s heart is ${Math.round(pm.heart*20)}% closed. Walk with it, battle with it, or put it in the Purify Chamber.`,psh.length>1?`${psh.length} Shadow Pokémon in your party`:''];
 const here=[left.length?row('bs','SHADOW',`${left.length===1?'A Shadow Pokémon is':left.length+' Shadow Pokémon are'} still here to snag. Bring Poké Balls and wear it down first.`,`${sh.length-left.length} of ${sh.length} snagged here${OPTS.more?' · counts include More Shadow Pokémon':''}`):sh.length?row('bs','SHADOW','Every Shadow Pokémon here is snagged.'):'',
  shut.length?row('bit','ITEMS',`${shut.length} item box${shut.length>1?'es are':' is'} still closed here.`,'Tap MAP to see where'):its.length?row('bit','ITEMS','Every item box here is open.'):'',
  pur?row('bp','PURIFY',pur[0],pur[1]):'',
  SLOT&&(SLOT.spots||[]).some(p=>p&&p.some(isJohto))?row('bm','JOHTO VISITORS',(SLOT.spots||[]).map((p,k)=>p&&p.find(isJohto)?`<b>${esc(natName(p.find(isJohto)))}</b> at the ${SPOTN[k]}`:'').filter(Boolean).join(' · '),'Left behind when you picked your starter. Set out snacks: they stay until you catch them.'):'',
  SLOT&&SLOT.on?row('bm','POKé SPOT',esc(SLOT.game||'GBA game')+' in the slot: '+(SLOT.spots||[]).map((p,k)=>p&&p[0]?`${SPOTN[k]}: <b>${esc(natName(p[0]))}</b>, <b>${esc(natName(p[1]))}</b>`:'').filter(Boolean).join(' · '),'Today only. Tomorrow brings two others.'):''].filter(Boolean);
 if(!here.length)here.push(row('br','PEOPLE','Some people only say something new after story events. Come back later.'));
 const shown=TIPS[tipN%TIPS.length],pool=TIPS.filter(t=>t!==shown),off=pool.length?(tipN*3)%pool.length:0;
 const good=Array.from({length:Math.min(3,pool.length)},(_,k)=>pool[(off+k)%pool.length]).map(t=>row('','TIP',esc(t))).join('')+`<div class="more">${TIPS.length} tips in all · a new set each visit</div>`;
 el.innerHTML=`<div class="tp"><div class="now tx"><div style="display:flex;justify-content:space-between;align-items:flex-start;gap:16px"><div class="k">WHAT'S GOING ON · CHAPTER ${Math.min(done+1,n+1)} OF ${n+1}</div><button class="spoil" data-spoil="1">NO SPOILERS <span class="${SET.nospoil?'on':''}"></span></button></div>
  <div class="t">${esc(ch[0])}</div><div class="d">${esc(ch[1])}</div>
  <div class="goal"><div class="gb"><small>NEXT</small>${next}</div>${nx&&nx[1]?`<button class="go" data-tmap="${esc(nx[1])}">MAP ▶</button>`:''}</div>
  <div class="track">${track}</div><div class="trl"><span>START</span><span style="color:#ffd84a">YOU ARE HERE</span><span>THE END</span></div></div>
  <div class="cols"><div class="memo"><div class="tab tx">${esc(place?'HERE IN '+place.toUpperCase():'HERE')}</div><div class="box tx">${here.join('')}</div></div>
  <div class="memo"><div class="tab tx">GOOD TO KNOW</div><div class="box tx">${good}</div></div></div></div>`}
$('p8').addEventListener('click',e=>{if(e.target.closest('[data-spoil]')){SET.nospoil=!SET.nospoil;sendSettings();tipsPage();return}
 const m=e.target.closest('[data-tmap]');if(m){const want=m.dataset.tmap,hit=(ORRE||[]).find(q=>placeMatch(want,q.place||q.name));mapSpots=false;viewPlace=hit?(hit.place||hit.name):null;mapAll=!hit;show(2)}});
/* ---- achievements: worked out from what the companion already reads; kept on this device ---- */
const ACH=(()=>{const L=[];const a=(id,cat,ic,t,d,need,src,sh,tag,when)=>L.push({id,cat,ic,t,d,need,src,sh,tag,when});
 /* with More Shadow Pokémon on, the totals come from this game (opts.js); off, the plain 83 and no extra wording */
 const SHN=()=>OPTS.shadows||83,more=()=>OPTS.more&&OPTS.base>0&&SHN()!==OPTS.base,mtOn=()=>OPTS.more&&OPTS.mt>0;
 const GP=i=>STORY&&STORY.p&&STORY.p[i]!==undefined&&STORY.p[i]>=0?STORY.p[i]:null; /* the game's own progress (story.js p) */
 const snag=()=>GP(1)!==null?GP(1):PUR&&PUR.snag?PUR.snag.filter(x=>x[2]).length:DEX?[...CAUGHT].filter(i=>DEX[i]&&DEX[i].sh).length:null;
 const shadowNow=()=>PUR?(data.party||[]).filter(m=>m.shadow).length+(PUR.boxes||[]).length+(PUR.stages||[]).filter(x=>x.shadow).length:null;
 const pur=()=>{if(GP(3)!==null)return GP(3);if(PUR&&PUR.snag)return PUR.snag.filter(x=>x[3]).length;const s=snag(),n=shadowNow();return s===null||n===null?null:Math.max(0,s-n)};
 const seen=()=>DEX?SEEN.size:null,caught=()=>DEX?CAUGHT.size:null,lv=()=>data.party&&data.party.length?Math.max(...data.party.map(m=>m.level||0)):null;
 [[1,'First Snag','Snag your first Shadow Pokémon.'],[5,'Snag Squad','Snag 5 Shadow Pokémon.'],[10,'Snag Machine','Snag 10 Shadow Pokémon.'],[25,'Shadow Hunter','Snag 25 Shadow Pokémon.'],[50,'Cipher\'s Nightmare','Snag 50 Shadow Pokémon.']]
  .forEach(([n,t,d])=>a('snag'+n,'SNAG',n>1?n:'◆',t,d,n,snag,1));
 a('snag83','SNAG','◆','Snagged Them All',()=>more()?`Snag all ${SHN()} Shadow Pokémon in the story (${OPTS.base} + ${SHN()-OPTS.base} more).`:`Snag all ${SHN()} Shadow Pokémon.`,SHN,snag,1,()=>more()?'MORE SHADOWS':'');
 [[1,'Open Heart','Purify a Shadow Pokémon.'],[5,'Healer','Purify 5 Shadow Pokémon.'],[10,'Relic Keeper','Purify 10 Shadow Pokémon.'],[25,'Heart Mender','Purify 25 Shadow Pokémon.']]
  .forEach(([n,t,d])=>a('pur'+n,'PURIFY',n>1?n:'♥',t,d,n,pur));
 a('pur83','PURIFY','♥','Perfect Purity',()=>more()?`Purify all ${SHN()} Shadow Pokémon in the story.`:`Purify all ${SHN()} Shadow Pokémon.`,SHN,pur,0,()=>more()?'MORE SHADOWS':'');
 /* only when More Shadow Pokémon put Shadows on Mt. Battle */
 a('mtsnag','SNAG','▲','Mountain Snagger','Snag every Shadow Pokémon on Mt. Battle.',()=>OPTS.mt||999,()=>mtOn()?OPTS.mts:null,1,()=>'MT. BATTLE',mtOn);
 a('mtpur','PURIFY','▲','Peak Purifier','Purify every Shadow Pokémon from Mt. Battle.',()=>OPTS.mt||999,()=>mtOn()?OPTS.mtp:null,0,()=>'MT. BATTLE',mtOn);
 [[25,'Field Notes','Meet 25 different Pokémon.',seen],[100,'Strategy Memo 100','Meet 100 different Pokémon.',seen],[200,'Strategy Memo 200','Meet 200 different Pokémon.',seen],
  [10,'Collector','Catch 10 different Pokémon.',caught],[50,'Big Collection','Catch 50 different Pokémon.',caught],[100,'Pokémon Professor','Catch 100 different Pokémon.',caught]].forEach(([n,t,d,f])=>a('dex'+n+t[0],'POKéDEX','★',t,d,n,f));
 a('visit5','ORRE','◎','Wanderer','Visit 5 places in Orre.',5,()=>VISITED.length);a('visit10','ORRE','◎','Orre Traveler','Visit 10 places in Orre.',10,()=>VISITED.length);
 a('visitall','ORRE','◎','Orre Explorer','Visit every place on the world map.',()=>ORRE?new Set(ORRE.map(q=>norm(q.place||q.name))).size:999,()=>ORRE?new Set(ORRE.map(q=>norm(q.place||q.name)).filter(x=>VISITED.some(v=>norm(v)===x))).size:null);
 a('dock','ORRE','⚓','Dockside Treasure','Open every item box in Gateon Port.',()=>ITEMS?Math.max(1,itemsAt('Gateon Port').length):1,()=>ITEMS?itemsAt('Gateon Port').filter(i=>i[3]).length:null);
 a('item10','ORRE','◆','Treasure Hunter','Open 10 item boxes.',10,()=>ITEMS?ITEMS.filter(i=>i[3]).length:null);a('item50','ORRE','◆','Pack Rat','Open 50 item boxes.',50,()=>ITEMS?ITEMS.filter(i=>i[3]).length:null);
 a('lv30','PARTY','30','Getting Strong','Raise a Pokémon to level 30.',30,lv);a('lv50','PARTY','50','Veteran','Raise a Pokémon to level 50.',50,lv);a('lv100','PARTY','100','Max Level','Raise a Pokémon to level 100.',100,lv);
 a('six','PARTY','6','Full Team','Have 6 Pokémon in your party.',6,()=>data.party?data.party.filter(m=>!m.egg).length:null);
 a('trade1','TRADE','⇄','Link Cable','Trade with a Gen 3 game.',1,()=>+(localStorage.getItem(K('xdtrades'))||0));a('trade5','TRADE','⇄','Pen Pals','Trade 5 times with Gen 3 games.',5,()=>+(localStorage.getItem(K('xdtrades'))||0));
 /* 0.5.9: link each GBA game (a trade while it is in the slot): its fossil, for Kaminko to revive */
 [['linkfr','FireRed'],['linklg','LeafGreen'],['linkru','Ruby'],['linksa','Sapphire'],['linkem','Emerald']].forEach(([id,g])=>a(id,'TRADE','⇄',g+' Link',`Trade with ${g} while it's in the GBA slot.`,1,()=>+(localStorage.getItem(K('xdlink_'+g))||0)));
 /* the story: bosses beaten, in order (story.js steps) */
 const steps=()=>STORY&&STORY.steps?STORY.steps.filter(x=>x[0]).length:null,stepsAll=()=>STORY&&STORY.steps&&STORY.steps.length?STORY.steps.length:14;
 [[1,'A Rough Start','Deal with the trouble at the lab where it all begins.'],[3,'On the Trail','Beat 3 of the story\'s bosses.'],[7,'Halfway There','Beat 7 of the story\'s bosses.'],[11,'Deep Cover','Beat 11 of the story\'s bosses.']]
  .forEach(([n,t,d])=>a('story'+n,'STORY','▲',t,d,n,steps));
 a('storyend','STORY','★','Hero of Orre','Finish the story.',stepsAll,steps);
 /* battles and the post-game */
 [[10,'Battle Ready','Win 10 different trainer battles.'],[50,'Seasoned Trainer','Win 50 different trainer battles.'],[150,'Battle Master','Win 150 different trainer battles.'],[200,'Battle Hardened','Win 200 different trainer battles.']].forEach(([n,t,d])=>a('win'+n,'BATTLE','⚔',t,d,n,()=>GP(13)));
 a('colo1','BATTLE','◆','Colosseum Champion','Win your first Colosseum challenge.',1,()=>GP(9));
 a('colo2','BATTLE','◆','Tower Champion','Win the tower\'s Colosseum challenge.',1,()=>GP(10));
 a('colo3','BATTLE','◆','Champion of Orre','Win the Orre Colosseum.',1,()=>GP(11));
 a('mtb','BATTLE','100','Mountain Climber','Win 100 battles in a row on the mountain.',1,()=>GP(12));
 a('cds','BATTLE','◎','Sim Master','Clear every Battle CD.',()=>GP(5)||50,()=>GP(4));
 a('bingo','BATTLE','#','Full House','Clear every Battle Bingo card.',()=>GP(7)||99,()=>GP(6));
 a('egg','ORRE','◇','Lucky Find','Finish the Lucky Egg quest.',1,()=>GP(8));
 /* 0.5.0: the GBA game in the slot and its rumors (rewards.js guests), and a shiny */
 const GU=k=>REW&&REW.on&&REW.guests?REW.guests[k]:null,rwOn=()=>!!(REW&&REW.on);
 a('guest1','GBA SLOT','◇','Guest Star','Catch a guest from the GBA game in the slot.',1,()=>GU('all'),0,'',rwOn);
 a('rare1','GBA SLOT','★','Rare Visitor','Catch a rare guest.',1,()=>GU('rare'),0,'',rwOn);
 a('cart','GBA SLOT','■','Cartridge Complete','Catch every guest of one GBA game.',()=>{const b=GU('best');return b&&b[1]?b[1]:999},()=>{const b=GU('best');return b?b[0]:null},0,()=>{const b=GU('best');return b&&b[2]?b[2].toUpperCase():''},rwOn);
 a('five','GBA SLOT','5','Five-Game Collector','Catch a guest from each of the five GBA games.',5,()=>GU('games'),0,'',rwOn);
 a('legend0','GBA SLOT','✉','A Legend Stirs','Get your first letter from Duking about a legendary.',1,()=>REW&&REW.rumors?REW.rumors.filter(r=>(r.live&&!r.test)||r.caught).length:null,0,'',rwOn);
 a('rumor1','GBA SLOT','✉','Rumor Has It','Catch a legendary that a rumor told you about.',1,()=>GU('rumors'),0,'',rwOn);
 a('rumor4','GBA SLOT','✉','Legend Chaser','Catch all 14 legendaries at their homes.',14,()=>GU('rumors'),0,'',rwOn);
 a('shiny','PARTY','✦','Lucky Star','Have a shiny Pokémon in your party.',1,()=>data.party&&data.party.length?data.party.filter(m=>m.shiny).length:null);
 a('xddex','POKéDEX','★','Orre Pokédex','Catch every Pokémon that Pokémon XD gives.',()=>{const g=giftOf('mew');return g&&g.need>0?g.need:999},()=>{const g=giftOf('mew');return g?g.have:null},0,'',()=>!!(REW&&REW.on));
 return L})();
let AGOT=(()=>{try{return JSON.parse(localStorage.getItem(K('xdach'))||'{}')}catch(e){return{}}})(),ACAT=SUB.ac||'ALL',AQ=[],AFIRST=!Object.keys(AGOT).length;
const aneed=x=>typeof x.need==='function'?x.need():x.need;
let AQT=0;function acheck(){if(!$('stage').classList.contains('live'))return;if(AFIRST&&!AQT)AQT=Date.now()+60000;if(AFIRST&&Date.now()>AQT)AFIRST=false;const fresh=[];
 for(const x of ACH){if(AGOT[x.id]||(x.when&&!x.when()))continue;let v=null;try{v=x.src()}catch(e){}if(v!==null&&v>=aneed(x)){AGOT[x.id]=Date.now();fresh.push(x)}}
 if(!fresh.length)return;try{localStorage.setItem(K('xdach'),JSON.stringify(AGOT))}catch(e){}keepAch();
 if(!AFIRST)AQ.push(...fresh); /* the first minute the page ever runs, what is already done unlocks quietly */atoast();if(PAGES[cur]==='p7')achv()}
let ATBUSY=false;function atoast(){if(ATBUSY||!AQ.length)return;const x=AQ.shift();ATBUSY=true;const el=$('atoast');el.innerHTML=`<div class="ic">${x.ic}</div><div><b>ACHIEVEMENT UNLOCKED</b><span>${esc(x.t)}</span></div>`;el.classList.add('on');$('stage').classList.add('toasting');
 setTimeout(()=>{el.classList.remove('on');ATBUSY=false;if(!AQ.length)$('stage').classList.remove('toasting');setTimeout(atoast,400)},3500)}
const avis=x=>!!AGOT[x.id]||!x.when||x.when(),atxt=v=>typeof v==='function'?v():v;
function achv(){if(ACAT==='REWARDS'&&!(REW&&REW.on))ACAT='ALL';const AV=ACH.filter(avis),got=AV.filter(x=>AGOT[x.id]),cats=['ALL',...new Set(AV.map(x=>x.cat))],list=AV.filter(x=>ACAT==='ALL'||ACAT==='REWARDS'||x.cat===ACAT).sort((p,q)=>(!!AGOT[q.id])-(!!AGOT[p.id]));
 const fmt=t=>new Date(t).toLocaleDateString(undefined,{month:'short',day:'numeric'}).toUpperCase();
 const tabs=cats.concat(REW&&REW.on?['REWARDS']:[]);
 $('p7').innerHTML=`<div style="display:block"><div class="asum"><div class="big">${got.length}<small> / ${AV.length}</small></div><div class="bar"><div class="t"><i style="width:${got.length/AV.length*100}%"></i></div><div>${OPTS.more&&OPTS.shadows!==OPTS.base?`This game: ${OPTS.shadows} Shadow Pokémon in the story${OPTS.mt>0?`, ${OPTS.mt} on Mt. Battle`:''}`:'Unlocked as you play · kept on this device'}</div></div><div class="pts">${got.length*5} PTS</div></div>
 <div class="atabs">${tabs.map(c=>`<button class="${c===ACAT?'on':''} ${c==='REWARDS'?'rw':''}" data-ac="${c}">${c==='REWARDS'?'★ SPECIAL':c}</button>`).join('')}</div>
 ${ACAT==='REWARDS'?rewardsHtml():`<div class="alist">${list.map(x=>{const on=!!AGOT[x.id];let v=null;try{v=x.src()}catch(e){}const n=aneed(x);
  return `<div class="ach ${on?'':'lock'} ${x.sh?'sh':''}"><div class="ic">${on?x.ic:'?'}</div><div class="tx"><h3>${esc(x.t)}${atxt(x.tag)?`<span class="atag">${esc(atxt(x.tag))}</span>`:''}</h3><p>${esc(atxt(x.d))}</p>${on?`<div class="d">UNLOCKED · ${fmt(AGOT[x.id])}</div>`:n>1&&v!==null&&n<999?`<div class="apg"><i style="width:${Math.min(100,v/n*100)}%"></i></div><div class="d" style="color:#9a9aa4">${Math.min(v,n)} / ${n}</div>`:''}</div>${GIFTACH[x.id]&&REW&&REW.on?'<span class="gt">🎁 GIFT</span>':rwItem(x.id,on)}</div>`}).join('')}</div>`}</div>`}
/* 0.5.0: item rewards (rewards.js items: [achievement, the game's item name, count, found on the disc, claimed by this save]) */
const itemName=t=>/^TM\d/i.test(t)?t.toUpperCase():String(t).toLowerCase().replace(/(^|[\s-])(\S)/g,(m,a,b)=>a+b.toUpperCase()).replace(/^Pp /,'PP ').replace(/'S\b/,"'s");
const rwOf=id=>REW&&REW.on&&REW.items?REW.items.find(r=>r[0]===id):null;
/* 0.5.8: Pokémon rewards: items rows go on with [.., nat, level, shiny, row, picked]; nat -1 is Hero of Orre's pick of the Johto starters */
function rwItem(id,on){const r=rwOf(id);if(!r)return '';if(!r[3]&&!r[5])return `<div class="rw2"><span class="it" style="opacity:.5">🎁 ${esc(itemName(r[1]))}</span><span class="ok" style="color:#ff8a7a">NOT FOUND IN THIS GAME</span></div>`;if(!r[3])return '';
 if(r[5]===-1){if(r[4])return `<div class="rw2"><span class="it">🎁 ${r[9]?esc(natName(r[9]))+' Lv'+r[6]:'Master Ball (before 0.5.8)'}</span><span class="ok">✓ CLAIMED</span></div>`;
  return `<div class="rw2${on?' wide':''}"><span class="it">🎁 A JOHTO STARTER · Lv${r[6]}</span>${on?`<div class="j3">${JOHTO.map(([n,k])=>`<button data-claim="storyend${k}">${esc(natName(n))}</button>`).join('')}</div><span class="jn">The other two head to the Poké Spots.</span>`:''}</div>`}
 const what=r[5]?(r[7]?'★ Shiny ':'')+natName(r[5])+' Lv'+r[6]:itemName(r[1])+(r[2]>1?' ×'+r[2]:'');
 return `<div class="rw2"><span class="it${r[7]?' shy':''}">🎁 ${esc(what)}</span>${r[4]?'<span class="ok">✓ CLAIMED</span>':on?`<button data-claim="${id}">CLAIM</button>`:''}</div>`}
let CLAIMN=0,CLAIMT=0,CLAIMQ=[],CLAIMID='';
/* one claim at a time: the game reads a single request file, so a second CLAIM tapped while the first waits used to replace it
   (and the first never came). Later ones wait here and go once the game has answered. */
function claimSend(){if(CLAIMN||!CLAIMQ.length)return;CLAIMID=CLAIMQ.shift();CLAIMN=Date.now();try{window.XDNative&&XDNative.claim&&XDNative.claim(CLAIMID+','+CLAIMN)}catch(_){}
 const n=CLAIMN;setTimeout(()=>{if(CLAIMN===n)toast2('The game hasn\'t answered yet. Stand still in the field with no menu open, and it will come.',6000)},20000)}
function toast2(msg,ms){const st=$('stage');let el=st.querySelector('.toast2');if(!el){el=document.createElement('div');el.className='toast2 tx';st.appendChild(el)}el.textContent=msg;clearTimeout(CLAIMT);CLAIMT=setTimeout(()=>el.remove(),ms||4500)}
function claimCheck(){if(!CLAIMN||!REW)return;const c=REW.claim;if(c&&c.n===CLAIMN){CLAIMN=0;toast2(c.msg+(CLAIMQ.length?` (${CLAIMQ.length} more on the way)`:''),5000);if(PAGES[cur]==='p7')achv();setTimeout(claimSend,1500)}else if(REW.wait)toast2(REW.wait,4000)}
/* a copy of the achievements (with trades and places visited) in the companion folder: back if this browser's storage is cleared */
function keepAch(){try{window.XDNative&&XDNative.keep&&XDNative.keep(KEEPN,JSON.stringify({a:AGOT,t:+(localStorage.getItem(K('xdtrades'))||0),v:VISITED}))}catch(e){}}
let KEPT=false;window.XDKeep=(n,o)=>{if(n!==KEEPN||!o||KEPT)return;KEPT=true;let add=0;
 for(const k in (o.a||{}))if(!AGOT[k]&&typeof o.a[k]==='number'){AGOT[k]=o.a[k];add++}
 try{if(add)localStorage.setItem(K('xdach'),JSON.stringify(AGOT));if(o.t>+(localStorage.getItem(K('xdtrades'))||0))localStorage.setItem(K('xdtrades'),String(o.t|0))}catch(e){}
 for(const v of (o.v||[]))if(typeof v==='string'&&!VISITED.some(x=>norm(x)===norm(v)))VISITED.push(v);try{localStorage.setItem(K('xdvisited'),JSON.stringify(VISITED))}catch(e){}
 if(add)AFIRST=false;keepAch();if(PAGES[cur]==='p7')achv()};
$('p7').addEventListener('click',e=>{const cl=e.target.closest('[data-claim]');if(cl){const id=cl.dataset.claim;if(id!==CLAIMID||!CLAIMN){if(!CLAIMQ.includes(id)&&!(CLAIMN&&id===CLAIMID))CLAIMQ.push(id)}toast2(CLAIMN?`Queued: it goes once the one before it arrives`:'Sending it to your game…',4000);claimSend();return}const b=e.target.closest('[data-ac]');if(b){ACAT=SUB.ac=b.dataset.ac;subSave();achv()}});
setInterval(acheck,5000);
$('bk9').onclick=()=>closeDex();
