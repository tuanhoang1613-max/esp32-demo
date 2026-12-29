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
label{display:block;margin-top:1.5rem;font-weight:600}
input[type=range]{width:100%;height:2.5rem}
input[type=number]{width:6rem}
input[type=number],button{font-size:1.1rem;padding:.6rem}
#warn{color:#a33000;font-weight:600;white-space:pre-line}
</style></head><body>
<h1>Van điều áp</h1>
<div>Áp suất hồi tiếp</div>
<div><span id="p">--</span> kPa</div>
<p id="warn"></p>
<table>
<tr><td>Điện áp tại GPIO34 (ADC)</td><td id="adc">--</td></tr>
<tr><td>Điện áp dây FB</td><td id="fb">--</td></tr>
<tr><td>DAC đang đặt</td><td id="sp">--</td></tr>
</table>
<form id="f">
<label for="s">Ngõ ra DAC (0 - <span id="max">5.00</span> V)</label>
<input id="s" type="range" min="0" max="5" step="0.01" value="0">
<input id="v" type="number" min="0" max="5" step="0.01" value="0" required aria-label="Điện áp DAC (V)"> V
<button>Đặt</button> <button type="button" id="stop">Về 0V</button>
</form>
<p id="msg" role="status"></p>
<script>
const $=id=>document.getElementById(id);
let synced=false;
function show(v){$('s').value=v;$('v').value=v;}
async function refresh(){
  try{
    const r=await fetch('/api/status',{signal:AbortSignal.timeout(3000)});
    const s=await r.json(),w=[];
    $('p').textContent=s.feedback_ok?s.pressure_kpa.toFixed(1):'--';
    $('adc').textContent=s.adc_v.toFixed(3)+' V';
    $('fb').textContent=s.feedback_v.toFixed(2)+' V';
    $('sp').textContent=s.setpoint_v.toFixed(2)+' V (mã '+s.dac_code+')';
    $('max').textContent=s.max_v.toFixed(2);
    $('s').max=$('v').max=s.max_v;
    if(!synced){show(s.setpoint_v);synced=true;}
    if(!s.calibrated)w.push('Chưa hiệu chuẩn: số áp suất chưa đáng tin.');
    if(!s.dac_ok)w.push('Không giao tiếp được với MCP4725.');
    if(!s.feedback_ok)w.push('Mất tín hiệu hồi tiếp từ van.');
    $('warn').textContent=w.join('\n');
  }catch(e){
    for(const id of ['p','adc','fb','sp'])$(id).textContent='--';
    $('warn').textContent='Mất kết nối tới ESP32.';
  }
  setTimeout(refresh,250);
}
async function send(v){
  try{
    const r=await fetch('/api/setpoint',{method:'POST',body:new URLSearchParams({volts:v})});
    $('msg').textContent=await r.text();
  }catch(e){$('msg').textContent='Gửi lệnh thất bại.';}
}
// Kéo chỉ xem trước; thả tay mới gửi, để van không nhận hàng loạt lệnh trung gian.
$('s').oninput=()=>{$('v').value=$('s').value;};
$('s').onchange=()=>send($('s').value);
$('f').onsubmit=e=>{e.preventDefault();$('s').value=$('v').value;send($('v').value);};
$('stop').onclick=()=>{show(0);send(0);};
refresh();
</script></body></html>)HTML";
