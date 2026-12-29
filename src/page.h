#pragma once
static const char kPage[] = R"HTML(<!doctype html><html lang="en"><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1"><title>Camera setup</title>
<style>
body{font:16px system-ui,sans-serif;margin:16px;max-width:660px;color:#111;background:#fff}
h1{font-size:24px;margin:0 0 8px}
canvas{width:100%;display:block;background:#ddd;touch-action:none;cursor:crosshair}
button{font:inherit;padding:10px 14px;margin:4px 4px 4px 0;min-height:44px;border:2px solid #767676;border-radius:6px;background:#f2f2f2;color:#111}
button[aria-pressed=true]{border-color:#0b57d0;background:#d3e3fd}
#m{min-height:3em}label{display:block;margin:12px 0}input{width:100%}
</style>
<h1>Camera setup</h1>
<div id="views" role="group" aria-label="What to look for"><button aria-pressed="true">Colours</button><button aria-pressed="false">Dark line</button><button aria-pressed="false">Light line</button></div>
<div id="colours">
<p>Choose a number, then drag a box over the object. Keep the box inside the object's edges.</p>
<div id="sigs" role="group" aria-label="Colour number"></div>
</div>
<canvas id="c" width="632" height="416" aria-label="Live camera image. Drag to teach a colour."></canvas>
<p id="m" role="status">Starting. This can take 15 seconds.</p>
<div id="adjust">
<label>Tolerance for colour <span id="tn">1</span>: <output id="tv">12</output>
<input id="t" type="range" min="0" max="40" value="12" disabled></label>
<p>Lower it if the background is matched. Raise it if parts of the object are missed.</p>
<button id="clear">Clear this colour</button>
</div>
<div id="lampbox" hidden><label>Lamp: <output id="lv">0</output>%
<input id="l" type="range" min="0" max="100" step="5" value="0"></label></div>
<button id="lock">Lock to this lighting</button><button id="done">Done: turn Wi-Fi off</button>
<p id="s"></p>
<script>
const $=q=>document.querySelector(q),cv=$('#c'),cx=cv.getContext('2d'),m=$('#m'),im=new Image();
const colors=['#e60000','#0050ff','#008a00','#b000c8','#c05a00','#007f8f','#555'];
const wait=ms=>new Promise(r=>setTimeout(r,ms));
let sig=1,job=null,drag=null,sliding=false,dimming=false,st={blocks:[],used:[],tol:[]},ready=false,off=false,view=0;
[...$('#views').children].forEach((b,i)=>b.onclick=()=>{view=i;drag=null;job='/view?view='+i;[...$('#views').children].forEach((x,k)=>x.setAttribute('aria-pressed',k===i));$('#colours').hidden=$('#adjust').hidden=i>0;cv.style.touchAction=i?'auto':'none'});
for(let i=1;i<8;i++){const b=document.createElement('button');b.onclick=()=>{sig=i;show()};$('#sigs').append(b)}
function show(){[...$('#sigs').children].forEach((b,i)=>{b.textContent=(i+1)+(st.used[i]?' \u2713':'');b.setAttribute('aria-pressed',i+1===sig);
b.setAttribute('aria-label','Colour '+(i+1)+(st.used[i]?', taught':', empty'))});
const t=$('#t');$('#tn').textContent=sig;t.disabled=!st.used[sig-1];if(!sliding&&st.used[sig-1]){t.value=st.tol[sig-1];$('#tv').value=t.value}
$('#lampbox').hidden=!(st.lamp>=0);if(!dimming&&!job&&st.lamp>=0){$('#l').value=st.lamp;$('#lv').value=st.lamp}}
function draw(){if(ready)cx.drawImage(im,0,0,632,416);cx.lineWidth=4;cx.font='bold 22px system-ui';
for(const[g,x,y,w,h,n]of st.blocks){const l=(x-w/2)*2,t=(y-h/2)*2;cx.strokeStyle='#fff';cx.lineWidth=7;cx.strokeRect(l,t,w*2,h*2);
cx.strokeStyle=colors[g-1];cx.lineWidth=4;cx.strokeRect(l,t,w*2,h*2);const ty=t>26?t-6:t+22;cx.lineWidth=5;cx.strokeStyle='#fff';cx.strokeText(g,l,ty);cx.fillStyle=colors[g-1];cx.fillText(g,l,ty)}
if(st.line){const[a,b,c,d]=st.line.map(v=>v*8+4);for(const[w,k]of[[14,'#fff'],[8,'#0050ff']]){cx.lineWidth=w;cx.strokeStyle=k;cx.beginPath();cx.moveTo(a,b);cx.lineTo(c,d);cx.stroke()}
cx.beginPath();cx.arc(c,d,14,0,7);cx.fillStyle='#0050ff';cx.fill();cx.lineWidth=4;cx.strokeStyle='#fff';cx.stroke()}
if(drag){cx.setLineDash([8,6]);cx.strokeStyle='#000';cx.lineWidth=4;const r=box();cx.strokeRect(r.x*2,r.y*2,r.w*2,r.h*2);cx.setLineDash([])}}
const at=e=>{const r=cv.getBoundingClientRect();return[Math.min(316,Math.max(0,(e.clientX-r.left)/r.width*316)),Math.min(208,Math.max(0,(e.clientY-r.top)/r.height*208))]};
const box=()=>({x:Math.round(Math.min(drag.a[0],drag.b[0])),y:Math.round(Math.min(drag.a[1],drag.b[1])),w:Math.round(Math.abs(drag.a[0]-drag.b[0])),h:Math.round(Math.abs(drag.a[1]-drag.b[1]))});
cv.onpointerdown=e=>{if(!ready||job||view)return;cv.setPointerCapture(e.pointerId);const p=at(e);drag={a:p,b:p};draw()};
cv.onpointermove=e=>{if(drag){drag.b=at(e);draw()}};
cv.onpointerup=()=>{if(!drag)return;const r=box();drag=null;job=`/teach?sig=${sig}&x=${r.x}&y=${r.y}&w=${r.w}&h=${r.h}`};
cv.onpointercancel=()=>{drag=null};
$('#t').oninput=e=>{sliding=true;$('#tv').value=e.target.value};
$('#t').onchange=e=>{job=`/tolerance?sig=${sig}&value=${e.target.value}`;sliding=false;st.tol[sig-1]=+e.target.value};
$('#l').oninput=e=>{dimming=true;$('#lv').value=e.target.value};
$('#l').onchange=e=>{job='/lamp?value='+e.target.value;dimming=false;m.textContent='Working, up to 15 seconds. Keep the camera still.'};
$('#clear').onclick=()=>job='/clear?sig='+sig;
$('#lock').onclick=()=>{job='/lock';m.textContent='Working, up to 15 seconds. Keep the camera still.'};
$('#done').onclick=()=>job='/done';
show();
(async()=>{while(!off){try{
if(job){const j=job;const r=await fetch(j,{method:'POST'});m.textContent=await r.text();job=null;if(j==='/done'&&r.ok){off=true;break}}
// While a box is being drawn the picture holds still, so the box teaches what is shown.
if(drag){await wait(50);continue}
const r=await fetch('/frame.jpg',{cache:'no-store'});if(!r.ok)throw 0;const u=URL.createObjectURL(await r.blob());
const t=await(await fetch('/state')).json();
await new Promise((ok,no)=>{im.onload=ok;im.onerror=no;im.src=u});URL.revokeObjectURL(u);
if(!ready){ready=true;m.textContent='Ready.'}
st=t;show();draw();if(view&&t.mode!=='line'&&!job)job='/view?view='+view;$('#s').textContent=`${t.fps} images per second. ${t.mode==='line'?(t.line?'Line found.':'No line.'):t.blocks.length+' found.'}`;
await wait(100)}catch(e){if(!job)m.textContent=ready?'Lost the camera. Retrying...':'Waiting for the camera. This can take 15 seconds.';if(ready&&view&&!job)job='/view?view='+view;await wait(1000)}}})();
</script></html>)HTML";
