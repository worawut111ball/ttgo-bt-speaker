#pragma once

const char INDEX_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="th">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width,initial-scale=1,user-scalable=no">
<title>TTGO Speaker</title>
<style>
*{margin:0;padding:0;box-sizing:border-box}
body{font-family:-apple-system,sans-serif;background:#0a0a0f;color:#e0e0e0;
  min-height:100vh;display:flex;flex-direction:column;align-items:center;padding:16px}
.card{background:#16161e;border-radius:16px;padding:20px;margin:8px 0;width:100%;max-width:400px;
  box-shadow:0 4px 24px rgba(0,0,0,.4)}
h1{font-size:1.4em;text-align:center;margin-bottom:4px;color:#fff}
.sub{text-align:center;font-size:.8em;color:#888;margin-bottom:12px}
.status{display:flex;align-items:center;gap:8px;justify-content:center;margin:8px 0}
.dot{width:10px;height:10px;border-radius:50%;background:#555;transition:.3s}
.dot.on{background:#4caf50;box-shadow:0 0 8px #4caf50}
.dot.bt{background:#2196f3;box-shadow:0 0 8px #2196f3}
.meta{text-align:center;font-size:.85em;color:#aaa;min-height:20px;margin:4px 0}
.vu-wrap{height:32px;background:#1a1a24;border-radius:8px;overflow:hidden;margin:12px 0;position:relative}
.vu-bar{height:100%;width:0%;border-radius:8px;transition:width .08s linear}
.vu-peak{position:absolute;top:0;height:100%;width:3px;background:#fff;border-radius:2px;transition:left .08s}
.vu-label{position:absolute;right:8px;top:50%;transform:translateY(-50%);font-size:.75em;color:#888}
label{display:flex;justify-content:space-between;align-items:center;font-size:.85em;margin:10px 0 4px}
label span{color:#888}
input[type=range]{-webkit-appearance:none;width:100%;height:6px;border-radius:3px;
  background:#2a2a3a;outline:none;margin:4px 0 12px}
input[type=range]::-webkit-slider-thumb{-webkit-appearance:none;width:22px;height:22px;
  border-radius:50%;background:#7c4dff;cursor:pointer;box-shadow:0 2px 8px rgba(124,77,255,.4)}
.modes{display:grid;grid-template-columns:1fr 1fr;gap:8px;margin:8px 0}
.mode-btn{padding:10px;border:2px solid #2a2a3a;border-radius:10px;background:transparent;
  color:#ccc;font-size:.8em;cursor:pointer;transition:.2s;text-align:center}
.mode-btn.active{border-color:#7c4dff;color:#fff;background:rgba(124,77,255,.15)}
.mode-btn:hover{border-color:#7c4dff80}
.btn-row{display:flex;gap:8px;margin-top:12px}
.btn{flex:1;padding:12px;border:none;border-radius:10px;font-size:.9em;cursor:pointer;
  font-weight:600;transition:.2s}
.btn-mute{background:#2a2a3a;color:#e0e0e0}
.btn-mute.muted{background:#f44336;color:#fff}
.eq-row{display:flex;gap:4px;justify-content:center;align-items:flex-end;height:60px;margin:8px 0}
.eq-bar{width:8px;border-radius:4px 4px 0 0;background:linear-gradient(to top,#7c4dff,#ff4081);
  transition:height .1s;min-height:2px}
</style>
</head>
<body>
<div class="card">
  <h1>TTGO Speaker</h1>
  <div class="sub">Bluetooth Audio + LED Reactive</div>
  <div class="status">
    <div class="dot" id="dotBt"></div>
    <span id="btStatus">Disconnected</span>
  </div>
  <div class="meta" id="songInfo">-</div>
  <div class="eq-row" id="eqBars"></div>
  <div class="vu-wrap">
    <div class="vu-bar" id="vuBar"></div>
    <div class="vu-peak" id="vuPeak" style="left:0%"></div>
    <div class="vu-label" id="vuLabel">0%</div>
  </div>
</div>

<div class="card">
  <label>Volume <span id="volVal">63</span></label>
  <input type="range" id="volume" min="0" max="63" value="63">
  <label>LED Brightness <span id="brVal">80</span></label>
  <input type="range" id="brightness" min="0" max="255" value="80">
  <div class="btn-row">
    <button class="btn btn-mute" id="muteBtn" onclick="toggleMute()">MUTE</button>
  </div>
</div>

<div class="card">
  <label>LED Mode</label>
  <div class="modes">
    <button class="mode-btn active" data-mode="0" onclick="setMode(0)">Rainbow VU</button>
    <button class="mode-btn" data-mode="1" onclick="setMode(1)">Classic VU</button>
    <button class="mode-btn" data-mode="2" onclick="setMode(2)">Beat Pulse</button>
    <button class="mode-btn" data-mode="3" onclick="setMode(3)">Off</button>
  </div>
</div>

<script>
let ws, muted=false, reconTimer;
const NUM_EQ=16;

const eqBars=document.getElementById('eqBars');
for(let i=0;i<NUM_EQ;i++){
  const b=document.createElement('div');
  b.className='eq-bar';
  b.style.height='2px';
  eqBars.appendChild(b);
}

function connect(){
  ws=new WebSocket('ws://'+location.hostname+':81/');
  ws.onopen=()=>{console.log('WS connected')};
  ws.onclose=()=>{setTimeout(connect,2000)};
  ws.onmessage=(e)=>{
    try{
      const d=JSON.parse(e.data);
      if(d.t==='vu'){
        const pct=Math.min(100,d.level*300);
        const peak=Math.min(100,d.peak*300);
        const bar=document.getElementById('vuBar');
        const pk=document.getElementById('vuPeak');
        bar.style.width=pct+'%';
        bar.style.background=pct<60?'linear-gradient(90deg,#4caf50,#8bc34a)':
          pct<80?'linear-gradient(90deg,#ff9800,#ffc107)':'linear-gradient(90deg,#f44336,#ff5722)';
        pk.style.left=peak+'%';
        document.getElementById('vuLabel').textContent=Math.round(pct)+'%';
        // EQ bars
        const bars=eqBars.children;
        for(let i=0;i<NUM_EQ;i++){
          const h=Math.max(2, (d.level * (0.5+Math.random()*0.5)) * 60);
          bars[i].style.height=h+'px';
        }
      }
      if(d.t==='status'){
        const dot=document.getElementById('dotBt');
        const st=document.getElementById('btStatus');
        if(d.bt){dot.className='dot bt';st.textContent='Connected';}
        else{dot.className='dot';st.textContent='Disconnected';}
      }
      if(d.t==='meta'){
        document.getElementById('songInfo').textContent=d.title||'-';
      }
    }catch(err){}
  };
}
connect();

function send(cmd){if(ws&&ws.readyState===1)ws.send(cmd);}

document.getElementById('volume').addEventListener('input',function(){
  document.getElementById('volVal').textContent=this.value;
  send('V'+this.value);
});
document.getElementById('brightness').addEventListener('input',function(){
  document.getElementById('brVal').textContent=this.value;
  send('B'+this.value);
});

function toggleMute(){
  muted=!muted;
  const btn=document.getElementById('muteBtn');
  btn.className=muted?'btn btn-mute muted':'btn btn-mute';
  btn.textContent=muted?'UNMUTE':'MUTE';
  send('M'+(muted?'1':'0'));
}

function setMode(m){
  document.querySelectorAll('.mode-btn').forEach(b=>b.classList.remove('active'));
  document.querySelector('[data-mode="'+m+'"]').classList.add('active');
  send('L'+m);
}
</script>
</body>
</html>
)rawliteral";
