#pragma once
// Bambu Retina setup web app (http://192.168.4.1 in hotspot mode, or http://bamburetina.local)
const char INDEX_HTML[] PROGMEM = R"rawliteral(<!DOCTYPE html>
<html lang="en"><head>
<meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1,viewport-fit=cover">
<meta name="theme-color" content="#221c30">
<title>Bambu Retina</title>
<style>
:root{--bg:#1b1724;--card:#24202d;--card2:#2c2737;--line:#363042;--txt:#f1eef7;--mut:#9a93ab;
--pur:#7b5cf0;--pur2:#a68bff;--yel:#f6cd3c;--ok:#5be39a;--bad:#ff6b7a;--r:22px}
*{box-sizing:border-box;-webkit-tap-highlight-color:transparent}
html{background:var(--bg)}
body{margin:0;min-height:100vh;color:var(--txt);font:15px/1.45 "Segoe UI",system-ui,-apple-system,Roboto,sans-serif;
background:radial-gradient(120% 60% at 50% -10%,#3d2f66 0%,#241d35 45%,var(--bg) 75%)}
main{max-width:520px;margin:0 auto;padding:18px 16px 170px}
.top{display:flex;justify-content:space-between;align-items:center;margin:4px 2px 14px}
.brand{font-size:24px;font-weight:700;letter-spacing:.2px}.brand span{background:linear-gradient(90deg,var(--pur),var(--pur2));-webkit-background-clip:text;background-clip:text;color:transparent}
.pill{border:1px solid var(--line);background:var(--card);border-radius:12px;padding:7px 12px;font-size:13px;color:var(--mut)}
.pill.live{border-color:var(--yel);color:var(--txt)}
.card{background:var(--card);border:1px solid var(--line);border-radius:var(--r);padding:16px;margin:12px 0;scroll-margin-top:12px}
.card h2{font-size:17px;font-weight:600;margin:0 0 12px;display:flex;align-items:center;gap:10px}
.ic{width:38px;height:38px;border-radius:12px;display:grid;place-items:center;background:var(--card2);border:1px solid var(--line)}
.ic svg{width:20px;height:20px;stroke:var(--pur2);fill:none;stroke-width:2;stroke-linecap:round;stroke-linejoin:round}
label{display:block;font-size:13px;color:var(--mut);margin:12px 0 6px}
input,select{width:100%;padding:13px 14px;border-radius:14px;border:1px solid transparent;background:var(--card2);color:var(--txt);font-size:15px;font-family:inherit}
input:focus,select:focus{outline:none;border-color:var(--pur)}
input::placeholder{color:#6f6880}
.row{display:flex;gap:8px}.row>input{flex:1}
.hint{font-size:12.5px;color:var(--mut);margin-top:8px}
.hint b{color:var(--txt);font-weight:600}
button{font-family:inherit;border:0;border-radius:14px;padding:12px 16px;font-weight:600;font-size:15px;cursor:pointer;background:var(--card2);color:var(--txt)}
.grad{background:linear-gradient(90deg,var(--pur),var(--pur2));color:#fff;border-radius:999px}
/* hero gauge */
.hero{display:grid;place-items:center;padding:20px 16px 14px;background:radial-gradient(80% 70% at 50% 40%,#2f2742,var(--card))}
.gauge{position:relative;width:230px;height:230px}
.gauge svg{width:100%;height:100%;transform:rotate(-90deg)}
.gc{position:absolute;inset:0;display:grid;place-items:center;text-align:center}
.gc .big{font-size:38px;font-weight:700;line-height:1}.gc .small{color:var(--mut);font-size:13px;margin-top:6px}
.chips{display:flex;gap:8px;margin-top:14px;flex-wrap:wrap;justify-content:center}
.chip{display:flex;align-items:center;gap:7px;background:var(--card2);border:1px solid var(--line);border-radius:12px;padding:8px 12px;font-size:13px}
.dot{width:9px;height:9px;border-radius:50%;background:var(--bad)}.dot.on{background:var(--ok)}
.temps{display:grid;grid-template-columns:1fr 1fr;gap:10px;width:100%;margin-top:14px}
.temp{background:var(--card2);border-radius:16px;padding:10px 12px}.temp span{color:var(--mut);font-size:12px;display:block}
.temp b{font-size:20px}.temp i{font-style:normal;color:var(--mut);font-size:13px}
/* faces = day-chip style */
.faces{display:grid;grid-template-columns:repeat(3,1fr);gap:10px}
.face{border-radius:18px;padding:10px 6px 9px;text-align:center;cursor:pointer;background:var(--card2);border:1px solid var(--line);font-size:13px;color:var(--mut);transition:.15s}
.face canvas{width:100%;max-width:120px;aspect-ratio:2/1;display:block;margin:0 auto 6px;border-radius:10px}
.face.sel{background:var(--pur);border-color:var(--pur);color:#fff;box-shadow:0 8px 24px -10px var(--pur)}
/* switch */
.sw{display:flex;justify-content:space-between;align-items:center;background:var(--card2);border-radius:16px;padding:12px 14px;margin-top:12px}
.sw small{display:block;color:var(--mut);font-size:12px}
.tg{position:relative;width:48px;height:28px;flex:0 0 auto}.tg input{display:none}
.tg span{position:absolute;inset:0;border-radius:99px;background:#4a4458;transition:.2s}
.tg span:after{content:"";position:absolute;width:22px;height:22px;left:3px;top:3px;border-radius:50%;background:#fff;transition:.2s}
.tg input:checked+span{background:var(--pur)}.tg input:checked+span:after{transform:translateX(20px)}
input[type=color]{height:48px;padding:5px;margin-top:10px}
input[type=range]{-webkit-appearance:none;appearance:none;height:8px;padding:0;border-radius:99px;background:linear-gradient(90deg,var(--pur),var(--pur2))}
input[type=range]::-webkit-slider-thumb{-webkit-appearance:none;width:24px;height:24px;border-radius:50%;background:#fff;border:4px solid var(--pur)}
input[type=range]::-moz-range-thumb{width:18px;height:18px;border-radius:50%;background:#fff;border:4px solid var(--pur)}
/* emoji + stickers */
.durs{display:flex;gap:8px;margin:2px 0 12px}.durs button{flex:1;padding:9px 4px;font-size:13px;border-radius:12px}
.durs button.on{background:var(--pur);color:#fff}
.now{display:none;align-items:center;gap:10px;background:linear-gradient(90deg,rgba(123,92,240,.25),rgba(166,139,255,.12));border:1px solid var(--pur);border-radius:16px;padding:10px 12px;margin-bottom:12px}
.now.on{display:flex}.now span{flex:1;font-size:14px}.now button{padding:8px 14px;border-radius:99px;background:#fff;color:#2a1f4a}
.sub2{font-size:13px;color:var(--mut);margin:14px 2px 8px;display:flex;justify-content:space-between;align-items:center}
.tiles{display:grid;grid-template-columns:repeat(3,1fr);gap:10px}
.tile{position:relative;background:var(--card2);border:1px solid var(--line);border-radius:18px;padding:8px 6px 7px;text-align:center;font-size:12.5px;color:var(--mut);cursor:pointer;transition:.15s}
.tile canvas{width:100%;aspect-ratio:1;display:block;border-radius:14px;background:#0c0a12;margin-bottom:5px}
.tile.play{border-color:var(--yel);box-shadow:0 0 0 1px var(--yel) inset;color:var(--txt)}
.tile .x{position:absolute;top:4px;right:4px;width:24px;height:24px;border-radius:50%;background:rgba(0,0,0,.55);color:#fff;font-size:14px;line-height:24px;padding:0}
.add{display:flex;gap:8px;align-items:center;margin-top:12px}
.add label{margin:0;flex:1;text-align:center;padding:13px;border-radius:999px;background:linear-gradient(90deg,var(--pur),var(--pur2));color:#fff;font-weight:600;font-size:15px;cursor:pointer}
.store{height:6px;border-radius:9px;background:var(--card2);overflow:hidden;margin-top:10px}.store i{display:block;height:100%;background:var(--yel)}
.prog{font-size:12.5px;color:var(--mut);margin-top:8px;min-height:16px}
/* bottom */
.dock{position:fixed;left:0;right:0;bottom:0;padding:10px 16px calc(12px + env(safe-area-inset-bottom));background:linear-gradient(180deg,rgba(27,23,36,0),var(--bg) 30%)}
.dock>div{max-width:520px;margin:0 auto}
#msg{text-align:center;color:var(--mut);font-size:12.5px;min-height:18px;margin-bottom:6px}
.save{width:100%;padding:15px;font-size:16px}
nav{display:flex;justify-content:space-around;align-items:center;margin-top:10px}
nav a{width:46px;height:46px;border-radius:50%;display:grid;place-items:center;border:1px solid var(--line);background:var(--card)}
nav a.on{background:var(--pur);border-color:var(--pur)}
nav svg{width:20px;height:20px;stroke:#cfc8de;fill:none;stroke-width:2;stroke-linecap:round;stroke-linejoin:round}
nav a.on svg{stroke:#fff}
</style></head><body><main>

<div class="top"><div class="brand">Bambu <span>Retina</span></div><div class="pill" id="clock">--:--</div></div>

<section class="card hero" id="s-home">
 <div class="gauge">
  <svg viewBox="0 0 200 200">
   <defs><linearGradient id="gp" x1="0" y1="0" x2="1" y2="1"><stop offset="0" stop-color="#7b5cf0"/><stop offset="1" stop-color="#b9a4ff"/></linearGradient></defs>
   <circle cx="100" cy="100" r="84" stroke="#2f2a3b" stroke-width="18" fill="none"/>
   <circle id="arcP" cx="100" cy="100" r="84" stroke="url(#gp)" stroke-width="18" fill="none" stroke-linecap="round" stroke-dasharray="0 528"/>
   <circle cx="100" cy="100" r="62" stroke="#2f2a3b" stroke-width="6" fill="none"/>
   <circle id="arcN" cx="100" cy="100" r="62" stroke="#f6cd3c" stroke-width="6" fill="none" stroke-linecap="round" stroke-dasharray="0 390"/>
   <g id="ticks"></g>
  </svg>
  <div class="gc"><div><div class="big" id="gPct">--</div><div class="small" id="gSub">connecting…</div></div></div>
 </div>
 <div class="temps">
  <div class="temp"><span>Nozzle</span><b id="tN">--</b><i id="tNt"></i></div>
  <div class="temp"><span>Bed</span><b id="tB">--</b><i id="tBt"></i></div>
 </div>
 <div class="chips"><div class="chip"><span class="dot" id="dW"></span><span id="cW">Wi-Fi</span></div><div class="chip"><span class="dot" id="dP"></span><span id="cP">Printer</span></div></div>
</section>

<section class="card" id="s-wifi"><h2><span class="ic"><svg viewBox="0 0 24 24"><path d="M2 8.8a15 15 0 0 1 20 0M5 12.5a10 10 0 0 1 14 0M8.5 16.1a5 5 0 0 1 7 0"/><circle cx="12" cy="19.5" r="1"/></svg></span>Wi-Fi</h2>
 <label>Network name</label>
 <div class="row"><input id="ssid" list="nets" autocomplete="off" placeholder="Your Wi-Fi"><button type="button" onclick="scan()">Scan</button></div>
 <datalist id="nets"></datalist>
 <label>Password</label><input id="pass" type="password">
 <div class="hint">2.4 GHz networks only.</div>
</section>

<section class="card" id="s-printer"><h2><span class="ic"><svg viewBox="0 0 24 24"><rect x="4" y="3" width="16" height="18" rx="2"/><path d="M4 8h16M9 13h6M12 13v4"/></svg></span>Printer</h2>
 <label>IP address</label><input id="ip" placeholder="192.168.1.50" inputmode="decimal">
 <label>Serial number</label><input id="serial" placeholder="03919D00000000">
 <label>Access code</label><input id="code" placeholder="8 characters">
 <div class="hint">On the A1 / A1 mini: <b>Settings → 3rd page → LAN Only Mode</b>. The access code and IP are shown there (you don't have to switch it on). Serial number: <b>Settings → Device</b>, or Bambu Studio → Device.</div>
</section>

<section class="card" id="s-face"><h2><span class="ic"><svg viewBox="0 0 24 24"><circle cx="12" cy="12" r="9"/><path d="M9 10h.01M15 10h.01M8.5 15a5 5 0 0 0 7 0"/></svg></span>Face</h2>
 <div class="faces" id="faces"></div>
 <div class="hint">Tap a face or pick a colour — the display changes instantly and keeps it.</div>
 <div class="sw"><div>Follow printer status<small>Eye colour changes with heating, printing, errors…</small></div>
  <label class="tg" style="margin:0"><input type="checkbox" id="auto" onchange="setAuto(this.checked)"><span></span></label></div>
 <input id="faceHex" type="color" value="#7b5cf0" oninput="live()">
</section>

<section class="card" id="s-fun"><h2><span class="ic"><svg viewBox="0 0 24 24"><path d="M12 3l2.6 5.4 5.9.8-4.3 4.1 1 5.8L12 16.4 6.8 19.1l1-5.8L3.5 9.2l5.9-.8z"/></svg></span>Emoji &amp; Stickers</h2>
 <div class="now" id="now"><span id="nowTxt"></span><button type="button" onclick="stopShow()">Stop</button></div>
 <div class="hint" style="margin:0 0 8px">Tap one to show it on the display. Tap the display (or Stop) to go back.</div>
 <div class="durs" id="durs"><button data-d="10">10 s</button><button data-d="30" class="on">30 s</button><button data-d="60">1 min</button><button data-d="0">Until stop</button></div>
 <div class="sub2">Emojis</div>
 <div class="tiles" id="emojis"></div>
 <div class="sub2"><span>Stickers</span><span id="stInfo"></span></div>
 <div class="tiles" id="stickers"></div>
 <div class="add"><label for="tgsIn">+ Add stickers (.tgs)</label><input id="tgsIn" type="file" accept=".tgs" multiple style="display:none" onchange="addStickers(this.files)"></div>
 <div class="prog" id="prog"></div>
 <div class="store"><i id="storeBar" style="width:0"></i></div>
</section>

<section class="card" id="s-display"><h2><span class="ic"><svg viewBox="0 0 24 24"><circle cx="12" cy="12" r="4"/><path d="M12 2v2M12 20v2M4.9 4.9l1.4 1.4M17.7 17.7l1.4 1.4M2 12h2M20 12h2M4.9 19.1l1.4-1.4M17.7 6.3l1.4-1.4"/></svg></span>Display</h2>
 <label>Time zone</label><select id="tz"></select>
 <label>Brightness <span id="bv" style="color:var(--txt)"></span></label>
 <input id="bright" type="range" min="20" max="255" oninput="bv.textContent=Math.round(this.value/2.55)+'%';live()">
</section>
</main>

<div class="dock"><div>
 <div id="msg">Face, colour and brightness apply instantly. Wi-Fi and printer need Save.</div>
 <button class="grad save" onclick="save()">Save &amp; restart</button>
 <nav id="nav">
  <a href="#s-home" class="on"><svg viewBox="0 0 24 24"><path d="M4 11l8-7 8 7v9H4z"/></svg></a>
  <a href="#s-wifi"><svg viewBox="0 0 24 24"><path d="M2 8.8a15 15 0 0 1 20 0M5 12.5a10 10 0 0 1 14 0M8.5 16.1a5 5 0 0 1 7 0"/></svg></a>
  <a href="#s-printer"><svg viewBox="0 0 24 24"><rect x="4" y="3" width="16" height="18" rx="2"/><path d="M4 8h16"/></svg></a>
  <a href="#s-face"><svg viewBox="0 0 24 24"><circle cx="12" cy="12" r="9"/><path d="M9 10h.01M15 10h.01M8.5 15a5 5 0 0 0 7 0"/></svg></a>
  <a href="#s-fun"><svg viewBox="0 0 24 24"><path d="M12 3l2.6 5.4 5.9.8-4.3 4.1 1 5.8L12 16.4 6.8 19.1l1-5.8L3.5 9.2l5.9-.8z"/></svg></a>
  <a href="#s-display"><svg viewBox="0 0 24 24"><circle cx="12" cy="12" r="4"/><path d="M12 2v2M12 20v2M2 12h2M20 12h2"/></svg></a>
 </nav>
</div></div>

<script src="/lottie.js"></script>
<script>
const $=id=>document.getElementById(id);let C={},face=0,auto=true,t;
// clock ticks on the gauge
(()=>{let g='';for(let i=0;i<12;i++){const a=i*30*Math.PI/180,r1=68,r2=i%3?71:73;g+=`<line x1="${100+r1*Math.cos(a)}" y1="${100+r1*Math.sin(a)}" x2="${100+r2*Math.cos(a)}" y2="${100+r2*Math.sin(a)}" stroke="#6d6680" stroke-width="2" stroke-linecap="round"/>`}$('ticks').innerHTML=g})();
function tzLabel(s){const sg=s<0?'-':'+',a=Math.abs(s),h=Math.floor(a/3600),m=Math.floor(a%3600/60);return 'UTC'+sg+String(h).padStart(2,'0')+':'+String(m).padStart(2,'0')}
for(let s=-12*3600;s<=14*3600;s+=1800){const o=document.createElement('option');o.value=s;o.textContent=tzLabel(s)+(s==19800?'  India':'');$('tz').appendChild(o)}
function eyeCol(sel){return sel?'#ffffff':(auto?'#a68bff':$('faceHex').value)}
function drawFace(cv,i,sel){const g=cv.getContext('2d'),W=cv.width=240,H=cv.height=120,c=eyeCol(sel);g.fillStyle=sel?'rgba(0,0,0,.18)':'#15121c';g.fillRect(0,0,W,H);g.fillStyle=c;
 const rr=(x,y,w,h,r)=>{g.beginPath();g.roundRect(x,y,w,h,r);g.fill()},bg=sel?'#5b42c9':'#15121c';
 if(i==0){rr(58,25,44,70,14);rr(138,25,44,70,14)}
 else if(i==1){[80,160].forEach(x=>{g.fillStyle=c;g.beginPath();g.arc(x,60,32,0,7);g.fill();g.fillStyle=sel?'#7b5cf0':'#fff';g.beginPath();g.arc(x-10,49,8,0,7);g.fill();g.beginPath();g.arc(x+10,71,4,0,7);g.fill()})}
 else if(i==2){g.strokeStyle=sel?'rgba(255,255,255,.5)':'#4a4458';g.lineWidth=3;g.beginPath();g.roundRect(22,24,196,72,22);g.stroke();g.fillStyle=c;rr(64,40,42,40,6);rr(134,40,42,40,6);g.fillStyle=bg;for(let y=42;y<80;y+=6)g.fillRect(62,y,120,2)}
 else if(i==3){[76,164].forEach(x=>{g.fillStyle=c;g.beginPath();g.ellipse(x,60,38,25,0,0,7);g.fill();g.fillStyle=bg;g.beginPath();g.ellipse(x,60,5,21,0,0,7);g.fill()})}
 else if(i==4){g.beginPath();g.arc(120,60,48,0,7);g.fill();g.fillStyle=bg;g.beginPath();g.arc(120,60,22,0,7);g.fill();g.fillStyle=c;g.beginPath();g.arc(111,51,6,0,7);g.fill()}
 else if(i==5){const sh=['.####.','######','######','######','.####.'];[62,136].forEach(ox=>sh.forEach((r,y)=>[...r].forEach((ch,x)=>{if(ch=='#'){g.fillStyle=(x==2||x==3)&&(y==1||y==2)?bg:c;g.fillRect(ox+x*7,25+y*14,6,13)}})))}}
function renderFaces(){const f=$('faces');f.innerHTML='';(C.faces||[]).forEach((n,i)=>{const d=document.createElement('div');d.className='face'+(i==face?' sel':'');const cv=document.createElement('canvas');drawFace(cv,i,i==face);d.appendChild(cv);d.append(n);d.onclick=()=>{face=i;renderFaces();live()};f.appendChild(d)})}
function setAuto(a){auto=!!a;$('auto').checked=auto;$('faceHex').style.display=auto?'none':'block';renderFaces();live()}
function form(o){return Object.entries(o).map(([k,v])=>encodeURIComponent(k)+'='+encodeURIComponent(v)).join('&')}
function post(u,o){return fetch(u,{method:'POST',headers:{'Content-Type':'application/x-www-form-urlencoded'},body:form(o)})}
function look(){return{face,faceAuto:auto?1:0,faceHex:$('faceHex').value,bright:$('bright').value}}
let ready=false;function live(){if(!ready)return;clearTimeout(t);t=setTimeout(()=>{post('/live',look()).then(()=>{$('msg').textContent='✓ Applied and saved — no restart needed'});renderFaces()},150)}
async function load(){C=await (await fetch('/config')).json();$('ssid').value=C.ssid;$('ip').value=C.ip;$('serial').value=C.serial;
 $('pass').placeholder=C.hasPass?'(unchanged)':'';$('code').placeholder=C.hasCode?'(unchanged)':'8 characters';$('tz').value=C.tz;
 $('bright').value=C.bright;$('bv').textContent=Math.round(C.bright/2.55)+'%';$('faceHex').value=C.faceHex;face=C.face;
 setAuto(C.faceAuto);renderFaces();ready=true}
function hm(m){if(m<=0)return '';const h=Math.floor(m/60),mm=m%60;return (h?h+' hr ':'')+mm+' m left'}
async function status(){try{const s=await (await fetch('/status')).json();
 const rc={'-4':'printer not answering','-2':'printer not reachable','-1':'disconnected',4:'wrong access code',5:'not authorised'};
 $('dW').className='dot'+(s.wifi?' on':'');$('cW').textContent=s.wifi?'Wi-Fi '+s.ip:'Wi-Fi not connected';
 $('dP').className='dot'+(s.mqtt?' on':'');$('cP').textContent=s.mqtt?'Printer connected':(s.mqttRc==0?'Printer connecting…':(rc[s.mqttRc]||'error '+s.mqttRc));
 const printing=s.state=='RUNNING'||s.state=='PAUSE',p=printing?s.percent:(s.state=='FINISH'?100:0);
 $('arcP').setAttribute('stroke-dasharray',(528*p/100)+' 528');
 $('arcN').setAttribute('stroke-dasharray',(390*Math.min(1,s.nozzle/300))+' 390');
 $('gPct').textContent=s.mqtt?(printing||s.state=='FINISH'?p+'%':'Idle'):'--';
 $('gSub').innerHTML=!s.mqtt?'waiting for printer':printing?(s.state=='PAUSE'?'Paused':hm(s.remain))+(s.total?'<br>layer '+s.layer+' / '+s.total:''):(s.state=='FINISH'?'Print finished':'Ready');
 $('tN').textContent=s.nozzle+'°';$('tNt').textContent=s.nozzleT>0?' / '+s.nozzleT+'°':'';
 $('tB').textContent=s.bed+'°';$('tBt').textContent=s.bedT>0?' / '+s.bedT+'°':''}catch(e){}}
async function scan(){$('msg').textContent='Scanning…';const l=await (await fetch('/scan')).json();const d=$('nets');d.innerHTML='';
 [...new Map(l.sort((a,b)=>b.rssi-a.rssi).map(n=>[n.ssid,n])).values()].forEach(n=>{if(!n.ssid)return;const o=document.createElement('option');o.value=n.ssid;o.label=n.rssi+' dBm';d.appendChild(o)});
 $('msg').textContent=l.length+' networks found — tap the name box to pick one.';$('ssid').focus()}
async function save(){const o=Object.assign(look(),{ssid:$('ssid').value,pass:$('pass').value,ip:$('ip').value.trim(),serial:$('serial').value.trim(),code:$('code').value.trim(),tz:$('tz').value});
 $('msg').textContent=await (await post('/save',o)).text()+' Then open http://bamburetina.local'}
// bottom nav highlights the section in view
const links=[...document.querySelectorAll('nav a')];
const io=new IntersectionObserver(es=>es.forEach(e=>{if(e.isIntersecting)links.forEach(a=>a.classList.toggle('on',a.getAttribute('href')=='#'+e.target.id))}),{rootMargin:'-40% 0px -55% 0px'});
document.querySelectorAll('section').forEach(sec=>io.observe(sec));
links.forEach(a=>a.onclick=ev=>{ev.preventDefault();document.querySelector(a.getAttribute('href')).scrollIntoView({behavior:'smooth'})});
setInterval(()=>{const d=new Date();$('clock').textContent=d.toLocaleTimeString([], {hour:'2-digit',minute:'2-digit'})},1000);

// ================= Emoji & Stickers =================
let dur=30, EM=[], ST=[], playing='';
document.querySelectorAll('#durs button').forEach(b=>b.onclick=()=>{dur=+b.dataset.d;document.querySelectorAll('#durs button').forEach(x=>x.classList.toggle('on',x==b))});
// --- emoji drawing (same designs as the display, in display coordinates 466x466) ---
function fArc(g,cx,cy,r1,r2,a0,a1,c){g.fillStyle=c;g.beginPath();g.arc(cx,cy,r1,a0*Math.PI/180,a1*Math.PI/180);g.arc(cx,cy,Math.max(r2,0.1),a1*Math.PI/180,a0*Math.PI/180,true);g.closePath();g.fill()}
function fEl(g,x,y,rx,ry,c){g.fillStyle=c;g.beginPath();g.ellipse(x,y,Math.max(rx,.5),Math.max(ry,.5),0,0,7);g.fill()}
function fC(g,x,y,r,c){fEl(g,x,y,r,r,c)}
function tL(g,x0,y0,x1,y1,w,c){g.strokeStyle=c;g.lineWidth=w;g.lineCap='round';g.beginPath();g.moveTo(x0,y0);g.lineTo(x1,y1);g.stroke()}
function hrt(g,x,y,s,c){fC(g,x-s/2,y-s/4,s/2+1,c);fC(g,x+s/2,y-s/4,s/2+1,c);g.fillStyle=c;g.beginPath();g.moveTo(x-s,y-s/8);g.lineTo(x+s,y-s/8);g.lineTo(x,y+s);g.fill()}
function drawEmoji(g,id,t,size){
 g.setTransform(size/466,0,0,size/466,0,0);g.fillStyle='#000';g.fillRect(0,0,466,466);
 const YEL='rgb(255,204,40)',INK='rgb(70,40,20)',MOUTH='rgb(150,30,40)',TONG='rgb(255,110,130)',TEAR='rgb(90,180,255)',W='#fff';
 let cx=233,cy=233+Math.sin(t*3)*6,face=YEL,rim='rgb(232,150,20)';
 if(id==7){const k=.55+.45*(.5+.5*Math.sin(t*6));face=`rgb(255,${204-150*k|0},${40-30*k|0})`;rim='rgb(200,40,20)';cx+=Math.sin(t*40)*3}
 if(id==9)cx+=Math.sin(t*2.5)*14;
 fC(g,cx,cy,196,rim);fC(g,cx,cy,186,face);fEl(g,cx-70,cy-120,52,22,'rgb(255,232,140)');
 const bl=t%3.2,open=bl>3?Math.abs(bl-3.1)/.1:1,ex=68,ey=cy-42;
 const oval=(rx,ry)=>{const h=Math.max(3,ry*open);fEl(g,cx-ex,ey,rx,h,INK);fEl(g,cx+ex,ey,rx,h,INK);if(open>.6){fC(g,cx-ex-rx/3,ey-ry/3,rx/3,W);fC(g,cx+ex-rx/3,ey-ry/3,rx/3,W)}};
 const smile=(y,r,w)=>fArc(g,cx,y,r,r-w,25,155,INK);
 if(id==0){oval(18,30);smile(cy+10,112,14);fEl(g,cx-120,cy+40,26,14,'rgb(255,150,120)');fEl(g,cx+120,cy+40,26,14,'rgb(255,150,120)')}
 else if(id==1){cy-=Math.abs(Math.sin(t*9))*8;fArc(g,cx-ex,ey+12,32,20,200,340,INK);fArc(g,cx+ex,ey+12,32,20,200,340,INK);fArc(g,cx,cy+20,110,0,0,180,MOUTH);g.fillStyle=W;g.fillRect(cx-110,cy+16,220,14);fEl(g,cx,cy+105,48,22,TONG);const ty=cy-30+(t*60%120);fC(g,cx-150,ty,10,TEAR);fC(g,cx+150,ty,10,TEAR)}
 else if(id==2){fEl(g,cx-ex,ey,18,Math.max(3,30*open),INK);fArc(g,cx+ex,ey+12,32,20,200,340,INK);smile(cy+10,112,14);fEl(g,cx+40,cy+112,26,20+4*Math.sin(t*5),TONG)}
 else if(id==3){const s=34+6*Math.sin(t*7);hrt(g,cx-ex,ey,s,'rgb(240,40,70)');hrt(g,cx+ex,ey,s,'rgb(240,40,70)');smile(cy+10,112,14);for(let k=0;k<3;k++){const u=(t*.6+k/3)%1;hrt(g,cx+150-k*140,cy+140-u*330,12+k*3,'rgb(255,90,120)')}}
 else if(id==4){const p=1+.06*Math.sin(t*8);fC(g,cx-ex,ey,40*p,W);fC(g,cx+ex,ey,40*p,W);fC(g,cx-ex,ey,18,INK);fC(g,cx+ex,ey,18,INK);fArc(g,cx-ex,ey-30,62,50,220,320,INK);fArc(g,cx+ex,ey-30,62,50,220,320,INK);fEl(g,cx,cy+90,34,44*p,MOUTH)}
 else if(id==5){oval(16,26);tL(g,cx-ex-34,ey-38,cx-ex+22,ey-56,10,INK);tL(g,cx+ex+34,ey-38,cx+ex-22,ey-56,10,INK);fArc(g,cx,cy+150,80,66,215,325,INK);const ty=ey+30+(t*70%150);fC(g,cx+ex+6,ty,12,TEAR);g.fillStyle=TEAR;g.beginPath();g.moveTo(cx+ex-5,ty-4);g.lineTo(cx+ex+17,ty-4);g.lineTo(cx+ex+6,ty-24);g.fill()}
 else if(id==6){fArc(g,cx-ex,ey-6,30,19,20,160,INK);fArc(g,cx+ex,ey-6,30,19,20,160,INK);for(const sd of[-1,1]){g.fillStyle=TEAR;g.beginPath();g.roundRect(cx+sd*ex-12,ey+18,24,150,12);g.fill();fC(g,cx+sd*ex,ey+30+(t*120%140),8,'rgb(200,235,255)')}const w=6*Math.sin(t*10);fEl(g,cx,cy+110,70+w,34-w/2,MOUTH)}
 else if(id==7){fEl(g,cx-ex,ey+10,16,22,INK);fEl(g,cx+ex,ey+10,16,22,INK);tL(g,cx-ex-40,ey-40,cx-ex+30,ey-12,16,INK);tL(g,cx+ex+40,ey-40,cx+ex-30,ey-12,16,INK);fArc(g,cx,cy+150,76,60,220,320,INK)}
 else if(id==8){tL(g,cx-ex-30,ey+6,cx-ex+30,ey+6,10,INK);tL(g,cx+ex-30,ey+6,cx+ex+30,ey+6,10,INK);const mo=14+6*Math.sin(t*2);fEl(g,cx,cy+90,mo,mo+4,MOUTH);for(let k=0;k<3;k++){const u=(t*.45+k/3)%1,c=120+135*(1-u)|0;g.fillStyle=`rgb(${c},${c},255)`;g.font=`bold ${(3+u*4)*8|0}px sans-serif`;g.fillText('Z',cx+90+u*70,cy-60-u*150+(3+u*4)*7)}}
 else if(id==9){for(const sd of[-1,1])for(let a=0;a<4*Math.PI;a+=.12){const r=a*3.4,an=a+t*6*sd;fC(g,cx+sd*ex+Math.cos(an)*r,ey+Math.sin(an)*r,4,INK)}for(let x=-70;x<70;x+=4)fC(g,cx+x,cy+100+Math.sin(x*.09+t*6)*10,6,INK)}
 else if(id==10){const D='rgb(20,20,25)';g.fillStyle=D;g.beginPath();g.roundRect(cx-ex-52,ey-32,104,70,24);g.roundRect(cx+ex-52,ey-32,104,70,24);g.fill();tL(g,cx-20,ey-10,cx+20,ey-10,10,D);tL(g,cx-ex-140,ey-20,cx-ex-52,ey-14,8,D);tL(g,cx+ex+140,ey-20,cx+ex+52,ey-14,8,D);const gx=(t*80%200)-50;if(gx>-40&&gx<40){tL(g,cx-ex+gx-10,ey+20,cx-ex+gx+10,ey-20,6,W);tL(g,cx+ex+gx-10,ey+20,cx+ex+gx+10,ey-20,6,W)}fArc(g,cx+20,cy+20,90,76,30,120,INK)}
 g.setTransform(1,0,0,1,0,0)}
// --- tiles ---
const tileAnims=[];   // {cv, draw(t)}
function makeTile(name,onPlay,onDel){const d=document.createElement('div');d.className='tile';const cv=document.createElement('canvas');cv.width=cv.height=150;d.appendChild(cv);d.append(name);d.onclick=onPlay;
 if(onDel){const x=document.createElement('button');x.className='x';x.textContent='×';x.onclick=e=>{e.stopPropagation();onDel()};d.appendChild(x)}d.dataset.name=name;return{d,cv}}
function renderEmojis(){const el=$('emojis');el.innerHTML='';EM.forEach((n,i)=>{const{d,cv}=makeTile(n,()=>play({type:'emoji',id:i},n));el.appendChild(d);const g=cv.getContext('2d');tileAnims.push({cv,draw:t=>drawEmoji(g,i,t+i*.37,150)})})}
const animCache={};
async function tgsToAnim(src){const blob=src instanceof Blob?src:await (await fetch(src)).blob();const txt=await new Response(blob.stream().pipeThrough(new DecompressionStream('gzip'))).text();return JSON.parse(txt)}
function lottieTile(cv,anim){const g=cv.getContext('2d');return{cv,draw:t=>{const n=anim.op-anim.ip,f=anim.ip+((t*anim.fr)%n);renderLottie(g,anim,f,150);g.globalCompositeOperation='destination-over';g.fillStyle='#0c0a12';g.fillRect(0,0,150,150);g.globalCompositeOperation='source-over'}}}
async function loadStickers(){let j;try{j=await (await fetch('/stickers')).json()}catch(e){return}
 EM=j.emojis||EM;if(!$('emojis').children.length)renderEmojis();playing=j.showing||'';markPlaying();
 if(!j.ok){$('stInfo').textContent='storage not available';return}
 $('storeBar').style.width=(100*j.used/j.total).toFixed(1)+'%';$('stInfo').textContent=(j.used/1048576).toFixed(1)+' / '+(j.total/1048576).toFixed(1)+' MB';
 const names=j.items.map(i=>i.name).sort();if(names.join()==ST.join())return;ST=names;
 for(let k=tileAnims.length-1;k>=0;k--)if(tileAnims[k].st)tileAnims.splice(k,1);
 const el=$('stickers');el.innerHTML='';if(!names.length)el.innerHTML='<div class="hint" style="grid-column:1/-1">No stickers yet — add your .tgs files below.</div>';
 for(const n of names){const{d,cv}=makeTile(n,()=>play({type:'sticker',name:n},n),()=>delSticker(n));el.appendChild(d);
  try{const a=animCache[n]||(animCache[n]=await tgsToAnim('/st/'+n+'.tgs'));const ta=lottieTile(cv,a);ta.st=1;tileAnims.push(ta)}catch(e){}}
 markPlaying()}
function markPlaying(){document.querySelectorAll('.tile').forEach(t=>t.classList.toggle('play',t.dataset.name==playing));$('now').classList.toggle('on',!!playing);$('nowTxt').textContent=playing?'Showing on display: '+playing:''}
async function play(o,name){o.dur=dur;const r=await post('/play',o);$('msg').textContent=r.ok?'▶ '+name+' on the display':await r.text();playing=r.ok?name:'';markPlaying()}
async function stopShow(){await post('/stop',{});playing='';markPlaying()}
async function delSticker(n){if(!confirm('Delete sticker "'+n+'"?'))return;await post('/stdel',{name:n});delete animCache[n];ST=[];loadStickers()}
let last=0;function loop(ts){if(ts-last>50){last=ts;const t=ts/1000;for(const a of tileAnims){const r=a.cv.getBoundingClientRect();if(r.bottom>0&&r.top<innerHeight)a.draw(t)}}requestAnimationFrame(loop)}requestAnimationFrame(loop);
// --- converter: .tgs -> RBN1 (64-colour palette + delta RLE), done on the phone ---
function medianCut(hist,K){let cols=[];for(let k=1;k<32768;k++)if(hist[k])cols.push([k>>10,(k>>5)&31,k&31,hist[k]]);
 let boxes=[cols];const rng=b=>{let mn=[99,99,99],mx=[-1,-1,-1];for(const c of b)for(let i=0;i<3;i++){mn[i]=Math.min(mn[i],c[i]);mx[i]=Math.max(mx[i],c[i])}return mx.map((v,i)=>v-mn[i])};
 const cnt=b=>b.reduce((s,c)=>s+c[3],0);
 while(boxes.length<K){let bi=-1,bs=-1,bc=0;boxes.forEach((b,i)=>{if(b.length<2)return;const r=rng(b),m=Math.max(...r),sc=m*Math.sqrt(cnt(b));if(sc>bs){bs=sc;bi=i;bc=r.indexOf(m)}});if(bi<0)break;
  const b=boxes[bi].sort((x,y)=>x[bc]-y[bc]);const half=cnt(b)/2;let acc=0,cut=1;for(let i=0;i<b.length-1;i++){acc+=b[i][3];if(acc>=half){cut=i+1;break}}
  boxes.splice(bi,1,b.slice(0,cut),b.slice(cut))}
 return boxes.filter(b=>b.length).map(b=>{const n=cnt(b);return[0,1,2].map(i=>Math.round(b.reduce((s,c)=>s+c[i]*c[3],0)/n*255/31))})}
function encDelta(cur,prev){const out=[],n=cur.length;let i=0;
 while(i<n){if(cur[i]==prev[i]){let j=i;while(j<n&&cur[j]==prev[j])j++;let L=j-i;while(L>=64){const m=Math.min(L>>6,64);out.push(0xC0+m-1);L-=m*64}if(L)out.push(L-1);i=j;continue}
  let j=i;while(j<n&&cur[j]==cur[i]&&j-i<64&&!(cur[j]==prev[j]&&j>i))j++;
  if(j-i>=3){out.push(0x40+(j-i)-1,cur[i]);i=j;continue}
  let k=i;while(k<n&&k-i<64){if(cur[k]==prev[k])break;if(k+2<n&&cur[k]==cur[k+1]&&cur[k+1]==cur[k+2])break;k++}
  if(k==i)k=i+1;out.push(0x80+(k-i)-1);for(let q=i;q<k;q++)out.push(cur[q]);i=k}
 return out}
async function convertTGS(anim,onp,S=300,FPS=20){const step=anim.fr/FPS,times=[];for(let f=anim.ip;f<anim.op;f+=step)times.push(f);
 const cv=document.createElement('canvas');cv.width=cv.height=S;const g=cv.getContext('2d',{willReadFrequently:true});
 const hist=new Uint32Array(32768),frames=[];
 for(let i=0;i<times.length;i++){renderLottie(g,anim,times[i],S);const d=g.getImageData(0,0,S,S).data,k=new Uint16Array(S*S);
  for(let p=0;p<S*S;p++){const a=d[p*4+3]/255,r=d[p*4]*a,gg=d[p*4+1]*a,b=d[p*4+2]*a;const key=((r>>3)<<10)|((gg>>3)<<5)|(b>>3);k[p]=key;hist[key]++}
  frames.push(k);onp(0.6*i/times.length);if(i%4==0)await new Promise(r=>setTimeout(r,0))}
 const pal=[[0,0,0],...medianCut(hist,63)];const lut=new Int16Array(32768).fill(-1);lut[0]=0;
 const near=key=>{const r=(key>>10)*255/31,gg=((key>>5)&31)*255/31,b=(key&31)*255/31;let bi=0,bd=1e9;for(let i=0;i<pal.length;i++){const dr=pal[i][0]-r,dg=pal[i][1]-gg,db=pal[i][2]-b,dd=dr*dr*.3+dg*dg*.59+db*db*.11;if(dd<bd){bd=dd;bi=i}}return bi};
 let prev=new Uint8Array(S*S);const chunks=[],ofs=[0];
 for(let i=0;i<frames.length;i++){const cur=new Uint8Array(S*S),k=frames[i];for(let p=0;p<S*S;p++){let v=lut[k[p]];if(v<0)v=lut[k[p]]=near(k[p]);cur[p]=v}
  const e=encDelta(cur,prev);chunks.push(e);ofs.push(ofs[ofs.length-1]+e.length);prev=cur;onp(0.6+0.35*i/frames.length);if(i%4==0)await new Promise(r=>setTimeout(r,0))}
 const N=frames.length,hdr=12+128+(N+1)*4,buf=new ArrayBuffer(hdr+ofs[N]),dv=new DataView(buf),u8=new Uint8Array(buf);
 u8.set([82,66,78,49]);dv.setUint16(4,S,true);dv.setUint16(6,S,true);dv.setUint16(8,N,true);dv.setUint16(10,Math.round(1000/FPS),true);
 for(let i=0;i<64;i++){const c=pal[i]||[0,0,0];dv.setUint16(12+i*2,((c[0]&0xF8)<<8)|((c[1]&0xFC)<<3)|(c[2]>>3),true)}
 for(let i=0;i<=N;i++)dv.setUint32(140+i*4,ofs[i],true);
 let o=hdr;for(const c of chunks){u8.set(c,o);o+=c.length}
 return u8}
async function addStickers(files){for(const f of files){const name=f.name.replace(/\.tgs$/i,'').toLowerCase().replace(/[^a-z0-9_-]/g,'').slice(0,24)||'sticker';
  try{$('prog').textContent='Reading '+f.name+'…';const anim=await tgsToAnim(f);
   const bin=await convertTGS(anim,p=>$('prog').textContent='Converting '+name+'… '+Math.round(p*100)+'%');
   $('prog').textContent='Uploading '+name+' ('+Math.round(bin.length/1024)+' KB)…';
   const fd=new FormData();fd.append('tgs',f,name+'.tgs');fd.append('rbn',new Blob([bin]),name+'.rbn');
   const r=await fetch('/stupload?name='+encodeURIComponent(name),{method:'POST',body:fd});
   $('prog').textContent=r.ok?'✓ '+name+' added':'Upload failed for '+name;animCache[name]=anim}
  catch(e){$('prog').textContent='Could not convert '+f.name+': '+e.message}}
 $('tgsIn').value='';ST=[];loadStickers()}
loadStickers();setInterval(loadStickers,5000);
load();status();setInterval(status,3000);
</script></body></html>)rawliteral";
