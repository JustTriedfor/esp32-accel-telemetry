// Web dashboard ("ground console") served by the ground station at http://192.168.4.1/
// Self-contained (no internet on the device's Wi-Fi), so everything is inline.
// The same page is accel_dashboard.html for Bluetooth; open it with ?demo for simulated data.
#pragma once

const char INDEX_HTML[] PROGMEM = R"rawliteral(<!doctype html>
<html lang="en"><head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1,viewport-fit=cover">
<meta name="theme-color" content="#07090b">
<title>ACCEL TLM // GND CONSOLE</title>
<style>
:root{--bg:#07090b;--g:#d0d7de;--g2:#7d8893;--g3:#2e353d;--g4:#12161b;--dim:#6f7a85;--a:#ffb000;--a2:#6a4700;--r:#ff3b30;--c:#4fd8ff;--w:#f2f5f8;
--x:#ff5f57;--y:#e6e05c;--z:#4fd8ff;--m:#ffb000;--mono:Consolas,"Lucida Console","DejaVu Sans Mono",Menlo,"Courier New",monospace}
*{box-sizing:border-box}
html,body{height:100%;margin:0;overflow:hidden}
body{background:var(--bg);color:var(--g);font:11px/1.25 var(--mono);display:grid;grid-template-rows:auto minmax(0,1fr) auto;-webkit-tap-highlight-color:transparent;
 background-image:linear-gradient(rgba(200,210,220,.035) 1px,transparent 1px),linear-gradient(90deg,rgba(200,210,220,.035) 1px,transparent 1px);background-size:24px 24px}

button,select,input{font:inherit}
b{font-weight:normal;color:var(--w)}
/* ---------- top bar ---------- */
#top{display:flex;align-items:center;gap:10px;padding:3px 8px;border-bottom:1px solid var(--g2);background:#060709;white-space:nowrap;overflow:hidden;box-shadow:0 1px 0 #000,0 2px 0 var(--g4)}
.brand{font-weight:bold;letter-spacing:.18em;font-size:13px;color:var(--g);}
.brand b{color:var(--a)}.brand small{font-size:9px;letter-spacing:.1em;color:var(--dim);font-weight:normal;margin-left:6px}
.pill{font-size:10px;letter-spacing:.12em;padding:1px 7px;border:1px solid currentColor;display:inline-flex;align-items:center;gap:6px}
.pill i{width:7px;height:7px;background:currentColor}
.pill.live{color:var(--g)}.pill.live i{animation:blk 1s steps(1) infinite}
.pill.warn{color:var(--a)}.pill.bad{color:var(--r)}.pill.bad i{animation:blk .5s steps(1) infinite}.pill.demo{color:var(--c)}
@keyframes blk{50%{opacity:.1}}
.conn{display:flex;gap:4px}.conn[hidden]{display:none}
.met{display:flex;align-items:baseline;gap:5px;border:1px solid var(--a2);padding:0 6px;background:#0a0700}
.met small{color:var(--a2);font-size:9px}.met b{color:var(--a);font-size:15px;letter-spacing:.06em;}
.hst{color:var(--dim);font-size:10px}.hst b{color:var(--g)}
.utc{margin-left:auto;color:var(--dim);font-size:10px}
/* ---------- switches ---------- */
.sw,.seg button,#bot button,.fpb button{background:#0d1014;border:1px solid var(--g3);border-bottom-color:#000;border-right-color:#000;color:var(--g);padding:2px 7px;cursor:pointer;text-transform:uppercase;letter-spacing:.05em;box-shadow:inset 1px 1px 0 rgba(200,210,220,.18);font-size:10px}
.sw:hover,#bot button:hover,.fpb button:hover{background:var(--g4);border-color:var(--g2)}
.sw:active,#bot button:active,.fpb button:active{box-shadow:inset 1px 1px 3px #000;transform:translateY(1px)}
button:disabled{opacity:.3;cursor:default}
.sw.pri,#bot .pri{border-color:var(--c);color:var(--c)}
#bot .rec,.sw.rec{border-color:var(--r);color:var(--r)}
#bot .rec.on{background:var(--r);color:#000;animation:blk 1s steps(1) infinite}
.seg{display:inline-flex}.seg button{border-right-width:0;padding:2px 6px}.seg button:last-child{border-right-width:1px}
.seg button.on{background:var(--g);color:#000;box-shadow:0 0 6px rgba(200,210,220,.6)}
select{background:#0a0d10;color:var(--g);border:1px solid var(--g3);font-size:10px;padding:1px 2px}
label.sw{display:inline-block}
input[type=checkbox]{accent-color:#d0d7de;margin:0 3px 0 0;vertical-align:-2px}
input[type=color]{width:24px;height:16px;border:1px solid var(--g3);background:none;padding:0;vertical-align:middle;cursor:pointer}
/* ---------- main split ---------- */
#main{display:grid;grid-template-columns:1fr 1fr;min-height:0}
#left{position:relative;overflow:hidden;border-right:2px solid var(--g3);min-height:0;background:#050608}
#v3{position:absolute;inset:0;width:100%;height:100%;display:block;touch-action:none;cursor:crosshair}
#hud{position:absolute;inset:0;pointer-events:none;color:var(--g2);font-size:10px}
#hud .cb{position:absolute;width:28px;height:28px;border:2px solid var(--g2)}
#hud .tl{left:8px;top:8px;border-right:0;border-bottom:0}#hud .tr{right:8px;top:8px;border-left:0;border-bottom:0}
#hud .bl{left:8px;bottom:8px;border-right:0;border-top:0}#hud .br{right:8px;bottom:8px;border-left:0;border-top:0}
#hud .xh{position:absolute;left:50%;top:50%;width:60px;height:60px;margin:-30px 0 0 -30px;border:1px dashed rgba(200,210,220,.25);border-radius:50%}
#hud .xh::before,#hud .xh::after{content:"";position:absolute;background:rgba(200,210,220,.35)}
#hud .xh::before{left:-30px;right:-30px;top:50%;height:1px}#hud .xh::after{top:-30px;bottom:-30px;left:50%;width:1px}
#hud .ht{position:absolute;left:50%;transform:translateX(-50%);top:4px;letter-spacing:.15em;white-space:nowrap}
#hud .hb{position:absolute;left:50%;transform:translateX(-50%);bottom:4px;white-space:nowrap;color:var(--g3)}
#hud .hr{position:absolute;right:14px;top:50%;transform:translateY(-50%);text-align:right;line-height:1.5}
#hud .hr b{color:var(--g);font-size:12px}
#m3name{color:var(--a)}
/* ---------- floating panels ---------- */
.fp{position:absolute;display:flex;flex-direction:column;min-width:150px;min-height:20px;background:rgba(6,8,10,.8);border:1px solid var(--g2);box-shadow:0 0 0 1px #000,3px 3px 0 rgba(0,0,0,.6);z-index:5}
.fp::before{content:"";position:absolute;right:-1px;bottom:-1px;width:8px;height:8px;border-right:2px solid var(--a);border-bottom:2px solid var(--a);pointer-events:none}
.fph{flex:none;display:flex;align-items:center;gap:4px;height:17px;padding:0 2px 0 5px;background:linear-gradient(90deg,var(--g3),rgba(46,53,61,.3));color:var(--w);font-size:10px;letter-spacing:.08em;cursor:move;touch-action:none;user-select:none;border-bottom:1px solid var(--g2)}
.fpt{flex:1;overflow:hidden;text-overflow:ellipsis;white-space:nowrap}
.fpk{color:var(--a);font-size:9px}
.fph button{background:#000;border:1px solid var(--g2);color:var(--g);width:16px;height:13px;padding:0;line-height:10px;font-size:10px;cursor:pointer}
.fph button:hover{background:var(--g);color:#000}
.fpb{flex:1;min-height:0;position:relative;display:flex;padding:3px;overflow:hidden}
.fpb.col{flex-direction:column;gap:3px}
.fpb canvas{flex:1;min-height:0;width:100%;height:100%;display:block}
.fpr{position:absolute;right:0;bottom:0;width:14px;height:14px;cursor:nwse-resize;touch-action:none;background:linear-gradient(135deg,transparent 50%,var(--g2) 50%,var(--g2) 60%,transparent 60%,transparent 70%,var(--g2) 70%,var(--g2) 80%,transparent 80%)}
.fp.min{height:auto!important;min-height:0}.fp.min .fpb,.fp.min .fpr{display:none}
.fp.max{left:0!important;top:0!important;width:100%!important;height:100%!important;z-index:900!important;background:rgba(6,8,10,.9)}
.fp.max .fpr{display:none}
.fp.drag{opacity:.85;border-color:var(--a)}
.legend{display:flex;gap:3px;flex:none}
.chip{font-size:10px;padding:0 6px;border:1px solid var(--g3);color:var(--dim);cursor:pointer;background:#000;user-select:none}
.chip.on{color:#000;background:var(--c);border-color:var(--c)}
.legend .lg2{margin-left:auto;color:var(--dim);font-size:9px;align-self:center}
.attread{flex:none;display:flex;justify-content:space-around;font-size:10px;color:var(--dim)}
.attread b{color:var(--g);font-size:13px}
.lnkt{flex:none;font-size:10px;color:var(--dim);white-space:nowrap;overflow:hidden}
.lnkt b{color:var(--g)}
.mdl{font-size:10px;gap:3px}
.mdl .row{display:flex;gap:3px;align-items:center;flex-wrap:wrap}
.mdl label{color:var(--dim);cursor:pointer}
.m3f{color:var(--a);font-size:9px;white-space:nowrap;overflow:hidden;text-overflow:ellipsis}
.mlist{flex:1;min-height:30px;overflow:auto;border:1px solid var(--g3);background:rgba(0,0,0,.5)}
.mitem{display:flex;justify-content:space-between;gap:6px;padding:1px 4px;cursor:pointer;border-bottom:1px dotted var(--g4)}
.mitem:hover{background:var(--g4)}
.mitem.on{background:var(--g3);color:var(--w)}.mitem.on::before{content:">";color:var(--a)}
.mitem span{overflow:hidden;text-overflow:ellipsis;white-space:nowrap;flex:1}.mitem small{color:var(--dim)}
.mempty{padding:4px;color:var(--dim)}
#m3stat{color:var(--dim);font-size:9px}
/* ---------- right data side ---------- */
#right{overflow:auto;min-height:0;padding:3px;display:grid;grid-template-columns:repeat(12,minmax(0,1fr));gap:3px;align-content:start;scrollbar-color:var(--g3) #000;scrollbar-width:thin}
.blk{border:1px solid var(--g3);background:rgba(8,10,13,.85);min-width:0;position:relative;padding:0 3px 3px}
.blk.am{border-color:var(--a2)}.blk.am h3{color:var(--a);border-color:var(--a2)}
.blk.ds{border-style:dashed}
.blk h3{margin:0 -3px 2px;padding:1px 4px;font-size:9.5px;font-weight:normal;letter-spacing:.1em;color:var(--g);border-bottom:1px solid var(--g3);white-space:nowrap;overflow:hidden;display:flex;gap:6px;background:rgba(46,53,61,.25)}
.blk h3 b{color:#000;background:var(--g2);padding:0 3px}
.blk.am h3 b{background:var(--a)}
.blk h3 em{font-style:normal;margin-left:auto;color:var(--dim);font-size:8.5px}
.s2{grid-column:span 2}.s3{grid-column:span 3}.s4{grid-column:span 4}.s5{grid-column:span 5}.s6{grid-column:span 6}.s7{grid-column:span 7}.s8{grid-column:span 8}.s12{grid-column:span 12}
.blk canvas{display:block;width:100%}
.tb{width:100%;border-collapse:collapse;font-size:10.5px;font-variant-numeric:tabular-nums}
.tb th{color:var(--dim);font-weight:normal;font-size:8.5px;text-align:right;border-bottom:1px solid var(--g3);padding:0 3px}
.tb td{text-align:right;padding:0 3px;color:var(--w);border-bottom:1px dotted #1c2229;white-space:nowrap}
.tb td:first-child,.tb th:first-child{text-align:left}
.tb td.k{font-weight:bold}
.tb .wbar{width:22%}
.bm{position:relative;height:8px;border:1px solid var(--g3);background:repeating-linear-gradient(90deg,transparent 0 9%,rgba(200,210,220,.18) 9% 10%)}
.bm::after{content:"";position:absolute;left:50%;top:-2px;bottom:-2px;width:1px;background:var(--dim)}
.bm.u::after{display:none}
.bm i{position:absolute;left:50%;top:0;bottom:0;width:50%;transform-origin:0 50%;transform:scaleX(0);background:currentColor}
.bm.u i{left:0;width:100%}
.lmp{display:inline-block;padding:0 3px;font-size:8.5px;border:1px solid #20262c;color:#242a31}
.lmp.on{background:var(--r);color:#000;border-color:var(--r);box-shadow:0 0 5px var(--r)}
.sub{font-size:9px;color:var(--dim);white-space:nowrap;overflow:hidden;text-overflow:ellipsis;margin-top:2px}.sub b{color:var(--g)}
.kv{display:grid;grid-template-columns:auto 1fr auto 1fr;gap:0 5px;font-size:10px;font-variant-numeric:tabular-nums}
.kv.c1{grid-template-columns:auto 1fr}
.kv span{color:var(--dim);white-space:nowrap;font-size:9px;align-self:center}
.kv b{text-align:right;white-space:nowrap;overflow:hidden;border-bottom:1px dotted #1c2229}
.kv b.am{color:var(--a)}
.lamps{display:grid;grid-template-columns:repeat(4,1fr);gap:2px}
.lp{border:1px solid #1a1f25;color:#262d35;background:#090b0e;text-align:center;font-size:8.5px;padding:2px 0;letter-spacing:.04em;white-space:nowrap;overflow:hidden}
.lp.s1{color:#0c1014;background:#aab4be;border-color:#aab4be;box-shadow:0 0 5px rgba(170,180,190,.7)}
.lp.s2{color:#1a0f00;background:var(--a);border-color:var(--a);box-shadow:0 0 5px rgba(255,176,0,.7)}
.lp.s3{color:#000;background:var(--r);border-color:var(--r);box-shadow:0 0 6px var(--r);animation:blk .6s steps(1) infinite}
.mst{display:grid;grid-template-columns:1fr 1fr;gap:3px;margin-top:3px}
.mst .lp{font-size:10px;padding:4px 0;font-weight:bold}
.bigt{font-size:20px;color:var(--a);letter-spacing:.05em;text-align:center;padding:2px 0;border:1px solid var(--a2);background:#080500;margin-bottom:2px}
pre{margin:0;font:9.5px/1.18 var(--mono);color:var(--g2);overflow:hidden;white-space:pre}
#hex{height:132px}
#hex .n{color:var(--a)}
#log{height:150px;overflow:hidden;font-size:9.5px;line-height:1.2}
#log div{white-space:nowrap;overflow:hidden;text-overflow:ellipsis}
#log .l0{color:var(--g2)}#log .l1{color:var(--a)}#log .l2{color:var(--r)}
#log i{font-style:normal;color:var(--dim)}
.cv70{height:70px}.cv90{height:92px}.cv120{height:132px}
/* ---------- bottom console strip ---------- */
#bot{display:flex;flex-wrap:wrap;gap:3px 10px;align-items:stretch;padding:3px 6px;border-top:1px solid var(--g2);background:#060709;box-shadow:0 -2px 0 var(--g4)}
.grp{display:flex;flex-direction:column;gap:2px;justify-content:flex-end;border-left:2px solid var(--g3);padding-left:5px;min-width:0}
.grp>label{color:var(--dim);font-size:8.5px;letter-spacing:.12em;white-space:nowrap}
.grp>label b{color:var(--a)}
.grp .row{display:flex;gap:3px;align-items:center;white-space:nowrap}
.grp.mnt{flex:1;min-width:300px}
#recInfo,#axMsg,.axinfo{color:var(--dim);font-size:9px;white-space:nowrap;overflow:hidden;text-overflow:ellipsis}
#recInfo{min-width:150px}
#axMsg{max-width:420px;color:var(--a)}
/* ---------- phone / narrow ---------- */
@media(max-width:900px){
 html,body{height:auto;overflow:auto}
 body{display:block}
 #top{flex-wrap:wrap;white-space:normal}.utc{margin-left:0}
 #main{display:block}
 #left{display:flex;flex-direction:column;border-right:0;overflow:visible;padding-bottom:3px}
 #v3{position:relative;height:52vh;flex:none}
 #hud{bottom:auto;height:52vh}
 .fp{position:relative!important;left:auto!important;top:auto!important;width:auto!important;height:210px!important;margin:3px 3px 0;z-index:1!important}
 .fp.min{height:auto!important}.fp.max{height:70vh!important}
 .fpr{display:none}.fph{cursor:default}
 #right{overflow:visible;grid-template-columns:repeat(6,minmax(0,1fr))}
 .s2,.s3{grid-column:span 3}.s4,.s5,.s6,.s7,.s8,.s12{grid-column:span 6}
 .grp.mnt{min-width:0;flex-basis:100%}
 .grp .row{flex-wrap:wrap}#axMsg{white-space:normal;max-width:none}
 #hud .ht,#hud .hb{max-width:calc(100% - 50px);overflow:hidden;text-overflow:ellipsis}
 .sub{white-space:normal}
}
</style>
</head><body>
<header id="top">
  <div class="brand">ACCEL<b>//</b>TLM<small>GND-CONSOLE 2B · REV C · FLT-OPS</small></div>
  <span id="pill" class="pill warn"><i></i><span>CONNECTING</span></span>
  <div class="conn" id="conn" hidden>
    <button class="sw pri" id="bleBtn">Connect Bluetooth</button>
    <button class="sw" id="demoBtn">Demo</button>
  </div>
  <div class="met"><small>MET</small><b id="tMet">T- --:--:--.-</b></div>
  <div class="hst">RATE <b id="hRate">–</b>HZ · RNG ±<b id="hRange">–</b>G · SMP <b id="hN">0</b> · DROP <b id="hDrop">0</b><span id="hLinkWrap" hidden> · RADIO <b id="hLink">–</b></span><span id="hBatWrap" hidden> · AFRM <b id="hBat">–</b></span></div>
  <div class="utc" id="tUtc">UTC --:--:--</div>
  <button class="sw" id="lyRst" title="Reset the floating panels to the default layout">LAYOUT RST</button>
</header>
<div id="main">
<section id="left">
  <canvas id="v3"></canvas>
  <div id="hud"><i class="cb tl"></i><i class="cb tr"></i><i class="cb bl"></i><i class="cb br"></i><div class="xh"></div>
    <div class="ht">CAM-01 // ORBIT // BODY&rarr;WORLD // <span id="m3name"></span></div>
    <div class="hr">PIT <b id="hudP">----</b><br>ROL <b id="hudR">----</b><br>TLT <b id="hudT">----</b><br>|A| <b id="hudG">----</b><br><span id="hudM">NO SIGNAL</span></div>
    <div class="hb">DRAG=ORBIT · WHEEL/PINCH=ZOOM · DBL=RST VIEW · YAW NOT MEASURED BY ACCEL</div></div>

  <div class="fp" data-id="trace" data-t="TLM-01 ACCEL BUS X/Y/Z" data-k="A1"><div class="fpb col"><div class="legend" id="legend"></div><canvas id="chart"></canvas></div></div>
  <div class="fp" data-id="mag" data-t="TLM-02 |A| TOTAL LOAD" data-k="A2"><div class="fpb"><canvas id="magc"></canvas></div></div>
  <div class="fp" data-id="adi" data-t="GNC/ADI-A ATTITUDE" data-k="G1"><div class="fpb col"><canvas id="att"></canvas><div class="attread"><span>PITCH <b id="aP">–</b></span><span>ROLL <b id="aR">–</b></span></div></div></div>
  <div class="fp" data-id="gm" data-t="G-LOAD IND / PK HOLD" data-k="G2"><div class="fpb"><canvas id="gmc"></canvas></div></div>
  <div class="fp" data-id="lnk" data-t="COMM/LNK QUAL + SPS" data-k="C1"><div class="fpb col"><div class="lnkt" id="lnkT">NO LINK TLM</div><canvas id="lnkc"></canvas></div></div>
  <div class="fp" data-id="mdl" data-t="VIS/MDL-CFG 3D" data-k="V1"><div class="fpb col mdl">
    <div class="row"><button class="pri" id="m3open">Open models folder</button><label class="sw">ADD .OBJ<input type="file" id="m3file" accept=".obj" multiple hidden></label><input type="file" id="m3dir" webkitdirectory hidden></div>
    <div class="m3f" id="m3folder"></div>
    <div class="mlist" id="m3list"></div>
    <div class="row"><span style="color:var(--dim)">FIT ROT</span><button data-ax="0">X+90</button><button data-ax="1">Y+90</button><button data-ax="2">Z+90</button><button id="m3rst">RST</button></div>
    <div class="row"><label><input type="checkbox" id="m3axes" checked>AXES</label><label><input type="checkbox" id="m3grid" checked>GRID</label><label>COL <input type="color" id="m3col" value="#c9d4e0"></label></div>
    <div id="m3stat"></div>
  </div></div>
</section>

<section id="right">
  <div class="blk s8"><h3><b>TLM-04</b>ACCEL BUS // BODY FRAME<em>X FWD · Y RGT · Z UP · 1S WIN</em></h3>
    <table class="tb"><thead><tr><th>CH</th><th>CUR G</th><th>MIN</th><th>MAX</th><th>MEAN</th><th>SD</th><th>RMS</th><th>P-P</th><th class="wbar">±FS</th><th>CLP</th></tr></thead><tbody id="busT"></tbody></table>
    <div class="sub">FS ±<b id="bFs">--</b>G · LSB 1MG · NOM <b id="bRate">--</b>HZ · DT <b id="bDt">--</b>US · N/FRM <b id="bN">--</b> · IDX <b id="bIdx">--</b> · DEV PK <b id="bPk">--</b>G · NET <b id="bNet">--</b>G</div></div>
  <div class="blk s4 am"><h3><b>FDIR</b>CAUTION &amp; WARNING<em>C&amp;W-1</em></h3><div class="lamps" id="lamps"></div>
    <div class="mst"><div class="lp" id="mCau">MASTER CAUTION</div><div class="lp" id="mAlm">MASTER ALARM</div></div></div>

  <div class="blk s4"><h3><b>DPS</b>FRAME COUNTERS<em>RX-PIPE</em></h3><div class="kv" id="kvF"></div></div>
  <div class="blk s4 ds"><h3><b>COMM</b>LINK / EPS<em>GS-RADIO</em></h3><div class="kv" id="kvL"></div>
    <div class="bm u" style="color:var(--g);margin-top:3px"><i id="batBar"></i></div></div>
  <div class="blk s4 am"><h3><b>MET</b>TIMING<em>CLK-REF LOCAL</em></h3><div class="bigt" id="bMet">T- --:--:--.-</div><div class="kv" id="kvT"></div></div>

  <div class="blk s6"><h3><b>TLM-05</b>SPARKLINES 5S<em>MIN/MAX DECIM</em></h3><canvas id="spk" class="cv90"></canvas></div>
  <div class="blk s3"><h3><b>STAT</b>|A| HISTOGRAM<em id="hiN">N=0</em></h3><canvas id="hst" class="cv90"></canvas></div>
  <div class="blk s3 am"><h3><b>FFT</b>SPECTRA 128PT<em>HANN</em></h3><canvas id="spc" class="cv90"></canvas></div>

  <div class="blk s4"><h3><b>DRV</b>JERK |dA/dt|<em>G/S</em></h3><canvas id="jrk" class="cv70"></canvas></div>
  <div class="blk s4"><h3><b>STAT</b>ROLLING SD 1S<em>24S HIST</em></h3><canvas id="sdc" class="cv70"></canvas></div>
  <div class="blk s4 ds"><h3><b>NET</b>PKT INTER-ARRIVAL<em>JITTER MS</em></h3><canvas id="jit" class="cv70"></canvas></div>

  <div class="blk s4 am"><h3><b>FFT</b>|A| WATERFALL<em>0..FS/2</em></h3><canvas id="wfc" class="cv120"></canvas></div>
  <div class="blk s8"><h3><b>RAW</b>FRAME HEX DUMP<em>LE · 28B TRUNC</em></h3><pre id="hex">AWAITING TLM...</pre></div>

  <div class="blk s6"><h3><b>EVT</b>EVENT LOG<em id="logN">0 EVT</em></h3><div id="log"></div></div>
  <div class="blk s3"><h3><b>PK</b>MIN/MAX/PEAK<em>SINCE RST</em></h3><table class="tb" id="pkT"></table></div>
  <div class="blk s3 ds"><h3><b>GNC</b>MOUNT / ATT<em>SNS&rarr;BODY</em></h3><div class="kv c1" id="kvM"></div></div>
</section>
</div>

<footer id="bot">
  <div class="grp"><label>RNG/SEL ±G</label>
    <div class="seg" id="segRange"><button data-v="2">2G</button><button data-v="4">4G</button><button data-v="8">8G</button><button data-v="16">16G</button></div></div>
  <div class="grp"><label>TRC/WIN</label>
    <div class="seg" id="segWin"><button data-v="5">5S</button><button data-v="10" class="on">10S</button><button data-v="30">30S</button></div></div>
  <div class="grp"><label>PK/RST</label><div class="row"><button id="rst">RESET PEAKS</button></div></div>
  <div class="grp"><label>ATT/REF <b id="lvlTag"></b></label><div class="row"><button id="lvl">LEVEL HERE</button><button id="lvlClr">CLEAR</button></div></div>
  <div class="grp"><label>DAQ/REC CSV</label><div class="row"><button class="rec" id="rec">● REC</button><button id="dl" disabled>DOWNLOAD CSV</button><span id="recInfo">NOT RECORDING</span></div></div>
  <div class="grp mnt"><label>MNT/AXES <span class="axinfo" id="axState"></span></label>
    <div class="row">
      <span class="axinfo">FWD</span><select id="axF"></select>
      <span class="axinfo">UP</span><select id="axU"></select>
      <span class="axinfo">RGT=<b id="axR">–</b></span>
      <button class="pri" id="axApply">APPLY</button>
      <button id="axDetU" title="Hold the airframe level, the way it sits normally, then click">DETECT UP</button>
      <button id="axDetF" title="Tip the nose up about 30-45 degrees and hold it, then click">DETECT FWD</button>
      <span id="axMsg"></span>
    </div></div>
</footer>
<script>
(()=>{
const $=id=>document.getElementById(id);
const LS=(()=>{try{const s=window.localStorage;s.getItem('_');return s;}catch(_){return{};}})();
const lsSet=(k,v)=>{try{LS[k]=v;}catch(_){}};
const AXK=['X','Y','Z','M'];
const COL=['#ff5f57','#e6e05c','#4fd8ff','#ffb000'];
const MONO='Consolas,"Lucida Console","DejaVu Sans Mono",Menlo,monospace';
const GR='#d0d7de',G2='#7d8893',G3='#2e353d',GRID='#171c22',DIM='#6f7a85',AMB='#ffb000',RED='#ff3b30';
const HIG=2.5;
const esc=s=>String(s).replace(/[&<>"]/g,c=>({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;'}[c]));

// ---------- legend ----------
$('legend').innerHTML=['X FWD','Y RGT','Z UP','|A|'].map((n,i)=>`<button class="chip${i<3?' on':''}" data-i="${i}" style="${i<3?`background:${COL[i]};border-color:${COL[i]}`:''}">${n}</button>`).join('')+'<span class="lg2" id="trR"></span>';

// ---------- sample store ----------
const CAP=1<<15;                        // ~160 s at 200 Hz
const T=new Float64Array(CAP), D=[0,1,2,3].map(()=>new Float32Array(CAP)), DJ=new Float32Array(CAP);
let head=0,count=0;
const S={range:0,rate:0,peak:0,n:0,drops:0,expect:-1,lastRx:0,tOff:0,lastRaw:-1,
  min:[1/0,1/0,1/0],max:[-1/0,-1/0,-1/0],cur:[0,0,0,0],win:10,show:[1,1,1,0],
  att:[0,0,1],pitch:0,roll:0,p0:+LS.p0||0,r0:+LS.r0||0,clipT:[-1e9,-1e9,-1e9,-1e9],
  // console extras
  fr:0,bytes:0,fT:[0,0,0,0],lastFA:0,t0c:0,minT:[null,null,null],maxT:[null,null,null],pkL:0,pkLT:null,hiG:false,hiGn:0,ff:false,
  lastN:0,lastDt:0,lastIdx:0,mRate:0,mFr:0,mBps:0,jpk:0,txfAt:-1e9,dropAt:-1e9,lastDrops:0};
let ws=null,demo=false,rec=null,lastRec=null;
class Hist{constructor(n){this.n=n;this.a=new Float32Array(n).fill(NaN);this.i=0;}push(v){this.a[this.i]=v;this.i=(this.i+1)%this.n;}get(k){return this.a[(this.i+k)%this.n];}}
const JIT=new Hist(160),QH=new Hist(120),RH=new Hist(120),SDH=[0,1,2,3].map(()=>new Hist(240));
const HEX=[],LOG=[];let logDirty=true,logTotal=0;
const met=()=>S.t0c?(performance.now()-S.t0c)/1000:null;
const p2=n=>String(n).padStart(2,'0');
function hms(s){s=Math.max(0,s);const h=Math.floor(s/3600),m=Math.floor(s/60)%60;return p2(h)+':'+p2(m)+':'+p2(Math.floor(s%60));}
function metStr(s){return s==null?'T- --:--:--.-':'T+'+hms(s)+'.'+Math.floor(s*10%10);}
function logE(lv,msg){LOG.push([metStr(met()),lv,msg]);logTotal++;if(LOG.length>120)LOG.shift();logDirty=true;}

function clearData(){head=count=0;S.tOff=0;S.lastRaw=-1;S.expect=-1;resetMinMax();}
function resetMinMax(){S.min=[1/0,1/0,1/0];S.max=[-1/0,-1/0,-1/0];S.minT=[null,null,null];S.maxT=[null,null,null];S.pkL=0;S.pkLT=null;S.hiGn=0;S.jpk=0;}

function ingest(idx,t0us,dtus,arr,n,range,rate,peak){
  if(S.range&&range!==S.range)logE(1,`RANGE CHG ±${S.range}G -> ±${range}G`);
  S.range=range;S.rate=rate;S.peak=peak/1000;S.lastRx=performance.now();
  if(S.expect>=0&&idx<S.expect){clearData();logE(1,'IDX BACKSTEP - DEVICE RESTART, BUFFER CLR');}   // device restarted
  if(S.expect>=0&&idx>S.expect)S.drops+=idx-S.expect;
  S.expect=idx+n;S.lastIdx=idx;
  const raw=t0us/1e6;
  if(S.lastRaw>=0&&raw<S.lastRaw-1)S.tOff+=4294.967296;  // micros() wrapped
  S.lastRaw=raw;
  const dt=(dtus||1e6/(rate||200))/1e6,now=S.lastRx,ms=met(),lim=range*.97;
  for(let i=0;i<n;i++){
    const t=S.tOff+raw+i*dt,x=arr[i*3]/1000,y=arr[i*3+1]/1000,z=arr[i*3+2]/1000,m=Math.hypot(x,y,z);
    const c=S.cur;DJ[head]=count?Math.hypot(x-c[0],y-c[1],z-c[2])/dt:0;
    T[head]=t;D[0][head]=x;D[1][head]=y;D[2][head]=z;D[3][head]=m;
    head=(head+1)&(CAP-1);if(count<CAP)count++;
    const v=[x,y,z];
    for(let a=0;a<3;a++){if(v[a]<S.min[a]){S.min[a]=v[a];S.minT[a]=ms;}if(v[a]>S.max[a]){S.max[a]=v[a];S.maxT[a]=ms;}}
    if(m>S.pkL){S.pkL=m;S.pkLT=ms;}
    S.cur=[x,y,z,m];S.n++;
    for(let a=0;a<4;a++){const q=a<3?v[a]:m;if(Math.abs(q)>=lim){if(now-S.clipT[a]>1500)logE(2,`CLIP ${AXK[a]==='M'?'|A|':AXK[a]} ${q.toFixed(2)}G @ FS ±${range}G`);S.clipT[a]=now;}}
    if(!S.hiG&&m>HIG){S.hiG=true;S.hiGn++;logE(1,`HI-G EVT #${S.hiGn} |A|=${m.toFixed(2)}G`);}else if(S.hiG&&m<HIG-.4)S.hiG=false;
    if(!S.ff&&m<.3){S.ff=true;logE(1,`LOW-G / FREEFALL |A|=${m.toFixed(2)}G`);}else if(S.ff&&m>.6)S.ff=false;
    if(rec){
      if(rec.t0===null)rec.t0=t;
      rec.rows.push((t-rec.t0).toFixed(4)+','+x.toFixed(3)+','+y.toFixed(3)+','+z.toFixed(3));
      if(rec.rows.length>=400000)stopRec();
    }
  }
}

// ---------- connections: Wi-Fi (page served by the ESP32) or Bluetooth (page opened as a file) ----------
// u8 type=1 | u8 range | u16 rate | u32 index | u32 t0_us | u16 dt_us | u16 n | u16 peak_mg | n x 3 x i16
const SVC='a5c0e1a0-7b1d-4c3a-9b1e-acce1e000001',DCH='a5c0e1a0-7b1d-4c3a-9b1e-acce1e000002',CCH='a5c0e1a0-7b1d-4c3a-9b1e-acce1e000003';
let mode='none',bleDev=null,bleCmd=null,bleUp=false,bleBusy=false;
function onFrame(buf){
  const v=new DataView(buf),now=performance.now();
  S.fr++;S.bytes+=buf.byteLength;
  if(S.lastFA){const d=now-S.lastFA;if(d<3000)JIT.push(d);}S.lastFA=now;
  HEX.push([met(),new Uint8Array(buf,0,Math.min(28,buf.byteLength)).slice(),buf.byteLength]);if(HEX.length>24)HEX.shift();
  if(v.byteLength>=15&&v.getUint8(0)===3&&v.getUint8(1)===0xB1){   // raw airframe status packet
    S.axF=v.getUint8(13);S.axU=v.getUint8(14);S.axAt=now;
    const tf=v.getUint16(7,true);if(S.af&&tf>S.af.txf)S.txfAt=now;
    S.af={rg:v.getUint8(2),bat:v.getUint16(3,true)/1000,rate:v.getUint16(5,true),txf:tf,upt:v.getUint32(9,true),at:now};S.fT[3]++;return;}
  if(v.byteLength>=12&&v.getUint8(0)===2){                 // radio link status (ground station)
    const up=!!v.getUint8(1);if(S.link&&S.link.up!==up)logE(up?0:2,up?'RADIO LINK ACQUIRED':'RADIO LINK LOST - NO SIGNAL FROM AIRFRAME');
    S.link={up,q:v.getUint16(2,true)/10,bat:v.getUint16(4,true)/1000,rx:v.getUint16(6,true),upt:v.getUint32(8,true),at:now};S.fT[2]++;return;}
  if(v.byteLength<18||v.getUint8(0)!==1){S.fT[0]++;return;}
  const n=v.getUint16(14,true);
  if(v.byteLength<18+n*6){S.fT[0]++;return;}
  S.fT[1]++;S.lastN=n;S.lastDt=v.getUint16(12,true);
  ingest(v.getUint32(4,true),v.getUint32(8,true),v.getUint16(12,true),
         new Int16Array(buf,18,n*3),n,v.getUint8(1),v.getUint16(2,true),v.getUint16(16,true));
}
let wsWas=false;
function connectWs(){
  mode='ws';
  ws=new WebSocket(`ws://${location.host}/ws`);
  ws.binaryType='arraybuffer';
  ws.onopen=()=>{if(!S.t0c)S.t0c=performance.now();wsWas=true;logE(0,'WS LINK UP ws://'+location.host+'/ws');};
  ws.onmessage=e=>{if(typeof e.data!=='string')onFrame(e.data);};
  ws.onclose=()=>{ws=null;if(wsWas){wsWas=false;logE(2,'WS LINK DOWN - RETRY 1S');}setTimeout(connectWs,1000);};
  ws.onerror=()=>{try{ws.close();}catch(_){}};
}
async function connectBle(){
  if(!navigator.bluetooth){
    alert('This browser has no Web Bluetooth.\nOpen this file in Chrome or Edge on a PC with Bluetooth turned on.');return;}
  let dev;
  try{dev=await navigator.bluetooth.requestDevice({filters:[{namePrefix:'ACCEL'}],optionalServices:[SVC]});}
  catch(e){return;}                                        // chooser cancelled
  if(bleDev&&bleDev!==dev&&bleDev.gatt.connected)bleDev.gatt.disconnect();
  stopDemo();clearData();S.n=0;S.drops=0;S.lastDrops=0;
  mode='ble';bleDev=dev;S.t0c=performance.now();logE(0,'BLE DEVICE SEL '+(dev.name||'?'));
  dev.addEventListener('gattserverdisconnected',()=>{if(bleDev===dev){bleUp=false;bleCmd=null;logE(2,'BLE GATT DISCONNECTED - RETRY');setTimeout(bleAttach,800);}});
  bleAttach();
}
async function bleAttach(){
  if(mode!=='ble'||!bleDev||bleBusy||bleDev.gatt.connected&&bleUp)return;
  bleBusy=true;
  try{
    const srv=await bleDev.gatt.connect(),s=await srv.getPrimaryService(SVC);
    const d=await s.getCharacteristic(DCH);bleCmd=await s.getCharacteristic(CCH);
    d.addEventListener('characteristicvaluechanged',e=>{
      const dv=e.target.value;onFrame(dv.buffer.slice(dv.byteOffset,dv.byteOffset+dv.byteLength));});
    await d.startNotifications();
    bleUp=true;S.expect=-1;logE(0,'BLE GATT UP - NOTIFY ACTIVE');
  }catch(e){bleUp=false;setTimeout(bleAttach,2000);}
  bleBusy=false;
}
function send(c){
  logE(0,'CMD> '+c);
  if(mode==='demo')return demoCmd(c);
  if(mode==='ble'){if(bleCmd)bleCmd.writeValue(new TextEncoder().encode(c)).catch(()=>{});return;}
  if(ws&&ws.readyState===1)ws.send(c);
}

// ---------- demo mode (Demo button, or ?demo) ----------
let dRange=8,dPeak=0,demoTimer=0;
function demoCmd(c){
  if(c==='reset')dPeak=0;else if(c.startsWith('range:'))dRange=+c.slice(6);
  else if(c.startsWith('axes:')){const[f,u]=c.slice(5).split(',');S.axF=AXN.indexOf(f);S.axU=AXN.indexOf(u);S.axAt=performance.now();}
}
function stopDemo(){if(demoTimer){clearInterval(demoTimer);demoTimer=0;}demo=false;}
function startDemo(){
  if(bleDev&&bleDev.gatt.connected)bleDev.gatt.disconnect();
  bleDev=null;bleUp=false;clearData();S.n=0;S.drops=0;S.lastDrops=0;
  stopDemo();
  mode='demo';demo=true;let idx=0,t=0;const rate=200;
  S.t0c=performance.now();logE(0,'DEMO SIM START 200HZ · 8 SMP/FRM');
  demoTimer=setInterval(()=>{
    const n=8,arr=new Int16Array(n*3);
    for(let i=0;i<n;i++){
      const tt=t+i/rate,p=.35*Math.sin(tt*.6),r=.55*Math.sin(tt*.37+1);
      const vib=.025*Math.sin(tt*90)+(Math.random()-.5)*.02;
      const ph=tt%8,kick=ph<.25?3.2*Math.sin(ph/.25*Math.PI):0;
      const g=[Math.sin(p)+vib+kick*.3,-Math.cos(p)*Math.sin(r)+vib,Math.cos(p)*Math.cos(r)+vib+kick];
      for(let a=0;a<3;a++)arr[i*3+a]=Math.max(-dRange,Math.min(dRange,g[a]))*1000;
      dPeak=Math.max(dPeak,Math.hypot(arr[i*3],arr[i*3+1],arr[i*3+2]));
    }
    if(S.axF===undefined){S.axF=1;S.axU=4;}S.axAt=performance.now();   // demo pretends to be an airframe
    const b=new ArrayBuffer(18+n*6),dv=new DataView(b);        // build a real type-1 frame so the console sees it too
    dv.setUint8(0,1);dv.setUint8(1,dRange);dv.setUint16(2,rate,true);dv.setUint32(4,idx,true);dv.setUint32(8,Math.round(t*1e6)>>>0,true);
    dv.setUint16(12,5000,true);dv.setUint16(14,n,true);dv.setUint16(16,Math.min(65535,Math.round(dPeak)),true);
    new Int16Array(b,18,n*3).set(arr);
    onFrame(b);
    idx+=n;t+=n/rate;
  },40);
}

// ---------- canvas helpers (sizes cached by ResizeObserver: no layout reads per frame) ----------
const CS=new Map();
const RO=window.ResizeObserver?new ResizeObserver(es=>{for(const e of es)CS.set(e.target,[e.contentRect.width,e.contentRect.height]);}):null;
function csize(c){let s=CS.get(c);if(!s||!RO){const r=c.getBoundingClientRect();s=[r.width,r.height];CS.set(c,s);if(RO&&!c._ro){c._ro=1;RO.observe(c);}}return s;}
function fit(c){
  const s=csize(c),d=devicePixelRatio||1,w=Math.round(s[0]*d),h=Math.round(s[1]*d);
  if(w<4||h<4)return[null,0,0];
  if(c.width!==w||c.height!==h){c.width=w;c.height=h;}
  const g=c.getContext('2d');g.setTransform(d,0,0,d,0,0);g.clearRect(0,0,s[0],s[1]);return[g,s[0],s[1]];
}
function niceStep(span,target){const raw=span/target,p=10**Math.floor(Math.log10(raw)),n=raw/p;return(n<1.5?1:n<3?2:n<7?5:10)*p;}
function noSig(g,w,h,t){
  const blink=(performance.now()/600|0)%2;
  g.font='10px '+MONO;g.textAlign='center';g.textBaseline='middle';
  g.strokeStyle=G3;g.setLineDash([3,3]);g.strokeRect(w/2-62,h/2-9,124,18);g.setLineDash([]);
  g.fillStyle=blink?AMB:'#6a4700';g.fillText(t||(mode==='none'?'NO SIGNAL':'AWAITING TLM'),w/2,h/2+1);
}
function box(g,x,y,w,h){
  g.strokeStyle=G3;g.lineWidth=1;g.strokeRect(Math.round(x)+.5,Math.round(y)+.5,Math.round(w),Math.round(h));
  g.strokeStyle=G2;g.beginPath();                              // crude corner ticks
  for(let i=0;i<=10;i++){const xx=Math.round(x+w*i/10)+.5;g.moveTo(xx,y+h);g.lineTo(xx,y+h+(i%5?2:4));}
  for(let i=0;i<=8;i++){const yy=Math.round(y+h*i/8)+.5;g.moveTo(x,yy);g.lineTo(x-(i%4?2:4),yy);}
  g.stroke();
}
// polyline with min/max decimation when there are more samples than pixels
function plot(g,A,first,n,xf,yf,lim){
  g.beginPath();
  if(n<=lim){for(let i=0;i<n;i++){const j=(first+i)&(CAP-1),x=xf(j,i),y=yf(A[j]);i?g.lineTo(x,y):g.moveTo(x,y);}}
  else{let cx=-1e9,mn=0,mx=0,st=false;
    for(let i=0;i<n;i++){const j=(first+i)&(CAP-1),x=Math.round(xf(j,i)),v=A[j];
      if(x!==cx){if(cx>-1e9){if(st)g.lineTo(cx,yf(mn));else{g.moveTo(cx,yf(mn));st=true;}g.lineTo(cx,yf(mx));}cx=x;mn=mx=v;}
      else{if(v<mn)mn=v;if(v>mx)mx=v;}}
    if(st){g.lineTo(cx,yf(mn));g.lineTo(cx,yf(mx));}}
  g.stroke();
}
const lastN=nb=>{const n=Math.min(count,nb);return[(head-n+CAP)&(CAP-1),n];};
let VW=null;
function visWin(){
  if(!count)return null;
  const newest=(head-1+CAP)&(CAP-1),tEnd=T[newest],tStart=tEnd-S.win;
  let k=0;while(k<count-1&&T[(newest-k-1+CAP)&(CAP-1)]>=tStart)k++;
  return{first:(newest-k+CAP)&(CAP-1),n:k+1,tStart};
}

// ---------- main traces (TLM-01 / TLM-02) ----------
function drawTrace(c,ser,mag){
  const[g,w,h]=fit(c);if(!g)return;
  const L=38,R=6,Tp=12,B=14,pw=w-L-R,ph=h-Tp-B;
  g.font='9px '+MONO;box(g,L,Tp,pw,ph);
  if(!VW){noSig(g,w,h);return;}
  const{first,n,tStart}=VW;
  let lo=1/0,hi=-1/0;
  for(const s of ser){if(!S.show[s]&&!mag)continue;const A=D[s];
    for(let i=0;i<n;i++){const v=A[(first+i)&(CAP-1)];if(v<lo)lo=v;if(v>hi)hi=v;}}
  if(!isFinite(lo)){lo=-1;hi=1;}
  if(mag){lo=0;hi=Math.max(1.5,hi*1.1);}
  else{if(hi-lo<.5){const m=(hi+lo)/2;lo=m-.25;hi=m+.25;}const pad=(hi-lo)*.08;lo-=pad;hi+=pad;}
  const step=niceStep(hi-lo,ph>120?6:4);
  const Y=v=>Tp+ph-(v-lo)/(hi-lo)*ph,X=t=>L+(t-tStart)/S.win*pw;
  g.lineWidth=1;g.textAlign='right';g.textBaseline='middle';
  for(let v=Math.ceil(lo/step)*step;v<=hi+1e-9;v+=step){
    const y=Math.round(Y(v))+.5,zero=Math.abs(v)<1e-9;
    g.strokeStyle=zero?G2:GRID;g.setLineDash(zero?[]:[2,3]);g.beginPath();g.moveTo(L,y);g.lineTo(w-R,y);g.stroke();
    g.fillStyle=DIM;g.fillText((zero?0:v).toFixed(step<.1?2:1),L-5,y);
  }
  g.setLineDash([]);
  const ts=S.win<=5?1:S.win<=10?2:5;g.textAlign='center';g.textBaseline='top';
  for(let s=0;s<=S.win;s+=ts){
    const x=Math.round(L+pw-s/S.win*pw)+.5;
    g.strokeStyle=GRID;g.beginPath();g.moveTo(x,Tp);g.lineTo(x,Tp+ph);g.stroke();
    g.fillStyle=DIM;g.fillText(s?'-'+s+'S':'T0',Math.min(x,w-R-10),Tp+ph+3);
  }
  g.save();g.beginPath();g.rect(L,Tp,pw,ph);g.clip();
  g.setLineDash([4,4]);g.strokeStyle='rgba(255,59,48,.6)';
  for(const r of mag?[S.range]:[S.range,-S.range])if(r>lo&&r<hi){const y=Math.round(Y(r))+.5;g.beginPath();g.moveTo(L,y);g.lineTo(w-R,y);g.stroke();}
  if(mag){g.strokeStyle='rgba(255,176,0,.5)';for(const r of[1,HIG]){const y=Math.round(Y(r))+.5;g.beginPath();g.moveTo(L,y);g.lineTo(w-R,y);g.stroke();}}
  g.setLineDash([]);g.lineWidth=1.3;g.lineJoin='round';
  for(const s of ser){if(!S.show[s]&&!mag)continue;g.strokeStyle=COL[s];plot(g,D[s],first,n,j=>X(T[j]),Y,pw*2);}
  g.restore();
  // readout strip
  g.textAlign='left';g.textBaseline='top';g.font='9px '+MONO;let x=L+2;
  for(const s of ser){if(!S.show[s]&&!mag)continue;const t=(s<3?AXK[s]:'|A|')+(S.cur[s]>=0?' +':' ')+S.cur[s].toFixed(3);g.fillStyle=COL[s];g.fillText(t,x,1);x+=g.measureText(t).width+10;}
  if(mag){g.fillStyle=AMB;g.fillText('PK '+S.pkL.toFixed(2)+'  1G/HI-G REF',x,1);}
  else{g.fillStyle=DIM;g.textAlign='right';g.fillText('WIN '+S.win+'S N='+n,w-R,1);}
}

// ---------- attitude ----------
function computeAtt(){
  const rad=Math.PI/180,[x,y,z]=S.att;
  // body axes: X forward, Y right, Z up. Nose up = +pitch, right wing down = +roll.
  const rawP=Math.atan2(x,Math.hypot(y,z))/rad,rawR=Math.atan2(-y,z)/rad;
  let pitch=rawP-S.p0,roll=rawR-S.r0;roll=((roll+540)%360)-180;
  S.rawP=rawP;S.rawR=rawR;S.pitch=pitch;S.roll=roll;
}
function drawAtt(){
  const[g,w,h]=fit($('att'));if(!g)return;
  const r=Math.min(w,h)/2-4,cx=w/2,cy=h/2,rad=Math.PI/180,pitch=S.pitch,roll=S.roll;
  if(r<20)return;
  const ppd=r/40,off=Math.max(-2*r,Math.min(2*r,pitch*ppd));
  g.save();g.beginPath();g.arc(cx,cy,r,0,7);g.clip();g.translate(cx,cy);g.rotate(-roll*rad);
  g.fillStyle='#062844';g.fillRect(-2*r,-3*r+off,4*r,3*r);
  g.fillStyle='#2a1806';g.fillRect(-2*r,off,4*r,3*r);
  g.strokeStyle='#fff';g.lineWidth=1.5;g.beginPath();g.moveTo(-2*r,off);g.lineTo(2*r,off);g.stroke();
  g.lineWidth=1;g.strokeStyle=g.fillStyle=GR;g.font='9px '+MONO;g.textBaseline='middle';
  for(let p=-60;p<=60;p+=5){if(!p)continue;const yy=off-p*ppd;if(Math.abs(yy)>r*.85)continue;
    const half=(p%20===0?.26:p%10===0?.16:.07)*r;g.beginPath();g.moveTo(-half,yy);g.lineTo(half,yy);g.stroke();
    if(p%20===0){g.textAlign='left';g.fillText(Math.abs(p),half+4,yy);g.textAlign='right';g.fillText(Math.abs(p),-half-4,yy);}}
  g.restore();
  g.save();g.translate(cx,cy);g.strokeStyle=GR;g.lineWidth=1.3;
  for(const a of[-60,-45,-30,-20,-10,0,10,20,30,45,60]){const an=(a-90)*rad,l=a%30===0?10:6;
    g.beginPath();g.moveTo(Math.cos(an)*(r-2),Math.sin(an)*(r-2));g.lineTo(Math.cos(an)*(r-2-l),Math.sin(an)*(r-2-l));g.stroke();}
  g.rotate(-roll*rad);g.fillStyle=AMB;g.beginPath();g.moveTo(0,-r+14);g.lineTo(-6,-r+24);g.lineTo(6,-r+24);g.closePath();g.fill();
  g.restore();
  g.save();g.translate(cx,cy);g.strokeStyle=AMB;g.lineWidth=3;g.lineCap='square';
  g.beginPath();g.moveTo(-r*.55,0);g.lineTo(-r*.2,0);g.lineTo(-r*.1,r*.09);g.moveTo(r*.55,0);g.lineTo(r*.2,0);g.lineTo(r*.1,r*.09);g.stroke();
  g.fillStyle=AMB;g.fillRect(-3,-3,6,6);g.restore();
  g.strokeStyle=G2;g.lineWidth=2;g.beginPath();g.arc(cx,cy,r,0,7);g.stroke();
  g.font='9px '+MONO;g.fillStyle=DIM;g.textAlign='left';g.textBaseline='top';
  g.fillText('ADI-A',2,2);g.fillText(S.p0||S.r0?'LVL':'RAW',2,12);
  g.textAlign='right';g.fillText('P '+(S.n?sg(pitch,1):'---'),w-2,2);g.fillText('R '+(S.n?sg(roll,1):'---'),w-2,12);
  if(!S.n)noSig(g,w,h);
}

// ---------- G-meter ----------
function drawGM(){
  const[g,w,h]=fit($('gmc'));if(!g)return;
  const rg=S.range||8,cx=w/2,cy=h*.58,r=Math.min(w/2-8,h*.52);if(r<20)return;
  const a0=.75*Math.PI,sw=1.5*Math.PI,ang=v=>a0+Math.max(0,Math.min(1,v/rg))*sw;
  g.lineWidth=6;g.strokeStyle='#0e1216';g.beginPath();g.arc(cx,cy,r-4,a0,a0+sw);g.stroke();
  g.strokeStyle='rgba(255,176,0,.55)';g.beginPath();g.arc(cx,cy,r-4,ang(HIG),ang(rg*.8));g.stroke();
  g.strokeStyle='rgba(255,59,48,.8)';g.beginPath();g.arc(cx,cy,r-4,ang(rg*.8),a0+sw);g.stroke();
  const st=niceStep(rg,8);g.lineWidth=1;g.strokeStyle=GR;g.fillStyle=DIM;g.font='9px '+MONO;g.textAlign='center';g.textBaseline='middle';
  for(let v=0;v<=rg+1e-9;v+=st/2){const a=ang(v),maj=Math.abs(v/st-Math.round(v/st))<1e-6,l=maj?9:4;
    g.beginPath();g.moveTo(cx+Math.cos(a)*(r-8),cy+Math.sin(a)*(r-8));g.lineTo(cx+Math.cos(a)*(r-8-l),cy+Math.sin(a)*(r-8-l));g.stroke();
    if(maj&&r>45)g.fillText(+v.toFixed(1),cx+Math.cos(a)*(r-25),cy+Math.sin(a)*(r-25));}
  const ndl=(v,c,len,wd)=>{const a=ang(v);g.strokeStyle=c;g.lineWidth=wd;g.beginPath();g.moveTo(cx-Math.cos(a)*6,cy-Math.sin(a)*6);g.lineTo(cx+Math.cos(a)*len,cy+Math.sin(a)*len);g.stroke();};
  if(S.n){
    ndl(S.peak,'rgba(255,59,48,.7)',r-6,1);
    ndl(S.pkL,AMB,r-10,2);
    ndl(S.cur[3],GR,r-12,2.5);
  }
  g.fillStyle=G2;g.fillRect(cx-3,cy-3,6,6);
  g.textAlign='center';g.fillStyle=S.n?(S.cur[3]>HIG?AMB:GR):'#6a4700';g.font='bold 15px '+MONO;
  g.fillText(S.n?S.cur[3].toFixed(2)+'G':'-.--G',cx,cy+r*.42);
  g.font='9px '+MONO;g.fillStyle=DIM;g.fillText('PK '+(S.n?S.pkL.toFixed(2):'-.--')+' DEV '+(S.n?S.peak.toFixed(2):'-.--'),cx,cy+r*.42+15);
  g.textAlign='left';g.textBaseline='top';g.fillText('FS ±'+rg+'G',3,2);g.textAlign='right';g.fillStyle=S.hiG?AMB:DIM;g.fillText(S.hiG?'HI-G':'NOM',w-3,2);
}

// ---------- link quality / rate panel ----------
function drawLnk(){
  const[g,w,h]=fit($('lnkc'));if(!g)return;
  const L=26,Tp=4,B=4,pw=w-L-4,ph=h-Tp-B;box(g,L,Tp,pw,ph);
  g.font='9px '+MONO;g.fillStyle=DIM;g.textAlign='right';g.textBaseline='middle';
  g.fillText('100',L-3,Tp+3);g.fillText('0',L-3,Tp+ph-3);
  const n=QH.n,bw=pw/n;let any=false;
  for(let k=0;k<n;k++){const q=QH.get(k);if(isNaN(q))continue;any=true;
    g.fillStyle=q>80?G2:q>40?AMB:RED;const bh=q/100*ph;g.fillRect(L+k*bw,Tp+ph-bh,Math.max(1,bw-1),bh);}
  let mx=1;for(let k=0;k<RH.n;k++){const v=RH.get(k);if(v>mx)mx=v;}
  g.strokeStyle='#4fd8ff';g.lineWidth=1;g.beginPath();let st=false;
  for(let k=0;k<RH.n;k++){const v=RH.get(k);if(isNaN(v))continue;const x=L+k*bw+bw/2,y=Tp+ph-v/(mx*1.15)*ph;st?g.lineTo(x,y):g.moveTo(x,y);st=true;}
  g.stroke();
  g.textAlign='left';g.textBaseline='top';g.fillStyle='#4fd8ff';g.fillText('SPS '+S.mRate.toFixed(0)+' / '+(mx*1.15).toFixed(0),L+3,Tp+2);
  if(!any&&!S.n)noSig(g,w,h);
  else if(!any){g.fillStyle=DIM;g.textAlign='right';g.fillText('QUAL N/A (NO RADIO PKT)',w-6,Tp+2);}
}

// ---------- right-side canvases ----------
function drawSpark(){
  const[g,w,h]=fit($('spk'));if(!g)return;
  if(!count){noSig(g,w,h);return;}
  const nb=Math.round((S.rate||200)*5),[first,n]=lastN(nb),rh=h/4,L=74;
  g.font='9px '+MONO;g.textBaseline='middle';
  for(let s=0;s<4;s++){
    const y0=s*rh,A=D[s];let lo=1/0,hi=-1/0;
    for(let i=0;i<n;i++){const v=A[(first+i)&(CAP-1)];if(v<lo)lo=v;if(v>hi)hi=v;}
    if(hi-lo<.05){const m=(hi+lo)/2;lo=m-.025;hi=m+.025;}
    g.strokeStyle=GRID;g.strokeRect(L+.5,y0+1.5,w-L-1,rh-3);
    g.fillStyle=COL[s];g.textAlign='left';g.fillText((s<3?AXK[s]:'|A|')+' '+sg(S.cur[s],3),2,y0+rh/2-4);
    g.fillStyle=DIM;g.fillText(lo.toFixed(2)+'/'+hi.toFixed(2),2,y0+rh/2+6);
    g.strokeStyle=COL[s];g.lineWidth=1;
    plot(g,A,first,n,(j,i)=>L+1+i/(nb-1)*(w-L-2),v=>y0+rh-3-(v-lo)/(hi-lo)*(rh-6),(w-L)*2);
  }
}
function drawHist(){
  const[g,w,h]=fit($('hst'));if(!g)return;
  if(!VW){noSig(g,w,h);return;}
  const NB=40,top=Math.max(2,Math.ceil(S.pkL||2)),bins=new Uint32Array(NB),{first,n}=VW,A=D[3];
  for(let i=0;i<n;i++){const b=Math.min(NB-1,Math.floor(A[(first+i)&(CAP-1)]/top*NB));bins[b]++;}
  let mx=1;for(const b of bins)if(b>mx)mx=b;
  const B=11,ph=h-B-2,bw=(w-2)/NB;
  for(let i=0;i<NB;i++){const bh=Math.sqrt(bins[i]/mx)*ph;g.fillStyle=i/NB*top>HIG?AMB:G2;g.fillRect(1+i*bw,ph-bh+1,Math.max(1,bw-1),bh);}
  g.strokeStyle=RED;g.setLineDash([2,2]);const x1=1+1/top*(w-2);g.beginPath();g.moveTo(x1+.5,0);g.lineTo(x1+.5,ph);g.stroke();g.setLineDash([]);
  g.fillStyle=DIM;g.font='9px '+MONO;g.textBaseline='top';g.textAlign='left';g.fillText('0',1,ph+2);g.textAlign='center';g.fillText('1G',x1,ph+2);
  g.textAlign='right';g.fillText(top+'G',w-1,ph+2);g.fillText('SQRT CNT',w-1,1);
  st('hiN','N='+n);
}
// 128-point DFT (Hann), 32 display bins
const NF=128,HANN=new Float32Array(NF),CO=new Float32Array(NF),SI=new Float32Array(NF);
for(let i=0;i<NF;i++){HANN[i]=.5-.5*Math.cos(2*Math.PI*i/(NF-1));CO[i]=Math.cos(2*Math.PI*i/NF);SI[i]=Math.sin(2*Math.PI*i/NF);}
const SPEC=[0,1,2,3].map(()=>new Float32Array(32)),WF=[];const BUFF=new Float32Array(NF);
function computeSpec(){
  if(count<NF)return false;
  const[first]=lastN(NF);
  for(let a=0;a<4;a++){
    let mean=0;for(let i=0;i<NF;i++){const v=D[a][(first+i)&(CAP-1)];BUFF[i]=v;mean+=v;}mean/=NF;
    for(let i=0;i<NF;i++)BUFF[i]=(BUFF[i]-mean)*HANN[i];
    const out=SPEC[a];out.fill(-120);
    for(let k=1;k<=64;k++){let re=0,im=0;for(let i=0;i<NF;i++){const q=(i*k)&(NF-1);re+=BUFF[i]*CO[q];im-=BUFF[i]*SI[q];}
      const db=20*Math.log10(4*Math.hypot(re,im)/NF+1e-7),b=Math.min(31,(k-1)>>1);if(db>out[b])out[b]=db;}
  }
  WF.push(SPEC[3].slice());if(WF.length>90)WF.shift();
  return true;
}
function drawSpec(){
  const[g,w,h]=fit($('spc'));if(!g)return;
  if(count<NF){noSig(g,w,h);return;}
  const rh=(h-10)/3,bw=(w-14)/32;g.font='9px '+MONO;g.textBaseline='middle';
  for(let a=0;a<3;a++){const y0=a*rh;g.fillStyle=COL[a];g.textAlign='left';g.fillText(AXK[a],1,y0+rh/2);
    g.strokeStyle=GRID;g.strokeRect(12.5,y0+.5,w-13,rh-1);
    for(let b=0;b<32;b++){const t=Math.max(0,Math.min(1,(SPEC[a][b]+80)/80)),bh=t*(rh-2);g.fillRect(13+b*bw,y0+rh-1-bh,Math.max(1,bw-1),bh);}}
  g.fillStyle=DIM;g.textBaseline='top';const fs=(S.rate||200)/2;
  g.textAlign='left';g.fillText('0',13,h-9);g.textAlign='center';g.fillText((fs/2).toFixed(0),13+(w-14)/2,h-9);g.textAlign='right';g.fillText(fs.toFixed(0)+'HZ',w-1,h-9);
}
const CMAP=[];{const stops=[[0,[0,0,0]],[.3,[4,40,14]],[.55,[30,170,70]],[.78,[212,255,58]],[1,[255,246,200]]];
  for(let i=0;i<64;i++){const t=i/63;let k=0;while(k<stops.length-2&&t>stops[k+1][0])k++;const[a,ca]=stops[k],[b,cb]=stops[k+1],f=(t-a)/(b-a);
    CMAP.push('rgb('+ca.map((c,j)=>Math.round(c+(cb[j]-c)*f)).join(',')+')');}}
function drawWF(){
  const[g,w,h]=fit($('wfc'));if(!g)return;
  if(!WF.length){noSig(g,w,h);return;}
  const L=0,B=10,ph=h-B,rh=ph/90,bw=w/32;
  for(let r=0;r<WF.length;r++){const row=WF[WF.length-1-r],y=r*rh;
    for(let b=0;b<32;b++){const t=Math.max(0,Math.min(1,(row[b]+80)/80));g.fillStyle=CMAP[Math.round(t*63)];g.fillRect(L+b*bw,y,bw+.5,rh+.5);}}
  g.fillStyle=DIM;g.font='9px '+MONO;g.textBaseline='top';const fs=(S.rate||200)/2;
  g.textAlign='left';g.fillText('0HZ  NOW^',1,ph+1);g.textAlign='right';g.fillText(fs.toFixed(0)+'HZ  -18S',w-1,ph+1);
}
function drawJerk(){
  const[g,w,h]=fit($('jrk'));if(!g)return;
  if(!count){noSig(g,w,h);return;}
  const nb=Math.round((S.rate||200)*5),[first,n]=lastN(nb);let hi=1;
  for(let i=0;i<n;i++){const v=DJ[(first+i)&(CAP-1)];if(v>hi)hi=v;}
  S.jpk=Math.max(S.jpk,hi);
  const L=30,ph=h-2;box(g,L,1,w-L-1,ph-1);
  g.fillStyle=DIM;g.font='9px '+MONO;g.textAlign='right';g.textBaseline='top';g.fillText(hi.toFixed(0),L-3,1);g.textBaseline='bottom';g.fillText('0',L-3,h-1);
  g.strokeStyle='#ff8a3a';g.lineWidth=1;plot(g,DJ,first,n,(j,i)=>L+i/(nb-1)*(w-L-1),v=>ph-v/hi*(ph-3),(w-L)*2);
  g.textAlign='left';g.textBaseline='top';g.fillStyle='#ff8a3a';g.fillText('NOW '+DJ[(head-1+CAP)&(CAP-1)].toFixed(1)+'  5S PK '+hi.toFixed(1)+'  SESS PK '+S.jpk.toFixed(0),L+3,2);
}
function drawHistLines(c,HS,cols,label,fmt){
  const[g,w,h]=fit(c);if(!g)return false;
  let hi=0;for(const H of HS)for(let k=0;k<H.n;k++){const v=H.get(k);if(v>hi)hi=v;}
  const L=30,ph=h-2;box(g,L,1,w-L-1,ph-1);
  if(!(hi>0)){noSig(g,w,h);return false;}
  hi*=1.15;g.fillStyle=DIM;g.font='9px '+MONO;g.textAlign='right';g.textBaseline='top';g.fillText(fmt(hi),L-3,1);g.textBaseline='bottom';g.fillText('0',L-3,h-1);
  HS.forEach((H,s)=>{g.strokeStyle=cols[s];g.lineWidth=1;g.beginPath();let st=false;
    for(let k=0;k<H.n;k++){const v=H.get(k);if(isNaN(v))continue;const x=L+k/(H.n-1)*(w-L-1),y=ph-v/hi*(ph-3);st?g.lineTo(x,y):g.moveTo(x,y);st=true;}g.stroke();});
  g.textAlign='left';g.textBaseline='top';g.fillStyle=DIM;g.fillText(label,L+3,2);
  return[g,w,h,hi,L,ph];
}
function drawSD(){
  const r=drawHistLines($('sdc'),SDH,COL,'SD X/Y/Z/|A| (G)',v=>v.toFixed(3));
  if(r){const[g,w]=r;g.textAlign='right';g.fillStyle=AMB;g.fillText('|A| '+(SDH[3].get(SDH[3].n-1)||0).toFixed(3),w-3,2);}
}
function drawJit(){
  const[g,w,h]=fit($('jit'));if(!g)return;
  const L=30,ph=h-2;box(g,L,1,w-L-1,ph-1);
  let hi=0,sum=0,sq=0,c=0;for(let k=0;k<JIT.n;k++){const v=JIT.get(k);if(isNaN(v))continue;if(v>hi)hi=v;sum+=v;sq+=v*v;c++;}
  if(!c){noSig(g,w,h);return;}
  const exp=S.rate&&S.lastN?S.lastN/S.rate*1000:0,top=Math.max(hi,exp*2,10)*1.1,bw=(w-L-1)/JIT.n;
  for(let k=0;k<JIT.n;k++){const v=JIT.get(k);if(isNaN(v))continue;const bh=v/top*(ph-3);g.fillStyle=exp&&v>exp*1.8?RED:exp&&v>exp*1.3?AMB:G2;g.fillRect(L+k*bw,ph-bh,Math.max(1,bw-.5),bh);}
  if(exp){const y=Math.round(ph-exp/top*(ph-3))+.5;g.strokeStyle=AMB;g.setLineDash([3,2]);g.beginPath();g.moveTo(L,y);g.lineTo(w,y);g.stroke();g.setLineDash([]);}
  const m=sum/c,sd=Math.sqrt(Math.max(0,sq/c-m*m));
  g.fillStyle=DIM;g.font='9px '+MONO;g.textAlign='right';g.textBaseline='top';g.fillText(top.toFixed(0),L-3,1);g.textBaseline='bottom';g.fillText('0',L-3,h-1);
  g.textAlign='left';g.textBaseline='top';g.fillStyle=GR;g.fillText(`MU ${m.toFixed(1)} SD ${sd.toFixed(1)} MAX ${hi.toFixed(0)} EXP ${exp?exp.toFixed(0):'--'}MS`,L+3,2);
}

// ---------- text ----------
const sg=(v,d=3)=>(v>=0?'+':'−')+Math.abs(v).toFixed(d);
const EL={};
function st(id,v){const e=EL[id]||(EL[id]=$(id));if(e&&e._v!==v){e._v=v;e.textContent=v;}}
function scl(e,c){if(e._c!==c){e._c=c;e.className=c;}}
function setPill(cls,txt){const p=$('pill');if(p._c!==cls)p.className='pill '+(p._c=cls);if(p.lastChild.textContent!==txt)p.lastChild.textContent=txt;}
function fmtT(s){const m=Math.floor(s/60);return String(m).padStart(2,'0')+':'+(s%60).toFixed(1).padStart(4,'0');}
const tP=s=>s==null?'--':'T+'+hms(s);
// build static tables
$('busT').innerHTML=[0,1,2,3].map(a=>`<tr style="color:${COL[a]}"><td class="k" style="color:${COL[a]}">${a<3?AXK[a]+['·FWD','·RGT','·UP'][a]:'|A|'}</td>${[0,1,2,3,4,5,6].map(k=>`<td id="c${a}${k}">----</td>`).join('')}<td><div class="bm${a<3?'':' u'}"><i id="bb${a}"></i></div></td><td><span class="lmp" id="cl${a}">CLP</span></td></tr>`).join('');
const KVF=[['fSm','SAMPLES'],['fFr','FRAMES RX'],['fT1','T1 DATA'],['fT2','T2 LINK'],['fT3','T3 AFRM'],['fT0','BAD/UNK'],['fBy','BYTES RX'],['fSp','SPS MEAS'],['fFs','FRM/S'],['fBs','BYTES/S'],['fDr','DROPPED'],['fDp','DROP %'],['fNx','NEXT IDX'],['fAg','FRM AGE'],['fRf','RENDER FPS'],['fBf','BUF FILL']];
const KVL=[['lMd','MODE'],['lTr','TRANSPORT'],['lUp','RADIO'],['lQ','QUALITY'],['lRx','GND RX HZ'],['lGu','GND UPTIME'],['lBv','AFRM BATT'],['lBp','BATT EST'],['lAr','AFRM RATE'],['lAg','AFRM RANGE'],['lTf','TX FAIL'],['lAu','AFRM UPTM'],['lPa','LNK PKT AGE'],['lSa','STAT PKT AGE']];
const KVT=[['tUt','UTC'],['tLc','LOCAL'],['tDt','DATE'],['tPg','PAGE UP'],['tDv','DEV T(S)'],['tLr','LAST RX'],['tRc','REC'],['tSq','SEQ']];
const KVM=[['mF','FWD (SNS)'],['mU','UP (SNS)'],['mR','RGT (SNS)'],['mMx','BODY X ='],['mMy','BODY Y ='],['mMz','BODY Z ='],['mP','PITCH'],['mRo','ROLL'],['mRp','RAW P'],['mRr','RAW R'],['mOp','OFS P'],['mOr','OFS R'],['mTl','TILT'],['mSt','CFG STATE']];
const kvHtml=L=>L.map(([id,l])=>`<span>${l}</span><b id="${id}">----</b>`).join('');
$('kvF').innerHTML=kvHtml(KVF);$('kvL').innerHTML=kvHtml(KVL);$('kvT').innerHTML=kvHtml(KVT);$('kvM').innerHTML=kvHtml(KVM);
const PKR=[['pkA','|A| PK LCL'],['pkD','|A| PK DEV'],['pkX+','X MAX'],['pkX-','X MIN'],['pkY+','Y MAX'],['pkY-','Y MIN'],['pkZ+','Z MAX'],['pkZ-','Z MIN'],['pkH','HI-G EVTS'],['pkJ','JERK PK']];
$('pkT').innerHTML='<tr><th>CH</th><th>VAL</th><th>T+</th></tr>'+PKR.map(([id,l])=>`<tr><td style="color:var(--dim)">${l}</td><td id="${id}v">----</td><td id="${id}t" style="color:var(--dim)">--</td></tr>`).join('');
const LAMPS=[['lk','DATA LINK'],['ws','WS/WIFI'],['bt','BLE GATT'],['dm','DEMO SIM'],['rc','DAQ REC'],['cx','CLIP X'],['cy','CLIP Y'],['cz','CLIP Z'],['hg','HI-G'],['ff','LOW-G/FF'],['dr','PKT DROP'],['sl','STALE TLM'],['rd','RADIO'],['bl','BATT LO'],['tx','TX FAIL'],['mt','MNT CFG'],['lv','ATT LVL'],['cm','CMD PATH'],['fd','FDIR NOM'],['jt','JITTER']];
$('lamps').innerHTML=LAMPS.map(([id,l])=>`<div class="lp" id="L_${id}">${l}</div>`).join('');
const LP={};for(const[id]of LAMPS)LP[id]=$('L_'+id);
const lamp=(id,s)=>scl(LP[id],'lp'+(s?' s'+s:''));

function stats(){
  const n=Math.min(count,Math.max(20,S.rate||200)),[first]=lastN(n),R=[];
  for(let a=0;a<4;a++){let sum=0,sq=0,mn=1/0,mx=-1/0;const A=D[a];
    for(let i=0;i<n;i++){const v=A[(first+i)&(CAP-1)];sum+=v;sq+=v*v;if(v<mn)mn=v;if(v>mx)mx=v;}
    const mean=sum/n;R.push({mean,sd:Math.sqrt(Math.max(0,sq/n-mean*mean)),rms:Math.sqrt(sq/n),pp:mx-mn});}
  return R;
}
const BATLO=3.5;
function updateText(now){
  const fresh=now-S.lastRx<1000;
  const L=S.link&&now-S.link.at<3000?S.link:null,noSigL=L&&!L.up;
  const conn=mode==='demo'||(mode==='ble'?bleUp:mode==='ws'&&ws&&ws.readyState===1);
  if(mode==='demo')setPill('demo','DEMO DATA');
  else if(noSigL&&(mode==='ble'?bleUp:ws&&ws.readyState===1))setPill('warn','NO SIGNAL FROM AIRFRAME');
  else if(mode==='ble')bleUp?(fresh?setPill('live','LIVE · BLUETOOTH'):setPill('warn','NO DATA')):setPill('warn','RECONNECTING…');
  else if(mode==='ws')ws&&ws.readyState===1?(fresh?setPill('live','LIVE · WI-FI'):setPill('warn','NO DATA')):setPill('bad','OFFLINE');
  else setPill('bad','NOT CONNECTED');
  st('bleBtn',mode==='ble'?'Reconnect…':'Connect Bluetooth');
  const rg=S.range||8,M=met();
  // accel bus table
  const ST=S.n?stats():null;
  for(let a=0;a<4;a++){
    if(!S.n)continue;
    const v=S.cur[a],s=ST[a];
    st('c'+a+'0',a<3?sg(v):v.toFixed(3));
    st('c'+a+'1',a<3&&isFinite(S.min[a])?sg(S.min[a],2):'--');
    st('c'+a+'2',a<3?(isFinite(S.max[a])?sg(S.max[a],2):'--'):S.pkL.toFixed(2));
    st('c'+a+'3',sg(s.mean,3));st('c'+a+'4',s.sd.toFixed(4));st('c'+a+'5',s.rms.toFixed(3));st('c'+a+'6',s.pp.toFixed(3));
    const f=a<3?Math.max(-1,Math.min(1,v/rg)):Math.min(1,v/rg),tf='scaleX('+f.toFixed(3)+')',bb=$('bb'+a);
    if(bb._t!==tf){bb._t=tf;bb.style.transform=tf;}
    scl($('cl'+a),'lmp'+(now-S.clipT[a]<1500?' on':''));
  }
  st('bFs',S.range||'--');st('bRate',S.rate||'--');st('bDt',S.lastDt||'--');st('bN',S.lastN||'--');st('bIdx',S.n?S.lastIdx:'--');
  if(S.n){st('bPk',S.peak.toFixed(2));st('bNet',sg(S.cur[3]-1,2));}
  // header
  st('hRate',S.rate||'–');st('hRange',S.range||'–');st('hN',S.n.toLocaleString());st('hDrop',S.drops.toLocaleString());
  $('hLinkWrap').hidden=$('hBatWrap').hidden=!L;
  if(L){st('hLink',L.up?(L.q>100?'DIRECT (NO RADIO)':L.q.toFixed(1)+'%'):'LOST');st('hBat',L.bat?L.bat.toFixed(2)+' V':'N/A');}
  for(const b of $('segRange').children)b.classList.toggle('on',+b.dataset.v===S.range);
  st('aP',S.n?sg(S.pitch,1)+'°':'–');st('aR',S.n?sg(S.roll,1)+'°':'–');
  st('lvlTag',S.p0||S.r0?'LEVELLED':'');
  const tilt=S.n?Math.acos(Math.max(-1,Math.min(1,S.att[2]/(Math.hypot(...S.att)||1))))*180/Math.PI:0;
  st('hudP',S.n?sg(S.pitch,1)+'°':'----');st('hudR',S.n?sg(S.roll,1)+'°':'----');st('hudT',S.n?tilt.toFixed(1)+'°':'----');st('hudG',S.n?S.cur[3].toFixed(2)+'G':'----');
  st('hudM',!S.n?(mode==='none'?'NO SIGNAL':'AWAITING TLM'):fresh?'TRK LOCK':'TLM STALE');
  axUpdate(now);
  const rb=$('rec');rb.classList.toggle('on',!!rec);st('rec',rec?'■ STOP':'● REC');
  st('recInfo',rec?`${fmtT((Date.now()-rec.start)/1000)} · ${rec.rows.length.toLocaleString()} SMP`
    :lastRec?`LAST: ${fmtT(lastRec.dur)} · ${lastRec.rows.length.toLocaleString()} SMP`:'NOT RECORDING');
  // clocks
  const d=new Date(),ms=metStr(M);
  st('tMet',ms);st('bMet',ms);st('tUtc','UTC '+d.toISOString().slice(11,19)+' · DOY '+String(Math.floor((d-Date.UTC(d.getUTCFullYear(),0,0))/864e5)).padStart(3,'0'));
  st('tUt',d.toISOString().slice(11,21));st('tLc',d.toTimeString().slice(0,8));st('tDt',d.toISOString().slice(0,10));st('tPg',hms(now/1000));
  st('tDv',count?T[(head-1+CAP)&(CAP-1)].toFixed(3):'----');st('tLr',S.lastRx?((now-S.lastRx)/1000).toFixed(2)+'S AGO':'NEVER');
  st('tRc',rec?'ACTIVE':lastRec?'HELD':'IDLE');st('tSq',String(S.fr).padStart(7,'0'));
  // frame counters
  st('fSm',S.n.toLocaleString());st('fFr',S.fr.toLocaleString());st('fT1',S.fT[1]);st('fT2',S.fT[2]);st('fT3',S.fT[3]);st('fT0',S.fT[0]);
  st('fBy',S.bytes>1e6?(S.bytes/1e6).toFixed(2)+'M':S.bytes>1e3?(S.bytes/1e3).toFixed(1)+'K':String(S.bytes));
  st('fSp',S.mRate.toFixed(1));st('fFs',S.mFr.toFixed(1));st('fBs',S.mBps.toFixed(0));st('fDr',S.drops.toLocaleString());
  st('fDp',S.n?(S.drops/(S.n+S.drops)*100).toFixed(3):'--');st('fNx',S.expect>=0?S.expect:'--');
  st('fAg',S.lastFA?Math.round(now-S.lastFA)+'MS':'--');st('fRf',rfps.toFixed(0));st('fBf',(count/CAP*100).toFixed(1)+'%');
  // link / power
  const A=S.af&&now-S.af.at<5000?S.af:null,bat=L&&L.bat?L.bat:A&&A.bat?A.bat:0;
  st('lMd',mode.toUpperCase());st('lTr',mode==='ws'?'WS ws://'+location.host:mode==='ble'?'BLE GATT NOTIFY':mode==='demo'?'LOCAL SIM':'NONE');
  st('lUp',L?(L.up?'UP':'LOST'):'N/A');st('lQ',L?(L.q>100?'DIRECT':L.q.toFixed(1)+'%'):'--');st('lRx',L?L.rx:'--');st('lGu',L?hms(L.upt):'--');
  st('lBv',bat?bat.toFixed(3)+'V':'N/A');const bp=bat?Math.max(0,Math.min(1,(bat-3.3)/.9)):0;st('lBp',bat?(bp*100).toFixed(0)+'% 1S':'--');
  const bbt='scaleX('+bp.toFixed(3)+')',bbb=$('batBar');if(bbb._t!==bbt){bbb._t=bbt;bbb.style.transform=bbt;bbb.style.color=bp<.25?RED:bp<.5?AMB:GR;}
  st('lAr',A?A.rate+'HZ':'--');st('lAg',A?'±'+A.rg+'G':'--');st('lTf',A?A.txf:'--');st('lAu',A?hms(A.upt):'--');
  st('lPa',S.link?((now-S.link.at)/1000).toFixed(1)+'S':'NEVER');st('lSa',S.af?((now-S.af.at)/1000).toFixed(1)+'S':'NEVER');
  const lk=$('lnkT'),lt=L?(L.q>100?'LNK DIRECT BLE · NO RADIO':`RF ${L.up?'UP':'LOST'} · Q ${L.q.toFixed(1)}%`)+` · BAT ${L.bat?L.bat.toFixed(2)+'V':'N/A'} · RX ${L.rx}HZ · UP ${hms(L.upt)}`
    :(conn?`NO LINK PKT · ${mode.toUpperCase()} · FRM/S ${S.mFr.toFixed(0)} · SPS ${S.mRate.toFixed(0)}`:'NO LINK TLM · NO SIGNAL');
  if(lk._v!==lt){lk._v=lt;lk.textContent=lt;}
  // peaks table
  const pk=(id,v,t)=>{st(id+'v',v);st(id+'t',t);};
  if(S.n){pk('pkA',S.pkL.toFixed(3),tP(S.pkLT));pk('pkD',S.peak.toFixed(3),'DEV');
    for(let a=0;a<3;a++){pk('pk'+AXK[a]+'+',isFinite(S.max[a])?sg(S.max[a],3):'--',tP(S.maxT[a]));pk('pk'+AXK[a]+'-',isFinite(S.min[a])?sg(S.min[a],3):'--',tP(S.minT[a]));}
    pk('pkH',String(S.hiGn),'>'+HIG+'G');pk('pkJ',S.jpk.toFixed(0),'G/S');}
  // mounting / attitude
  const known=S.axF!==undefined;
  if(known){const F=axVec(S.axF),U=axVec(S.axU),R=cross(F,U),vs=v=>'['+v.map(k=>k>0?'+1':k<0?'-1':' 0').join(' ')+']';
    st('mF',AXN[S.axF]);st('mU',AXN[S.axU]);st('mR',AXN[vecAx(R)]);st('mMx',vs(F));st('mMy',vs(R));st('mMz',vs(U));}
  st('mP',S.n?sg(S.pitch,2)+'°':'--');st('mRo',S.n?sg(S.roll,2)+'°':'--');st('mRp',S.n?sg(S.rawP,2)+'°':'--');st('mRr',S.n?sg(S.rawR,2)+'°':'--');
  st('mOp',sg(S.p0,2)+'°');st('mOr',sg(S.r0,2)+'°');st('mTl',S.n?tilt.toFixed(2)+'°':'--');
  st('mSt',axEdited?'EDITED/PENDING':known&&now-(S.axAt||0)<5000?'SYNC':'NO AFRM STAT');
  // annunciators
  if(S.drops>S.lastDrops){logE(1,`PKT DROP +${S.drops-S.lastDrops} (TOT ${S.drops})`);S.lastDrops=S.drops;S.dropAt=now;}
  const jm=(()=>{let mx=0;for(let k=JIT.n-20;k<JIT.n;k++){const v=JIT.get(k);if(v>mx)mx=v;}return mx;})(),exp=S.rate&&S.lastN?S.lastN/S.rate*1000:0;
  lamp('lk',fresh?1:conn?2:0);lamp('ws',mode==='ws'?(ws&&ws.readyState===1?1:3):0);lamp('bt',mode==='ble'?(bleUp?1:2):0);
  lamp('dm',mode==='demo'?2:0);lamp('rc',rec?3:lastRec?1:0);
  for(let a=0;a<3;a++)lamp(['cx','cy','cz'][a],now-S.clipT[a]<1500?3:0);
  lamp('hg',S.hiG?2:0);lamp('ff',S.ff?2:0);lamp('dr',now-S.dropAt<2000?2:0);
  lamp('sl',conn&&S.n&&!fresh?3:conn&&!S.n?2:0);lamp('rd',L?(L.up?(L.q>100?1:L.q<40?2:1):3):0);
  lamp('bl',bat&&bat<BATLO?3:0);lamp('tx',now-S.txfAt<3000?2:0);
  lamp('mt',known?(axEdited?2:1):0);lamp('lv',S.p0||S.r0?1:0);lamp('cm',mode==='demo'||(mode==='ble'&&bleCmd)||(ws&&ws.readyState===1)?1:0);
  lamp('jt',exp&&jm>exp*2.5?2:0);
  let cau=0,alm=0;for(const id in LP){const c=LP[id]._c||'';if(c.endsWith('s2')&&id!=='dm')cau=1;if(c.endsWith('s3')&&id!=='rc')alm=1;}
  lamp('fd',alm?0:cau?2:1);
  scl($('mCau'),'lp'+(cau?' s2':''));scl($('mAlm'),'lp'+(alm?' s3':''));
  st('trR',S.n?`|A| ${S.cur[3].toFixed(2)}G`:'');
}
let lastSec=0,pN=0,pF=0,pB=0,lastQ=0;
function perSecond(now){
  const dt=(now-lastSec)/1000;if(dt<=0)return;
  S.mRate=Math.max(0,S.n-pN)/dt;S.mFr=Math.max(0,S.fr-pF)/dt;S.mBps=Math.max(0,S.bytes-pB)/dt;pN=S.n;pF=S.fr;pB=S.bytes;
  RH.push(S.mRate);lastSec=now;
}
function renderHex(){
  const lines=[];
  for(let i=HEX.length-1;i>=Math.max(0,HEX.length-11);i--){const[t,b,len]=HEX[i];let hx='';
    for(let k=0;k<b.length;k++)hx+=(b[k]<16?'0':'')+b[k].toString(16).toUpperCase()+(k===3||k===11||k===17?'|':' ');
    lines.push(`<span class="n">${(t==null?'--------':t.toFixed(3).padStart(9,'0'))}</span> T${b[0]} L${String(len).padStart(3,'0')} ${hx}${len>b.length?'…':''}`);}
  $('hex').innerHTML=lines.length?lines.join('\n'):'AWAITING TLM...\n\n-- NO FRAMES RECEIVED --';
}
function renderLog(){
  if(!logDirty)return;logDirty=false;
  const tag=['INFO','WARN','ALRT'];let h='';
  for(let i=LOG.length-1;i>=Math.max(0,LOG.length-14);i--){const[t,lv,m]=LOG[i];h+=`<div class="l${lv}"><i>${t}</i> ${tag[lv]} ${esc(m)}</div>`;}
  $('log').innerHTML=h||'<div class="l0">-- LOG EMPTY · AWAITING TLM --</div>';st('logN',logTotal+' EVT');
}

// ---------- controls ----------
$('legend').onclick=e=>{const b=e.target.closest('.chip');if(!b)return;const i=+b.dataset.i;S.show[i]^=1;b.classList.toggle('on',!!S.show[i]);
  b.style.background=S.show[i]?COL[i]:'';b.style.borderColor=S.show[i]?COL[i]:'';};
$('segRange').onclick=e=>{const b=e.target.closest('button');if(b)send('range:'+b.dataset.v);};
$('segWin').onclick=e=>{const b=e.target.closest('button');if(!b)return;S.win=+b.dataset.v;for(const c of $('segWin').children)c.classList.toggle('on',c===b);};
$('lvl').onclick=()=>{S.p0=S.rawP||0;S.r0=S.rawR||0;lsSet('p0',S.p0);lsSet('r0',S.r0);logE(0,`ATT LEVEL REF SET P${sg(S.p0,1)} R${sg(S.r0,1)}`);};
$('lvlClr').onclick=()=>{S.p0=S.r0=0;lsSet('p0',0);lsSet('r0',0);logE(0,'ATT LEVEL REF CLR');};

// ---------- mounting: which sensor axis points forward / up ----------
// codes 0..5 = +X -X +Y -Y +Z -Z. The airframe converts to body axes (X fwd, Y right, Z up).
const AXN=['+X','-X','+Y','-Y','+Z','-Z'];
const axVec=c=>{const v=[0,0,0];v[c>>1]=c&1?-1:1;return v;};
const vecAx=v=>{let i=0;for(let k=1;k<3;k++)if(Math.abs(v[k])>Math.abs(v[i]))i=k;return i*2+(v[i]<0?1:0);};
const cross=(a,b)=>[a[1]*b[2]-a[2]*b[1],a[2]*b[0]-a[0]*b[2],a[0]*b[1]-a[1]*b[0]];
for(const id of['axF','axU'])$(id).innerHTML=AXN.map((n,i)=>`<option value="${i}">SNS ${n}</option>`).join('');
let axEdited=false;
function axRefresh(){
  const f=+$('axF').value,u=+$('axU').value,ok=(f>>1)!==(u>>1);
  st('axR',ok?'SNS '+AXN[vecAx(cross(axVec(f),axVec(u)))]:'(PICK DIFFERENT AXES)');
  $('axApply').disabled=!ok||(f===S.axF&&u===S.axU);
}
['axF','axU'].forEach(id=>$(id).onchange=()=>{axEdited=true;axRefresh();});
$('axApply').onclick=()=>{
  const f=+$('axF').value,u=+$('axU').value;if((f>>1)===(u>>1))return;
  send(`axes:${AXN[f]},${AXN[u]}`);axEdited=false;
  S.p0=S.r0=0;lsSet('p0',0);lsSet('r0',0);            // old "level" offsets no longer apply
  $('axMsg').textContent='SENT - WAITING FOR THE AIRFRAME…';
};
// average of the last ~0.5 s of body-axis samples, turned back into SENSOR axes
function recentSensorVec(){
  if(count<20||S.axF===undefined)return null;
  const n=Math.min(100,count),b=[0,0,0];
  for(let i=1;i<=n;i++){const j=(head-i+CAP)&(CAP-1);b[0]+=D[0][j];b[1]+=D[1][j];b[2]+=D[2][j];}
  b[0]/=n;b[1]/=n;b[2]/=n;
  const F=axVec(S.axF),U=axVec(S.axU),R=cross(F,U);        // body = [F;R;U] * sensor
  return[0,1,2].map(k=>F[k]*b[0]+R[k]*b[1]+U[k]*b[2]);    // sensor = transpose * body
}
$('axDetU').onclick=()=>{
  const v=recentSensorVec();if(!v){$('axMsg').textContent='NO DATA YET';return;}
  const u=vecAx(v);let f=+$('axF').value;
  if((f>>1)===(u>>1))f=[0,2,4].find(c=>(c>>1)!==(u>>1));   // keep forward perpendicular
  $('axU').value=u;$('axF').value=f;axEdited=true;axRefresh();
  $('axMsg').textContent=`UP LOOKS LIKE SNS ${AXN[u]} - NOW TIP THE NOSE UP AND CLICK DETECT FWD`;
  logE(0,'MNT DETECT UP -> SNS '+AXN[u]);
};
$('axDetF').onclick=()=>{
  const v=recentSensorVec();if(!v){$('axMsg').textContent='NO DATA YET';return;}
  const u=+$('axU').value,ui=u>>1;v[ui]=0;                    // remove the "up" part
  if(Math.hypot(...v)<.25){$('axMsg').textContent='TIP THE NOSE UP MORE (30-45°) AND TRY AGAIN';return;}
  const f=vecAx(v);$('axF').value=f;axEdited=true;axRefresh();
  $('axMsg').textContent=`FORWARD LOOKS LIKE SNS ${AXN[f]} - PRESS APPLY`;
  logE(0,'MNT DETECT FWD -> SNS '+AXN[f]);
};
function axUpdate(now){
  const known=S.axF!==undefined&&now-(S.axAt||0)<5000;
  st('axState',known?`· NOW FWD ${AXN[S.axF]} · UP ${AXN[S.axU]}`:'· (WAITING FOR AIRFRAME)');
  if(known&&!axEdited&&document.activeElement!==$('axF')&&document.activeElement!==$('axU')){
    if(+$('axF').value!==S.axF)$('axF').value=S.axF;if(+$('axU').value!==S.axU)$('axU').value=S.axU;
    if($('axMsg').textContent.startsWith('SENT')){$('axMsg').textContent='APPLIED ✓';logE(0,`MNT APPLIED FWD ${AXN[S.axF]} UP ${AXN[S.axU]}`);}
  }
  axRefresh();
}
$('rst').onclick=()=>{send('reset');resetMinMax();S.clipT=[-1e9,-1e9,-1e9,-1e9];};
function stopRec(){rec.dur=(Date.now()-rec.start)/1000;lastRec=rec;rec=null;$('dl').disabled=false;logE(0,`DAQ REC STOP ${lastRec.rows.length} SMP ${fmtT(lastRec.dur)}`);}
$('rec').onclick=()=>{if(rec)stopRec();else{rec={rows:[],t0:null,start:Date.now(),range:S.range,rate:S.rate};logE(1,'DAQ REC START');}};
$('dl').onclick=()=>{
  if(!lastRec)return;
  const d=new Date(lastRec.start),stamp=d.toISOString().slice(0,19).replace(/[:T]/g,'-');
  const txt=`# ACCEL recording ${d.toISOString()} range=±${lastRec.range}g rate=${lastRec.rate}Hz\n# axes: X forward, Y right, Z up (mounting forward=${AXN[S.axF]||'?'} up=${AXN[S.axU]||'?'})\nt_s,x_g,y_g,z_g\n`+lastRec.rows.join('\n')+'\n';
  const a=document.createElement('a');a.href=URL.createObjectURL(new Blob([txt],{type:'text/csv'}));
  a.download=`accel_${stamp}.csv`;document.body.appendChild(a);a.click();a.remove();
  setTimeout(()=>URL.revokeObjectURL(a.href),5000);
  logE(0,'CSV EXPORT '+a.download);
};

// ---------- floating panels: drag by title bar, resize by corner, min / max, saved layout ----------
const LEFT=$('left'),MOB=window.matchMedia('(max-width:900px)');
const FPD={trace:[.012,.012,.5,.33],mag:[.012,.352,.5,.2],adi:[.735,.012,.253,.37],gm:[.735,.395,.253,.27],lnk:[.012,.79,.38,.195],mdl:[.635,.685,.353,.3]};
let FPL;try{FPL=JSON.parse(LS.fpLayout||'{}')||{};}catch(_){FPL={};}
let zTop=10;
const FPS=[...document.querySelectorAll('.fp')];
function fpState(id){const d=FPD[id];return FPL[id]||(FPL[id]={x:d[0],y:d[1],w:d[2],h:d[3],min:0,max:0});}
function fpApply(p){const s=fpState(p.dataset.id),q=p.style;
  p.classList.toggle('min',!!s.min);p.classList.toggle('max',!!s.max);
  q.left=(s.x*100).toFixed(3)+'%';q.top=(s.y*100).toFixed(3)+'%';q.width=(s.w*100).toFixed(3)+'%';q.height=(s.h*100).toFixed(3)+'%';
  const b=p.querySelector('[data-a=max]');if(b)b.textContent=s.max?'❐':'▢';}
function fpSave(){lsSet('fpLayout',JSON.stringify(FPL));}
function fpDrag(hd,p,kind){
  let st0=null;
  hd.addEventListener('pointerdown',e=>{
    if(MOB.matches||e.button!==0||e.target.closest('button'))return;
    const s=fpState(p.dataset.id);if(s.max||(kind==='size'&&s.min))return;
    e.preventDefault();e.stopPropagation();try{hd.setPointerCapture(e.pointerId);}catch(_){}
    st0={x:e.clientX,y:e.clientY,l:p.offsetLeft,t:p.offsetTop,w:p.offsetWidth,h:p.offsetHeight,W:LEFT.clientWidth,H:LEFT.clientHeight};
    p.classList.add('drag');
  });
  hd.addEventListener('pointermove',e=>{
    if(!st0)return;const dx=e.clientX-st0.x,dy=e.clientY-st0.y,s=fpState(p.dataset.id);
    if(kind==='move'){const l=Math.max(60-st0.w,Math.min(st0.W-60,st0.l+dx)),t=Math.max(0,Math.min(st0.H-18,st0.t+dy));s.x=l/st0.W;s.y=t/st0.H;}
    else{const w=Math.max(150,Math.min(st0.W-st0.l,st0.w+dx)),h=Math.max(70,Math.min(st0.H-st0.t,st0.h+dy));s.w=w/st0.W;s.h=h/st0.H;}
    fpApply(p);
  });
  const end=()=>{if(!st0)return;st0=null;p.classList.remove('drag');fpSave();};
  hd.addEventListener('pointerup',end);hd.addEventListener('pointercancel',end);
}
for(const p of FPS){
  p.insertAdjacentHTML('afterbegin',`<div class="fph"><span class="fpt">${p.dataset.t}</span><span class="fpk">${p.dataset.k}</span><button data-a="min" title="Minimize / restore">_</button><button data-a="max" title="Maximize / restore">▢</button></div>`);
  p.insertAdjacentHTML('beforeend','<i class="fpr" title="Drag to resize"></i>');
  const hd=p.querySelector('.fph'),rz=p.querySelector('.fpr');
  p.addEventListener('pointerdown',()=>{if(!MOB.matches)p.style.zIndex=++zTop;},true);
  const tog=a=>{const s=fpState(p.dataset.id);if(a==='min'){s.min=s.min?0:1;if(s.min)s.max=0;}else{s.max=s.max?0:1;if(s.max)s.min=0;}fpApply(p);fpSave();};
  hd.addEventListener('click',e=>{const b=e.target.closest('button');if(b)tog(b.dataset.a);});
  hd.addEventListener('dblclick',e=>{if(!e.target.closest('button'))tog('max');});
  fpDrag(hd,p,'move');fpDrag(rz,p,'size');
  fpApply(p);
}
$('lyRst').onclick=()=>{FPL={};fpSave();FPS.forEach(p=>{fpApply(p);p.style.zIndex='';});logE(0,'PANEL LAYOUT RESET TO DEFAULT');};

// ---------- 3D view (WebGL, no libraries) ----------
// World: +Y up, -Z forward, +X right. The model is tilted by the measured pitch/roll.
const V3={gl:null,mesh:null,line:null,pb:null,nb:null,count:0,center:[0,0,0],scale:1,
  yaw:.75,pit:.38,dist:3.6,off:[0,0,0],name:'',col:[.79,.83,.88],axes:true,grid:true,gb:null,gn:0,ab:null,rb:null,rn:0};
const I4=()=>{const m=new Float32Array(16);m[0]=m[5]=m[10]=m[15]=1;return m;};
function mul(a,b){const o=new Float32Array(16);for(let i=0;i<4;i++)for(let j=0;j<4;j++){let s=0;for(let k=0;k<4;k++)s+=a[k*4+j]*b[i*4+k];o[i*4+j]=s;}return o;}
function rX(t){const c=Math.cos(t),s=Math.sin(t),m=I4();m[5]=c;m[6]=s;m[9]=-s;m[10]=c;return m;}
function rY(t){const c=Math.cos(t),s=Math.sin(t),m=I4();m[0]=c;m[2]=-s;m[8]=s;m[10]=c;return m;}
function rZ(t){const c=Math.cos(t),s=Math.sin(t),m=I4();m[0]=c;m[1]=s;m[4]=-s;m[5]=c;return m;}
function sc(s){const m=I4();m[0]=m[5]=m[10]=s;return m;}
function tr(x,y,z){const m=I4();m[12]=x;m[13]=y;m[14]=z;return m;}
function persp(fy,a,n,f){const t=1/Math.tan(fy/2),m=new Float32Array(16);m[0]=t/a;m[5]=t;m[10]=(f+n)/(n-f);m[11]=-1;m[14]=2*f*n/(n-f);return m;}
function lookAt(e,c,u){
  let z=[e[0]-c[0],e[1]-c[1],e[2]-c[2]],l=Math.hypot(...z);z=z.map(v=>v/l);
  let x=[u[1]*z[2]-u[2]*z[1],u[2]*z[0]-u[0]*z[2],u[0]*z[1]-u[1]*z[0]];l=Math.hypot(...x);x=x.map(v=>v/l);
  const y=[z[1]*x[2]-z[2]*x[1],z[2]*x[0]-z[0]*x[2],z[0]*x[1]-z[1]*x[0]];
  const d=(a)=>-(a[0]*e[0]+a[1]*e[1]+a[2]*e[2]);
  return new Float32Array([x[0],y[0],z[0],0,x[1],y[1],z[1],0,x[2],y[2],z[2],0,d(x),d(y),d(z),1]);
}
function shader(gl,vs,fs){
  const p=gl.createProgram();
  for(const[t,src]of[[gl.VERTEX_SHADER,vs],[gl.FRAGMENT_SHADER,fs]]){
    const s=gl.createShader(t);gl.shaderSource(s,src);gl.compileShader(s);
    if(!gl.getShaderParameter(s,gl.COMPILE_STATUS))throw gl.getShaderInfoLog(s);gl.attachShader(p,s);}
  gl.linkProgram(p);return p;
}
function init3D(){
  const gl=$('v3').getContext('webgl',{antialias:true});
  if(!gl){$('m3stat').textContent='WEBGL NOT AVAILABLE IN THIS BROWSER';return;}
  V3.gl=gl;
  V3.mesh=shader(gl,
   `attribute vec3 p;attribute vec3 n;uniform mat4 uM,uVP;uniform mat3 uN;varying vec3 vN,vW;
    void main(){vec4 w=uM*vec4(p,1.);vW=w.xyz;vN=uN*n;gl_Position=uVP*w;}`,
   `precision mediump float;uniform vec3 uCol,uEye;varying vec3 vN,vW;
    void main(){vec3 N=normalize(vN),V=normalize(uEye-vW);if(dot(N,V)<0.)N=-N;
     vec3 L1=normalize(vec3(.5,.9,.6)),L2=normalize(vec3(-.7,.25,-.5));
     float d1=max(dot(N,L1),0.),d2=max(dot(N,L2),0.);
     float sp=pow(max(dot(N,normalize(L1+V)),0.),40.),rim=pow(1.-max(dot(N,V),0.),3.);
     gl_FragColor=vec4((uCol*(.14+.7*d1+.2*d2)+vec3(.25)*sp+vec3(.45,.6,.8)*rim*.3),1.);}`);
  V3.line=shader(gl,`attribute vec3 p;uniform mat4 uMVP;void main(){gl_Position=uMVP*vec4(p,1.);}`,
   `precision mediump float;uniform vec4 uC;void main(){gl_FragColor=uC;}`);
  const g=[];for(let i=-8;i<=8;i++){const v=i*.25;g.push(-2,-1.2,v,2,-1.2,v,v,-1.2,-2,v,-1.2,2);}
  V3.gb=gl.createBuffer();gl.bindBuffer(gl.ARRAY_BUFFER,V3.gb);gl.bufferData(gl.ARRAY_BUFFER,new Float32Array(g),gl.STATIC_DRAW);V3.gn=g.length/3;
  V3.ab=gl.createBuffer();gl.bindBuffer(gl.ARRAY_BUFFER,V3.ab);
  gl.bufferData(gl.ARRAY_BUFFER,new Float32Array([0,0,0,1.5,0,0, 0,0,0,0,1.5,0, 0,0,0,0,0,1.5]),gl.STATIC_DRAW);
  const ring=[];for(let i=0;i<72;i++){const a=i/72*Math.PI*2,b=(i+1)/72*Math.PI*2;ring.push(Math.cos(a)*1.9,-1.2,Math.sin(a)*1.9,Math.cos(b)*1.9,-1.2,Math.sin(b)*1.9);
    if(i%6===0)ring.push(Math.cos(a)*1.9,-1.2,Math.sin(a)*1.9,Math.cos(a)*(i%18?2.0:2.15),-1.2,Math.sin(a)*(i%18?2.0:2.15));}
  V3.rb=gl.createBuffer();gl.bindBuffer(gl.ARRAY_BUFFER,V3.rb);gl.bufferData(gl.ARRAY_BUFFER,new Float32Array(ring),gl.STATIC_DRAW);V3.rn=ring.length/3;
  V3.pb=gl.createBuffer();V3.nb=gl.createBuffer();
  // orbit / zoom (only on the 3D canvas itself; panels sit above it and keep their own pointer events)
  const c=$('v3');let drag=null;const pts=new Map();
  c.addEventListener('pointerdown',e=>{c.setPointerCapture(e.pointerId);pts.set(e.pointerId,[e.clientX,e.clientY]);drag=[e.clientX,e.clientY];});
  c.addEventListener('pointermove',e=>{
    if(!pts.has(e.pointerId))return;
    if(pts.size===2){const[a,b]=[...pts.values()],d0=Math.hypot(a[0]-b[0],a[1]-b[1]);
      pts.set(e.pointerId,[e.clientX,e.clientY]);const[a2,b2]=[...pts.values()],d1=Math.hypot(a2[0]-b2[0],a2[1]-b2[1]);
      V3.dist=Math.max(1.6,Math.min(12,V3.dist*d0/(d1||1)));return;}
    pts.set(e.pointerId,[e.clientX,e.clientY]);
    V3.yaw-=(e.clientX-drag[0])*.008;V3.pit=Math.max(-1.3,Math.min(1.45,V3.pit+(e.clientY-drag[1])*.008));drag=[e.clientX,e.clientY];});
  const up=e=>{pts.delete(e.pointerId);const r=[...pts.values()][0];drag=r||null;};
  c.addEventListener('pointerup',up);c.addEventListener('pointercancel',up);
  c.addEventListener('wheel',e=>{e.preventDefault();V3.dist=Math.max(1.6,Math.min(12,V3.dist*(1+e.deltaY*.0012)));},{passive:false});
  c.addEventListener('dblclick',()=>{V3.yaw=.75;V3.pit=.38;V3.dist=3.6;});
}

// OBJ -> flat arrays of triangle positions + normals (polygons are fan-triangulated)
function parseOBJ(txt){
  const v=[],vn=[],P=[],N=[];
  const ix=(s,len)=>{const i=parseInt(s,10);return isNaN(i)?-1:i<0?len+i:i-1;};
  for(const raw of txt.split('\n')){
    const l=raw.trim();
    if(l.startsWith('v ')){const p=l.split(/\s+/);v.push([+p[1],+p[2],+p[3]]);}
    else if(l.startsWith('vn ')){const p=l.split(/\s+/);vn.push([+p[1],+p[2],+p[3]]);}
    else if(l.startsWith('f ')){
      const c=l.split(/\s+/).slice(1).map(t=>{const s=t.split('/');return[ix(s[0],v.length),s.length>2?ix(s[2],vn.length):-1];});
      for(let k=1;k+1<c.length;k++){
        const tri=[c[0],c[k],c[k+1]],q=tri.map(t=>v[t[0]]);
        if(q.some(x=>!x))continue;
        let n=null;
        if(tri.some(t=>t[1]<0||!vn[t[1]])){
          const a=[q[1][0]-q[0][0],q[1][1]-q[0][1],q[1][2]-q[0][2]],b=[q[2][0]-q[0][0],q[2][1]-q[0][1],q[2][2]-q[0][2]];
          n=[a[1]*b[2]-a[2]*b[1],a[2]*b[0]-a[0]*b[2],a[0]*b[1]-a[1]*b[0]];}
        for(let j=0;j<3;j++){P.push(...q[j]);N.push(...(n||vn[tri[j][1]]));}
      }
    }
  }
  return[new Float32Array(P),new Float32Array(N)];
}
function boardMesh(){
  const P=[],N=[];
  const box=(cx,cy,cz,sx,sy,sz)=>{
    const F=[[[1,0,0],[0,1,0],[0,0,1]],[[-1,0,0],[0,0,1],[0,1,0]],[[0,1,0],[0,0,1],[1,0,0]],
             [[0,-1,0],[1,0,0],[0,0,1]],[[0,0,1],[1,0,0],[0,1,0]],[[0,0,-1],[0,1,0],[1,0,0]]];
    for(const[n,u,w]of F){
      const c=[cx+n[0]*sx/2,cy+n[1]*sy/2,cz+n[2]*sz/2],hu=u.map((k,i)=>k*[sx,sy,sz][i]/2),hw=w.map((k,i)=>k*[sx,sy,sz][i]/2);
      const p=(a,b)=>[c[0]+a*hu[0]+b*hw[0],c[1]+a*hu[1]+b*hw[1],c[2]+a*hu[2]+b*hw[2]];
      for(const q of[p(-1,-1),p(1,-1),p(1,1),p(-1,-1),p(1,1),p(-1,1)]){P.push(...q);N.push(...n);}
    }
  };
  box(0,0,0,2.2,.1,1.6);box(-.2,.09,0,.45,.08,.45);
  for(let i=0;i<4;i++)box(.85,.12,-.45+i*.3,.2,.16,.2);
  return[new Float32Array(P),new Float32Array(N)];
}
function setMesh(name,P,N){
  const gl=V3.gl;if(!gl)return;
  const lo=[1/0,1/0,1/0],hi=[-1/0,-1/0,-1/0];
  for(let i=0;i<P.length;i+=3)for(let a=0;a<3;a++){const x=P[i+a];if(x<lo[a])lo[a]=x;if(x>hi[a])hi[a]=x;}
  V3.center=[0,1,2].map(a=>(lo[a]+hi[a])/2);
  V3.scale=2.2/Math.max(hi[0]-lo[0],hi[1]-lo[1],hi[2]-lo[2],1e-6);
  gl.bindBuffer(gl.ARRAY_BUFFER,V3.pb);gl.bufferData(gl.ARRAY_BUFFER,P,gl.STATIC_DRAW);
  gl.bindBuffer(gl.ARRAY_BUFFER,V3.nb);gl.bufferData(gl.ARRAY_BUFFER,N,gl.STATIC_DRAW);
  V3.count=P.length/3;V3.name=name;
  try{V3.off=JSON.parse(LS['off:'+name]||'[0,0,0]');}catch(_){V3.off=[0,0,0];}
  $('m3name').textContent=name.toUpperCase();
  $('m3stat').textContent=`${(V3.count/3).toLocaleString()} TRIS · OFS ${V3.off.map(k=>k*90).join('/')}°`;
}
function draw3D(){
  const gl=V3.gl;if(!gl)return;
  const c=$('v3'),s=csize(c),d=devicePixelRatio||1,w=Math.round(s[0]*d),h=Math.round(s[1]*d);
  if(!w||!h)return;
  if(c.width!==w||c.height!==h){c.width=w;c.height=h;}
  gl.viewport(0,0,w,h);gl.clearColor(.027,.035,.043,1);gl.clear(gl.COLOR_BUFFER_BIT|gl.DEPTH_BUFFER_BIT);
  const eye=[V3.dist*Math.cos(V3.pit)*Math.sin(V3.yaw),V3.dist*Math.sin(V3.pit),V3.dist*Math.cos(V3.pit)*Math.cos(V3.yaw)];
  const VP=mul(persp(.8,w/h,.05,60),lookAt(eye,[0,-.15,0],[0,1,0]));
  const rad=Math.PI/180,Att=mul(rX((S.pitch||0)*rad),rZ(-(S.roll||0)*rad));
  const lines=(buf,n,m,col,first=0)=>{gl.useProgram(V3.line);gl.bindBuffer(gl.ARRAY_BUFFER,buf);
    const a=gl.getAttribLocation(V3.line,'p');gl.enableVertexAttribArray(a);gl.vertexAttribPointer(a,3,gl.FLOAT,false,0,0);
    gl.uniformMatrix4fv(gl.getUniformLocation(V3.line,'uMVP'),false,m);gl.uniform4fv(gl.getUniformLocation(V3.line,'uC'),col);
    gl.drawArrays(gl.LINES,first,n);};
  gl.enable(gl.DEPTH_TEST);
  if(V3.grid){lines(V3.gb,V3.gn,VP,[.16,.19,.22,1]);lines(V3.rb,V3.rn,VP,[.32,.37,.42,1]);}
  if(V3.count){
    const q=Math.PI/2,Off=mul(rZ(V3.off[2]*q),mul(rY(V3.off[1]*q),rX(V3.off[0]*q)));
    const M=mul(Att,mul(Off,mul(sc(V3.scale),tr(-V3.center[0],-V3.center[1],-V3.center[2]))));
    const p=V3.mesh;gl.useProgram(p);
    const ap=gl.getAttribLocation(p,'p'),an=gl.getAttribLocation(p,'n');
    gl.bindBuffer(gl.ARRAY_BUFFER,V3.pb);gl.enableVertexAttribArray(ap);gl.vertexAttribPointer(ap,3,gl.FLOAT,false,0,0);
    gl.bindBuffer(gl.ARRAY_BUFFER,V3.nb);gl.enableVertexAttribArray(an);gl.vertexAttribPointer(an,3,gl.FLOAT,false,0,0);
    gl.uniformMatrix4fv(gl.getUniformLocation(p,'uM'),false,M);
    gl.uniformMatrix4fv(gl.getUniformLocation(p,'uVP'),false,VP);
    gl.uniformMatrix3fv(gl.getUniformLocation(p,'uN'),false,new Float32Array([M[0],M[1],M[2],M[4],M[5],M[6],M[8],M[9],M[10]]));
    gl.uniform3fv(gl.getUniformLocation(p,'uCol'),V3.col);gl.uniform3fv(gl.getUniformLocation(p,'uEye'),eye);
    gl.drawArrays(gl.TRIANGLES,0,V3.count);
    gl.disableVertexAttribArray(an);
  }
  if(V3.axes){gl.disable(gl.DEPTH_TEST);const m=mul(VP,Att);
    lines(V3.ab,2,m,[1,.37,.34,1],0);lines(V3.ab,2,m,[.83,1,.23,1],2);lines(V3.ab,2,m,[.31,.85,1,1],4);}
}

// ---- model list: built-in board + every .obj in the chosen folder + files added one by one ----
const BUILTIN={name:'sensor board (built-in)',builtin:true};
let folderModels=[],extraModels=[],storedDir=null,dirListed=false;
const fmtSize=b=>b>1048576?(b/1048576).toFixed(1)+' MB':Math.max(1,Math.round(b/1024))+' KB';
function renderList(){
  const L=$('m3list');L.textContent='';
  const all=[BUILTIN,...folderModels,...extraModels];
  for(const m of all){
    const it=document.createElement('div');it.className='mitem'+(m.name===V3.name?' on':'');
    const s=document.createElement('span');s.textContent=m.name;it.appendChild(s);
    const z=document.createElement('small');z.textContent=m.size?fmtSize(m.size):'';it.appendChild(z);
    it.onclick=()=>loadModel(m);L.appendChild(it);
  }
  if(!folderModels.length){const e=document.createElement('div');e.className='mempty';
    e.textContent=window.showDirectoryPicker?'OPEN YOUR MODELS FOLDER TO LIST ITS .OBJ FILES HERE.':'USE "ADD .OBJ" TO LOAD A MODEL.';L.appendChild(e);}
}
async function loadModel(m){
  try{
    if(m.builtin){const[P,N]=boardMesh();setMesh(m.name,P,N);}
    else{$('m3stat').textContent='LOADING '+m.name+'…';const[P,N]=parseOBJ(await m.text());
      if(!P.length)throw 0;setMesh(m.name,P,N);}
    lsSet('m3model',m.name);logE(0,'MDL LOAD '+m.name);
  }catch(_){$('m3stat').textContent='COULD NOT READ '+m.name+' (IS IT A VALID .OBJ?)';logE(1,'MDL LOAD FAIL '+m.name);}
  renderList();
}
async function listDir(dir){
  const list=[];
  for await(const h of dir.values())
    if(h.kind==='file'&&/\.obj$/i.test(h.name)){const f=await h.getFile();list.push({name:h.name,size:f.size,text:async()=>(await h.getFile()).text()});}
  list.sort((a,b)=>a.name.localeCompare(b.name));
  folderModels=list;dirListed=true;
  $('m3folder').textContent=dir.name+'/ · '+list.length+' MODELS';$('m3open').textContent='Change folder';
  const last=list.find(m=>m.name===LS.m3model);
  if(last)loadModel(last);else renderList();
}
const kv=(mode,fn)=>new Promise(res=>{try{const r=indexedDB.open('accel',1);
  r.onupgradeneeded=()=>r.result.createObjectStore('kv');
  r.onsuccess=()=>{const t=r.result.transaction('kv',mode),q=fn(t.objectStore('kv'));t.oncomplete=()=>res(q&&q.result);t.onerror=()=>res(null);};
  r.onerror=()=>res(null);}catch(_){res(null);}});
$('m3open').onclick=async()=>{
  if(storedDir&&!dirListed){                                  // folder from last time: just re-allow it
    try{if(await storedDir.requestPermission({mode:'read'})==='granted')return listDir(storedDir);}catch(_){}
  }
  if(window.showDirectoryPicker){
    try{const dir=await showDirectoryPicker({id:'accel-models',mode:'read'});storedDir=dir;
      kv('readwrite',s=>s.put(dir,'dir'));return listDir(dir);}
    catch(e){if(e&&e.name==='AbortError')return;}
  }
  $('m3dir').click();                                         // fallback: classic folder upload
};
$('m3dir').onchange=e=>{
  const fs=[...e.target.files].filter(f=>/\.obj$/i.test(f.name)).sort((a,b)=>a.name.localeCompare(b.name));
  folderModels=fs.map(f=>({name:f.name,size:f.size,text:()=>f.text()}));
  const top=(e.target.files[0]&&e.target.files[0].webkitRelativePath||'').split('/')[0];
  $('m3folder').textContent=(top?top+'/ · ':'')+fs.length+' MODELS';renderList();
};
$('m3file').onchange=e=>{
  const fs=[...e.target.files];
  for(const f of fs){extraModels=extraModels.filter(m=>m.name!==f.name);extraModels.push({name:f.name,size:f.size,text:()=>f.text()});}
  if(fs[0])loadModel(extraModels.find(m=>m.name===fs[0].name));e.target.value='';
};
document.querySelectorAll('[data-ax]').forEach(b=>b.onclick=()=>{const a=+b.dataset.ax;V3.off[a]=(V3.off[a]+1)%4;lsSet('off:'+V3.name,JSON.stringify(V3.off));
  $('m3stat').textContent=`${(V3.count/3).toLocaleString()} TRIS · OFS ${V3.off.map(k=>k*90).join('/')}°`;});
$('m3rst').onclick=()=>{V3.off=[0,0,0];try{LS.removeItem?LS.removeItem('off:'+V3.name):delete LS['off:'+V3.name];}catch(_){}};
$('m3axes').onchange=e=>V3.axes=e.target.checked;
$('m3grid').onchange=e=>V3.grid=e.target.checked;
$('m3col').oninput=e=>{const h=e.target.value;V3.col=[1,3,5].map(i=>parseInt(h.slice(i,i+2),16)/255);lsSet('m3col',h);};
if(LS.m3col){$('m3col').value=LS.m3col;$('m3col').oninput({target:$('m3col')});}
if(!window.showDirectoryPicker&&!('webkitdirectory' in document.createElement('input')))$('m3open').hidden=true;
init3D();
loadModel(BUILTIN);
kv('readonly',s=>s.get('dir')).then(async d=>{          // reopen last folder automatically if still allowed
  if(!d)return;storedDir=d;
  try{if(await d.queryPermission({mode:'read'})==='granted')return listDir(d);}catch(_){}
  $('m3open').textContent='Reopen “'+d.name+'”';
});

// ---------- main loop ----------
let lastTxt=0,lastMid=0,lastSlow=0,rfps=0,fc=0,fcT=0;
function frame(now){
  fc++;if(now-fcT>=1000){rfps=fc*1000/(now-fcT);fc=0;fcT=now;}
  for(let i=0;i<3;i++)S.att[i]+=(S.cur[i]-S.att[i])*.15;
  computeAtt();VW=visWin();
  drawTrace($('chart'),[0,1,2,3],false);drawTrace($('magc'),[3],true);drawAtt();drawGM();draw3D();
  if(now-lastTxt>100){lastTxt=now;updateText(now);
    if(S.n){const s=stats();for(let a=0;a<4;a++)SDH[a].push(s[a].sd);}
    drawSpark();drawHist();drawJerk();drawSD();drawJit();drawLnk();}
  if(now-lastMid>220){lastMid=now;computeSpec();drawSpec();drawWF();renderHex();renderLog();}
  if(now-lastSlow>500){lastSlow=now;
    const L=S.link&&now-S.link.at<3000?S.link:null;QH.push(L?(L.q>100?100:L.up?L.q:0):NaN);
    if(now-lastSec>=1000)perSecond(now);}
  requestAnimationFrame(frame);
}
$('bleBtn').onclick=connectBle;
$('demoBtn').onclick=startDemo;
logE(0,'CONSOLE BOOT · GND-CONSOLE 2B REV C');
// Served by the ESP32 over Wi-Fi -> WebSocket.  Opened as a file / elsewhere -> Bluetooth buttons.
const onDevice=location.protocol==='http:'&&!/demo/.test(location.search);
if(onDevice)connectWs();
else{$('conn').hidden=false;logE(1,'NO DEVICE HOST - BLE / DEMO MODE');if(/demo/.test(location.search))startDemo();}
requestAnimationFrame(frame);
})();
</script>
</body></html>
)rawliteral";
