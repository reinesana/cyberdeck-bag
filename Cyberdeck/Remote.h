#pragma once

const char remotePage[] PROGMEM = R"html(<!doctype html>
<html lang="en"><meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>Cyberdeck / Pocket remote</title>
<style>
*{box-sizing:border-box}body{background:#110e23;color:#faf8ff;font:16px system-ui;margin:22px auto;padding:0 16px;max-width:530px}
h1{letter-spacing:-1.5px;font-size:36px;margin:0}h2{font-size:20px;margin:4px 0 12px}
small,label,p{display:block;color:#cec5ed;line-height:1.45;font-size:14px}small{color:#91fbe5;margin:6px 0 16px}
section{background:#221e39;padding:16px;border:1px solid #41385c;border-radius:19px;margin:14px 0}
button,input{font:inherit;border-radius:12px;padding:12px;min-width:0;border:0;width:100%;background:#382f57;color:white}
button{cursor:pointer;font-weight:600}button:active,button.sel,.action{background:#ffade4;color:#241534}
nav,form{display:flex;gap:6px;margin:8px 0}form button{width:88px}input[type=file]{font-size:13px;margin:6px 0}
pre{font:15px/1.6 system-ui;white-space:pre-wrap;overflow-wrap:anywhere;color:#f3dcff}
audio,video{width:100%;margin-top:6px}video{max-height:240px;background:#141326}#error{color:#ffbfc7}
</style>
<h1>Cyberdeck</h1><small id="status" role="status">Connecting to bag...</small>
<nav><button data-key="c">Chat</button><button data-key="m">Music</button><button data-key="f">Feed</button></nav>
<div id="error" role="alert"></div>
<section><h2>Bag chat</h2><p>Everyone on this bag's Wi-Fi can read and reply. Use English letters, numbers and punctuation.</p>
<pre id="history"></pre>
<form id="chat"><input id="msg" placeholder="Message the bag" aria-label="Message" maxlength="60" required pattern="[ -~]+"><button class="action">Send</button></form>
<nav><button data-key="w">Wear last text</button><button data-key="+">Theme</button></nav></section>
<section><h2>Music</h2>
<label>Choose songs to play on this phone<input id="songs" type="file" accept="audio/*" multiple></label>
<div id="title"></div><audio controls id="player"></audio>
<nav><button id="prev">Previous</button><button id="next">Next</button></nav></section>
<section><h2>Clip feed</h2>
<label>Choose videos from your phone<input id="clips" type="file" accept="video/*" multiple></label>
<video playsinline controls muted loop id="video" hidden></video>
<nav><button id="up">Previous</button><button id="down">Next</button></nav>
<p>Keep this tab visible. The bag displays a muted, low-frame-rate preview of your clips.</p></section>
<section><h2>Keyboard bridge</h2>
<p>If your keypad pairs with your phone instead of the bag, enable this and leave this page open.</p>
<button id="bridge" aria-pressed="false">Forward keys: off</button></section>
<script>
const el=id=>document.getElementById(id), audio=el('player'), video=el('video');
const canvas=document.createElement('canvas'); canvas.width=160; canvas.height=192;
const ctx=canvas.getContext('2d');
let song=0,clip=0,mode='',old,frameAt=0,musicAt=0,inFlight=false;
const ascii=t=>t.replace(/[^\x20-\x7e]/g,'?').slice(0,60);
async function post(body){
  const res=await fetch('/sync',{method:'POST',headers:{'X-Cyberdeck':'1'},body});
  if(!res.ok) throw Error('Bag busy. Try again.');
  return (await res.text()).split('\n');
}
function error(e){el('error').textContent=e.message}
const key=k=>post('K'+k).catch(error);
let forwarding=false,queue=Promise.resolve();
el('bridge').onclick=()=>{
  forwarding=!forwarding;
  el('bridge').setAttribute('aria-pressed',forwarding);
  el('bridge').classList.toggle('sel',forwarding);
  el('bridge').textContent='Forward keys: '+(forwarding?'on':'off');
  el('bridge').blur();
};
document.addEventListener('keydown',e=>{
  if(!forwarding||e.target.matches('input,audio,video')||e.altKey||e.ctrlKey||e.metaKey)return;
  const special={ArrowRight:'R',ArrowLeft:'L',ArrowUp:'U',ArrowDown:'D',Enter:'E',
    Delete:'<',Backspace:'<',PageUp:'U',PageDown:'D',Tab:'R'};
  const code=special[e.key]||(/^[0-9+.-]$/.test(e.key)?e.key:'');
  if(!code)return;
  e.preventDefault();
  if(!e.repeat)queue=queue.then(()=>key(code));
});
document.querySelectorAll('[data-key]').forEach(b=>b.onclick=()=>key(b.dataset.key));
el('chat').onsubmit=async e=>{
  e.preventDefault();
  const text=el('msg').value.trim();
  if(!text)return;
  try{await post('C'+text);el('msg').value='';el('error').textContent=''}catch(e){error(e)}
};
function load(media,file){
  if(media.src)URL.revokeObjectURL(media.src);
  media.src=URL.createObjectURL(file);
  media.play().catch(()=>el('error').textContent='Tap Play in the player below.');
}
function track(step){
  const files=el('songs').files;
  if(!files.length)return;
  song=(song+step+files.length)%files.length;
  el('title').textContent=ascii(files[song].name.replace(/\.[^.]*$/,''));
  load(audio,files[song]);musicAt=0;
}
function show(step){
  const files=el('clips').files;
  if(!files.length)return;
  clip=(clip+step+files.length)%files.length;
  video.hidden=false;load(video,files[clip]);
}
el('songs').onchange=()=>{song=0;track(0);key('m')};
el('clips').onchange=()=>{clip=0;show(0);key('f')};
audio.onended=el('next').onclick=()=>track(1);
el('prev').onclick=()=>track(-1);
el('up').onclick=()=>show(-1);el('down').onclick=()=>show(1);
function jpeg(){
  const w=video.videoWidth,h=video.videoHeight,k=Math.max(160/w,192/h);
  ctx.drawImage(video,(160-w*k)/2,(192-h*k)/2,w*k,h*k);
  return new Promise(resolve=>canvas.toBlob(resolve,'image/jpeg',.46));
}
async function sync(){
  if(inFlight)return;
  inFlight=true;
  try{
    let request='S', now=Date.now();
    if(mode==='f'&&video.readyState>=2&&now-frameAt>=150){
      frameAt=now;
      const frame=await jpeg();
      if(frame&&frame.size<=12288)request=new Blob(['V',frame]);
    }else if(audio.src&&now-musicAt>=700){
      musicAt=now;
      const pct=Math.round(audio.currentTime*100/audio.duration)||0;
      request=`M${audio.paused?0:1} ${pct} ${el('title').textContent}`;
    }
    const [state,...log]=await post(request);
    const [screen,trackN,playN,clipN]=state.split(' ');
    const current=[Number(trackN),Number(playN),Number(clipN)];
    if(old){
      if(current[0]!==old[0])track(Math.sign(current[0]-old[0]));
      if(current[1]!==old[1]&&audio.src){
        if(audio.paused)audio.play().catch(error);else audio.pause();
      }
      if(current[2]!==old[2])show(Math.sign(current[2]-old[2]));
    }
    old=current;mode=screen;
    document.querySelectorAll('[data-key]').forEach(b=>b.classList.toggle('sel',b.dataset.key===mode));
    el('status').textContent='CONNECTED  /  LOCAL WI-FI';
    el('history').textContent=log.join('\n');
  }catch(e){el('status').textContent='Reconnecting... Check the bag Wi-Fi.'}
  finally{inFlight=false;setTimeout(sync,mode==='f'&&video.src?85:400)}
}
sync();
</script></html>)html";
