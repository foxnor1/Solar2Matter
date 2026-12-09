#pragma once
/*
 * web_ui.h — Bilingual AR/EN Dashboard, 8-Slot Mapping, Settings, Weather & Multi-Node API
 * واجهات الويب العربية/الإنجليزية ومسارات API للوحة الرئيسية والطقس والعقد وتحديث OTA
 */

// =========================================================================
// ===== 1. الصفحة الرئيسية V7.0 (محاذاه RTL/LTR مثالية + الطقس + العقد) ===
// =========================================================================
const char DASHBOARD_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html><html lang="ar" dir="rtl"><head>
<meta charset="UTF-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>Solar2Matter V7.0</title>
<style>
:root{--bg:#0b1120;--card:#131c31;--sub:#0f172a;--bd:#1e293b;--tx:#f1f5f9;--mu:#94a3b8;--ac:#38bdf8;--ok:#22c55e;--wn:#f59e0b;--er:#ef4444}
*{box-sizing:border-box;font-family:system-ui,-apple-system,sans-serif}
body{margin:0;background:var(--bg);color:var(--tx);padding:14px;max-width:680px;margin:auto}
.top{display:flex;flex-direction:column;gap:8px;margin-bottom:12px}
.top-r1{display:flex;justify-content:space-between;align-items:center;gap:8px}
.brand{font-size:1.18rem;font-weight:800;color:var(--ac);display:flex;align-items:center;gap:7px;direction:ltr;unicode-bidi:isolate}
.ver{font-size:.72rem;color:#cbd5e1;font-weight:600;background:var(--card);border:1px solid var(--bd);padding:2px 8px;border-radius:8px}
.acts{display:flex;align-items:center;gap:6px;flex-wrap:wrap}
.badge{padding:5px 10px;border-radius:20px;font-size:.73rem;font-weight:600;white-space:nowrap}
.ok{background:#14532d;color:#86efac}.er{background:#7f1d1d;color:#fca5a5}.wn{background:#78350f;color:#fde68a}
.nav{background:var(--card);border:1px solid var(--bd);color:var(--tx);padding:6px 11px;border-radius:10px;text-decoration:none;font-size:.79rem;cursor:pointer;white-space:nowrap}
.alertbar{background:#451a03;border:1px solid var(--wn);color:#fde68a;border-radius:12px;padding:9px 12px;margin-bottom:10px;font-size:.82rem;display:none}
.grid{display:grid;grid-template-columns:1fr 1fr;gap:10px;margin-bottom:10px}
.card{background:var(--card);border:1px solid var(--bd);border-radius:14px;padding:13px;margin-bottom:10px}
.grid .card{margin-bottom:0;display:flex;flex-direction:column}
.chead{display:flex;justify-content:space-between;align-items:center;gap:6px}
.lbl{color:var(--mu);font-size:.8rem;font-weight:600}
.pill{background:var(--sub);border:1px solid #26354d;color:#cbd5e1;padding:2px 8px;border-radius:999px;font-size:.72rem;font-weight:600;white-space:nowrap}
.ltr{direction:ltr;unicode-bidi:isolate;display:inline-block;font-variant-numeric:tabular-nums}
.val{font-size:1.58rem;font-weight:800;margin-top:6px;line-height:1.15;text-align:start;letter-spacing:-.2px}
.meta{display:flex;flex-direction:column;gap:3px;margin-top:7px;text-align:start}
.sub{color:var(--mu);font-size:.76rem;line-height:1.35;text-align:start}
.bar{height:6px;background:#1e293b;border-radius:6px;margin-top:8px;overflow:hidden;direction:ltr}
.fill{height:100%;background:linear-gradient(90deg,#f59e0b,#22c55e);width:0%;transition:.4s}
.fillB{background:linear-gradient(90deg,#38bdf8,#818cf8)}
.spark{width:100%;height:26px;margin-top:auto;padding-top:6px;display:block;direction:ltr}
.row{display:flex;justify-content:space-between;align-items:center;padding:8px 0;border-bottom:1px solid #1e293b;font-size:.84rem;gap:8px}
.row:last-child{border-bottom:none}
.chips{display:flex;gap:6px;flex-wrap:wrap;direction:ltr;unicode-bidi:isolate}
.chip{background:var(--sub);border:1px solid #26354d;padding:3px 8px;border-radius:8px;font-size:.77rem;color:#cbd5e1;font-variant-numeric:tabular-nums}
.wxGrid{display:grid;grid-template-columns:repeat(4,1fr);gap:8px;margin-top:8px}
.wxBox{background:var(--sub);border:1px solid #26354d;border-radius:10px;padding:8px;text-align:center}
.wxV{font-size:1rem;font-weight:700;margin-top:2px}
.wxL{font-size:.7rem;color:var(--mu)}
.wxFoot{margin-top:8px;padding-top:7px;border-top:1px solid #1e293b;display:flex;justify-content:space-between;align-items:center;flex-wrap:wrap;gap:6px;font-size:.77rem;color:#cbd5e1}
.nodesGrid{display:grid;grid-template-columns:1fr;gap:9px;margin-top:9px}
.ncard{background:var(--sub);border:1px solid #26354d;border-radius:12px;padding:10px 11px}
.nhead{display:flex;justify-content:space-between;align-items:center;gap:6px;flex-wrap:wrap;margin-bottom:7px}
.nname{font-weight:700;font-size:.88rem;color:var(--tx)}
.nch{display:flex;justify-content:space-between;align-items:center;gap:8px;padding:6px 0;border-top:1px solid #1e293b;font-size:.8rem}
.rbtn{border:none;border-radius:8px;padding:5px 12px;font-size:.75rem;font-weight:700;cursor:pointer;min-width:56px}
.ron{background:#15803d;color:#dcfce7}.roff{background:#334155;color:#cbd5e1}.rovl{background:#991b1b;color:#fecaca}
.foot{display:flex;justify-content:space-between;flex-wrap:wrap;gap:6px;color:var(--mu);font-size:.73rem;margin-top:8px;padding:0 4px}
.credit{text-align:center;color:#64748b;font-size:.72rem;margin-top:10px;padding-top:8px;border-top:1px solid #1e293b}
.credit b{color:var(--ac)}
@media(max-width:440px){.wxGrid{grid-template-columns:1fr 1fr}}
</style></head><body>
<div class="top">
  <div class="top-r1">
    <div class="brand">⚡ Solar2Matter <span class="ver">V7.0 Modular</span></div>
    <button class="nav" id="langBtn" onclick="toggleLang()">EN</button>
  </div>
  <div class="acts">
    <span id="st" class="badge er">...</span>
    <span id="mst" class="badge er">Matter</span>
    <span id="emgSt" class="badge wn" style="display:none">EMG AP</span>
    <a class="nav" href="/mapping" data-i="map">🔀 الربط</a>
    <a class="nav" href="/settings" data-i="set">⚙️ الإعدادات</a>
  </div>
</div>

<div id="smartBar" class="alertbar"></div>

<div class="grid">
  <div class="card">
    <div class="chead"><span class="lbl" data-i="batt">البطارية</span><span class="pill ltr" id="bnw">0 W</span></div>
    <div class="val"><span class="ltr"><span id="bp">0</span>%</span></div>
    <div class="bar"><div id="bpBar" class="fill"></div></div>
    <div class="meta">
      <div class="sub"><span class="ltr"><span id="bv">0.0</span> V · +<span id="bc">0</span>A / -<span id="bd">0</span>A</span></div>
      <div class="sub" id="bestTxt">—</div>
    </div>
    <svg id="spBp" class="spark" viewBox="0 0 140 26" preserveAspectRatio="none"></svg>
  </div>

  <div class="card">
    <div class="chead"><span class="lbl" data-i="load">حمل المنزل</span><span class="pill ltr" id="lp2">0%</span></div>
    <div class="val"><span class="ltr"><span id="lw">0</span> W</span></div>
    <div class="bar"><div id="lpBar" class="fill fillB"></div></div>
    <div class="meta">
      <div class="sub"><span class="ltr"><span id="ov">0</span> V · <span id="lva">0</span> VA</span></div>
      <div class="sub" style="color:#38bdf8"><span data-i="today">اليوم:</span> <span class="ltr"><span id="ldKwh">0.00</span> kWh</span></div>
    </div>
    <svg id="spLw" class="spark" viewBox="0 0 140 26" preserveAspectRatio="none"></svg>
  </div>

  <div class="card">
    <div class="chead"><span class="lbl" data-i="solar">الألواح الشمسية</span><span class="pill"><span data-i="cov">تغطية</span> <span class="ltr" id="scov">0%</span></span></div>
    <div class="val"><span class="ltr"><span id="pvw">0</span> W</span></div>
    <div class="meta">
      <div class="sub"><span class="ltr">PV1: <span id="p1v">0</span> V · <span id="p1a">0</span> A</span></div>
      <div class="sub" style="color:#fbbf24"><span data-i="today">اليوم:</span> <span class="ltr"><span id="pvKwh">0.00</span> kWh</span></div>
    </div>
    <svg id="spPv" class="spark" viewBox="0 0 140 26" preserveAspectRatio="none"></svg>
  </div>

  <div class="card">
    <div class="chead"><span class="lbl" data-i="mode">وضع الإنفرتر</span><span class="pill ltr" id="srcTag">WS</span></div>
    <div class="val" style="font-size:1.35rem"><span class="ltr" id="md">-</span></div>
    <div class="meta">
      <div class="sub"><span class="ltr" id="pr">-</span></div>
      <div class="sub"><span data-i="wifiLbl">الشبكة:</span> <span class="ltr" id="wifiSsid">-</span></div>
      <div class="sub" style="color:#38bdf8"><span class="ltr" id="wifiIp">-</span></div>
    </div>
  </div>
</div>

<div id="wxCard" class="card">
  <div class="chead">
    <span class="lbl" id="wxTitle">🌤️ الطقس والإشعاع الشمسي</span>
    <div style="display:flex;align-items:center;gap:6px">
      <span class="pill" id="wxDesc">...</span>
      <button class="nav" style="padding:3px 8px;font-size:.72rem" onclick="refreshWx()" title="Refresh">🔄</button>
    </div>
  </div>
  <div class="wxGrid">
    <div class="wxBox"><div class="wxL" data-i="wxT">الحرارة</div><div class="wxV ltr" id="wxTemp">--°C</div></div>
    <div class="wxBox"><div class="wxL" data-i="wxC">الغيوم</div><div class="wxV ltr" id="wxCloud">--%</div></div>
    <div class="wxBox"><div class="wxL" data-i="wxR">الإشعاع</div><div class="wxV ltr" id="wxRad">-- W/m²</div></div>
    <div class="wxBox"><div class="wxL" data-i="wxH">الرطوبة</div><div class="wxV ltr" id="wxHum">--%</div></div>
  </div>
  <div class="wxFoot">
    <span><b data-i="wxTmrw">توقعات الغد:</b> <span id="wxTmrwDesc">-</span></span>
    <span class="ltr" id="wxTmrwMeta">--</span>
  </div>
</div>

<div id="nodesCard" class="card">
  <div class="chead">
    <span class="lbl" data-i="nodesSec">🛰️ العقد الطرفية والعدادات (DUALR3 / Satellite)</span>
    <span class="pill ltr" id="nodesSum">0 online · 0 W</span>
  </div>
  <div id="nodesBox" class="nodesGrid">
    <div class="sub" data-i="noNodes">لا توجد عقد طرفية متصلة حالياً.</div>
  </div>
</div>

<div class="card">
  <div class="lbl" style="margin-bottom:6px" data-i="details">تفاصيل الإنفرتر الحية</div>
  <div class="row"><span data-i="grid">الشبكة (Grid)</span><div class="chips"><span class="chip" id="gv">0 V</span><span class="chip" id="gf">0 Hz</span></div></div>
  <div class="row"><span data-i="acout">الخرج (AC Out)</span><div class="chips"><span class="chip" id="ov2">0 V</span><span class="chip" id="of">0 Hz</span></div></div>
  <div class="row"><span data-i="pv1">الألواح (PV1)</span><div class="chips"><span class="chip" id="r1v">0 V</span><span class="chip" id="r1a">0 A</span><span class="chip" id="r1w">0 W</span></div></div>
  <div class="row" id="pv2Row" style="display:none"><span data-i="pv2">الألواح (PV2)</span><div class="chips"><span class="chip" id="r2v">0 V</span><span class="chip" id="r2a">0 A</span><span class="chip" id="r2w">0 W</span></div></div>
  <div class="row"><span data-i="temps">الحرارات</span><div class="chips" id="temps"><span class="chip">-</span></div></div>
  <div class="row" id="errRow" style="display:none"><span data-i="alerts">تنبيهات الإنفرتر</span><div class="chips"><span class="chip" style="color:#fca5a5" id="errTxt"></span></div></div>
</div>

<div class="foot">
  <span id="lastSeen">-</span>
  <span id="upTxt">-</span>
  <span id="ramTxt" class="ltr">-</span>
</div>
<div class="credit">
  <span data-i="devBy">تطوير:</span> <b>Nour Almoslem</b> · <span id="brdTxt" class="ltr">ESP32</span>
</div>

<script>
let LANG='ar', LAST=null;
const DICT={
  ar:{map:'🔀 الربط',set:'⚙️ الإعدادات',batt:'البطارية',load:'حمل المنزل',solar:'الألواح الشمسية',mode:'وضع الإنفرتر',
      details:'تفاصيل الإنفرتر الحية',grid:'الشبكة (Grid)',acout:'الخرج (AC Out)',pv1:'الألواح (PV1)',pv2:'الألواح (PV2)',
      temps:'الحرارات',alerts:'تنبيهات الإنفرتر',cov:'تغطية',okInv:'متصل بالإنفرتر',okSer:'متصل (Serial)',
      noSer:'لا يوجد رد (Serial)',wsNoInv:'WS متصل - لا إنفرتر',disc:'منقطع',mOk:'Matter متصل',mWait:'Matter بانتظار الإقران',
      emg:'طوارئ AP',last:'آخر قراءة:',ago:'منذ',sec:'ث',none:'لا توجد',up:'التشغيل:',d:'ي',h:'س',m:'د',today:'اليوم:',
      rem:'متبقي:',fullIn:'يمتلئ خلال:',aBatt:'بطارية منخفضة',aTemp:'حرارة إنفرتر مرتفعة',aLoad:'حمل مرتفع',
      wxTitle:'🌤️ الطقس والإشعاع الشمسي',wxT:'الحرارة',wxC:'الغيوم',wxR:'الإشعاع',wxH:'الرطوبة',wxTmrw:'توقعات الغد:',
      nodesSec:'🛰️ العقد الطرفية والعدادات (DUALR3 / Satellite)',noNodes:'لا توجد عقد طرفية متصلة حالياً.',
      wifiLbl:'الشبكة:',ch1:'المخرج 1',ch2:'المخرج 2',ovl:'حمل زائد!',off:'منقطع',devBy:'تطوير:',btn:'EN'},
  en:{map:'🔀 Mapping',set:'⚙️ Settings',batt:'Battery',load:'Home Load',solar:'Solar PV',mode:'Inverter Mode',
      details:'Live Inverter Details',grid:'Grid Input',acout:'AC Output',pv1:'Solar (PV1)',pv2:'Solar (PV2)',
      temps:'Temperatures',alerts:'Inverter Alerts',cov:'Cover',okInv:'Inverter Connected',okSer:'Connected (Serial)',
      noSer:'No Serial Reply',wsNoInv:'WS OK - No Inverter',disc:'Disconnected',mOk:'Matter Paired',mWait:'Matter Pairing',
      emg:'EMG AP',last:'Last Seen:',ago:'',sec:'s ago',none:'None',up:'Uptime:',d:'d',h:'h',m:'m',today:'Today:',
      rem:'Left:',fullIn:'Full in:',aBatt:'Low Battery',aTemp:'High Inverter Temp',aLoad:'High Load',
      wxTitle:'🌤️ Weather & Solar Irradiance',wxT:'Temp',wxC:'Clouds',wxR:'Irradiance',wxH:'Humidity',wxTmrw:'Tomorrow:',
      nodesSec:'🛰️ Satellite Nodes & Meters (DUALR3 / Satellite)',noNodes:'No satellite nodes connected yet.',
      wifiLbl:'Wi-Fi:',ch1:'Output 1',ch2:'Output 2',ovl:'OVERLOAD!',off:'OFFLINE',devBy:'Developed by:',btn:'عربي'}
};

function wmoText(c){
  const ar=(LANG==='ar');
  if(c===0) return ar?'☀️ صافي':'☀️ Clear';
  if(c<=2)  return ar?'⛅ غائم جزئياً':'⛅ Partly Cloudy';
  if(c===3) return ar?'☁️ غائم':'☁️ Overcast';
  if(c>=45&&c<=48) return ar?'🌫️ ضباب':'🌫️ Fog';
  if(c>=51&&c<=67) return ar?'🌧️ مطر':'🌧️ Rain';
  if(c>=71&&c<=77) return ar?'❄️ ثلج':'❄️ Snow';
  if(c>=80&&c<=82) return ar?'🌦️ زخات مطر':'🌦️ Showers';
  if(c>=95) return ar?'⛈️ عاصفة رعدية':'⛈️ Thunderstorm';
  return ar?'🌤️ متقلب':'🌤️ Variable';
}

function applyLang(l){
  LANG=(l==='en')?'en':'ar';
  document.documentElement.lang=LANG;
  document.documentElement.dir=(LANG==='ar')?'rtl':'ltr';
  const t=DICT[LANG];
  document.querySelectorAll('[data-i]').forEach(el=>{const k=el.getAttribute('data-i');if(t[k])el.textContent=t[k];});
  document.getElementById('wxTitle').textContent=t.wxTitle;
  document.getElementById('langBtn').textContent=t.btn;
  if(LAST) renderLive(LAST);
}

async function toggleLang(){
  const nxt=(LANG==='ar')?'en':'ar';
  applyLang(nxt);
  try{await fetch('/api/lang',{method:'POST',body:new URLSearchParams({lang:nxt})});}catch(e){}
}

function drawSpark(id,arr,color){
  const el=document.getElementById(id);
  if(!el||!arr||arr.length<2){if(el)el.innerHTML='';return;}
  const w=140,h=26,pad=2;
  let mn=Math.min(...arr),mx=Math.max(...arr);
  if(mx===mn){mx+=1;mn=Math.max(0,mn-1);}
  const pts=arr.map((v,i)=>(((i/(arr.length-1))*w).toFixed(1)+','+(h-pad-((v-mn)/(mx-mn))*(h-pad*2)).toFixed(1))).join(' ');
  el.innerHTML='<polyline fill="none" stroke="'+color+'" stroke-width="2" stroke-linecap="round" stroke-linejoin="round" points="'+pts+'"/>';
}

function fmtDur(mins,t){
  const a=Math.abs(mins), hh=Math.floor(a/60), mm=a%60;
  return (hh?hh+t.h+' ':'')+mm+t.m;
}

async function toggleNodeRelay(id,ch){
  try{
    await fetch('/api/nodes/relay',{method:'POST',body:new URLSearchParams({id,ch})});
    setTimeout(poll,600);
  }catch(e){}
}
async function deleteNode(id){
  try{
    await fetch('/api/nodes/delete',{method:'POST',body:new URLSearchParams({id})});
    setTimeout(poll,300);
  }catch(e){}
}
async function refreshWx(){
  document.getElementById('wxDesc').textContent='...';
  try{await fetch('/api/wx/refresh',{method:'POST'});}catch(e){}
  setTimeout(poll,300);
}

function renderNodes(d){
  const t=DICT[LANG];
  const box=document.getElementById('nodesBox');
  const list=d.nodes||[];
  const onCnt=list.filter(n=>n.on).length;
  const totW=Math.round(d.sat_w||0);
  document.getElementById('nodesSum').textContent=onCnt+' online · '+totW+' W';
  if(!list.length){
    box.innerHTML='<div class="sub">'+t.noNodes+'</div>';
    return;
  }
  box.innerHTML='';
  list.forEach(n=>{
    const card=document.createElement('div');
    card.className='ncard';
    const bCls=n.on?(n.lnk==='EMG'?'wn':'ok'):'er';
    const bTxt=n.on?(n.lnk==='EMG'?'EMG':'LAN'):t.off;
    const vChip=n.mtr?('<span class="chip">'+n.v.toFixed(1)+' V'+(n.hz>10?(' · '+n.hz.toFixed(1)+' Hz'):'')+'</span>'):'';
    const c1Info=n.mtr?(n.i1.toFixed(2)+' A · '+Math.round(n.w1)+' W'):(n.r1?'ON':'OFF');
    const c2Info=n.mtr?(n.i2.toFixed(2)+' A · '+Math.round(n.w2)+' W'):(n.r2?'ON':'OFF');
    const b1Cls=n.ov1?'rovl':(n.r1?'ron':'roff');
    const b2Cls=n.ov2?'rovl':(n.r2?'ron':'roff');
    const b1Txt=n.ov1?t.ovl:(n.r1?'ON':'OFF');
    const b2Txt=n.ov2?t.ovl:(n.r2?'ON':'OFF');
    const safeId=n.id.replace(/'/g,"\\'");
    card.innerHTML=
      '<div class="nhead">'+
        '<div><span class="nname">'+n.id+'</span> <span class="sub ltr" style="margin:0 4px">('+n.ip+')</span></div>'+
        '<div class="chips">'+vChip+'<span class="badge '+bCls+'">'+bTxt+'</span>'+(!n.on?('<button class="nav" style="padding:2px 7px;font-size:.7rem" onclick="deleteNode(\''+safeId+'\')">✕</button>'):'')+'</div>'+
      '</div>'+
      '<div class="nch">'+
        '<span>'+t.ch1+': <b class="ltr">'+c1Info+'</b></span>'+
        '<button class="rbtn '+b1Cls+'" onclick="toggleNodeRelay(\''+safeId+'\',1)">'+b1Txt+'</button>'+
      '</div>'+
      '<div class="nch">'+
        '<span>'+t.ch2+': <b class="ltr">'+c2Info+'</b></span>'+
        '<button class="rbtn '+b2Cls+'" onclick="toggleNodeRelay(\''+safeId+'\',2)">'+b2Txt+'</button>'+
      '</div>';
    box.appendChild(card);
  });
}

function renderLive(d){
  const t=DICT[LANG];
  const st=document.getElementById('st');
  if(d.src==='serial'){
    st.textContent=d.inv?t.okSer:t.noSer; st.className='badge '+(d.inv?'ok':'er');
  } else {
    if(d.ws && d.inv){st.textContent=t.okInv;st.className='badge ok';}
    else if(d.ws){st.textContent=t.wsNoInv;st.className='badge er';}
    else{st.textContent=t.disc;st.className='badge er';}
  }
  const mst=document.getElementById('mst');
  mst.textContent=d.mc?t.mOk:t.mWait; mst.className='badge '+(d.mc?'ok':'er');

  const est=document.getElementById('emgSt');
  if(d.emg_on){est.style.display='inline-block';est.textContent='📡 '+t.emg+' ('+(d.emg_cli||0)+')';}
  else est.style.display='none';

  const sa=[];
  if(d.ab) sa.push(t.aBatt+' ('+d.bp+'%)');
  if(d.at) sa.push(t.aTemp+' ('+Math.round(d.it)+'°C)');
  if(d.al) sa.push(t.aLoad+' ('+d.lw+' W)');
  const sb=document.getElementById('smartBar');
  if(sa.length){sb.style.display='block';sb.textContent='⚠️ '+sa.join(' | ');} else sb.style.display='none';

  document.getElementById('bp').textContent=d.bp;
  document.getElementById('bpBar').style.width=Math.min(100,Math.max(0,d.bp))+'%';
  document.getElementById('bv').textContent=d.bv.toFixed(1);
  document.getElementById('bc').textContent=d.bc.toFixed(0);
  document.getElementById('bd').textContent=d.bd.toFixed(0);
  const bnw=Math.round(d.bnw), bnwEl=document.getElementById('bnw');
  bnwEl.textContent=(bnw>0?'+':'')+bnw+' W';
  bnwEl.style.color=bnw>=0?'#86efac':'#fca5a5';

  const bestEl=document.getElementById('bestTxt');
  if(d.best>0) bestEl.textContent='⏳ '+t.rem+' '+fmtDur(d.best,t);
  else if(d.best<0) bestEl.textContent='⚡ '+t.fullIn+' '+fmtDur(d.best,t);
  else bestEl.textContent='—';

  document.getElementById('lw').textContent=d.lw;
  document.getElementById('lp2').textContent=d.lp+'%';
  document.getElementById('lpBar').style.width=Math.min(100,Math.max(0,d.lp))+'%';
  document.getElementById('ov').textContent=d.ov.toFixed(0);
  document.getElementById('lva').textContent=d.lva;
  document.getElementById('ldKwh').textContent=(d.ldkwh||0).toFixed(2);

  document.getElementById('pvw').textContent=d.pvw.toFixed(0);
  document.getElementById('scov').textContent=Math.round(d.scov)+'%';
  document.getElementById('p1v').textContent=d.p1v.toFixed(0);
  document.getElementById('p1a').textContent=d.p1a.toFixed(1);
  document.getElementById('pvKwh').textContent=(d.pvkwh||0).toFixed(2);

  document.getElementById('srcTag').textContent=(d.src==='serial')?'UART':'WS';
  document.getElementById('md').textContent=d.md;
  document.getElementById('pr').textContent=d.pr+(d.src==='serial'?' · PI30':(' · '+d.host));
  document.getElementById('wifiSsid').textContent=d.ssid||'-';
  document.getElementById('wifiIp').textContent=d.ip||'-';

  if(d.wx && d.wx.ok){
    document.getElementById('wxDesc').textContent=wmoText(d.wx.c);
    document.getElementById('wxTemp').textContent=d.wx.t.toFixed(1)+'°C';
    document.getElementById('wxCloud').textContent=d.wx.cl+'%';
    document.getElementById('wxRad').textContent=Math.round(d.wx.rad)+' W/m²';
    document.getElementById('wxHum').textContent=d.wx.rh+'%';
    document.getElementById('wxTmrwDesc').textContent=wmoText(d.wx.tc);
    document.getElementById('wxTmrwMeta').textContent=
      d.wx.tmin.toFixed(0)+'°/'+d.wx.tmax.toFixed(0)+'°C · ☀️ '+(d.wx.tsun||0).toFixed(1)+'h · '+d.wx.trad.toFixed(1)+' MJ';
  } else {
    document.getElementById('wxDesc').textContent=(d.wx && d.wx.err)?d.wx.err:'...';
    document.getElementById('wxTmrwDesc').textContent=(LANG==='ar')?'اضغط 🔄 للتحديث':'Tap 🔄 to refresh';
  }

  renderNodes(d);

  document.getElementById('gv').textContent=d.gv.toFixed(0)+' V';
  document.getElementById('gf').textContent=d.gf.toFixed(1)+' Hz';
  document.getElementById('ov2').textContent=d.ov.toFixed(0)+' V';
  document.getElementById('of').textContent=d.of.toFixed(1)+' Hz';
  document.getElementById('r1v').textContent=d.p1v.toFixed(0)+' V';
  document.getElementById('r1a').textContent=d.p1a.toFixed(1)+' A';
  document.getElementById('r1w').textContent=d.p1w.toFixed(0)+' W';

  const pv2=document.getElementById('pv2Row');
  if(d.p2v>0 || d.p2w>0){
    pv2.style.display='flex';
    document.getElementById('r2v').textContent=d.p2v.toFixed(0)+' V';
    document.getElementById('r2a').textContent=d.p2a.toFixed(1)+' A';
    document.getElementById('r2w').textContent=d.p2w.toFixed(0)+' W';
  } else pv2.style.display='none';

  let tHtml='';
  if(d.it>-50) tHtml+='<span class="chip">INV '+d.it.toFixed(0)+'°C</span>';
  if(d.t0>-50) tHtml+='<span class="chip">S1 '+d.t0.toFixed(0)+'°C</span>';
  if(d.t1>-50) tHtml+='<span class="chip">S2 '+d.t1.toFixed(0)+'°C</span>';
  if(d.et>-50) tHtml+='<span class="chip">ESP '+d.et.toFixed(0)+'°C</span>';
  document.getElementById('temps').innerHTML=tHtml||'<span class="chip">-</span>';

  const er=(d.fc||'')+(d.wc?(' '+d.wc):'');
  const erRow=document.getElementById('errRow');
  if(er.trim().length>0){erRow.style.display='flex';document.getElementById('errTxt').textContent=er.trim();}
  else erRow.style.display='none';

  const ageTxt=(d.age>=0)?(LANG==='ar'?(t.ago+' '+d.age+' '+t.sec):(d.age+t.sec)):t.none;
  const dd=Math.floor(d.up/86400),hh=Math.floor((d.up%86400)/3600),mm=Math.floor((d.up%3600)/60);
  document.getElementById('lastSeen').textContent=t.last+' '+ageTxt;
  document.getElementById('upTxt').textContent=t.up+' '+(dd?dd+t.d+' ':'')+hh+t.h+' '+mm+t.m;
  document.getElementById('ramTxt').textContent='RAM: '+d.heap+' KB'+(d.minheap?' (Min '+d.minheap+' KB)':'');
  if(d.brd) document.getElementById('brdTxt').textContent=d.brd;
}

async function poll(){
  try{
    const r=await fetch('/api/live');const d=await r.json();
    const first=(LAST===null);
    LAST=d;
    if(first && d.lang) applyLang(d.lang);
    else renderLive(d);
  }catch(e){}
}
async function pollHist(){
  try{
    const r=await fetch('/api/history');const h=await r.json();
    drawSpark('spBp',h.bp,'#22c55e');
    drawSpark('spLw',h.lw,'#38bdf8');
    drawSpark('spPv',h.pv,'#f59e0b');
  }catch(e){}
}
poll();pollHist();
setInterval(poll,2000);
setInterval(pollHist,10000);
</script></body></html>
)rawliteral";

// =========================================================================
// ===== 2. صفحة ربط بطاقات Matter الثمانية (/mapping) =====================
// =========================================================================
const char MAPPING_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html><html lang="ar" dir="rtl"><head>
<meta charset="UTF-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>Solar2Matter V7.0 Mapping</title>
<style>
:root{--bg:#0b1120;--card:#131c31;--bd:#1e293b;--tx:#f1f5f9;--mu:#94a3b8;--ac:#38bdf8}
*{box-sizing:border-box;font-family:system-ui,-apple-system,sans-serif}
body{margin:0;background:var(--bg);color:var(--tx);padding:14px;max-width:650px;margin:auto}
.top{display:flex;justify-content:space-between;align-items:center;margin-bottom:12px;gap:8px;flex-wrap:wrap}
.nav{background:var(--card);border:1px solid var(--bd);color:var(--tx);padding:6px 10px;border-radius:10px;text-decoration:none;font-size:.82rem;cursor:pointer}
.card{background:var(--card);border:1px solid var(--bd);border-radius:14px;padding:14px;margin-bottom:12px}
.hint{background:#090e1a;border:1px solid #26354d;border-radius:10px;padding:9px 11px;font-size:.79rem;color:#cbd5e1;line-height:1.5}
.slot{background:#090e1a;border:1px solid #26354d;border-radius:11px;padding:11px;margin-bottom:10px}
.shead{display:flex;justify-content:space-between;align-items:center;margin-bottom:8px;gap:6px;flex-wrap:wrap}
.stitle{font-weight:700;color:var(--ac);font-size:.88rem}
.sbadge{background:#1e293b;color:#e2e8f0;padding:3px 9px;border-radius:14px;font-size:.75rem;font-weight:600}
.sval{background:#0f172a;border:1px solid #334155;color:#86efac;padding:3px 9px;border-radius:14px;font-size:.76rem;direction:ltr}
.grid2{display:grid;grid-template-columns:2fr 1fr;gap:8px;margin-bottom:7px}
select,input[type=text]{width:100%;background:#131c31;color:#fff;border:1px solid #334155;border-radius:8px;padding:8px 9px;font-size:.84rem;direction:ltr}
.btn{display:block;width:100%;padding:11px;border:none;border-radius:10px;font-size:.93rem;font-weight:600;cursor:pointer;margin-top:8px}
.b1{background:#0284c7;color:#fff}.b2{background:#334155;color:#fff}
#msg{text-align:center;color:#86efac;margin-top:10px;font-size:.86rem;min-height:20px}
</style></head><body>
<div class="top">
  <h3 id="ttl" style="margin:0;color:var(--ac)">🔀 ربط البطاقات الثمانية (V7.0)</h3>
  <div style="display:flex;gap:6px">
    <a class="nav" id="homeLnk" href="/">الرئيسية ←</a>
    <a class="nav" id="setLnk" href="/settings">⚙️ الإعدادات</a>
    <button class="nav" id="langBtn" onclick="toggleLang()">EN</button>
  </div>
</div>

<div class="card">
  <div id="noteBox" class="hint">
    تعديل المتغير أو معامل التحجيم (×1 / ÷10 / ÷1000) أو الاسم هنا يُطبَّق فوراً على بطاقات Matter دون إعادة إقران. يشمل أيضاً بيانات الطقس (حرارة، غيوم، إشعاع شمسي).
  </div>
</div>

<div class="card">
  <form id="mf" onsubmit="saveSlots(event)">
    <div id="list"></div>
    <button id="saveBtn" class="btn b1" type="submit">💾 حفظ وتطبيق الربط فوراً</button>
  </form>
  <button id="rstBtn" class="btn b2" onclick="resetSlots()">↺ استعادة التوزيع الافتراضي</button>
  <div id="msg"></div>
</div>

<script>
let LANG='ar', SLOTS=[];
const TXT={
  ar:{ttl:'🔀 ربط البطاقات الثمانية (V7.0)',home:'الرئيسية ←',set:'⚙️ الإعدادات',
      note:'تعديل المتغير أو معامل التحجيم (×1 / ÷10 / ÷1000) أو الاسم هنا يُطبَّق فوراً على بطاقات Matter دون إعادة إقران. يشمل أيضاً بيانات الطقس (حرارة، غيوم، إشعاع شمسي).',
      save:'💾 حفظ وتطبيق الربط فوراً',rst:'↺ استعادة التوزيع الافتراضي',
      saved:'✅ تم حفظ الربط وتحديث بطاقات Matter فوراً!',fail:'❌ فشل الحفظ.',
      rstOk:'✅ تم استعادة التوزيع الافتراضي.',rstAsk:'هل تريد استعادة التوزيع الافتراضي للبطاقات الثمانية؟',
      slot:'بطاقة',lblPh:'اسم البطاقة (Label)',btn:'EN'},
  en:{ttl:'🔀 8-Slot Matter Mapping (V7.0)',home:'← Dashboard',set:'⚙️ Settings',
      note:'Changing metric, scale (×1 / ÷10 / ÷1000), or label applies immediately without re-pairing Matter. Includes live Weather metrics (Temp, Clouds, Irradiance).',
      save:'💾 Save & Apply Mapping Now',rst:'↺ Reset to Defaults',
      saved:'✅ Mapping saved and pushed to Matter!',fail:'❌ Save failed.',
      rstOk:'✅ Restored default 8-slot mapping.',rstAsk:'Restore default 8-slot mapping?',
      slot:'Slot',lblPh:'Card Label',btn:'عربي'}
};
const KIND_LBL={
  ar:{0:'🌡️ حرارة (Temp)',1:'💧 رطوبة (Humidity)',2:'🔘 مفتاح (Switch)',3:'⚡ واط / إضاءة (Lux)'},
  en:{0:'🌡️ Temp',1:'💧 Humidity',2:'🔘 Switch',3:'⚡ Power / Lux'}
};
const METRICS=[
  [0,'استطاعة الألواح (W)','Solar PV Power (W)'],[1,'حمل المنزل (W)','Home Load (W)'],
  [2,'صافي استطاعة البطارية (W)','Battery Net Power (W)'],[3,'مقدار استطاعة البطارية (W)','Battery Power Abs (W)'],
  [4,'نسبة التغطية الشمسية (%)','Solar Coverage (%)'],[5,'نسبة الحمل (%)','Load Percent (%)'],
  [6,'نسبة البطارية (%)','Battery Percent (%)'],[7,'فولتية البطارية (V)','Battery Voltage (V)'],
  [8,'تيار الشحن (A)','Charge Current (A)'],[9,'تيار التفريغ (A)','Discharge Current (A)'],
  [10,'فولتية الشبكة (V)','Grid Voltage (V)'],[11,'فولتية الخرج (V)','AC Output Voltage (V)'],
  [12,'فولتية PV1 (V)','PV1 Voltage (V)'],[13,'استطاعة PV1 (W)','PV1 Power (W)'],
  [14,'حرارة الإنفرتر (°C)','Inverter Temp (°C)'],[15,'حرارة ESP (°C)','ESP Temp (°C)'],
  [16,'كهرباء الشبكة (0/1)','Grid Power (0/1)'],[17,'وضع البطارية (0/1)','Battery Mode (0/1)'],
  [18,'حرارة الطقس الخارجية (°C)','Outdoor Temp (°C)'],[19,'نسبة الغيوم (%)','Cloud Cover (%)'],
  [20,'الإشعاع الشمسي (W/m²)','Solar Irradiance (W/m²)']
];
const SCALES=[[0,'×1 (خام)','×1 (Raw)'],[1,'÷10','÷10'],[2,'÷1000 (kW)','÷1000 (kW)']];

function renderAll(){
  document.documentElement.lang=LANG;
  document.documentElement.dir=(LANG==='ar')?'rtl':'ltr';
  const t=TXT[LANG], li=(LANG==='en')?2:1;
  document.getElementById('ttl').textContent=t.ttl;
  document.getElementById('homeLnk').textContent=t.home;
  document.getElementById('setLnk').textContent=t.set;
  document.getElementById('noteBox').textContent=t.note;
  document.getElementById('saveBtn').textContent=t.save;
  document.getElementById('rstBtn').textContent=t.rst;
  document.getElementById('langBtn').textContent=t.btn;

  const box=document.getElementById('list'); box.innerHTML='';
  SLOTS.forEach((s,i)=>{
    let mOpts=''; METRICS.forEach(m=>{mOpts+='<option value="'+m[0]+'"'+(s.metric==m[0]?' selected':'')+'>'+m[li]+'</option>';});
    let sOpts=''; SCALES.forEach(sc=>{sOpts+='<option value="'+sc[0]+'"'+(s.scale==sc[0]?' selected':'')+'>'+sc[li]+'</option>';});
    const kTxt=(KIND_LBL[LANG][s.kind]||KIND_LBL[LANG][0]);
    const valStr=(typeof s.val==='number')?s.val.toFixed(1):'0.0';
    const div=document.createElement('div');
    div.className='slot';
    div.innerHTML=
      '<div class="shead"><span class="stitle">'+t.slot+' #'+(i+1)+'</span><span class="sbadge">'+kTxt+'</span><span class="sval">'+valStr+'</span></div>'+
      '<div class="grid2"><select id="m'+i+'">'+mOpts+'</select><select id="s'+i+'">'+sOpts+'</select></div>'+
      '<input id="l'+i+'" type="text" maxlength="22" value="'+(s.label||'')+'" placeholder="'+t.lblPh+'">';
    box.appendChild(div);
  });
}

async function toggleLang(){
  LANG=(LANG==='ar')?'en':'ar'; renderAll();
  try{await fetch('/api/lang',{method:'POST',body:new URLSearchParams({lang:LANG})});}catch(e){}
}
async function loadSlots(){
  const r=await fetch('/api/slots');const d=await r.json();
  LANG=(d.lang==='en')?'en':'ar'; SLOTS=d.slots||[]; renderAll();
}
async function saveSlots(e){
  e.preventDefault();
  const p=new URLSearchParams();
  SLOTS.forEach((s,i)=>{
    p.set('k'+i,s.kind); p.set('m'+i,document.getElementById('m'+i).value);
    p.set('s'+i,document.getElementById('s'+i).value); p.set('l'+i,document.getElementById('l'+i).value);
  });
  const r=await fetch('/api/slots',{method:'POST',body:p});
  document.getElementById('msg').textContent=r.ok?TXT[LANG].saved:TXT[LANG].fail;
  if(r.ok) await loadSlots();
}
async function resetSlots(){
  if(!confirm(TXT[LANG].rstAsk)) return;
  await fetch('/api/slots',{method:'POST',body:new URLSearchParams({preset:'default'})});
  await loadSlots(); document.getElementById('msg').textContent=TXT[LANG].rstOk;
}
loadSlots();
</script></body></html>
)rawliteral";

// =========================================================================
// ===== 3. صفحة الإعدادات V7.0 (/settings) — ترجمة كاملة 100% AR/EN =======
// =========================================================================
const char SETTINGS_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html><html lang="ar" dir="rtl"><head>
<meta charset="UTF-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>Solar2Matter V7.0 Settings</title>
<style>
:root{--bg:#0b1120;--card:#131c31;--bd:#1e293b;--tx:#f1f5f9;--mu:#94a3b8;--ac:#38bdf8}
*{box-sizing:border-box;font-family:system-ui,-apple-system,sans-serif}
body{margin:0;background:var(--bg);color:var(--tx);padding:14px;max-width:600px;margin:auto}
.top{display:flex;justify-content:space-between;align-items:center;margin-bottom:14px;gap:8px}
.nav{background:var(--card);border:1px solid var(--bd);color:var(--tx);padding:6px 10px;border-radius:10px;text-decoration:none;font-size:.82rem;cursor:pointer}
.card{background:var(--card);border:1px solid var(--bd);border-radius:14px;padding:15px;margin-bottom:12px}
h4{margin:0 0 8px;color:var(--ac);font-size:.93rem}
label{display:block;color:var(--mu);font-size:.79rem;margin:9px 0 4px}
input[type=text],input[type=password],input[type=number],input[type=file],select{width:100%;padding:9px 10px;border-radius:9px;border:1px solid #334155;background:#090e1a;color:#fff;font-size:.9rem;direction:ltr}
.row2{display:grid;grid-template-columns:1fr 1fr;gap:8px}
.row3{display:grid;grid-template-columns:1fr 1fr 1fr;gap:8px}
.chk{display:flex;align-items:center;gap:8px;margin-top:11px;font-size:.84rem;color:#e2e8f0;cursor:pointer}
.hint{background:#090e1a;border:1px solid #26354d;border-radius:9px;padding:8px 10px;font-size:.76rem;color:#cbd5e1;margin-top:8px;line-height:1.5}
.btn{display:block;width:100%;padding:11px;border:none;border-radius:10px;font-size:.92rem;font-weight:600;cursor:pointer;margin-top:10px;text-align:center;text-decoration:none}
.b1{background:#0284c7;color:#fff}.b2{background:#334155;color:#fff}.b3{background:#b91c1c;color:#fff}.b4{background:#0f766e;color:#fff}
.badge{padding:4px 10px;border-radius:20px;font-size:.75rem;font-weight:600}
.ok{background:#14532d;color:#86efac}.er{background:#7f1d1d;color:#fca5a5}
.code{background:#090e1a;border:1px solid #26354d;border-radius:10px;padding:10px;text-align:center;font-size:1.18rem;letter-spacing:3px;color:#fde047;margin:8px 0;direction:ltr;user-select:all}
.net{display:flex;justify-content:space-between;padding:8px 10px;background:#090e1a;border:1px solid #26354d;border-radius:8px;margin-top:6px;cursor:pointer;font-size:.85rem;direction:ltr}
.pbar{height:8px;background:#090e1a;border-radius:6px;overflow:hidden;margin-top:8px;display:none}
.pfill{height:100%;background:#22c55e;width:0%;transition:.2s}
#msg,#otaMsg,#maMsg{margin-top:8px;font-size:.83rem;color:#86efac;text-align:center}
.credit{text-align:center;color:#64748b;font-size:.72rem;margin-top:6px}
</style></head><body>
<div class="top">
  <h3 style="margin:0;color:var(--ac)" data-i="ttl">⚙️ إعدادات Solar2Matter V7.0</h3>
  <div style="display:flex;gap:6px">
    <a id="backBtn" class="nav" href="/" style="display:none" data-i="home">الرئيسية ←</a>
    <button class="nav" id="langBtn" onclick="toggleLang()">EN</button>
  </div>
</div>

<div id="matterCard" class="card" style="display:none">
  <div style="display:flex;justify-content:space-between;align-items:center">
    <b data-i="mSec">إقران Matter (eWeLink / Tuya)</b>
    <span id="mst" class="badge er">...</span>
  </div>
  <div style="color:#94a3b8;font-size:.78rem;margin-top:8px" data-i="mCodeLbl">كود الإقران اليدوي الفريد لهذه اللوحة:</div>
  <div class="code" id="mcode">-----------</div>
  <div id="midMeta" style="text-align:center;color:#94a3b8;font-size:.75rem;margin-bottom:6px;direction:ltr"></div>
  <a id="mqr" class="btn b1" target="_blank" href="#" data-i="mQrBtn">فتح صفحة الباركود (QR)</a>
  <button class="btn b4" onclick="openMultiAdmin()" data-i="mMultiBtn">🔗 فتح نافذة إقران لمنصة ثانية (Tuya / Google)</button>
  <div id="maMsg"></div>
  <button class="btn b3" onclick="resetMatter()" data-i="mRstBtn">إعادة ضبط إقران Matter</button>
</div>

<div class="card">
  <h4 data-i="srcSec">مصدر بيانات الإنفرتر</h4>
  <form id="f" onsubmit="saveCfg(event)">
    <label data-i="srcLbl">اختر طريقة الربط بالإنفرتر</label>
    <select id="src" name="src" onchange="toggleSourceUI()">
      <option value="ws">Solar2MQTT (WebSocket Network)</option>
      <option value="serial">Direct Serial (Voltronic PI30 / MAX3232)</option>
    </select>

    <div id="wsBox">
      <label data-i="hostLbl">عنوان IP جهاز Solar2MQTT</label>
      <input id="host" name="host" type="text" placeholder="192.168.10.4">
      <div class="row3">
        <div><label>Port</label><input id="port" name="port" type="number" value="80"></div>
        <div><label>WS Path</label><input id="path" name="path" type="text" value="/ws-status"></div>
        <div><label>mDNS</label><input id="mdns" name="mdns" type="text" value="solar2matter"></div>
      </div>
    </div>

    <div id="serBox" style="display:none">
      <label data-i="pollLbl">فترة الاستعلام في السيريال المباشر (ms)</label>
      <input id="poll" name="poll" type="number" min="300" max="5000" value="1000">
      <div class="hint" data-i="serHint">التوصيل عبر MAX3232 (3.3V حصراً): D6=TX إلى RXD و D7=RX إلى TXD بسرعة 2400 baud.</div>
    </div>

    <h4 style="margin-top:16px" data-i="wifiSec">شبكات Wi-Fi وتثبيت IP</h4>
    <button type="button" class="btn b2" style="margin-top:0" onclick="scanWifi()" data-i="scanBtn">🔍 بحث عن شبكات Wi-Fi القريبة</button>
    <div id="nets"></div>

    <label data-i="ssid1">الشبكة الرئيسية (Primary SSID)</label>
    <input id="ssid" name="ssid" type="text" required>
    <label data-i="pass1">كلمة مرور الرئيسية (اتركها فارغة للإبقاء على الحالية)</label>
    <input id="pass" name="pass" type="password" placeholder="••••••••">

    <label data-i="ssid2">شبكة احتياطية اختيارية (Backup SSID)</label>
    <input id="ssid2" name="ssid2" type="text">
    <label data-i="pass2">كلمة مرور الاحتياطية</label>
    <input id="pass2" name="pass2" type="password" placeholder="••••••••">

    <label class="chk"><input id="stip_en" type="checkbox" onchange="toggleStaticUI()"><span data-i="stipChk">تثبيت عنوان IP ثابت (Static IP)</span></label>
    <div id="staticBox" style="display:none">
      <div class="row2">
        <div><label>Static IP</label><input id="stip" name="stip" type="text"></div>
        <div><label>Gateway</label><input id="stgw" name="stgw" type="text"></div>
      </div>
      <div class="row2">
        <div><label>Subnet</label><input id="stsn" name="stsn" type="text"></div>
        <div><label>DNS</label><input id="stdns" name="stdns" type="text"></div>
      </div>
    </div>

    <h4 style="margin-top:16px" data-i="wxSec">الطقس والإشعاع الشمسي (Open-Meteo HTTP)</h4>
    <label class="chk"><input id="wx_en" type="checkbox" checked onchange="toggleWxUI()"><span data-i="wxChk">تفعيل جلب الطقس والغيوم والإشعاع الشمسي (خفيف جداً عبر HTTP)</span></label>
    <div id="wxBox">
      <div class="row3">
        <div><label data-i="wxLat">خط العرض (Lat)</label><input id="wx_lat" name="wx_lat" type="number" step="0.0001" value="36.2021"></div>
        <div><label data-i="wxLon">خط الطول (Lon)</label><input id="wx_lon" name="wx_lon" type="number" step="0.0001" value="37.1343"></div>
        <div><label data-i="wxMin">التحديث (دقيقة)</label><input id="wx_min" name="wx_min" type="number" min="5" max="120" value="20"></div>
      </div>
    </div>

    <h4 style="margin-top:16px" data-i="alSec">حدود التنبيهات والبطارية</h4>
    <div class="row2">
      <div><label data-i="minbp">أدنى بطارية %</label><input id="minbp" name="minbp" type="number" min="0" max="100"></div>
      <div><label data-i="bcap">سعة البطارية (kWh)</label><input id="bcap" name="bcap" type="number" step="0.5" min="0.5" max="200"></div>
    </div>
    <div class="row2">
      <div><label data-i="maxit">أقصى حرارة °C</label><input id="maxit" name="maxit" type="number" min="0" max="120"></div>
      <div><label data-i="maxlw">أقصى حمل W</label><input id="maxlw" name="maxlw" type="number" min="0" max="20000"></div>
    </div>
    <label class="chk"><input id="ema" type="checkbox" checked><span data-i="emaLbl">تفعيل فلتر تنعيم القراءات (EMA)</span></label>

    <h4 style="margin-top:16px" data-i="mqSec">بث MQTT المحلي (اختياري)</h4>
    <label class="chk"><input id="mq_en" type="checkbox" onchange="toggleMqttUI()"><span data-i="mqChk">تفعيل بث القراءات إلى بروكر MQTT</span></label>
    <div id="mqttBox" style="display:none">
      <div class="row2">
        <div><label>Broker IP</label><input id="mq_host" name="mq_host" type="text"></div>
        <div><label>Port</label><input id="mq_port" name="mq_port" type="number" value="1883"></div>
      </div>
      <div class="row2">
        <div><label>Topic</label><input id="mq_top" name="mq_top" type="text"></div>
        <div><label data-i="mqSecLbl">فترة البث (ث)</label><input id="mq_sec" name="mq_sec" type="number" min="2" max="300"></div>
      </div>
      <div class="row2">
        <div><label>Username</label><input id="mq_user" name="mq_user" type="text"></div>
        <div><label>Password</label><input id="mq_pass" name="mq_pass" type="password" placeholder="••••••••"></div>
      </div>
    </div>

    <h4 style="margin-top:16px" data-i="hwSec">شاشة OLED وحبلي الليد (WS2812B)</h4>
    <label class="chk"><input id="oled_en" type="checkbox" checked><span data-i="oledChk">تفعيل شاشة OLED 0.96" I2C (D4/D5)</span></label>
    <label class="chk"><input id="led_en" type="checkbox" checked onchange="toggleLedUI()"><span data-i="ledChk">تفعيل حبلي الليد WS2812B (D1/D2)</span></label>
    <div id="ledBox">
      <div class="row3">
        <div><label data-i="bledLbl">ليدات البطارية</label><input id="bled_n" name="bled_n" type="number" min="1" max="60"></div>
        <div><label data-i="lledLbl">ليدات الحمل</label><input id="lled_n" name="lled_n" type="number" min="1" max="60"></div>
        <div><label data-i="lbrLbl">السطوع %</label><input id="led_br" name="led_br" type="number" min="5" max="100"></div>
      </div>
      <label class="chk"><input id="led_nd" type="checkbox" checked><span data-i="ledNdChk">تعتيم ليلي تلقائي (PV = 0W)</span></label>
    </div>

    <h4 style="margin-top:16px" data-i="slSec">تشكيل بطاقات Matter الثمانية (8 Slots)</h4>
    <div class="hint" data-i="slHint">تحكم كامل بـ 8 بطاقات لحماية الذاكرة. تغيير نوع البطاقة يتطلب إعادة إقران Matter، بينما تغيير المتغير أو الاسم يُطبَّق فوراً.</div>
    <div class="row2" style="margin-top:8px">
      <button type="button" class="btn b2" style="margin-top:0;padding:8px;font-size:.8rem" onclick="applySlotPresetUI('all_temp')">🌡️ 8 Temp</button>
      <button type="button" class="btn b2" style="margin-top:0;padding:8px;font-size:.8rem" onclick="applySlotPresetUI('all_hum')">💧 8 Humidity</button>
    </div>
    <div class="row2" style="margin-top:6px">
      <button type="button" class="btn b2" style="margin-top:0;padding:8px;font-size:.8rem" onclick="applySlotPresetUI('all_sw')">🔘 8 Switch</button>
      <button type="button" class="btn b2" style="margin-top:0;padding:8px;font-size:.8rem" onclick="applySlotPresetUI('all_watt')">⚡ 8 Watt/Lux</button>
    </div>
    <div id="slotsBox" style="margin-top:8px"></div>

    <h4 style="margin-top:16px" data-i="satSec">العقد الطرفية وفصل الأحمال التلقائي</h4>
    <label class="chk"><input id="sat_en" type="checkbox" checked onchange="toggleSatUI()"><span data-i="satChk">تفعيل دعم العقد الطرفية المتعددة (حتى 6 عقد)</span></label>
    <div id="satBox">
      <label class="chk"><input id="sat_as" type="checkbox"><span data-i="satAsChk">فصل تلقائي عند هبوط البطارية أو ارتفاع الحمل (Hysteresis)</span></label>
      <div class="row3">
        <div><label data-i="satSbLbl">فصل بطارية %</label><input id="sat_sb" name="sat_sb" type="number" min="5" max="95"></div>
        <div><label data-i="satRbLbl">إعادة وصل %</label><input id="sat_rb" name="sat_rb" type="number" min="10" max="100"></div>
        <div><label data-i="satSlLbl">فصل حمل W</label><input id="sat_sl" name="sat_sl" type="number" min="200" max="20000"></div>
      </div>
    </div>

    <h4 style="margin-top:16px" data-i="emgSec">شبكة الطوارئ للعقد الفرعية (Emergency AP)</h4>
    <label class="chk"><input id="emg_en" type="checkbox" checked onchange="toggleEmgUI()"><span data-i="emgChk">فتح شبكة طوارئ (192.168.50.1) عند انقطاع الراوتر</span></label>
    <div id="emgBox">
      <div class="row3">
        <div><label>Emergency SSID</label><input id="emg_ss" name="emg_ss" type="text"></div>
        <div><label>Password (8+)</label><input id="emg_pw" name="emg_pw" type="password" placeholder="••••••••"></div>
        <div><label data-i="emgDlLbl">مهلة التفعيل (ث)</label><input id="emg_dl" name="emg_dl" type="number" min="10" max="300"></div>
      </div>
    </div>

    <button class="btn b1" type="submit" data-i="saveBtn">💾 حفظ الإعدادات وإعادة التشغيل</button>
  </form>
  <div id="msg"></div>
</div>

<div id="extraCard" class="card" style="display:none">
  <h4 data-i="otaSec">تحديث الفيرموير لاسلكياً (Web OTA)</h4>
  <input id="otaFile" type="file" accept=".bin">
  <div class="pbar" id="otaBar"><div class="pfill" id="otaFill"></div></div>
  <button class="btn b4" onclick="uploadOta()" data-i="otaBtn">⬆️ رفع ملف التحديث (.bin)</button>
  <div id="otaMsg"></div>

  <h4 style="margin-top:16px" data-i="mntSec">أدوات الصيانة</h4>
  <button class="btn b2" onclick="resetEnergy()" data-i="rstEBtn">🧹 تصفير عداد الطاقة اليومي (kWh)</button>
  <button class="btn b2" onclick="rebootDev()" data-i="rebBtn">🔄 إعادة تشغيل اللوحة</button>
  <button class="btn b3" onclick="resetWifi()" data-i="rstWBtn">مسح شبكات الواي فاي وفتح نقطة الوصول</button>
</div>
<div class="credit">Solar2Matter V7.0 Modular · Nour Almoslem (foxnor1)</div>

<script>
let LANG='ar', SLOTS_DATA=[];
const D={
  ar:{ttl:'⚙️ إعدادات Solar2Matter V7.0',home:'الرئيسية ←',mSec:'إقران Matter (eWeLink / Tuya)',mCodeLbl:'كود الإقران اليدوي الفريد:',
      mQrBtn:'فتح صفحة الباركود (QR)',mMultiBtn:'🔗 فتح نافذة إقران لمنصة ثانية (Tuya / Google)',mRstBtn:'إعادة ضبط إقران Matter',
      srcSec:'مصدر بيانات الإنفرتر',srcLbl:'طريقة الربط بالإنفرتر',hostLbl:'عنوان IP جهاز Solar2MQTT',
      pollLbl:'فترة الاستعلام بالسيريال (ms)',serHint:'التوصيل عبر MAX3232 (3.3V حصراً): D6=TX إلى RXD و D7=RX إلى TXD بسرعة 2400 baud.',
      wifiSec:'شبكات Wi-Fi وتثبيت IP',scanBtn:'🔍 بحث عن شبكات Wi-Fi القريبة',ssid1:'الشبكة الرئيسية (Primary SSID)',
      pass1:'كلمة مرور الرئيسية (اتركها فارغة للإبقاء على الحالية)',ssid2:'شبكة احتياطية اختيارية',pass2:'كلمة مرور الاحتياطية',
      stipChk:'تثبيت عنوان IP ثابت (Static IP)',
      wxSec:'الطقس والإشعاع الشمسي (Open-Meteo HTTP)',wxChk:'تفعيل جلب الطقس والغيوم والإشعاع الشمسي (خفيف جداً عبر HTTP)',
      wxLat:'خط العرض (Lat)',wxLon:'خط الطول (Lon)',wxMin:'التحديث (دقيقة)',
      alSec:'حدود التنبيهات والبطارية',minbp:'أدنى بطارية %',bcap:'سعة البطارية (kWh)',maxit:'أقصى حرارة °C',maxlw:'أقصى حمل W',
      emaLbl:'تفعيل فلتر تنعيم القراءات (EMA)',mqSec:'بث MQTT المحلي (اختياري)',mqChk:'تفعيل بث القراءات إلى بروكر MQTT',mqSecLbl:'فترة البث (ث)',
      hwSec:'شاشة OLED وحبلي الليد (WS2812B)',oledChk:'تفعيل شاشة OLED 0.96" I2C (D4/D5)',ledChk:'تفعيل حبلي الليد WS2812B (D1/D2)',
      bledLbl:'ليدات البطارية',lledLbl:'ليدات الحمل',lbrLbl:'السطوع %',ledNdChk:'تعتيم ليلي تلقائي (PV = 0W)',
      slSec:'تشكيل بطاقات Matter الثمانية (8 Slots)',slHint:'تحكم كامل بـ 8 بطاقات لحماية الذاكرة. تغيير نوع البطاقة يتطلب إعادة إقران Matter، بينما تغيير المتغير أو الاسم يُطبَّق فوراً.',
      satSec:'العقد الطرفية وفصل الأحمال التلقائي',satChk:'تفعيل دعم العقد الطرفية المتعددة (حتى 6 عقد)',
      satAsChk:'فصل تلقائي عند هبوط البطارية أو ارتفاع الحمل (Hysteresis)',satSbLbl:'فصل بطارية %',satRbLbl:'إعادة وصل %',satSlLbl:'فصل حمل W',
      emgSec:'شبكة الطوارئ للعقد الفرعية (Emergency AP)',emgChk:'فتح شبكة طوارئ (192.168.50.1) عند انقطاع الراوتر',emgDlLbl:'مهلة التفعيل (ث)',
      saveBtn:'💾 حفظ الإعدادات وإعادة التشغيل',otaSec:'تحديث الفيرموير لاسلكياً (Web OTA)',otaBtn:'⬆️ رفع ملف التحديث (.bin)',
      mntSec:'أدوات الصيانة',rstEBtn:'🧹 تصفير عداد الطاقة اليومي (kWh)',rebBtn:'🔄 إعادة تشغيل اللوحة',rstWBtn:'مسح شبكات الواي فاي وفتح نقطة الوصول',
      mOk:'مقترن بنجاح',mWait:'بانتظار الإقران',saved:'✅ تم الحفظ! جاري إعادة التشغيل...',fail:'❌ فشل الحفظ.',scan:'جاري البحث...',noNet:'لا توجد شبكات.',
      maOk:'✅ تم فتح نافذة الإقران لمدة 15 دقيقة!',mRstWarn:'إعادة ضبط Matter تمسح الذاكرة وتفتح نقطة الوصول. متابعة؟',btn:'EN'},
  en:{ttl:'⚙️ Solar2Matter V7.0 Settings',home:'← Dashboard',mSec:'Matter Pairing (eWeLink / Tuya)',mCodeLbl:'Unique Manual Pairing Code:',
      mQrBtn:'Open QR Code Page',mMultiBtn:'🔗 Open Multi-Admin Window (Tuya / Google)',mRstBtn:'Reset Matter Pairing',
      srcSec:'Inverter Data Source',srcLbl:'Connection Mode',hostLbl:'Solar2MQTT IP Address',
      pollLbl:'Direct Serial Poll Interval (ms)',serHint:'Use MAX3232 at 3.3V ONLY: D6=TX -> RXD, D7=RX -> TXD at 2400 baud.',
      wifiSec:'Wi-Fi Networks & Static IP',scanBtn:'🔍 Scan Nearby Wi-Fi Networks',ssid1:'Primary Wi-Fi (SSID)',
      pass1:'Primary Password (leave blank to keep current)',ssid2:'Backup Wi-Fi (Optional)',pass2:'Backup Password',
      stipChk:'Use Static IP Address',
      wxSec:'Weather & Solar Irradiance (Open-Meteo HTTP)',wxChk:'Enable lightweight HTTP weather, clouds & solar forecast',
      wxLat:'Latitude',wxLon:'Longitude',wxMin:'Refresh (min)',
      alSec:'Smart Alert Thresholds & Battery',minbp:'Min Battery %',bcap:'Battery Capacity (kWh)',maxit:'Max Temp °C',maxlw:'Max Load W',
      emaLbl:'Enable EMA smoothing filter',mqSec:'Local MQTT Publisher (Optional)',mqChk:'Enable MQTT JSON publishing',mqSecLbl:'Interval (s)',
      hwSec:'OLED Display & WS2812B Strips',oledChk:'Enable 0.96" I2C OLED (D4/D5)',ledChk:'Enable Dual WS2812B Strips (D1/D2)',
      bledLbl:'Battery LEDs',lledLbl:'Load LEDs',lbrLbl:'Brightness %',ledNdChk:'Auto night dimming (PV = 0W)',
      slSec:'Configure 8 Matter Slots',slHint:'Full control over 8 slots to protect RAM. Changing card type requires Matter re-pairing; metric/label updates apply immediately.',
      satSec:'Satellite Nodes & Auto Load Shedding',satChk:'Enable Multi-Node Satellite Support (up to 6 nodes)',
      satAsChk:'Auto load-shedding on low battery or high load (Hysteresis)',satSbLbl:'Cut Batt %',satRbLbl:'Restore %',satSlLbl:'Cut Load W',
      emgSec:'Emergency AP for Satellite Nodes',emgChk:'Auto-open Emergency AP (192.168.50.1) when router is offline',emgDlLbl:'Trigger Delay (s)',
      saveBtn:'💾 Save Settings & Reboot',otaSec:'Wireless Firmware Update (Web OTA)',otaBtn:'⬆️ Upload Firmware (.bin)',
      mntSec:'Maintenance Tools',rstEBtn:'🧹 Reset Daily Energy Counters (kWh)',rebBtn:'🔄 Reboot Device',rstWBtn:'Clear Wi-Fi & Open Setup AP',
      mOk:'Paired',mWait:'Waiting for Pairing',saved:'✅ Saved! Rebooting...',fail:'❌ Save failed.',scan:'Scanning...',noNet:'No networks found.',
      maOk:'✅ Multi-Admin window opened for 15 min!',mRstWarn:'Resetting Matter clears NVS and opens Setup AP. Continue?',btn:'عربي'}
};

const KIND_OPTS=[[0,'🌡️ Temp'],[1,'💧 Humidity'],[2,'🔘 Switch'],[3,'⚡ Power/Lux']];
const METRIC_OPTS=[
  [0,'PV Power (W)'],[1,'Load Power (W)'],[2,'Batt Net (W)'],[3,'Batt Abs (W)'],[4,'Solar Cover (%)'],
  [5,'Load (%)'],[6,'Batt (%)'],[7,'Batt Volt (V)'],[8,'Charge (A)'],[9,'Discharge (A)'],
  [10,'Grid Volt (V)'],[11,'Out Volt (V)'],[12,'PV1 Volt (V)'],[13,'PV1 Power (W)'],[14,'Inv Temp (°C)'],
  [15,'ESP Temp (°C)'],[16,'Grid ON (0/1)'],[17,'Batt Mode (0/1)'],[18,'Weather Temp (°C)'],
  [19,'Cloud Cover (%)'],[20,'Solar Rad (W/m²)']
];
const SCALE_OPTS=[[0,'×1'],[1,'÷10'],[2,'÷1000']];

function applyLang(l){
  LANG=(l==='en')?'en':'ar';
  document.documentElement.lang=LANG; document.documentElement.dir=(LANG==='ar')?'rtl':'ltr';
  const t=D[LANG];
  document.querySelectorAll('[data-i]').forEach(el=>{const k=el.getAttribute('data-i');if(t[k])el.textContent=t[k];});
  document.getElementById('langBtn').textContent=t.btn;
}
async function toggleLang(){
  applyLang(LANG==='ar'?'en':'ar');
  try{await fetch('/api/lang',{method:'POST',body:new URLSearchParams({lang:LANG})});}catch(e){}
}
function toggleSourceUI(){const s=document.getElementById('src').value==='serial';document.getElementById('wsBox').style.display=s?'none':'block';document.getElementById('serBox').style.display=s?'block':'none';}
function toggleStaticUI(){document.getElementById('staticBox').style.display=document.getElementById('stip_en').checked?'block':'none';}
function toggleWxUI(){document.getElementById('wxBox').style.display=document.getElementById('wx_en').checked?'block':'none';}
function toggleMqttUI(){document.getElementById('mqttBox').style.display=document.getElementById('mq_en').checked?'block':'none';}
function toggleLedUI(){document.getElementById('ledBox').style.display=document.getElementById('led_en').checked?'block':'none';}
function toggleSatUI(){document.getElementById('satBox').style.display=document.getElementById('sat_en').checked?'block':'none';}
function toggleEmgUI(){document.getElementById('emgBox').style.display=document.getElementById('emg_en').checked?'block':'none';}

function renderSlotsEditor(){
  const box=document.getElementById('slotsBox'); if(!box) return; box.innerHTML='';
  for(let i=0;i<8;i++){
    const s=SLOTS_DATA[i]||{kind:0,metric:0,scale:0,label:'Slot '+(i+1)};
    let kH='',mH='',scH='';
    KIND_OPTS.forEach(([v,t])=>{kH+='<option value="'+v+'"'+(s.kind==v?' selected':'')+'>'+t+'</option>';});
    METRIC_OPTS.forEach(([v,t])=>{mH+='<option value="'+v+'"'+(s.metric==v?' selected':'')+'>'+t+'</option>';});
    SCALE_OPTS.forEach(([v,t])=>{scH+='<option value="'+v+'"'+(s.scale==v?' selected':'')+'>'+t+'</option>';});
    const r=document.createElement('div');
    r.style.cssText='background:#090e1a;border:1px solid #26354d;border-radius:9px;padding:8px;margin-top:6px';
    r.innerHTML='<div style="font-size:.76rem;color:#38bdf8;font-weight:700;margin-bottom:4px">Slot #'+(i+1)+'</div>'+
      '<div class="row3"><select id="sk_'+i+'" style="padding:6px;font-size:.78rem">'+kH+'</select>'+
      '<select id="sm_'+i+'" style="padding:6px;font-size:.78rem">'+mH+'</select>'+
      '<select id="ss_'+i+'" style="padding:6px;font-size:.78rem">'+scH+'</select></div>'+
      '<input id="sl_'+i+'" type="text" maxlength="22" value="'+(s.label||'')+'" placeholder="Label" style="margin-top:6px;padding:6px 8px;font-size:.8rem">';
    box.appendChild(r);
  }
}
async function applySlotPresetUI(preset){try{await fetch('/api/slots',{method:'POST',body:new URLSearchParams({preset})});await loadSlotsEditor();}catch(e){}}
async function loadSlotsEditor(){try{const r=await fetch('/api/slots');const d=await r.json();SLOTS_DATA=d.slots||[];renderSlotsEditor();}catch(e){renderSlotsEditor();}}
async function saveSlotsEditor(){
  const p=new URLSearchParams();
  for(let i=0;i<8;i++){
    p.set('k'+i,document.getElementById('sk_'+i).value); p.set('m'+i,document.getElementById('sm_'+i).value);
    p.set('s'+i,document.getElementById('ss_'+i).value); p.set('l'+i,document.getElementById('sl_'+i).value);
  }
  await fetch('/api/slots',{method:'POST',body:p});
}

async function loadCfg(){
  const r=await fetch('/api/config');const d=await r.json();
  applyLang(d.lang||'ar');
  document.getElementById('src').value=d.src||'ws'; document.getElementById('poll').value=d.poll||1000;
  document.getElementById('ssid').value=d.ssid||''; document.getElementById('ssid2').value=d.ssid2||'';
  document.getElementById('stip_en').checked=!!d.stip_en;
  document.getElementById('stip').value=d.stip||'192.168.10.100'; document.getElementById('stgw').value=d.stgw||'192.168.10.1';
  document.getElementById('stsn').value=d.stsn||'255.255.255.0'; document.getElementById('stdns').value=d.stdns||'192.168.10.1';
  document.getElementById('host').value=d.host||'192.168.10.4'; document.getElementById('port').value=d.port||80;
  document.getElementById('path').value=d.path||'/ws-status'; document.getElementById('mdns').value=d.mdns||'solar2matter';
  document.getElementById('wx_en').checked=(d.wx_en!==false);
  document.getElementById('wx_lat').value=d.wx_lat??36.2021; document.getElementById('wx_lon').value=d.wx_lon??37.1343;
  document.getElementById('wx_min').value=d.wx_min??20;
  document.getElementById('minbp').value=d.minbp??25; document.getElementById('bcap').value=d.bcap??10;
  document.getElementById('maxit').value=d.maxit??65; document.getElementById('maxlw').value=d.maxlw??3500;
  document.getElementById('ema').checked=!!d.ema;
  document.getElementById('mq_en').checked=!!d.mq_en;
  document.getElementById('mq_host').value=d.mq_host||'192.168.10.4'; document.getElementById('mq_port').value=d.mq_port||1883;
  document.getElementById('mq_top').value=d.mq_top||'solar2matter/status'; document.getElementById('mq_sec').value=d.mq_sec||5;
  document.getElementById('mq_user').value=d.mq_user||'';
  document.getElementById('oled_en').checked=(d.oled_en!==false); document.getElementById('led_en').checked=(d.led_en!==false);
  document.getElementById('bled_n').value=d.bled_n||12; document.getElementById('lled_n').value=d.lled_n||12;
  document.getElementById('led_br').value=d.led_br||35; document.getElementById('led_nd').checked=(d.led_nd!==false);
  document.getElementById('sat_en').checked=(d.sat_en!==false); document.getElementById('sat_as').checked=!!d.sat_as;
  document.getElementById('sat_sb').value=d.sat_sb??30; document.getElementById('sat_rb').value=d.sat_rb??55;
  document.getElementById('sat_sl').value=d.sat_sl??3200;
  document.getElementById('emg_en').checked=(d.emg_en!==false);
  document.getElementById('emg_ss').value=d.emg_ss||'Solar2Matter-EMG'; document.getElementById('emg_dl').value=d.emg_dl??25;
  loadSlotsEditor();
  toggleSourceUI(); toggleStaticUI(); toggleWxUI(); toggleMqttUI(); toggleLedUI(); toggleSatUI(); toggleEmgUI();
  if(!d.ap){
    document.getElementById('backBtn').style.display='inline';
    document.getElementById('extraCard').style.display='block';
    document.getElementById('matterCard').style.display='block';
    loadMatterInfo();
  }
}

async function loadMatterInfo(){
  try{
    const r=await fetch('/api/live');const d=await r.json();
    const mst=document.getElementById('mst');
    mst.textContent=d.mc?D[LANG].mOk:D[LANG].mWait; mst.className='badge '+(d.mc?'ok':'er');
    document.getElementById('mcode').textContent=d.mcode||'-----------';
    document.getElementById('mqr').href=d.mqr||'#';
    if(d.mser) document.getElementById('midMeta').textContent='Serial: '+d.mser+' | Disc: '+d.mdisc;
  }catch(e){}
}
async function openMultiAdmin(){const r=await fetch('/api/commission',{method:'POST'});document.getElementById('maMsg').textContent=r.ok?D[LANG].maOk:D[LANG].fail;}
async function resetMatter(){if(!confirm(D[LANG].mRstWarn))return;await fetch('/api/decommission',{method:'POST'});}
async function scanWifi(){
  const box=document.getElementById('nets');
  box.innerHTML='<div style="color:#94a3b8;font-size:.8rem;margin-top:8px">'+D[LANG].scan+'</div>';
  try{
    const r=await fetch('/api/scan');const list=await r.json(); box.innerHTML='';
    list.forEach(n=>{const d=document.createElement('div');d.className='net';d.innerHTML='<span>'+n.ssid+'</span><span>'+n.rssi+' dBm</span>';d.onclick=()=>{document.getElementById('ssid').value=n.ssid;};box.appendChild(d);});
    if(!list.length) box.innerHTML='<div style="color:#94a3b8;font-size:.8rem;margin-top:8px">'+D[LANG].noNet+'</div>';
  }catch(e){box.innerHTML='';}
}
async function saveCfg(e){
  e.preventDefault();
  const body=new URLSearchParams(new FormData(e.target));
  ['stip_en','wx_en','ema','mq_en','oled_en','led_en','led_nd','sat_en','sat_as','emg_en'].forEach(k=>{
    body.set(k, document.getElementById(k).checked ? '1' : '0');
  });
  body.set('lang',LANG);
  await saveSlotsEditor();
  const r=await fetch('/api/save',{method:'POST',body});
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
async function resetEnergy(){if(!confirm('Reset daily kWh?'))return;await fetch('/api/energy/reset',{method:'POST'});}
async function rebootDev(){if(!confirm('Reboot now?'))return;await fetch('/api/reboot',{method:'POST'});}
async function resetWifi(){if(!confirm('Clear Wi-Fi & open Setup AP?'))return;await fetch('/api/resetwifi',{method:'POST'});}
loadCfg();
</script></body></html>
)rawliteral";

// =========================================================================
// ===== معالجات خادم الويب وواجهات API =====================================
// =========================================================================
void handleCaptiveRedirect() {
  server.sendHeader("Location", String("http://") + WiFi.softAPIP().toString() + "/", true);
  server.send(302, "text/plain", "");
}

void setupWebServer() {
  if (apMode) {
    server.on("/", HTTP_GET, []() { server.send_P(200, "text/html", SETTINGS_HTML); });
    server.on("/settings", HTTP_GET, []() { server.send_P(200, "text/html", SETTINGS_HTML); });
    server.onNotFound(handleCaptiveRedirect);
  } else {
    server.on("/", HTTP_GET, []() { server.send_P(200, "text/html", DASHBOARD_HTML); });
    server.on("/mapping", HTTP_GET, []() { server.send_P(200, "text/html", MAPPING_HTML); });
    server.on("/settings", HTTP_GET, []() { server.send_P(200, "text/html", SETTINGS_HTML); });
    server.onNotFound([]() { server.send(404, "text/plain", "Not found"); });
  }

  server.on("/api/lang", HTTP_POST, []() {
    String l = server.arg("lang"); l.trim();
    cfgLang = (l == "en") ? "en" : "ar";
    saveLangOnly();
    server.send(200, "application/json", "{\"ok\":true}");
  });

  server.on("/api/config", HTTP_GET, []() {
    JsonDocument doc;
    doc["ap"]      = apMode;
    doc["lang"]    = cfgLang;
    doc["src"]     = cfgSource;
    doc["poll"]    = cfgPollMs;
    doc["ssid"]    = cfgSsid;
    doc["ssid2"]   = cfgSsid2;
    doc["stip_en"] = cfgStaticEn;
    doc["stip"]    = cfgStaticIp;
    doc["stgw"]    = cfgGateway;
    doc["stsn"]    = cfgSubnet;
    doc["stdns"]   = cfgDns;
    doc["host"]    = cfgSolarHost;
    doc["port"]    = cfgSolarPort;
    doc["path"]    = cfgSolarPath;
    doc["mdns"]    = cfgHostName;
    doc["wx_en"]   = cfgWxEn;
    doc["wx_lat"]  = cfgWxLat;
    doc["wx_lon"]  = cfgWxLon;
    doc["wx_min"]  = cfgWxMin;
    doc["minbp"]   = cfgMinBattPct;
    doc["bcap"]    = cfgBattCapKwh;
    doc["maxit"]   = cfgMaxInvTemp;
    doc["maxlw"]   = cfgMaxLoadW;
    doc["ema"]     = cfgUseEma;
    doc["mq_en"]   = cfgMqttEn;
    doc["mq_host"] = cfgMqttHost;
    doc["mq_port"] = cfgMqttPort;
    doc["mq_top"]  = cfgMqttTopic;
    doc["mq_sec"]  = cfgMqttSec;
    doc["mq_user"] = cfgMqttUser;
    doc["oled_en"] = cfgOledEn;
    doc["led_en"]  = cfgLedEn;
    doc["bled_n"]  = cfgBattLeds;
    doc["lled_n"]  = cfgLoadLeds;
    doc["led_br"]  = cfgLedBright;
    doc["led_nd"]  = cfgLedNightDim;
    doc["sat_en"]  = cfgSatEn;
    doc["sat_as"]  = cfgSatAutoShed;
    doc["sat_sb"]  = cfgSatShedBatt;
    doc["sat_rb"]  = cfgSatRestBatt;
    doc["sat_sl"]  = cfgSatShedLoadW;
    doc["emg_en"]  = cfgEmgEn;
    doc["emg_ss"]  = cfgEmgSsid;
    doc["emg_dl"]  = cfgEmgDelaySec;
    String out; serializeJson(doc, out);
    server.send(200, "application/json", out);
  });

  server.on("/api/scan", HTTP_GET, []() {
    int n = WiFi.scanNetworks();
    JsonDocument doc;
    JsonArray arr = doc.to<JsonArray>();
    for (int i = 0; i < n && i < 15; i++) {
      String s = WiFi.SSID(i); if (s.isEmpty()) continue;
      JsonObject o = arr.add<JsonObject>();
      o["ssid"] = s; o["rssi"] = WiFi.RSSI(i);
    }
    WiFi.scanDelete();
    String out; serializeJson(doc, out);
    server.send(200, "application/json", out);
  });

  server.on("/api/save", HTTP_POST, []() {
    String newSsid = server.arg("ssid"); newSsid.trim();
    if (newSsid.isEmpty()) { server.send(400, "text/plain", "Missing SSID"); return; }
    String newPass  = server.arg("pass");
    String newSsid2 = server.arg("ssid2"); newSsid2.trim();
    String newPass2 = server.arg("pass2");
    if (newPass.length() > 0 || newSsid != cfgSsid) cfgPass = newPass;
    if (newSsid2.isEmpty()) cfgPass2 = "";
    else if (newPass2.length() > 0 || newSsid2 != cfgSsid2) cfgPass2 = newPass2;

    cfgLang   = (server.arg("lang") == "en") ? "en" : "ar";
    cfgSource = (server.arg("src") == "serial") ? "serial" : "ws";
    int nPoll = server.arg("poll").toInt();
    cfgPollMs = (uint16_t)constrain(nPoll > 0 ? nPoll : 1000, 300, 5000);
    cfgSsid   = newSsid; cfgSsid2 = newSsid2;

    cfgStaticEn = (server.arg("stip_en") == "1");
    String sIp = server.arg("stip"); sIp.trim(); if (!sIp.isEmpty()) cfgStaticIp = sIp;
    String sGw = server.arg("stgw"); sGw.trim(); if (!sGw.isEmpty()) cfgGateway  = sGw;
    String sSn = server.arg("stsn"); sSn.trim(); if (!sSn.isEmpty()) cfgSubnet   = sSn;
    String sDn = server.arg("stdns");sDn.trim(); if (!sDn.isEmpty()) cfgDns      = sDn;

    String nHost = server.arg("host"); nHost.trim(); if (!nHost.isEmpty()) cfgSolarHost = nHost;
    int nPort = server.arg("port").toInt();
    cfgSolarPort = (nPort > 0 && nPort <= 65535) ? (uint16_t)nPort : 80;
    String nPath = server.arg("path"); nPath.trim();
    cfgSolarPath = nPath.isEmpty() ? "/ws-status" : (nPath.startsWith("/") ? nPath : "/" + nPath);
    String nMdns = server.arg("mdns"); nMdns.trim();
    cfgHostName  = nMdns.isEmpty() ? "solar2matter" : nMdns;

    cfgWxEn  = (server.arg("wx_en") == "1");
    float wLa = server.arg("wx_lat").toFloat(), wLo = server.arg("wx_lon").toFloat();
    if (wLa >= -90.0f && wLa <= 90.0f && (wLa != 0.0f || wLo != 0.0f)) { cfgWxLat = wLa; cfgWxLon = wLo; }
    int wMn = server.arg("wx_min").toInt();
    cfgWxMin = (uint16_t)constrain(wMn > 0 ? wMn : 20, 5, 120);

    cfgMinBattPct = constrain(server.arg("minbp").toInt(), 0, 100);
    float bCap    = server.arg("bcap").toFloat();
    if (bCap >= 0.5f && bCap <= 200.0f) cfgBattCapKwh = bCap;
    cfgMaxInvTemp = constrain(server.arg("maxit").toInt(), 0, 120);
    cfgMaxLoadW   = constrain(server.arg("maxlw").toInt(), 0, 20000);
    cfgUseEma     = (server.arg("ema") == "1");

    cfgMqttEn = (server.arg("mq_en") == "1");
    String mH = server.arg("mq_host"); mH.trim(); if (!mH.isEmpty()) cfgMqttHost = mH;
    int mP    = server.arg("mq_port").toInt();
    cfgMqttPort = (mP > 0 && mP <= 65535) ? (uint16_t)mP : 1883;
    String mT = server.arg("mq_top"); mT.trim(); if (!mT.isEmpty()) cfgMqttTopic = mT;
    int mS    = server.arg("mq_sec").toInt();
    cfgMqttSec  = (uint16_t)constrain(mS > 0 ? mS : 5, 2, 300);
    cfgMqttUser = server.arg("mq_user"); cfgMqttUser.trim();
    String mPw  = server.arg("mq_pass");
    if (mPw.length() > 0 || cfgMqttUser.isEmpty()) cfgMqttPass = mPw;

    cfgOledEn = (server.arg("oled_en") == "1");
    cfgLedEn  = (server.arg("led_en") == "1");
    int bL = server.arg("bled_n").toInt(), lL = server.arg("lled_n").toInt(), lB = server.arg("led_br").toInt();
    cfgBattLeds    = (uint8_t)constrain(bL > 0 ? bL : 12, 1, 60);
    cfgLoadLeds    = (uint8_t)constrain(lL > 0 ? lL : 12, 1, 60);
    cfgLedBright   = (uint8_t)constrain(lB >= 5 ? lB : 35, 5, 100);
    cfgLedNightDim = (server.arg("led_nd") == "1");

    cfgSatEn       = (server.arg("sat_en") == "1");
    cfgSatAutoShed = (server.arg("sat_as") == "1");
    int sb = server.arg("sat_sb").toInt(), rb = server.arg("sat_rb").toInt(), sl = server.arg("sat_sl").toInt();
    cfgSatShedBatt  = (uint8_t)constrain(sb > 0 ? sb : 30, 5, 95);
    cfgSatRestBatt  = (uint8_t)constrain(rb > 0 ? rb : 55, (int)cfgSatShedBatt + 5, 100);
    cfgSatShedLoadW = (uint16_t)constrain(sl > 0 ? sl : 3200, 200, 20000);

    cfgEmgEn = (server.arg("emg_en") == "1");
    String eSs = server.arg("emg_ss"); eSs.trim(); if (!eSs.isEmpty()) cfgEmgSsid = eSs;
    String ePw = server.arg("emg_pw"); if (ePw.length() >= 8) cfgEmgPass = ePw;
    int eDl = server.arg("emg_dl").toInt();
    cfgEmgDelaySec = (uint16_t)constrain(eDl > 0 ? eDl : 25, 10, 300);

    saveSettings();
    server.send(200, "application/json", "{\"ok\":true}");
    pendingReboot = true;
    rebootAtMs    = millis() + 1200UL;
  });

  server.on("/api/reboot", HTTP_POST, []() {
    server.send(200, "application/json", "{\"ok\":true}");
    pendingReboot = true; rebootAtMs = millis() + 800UL;
  });

  server.on("/api/resetwifi", HTTP_POST, []() {
    clearWifiSettings();
    server.send(200, "application/json", "{\"ok\":true}");
    pendingReboot = true; rebootAtMs = millis() + 1000UL;
  });

  server.on("/api/slots", HTTP_GET, []() {
    JsonDocument doc;
    doc["lang"] = cfgLang;
    JsonArray arr = doc["slots"].to<JsonArray>();
    for (uint8_t i = 0; i < SLOT_COUNT; i++) {
      JsonObject o = arr.add<JsonObject>();
      o["idx"] = i + 1; o["kind"] = cfgSlots[i].kind;
      o["metric"] = cfgSlots[i].metric; o["scale"] = cfgSlots[i].scaleIdx;
      o["label"] = cfgSlots[i].label;
      o["val"] = applySlotScale(getMetricValue((MetricId)cfgSlots[i].metric), cfgSlots[i].scaleIdx);
    }
    String out; serializeJson(doc, out);
    server.send(200, "application/json", out);
  });

  server.on("/api/slots", HTTP_POST, []() {
    if (server.hasArg("preset")) applySlotPreset(server.arg("preset"));
    for (uint8_t i = 0; i < SLOT_COUNT; i++) {
      char kK[8], kM[8], kS[8], kL[8];
      snprintf(kK, sizeof(kK), "k%u", i); snprintf(kM, sizeof(kM), "m%u", i);
      snprintf(kS, sizeof(kS), "s%u", i); snprintf(kL, sizeof(kL), "l%u", i);
      if (server.hasArg(kK)) cfgSlots[i].kind     = (uint8_t)constrain(server.arg(kK).toInt(), 0, 3);
      if (server.hasArg(kM)) cfgSlots[i].metric   = (uint8_t)constrain(server.arg(kM).toInt(), 0, (int)M_COUNT - 1);
      if (server.hasArg(kS)) cfgSlots[i].scaleIdx = (uint8_t)constrain(server.arg(kS).toInt(), 0, 2);
      if (server.hasArg(kL)) { String s = server.arg(kL); s.trim(); if (!s.isEmpty()) strlcpy(cfgSlots[i].label, s.c_str(), sizeof(cfgSlots[i].label)); }
    }
    saveSlotsToNvs();
    for (uint8_t i = 0; i < SLOT_COUNT; i++) slotHasInit[i] = false;
    syncMatter(true);
    server.send(200, "application/json", "{\"ok\":true}");
  });

  if (!apMode) {
    server.on("/api/history", HTTP_GET, []() {
      JsonDocument doc;
      JsonArray aBp = doc["bp"].to<JsonArray>();
      JsonArray aLw = doc["lw"].to<JsonArray>();
      JsonArray aPv = doc["pv"].to<JsonArray>();
      uint8_t start = (histCount < HIST_LEN) ? 0 : histIdx;
      for (uint8_t i = 0; i < histCount; i++) {
        uint8_t idx = (start + i) % HIST_LEN;
        aBp.add(histBp[idx]); aLw.add(histLw[idx]); aPv.add(histPv[idx]);
      }
      String out; serializeJson(doc, out);
      server.send(200, "application/json", out);
    });

    // نقطة الاتصال الموحّدة للعقد الطرفية (تستقبل قراءات CSE7761 وترجع بيانات الإنفرتر وأوامر الريليه!)
    server.on("/api/satellite/report", HTTP_POST, []() {
      JsonDocument inDoc;
      int slotIdx = -1;
      String body = server.arg("plain");
      if (!body.isEmpty() && !deserializeJson(inDoc, body)) {
        String id = inDoc["id"] | "";
        id.trim();
        slotIdx = findOrAllocSatNode(id);
        if (slotIdx >= 0) {
          SatNodeRecord& n = satNodes[slotIdx];
          n.online     = true;
          n.lastSeenMs = millis();
          String ipStr = inDoc["ip"] | server.client().remoteIP().toString();
          strlcpy(n.ip,   ipStr.c_str(), sizeof(n.ip));
          cleanupStaleSameIp(slotIdx, n.ip);
          strlcpy(n.role, (inDoc["role"] | "Node"), sizeof(n.role));
          strlcpy(n.link, (inDoc["link"] | "LAN"),  sizeof(n.link));
          n.rssi     = inDoc["rssi"] | 0;
          n.hasMeter = inDoc["mtr"]  | false;
          n.volt     = inDoc["v"]    | 0.0f;
          n.freq     = inDoc["hz"]   | 0.0f;
          n.r1       = inDoc["r1"]   | false;
          n.i1       = inDoc["i1"]   | 0.0f;
          n.w1       = inDoc["w1"]   | 0.0f;
          n.ovl1     = inDoc["ov1"]  | false;
          n.r2       = inDoc["r2"]   | false;
          n.i2       = inDoc["i2"]   | 0.0f;
          n.w2       = inDoc["w2"]   | 0.0f;
          n.ovl2     = inDoc["ov2"]  | false;
        }
      }

      JsonDocument doc;
      doc["ok"]        = true;
      doc["inv_conn"]  = inv.invConnected;
      doc["mode"]      = inv.mode;
      doc["batt_pct"]  = inv.battPct;
      doc["batt_v"]    = inv.battVolt;
      doc["batt_net_w"]= inv.battNetW;
      doc["pv_w"]      = inv.pvTotalW;
      doc["load_w"]    = inv.outWatt;
      doc["max_load_w"]= cfgMaxLoadW;
      doc["min_batt_p"]= cfgMinBattPct;
      doc["grid_on"]   = hasGridPowerNow();
      doc["relay_cmd"] = computeSatelliteRelayCommand();
      doc["auto_shed"] = cfgSatAutoShed;
      if (slotIdx >= 0) {
        doc["cmd_seq"] = satNodes[slotIdx].cmdSeq;
        doc["cmd_r1"]  = satNodes[slotIdx].cmdR1;
        doc["cmd_r2"]  = satNodes[slotIdx].cmdR2;
      }
      String out; serializeJson(doc, out);
      server.send(200, "application/json", out);
    });

    // توافق رجعي مع العقد القديمة (V2.0)
    server.on("/api/satellite", HTTP_GET, []() {
      JsonDocument doc;
      doc["ok"]        = true;
      doc["inv_conn"]  = inv.invConnected;
      doc["mode"]      = inv.mode;
      doc["batt_pct"]  = inv.battPct;
      doc["batt_v"]    = inv.battVolt;
      doc["batt_net_w"]= inv.battNetW;
      doc["pv_w"]      = inv.pvTotalW;
      doc["load_w"]    = inv.outWatt;
      doc["max_load_w"]= cfgMaxLoadW;
      doc["min_batt_p"]= cfgMinBattPct;
      doc["grid_on"]   = hasGridPowerNow();
      doc["relay_cmd"] = computeSatelliteRelayCommand();
      doc["auto_shed"] = cfgSatAutoShed;
      String out; serializeJson(doc, out);
      server.send(200, "application/json", out);
    });

    server.on("/api/satellite/heartbeat", HTTP_POST, []() {
      String id = server.arg("id"); id.trim();
      int idx = findOrAllocSatNode(id);
      if (idx >= 0) {
        SatNodeRecord& n = satNodes[idx];
        n.online = true; n.lastSeenMs = millis();
        strlcpy(n.ip, server.client().remoteIP().toString().c_str(), sizeof(n.ip));
        if (server.hasArg("role")) strlcpy(n.role, server.arg("role").c_str(), sizeof(n.role));
        if (server.hasArg("link")) strlcpy(n.link, server.arg("link").c_str(), sizeof(n.link));
        if (server.hasArg("rssi")) n.rssi = server.arg("rssi").toInt();
      }
      server.send(200, "application/json", "{\"ok\":true}");
    });

    // تبديل ريليه محدد على عقدة محددة من واجهة الماستر
    server.on("/api/nodes/relay", HTTP_POST, []() {
      String id = server.arg("id"); id.trim();
      uint8_t ch = (uint8_t)server.arg("ch").toInt();
      int8_t st = server.hasArg("state") ? (int8_t)server.arg("state").toInt() : -1;
      bool ok = queueNodeRelayCommand(id, ch, st);
      server.send(ok ? 200 : 404, "application/json", ok ? "{\"ok\":true}" : "{\"ok\":false}");
    });

    // Remove an offline node record | حذف سجل عقدة منقطعة من القائمة
    server.on("/api/nodes/delete", HTTP_POST, []() {
      String id = server.arg("id"); id.trim();
      bool ok = removeSatNodeById(id);
      server.send(ok ? 200 : 404, "application/json", ok ? "{\"ok\":true}" : "{\"ok\":false}");
    });

    server.on("/api/live", HTTP_GET, []() {
      updateActiveAlerts();
      updateNodesHealth();
      JsonDocument doc;
      doc["lang"]   = cfgLang;
      doc["brd"]    = BOARD_TAG;
      doc["src"]    = cfgSource;
      doc["ws"]     = inv.wsConnected;
      doc["inv"]    = inv.invConnected;
      doc["pr"]     = inv.protocol;
      doc["host"]   = cfgSolarHost;
      doc["ssid"]   = (emgApActive && WiFi.status() != WL_CONNECTED) ? cfgEmgSsid : WiFi.SSID();
      doc["ip"]     = (emgApActive && WiFi.status() != WL_CONNECTED) ? WiFi.softAPIP().toString() : WiFi.localIP().toString();
      doc["md"]     = inv.mode;
      doc["bv"]     = inv.battVolt;
      doc["bp"]     = inv.battPct;
      doc["bc"]     = inv.battChgA;
      doc["bd"]     = inv.battDisA;
      doc["bnw"]    = inv.battNetW;
      doc["best"]   = inv.battEstMin;
      doc["scov"]   = inv.solarCovPct;
      doc["gv"]     = inv.gridVolt;
      doc["gf"]     = inv.gridFreq;
      doc["ov"]     = inv.outVolt;
      doc["of"]     = inv.outFreq;
      doc["lw"]     = inv.outWatt;
      doc["lva"]    = inv.outVA;
      doc["lp"]     = inv.outPct;
      doc["pvw"]    = inv.pvTotalW;
      doc["p1v"]    = inv.pv1V; doc["p1a"] = inv.pv1A; doc["p1w"] = inv.pv1W;
      doc["p2v"]    = inv.pv2V; doc["p2a"] = inv.pv2A; doc["p2w"] = inv.pv2W;
      doc["it"]     = inv.invTemp; doc["et"] = inv.espTemp;
      doc["t0"]     = inv.dsTemp0; doc["t1"] = inv.dsTemp1;
      doc["pvkwh"]  = inv.pvKwhToday; doc["ldkwh"] = inv.loadKwhToday;
      doc["fc"]     = inv.faultCode; doc["wc"] = inv.warningCode;
      doc["ab"]     = inv.alertLowBatt; doc["at"] = inv.alertHiTemp; doc["al"] = inv.alertHiLoad;
      doc["mc"]     = matterStarted ? Matter.isDeviceCommissioned() : false;
      doc["mcode"]  = matterStarted ? Matter.getManualPairingCode() : String("");
      doc["mqr"]    = matterStarted ? Matter.getOnboardingQRCodeUrl() : String("#");
      doc["mser"]   = gMatterSer;
      doc["mdisc"]  = gMatterDisc;
      doc["age"]    = (inv.lastMsgMs > 0) ? (int)((millis() - inv.lastMsgMs) / 1000UL) : -1;
      doc["up"]     = (uint32_t)(millis() / 1000UL);
      doc["heap"]   = (uint32_t)(ESP.getFreeHeap() / 1024UL);
      doc["minheap"]= (uint32_t)(ESP.getMinFreeHeap() / 1024UL);
      doc["emg_on"] = emgApActive;
      doc["emg_cli"]= emgApActive ? (int)WiFi.softAPgetStationNum() : 0;

      JsonObject wxObj = doc["wx"].to<JsonObject>();
      wxObj["ok"]   = wx.valid;
      wxObj["t"]    = wx.tempC;
      wxObj["rh"]   = wx.humidity;
      wxObj["cl"]   = wx.cloudPct;
      wxObj["rad"]  = wx.solarRadWm2;
      wxObj["c"]    = wx.wmoCode;
      wxObj["tmax"] = wx.tmrwMaxC;
      wxObj["tmin"] = wx.tmrwMinC;
      wxObj["tcl"]  = wx.tmrwCloudPct;
      wxObj["trad"] = wx.tmrwRadMj;
      wxObj["tc"]   = wx.tmrwWmoCode;
      wxObj["tsun"] = wxTmrwSunHrs;
      wxObj["err"]  = wxStatusMsg;

      doc["sat_w"] = getTotalSatNodesWatt();
      JsonArray nArr = doc["nodes"].to<JsonArray>();
      for (uint8_t i = 0; i < MAX_SAT_NODES; i++) {
        if (!satNodes[i].used) continue;
        JsonObject no = nArr.add<JsonObject>();
        no["id"]  = satNodes[i].id;
        no["ip"]  = satNodes[i].ip;
        no["on"]  = satNodes[i].online;
        no["lnk"] = satNodes[i].link;
        no["mtr"] = satNodes[i].hasMeter;
        no["v"]   = satNodes[i].volt;
        no["hz"]  = satNodes[i].freq;
        no["r1"]  = satNodes[i].r1;
        no["i1"]  = satNodes[i].i1;
        no["w1"]  = satNodes[i].w1;
        no["ov1"] = satNodes[i].ovl1;
        no["r2"]  = satNodes[i].r2;
        no["i2"]  = satNodes[i].i2;
        no["w2"]  = satNodes[i].w2;
        no["ov2"] = satNodes[i].ovl2;
      }

      String out; serializeJson(doc, out);
      server.send(200, "application/json", out);
    });

    server.on("/api/energy/reset", HTTP_POST, []() {
      resetEnergyCounters();
      server.send(200, "application/json", "{\"ok\":true}");
    });

    // Manual weather refresh trigger | تحديث بيانات الطقس يدوياً من البطاقة
    server.on("/api/wx/refresh", HTTP_POST, []() {
      bool ok = fetchOpenMeteoHttp();
      String res = String("{\"ok\":") + (ok ? "true" : "false") + ",\"err\":\"" + wxStatusMsg + "\"}";
      server.send(200, "application/json", res);
    });

    server.on("/api/commission", HTTP_POST, []() {
      bool ok = openMatterCommissioningWindow(900);
      server.send(ok ? 200 : 500, "application/json", ok ? "{\"ok\":true}" : "{\"ok\":false}");
    });

    server.on("/api/decommission", HTTP_POST, []() {
      server.send(200, "application/json", "{\"ok\":true}");
      delay(200);
      Matter.decommission();
    });

    server.on("/api/ota", HTTP_POST, []() {
      bool ok = !Update.hasError();
      server.sendHeader("Connection", "close");
      server.send(ok ? 200 : 500, "application/json", ok ? "{\"ok\":true}" : "{\"ok\":false}");
      if (ok) { saveEnergyToNvs(); pendingReboot = true; rebootAtMs = millis() + 1000UL; }
    }, []() {
      HTTPUpload& upload = server.upload();
      if (upload.status == UPLOAD_FILE_START) {
        if (!Update.begin(UPDATE_SIZE_UNKNOWN)) Update.printError(Serial);
      } else if (upload.status == UPLOAD_FILE_WRITE) {
        if (Update.write(upload.buf, upload.currentSize) != upload.currentSize) Update.printError(Serial);
      } else if (upload.status == UPLOAD_FILE_END) {
        if (!Update.end(true)) Update.printError(Serial);
      }
    });
  }

  server.begin();
}
