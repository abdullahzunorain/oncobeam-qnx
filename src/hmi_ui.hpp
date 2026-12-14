#ifndef ONCOBEAM_HMI_UI_HPP
#define ONCOBEAM_HMI_UI_HPP

namespace oncobeam {

inline constexpr const char* kHospitalConsoleHtml = R"ONCOUI(<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width, initial-scale=1.0">
<title>OncoBeam-QNX | Clinical Radiotherapy Conformal-AI Interlock</title>
<link rel="icon" href="data:,">
<style>
  :root {
    --bg: #070d17;
    --panel: #0f1929;
    --panel-alt: #132136;
    --border: #1f3352;
    --text: #e6f0ff;
    --muted: #8ea5c4;
    --green: #10d98e;
    --green-dim: rgba(16, 217, 142, 0.16);
    --red: #ff4757;
    --red-dim: rgba(255, 71, 87, 0.18);
    --amber: #ffb020;
    --amber-dim: rgba(255, 176, 32, 0.18);
    --cyan: #38bdf8;
    --purple: #a78bfa;
  }
  * { box-sizing: border-box; margin: 0; padding: 0; }
  body {
    font-family: -apple-system, BlinkMacSystemFont, "Segoe UI", Roboto, Inter, sans-serif;
    background: var(--bg);
    color: var(--text);
    line-height: 1.4;
    min-height: 100vh;
  }
  header {
    display: flex;
    justify-content: space-between;
    align-items: center;
    padding: 12px 20px;
    background: linear-gradient(90deg, #0b1526 0%, #10203a 100%);
    border-bottom: 1px solid var(--border);
    flex-wrap: wrap;
    gap: 10px;
  }
  .brand { display: flex; align-items: center; gap: 12px; }
  .brand-badge {
    background: linear-gradient(135deg, #0ea5e9, #10d98e);
    color: #04101d;
    font-weight: 800;
    font-size: 13px;
    padding: 6px 10px;
    border-radius: 6px;
    letter-spacing: 0.5px;
  }
  .brand h1 { font-size: 18px; font-weight: 700; letter-spacing: 0.2px; }
  .brand small { display: block; font-size: 11px; color: var(--muted); }
  .header-status { display: flex; align-items: center; gap: 10px; flex-wrap: wrap; }
  .pill {
    font-size: 12px;
    font-weight: 700;
    padding: 6px 12px;
    border-radius: 999px;
    border: 1px solid var(--border);
    background: var(--panel);
  }
  .pill.on { background: var(--green-dim); color: var(--green); border-color: var(--green); }
  .pill.off { background: var(--red-dim); color: var(--red); border-color: var(--red); animation: pulseRed 1.1s infinite; }
  .pill.warn { background: var(--amber-dim); color: var(--amber); border-color: var(--amber); }
  @keyframes pulseRed { 0%,100% { box-shadow: 0 0 0 0 rgba(255,71,87,0.45); } 50% { box-shadow: 0 0 14px 2px rgba(255,71,87,0.5); } }

  main {
    display: grid;
    grid-template-columns: 1.25fr 1fr 1fr;
    gap: 14px;
    padding: 14px 18px 22px;
    max-width: 1680px;
    margin: 0 auto;
  }
  @media (max-width: 1200px) { main { grid-template-columns: 1fr 1fr; } }
  @media (max-width: 820px) { main { grid-template-columns: 1fr; } }

  .card {
    background: var(--panel);
    border: 1px solid var(--border);
    border-radius: 10px;
    padding: 14px;
    display: flex;
    flex-direction: column;
    gap: 10px;
  }
  .card-title {
    display: flex;
    justify-content: space-between;
    align-items: center;
    font-size: 12px;
    font-weight: 700;
    text-transform: uppercase;
    letter-spacing: 0.8px;
    color: var(--muted);
    border-bottom: 1px solid rgba(31,51,82,0.7);
    padding-bottom: 8px;
  }
  .card-title span.tag {
    font-size: 10px;
    padding: 2px 7px;
    border-radius: 4px;
    background: var(--panel-alt);
    color: var(--cyan);
    border: 1px solid var(--border);
  }

  .canvas-wrap {
    position: relative;
    background: radial-gradient(circle at center, #0d1c30 0%, #060b14 100%);
    border: 1px solid var(--border);
    border-radius: 8px;
    overflow: hidden;
  }
  canvas { display: block; width: 100%; height: auto; }
  .canvas-legend {
    display: flex;
    flex-wrap: wrap;
    gap: 12px;
    font-size: 11px;
    color: var(--muted);
    padding: 4px 2px 0;
  }
  .dot { display: inline-block; width: 9px; height: 9px; border-radius: 50%; margin-right: 5px; vertical-align: middle; }

  .metric-grid {
    display: grid;
    grid-template-columns: 1fr 1fr;
    gap: 8px;
  }
  .metric {
    background: var(--panel-alt);
    border: 1px solid var(--border);
    border-radius: 7px;
    padding: 9px 11px;
  }
  .metric .label { font-size: 11px; color: var(--muted); }
  .metric .val { font-size: 20px; font-weight: 800; margin-top: 2px; font-variant-numeric: tabular-nums; }
  .metric .sub { font-size: 10px; color: var(--muted); margin-top: 2px; }
  .val.green { color: var(--green); }
  .val.red { color: var(--red); }
  .val.amber { color: var(--amber); }
  .val.cyan { color: var(--cyan); }

  .bar-group { display: flex; flex-direction: column; gap: 8px; }
  .bar-row .bar-head { display: flex; justify-content: space-between; font-size: 12px; margin-bottom: 4px; }
  .bar-track {
    height: 11px;
    background: #0a1220;
    border-radius: 6px;
    overflow: hidden;
    border: 1px solid var(--border);
  }
  .bar-fill { height: 100%; transition: width 0.12s linear; }
  .bar-fill.green { background: linear-gradient(90deg, #059669, #10d98e); }
  .bar-fill.red { background: linear-gradient(90deg, #dc2626, #ff4757); }
  .bar-fill.amber { background: linear-gradient(90deg, #d97706, #ffb020); }

  .btn-grid {
    display: grid;
    grid-template-columns: 1fr 1fr;
    gap: 8px;
  }
  button {
    cursor: pointer;
    border: 1px solid var(--border);
    background: var(--panel-alt);
    color: var(--text);
    font-size: 12px;
    font-weight: 700;
    padding: 9px 10px;
    border-radius: 7px;
    transition: transform 0.06s, border-color 0.15s, background 0.15s;
    text-align: left;
  }
  button small { display: block; font-weight: 400; font-size: 10px; color: var(--muted); margin-top: 2px; }
  button:hover { border-color: var(--cyan); background: #192c47; }
  button:active { transform: scale(0.98); }
  button.danger { border-color: rgba(255,71,87,0.55); background: rgba(255,71,87,0.1); }
  button.danger:hover { border-color: var(--red); background: rgba(255,71,87,0.2); }
  button.warn { border-color: rgba(255,176,32,0.55); background: rgba(255,176,32,0.1); }
  button.warn:hover { border-color: var(--amber); background: rgba(255,176,32,0.2); }
  button.good { border-color: rgba(16,217,142,0.55); background: rgba(16,217,142,0.1); }
  button.good:hover { border-color: var(--green); background: rgba(16,217,142,0.2); }

  table { width: 100%; border-collapse: collapse; font-size: 11px; }
  th, td { text-align: left; padding: 6px 6px; border-bottom: 1px solid rgba(31,51,82,0.6); font-variant-numeric: tabular-nums; }
  th { color: var(--muted); font-weight: 600; font-size: 10px; text-transform: uppercase; }
  .badge-sm { padding: 2px 6px; border-radius: 4px; font-weight: 700; font-size: 10px; }
  .badge-sm.ok { background: var(--green-dim); color: var(--green); }
  .badge-sm.dead { background: var(--red-dim); color: var(--red); }

  .audit-log {
    background: #060b14;
    border: 1px solid var(--border);
    border-radius: 7px;
    padding: 8px;
    height: 180px;
    overflow-y: auto;
    font-family: ui-monospace, SFMono-Regular, Menlo, Consolas, monospace;
    font-size: 11px;
  }
  .audit-row { padding: 3px 4px; border-bottom: 1px solid rgba(31,51,82,0.35); }
  .audit-row.sev2 { color: #ff7b86; }
  .audit-row.sev1 { color: #ffd166; }
  .audit-row.sev0 { color: #9be7c4; }
  .mono { font-family: ui-monospace, SFMono-Regular, Menlo, Consolas, monospace; }
</style>
</head>
<body>
<header>
  <div class="brand">
    <div class="brand-badge">QNX 8.0</div>
    <div>
      <h1>OncoBeam-QNX &mdash; Robotic Radiotherapy Beam-Gating Console</h1>
      <small>IEC 62304 Vital Interlock (/dev/linac/beam @ 500 Hz SCHED_FIFO 60) + Adaptive Conformal AI</small>
    </div>
  </div>
  <div class="header-status">
    <span id="scenarioPill" class="pill">SCENARIO: NORMAL</span>
    <span id="beamPill" class="pill warn">CALIBRATING...</span>
    <span id="chainPill" class="pill on">AUDIT CHAIN VERIFIED</span>
  </div>
</header>

<main>
  <!-- COLUMN 1: 2D Clinical Tumor & Conformal Safety Bubble -->
  <section class="card">
    <div class="card-title">
      <span>2D Thoracic Tumor &amp; Conformal Safety Envelope</span>
      <span class="tag">LIVE 200 Hz &rarr; 500 Hz</span>
    </div>
    <div class="canvas-wrap">
      <canvas id="tumorCanvas" width="520" height="440"></canvas>
    </div>
    <div class="canvas-legend">
      <span><i class="dot" style="background:#38bdf8"></i>True Lung Tumor (GTV)</span>
      <span><i class="dot" style="background:#a78bfa"></i>120ms AI Lookahead</span>
      <span><i class="dot" style="background:#10d98e"></i>99% Conformal Bubble (Safe)</span>
      <span><i class="dot" style="background:#ff4757"></i>Bubble Exceeds 3.4mm PTV (CUTOFF)</span>
      <span><i class="dot" style="background:#ffb020"></i>Robotic MLC Beam Aperture</span>
    </div>
    <div class="metric-grid">
      <div class="metric">
        <div class="label">Conformal Safety Radius (q<sub>t</sub>)</div>
        <div id="mRadius" class="val cyan">0.00 mm</div>
        <div class="sub">PTV Hard Limit: 3.40 mm</div>
      </div>
      <div class="metric">
        <div class="label">Empirical Conformal Coverage</div>
        <div id="mCoverage" class="val green">99.0%</div>
        <div id="mAlpha" class="sub">ACI &alpha;<sub>t</sub> = 0.020</div>
      </div>
      <div class="metric">
        <div class="label">MLC-to-Tumor Tracking Error</div>
        <div id="mTrackErr" class="val">0.00 mm</div>
        <div class="sub">Compensating 120 ms MLC lag</div>
      </div>
      <div class="metric">
        <div class="label">Last Cutoff Latency (ClockCycles)</div>
        <div id="mTripLat" class="val green">0.0 &micro;s</div>
        <div id="mTrips" class="sub">Total Interlock Trips: 0</div>
      </div>
    </div>
  </section>

  <!-- COLUMN 2: Clinical Dose Protection & QNX Microsecond Jitter -->
  <section class="card">
    <div class="card-title">
      <span>Clinical Radiation Safety Proof</span>
      <span class="tag">0.000 Gy HEALTHY TARGET</span>
    </div>
    <div class="bar-group">
      <div class="bar-row">
        <div class="bar-head">
          <span>Tumor Dose Delivered (Prescribed: 2.00 Gy)</span>
          <strong id="vTumorDose" class="mono">0.000 Gy</strong>
        </div>
        <div class="bar-track"><div id="bTumorDose" class="bar-fill green" style="width:0%"></div></div>
      </div>
      <div class="bar-row">
        <div class="bar-head">
          <span>Healthy Tissue / Heart Dose (<strong>OncoBeam-QNX</strong>)</span>
          <strong id="vHealthyDose" class="mono" style="color:var(--green)">0.0000 Gy</strong>
        </div>
        <div class="bar-track"><div id="bHealthyDose" class="bar-fill red" style="width:0%"></div></div>
      </div>
      <div class="bar-row">
        <div class="bar-head">
          <span>Harm Prevented vs. Unprotected Naive AI</span>
          <strong id="vNaiveDose" class="mono" style="color:var(--amber)">0.0000 Gy saved</strong>
        </div>
        <div class="bar-track"><div id="bNaiveDose" class="bar-fill amber" style="width:0%"></div></div>
      </div>
    </div>

    <div class="card-title" style="margin-top:6px;">
      <span>QNX 8.0 500 Hz Real-Time Jitter (ClockCycles)</span>
      <span class="tag">SCHED_FIFO PRIO 60</span>
    </div>
    <div class="canvas-wrap">
      <canvas id="jitterCanvas" width="440" height="170"></canvas>
    </div>
    <div class="metric-grid">
      <div class="metric">
        <div class="label">Last / p99 Loop Jitter</div>
        <div id="mJitter" class="val cyan">0.0 / 0.0 &micro;s</div>
        <div id="mMaxJitter" class="sub">Max: 0.0 &micro;s | AI Infer: 0.0 &micro;s</div>
      </div>
      <div class="metric">
        <div class="label">500 Hz Vital Ticks / Misses</div>
        <div id="mTicks" class="val green">0 / 0</div>
        <div class="sub">500 Hz vital slot (5 ms sensor frame)</div>
      </div>
    </div>

    <div class="card-title" style="margin-top:4px;">
      <span>QNX Microkernel Process Isolation (pidin)</span>
      <span id="mRestarts" class="tag">ML RESTARTS: 0</span>
    </div>
    <table>
      <thead>
        <tr><th>Process Role</th><th>PID</th><th>SCHED_FIFO</th><th>Status</th></tr>
      </thead>
      <tbody>
        <tr><td><strong>beam-interlock</strong> (/dev/linac/beam)</td><td id="pidVital" class="mono">-</td><td>Prio 60 (Vital)</td><td><span class="badge-sm ok">ISOLATED</span></td></tr>
        <tr><td>patient-sim (/oncobeam_shm)</td><td id="pidSim" class="mono">-</td><td>Prio 35</td><td><span class="badge-sm ok">200 Hz</span></td></tr>
        <tr><td>ml-predictor (Conformal AI)</td><td id="pidMl" class="mono">-</td><td>Prio 20 (Non-Vital)</td><td id="stMl"><span class="badge-sm ok">ONLINE</span></td></tr>
        <tr><td>supervisor + hmi (io-sock)</td><td id="pidSup" class="mono">-</td><td>Prio 10</td><td><span id="stStorm" class="badge-sm ok">NOMINAL</span></td></tr>
      </tbody>
    </table>
  </section>

  <!-- COLUMN 3: Live Fault Injection Controls & Audit Trail -->
  <section class="card">
    <div class="card-title">
      <span>Live Clinical &amp; Microkernel Fault Injection</span>
      <span class="tag">DEMO CONTROLS</span>
    </div>
    <div class="btn-grid">
      <button class="danger" onclick="sendFault('cough')">
        1. Trigger Patient Cough
        <small>18mm sudden lung jolt &rarr; Conformal Cutoff</small>
      </button>
      <button class="danger" onclick="sendFault('spoof')">
        2. Inject Adversarial AI Spoof
        <small>Rogue coordinate + fake 0.25mm bubble</small>
      </button>
      <button class="danger" onclick="sendFault('kill_ml')">
        3. Kill AI Process (kill -9)
        <small>Real SIGKILL &rarr; 25ms Watchdog &amp; Respawn</small>
      </button>
      <button class="warn" onclick="sendFault('cpu_storm')">
        4. Toggle CPU Stress Storm
        <small>Load VM cores @ Prio 8 vs Vital Prio 60</small>
      </button>
      <button class="warn" onclick="sendFault('baseline_shift')">
        5. Baseline Drift Shift
        <small>6.8mm diaphragm drift &rarr; ACI adapts</small>
      </button>
      <button class="warn" onclick="sendFault('rapid')">
        6. Rapid Shallow Breathing
        <small>2x breathing rate (28.8 bpm)</small>
      </button>
      <button class="good" onclick="sendFault('normal')">
        Normal Breathing
        <small>Return to calm 14.4 bpm sinus rhythm</small>
      </button>
      <button class="good" onclick="sendFault('reset')">
        Reset Clinical Session
        <small>Clear dose &amp; counters for clean demo</small>
      </button>
    </div>

    <div class="card-title" style="margin-top:6px;">
      <span>Tamper-Evident Clinical Audit Ledger (slog2)</span>
      <span id="mChainHash" class="tag mono">0x0000</span>
    </div>
    <div id="auditLog" class="audit-log"></div>

    <div class="metric" style="margin-top:auto;">
      <div class="label">QNX Shell Verification Commands (Run inside vbox-qnx800-x86_64)</div>
      <div class="sub mono" style="color:#b8d4f4; line-height:1.55;">
        cat /dev/linac/beam<br>
        pidin -p QNX-hackathon -F "%a %b %N %p %H"<br>
        slog2info -b oncobeam_vital
      </div>
    </div>
  </section>
</main>

<script>
const tumorCanvas = document.getElementById('tumorCanvas');
const tCtx = tumorCanvas.getContext('2d');
const jitterCanvas = document.getElementById('jitterCanvas');
const jCtx = jitterCanvas.getContext('2d');

const trail = [];
const MAX_TRAIL = 55;
let latestState = null;

async function sendFault(type) {
  try {
    await fetch('/api/fault?type=' + encodeURIComponent(type), { method: 'POST' });
  } catch (e) {
    console.error('Fault API error:', e);
  }
}

function drawTumorScene(s) {
  const W = tumorCanvas.width;
  const H = tumorCanvas.height;
  const cx = W * 0.5;
  const cy = H * 0.52;
  const scale = 8.2; // pixels per mm

  tCtx.clearRect(0, 0, W, H);

  // Anatomical mm grid
  tCtx.strokeStyle = 'rgba(56, 189, 248, 0.10)';
  tCtx.lineWidth = 1;
  for (let mm = -30; mm <= 30; mm += 5) {
    const gx = cx + mm * scale;
    const gy = cy - mm * scale;
    tCtx.beginPath(); tCtx.moveTo(gx, 0); tCtx.lineTo(gx, H); tCtx.stroke();
    tCtx.beginPath(); tCtx.moveTo(0, gy); tCtx.lineTo(W, gy); tCtx.stroke();
  }
  tCtx.strokeStyle = 'rgba(142, 165, 196, 0.28)';
  tCtx.beginPath(); tCtx.moveTo(cx, 0); tCtx.lineTo(cx, H); tCtx.stroke();
  tCtx.beginPath(); tCtx.moveTo(0, cy); tCtx.lineTo(W, cy); tCtx.stroke();

  // Organ-at-Risk (Heart / Spinal Cord) clinical reference silhouettes
  tCtx.save();
  tCtx.fillStyle = 'rgba(255, 71, 87, 0.08)';
  tCtx.strokeStyle = 'rgba(255, 71, 87, 0.35)';
  tCtx.setLineDash([4, 4]);
  tCtx.beginPath(); tCtx.ellipse(cx + 21 * scale, cy + 7 * scale, 48, 66, 0.25, 0, Math.PI * 2); tCtx.fill(); tCtx.stroke();
  tCtx.fillStyle = 'rgba(255, 130, 145, 0.72)';
  tCtx.font = 'bold 11px sans-serif';
  tCtx.fillText('HEART (OAR)', cx + 16.5 * scale, cy + 7.5 * scale);

  tCtx.fillStyle = 'rgba(255, 176, 32, 0.07)';
  tCtx.strokeStyle = 'rgba(255, 176, 32, 0.30)';
  tCtx.beginPath(); tCtx.ellipse(cx - 22 * scale, cy + 2 * scale, 26, 86, 0, 0, Math.PI * 2); tCtx.fill(); tCtx.stroke();
  tCtx.fillStyle = 'rgba(255, 200, 110, 0.72)';
  tCtx.fillText('SPINE', cx - 24.5 * scale, cy + 2.5 * scale);
  tCtx.restore();

  const tx = cx + s.true_x * scale;
  const ty = cy - s.true_y * scale;
  const px = cx + Math.max(-28, Math.min(28, s.pred_x)) * scale;
  const py = cy - Math.max(-24, Math.min(24, s.pred_y)) * scale;
  const mx = cx + s.mlc_x * scale;
  const my = cy - s.mlc_y * scale;

  // Breathing history trail
  trail.push({ x: tx, y: ty });
  if (trail.length > MAX_TRAIL) trail.shift();
  if (trail.length > 1) {
    tCtx.beginPath();
    tCtx.strokeStyle = 'rgba(56, 189, 248, 0.40)';
    tCtx.lineWidth = 2;
    for (let i = 0; i < trail.length; i++) {
      if (i === 0) tCtx.moveTo(trail[i].x, trail[i].y);
      else tCtx.lineTo(trail[i].x, trail[i].y);
    }
    tCtx.stroke();
  }

  // Robotic MLC Beam Aperture + Glow when BEAM ON
  const apRad = 10.5 * scale;
  if (s.beam_enabled) {
    const grad = tCtx.createRadialGradient(mx, my, 4, mx, my, apRad * 1.15);
    grad.addColorStop(0, 'rgba(16, 217, 142, 0.36)');
    grad.addColorStop(0.7, 'rgba(16, 217, 142, 0.12)');
    grad.addColorStop(1, 'rgba(16, 217, 142, 0.0)');
    tCtx.fillStyle = grad;
    tCtx.beginPath(); tCtx.arc(mx, my, apRad * 1.15, 0, Math.PI * 2); tCtx.fill();
  }
  tCtx.strokeStyle = s.beam_enabled ? '#ffb020' : 'rgba(255, 176, 32, 0.45)';
  tCtx.lineWidth = 2;
  tCtx.beginPath(); tCtx.arc(mx, my, apRad, 0, Math.PI * 2); tCtx.stroke();

  // PTV Margin Ring around MLC center (3.4 mm threshold)
  tCtx.save();
  tCtx.strokeStyle = 'rgba(230, 240, 255, 0.35)';
  tCtx.setLineDash([3, 3]);
  tCtx.beginPath(); tCtx.arc(mx, my, 3.4 * scale, 0, Math.PI * 2); tCtx.stroke();
  tCtx.restore();

  // True Lung Tumor (GTV)
  tCtx.fillStyle = 'rgba(56, 189, 248, 0.28)';
  tCtx.strokeStyle = '#38bdf8';
  tCtx.lineWidth = 2.2;
  tCtx.beginPath(); tCtx.arc(tx, ty, 6.2 * scale, 0, Math.PI * 2); tCtx.fill(); tCtx.stroke();
  tCtx.fillStyle = '#38bdf8';
  tCtx.beginPath(); tCtx.arc(tx, ty, 4, 0, Math.PI * 2); tCtx.fill();

  // 99% Adaptive Conformal Safety Bubble centered on AI Prediction
  const bubbleR = Math.min(20, Math.max(0.6, s.conformal_radius_mm)) * scale;
  const safeBubble = s.beam_enabled && s.conformal_radius_mm <= 3.4;
  tCtx.fillStyle = safeBubble ? 'rgba(16, 217, 142, 0.22)' : 'rgba(255, 71, 87, 0.28)';
  tCtx.strokeStyle = safeBubble ? '#10d98e' : '#ff4757';
  tCtx.lineWidth = 2.6;
  tCtx.beginPath(); tCtx.arc(px, py, bubbleR, 0, Math.PI * 2); tCtx.fill(); tCtx.stroke();

  // AI Lookahead Crosshair
  tCtx.strokeStyle = '#a78bfa';
  tCtx.lineWidth = 2;
  tCtx.beginPath();
  tCtx.moveTo(px - 7, py); tCtx.lineTo(px + 7, py);
  tCtx.moveTo(px, py - 7); tCtx.lineTo(px, py + 7);
  tCtx.stroke();

  // Top-left HUD Overlay inside canvas
  tCtx.fillStyle = 'rgba(7, 13, 23, 0.80)';
  tCtx.fillRect(10, 10, 238, 52);
  tCtx.strokeStyle = s.beam_enabled ? '#10d98e' : '#ff4757';
  tCtx.lineWidth = 1.5;
  tCtx.strokeRect(10, 10, 238, 52);
  tCtx.fillStyle = s.beam_enabled ? '#10d98e' : '#ff4757';
  tCtx.font = 'bold 14px sans-serif';
  tCtx.fillText(s.beam_enabled ? 'LINAC BEAM: ACTIVE (ON)' : 'LINAC BEAM: LATCHED OFF', 20, 31);
  tCtx.fillStyle = '#c8daf0';
  tCtx.font = '11px monospace';
  tCtx.fillText('State: ' + s.interlock_state, 20, 50);
}

function drawJitterChart(samples) {
  const W = jitterCanvas.width;
  const H = jitterCanvas.height;
  jCtx.clearRect(0, 0, W, H);
  if (!samples || samples.length < 2) return;

  const maxVal = Math.max(120, ...samples, 50);
  // 500 us deadline ceiling line if visible
  jCtx.strokeStyle = 'rgba(56, 189, 248, 0.14)';
  jCtx.lineWidth = 1;
  for (let i = 1; i <= 3; i++) {
    const y = (H * i) / 4;
    jCtx.beginPath(); jCtx.moveTo(0, y); jCtx.lineTo(W, y); jCtx.stroke();
  }

  jCtx.beginPath();
  jCtx.strokeStyle = '#38bdf8';
  jCtx.lineWidth = 2;
  for (let i = 0; i < samples.length; i++) {
    const x = (i / (samples.length - 1)) * (W - 12) + 6;
    const y = H - 14 - (Math.min(samples[i], maxVal) / maxVal) * (H - 28);
    if (i === 0) jCtx.moveTo(x, y);
    else jCtx.lineTo(x, y);
  }
  jCtx.stroke();

  jCtx.fillStyle = '#8ea5c4';
  jCtx.font = '10px monospace';
  jCtx.fillText('Scale: 0 - ' + maxVal.toFixed(0) + ' us (500 Hz = 2000 us period)', 8, 13);
}

function updateUI(s) {
  latestState = s;
  const beamPill = document.getElementById('beamPill');
  if (s.beam_enabled) {
    beamPill.className = 'pill on';
    beamPill.textContent = 'BEAM ON (SAFE)';
  } else if (s.interlock_state === 'WARMUP_CALIBRATING' || s.interlock_state === 'MANUAL_HOLD' || s.interlock_state === 'DOSE_COMPLETE') {
    beamPill.className = 'pill warn';
    beamPill.textContent = s.interlock_state;
  } else {
    beamPill.className = 'pill off';
    beamPill.textContent = 'INTERLOCK: ' + s.interlock_state;
  }

  const scenPill = document.getElementById('scenarioPill');
  scenPill.textContent = 'SCENARIO: ' + s.scenario;
  scenPill.className = (s.scenario === 'NORMAL_BREATHING') ? 'pill' : 'pill warn';

  const chainPill = document.getElementById('chainPill');
  chainPill.className = s.audit_chain_valid ? 'pill on' : 'pill off';
  chainPill.textContent = s.audit_chain_valid ? 'AUDIT CHAIN VERIFIED' : 'AUDIT TAMPER ALERT';

  document.getElementById('mRadius').textContent = s.conformal_radius_mm.toFixed(2) + ' mm';
  document.getElementById('mRadius').className = 'val ' + (s.conformal_radius_mm <= 3.4 ? 'green' : 'red');
  document.getElementById('mCoverage').textContent = s.conformal_coverage_pct.toFixed(1) + '%';
  document.getElementById('mAlpha').textContent = 'ACI alpha_t = ' + s.alpha_t.toFixed(3);
  document.getElementById('mTrackErr').textContent = s.tracking_error_mm.toFixed(2) + ' mm';
  document.getElementById('mTripLat').textContent = s.last_trip_latency_us.toFixed(1) + ' us';
  document.getElementById('mTrips').textContent =
    'Trips: ' + s.total_trips + ' (Conf:' + s.conformal_trips + ' WD:' + s.watchdog_trips + ' Clmp:' + s.plausibility_trips + ')';

  document.getElementById('vTumorDose').textContent = s.tumor_dose_gy.toFixed(3) + ' / 2.000 Gy';
  document.getElementById('bTumorDose').style.width = Math.min(100, (s.tumor_dose_gy / 2.0) * 100).toFixed(1) + '%';
  document.getElementById('vHealthyDose').textContent = s.healthy_dose_gy.toFixed(4) + ' Gy';
  document.getElementById('bHealthyDose').style.width = Math.min(100, (s.healthy_dose_gy / 0.15) * 100).toFixed(1) + '%';
  document.getElementById('vNaiveDose').textContent = s.naive_healthy_dose_gy.toFixed(4) + ' Gy prevented';
  document.getElementById('bNaiveDose').style.width = Math.min(100, (s.naive_healthy_dose_gy / 0.15) * 100).toFixed(1) + '%';

  document.getElementById('mJitter').textContent = s.last_jitter_us.toFixed(1) + ' / ' + s.p99_jitter_us.toFixed(1) + ' us';
  document.getElementById('mMaxJitter').textContent =
    'Max: ' + s.max_jitter_us.toFixed(1) + ' us | AI Infer: ' + s.ml_inference_us.toFixed(1) + ' us';
  document.getElementById('mTicks').textContent = s.vital_ticks + ' / ' + s.deadline_misses;
  document.getElementById('mTicks').className = 'val ' + (s.deadline_misses === 0 ? 'green' : 'amber');

  document.getElementById('pidVital').textContent = s.pids.interlock;
  document.getElementById('pidSim').textContent = s.pids.sim;
  document.getElementById('pidMl').textContent = s.pids.ml;
  document.getElementById('pidSup').textContent = s.pids.supervisor;
  document.getElementById('mRestarts').textContent =
    'ML RESTARTS: ' + s.ml_restart_count + (s.last_ml_recovery_ms > 0 ? ' (' + s.last_ml_recovery_ms.toFixed(0) + 'ms)' : '');

  const stMl = document.getElementById('stMl');
  stMl.innerHTML = s.ml_alive
    ? '<span class="badge-sm ok">ONLINE</span>'
    : '<span class="badge-sm dead">RECOVERING</span>';

  const stStorm = document.getElementById('stStorm');
  stStorm.textContent = s.cpu_storm_active ? 'CPU STORM' : 'NOMINAL';
  stStorm.className = 'badge-sm ' + (s.cpu_storm_active ? 'dead' : 'ok');

  document.getElementById('mChainHash').textContent = s.audit_chain_hash;

  const logEl = document.getElementById('auditLog');
  let html = '';
  for (let i = s.audit.length - 1; i >= 0; i--) {
    const e = s.audit[i];
    html += '<div class="audit-row sev' + e.sev + '">#' + e.seq + ' [' + e.hash.slice(-6) + '] ' + e.msg + '</div>';
  }
  logEl.innerHTML = html;

  drawTumorScene(s);
  drawJitterChart(s.jitter_history);
}

async function poll() {
  try {
    const r = await fetch('/api/state', { cache: 'no-store' });
    if (r.ok) {
      const data = await r.json();
      updateUI(data);
    }
  } catch (e) {
    // Retry on next frame
  }
  setTimeout(poll, 55); // ~18 Hz crisp live telemetry
}
poll();
</script>
</body>
</html>
)ONCOUI";

} // namespace oncobeam

#endif // ONCOBEAM_HMI_UI_HPP
