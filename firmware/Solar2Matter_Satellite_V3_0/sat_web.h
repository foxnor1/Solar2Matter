#pragma once
/*
 * sat_web.h — Bilingual AR/EN Web UI (Live Voltage/Freq, CH1/CH2 Amps & Watts, Web OTA)
 * واجهة الويب العربية/الإنجليزية لعرض الفولت والتيار والواط والتحكم وتحديث OTA
 */

const char SAT_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html><html lang="ar" dir="rtl"><head>
<meta charset="UTF-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>Solar2Matter Satellite V3.0</title>
<style>
:root{--bg:#0b1120;--card:#131c31;--sub:#0f172a;--bd:#1e293b;--tx:#f1f5f9;--mu:#94a3b8;--ac:#38bdf8}
*{box-sizing:border-box;font-family:system-ui,-apple-system,sans-serif}
body{margin:0;background:var(--bg);color:var(--tx);padding:14px;max-width:580px;margin:auto}
.top{display:flex;flex-direction:column;gap:8px;margin-bottom:12px}
.top-r1{display:flex;justify-content:space-between;align-items:center;gap:8px}
.brand{font-size:1.12rem;font-weight:800;color:var(--ac);display:flex;align-items:center;gap:6px;direction:ltr;unicode-bidi:isolate}
.ver{font-size:.72rem;color:#cbd5e1;background:var(--card);border:1px solid var(--bd);padding:2px 7px;border-radius:8px}
.acts{display:flex;align-items:center;gap:6px;flex-wrap:wrap}
.badge{padding:5px 10px;border-radius:20px;font-size:.73rem;font-weight:600;white-space:nowrap}
.ok{background:#14532d;color:#86efac}.wn{background:#78350f;color:#fde68a}.er{background:#7f1d1d;color:#fca5a5}
.nav{background:var(--card);border:1px solid var(--bd);color:var(--tx);padding:6px 11px;border-radius:10px;font-size:.8rem;cursor:pointer}
.card{background:var(--card);border:1px solid var(--bd);border-radius:14px;padding:14px;margin-bottom:12px}
.chead{display:flex;justify-content:space-between;align-items:center;gap:6px;margin-bottom:9px}
h4{margin:0;color:var(--ac);font-size:.92rem}
.pill{background:var(--sub);border:1px solid #26354d;color:#cbd5e1;padding:3px 9px;border-radius:999px;font-size:.74rem;font-weight:600}
.ltr{direction:ltr;unicode-bidi:isolate;display:inline-block;font-variant-numeric:tabular-nums}
.grid2{display:grid;grid-template-columns:1fr 1fr;gap:9px}
.mbox{background:var(--sub);border:1px solid #26354d;border-radius:12px;padding:11px;text-align:start}
.mlbl{color:var(--mu);font-size:.77rem;font-weight:600}
.mval{font-size:1.38rem;font-weight:800;margin-top:5px;text-align:start}
.msub{color:var(--mu);font-size:.76rem;margin-top:4px;text-align:start}
.rbtn{display:block;width:100%;margin-top:9px;padding:8px;border:none;border-radius:9px;font-weight:700;font-size:.84rem;cursor:pointer}
.ron{background:#15803d;color:#dcfce7}.roff{background:#334155;color:#e2e8f0}.rovl{background:#991b1b;color:#fecaca}
label{display:block;color:var(--mu);font-size:.79rem;margin:8px 0 4px}
input[type=text],input[type=password],input[type=number],input[type=file],select{width:100%;padding:9px;border-radius:9px;border:1px solid #334155;background:#090e1a;color:#fff;font-size:.88rem;direction:ltr}
.row2{display:grid;grid-template-columns:1fr 1fr;gap:8px}
.row3{display:grid;grid-template-columns:1fr 1fr 1fr;gap:8px}
.chk{display:flex;align-items:center;gap:8px;margin-top:10px;font-size:.83rem;cursor:pointer}
.btn{display:block;width:100%;padding:11px;border:none;border-radius:10px;font-size:.92rem;font-weight:600;cursor:pointer;margin-top:10px}
.b1{background:#0284c7;color:#fff}.b3{background:#b91c1c;color:#fff}.b4{background:#0f766e;color:#fff}
.pbar{height:8px;background:#090e1a;border-radius:6px;overflow:hidden;margin-top:8px;display:none}
.pfill{height:100%;background:#22c55e;width:0%;transition:.2s}
#msg,#otaMsg{text-align:center;color:#86efac;margin-top:8px;font-size:.84rem}
.foot{text-align:center;color:#64748b;font-size:.72rem;margin-top:8px}
</style></head><body>
<div class="top">
  <div class="top-r1">
    <div class="brand">🛰️ Solar2Matter Satellite <span class="ver">V3.0</span></div>
    <button class="nav" id="langBtn" onclick="toggleLang()">EN</button>
  </div>
  <div class="acts">
    <span id="st" class="badge er">...</span>
    <span id="mtrSt" class="badge wn" style="display:none">CSE7761</span>
    <span class="badge" style="background:var(--sub);border:1px solid #26354d;color:#cbd5e1"><span class="ltr" id="ipTxt">-</span></span>
  </div>
</div>

<div class="card">
  <div class="chead">
    <h4 data-i="meterSec">⚡ قياسات العقدة والمخارج الحية</h4>
    <span class="pill ltr" id="lineVF">-- V · -- Hz</span>
  </div>
  <div class="grid2">
    <div class="mbox">
      <div class="mlbl" data-i="ch1">المخرج 1 (Channel 1)</div>
      <div class="mval"><span class="ltr"><span id="w1">0</span> W</span></div>
      <div class="msub"><span class="ltr"><span id="i1">0.00</span> A</span></div>
      <button id="btnR1" class="rbtn roff" onclick="toggleCh(1)">OFF</button>
    </div>
    <div class="mbox">
      <div class="mlbl" data-i="ch2">المخرج 2 (Channel 2)</div>
      <div class="mval"><span class="ltr"><span id="w2">0</span> W</span></div>
      <div class="msub"><span class="ltr"><span id="i2">0.00</span> A</span></div>
      <button id="btnR2" class="rbtn roff" onclick="toggleCh(2)">OFF</button>
    </div>
  </div>
</div>

<div class="card">
  <div class="chead"><h4 data-i="liveSec">الحالة الحية من المدير (Master V7.0)</h4></div>
  <div class="grid2">
    <div class="mbox"><div class="mlbl" data-i="batt">البطارية</div><div class="mval" style="font-size:1.15rem"><span class="ltr"><span id="bp">--</span>% (<span id="bv">0.0</span> V)</span></div></div>
    <div class="mbox"><div class="mlbl" data-i="pwr">الحمل / الألواح</div><div class="mval" style="font-size:1.15rem"><span class="ltr"><span id="lw">0</span> W / <span id="pvw">0</span> W</span></div></div>
  </div>
</div>

<div class="card">
  <form onsubmit="saveSat(event)">
    <h4 data-i="nodeSec" style="margin-bottom:6px">إعدادات العقدة والربط بالمدير</h4>
    <div class="row2">
      <div><label data-i="nameLbl">اسم العقدة (Node ID)</label><input id="name" name="name" type="text"></div>
      <div><label data-i="roleLbl">وظيفة العقدة</label>
        <select id="role" name="role">
          <option value="0" data-i="rBoth">ليدات + ريليهات</option>
          <option value="1" data-i="rLed">ليدات فقط</option>
          <option value="2" data-i="rRel">ريليهات / عداد DUALR3</option>
        </select>
      </div>
    </div>
    <div class="row3">
      <div style="grid-column:span 2"><label data-i="mhostLbl">عنوان IP المدير (Master IP)</label><input id="mhost" name="mhost" type="text"></div>
      <div><label data-i="pollLbl">المزامنة (ms)</label><input id="poll" name="poll" type="number" min="500" max="10000"></div>
    </div>

    <h4 style="margin-top:14px" data-i="wifiSec">شبكة Wi-Fi وتثبيت IP</h4>
    <div class="row2">
      <div><label>SSID</label><input id="ssid" name="ssid" type="text" required></div>
      <div><label>Password</label><input id="pass" name="pass" type="password" placeholder="••••••••"></div>
    </div>
    <label class="chk"><input id="st_en" type="checkbox" onchange="tSt()"><span data-i="stChk">تثبيت عنوان IP ثابت للعقدة</span></label>
    <div id="stBox" style="display:none">
      <div class="row2">
        <div><label>Static IP</label><input id="st_ip" name="st_ip" type="text"></div>
        <div><label>Gateway</label><input id="st_gw" name="st_gw" type="text"></div>
      </div>
      <div class="row2">
        <div><label>Subnet</label><input id="st_sn" name="st_sn" type="text"></div>
        <div><label>DNS</label><input id="st_dns" name="st_dns" type="text"></div>
      </div>
    </div>

    <h4 style="margin-top:14px" data-i="emgSec">شبكة الطوارئ (Emergency Failover)</h4>
    <label class="chk"><input id="emg_en" type="checkbox" checked onchange="tEmg()"><span data-i="emgChk">التحول تلقائياً لشبكة طوارئ الماستر عند سقوط الراوتر</span></label>
    <div id="emgBox">
      <div class="row3">
        <div><label>EMG SSID</label><input id="emg_ss" name="emg_ss" type="text"></div>
        <div><label>Password</label><input id="emg_pw" name="emg_pw" type="password" placeholder="••••••••"></div>
        <div><label>EMG IP</label><input id="emg_ip" name="emg_ip" type="text"></div>
      </div>
    </div>

    <h4 style="margin-top:14px" data-i="relSec">الريليهات وحماية الحمل الزائد ومعايرة CSE7761</h4>
    <label class="chk"><input id="relen" type="checkbox" checked><span data-i="relChk">تفعيل مخارج الريليه</span></label>
    <label class="chk"><input id="actlo" type="checkbox"><span data-i="loChk">منطق Active LOW (عطّله في Sonoff DUALR3)</span></label>
    <label class="chk"><input id="flwm" type="checkbox"><span data-i="flwChk">تبعية تلقائية لأوامر فصل الأحمال من الماستر</span></label>
    <label class="chk"><input id="fson" type="checkbox"><span data-i="fsChk">إبقاء الريليه موصولاً عند انقطاع الماستر (Fail-Safe ON)</span></label>
    <div class="row2">
      <div><label data-i="c1Max">حد فصل مخرج 1 (W)</label><input id="c1max" name="c1max" type="number" min="0" max="5000"></div>
      <div><label data-i="c2Max">حد فصل مخرج 2 (W)</label><input id="c2max" name="c2max" type="number" min="0" max="5000"></div>
    </div>
    <div class="row3">
      <div><label>Cal V</label><input id="calv" name="calv" type="number" step="0.001" min="0.5" max="1.5"></div>
      <div><label>Cal I1</label><input id="cali1" name="cali1" type="number" step="0.001" min="0.5" max="1.5"></div>
      <div><label>Cal I2</label><input id="cali2" name="cali2" type="number" step="0.001" min="0.5" max="1.5"></div>
    </div>
    <div class="row2">
      <div><label data-i="r2Min">فصل ريليه 2 بطارية %</label><input id="r2min" name="r2min" type="number" min="5" max="95"></div>
      <div><label data-i="r2Rst">إعادة وصل ريليه 2 %</label><input id="r2rst" name="r2rst" type="number" min="10" max="100"></div>
    </div>

    <button class="btn b1" type="submit" data-i="saveBtn">💾 حفظ الإعدادات وإعادة التشغيل</button>
  </form>
  <div id="msg"></div>
</div>

<div class="card">
  <h4 data-i="otaSec" style="margin-bottom:8px">تحديث فيرموير العقدة لاسلكياً (Web OTA)</h4>
  <input id="otaFile" type="file" accept=".bin">
  <div class="pbar" id="otaBar"><div class="pfill" id="otaFill"></div></div>
  <button class="btn b4" onclick="uploadOta()" data-i="otaBtn">⬆️ رفع ملف التحديث (.bin)</button>
  <div id="otaMsg"></div>
  <button class="btn b3" onclick="rstWifi()" data-i="rstBtn">مسح Wi-Fi وفتح نقطة الوصول</button>
</div>
<div class="foot ltr" id="archFoot">Solar2Matter Satellite V3.0 · Nour Almoslem</div>

<script>
let LANG='ar', LAST=null;
const D={
  ar:{meterSec:'⚡ قياسات العقدة والمخارج الحية',ch1:'المخرج 1 (Channel 1)',ch2:'المخرج 2 (Channel 2)',
      liveSec:'الحالة الحية من المدير (Master V7.0)',batt:'البطارية',pwr:'الحمل / الألواح',
      nodeSec:'إعدادات العقدة والربط بالمدير',nameLbl:'اسم العقدة (Node ID)',roleLbl:'وظيفة العقدة',
      rBoth:'ليدات + ريليهات',rLed:'ليدات فقط',rRel:'ريليهات / عداد DUALR3',
      mhostLbl:'عنوان IP المدير (Master IP)',pollLbl:'المزامنة (ms)',wifiSec:'شبكة Wi-Fi وتثبيت IP',
      stChk:'تثبيت عنوان IP ثابت للعقدة',emgSec:'شبكة الطوارئ (Emergency Failover)',
      emgChk:'التحول تلقائياً لشبكة طوارئ الماستر عند سقوط الراوتر',
      relSec:'الريليهات وحماية الحمل الزائد ومعايرة CSE7761',relChk:'تفعيل مخارج الريليه',
      loChk:'منطق Active LOW (عطّله في Sonoff DUALR3)',flwChk:'تبعية تلقائية لأوامر فصل الأحمال من الماستر',
      fsChk:'إبقاء الريليه موصولاً عند انقطاع الماستر (Fail-Safe ON)',
      c1Max:'حد فصل مخرج 1 (W)',c2Max:'حد فصل مخرج 2 (W)',r2Min:'فصل ريليه 2 بطارية %',r2Rst:'إعادة وصل ريليه 2 %',
      saveBtn:'💾 حفظ الإعدادات وإعادة التشغيل',otaSec:'تحديث فيرموير العقدة لاسلكياً (Web OTA)',
      otaBtn:'⬆️ رفع ملف التحديث (.bin)',rstBtn:'مسح Wi-Fi وفتح نقطة الوصول',
      ok:'متصل بالمدير',emg:'متصل (طوارئ EMG)',off:'منقطع عن المدير',ovl:'حمل زائد! اضغط لإعادة التشغيل',
      saved:'✅ تم الحفظ! جاري إعادة التشغيل...',fail:'❌ فشل الحفظ',rstAsk:'مسح Wi-Fi وفتح نقطة الوصول؟',btn:'EN'},
  en:{meterSec:'⚡ Live Node Metering & Outputs',ch1:'Output 1 (Channel 1)',ch2:'Output 2 (Channel 2)',
      liveSec:'Live Telemetry from Master (V7.0)',batt:'Battery',pwr:'Load / Solar',
      nodeSec:'Node & Master Link Settings',nameLbl:'Node ID',roleLbl:'Node Role',
      rBoth:'LEDs + Relays',rLed:'LEDs Only',rRel:'Relays / DUALR3 Meter',
      mhostLbl:'Master IP Address',pollLbl:'Sync Interval (ms)',wifiSec:'Wi-Fi & Static IP',
      stChk:'Use Static IP Address',emgSec:'Emergency AP Failover',
      emgChk:'Auto-switch to Master Emergency AP when router drops',
      relSec:'Relays, Overload Protection & CSE7761 Calibration',relChk:'Enable Relay Outputs',
      loChk:'Active LOW Relay Logic (disable for Sonoff DUALR3)',flwChk:'Auto-follow Master load-shedding rules',
      fsChk:'Keep Relay ON on Master disconnect (Fail-Safe ON)',
      c1Max:'CH1 Overload Cut (W)',c2Max:'CH2 Overload Cut (W)',r2Min:'Relay 2 Cut Batt %',r2Rst:'Relay 2 Restore %',
      saveBtn:'💾 Save Settings & Reboot',otaSec:'Wireless Node Firmware Update (Web OTA)',
      otaBtn:'⬆️ Upload Firmware (.bin)',rstBtn:'Clear Wi-Fi & Open Setup AP',
      ok:'Connected to Master',emg:'Connected (EMG AP)',off:'Disconnected',ovl:'OVERLOAD! Tap to Reset',
      saved:'✅ Saved! Rebooting...',fail:'❌ Save failed',rstAsk:'Clear Wi-Fi and open Setup AP?',btn:'عربي'}
};

function applyLang(l){
  LANG=(l==='en')?'en':'ar';
  document.documentElement.lang=LANG; document.documentElement.dir=(LANG==='ar')?'rtl':'ltr';
  const t=D[LANG];
  document.querySelectorAll('[data-i]').forEach(el=>{const k=el.getAttribute('data-i');if(t[k])el.textContent=t[k];});
  document.getElementById('langBtn').textContent=t.btn;
  if(LAST) renderStatus(LAST);
}
async function toggleLang(){
  const nxt=(LANG==='ar')?'en':'ar'; applyLang(nxt);
  try{await fetch('/api/lang',{method:'POST',body:new URLSearchParams({lang:nxt})});}catch(e){}
}
function tSt(){document.getElementById('stBox').style.display=document.getElementById('st_en').checked?'block':'none';}
function tEmg(){document.getElementById('emgBox').style.display=document.getElementById('emg_en').checked?'block':'none';}

async function toggleCh(ch){
  try{await fetch('/api/relay',{method:'POST',body:new URLSearchParams({ch})}); setTimeout(loadSat,250);}catch(e){}
}

function renderStatus(d){
  const t=D[LANG], st=document.getElementById('st');
  if(d.online && d.on_emg){st.textContent='📡 '+t.emg;st.className='badge wn';}
  else if(d.online){st.textContent=t.ok;st.className='badge ok';}
  else{st.textContent=t.off;st.className='badge er';}

  const ms=document.getElementById('mtrSt');
  if(d.mtr){ms.style.display='inline-block';ms.textContent='CSE7761 OK';ms.className='badge ok';}
  else ms.style.display='none';

  document.getElementById('ipTxt').textContent=(d.ip||'-')+' | '+(d.rssi||0)+' dBm';
  document.getElementById('lineVF').textContent=d.mtr?(d.v.toFixed(1)+' V · '+(d.hz>10?d.hz.toFixed(1)+' Hz':'50 Hz')):'No Meter';
  document.getElementById('w1').textContent=Math.round(d.w1||0);
  document.getElementById('i1').textContent=(d.i1||0).toFixed(2);
  document.getElementById('w2').textContent=Math.round(d.w2||0);
  document.getElementById('i2').textContent=(d.i2||0).toFixed(2);

  const b1=document.getElementById('btnR1'), b2=document.getElementById('btnR2');
  b1.className='rbtn '+(d.ov1?'rovl':(d.r1?'ron':'roff')); b1.textContent=d.ov1?t.ovl:(d.r1?'ON':'OFF');
  b2.className='rbtn '+(d.ov2?'rovl':(d.r2?'ron':'roff')); b2.textContent=d.ov2?t.ovl:(d.r2?'ON':'OFF');

  document.getElementById('bp').textContent=d.bp;
  document.getElementById('bv').textContent=(d.bv||0).toFixed(1);
  document.getElementById('lw').textContent=d.lw;
  document.getElementById('pvw').textContent=Math.round(d.pvw||0);
  document.getElementById('archFoot').textContent=(d.arch||'ESP')+' · RAM: '+(d.heap||0)+' KB · Nour Almoslem';
}

async function loadSat(){
  try{
    const r=await fetch('/api/status');const d=await r.json(); LAST=d;
    if(!window._init){
      window._init=true; applyLang(d.lang||'ar');
      document.getElementById('name').value=d.name||'Node-1';
      document.getElementById('role').value=d.role??2;
      document.getElementById('mhost').value=d.mhost||'192.168.10.100';
      document.getElementById('poll').value=d.poll||1500;
      document.getElementById('ssid').value=d.ssid||'';
      document.getElementById('st_en').checked=!!d.st_en;
      document.getElementById('st_ip').value=d.st_ip||'192.168.10.120';
      document.getElementById('st_gw').value=d.st_gw||'192.168.10.1';
      document.getElementById('st_sn').value=d.st_sn||'255.255.255.0';
      document.getElementById('st_dns').value=d.st_dns||'192.168.10.1';
      document.getElementById('emg_en').checked=(d.emg_en!==false);
      document.getElementById('emg_ss').value=d.emg_ss||'Solar2Matter-EMG';
      document.getElementById('emg_ip').value=d.emg_ip||'192.168.50.1';
      document.getElementById('relen').checked=!!d.relen;
      document.getElementById('actlo').checked=!!d.actlo;
      document.getElementById('flwm').checked=!!d.flwm;
      document.getElementById('fson').checked=!!d.fson;
      document.getElementById('c1max').value=d.c1max??2200;
      document.getElementById('c2max').value=d.c2max??2200;
      document.getElementById('calv').value=(d.calv||1).toFixed(3);
      document.getElementById('cali1').value=(d.cali1||1).toFixed(3);
      document.getElementById('cali2').value=(d.cali2||1).toFixed(3);
      document.getElementById('r2min').value=d.r2min||35;
      document.getElementById('r2rst').value=d.r2rst||55;
      tSt(); tEmg();
    } else renderStatus(d);
  }catch(e){}
}

async function saveSat(e){
  e.preventDefault();
  const b=new URLSearchParams(new FormData(e.target));
  b.set('lang',LANG);
  ['st_en','emg_en','relen','actlo','flwm','fson'].forEach(k=>{b.set(k,document.getElementById(k).checked?'1':'0');});
  const r=await fetch('/api/save',{method:'POST',body:b});
  document.getElementById('msg').textContent=r.ok?D[LANG].saved:D[LANG].fail;
}

function uploadOta(){
  const inp=document.getElementById('otaFile'); if(!inp.files.length) return;
  const fd=new FormData(); fd.append('firmware',inp.files[0]);
  const bar=document.getElementById('otaBar'),fill=document.getElementById('otaFill'),msg=document.getElementById('otaMsg');
  bar.style.display='block'; fill.style.width='0%'; msg.textContent='Uploading...';
  const xhr=new XMLHttpRequest(); xhr.open('POST','/api/ota',true);
  xhr.upload.onprogress=e=>{if(e.lengthComputable) fill.style.width=Math.round((e.loaded/e.total)*100)+'%';};
  xhr.onload=()=>{msg.textContent=(xhr.status===200)?'✅ OTA OK! Rebooting...':'❌ OTA Failed';};
  xhr.onerror=()=>{msg.textContent='❌ OTA Error';};
  xhr.send(fd);
}

async function rstWifi(){if(!confirm(D[LANG].rstAsk))return;await fetch('/api/resetwifi',{method:'POST'});}
loadSat();setInterval(loadSat,1500);
</script></body></html>
)rawliteral";

void setupWebServer() {
  server.on("/", HTTP_GET, []() { server.send_P(200, "text/html", SAT_HTML); });
  server.onNotFound([]() {
    if (apMode) {
      server.sendHeader("Location", String("http://") + WiFi.softAPIP().toString() + "/", true);
      server.send(302, "text/plain", "");
    } else {
      server.send(404, "text/plain", "Not found");
    }
  });

  server.on("/api/lang", HTTP_POST, []() {
    String l = server.arg("lang"); l.trim();
    cfgLang = (l == "en") ? "en" : "ar";
    saveLangOnly();
    server.send(200, "application/json", "{\"ok\":true}");
  });

  server.on("/api/relay", HTTP_POST, []() {
    uint8_t ch = (uint8_t)server.arg("ch").toInt();
    if (ch == 1) {
      bool nxt = server.hasArg("state") ? (server.arg("state") == "1") : !relay1State;
      setChannelState(1, nxt);
    } else if (ch == 2) {
      bool nxt = server.hasArg("state") ? (server.arg("state") == "1") : !relay2State;
      setChannelState(2, nxt);
    }
    server.send(200, "application/json", "{\"ok\":true}");
  });

  server.on("/api/status", HTTP_GET, []() {
    JsonDocument doc;
    doc["lang"]   = cfgLang;
    doc["arch"]   = SAT_ARCH;
    doc["online"] = mData.online;
    doc["on_emg"] = onEmergencyLink;
    doc["ip"]     = apMode ? WiFi.softAPIP().toString() : WiFi.localIP().toString();
    doc["rssi"]   = WiFi.RSSI();
    doc["heap"]   = (uint32_t)(ESP.getFreeHeap() / 1024UL);
    doc["mtr"]    = meter.ready;
    doc["v"]      = meter.volt;
    doc["hz"]     = meter.freq;
    doc["i1"]     = meter.i1;
    doc["w1"]     = meter.w1;
    doc["ov1"]    = ovl1Tripped;
    doc["i2"]     = meter.i2;
    doc["w2"]     = meter.w2;
    doc["ov2"]    = ovl2Tripped;
    doc["bp"]     = mData.battPct;
    doc["bv"]     = mData.battVolt;
    doc["lw"]     = mData.loadW;
    doc["pvw"]    = mData.pvW;
    doc["r1"]     = relay1State;
    doc["r2"]     = relay2State;
    doc["name"]   = cfgNodeName;
    doc["role"]   = cfgNodeRole;
    doc["mhost"]  = cfgMasterHost;
    doc["poll"]   = cfgPollMs;
    doc["ssid"]   = cfgSsid;
    doc["st_en"]  = cfgStaticEn;
    doc["st_ip"]  = cfgStaticIp;
    doc["st_gw"]  = cfgGateway;
    doc["st_sn"]  = cfgSubnet;
    doc["st_dns"] = cfgDns;
    doc["emg_en"] = cfgEmgEn;
    doc["emg_ss"] = cfgEmgSsid;
    doc["emg_ip"] = cfgEmgHost;
    doc["relen"]  = cfgRelayEn;
    doc["actlo"]  = cfgRelayActLow;
    doc["flwm"]   = cfgFollowMaster;
    doc["fson"]   = cfgFailSafeOn;
    doc["c1max"]  = cfgCh1MaxW;
    doc["c2max"]  = cfgCh2MaxW;
    doc["calv"]   = cfgCalV;
    doc["cali1"]  = cfgCalI1;
    doc["cali2"]  = cfgCalI2;
    doc["r2min"]  = cfgRel2MinBatt;
    doc["r2rst"]  = cfgRel2RestBatt;
    String out; serializeJson(doc, out);
    server.send(200, "application/json", out);
  });

  server.on("/api/save", HTTP_POST, []() {
    String ssid = server.arg("ssid"); ssid.trim();
    if (ssid.isEmpty()) { server.send(400, "text/plain", "Missing SSID"); return; }
    String pass = server.arg("pass");
    if (pass.length() > 0 || ssid != cfgSsid) cfgPass = pass;
    cfgSsid = ssid;

    cfgLang = (server.arg("lang") == "en") ? "en" : "ar";
    String nm = server.arg("name"); nm.trim(); if (!nm.isEmpty()) cfgNodeName = nm;
    cfgNodeRole = (uint8_t)constrain(server.arg("role").toInt(), 0, 2);
    String mh = server.arg("mhost"); mh.trim(); if (!mh.isEmpty()) cfgMasterHost = mh;
    cfgPollMs = (uint16_t)constrain(server.arg("poll").toInt(), 500, 10000);

    cfgStaticEn = (server.arg("st_en") == "1");
    String sip = server.arg("st_ip"); sip.trim(); if (!sip.isEmpty()) cfgStaticIp = sip;
    String sgw = server.arg("st_gw"); sgw.trim(); if (!sgw.isEmpty()) cfgGateway  = sgw;
    String ssn = server.arg("st_sn"); ssn.trim(); if (!ssn.isEmpty()) cfgSubnet   = ssn;
    String sdn = server.arg("st_dns");sdn.trim(); if (!sdn.isEmpty()) cfgDns      = sdn;

    cfgEmgEn = (server.arg("emg_en") == "1");
    String ess = server.arg("emg_ss"); ess.trim(); if (!ess.isEmpty()) cfgEmgSsid = ess;
    String epw = server.arg("emg_pw"); if (epw.length() >= 8) cfgEmgPass = epw;
    String eip = server.arg("emg_ip"); eip.trim(); if (!eip.isEmpty()) cfgEmgHost = eip;

    cfgRelayEn      = (server.arg("relen") == "1");
    cfgRelayActLow  = (server.arg("actlo") == "1");
    cfgFollowMaster = (server.arg("flwm")  == "1");
    cfgFailSafeOn   = (server.arg("fson")  == "1");
    cfgCh1MaxW      = (uint16_t)constrain(server.arg("c1max").toInt(), 0, 5000);
    cfgCh2MaxW      = (uint16_t)constrain(server.arg("c2max").toInt(), 0, 5000);
    float cv = server.arg("calv").toFloat(), c1 = server.arg("cali1").toFloat(), c2 = server.arg("cali2").toFloat();
    if (cv >= 0.5f && cv <= 1.5f) cfgCalV  = cv;
    if (c1 >= 0.5f && c1 <= 1.5f) cfgCalI1 = c1;
    if (c2 >= 0.5f && c2 <= 1.5f) cfgCalI2 = c2;
    cfgRel2MinBatt  = (uint8_t)constrain(server.arg("r2min").toInt(), 5, 95);
    cfgRel2RestBatt = (uint8_t)constrain(server.arg("r2rst").toInt(), (int)cfgRel2MinBatt + 5, 100);

    saveSettings();
    server.send(200, "application/json", "{\"ok\":true}");
    pendingReboot = true; rebootAtMs = millis() + 1000UL;
  });

  server.on("/api/resetwifi", HTTP_POST, []() {
    clearWifiSettings();
    server.send(200, "application/json", "{\"ok\":true}");
    pendingReboot = true; rebootAtMs = millis() + 800UL;
  });

  registerSatelliteOtaRoutes();
  server.begin();
}
