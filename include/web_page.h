#pragma once

#include <Arduino.h>

const char WEB_PAGE[] PROGMEM = R"HTML(<!DOCTYPE html>
<html lang="vi"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>Điều khiển van điều áp</title>
<style>
body{font-family:system-ui,sans-serif;max-width:28rem;margin:1.5rem auto;padding:0 1rem;color:#1b2430}
h1{font-size:1.4rem}
#p{font-size:3.5rem;font-weight:600;font-variant-numeric:tabular-nums}
td{padding:.3rem 1rem .3rem 0;font-variant-numeric:tabular-nums}
fieldset{border:1px solid #b8c0ca;border-radius:.5rem;margin:1rem 0;padding:.8rem 1rem}
fieldset:disabled{opacity:.45}
legend{font-weight:600}
input[type=range]{width:100%;height:2.5rem;margin:0}
input[type=number]{width:6rem}
input[type=number],button{font-size:1.1rem;padding:.6rem .8rem;margin:.2rem 0}
#stop{width:100%;background:#b3261e;color:#fff;border:0;border-radius:.5rem;font-weight:600}
#warn{color:#a33000;font-weight:600;white-space:pre-line}
</style></head><body>
<h1>Van điều áp: <span id="state">--</span></h1>
<div>Áp suất hồi tiếp</div>
<div><span id="p">--</span> kPa</div>
<p id="warn"></p>
<table>
<tr><td>Áp suất đặt</td><td id="sp">--</td></tr>
<tr><td>Điện áp DAC</td><td id="dac">--</td></tr>
<tr><td>Điện áp GPIO34 (ADC)</td><td id="adc">--</td></tr>
<tr><td>Điện áp dây FB</td><td id="fb">--</td></tr>
</table>
<form id="startForm"><fieldset id="startBox" disabled>
<legend>1. Ngưỡng áp max (tối đa <span id="reach">--</span> kPa)</legend>
<input id="max" type="number" step="0.1" required aria-label="Ngưỡng áp max (kPa)"> kPa
<button>Start</button>
</fieldset></form>
<form id="setForm"><fieldset id="setBox" disabled>
<legend>2. Áp suất đặt (0 - <span id="lim">--</span> kPa)</legend>
<input id="s" type="range" min="0" step="0.1" value="0" aria-label="Áp suất đặt">
<input id="v" type="number" min="0" step="0.1" value="0" required aria-label="Áp suất đặt (kPa)"> kPa
<button>Đặt</button><br>
<button type="button" data-d="-10">−10</button>
<button type="button" data-d="-1">−1</button>
<button type="button" data-d="1">+1</button>
<button type="button" data-d="10">+10</button>
</fieldset></form>
<button id="stop" type="button">STOP (về 0V)</button>
<p id="msg" role="status"></p>
<script>
const $=id=>document.getElementById(id);
// target: giá trị đang hiện trên thanh trượt; pending: lệnh mới nhất chưa gửi.
let limit=0,target=0,pending=null,sending=false,typing=false;
function show(v){target=v;$('s').value=v;$('v').value=v;typing=false;}
async function post(url,data){
  try{
    const r=await fetch(url,{method:'POST',body:new URLSearchParams(data),signal:AbortSignal.timeout(3000)});
    $('msg').textContent=await r.text();
  }catch(e){$('msg').textContent='Gửi lệnh thất bại.';}
}
// Gửi lần lượt, chỉ giữ lệnh mới nhất, nên kéo nhanh không làm lệnh tới sai thứ tự.
async function setP(v){
  v=Math.round(Math.min(limit,Math.max(0,v))*10)/10;
  if(v>limit)v=limit;
  show(v);pending=v;
  if(sending)return;
  sending=true;
  while(pending!==null){const x=pending;pending=null;await post('/api/setpoint',{kpa:x});}
  sending=false;
}
async function refresh(){
  try{
    const busy=sending;
    const r=await fetch('/api/status',{signal:AbortSignal.timeout(3000)});
    const s=await r.json(),w=[],reach=Math.floor(s.reachable_kpa*10)/10;
    limit=s.max_kpa;
    $('state').textContent=!s.dac_ok?'LỖI DAC':s.running?'ĐANG CHẠY':'ĐÃ DỪNG';
    $('p').textContent=s.feedback_ok?s.pressure_kpa.toFixed(1):'--';
    $('sp').textContent=s.setpoint_kpa.toFixed(1)+' kPa';
    $('dac').textContent=s.dac_ok?s.dac_v.toFixed(2)+' V':'không rõ';
    $('adc').textContent=s.adc_v.toFixed(3)+' V';
    $('fb').textContent=s.feedback_v.toFixed(2)+' V';
    $('reach').textContent=reach.toFixed(1);
    $('max').max=reach;
    $('lim').textContent=s.running?limit.toFixed(1):'--';
    $('startBox').disabled=s.running||!s.dac_ok;
    $('setBox').disabled=!s.running;
    if(s.running){$('s').max=limit;$('v').max=limit;}
    if(!s.running)show(0);
    else if(!busy&&!sending&&!typing)show(s.setpoint_kpa);
    if(!s.calibrated)w.push('Chưa hiệu chuẩn: số áp suất và ngưỡng max chưa đáng tin.');
    if(!s.dac_ok)w.push('Không giao tiếp được với MCP4725. Van có thể vẫn giữ áp cũ: hãy khóa nguồn khí!');
    if(!s.feedback_ok)w.push('Mất tín hiệu hồi tiếp từ van.');
    else if(s.running&&s.pressure_kpa>limit)w.push('Áp suất hồi tiếp đang vượt ngưỡng max!');
    $('warn').textContent=w.join('\n');
  }catch(e){
    for(const id of ['state','p','sp','dac','adc','fb'])$(id).textContent='--';
    $('startBox').disabled=$('setBox').disabled=true;
    $('warn').textContent='Mất kết nối tới ESP32.';
  }
  setTimeout(refresh,250);
}
$('startForm').onsubmit=e=>{e.preventDefault();post('/api/start',{max_kpa:$('max').value});};
$('setForm').onsubmit=e=>{e.preventDefault();setP(+$('v').value);};
$('s').oninput=()=>setP(+$('s').value);
$('v').oninput=()=>{typing=true;};
for(const b of document.querySelectorAll('[data-d]'))b.onclick=()=>setP(target+ +b.dataset.d);
// STOP luôn bấm được, kể cả khi trang đang báo mất kết nối.
$('stop').onclick=()=>{pending=null;post('/api/stop',{});};
refresh();
</script></body></html>)HTML";
