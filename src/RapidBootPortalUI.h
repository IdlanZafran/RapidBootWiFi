/**
 * RapidBootWiFi v2.0.0 - Modern Vibrant Soft Pastel Captive Portal UI
 * Stored in Flash (PROGMEM) for zero static RAM consumption on ESP32/ESP8266.
 * @author Idlan Zafran Mohd Zaidie
 * @license MIT
 */

#ifndef RAPID_BOOT_PORTAL_UI_H
#define RAPID_BOOT_PORTAL_UI_H

#include <Arduino.h>

static const char RAPIDBOOT_PORTAL_HTML[] PROGMEM = R"rawliteral(<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1,maximum-scale=1">
<title>RapidBootWiFi Setup</title>
<style>
:root{
  --bg:#ffffff;
  --card:rgba(255,255,255,.92);
  --surface:#f8fafc;
  --border:#e9edf7;
  --text:#1e293b;
  --muted:#64748b;
  --grad:linear-gradient(135deg,#60a5fa 0%,#a78bfa 52%,#f472b6 100%);
  --grad-soft:linear-gradient(135deg,#eff6ff 0%,#f5f3ff 52%,#fdf2f8 100%);
  --accent:#7c3aed;
  --ok:#10b981;
  --danger:#e11d48;
  --r:18px;
}
*{box-sizing:border-box;margin:0;padding:0}
body{
  font-family:-apple-system,BlinkMacSystemFont,"Segoe UI",Roboto,Helvetica,Arial,sans-serif;
  background-color:var(--bg);
  background-image:
    radial-gradient(circle at 12% 6%,rgba(167,139,250,.22) 0%,transparent 38%),
    radial-gradient(circle at 88% 10%,rgba(244,114,182,.20) 0%,transparent 36%),
    radial-gradient(circle at 50% 96%,rgba(96,165,250,.18) 0%,transparent 42%);
  color:var(--text);min-height:100vh;padding:22px 14px 40px;line-height:1.45;
}
.wrap{max-width:440px;margin:0 auto}
.hdr{display:flex;align-items:center;gap:14px;margin-bottom:16px;padding:4px 2px}
.logo{
  width:48px;height:48px;border-radius:15px;flex-shrink:0;
  background:var(--grad);
  display:flex;align-items:center;justify-content:center;
  box-shadow:0 10px 24px rgba(167,139,250,.38);
}
.hdr h1{font-size:1.3rem;font-weight:800;letter-spacing:-.025em;color:#0f172a}
.by{
  display:inline-block;margin-top:3px;font-size:.74rem;font-weight:600;
  background:var(--grad-soft);color:#6d28d9;
  border:1px solid #e9d5ff;border-radius:99px;padding:2px 10px;
}
.pills{display:flex;flex-wrap:wrap;gap:7px;margin-bottom:16px}
.pill{
  font-size:.73rem;font-weight:500;border-radius:99px;padding:5px 11px;
  border:1px solid transparent;
}
.pill.sky{background:#eff6ff;border-color:#dbeafe;color:#1d4ed8}
.pill.mint{background:#ecfdf5;border-color:#d1fae5;color:#047857}
.pill.lav{background:#f5f3ff;border-color:#ede9fe;color:#6d28d9}
.pill b{font-weight:700}
.card{
  background:var(--card);border:1px solid var(--border);
  border-radius:var(--r);padding:18px;margin-bottom:14px;
  box-shadow:0 12px 32px rgba(99,102,241,.07),0 2px 6px rgba(15,23,42,.03);
  backdrop-filter:blur(10px);
}
.ctitle{
  display:flex;align-items:center;justify-content:space-between;
  font-size:.92rem;font-weight:700;margin-bottom:12px;color:#0f172a;
}
.btn-sm{
  background:var(--grad-soft);color:#6d28d9;border:1px solid #e9d5ff;
  border-radius:10px;padding:6px 12px;font-size:.78rem;font-weight:700;
  cursor:pointer;display:inline-flex;align-items:center;gap:6px;
  transition:transform .12s,box-shadow .15s;
}
.btn-sm:hover{box-shadow:0 4px 12px rgba(167,139,250,.22)}
.btn-sm:active{transform:scale(.96)}
.btn-sm:disabled{opacity:.55;cursor:not-allowed}
.nets{
  max-height:215px;overflow-y:auto;border:1px solid var(--border);
  border-radius:13px;background:var(--surface);margin-bottom:14px;
}
.net{
  display:flex;align-items:center;justify-content:space-between;
  padding:11px 13px;border-bottom:1px solid #eef2f9;
  cursor:pointer;transition:background .15s;
}
.net:last-child{border-bottom:none}
.net:hover{background:#f5f3ff}
.net.sel{
  background:var(--grad-soft);
  box-shadow:inset 3px 0 0 #a78bfa;
}
.net-name{font-size:.89rem;font-weight:600;color:#1e293b;overflow:hidden;text-overflow:ellipsis;white-space:nowrap;max-width:235px}
.net-meta{display:flex;align-items:center;gap:8px;color:var(--muted);font-size:.75rem}
.empty{padding:20px;text-align:center;color:var(--muted);font-size:.83rem}
.fld{margin-bottom:13px}
.fld:last-child{margin-bottom:0}
label{display:block;font-size:.78rem;color:var(--muted);margin-bottom:5px;font-weight:600}
.inp-wrap{position:relative}
input[type=text],input[type=password]{
  width:100%;background:#ffffff;border:1.5px solid #e2e8f0;color:var(--text);
  border-radius:12px;padding:11px 13px;font-size:.92rem;outline:none;
  transition:border-color .15s,box-shadow .15s;
}
input::placeholder{color:#94a3b8}
input:focus{border-color:#a78bfa;box-shadow:0 0 0 4px rgba(167,139,250,.18)}
.eye{
  position:absolute;right:8px;top:50%;transform:translateY(-50%);
  background:none;border:none;color:#94a3b8;cursor:pointer;padding:6px;
}
.eye:hover{color:#6d28d9}
.btn-pri{
  width:100%;padding:14px;border:none;border-radius:14px;font-size:.96rem;
  font-weight:700;color:#ffffff;cursor:pointer;letter-spacing:.01em;
  background:var(--grad);
  box-shadow:0 10px 26px rgba(167,139,250,.4);
  transition:transform .12s,box-shadow .15s,opacity .15s;
}
.btn-pri:hover{box-shadow:0 12px 30px rgba(244,114,182,.42)}
.btn-pri:active{transform:scale(.985)}
.btn-pri:disabled{opacity:.6;cursor:not-allowed}
.danger-card{border-color:#ffe4e6;background:rgba(255,255,255,.94)}
.danger-hdr{cursor:pointer;user-select:none;margin-bottom:0}
.danger-body{display:none;margin-top:12px;padding-top:12px;border-top:1px solid #ffe4e6}
.danger-body.open{display:block}
.row{display:flex;gap:9px;margin-top:11px}
.btn-sec{
  flex:1;padding:10px;border-radius:11px;border:1px solid #e2e8f0;
  background:#f8fafc;color:#334155;font-size:.82rem;font-weight:700;cursor:pointer;
}
.btn-sec:hover{background:#f1f5f9}
.btn-del{
  flex:1;padding:10px;border-radius:11px;border:1px solid #fecdd3;
  background:#fff1f2;color:var(--danger);font-size:.82rem;font-weight:700;cursor:pointer;
}
.btn-del:hover{background:#ffe4e6}
.toast{
  position:fixed;left:50%;bottom:20px;transform:translateX(-50%) translateY(90px);
  background:#ffffff;border:1.5px solid #c4b5fd;color:#1e293b;
  padding:11px 18px;border-radius:13px;font-size:.84rem;font-weight:600;
  box-shadow:0 14px 32px rgba(99,102,241,.18);transition:transform .25s;z-index:99;
  max-width:92vw;text-align:center;
}
.toast.show{transform:translateX(-50%) translateY(0)}
.toast.err{border-color:#fda4af;background:#fff1f2;color:#be123c}
.toast.ok{border-color:#6ee7b7;background:#ecfdf5;color:#047857}
.sig{display:inline-flex;align-items:flex-end;gap:2px;height:13px}
.sig i{display:block;width:3px;border-radius:2px;background:#e2e8f0}
.sig i.on{background:linear-gradient(180deg,#60a5fa,#a78bfa)}
.spin{
  width:13px;height:13px;border:2px solid rgba(124,58,237,.22);
  border-top-color:#7c3aed;border-radius:50%;animation:sp .7s linear infinite;
}
@keyframes sp{to{transform:rotate(360deg)}}
.foot{text-align:center;font-size:.76rem;color:var(--muted);margin-top:20px}
.foot b{
  background:var(--grad);-webkit-background-clip:text;background-clip:text;
  color:transparent;font-weight:800;
}
</style>
</head>
<body>
<div class="wrap">
  <div class="hdr">
    <div class="logo">
      <svg width="24" height="24" viewBox="0 0 24 24" fill="none" stroke="#fff" stroke-width="2.4" stroke-linecap="round" stroke-linejoin="round"><polygon points="13 2 3 14 12 14 11 22 21 10 12 10 13 2"/></svg>
    </div>
    <div>
      <h1 id="apTitle">RapidBootWiFi</h1>
      <span class="by">by Idlan Zafran</span>
    </div>
  </div>

  <div class="pills" id="pills">
    <span class="pill sky">Chip: <b id="pChip">...</b></span>
    <span class="pill mint">Free RAM: <b id="pRam">...</b></span>
    <span class="pill lav">Boot: <b id="pBoot">-</b></span>
  </div>

  <form id="cfgForm" autocomplete="off">
    <div class="card">
      <div class="ctitle">
        <span>WiFi Network</span>
        <button type="button" class="btn-sm" id="scanBtn" onclick="scanNets()">Scan</button>
      </div>
      <div class="nets" id="netList"><div class="empty">Scanning nearby networks...</div></div>
      <div class="fld">
        <label for="ssid">Network Name (SSID)</label>
        <input type="text" id="ssid" name="ssid" placeholder="Select above or type SSID" required maxlength="32">
      </div>
      <div class="fld">
        <label for="pass">Password</label>
        <div class="inp-wrap">
          <input type="password" id="pass" name="pass" placeholder="Leave blank for open network" maxlength="64" style="padding-right:42px">
          <button type="button" class="eye" onclick="togglePass()" aria-label="Toggle password">
            <svg width="18" height="18" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2"><path d="M1 12s4-8 11-8 11 8 11 8-4 8-11 8-11-8-11-8z"/><circle cx="12" cy="12" r="3"/></svg>
          </button>
        </div>
      </div>
    </div>

    <div class="card" id="paramCard" style="display:none">
      <div class="ctitle"><span>Device Configuration</span></div>
      <div id="paramFields"></div>
    </div>

    <button type="submit" class="btn-pri" id="saveBtn">Save &amp; Connect</button>
  </form>

  <div class="card danger-card" style="margin-top:14px">
    <div class="ctitle danger-hdr" onclick="toggleDanger()">
      <span style="color:#e11d48">Device Controls &amp; Danger Zone</span>
      <span id="dArrow" style="color:#fb7185">&#9662;</span>
    </div>
    <div class="danger-body" id="dangerBody">
      <div class="fld">
        <label for="rstConfirm">Type <b>YES</b> to wipe WiFi &amp; all saved parameters</label>
        <input type="text" id="rstConfirm" placeholder="Type YES to confirm">
      </div>
      <div class="row">
        <button type="button" class="btn-sec" onclick="doReboot()">Reboot</button>
        <button type="button" class="btn-del" onclick="doFactoryReset()">Factory Reset</button>
      </div>
    </div>
  </div>

  <div class="foot"><b>RapidBootWiFi v2.0.0</b> &bull; by Idlan Zafran</div>
</div>

<div class="toast" id="toast"></div>

<script>
const $=id=>document.getElementById(id);
let toastT;
function toast(msg,cls=''){
  const t=$('toast');t.textContent=msg;t.className='toast show '+cls;
  clearTimeout(toastT);toastT=setTimeout(()=>t.className='toast',3500);
}
function togglePass(){
  const p=$('pass');p.type=p.type==='password'?'text':'password';
}
function toggleDanger(){
  const b=$('dangerBody');b.classList.toggle('open');
  $('dArrow').innerHTML=b.classList.contains('open')?'&#9652;':'&#9662;';
}
function sigBars(r){
  const lvl=r>-55?4:r>-67?3:r>-78?2:1;
  const h=[4,7,10,13];
  return '<span class="sig">'+h.map((px,i)=>'<i style="height:'+px+'px" class="'+(i<lvl?'on':'')+'"></i>').join('')+'</span>';
}
function esc(s){
  return String(s).replace(/[&<>"']/g,c=>({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;',"'":'&#39;'}[c]));
}
async function loadInfo(){
  try{
    const r=await fetch('/api/info');const d=await r.json();
    if(d.ap)$('apTitle').textContent=d.ap;
    $('pChip').textContent=d.chip||'ESP';
    $('pRam').textContent=Math.round((d.heap||0)/1024)+' KB';
    $('pBoot').textContent=d.boot+' / '+d.wBoot;
    if(d.ssid)$('ssid').value=d.ssid;
    if(d.params&&d.params.length){
      $('paramCard').style.display='block';
      $('paramFields').innerHTML=d.params.map(p=>
        '<div class="fld"><label for="p_'+esc(p.id)+'">'+esc(p.label)+'</label>'+
        '<input type="text" id="p_'+esc(p.id)+'" name="p_'+esc(p.id)+'" value="'+esc(p.val)+'" placeholder="'+esc(p.label)+'" maxlength="'+p.len+'"></div>'
      ).join('');
    }
  }catch(e){toast('Could not load device info','err');}
}
async function scanNets(){
  const btn=$('scanBtn'),list=$('netList');
  btn.disabled=true;btn.innerHTML='<span class="spin"></span>Scanning';
  try{
    const r=await fetch('/api/scan');const nets=await r.json();
    if(!nets.length){list.innerHTML='<div class="empty">No networks found. Tap Scan to retry.</div>';return;}
    list.innerHTML=nets.map(n=>
      '<div class="net" data-ssid="'+esc(n.ssid)+'" onclick="pickNet(this)">'+
      '<span class="net-name">'+esc(n.ssid)+'</span>'+
      '<span class="net-meta">'+(n.enc?'&#128274;':'')+sigBars(n.rssi)+'</span></div>'
    ).join('');
  }catch(e){list.innerHTML='<div class="empty">Scan failed. Tap Scan to retry.</div>';}
  finally{btn.disabled=false;btn.textContent='Scan';}
}
function pickNet(el){
  document.querySelectorAll('.net').forEach(x=>x.classList.remove('sel'));
  el.classList.add('sel');
  $('ssid').value=el.getAttribute('data-ssid');
  $('pass').focus();
}
$('cfgForm').addEventListener('submit',async e=>{
  e.preventDefault();
  const btn=$('saveBtn');btn.disabled=true;btn.textContent='Saving...';
  try{
    const body=new URLSearchParams(new FormData(e.target));
    const r=await fetch('/api/save',{method:'POST',body});
    const d=await r.json();
    if(d.ok){
      toast('Saved! Device is rebooting and connecting...','ok');
      btn.textContent='Rebooting...';
    }else{
      toast(d.err||'Failed to save settings','err');
      btn.disabled=false;btn.textContent='Save & Connect';
    }
  }catch(err){
    toast('Saved! Reconnecting device...','ok');
  }
});
async function doFactoryReset(){
  const v=$('rstConfirm').value.trim();
  if(v!=='YES'){toast('Please type YES to confirm factory reset','err');return;}
  try{
    const body=new URLSearchParams({confirm:v});
    const r=await fetch('/api/factory-reset',{method:'POST',body});
    const d=await r.json();
    if(d.ok)toast('Factory reset complete! Rebooting...','ok');
    else toast(d.err||'Reset rejected','err');
  }catch(e){toast('Factory reset triggered. Rebooting...','ok');}
}
async function doReboot(){
  try{await fetch('/api/reboot',{method:'POST'});}catch(e){}
  toast('Rebooting device...','ok');
}
loadInfo().then(scanNets);
</script>
</body>
</html>)rawliteral";

#endif
