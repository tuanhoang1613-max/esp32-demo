#pragma once

#include <Arduino.h>

const char WEB_PAGE[] PROGMEM = R"HTML(<!DOCTYPE html>
<html lang="vi"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>Điều khiển van điều áp</title>
<style>
:root{color-scheme:light dark;--page:#f9f9f9;--card:#fff;--ink:#191919;--ink2:#666;--grid:#e7e7e7;
--axis:#c2c2c2;--fb:#257de0;--sp:#f47230;--alarm:#dc3c3d;--good:#0aac23}
@media(prefers-color-scheme:dark){:root{--page:#0b0b0b;--card:#191919;--ink:#efefef;--ink2:#9c9c9c;
--grid:#303030;--axis:#474747;--fb:#338ced;--sp:#e76624}}
*{box-sizing:border-box}
body{font:16px system-ui,-apple-system,"Segoe UI",sans-serif;margin:0;background:var(--page);color:var(--ink)}
main{max-width:76rem;margin:auto;padding:1rem;display:grid;gap:1rem}
header{display:flex;align-items:center;gap:1rem;flex-wrap:wrap}
h1{font-size:1.25rem;margin:0}
h2{font-size:1rem;margin:0}
#state{display:inline-flex;align-items:center;gap:.5rem;font-weight:600}
#state::before{content:"";width:.7rem;height:.7rem;border-radius:50%;background:var(--axis)}
#state.run::before{background:var(--good)}
#state.err::before{background:var(--alarm)}
#note{color:var(--ink2);font-size:.9rem;margin-left:auto}
#warn{margin:0;padding:.7rem 1rem;border-left:4px solid var(--alarm);background:var(--card);font-weight:600;white-space:pre-line}
#warn:empty{display:none}
.card{background:var(--card);border:1px solid var(--grid);border-radius:.6rem;padding:1rem;min-width:0}
.cols{display:grid;gap:1rem}
@media(min-width:56rem){.cols{grid-template-columns:19rem 1fr}}
.tiles{display:grid;gap:1rem;grid-template-columns:repeat(auto-fit,minmax(8.5rem,1fr));align-items:end}
.tiles span{display:block;color:var(--ink2);font-size:.9rem}
.tiles b{font-size:1.5rem;font-weight:600}
.tiles #p{font-size:3.2rem;line-height:1.1}
.hero{min-width:12rem}
fieldset{border:0;min-width:0;margin:0 0 1.2rem;padding:0}
fieldset:disabled{opacity:.45}
legend{font-weight:600;padding:0;margin-bottom:.5rem}
small{color:var(--ink2);font-weight:400;font-size:.9rem}
.row{display:flex;gap:.5rem;align-items:center;margin-bottom:.5rem}
.row>*{flex:1;min-width:0}
.row>.u{flex:none;color:var(--ink2)}
input[type=range]{width:100%;height:2.4rem;margin:0;accent-color:var(--fb)}
input[type=number],button{font:inherit;padding:.6rem;border:1px solid var(--axis);border-radius:.4rem;background:var(--card);color:inherit}
button{cursor:pointer;font-weight:600}
button:disabled{cursor:default}
#start{background:var(--fb);border-color:var(--fb);color:#fff}
#stop{width:100%;background:#b3261e;border:0;color:#fff;font-size:1.1rem;padding:.9rem}
@media(max-width:55.99rem){#stop{position:sticky;bottom:.5rem}}
#msg{min-height:1.3em;margin:.7rem 0 0;color:var(--ink2);font-size:.9rem}
.bar{display:flex;flex-wrap:wrap;gap:.5rem 1rem;align-items:center;margin-bottom:.5rem}
.seg{display:flex;margin-left:auto}
.bar button{padding:.35rem .7rem;font-size:.9rem;font-weight:400}
.seg button{border-radius:0;margin-left:-1px}
.seg button[aria-pressed=true]{font-weight:700;background:var(--grid)}
.key{display:flex;gap:1.2rem;font-size:.9rem;color:var(--ink2);flex-wrap:wrap}
.key i,#tip i{display:inline-block;width:1.1rem;height:0;border-top:2px solid;vertical-align:middle;margin-right:.4rem}
#plot{position:relative}
#c{display:block;width:100%;height:320px;touch-action:pan-y}
#c text{fill:var(--ink2);font-size:12px;font-variant-numeric:tabular-nums}
#tip{position:absolute;top:8px;pointer-events:none;background:var(--card);border:1px solid var(--axis);border-radius:.4rem;padding:.4rem .6rem;font-size:.85rem;white-space:nowrap}
#tip[hidden]{display:none}
.off{opacity:.45}
details{margin-top:.5rem;font-size:.9rem}
table{border-collapse:collapse;margin-top:.5rem;font-variant-numeric:tabular-nums}
th,td{text-align:right;padding:.2rem 1rem .2rem 0;font-weight:400}
th{color:var(--ink2)}
</style></head><body><main>
<header><h1>Van điều áp</h1><span id="state">--</span><span id="note"></span></header>
<p id="warn" role="alert"></p>
<section class="card tiles">
<div class="hero"><span>Áp suất thực (kPa)</span><b id="p">--</b></div>
<div><span>Áp đặt (kPa)</span><b id="sp">--</b></div>
<div><span>Sai lệch (kPa)</span><b id="err">--</b></div>
<div><span>Điện áp điều khiển</span><b id="dac">--</b></div>
<div><span>Điện áp FB (D34)</span><b id="fb">--</b></div>
</section>
<div class="cols">
<section class="card">
<form id="startForm"><fieldset id="startBox" disabled>
<legend>1. Áp suất an toàn <small>(tối đa <span id="reach">--</span> kPa)</small></legend>
<div class="row"><input id="max" type="number" min="0.1" step="0.1" value="100" required aria-label="Áp suất an toàn (kPa)"><span class="u">kPa</span><button id="start">Start</button></div>
<small>Mức áp cao nhất được phép điều khiển. Muốn đổi: STOP rồi nhập lại.</small>
</fieldset></form>
<form id="setForm"><fieldset id="setBox" disabled>
<legend>2. Áp đặt <small id="lim"></small></legend>
<input id="s" type="range" min="0" step="0.1" value="0" aria-label="Áp đặt">
<div class="row"><input id="v" type="number" min="0" step="0.1" value="0" required aria-label="Áp đặt (kPa)"><span class="u">kPa</span><button>Đặt</button></div>
<div class="row">
<button type="button" data-d="-10">−10</button><button type="button" data-d="-1">−1</button>
<button type="button" data-d="1">+1</button><button type="button" data-d="10">+10</button></div>
</fieldset></form>
<button id="stop" type="button">STOP (về 0V)</button>
<p id="msg" role="status"></p>
</section>
<section class="card">
<div class="bar"><h2>Áp suất theo thời gian (kPa)</h2>
<div class="seg" role="group" aria-label="Khoảng thời gian">
<button data-w="30" aria-pressed="false">30 giây</button><button data-w="120" aria-pressed="true">2 phút</button><button data-w="600" aria-pressed="false">10 phút</button></div>
<button id="csv">Tải CSV</button></div>
<div class="key"><span><i style="border-color:var(--fb)"></i>Áp thực</span><span><i style="border-color:var(--sp)"></i>Áp đặt</span></div>
<div id="plot"><svg id="c" tabindex="0" role="img" aria-label="Đồ thị áp thực và áp đặt theo thời gian. Dùng phím trái, phải để xem từng điểm."></svg><div id="tip" hidden></div></div>
<details id="tb"><summary>Bảng số liệu gần nhất</summary><table><thead><tr><th>Trước đây (s)</th><th>Áp thực</th><th>Áp đặt</th><th>Áp an toàn</th></tr></thead><tbody id="rows"></tbody></table></details>
</section>
</div></main>
<script>
const $=id=>document.getElementById(id);
const POLL_MS=200,KEEP_S=600,GAP_S=1.5;
// Dung sai trước khi báo vượt ngưỡng, để nhiễu ADC khi đặt sát max không làm cảnh báo nhấp nháy.
const OVER_KPA=3;
// target: giá trị đang hiện trên thanh trượt; pending: lệnh mới nhất chưa gửi.
// cmdSeq: tăng mỗi lần đặt áp, để bỏ qua trạng thái đã đọc trước lệnh mới nhất.
let limit=0,target=0,pending=null,sending=false,typing=false,cmdSeq=0;
// hist: {t giây theo đồng hồ ESP32, p áp thực hoặc null, s áp đặt, m ngưỡng hoặc null}
let hist=[],win=120,hover=null;
function show(v){target=v;$('s').value=v;$('v').value=v;typing=false;}
async function post(url,data,failed='Gửi lệnh thất bại.'){
  try{
    const r=await fetch(url,{method:'POST',body:new URLSearchParams(data),signal:AbortSignal.timeout(3000)});
    $('msg').textContent=await r.text();
  }catch(e){$('msg').textContent=failed;}
}
// Gửi lần lượt, chỉ giữ lệnh mới nhất, nên kéo nhanh không làm lệnh tới sai thứ tự.
async function setP(v){
  v=Math.round(Math.min(limit,Math.max(0,v))*10)/10;
  if(v>limit)v=limit;
  show(v);pending=v;cmdSeq++;
  if(sending)return;
  sending=true;
  while(pending!==null){const x=pending;pending=null;await post('/api/setpoint',{kpa:x});}
  sending=false;
}
function record(s){
  const t=s.t_ms/1000,last=hist[hist.length-1];
  if(last&&t<last.t)hist=[];            // ESP32 vừa khởi động lại
  if(last&&t===last.t)return;
  hist.push({t,p:s.feedback_ok?s.pressure_kpa:null,s:s.dac_ok?s.setpoint_kpa:null,m:s.running?s.max_kpa:null});
  while(t-hist[0].t>KEEP_S)hist.shift();
}
function niceStep(range){
  const raw=range/5,e=10**Math.floor(Math.log10(raw));
  return [1,2,5,10].find(k=>k*e>=raw)*e;
}
const ago=d=>d<0.05?'hiện tại':d<120?'−'+(+d.toFixed(1))+' s':'−'+(+(d/60).toFixed(1))+' phút';
function draw(){
  const svg=$('c'),W=svg.clientWidth,H=svg.clientHeight,L=40,R=14,T=22,B=26;
  if(!hist.length||!W){svg.innerHTML='';$('tip').hidden=true;return;}
  const now=hist[hist.length-1].t,pts=hist.filter(d=>d.t>=now-win),max=hist[hist.length-1].m;
  let hi=20,lo=0;
  for(const d of pts){hi=Math.max(hi,d.p??0,d.s??0);lo=Math.min(lo,d.p??0);}
  if(max!==null)hi=Math.max(hi,max);
  const st=niceStep(hi),top=Math.ceil(hi/st)*st,bot=lo<-2?-st:0;
  const X=t=>L+(W-L-R)*(1-(now-t)/win),Y=v=>T+(H-T-B)*(1-(Math.max(v,bot)-bot)/(top-bot));
  let g='';
  for(let v=bot;v<=top+st/2;v+=st)g+=`<line x1="${L}" x2="${W-R}" y1="${Y(v)}" y2="${Y(v)}" stroke="var(--${v===bot?'axis':'grid'})"/><text x="${L-6}" y="${Y(v)+4}" text-anchor="end">${+v.toFixed(1)}</text>`;
  const n=W<480?2:{30:3,120:4,600:5}[win];
  for(let i=0;i<=n;i++){const d=win*(1-i/n);g+=`<text x="${X(now-d)}" y="${H-6}" text-anchor="${i===0?'start':i===n?'end':'middle'}">${ago(d)}</text>`;}
  if(max!==null)g+=`<line x1="${L}" x2="${W-R}" y1="${Y(max)}" y2="${Y(max)}" stroke="var(--ink2)" stroke-width="1.5" stroke-dasharray="6 4"/><text x="${W-R}" y="${Y(max)-6}" text-anchor="end">Áp an toàn ${max.toFixed(1)}</text>`;
  // Áp đặt vẽ dạng bậc; lệnh tới giữa hai mẫu nên đặt bậc ở mẫu trước, để áp thực không trông như tăng trước.
  // Ngắt nét khi mất tín hiệu hoặc mất kết nối, không nối thẳng qua khoảng trống.
  const path=(k,step)=>{let o='',prev=null;for(const d of pts){if(d[k]===null){prev=null;continue;}
    const x=X(d.t).toFixed(1),y=Y(d[k]).toFixed(1);
    o+=!prev||d.t-prev.t>GAP_S?`M${x} ${y}`:step?`V${y}H${x}`:`L${x} ${y}`;prev=d;}return o;};
  const line=(k,c,step)=>`<path d="${path(k,step)}" fill="none" stroke="var(--${c})" stroke-width="2" stroke-linejoin="round" stroke-linecap="round"/>`;
  g+=line('s','sp',true)+line('p','fb',false);
  const dot=(x,v,c)=>v===null?'':`<circle cx="${x}" cy="${Y(v)}" r="4" fill="var(--${c})" stroke="var(--card)" stroke-width="2"/>`;
  const tip=$('tip');
  if(hover!==null){
    const at=now-win*(1-hover);
    const d=pts.reduce((a,b)=>Math.abs(b.t-at)<Math.abs(a.t-at)?b:a),x=X(d.t);
    g+=`<line x1="${x}" x2="${x}" y1="${T}" y2="${H-B}" stroke="var(--axis)"/>`+dot(x,d.s,'sp')+dot(x,d.p,'fb');
    const f=v=>v===null?'--':v.toFixed(1);
    tip.innerHTML=`${ago(now-d.t)}<br><i style="border-color:var(--fb)"></i><b>${f(d.p)}</b> Áp thực<br><i style="border-color:var(--sp)"></i><b>${f(d.s)}</b> Áp đặt`+(d.m===null?'':`<br><i style="border-top-style:dashed"></i><b>${f(d.m)}</b> Áp an toàn`);
    tip.hidden=false;
    tip.style.left=(x+12+tip.offsetWidth>W?x-12-tip.offsetWidth:x+12)+'px';
  }else{tip.hidden=true;const d=hist[hist.length-1];g+=dot(X(d.t),d.p,'fb');}
  svg.innerHTML=g;
  if($('tb').open){
    let r='',next=now+1;
    for(let i=hist.length-1;i>=0&&next>now-15;i--){const d=hist[i];if(d.t>next-1+1e-6)continue;next=d.t;
      r+='<tr>'+[(now-d.t).toFixed(1),d.p,d.s,d.m].map(v=>`<td>${typeof v==='number'?v.toFixed(1):v===null?'--':v}</td>`).join('')+'</tr>';}
    $('rows').innerHTML=r;
  }
}
async function refresh(){
  try{
    const seq=cmdSeq;
    const r=await fetch('/api/status',{signal:AbortSignal.timeout(3000)});
    const s=await r.json(),w=[],reach=Math.floor(s.reachable_kpa*10)/10;
    limit=s.max_kpa;
    $('state').textContent=!s.dac_ok?'LỖI DAC':s.running?'ĐANG CHẠY':'ĐÃ DỪNG';
    $('state').className=!s.dac_ok?'err':s.running?'run':'';
    $('note').textContent=s.calibrated?'':'Chưa hiệu chuẩn với đồng hồ cơ';
    $('p').textContent=s.feedback_ok?s.pressure_kpa.toFixed(1):'--';
    $('sp').textContent=s.dac_ok?s.setpoint_kpa.toFixed(1):'không rõ';
    const e=Math.round((s.pressure_kpa-s.setpoint_kpa)*10)/10;
    $('err').textContent=s.feedback_ok&&s.running?(e<0?'−':e>0?'+':'')+Math.abs(e).toFixed(1):'--';
    $('dac').textContent=s.dac_ok?s.dac_v.toFixed(2)+' V':'không rõ';
    $('fb').textContent=s.feedback_v.toFixed(2)+' V';
    $('reach').textContent=reach.toFixed(1);
    $('max').max=reach;
    $('lim').textContent=s.running?'(0 - '+limit.toFixed(1)+' kPa)':'(bấm Start trước)';
    $('startBox').disabled=s.running||!s.dac_ok;
    $('setBox').disabled=!s.running;
    if(s.running){$('s').max=limit;$('v').max=limit;$('max').value=limit;}
    if(!s.running)show(0);
    else if(seq===cmdSeq&&!sending){
      // Đang gõ dở thì giữ ô số, nhưng thanh trượt và nút +/- vẫn theo giá trị thật.
      if(typing)$('s').value=target=s.setpoint_kpa;else show(s.setpoint_kpa);
    }
    if(!s.dac_ok)w.push('⚠ Không giao tiếp được với MCP4725. Van có thể vẫn giữ áp cũ: hãy khóa nguồn khí!');
    if(!s.feedback_ok)w.push('⚠ Mất tín hiệu hồi tiếp từ van.');
    else if(s.running&&s.pressure_kpa>limit+OVER_KPA)w.push('⚠ Áp suất thực đang vượt áp an toàn!');
    setWarn(w.join('\n'));
    record(s);$('plot').className='';draw();
  }catch(e){
    for(const id of ['p','sp','err','dac','fb'])$(id).textContent='--';
    $('state').textContent='MẤT KẾT NỐI';$('state').className='err';
    $('startBox').disabled=$('setBox').disabled=true;$('plot').className='off';
    setWarn('⚠ Mất kết nối tới ESP32. Van vẫn giữ áp đang đặt.');
  }
  setTimeout(refresh,POLL_MS);
}
function setWarn(t){if($('warn').textContent!==t)$('warn').textContent=t;}
$('startForm').onsubmit=e=>{e.preventDefault();post('/api/start',{max_kpa:$('max').value});};
$('setForm').onsubmit=e=>{e.preventDefault();setP(+$('v').value);};
$('s').oninput=()=>setP(+$('s').value);
$('v').oninput=()=>{typing=true;};
for(const b of document.querySelectorAll('[data-d]'))b.onclick=()=>setP(target+ +b.dataset.d);
// STOP luôn bấm được, kể cả khi trang đang báo mất kết nối.
$('stop').onclick=()=>{pending=null;post('/api/stop',{},'Gửi STOP thất bại! Van có thể vẫn giữ áp: bấm lại hoặc khóa nguồn khí.');};
for(const b of document.querySelectorAll('[data-w]'))b.onclick=()=>{win=+b.dataset.w;
  for(const x of document.querySelectorAll('[data-w]'))x.setAttribute('aria-pressed',x===b);draw();};
const clamp=x=>Math.min(1,Math.max(0,x));
$('c').onpointermove=e=>{const r=$('c').getBoundingClientRect();hover=clamp((e.clientX-r.left-40)/(r.width-54));draw();};
$('c').onpointerleave=$('c').onblur=()=>{hover=null;draw();};
$('c').onkeydown=e=>{const d={ArrowLeft:-0.01,ArrowRight:0.01}[e.key];if(d){e.preventDefault();hover=clamp((hover??1)+d);draw();}};
$('tb').ontoggle=draw;window.onresize=draw;
$('csv').onclick=()=>{
  const c=v=>v===null?'':v.toFixed(2);
  const text='t_s,ap_thuc_kpa,ap_dat_kpa,ap_an_toan_kpa\n'+hist.map(d=>[d.t.toFixed(3),c(d.p),c(d.s),c(d.m)].join()).join('\n');
  const a=document.createElement('a');a.href=URL.createObjectURL(new Blob([text],{type:'text/csv'}));
  a.download='ap-suat.csv';a.click();setTimeout(()=>URL.revokeObjectURL(a.href),1000);
};
refresh();
</script></body></html>)HTML";
