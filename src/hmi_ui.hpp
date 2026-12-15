#ifndef ONCOBEAM_HMI_UI_HPP
#define ONCOBEAM_HMI_UI_HPP

namespace oncobeam {

// Human-first clinical console served by the QNX io-sock HTTP server (hmi_server.cpp).
// Zero external dependencies: works fully offline on the QNX target.
inline constexpr const char* kHospitalConsoleHtml = R"ONCOUI(<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width, initial-scale=1.0">
<title>OncoBeam-QNX | Radiotherapy Safety Console</title>
<link rel="icon" href="data:,">
<style>
  :root {
    --bg: #f3f6fb;
    --surface: #ffffff;
    --soft: #f7f9fc;
    --line: #e2e8f0;
    --text: #0f1f33;
    --muted: #5b6b80;
    --teal: #0e7c86;
    --blue: #2563eb;
    --green: #15803d;
    --green-bg: #eaf7ef;
    --green-line: #bfe6cd;
    --amber: #b45309;
    --amber-bg: #fff6e8;
    --amber-line: #f8d9a8;
    --red: #c81e1e;
    --red-bg: #fdefef;
    --red-line: #f5c6c6;
    --indigo: #4338ca;
    --indigo-bg: #eef0ff;
    --indigo-line: #cdd2fb;
    --purple: #7c3aed;
    --shadow: 0 1px 2px rgba(15, 31, 51, 0.05), 0 10px 28px rgba(15, 31, 51, 0.07);
    --radius: 16px;
  }
  * { box-sizing: border-box; margin: 0; padding: 0; }
  [hidden] { display: none !important; }
  body {
    font-family: "Segoe UI", system-ui, -apple-system, Roboto, "Helvetica Neue", Arial, sans-serif;
    background: var(--bg);
    color: var(--text);
    line-height: 1.45;
    min-height: 100vh;
    -webkit-font-smoothing: antialiased;
  }
  button { font-family: inherit; }
  button:focus-visible, input:focus-visible + .slider, summary:focus-visible {
    outline: 3px solid rgba(37, 99, 235, 0.45);
    outline-offset: 2px;
  }
  .mono { font-family: ui-monospace, "Cascadia Mono", Consolas, Menlo, monospace; }

  /* ---------- Top bar ---------- */
  .topbar {
    position: sticky; top: 0; z-index: 30;
    display: flex; justify-content: space-between; align-items: center; gap: 16px; flex-wrap: wrap;
    padding: 12px 28px;
    background: rgba(255, 255, 255, 0.94);
    backdrop-filter: blur(8px);
    border-bottom: 1px solid var(--line);
  }
  .brand { display: flex; align-items: center; gap: 14px; }
  .logo {
    width: 44px; height: 44px; border-radius: 13px;
    display: grid; place-items: center;
    background: linear-gradient(135deg, #0e7c86, #2563eb);
    color: #fff; font-size: 24px; font-weight: 800;
    box-shadow: 0 6px 16px rgba(37, 99, 235, 0.28);
  }
  h1 { font-size: 21px; font-weight: 750; letter-spacing: -0.2px; }
  h1 span { color: var(--teal); }
  .tagline { font-size: 13px; color: var(--muted); }
  .top-actions { display: flex; align-items: center; gap: 14px; flex-wrap: wrap; }
  .conn {
    display: inline-flex; align-items: center; gap: 8px;
    padding: 6px 13px; border-radius: 999px;
    font-size: 13px; font-weight: 600;
    border: 1px solid var(--line); background: var(--soft); color: var(--muted);
  }
  .conn i { width: 9px; height: 9px; border-radius: 50%; background: #94a3b8; }
  .conn.live { color: var(--green); background: var(--green-bg); border-color: var(--green-line); }
  .conn.live i { background: #16a34a; animation: pulse 1.8s infinite; }
  .conn.lost { color: var(--amber); background: var(--amber-bg); border-color: var(--amber-line); }
  .conn.lost i { background: #f59e0b; }
  @keyframes pulse {
    0% { box-shadow: 0 0 0 0 rgba(22, 163, 74, 0.45); }
    70% { box-shadow: 0 0 0 8px rgba(22, 163, 74, 0); }
    100% { box-shadow: 0 0 0 0 rgba(22, 163, 74, 0); }
  }
  .switch { display: inline-flex; align-items: center; gap: 9px; cursor: pointer; font-size: 13px; font-weight: 600; color: var(--muted); user-select: none; }
  .switch input { position: absolute; opacity: 0; width: 1px; height: 1px; }
  .slider { width: 38px; height: 22px; border-radius: 999px; background: #cbd5e1; position: relative; transition: background 0.2s; }
  .slider::after { content: ""; position: absolute; top: 3px; left: 3px; width: 16px; height: 16px; border-radius: 50%; background: #fff; box-shadow: 0 1px 3px rgba(0,0,0,0.2); transition: transform 0.2s; }
  .switch input:checked + .slider { background: var(--teal); }
  .switch input:checked + .slider::after { transform: translateX(16px); }
  .icon-btn {
    width: 36px; height: 36px; border-radius: 50%;
    border: 1px solid var(--line); background: var(--surface);
    color: var(--teal); font-size: 16px; font-weight: 800; cursor: pointer;
  }
  .icon-btn:hover { border-color: var(--teal); background: #eef8f9; }

  /* ---------- Page wrapper ---------- */
  .wrap { max-width: 1500px; margin: 0 auto; padding: 0 20px; }
  .story {
    display: flex; gap: 14px; align-items: flex-start;
    margin-top: 16px; padding: 14px 18px;
    background: linear-gradient(90deg, #e7f4f5, #edf2ff);
    border: 1px solid #d3e5ec; border-radius: var(--radius);
    font-size: 14.5px; color: #1e3a4c;
  }
  .story-icon { font-size: 26px; line-height: 1; }
  .offline {
    margin-top: 12px; padding: 12px 18px;
    background: var(--amber-bg); border: 1px solid var(--amber-line); color: var(--amber);
    border-radius: 12px; font-weight: 600; font-size: 14px;
  }

  /* ---------- Layout ---------- */
  .layout {
    display: grid; grid-template-columns: repeat(12, minmax(0, 1fr)); gap: 16px;
    margin: 16px 0 12px;
  }
  .card {
    background: var(--surface); border: 1px solid var(--line);
    border-radius: var(--radius); box-shadow: var(--shadow);
    padding: 18px;
  }
  .card-head { display: flex; justify-content: space-between; align-items: baseline; gap: 10px; flex-wrap: wrap; margin-bottom: 12px; }
  .card-head h3 { font-size: 16px; font-weight: 700; }
  .hint { font-size: 12.5px; color: var(--muted); }
  .hero { grid-column: 1 / -1; }
  .patient { grid-column: span 7; grid-row: span 2; display: flex; flex-direction: column; }
  .controls { grid-column: span 5; }
  .score { grid-column: span 5; }
  .timeline-card { grid-column: span 7; }
  .why { grid-column: span 5; }
  .eng { grid-column: 1 / -1; }
  @media (max-width: 1100px) {
    .patient, .controls, .score, .timeline-card, .why { grid-column: 1 / -1; grid-row: auto; }
    .canvas-fill { min-height: 0; aspect-ratio: 16 / 11; flex: none; }
  }
  @media (max-height: 820px) and (min-width: 1101px) {
    .topbar { padding: 8px 24px; }
    .story { margin-top: 10px; padding: 9px 16px; font-size: 13.5px; }
    .layout { margin-top: 10px; gap: 12px; }
    .hero { padding: 12px 18px; gap: 16px; }
    .hero-icon { width: 54px; height: 54px; font-size: 27px; }
    .hero h2 { font-size: 21px; }
    .hero p { font-size: 14px; }
    .hero-meta { margin-top: 6px; }
    .ring-wrap, .ring { width: 112px; height: 112px; }
    .ring-center b { font-size: 22px; }
    .canvas-fill { min-height: 340px; }
  }

  /* ---------- Status hero ---------- */
  .hero {
    display: grid; grid-template-columns: auto 1fr auto; gap: 20px; align-items: center;
    border-width: 2px; transition: background 0.25s, border-color 0.25s;
  }
  .hero-icon {
    width: 68px; height: 68px; border-radius: 50%;
    display: grid; place-items: center; font-size: 34px;
    background: #fff; box-shadow: 0 4px 14px rgba(15, 31, 51, 0.10);
  }
  .hero-kicker { font-size: 12px; font-weight: 800; letter-spacing: 1.1px; }
  .hero h2 { font-size: 25px; font-weight: 750; letter-spacing: -0.3px; margin: 2px 0 4px; }
  .hero p { font-size: 15px; color: #334155; max-width: 860px; }
  .hero-meta { display: flex; gap: 8px; align-items: center; flex-wrap: wrap; margin-top: 10px; }
  .chip { font-size: 12px; padding: 4px 10px; border-radius: 999px; background: rgba(255,255,255,0.75); border: 1px solid rgba(15,31,51,0.10); color: var(--muted); }
  .hero.safe { background: var(--green-bg); border-color: var(--green-line); }
  .hero.safe .hero-kicker { color: var(--green); }
  .hero.warn { background: var(--amber-bg); border-color: var(--amber-line); }
  .hero.warn .hero-kicker { color: var(--amber); }
  .hero.stop { background: var(--red-bg); border-color: var(--red-line); }
  .hero.stop .hero-kicker { color: var(--red); }
  .hero.stop .hero-icon { animation: attention 1.2s ease-in-out infinite; }
  .hero.done { background: var(--indigo-bg); border-color: var(--indigo-line); }
  .hero.done .hero-kicker { color: var(--indigo); }
  .hero.offline { background: #f1f5f9; border-color: #cbd5e1; }
  .hero.offline .hero-kicker { color: #475569; }
  @keyframes attention { 0%, 100% { transform: scale(1); } 50% { transform: scale(1.07); } }

  .ring-wrap { position: relative; width: 150px; height: 150px; }
  .ring { width: 150px; height: 150px; transform: rotate(-90deg); }
  .ring-bg { fill: none; stroke: rgba(15, 31, 51, 0.08); stroke-width: 11; }
  .ring-fg { fill: none; stroke: var(--teal); stroke-width: 11; stroke-linecap: round; transition: stroke-dashoffset 0.3s linear; }
  .ring-center { position: absolute; inset: 0; display: flex; flex-direction: column; align-items: center; justify-content: center; text-align: center; }
  .ring-center b { font-size: 28px; font-weight: 800; letter-spacing: -0.5px; }
  .ring-center span { font-size: 12.5px; font-weight: 600; color: #334155; }
  .ring-center small { font-size: 11px; color: var(--muted); }

  .btn-primary {
    background: var(--teal); color: #fff; border: none;
    padding: 8px 16px; border-radius: 10px; font-size: 14px; font-weight: 700; cursor: pointer;
    box-shadow: 0 4px 12px rgba(14, 124, 134, 0.28);
  }
  .btn-primary:hover { background: #0b6a73; }
  .btn-primary.big { padding: 12px 22px; font-size: 15px; }

  /* ---------- Patient view ---------- */
  .canvas-box { border-radius: 12px; overflow: hidden; border: 1px solid var(--line); background: #060b11; transition: background 0.2s; }
  .canvas-box.light { background: #f5f6fb; }
  .canvas-fill { position: relative; flex: 1 1 auto; min-height: 410px; }
  #tumorCanvas { position: absolute; inset: 0; display: block; width: 100%; height: 100%; }
  #jitterCanvas { display: block; width: 100%; aspect-ratio: 16 / 6; }
  .view-tabs {
    display: inline-flex; gap: 3px; padding: 3px;
    border-radius: 999px; background: #edf2f8; border: 1px solid var(--line);
  }
  .vtab {
    border: none; background: transparent; color: var(--muted);
    padding: 5px 12px; border-radius: 999px; font-size: 12.5px; font-weight: 700;
    cursor: pointer; transition: background 0.15s, color 0.15s, box-shadow 0.15s;
  }
  .vtab:hover { color: var(--text); }
  .vtab.active {
    background: #ffffff; color: var(--teal);
    box-shadow: 0 1px 4px rgba(15, 31, 51, 0.12);
  }
  .legend { display: flex; flex-wrap: wrap; gap: 8px 16px; margin-top: 12px; font-size: 13px; color: #334155; }
  .lg { display: inline-block; width: 14px; height: 14px; border-radius: 50%; margin-right: 7px; vertical-align: -2px; }
  .lg.tumor { background: radial-gradient(circle, #ef4444 20%, #f97316 65%, #facc15 100%); border: 2px solid #2563eb; }
  .lg.ai { background: #7c3aed; border-radius: 3px; width: 12px; height: 12px; }
  .lg.bubble { background: rgba(22, 163, 74, 0.20); border: 2px solid #16a34a; }
  .lg.beam { background: rgba(245, 158, 11, 0.18); border: 2px dashed #d97706; }
  .lg.heart { background: rgba(220, 38, 38, 0.22); border: 2px solid #dc2626; }
  .patient-note { margin-top: 10px; font-size: 13px; color: var(--muted); }

  /* ---------- Controls ---------- */
  .scenario-grid { display: grid; grid-template-columns: 1fr 1fr; gap: 10px; }
  .scenario {
    position: relative; display: flex; gap: 12px; align-items: flex-start; text-align: left;
    padding: 14px 32px 14px 12px; border-radius: 14px; cursor: pointer;
    border: 1.5px solid var(--line); background: var(--soft); color: var(--text);
    transition: transform 0.08s, box-shadow 0.15s, border-color 0.15s, background 0.15s;
  }
  .scenario:hover { transform: translateY(-1px); box-shadow: 0 8px 18px rgba(15, 31, 51, 0.09); }
  .scenario:active, .scenario.busy { transform: scale(0.98); opacity: 0.8; }
  .scenario .emoji { font-size: 27px; line-height: 1.1; }
  .scenario b { display: block; font-size: 15px; font-weight: 700; margin-bottom: 2px; }
  .scenario small { display: block; font-size: 12.5px; color: var(--muted); line-height: 1.35; }
  .scenario kbd {
    position: absolute; top: 8px; right: 9px;
    font: 700 11px ui-monospace, Consolas, monospace; color: var(--muted);
    border: 1px solid var(--line); border-bottom-width: 2px; border-radius: 6px; padding: 1px 6px; background: #fff;
  }
  .s-cough { background: #f0f7ff; border-color: #cfe1fb; }
  .s-cough:hover { border-color: #2563eb; }
  .s-hack { background: #f6f1ff; border-color: #e0d3fb; }
  .s-hack:hover { border-color: #7c3aed; }
  .s-crash { background: #fff3f2; border-color: #f7d1cd; }
  .s-crash:hover { border-color: #dc2626; }
  .s-storm { background: #fff7ec; border-color: #f8dcb4; }
  .s-storm:hover { border-color: #ea580c; }
  .s-storm.active { background: #ffe9d1; border-color: #ea580c; box-shadow: inset 0 0 0 1px #ea580c; }
  .secondary-row { display: flex; flex-wrap: wrap; align-items: center; gap: 8px; margin-top: 14px; padding-top: 14px; border-top: 1px dashed var(--line); }
  .sec-label { font-size: 13px; font-weight: 600; color: var(--muted); margin-right: 2px; }
  .pill-btn {
    padding: 7px 13px; border-radius: 999px; cursor: pointer;
    border: 1px solid var(--line); background: #fff; color: #1e293b;
    font-size: 13px; font-weight: 600; transition: border-color 0.15s, background 0.15s;
  }
  .pill-btn:hover { border-color: var(--teal); background: #eef8f9; }
  .pill-btn.busy { opacity: 0.7; }
  .pill-btn.reset { margin-left: auto; color: var(--teal); border-color: #b9dfe2; }

  /* ---------- Scoreboard ---------- */
  .score-row { display: grid; grid-template-columns: 172px 1fr 96px; gap: 12px; align-items: center; padding: 10px 0; }
  .score-row + .score-row { border-top: 1px solid var(--line); }
  .score-label b { display: block; font-size: 14px; }
  .score-label small { font-size: 12px; color: var(--muted); }
  .bar { height: 14px; background: #edf1f6; border-radius: 999px; overflow: hidden; }
  .bar-fill { height: 100%; width: 0; border-radius: 999px; transition: width 0.25s linear; }
  .fill-good { background: linear-gradient(90deg, #22c55e, #15803d); min-width: 4px; }
  .fill-bad { background: linear-gradient(90deg, #fb923c, #dc2626); }
  .score-val { font: 800 17px ui-monospace, Consolas, monospace; text-align: right; }
  .score-row.good .score-val { color: var(--green); }
  .score-row.bad .score-val { color: var(--red); }
  .score-caption { font-size: 13px; color: #334155; margin-top: 8px; padding: 10px 12px; background: var(--soft); border-radius: 10px; }
  .trip-chips { display: flex; flex-wrap: wrap; gap: 8px; margin-top: 12px; }
  .tchip { font-size: 12.5px; padding: 5px 11px; border-radius: 999px; background: var(--soft); border: 1px solid var(--line); color: #334155; }
  .tchip b { font-weight: 800; }
  .tchip.total { background: var(--green-bg); border-color: var(--green-line); color: var(--green); }

  /* ---------- Timeline ---------- */
  .timeline { list-style: none; max-height: 330px; overflow-y: auto; padding-right: 4px; }
  .tl-row { display: grid; grid-template-columns: 34px 1fr auto; gap: 10px; align-items: start; padding: 9px 4px; border-bottom: 1px solid #eef2f7; }
  .tl-row:last-child { border-bottom: none; }
  .tl-icon { width: 30px; height: 30px; border-radius: 50%; display: grid; place-items: center; font-size: 15px; background: var(--soft); border: 1px solid var(--line); }
  .tl-text { font-size: 14px; color: #1e293b; }
  .tl-time { font-size: 12px; color: var(--muted); white-space: nowrap; padding-top: 4px; }
  .tl-row.stop .tl-icon { background: var(--red-bg); border-color: var(--red-line); }
  .tl-row.stop .tl-text { color: #7f1d1d; }
  .tl-row.good .tl-icon { background: var(--green-bg); border-color: var(--green-line); }
  .tl-row.warn .tl-icon { background: var(--amber-bg); border-color: var(--amber-line); }
  .tl-row.info .tl-icon { background: #eef4ff; border-color: #d6e2fb; }
  .tl-empty { color: var(--muted); font-size: 14px; padding: 10px 4px; }

  /* ---------- Why QNX ---------- */
  .why-card { display: flex; gap: 12px; align-items: flex-start; padding: 12px; border-radius: 12px; background: var(--soft); border: 1px solid var(--line); }
  .why-card + .why-card { margin-top: 10px; }
  .why-icon { font-size: 24px; line-height: 1.2; }
  .why-card b { display: block; font-size: 14.5px; margin-bottom: 2px; }
  .why-card p { font-size: 13px; color: #334155; }
  .why-card strong { color: var(--teal); }

  /* ---------- Engineering ---------- */
  .eng-grid { display: grid; grid-template-columns: 1fr 1fr; gap: 20px; }
  @media (max-width: 1100px) { .eng-grid { grid-template-columns: 1fr; } }
  .eng h4 { font-size: 13px; font-weight: 700; color: var(--muted); text-transform: uppercase; letter-spacing: 0.6px; margin-bottom: 8px; }
  .ptable { width: 100%; border-collapse: collapse; font-size: 13px; margin-bottom: 14px; }
  .ptable th, .ptable td { text-align: left; padding: 7px 6px; border-bottom: 1px solid #eef2f7; }
  .ptable th { font-size: 11.5px; color: var(--muted); font-weight: 700; text-transform: uppercase; }
  .ptable td:nth-child(2) { font-family: ui-monospace, Consolas, monospace; }
  .badge { font-size: 11.5px; font-weight: 700; padding: 2px 8px; border-radius: 999px; }
  .badge.ok { background: var(--green-bg); color: var(--green); }
  .badge.bad { background: var(--red-bg); color: var(--red); }
  .badge.warn { background: var(--amber-bg); color: var(--amber); }
  .metrics { display: grid; grid-template-columns: 1fr 1fr; gap: 8px; }
  .metrics div { background: var(--soft); border: 1px solid var(--line); border-radius: 10px; padding: 8px 10px; }
  .metrics span { display: block; font-size: 11.5px; color: var(--muted); }
  .metrics b { font: 700 14px ui-monospace, Consolas, monospace; }
  .ledger { margin-top: 12px; border: 1px solid var(--line); border-radius: 10px; padding: 10px 12px; background: var(--soft); }
  .ledger summary { cursor: pointer; font-size: 13px; font-weight: 600; color: #334155; }
  .audit { list-style: none; max-height: 200px; overflow-y: auto; margin-top: 8px; font: 12px ui-monospace, Consolas, monospace; }
  .audit li { padding: 3px 0; border-bottom: 1px dashed #e2e8f0; color: #334155; }
  .audit li.sev2 { color: #b91c1c; }
  .audit li.sev1 { color: #a16207; }
  .shell { margin-top: 10px; font-size: 12px; color: var(--muted); }

  .foot { text-align: center; font-size: 12px; color: var(--muted); padding: 6px 0 26px; }

  /* ---------- Welcome modal ---------- */
  .modal-backdrop { position: fixed; inset: 0; z-index: 50; background: rgba(15, 31, 51, 0.45); backdrop-filter: blur(3px); display: grid; place-items: center; padding: 20px; }
  .modal { background: #fff; border-radius: 20px; padding: 28px; max-width: 580px; width: 100%; box-shadow: 0 30px 60px rgba(15, 31, 51, 0.25); }
  .modal h2 { font-size: 21px; margin-bottom: 16px; }
  .steps { list-style: none; display: grid; gap: 14px; margin-bottom: 22px; }
  .steps li { display: flex; gap: 14px; align-items: flex-start; font-size: 14.5px; color: #334155; }
  .steps li > span { flex: none; width: 30px; height: 30px; border-radius: 50%; display: grid; place-items: center; background: #e7f4f5; color: var(--teal); font-weight: 800; }

  /* ---------- Toasts ---------- */
  .toasts { position: fixed; left: 50%; bottom: 24px; transform: translateX(-50%); z-index: 60; display: flex; flex-direction: column; gap: 8px; align-items: center; pointer-events: none; }
  .toast {
    background: #fff; color: var(--text); font-size: 14px; font-weight: 600;
    padding: 11px 18px; border-radius: 12px; border-left: 5px solid var(--blue);
    box-shadow: 0 12px 28px rgba(15, 31, 51, 0.18);
    opacity: 0; transform: translateY(10px); transition: opacity 0.25s, transform 0.25s;
  }
  .toast.show { opacity: 1; transform: translateY(0); }
  .toast.good { border-left-color: #16a34a; }
  .toast.warn { border-left-color: #f59e0b; }
  .toast.stop { border-left-color: #dc2626; }
  .toast.error { border-left-color: #dc2626; background: #fff5f5; }

  @media (prefers-reduced-motion: reduce) {
    *, *::before, *::after { animation: none !important; transition: none !important; }
  }
  @media (max-width: 700px) {
    .hero { grid-template-columns: 1fr; text-align: left; }
    .ring-wrap { margin: 0 auto; }
    .scenario-grid { grid-template-columns: 1fr; }
    .score-row { grid-template-columns: 1fr 80px; }
    .score-row .bar { grid-column: 1 / -1; grid-row: 2; }
  }
</style>
</head>
<body>
<header class="topbar">
  <div class="brand">
    <div class="logo" aria-hidden="true">+</div>
    <div>
      <h1>OncoBeam<span>-QNX</span></h1>
      <p class="tagline">Radiotherapy safety console &middot; running live on QNX OS 8.0</p>
    </div>
  </div>
  <div class="top-actions">
    <span id="connPill" class="conn"><i></i><b id="connText">Connecting&hellip;</b></span>
    <label class="switch" title="Show process IDs, timing jitter and the raw audit log">
      <input type="checkbox" id="engToggle">
      <span class="slider"></span>
      <span>Engineering details</span>
    </label>
    <button id="helpBtn" class="icon-btn" title="How to use this console (press ?)" aria-label="How to use this console">?</button>
  </div>
</header>

<div class="wrap">
  <section class="story">
    <span class="story-icon" aria-hidden="true">&#x1FAC0;</span>
    <p><strong>What you are watching:</strong> a virtual patient is being treated for a <strong>left-lung tumor sitting right beside the beating heart</strong>.
    As the patient breathes, an AI aims the radiation beam 120&nbsp;ms ahead, and a QNX safety switch turns the beam off within microseconds
    whenever aiming is not safe &mdash; keeping the heart at <strong>0.0000&nbsp;Gy</strong>.</p>
  </section>

  <div id="offlineBanner" class="offline" hidden>&#x26A0;&#xFE0F; Lost connection to the QNX target &mdash; reconnecting&hellip; <span id="offlineAge"></span></div>

  <main class="layout">
    <section id="hero" class="card hero warn" aria-live="polite">
      <div class="hero-icon" id="heroIcon" aria-hidden="true">&#x23F3;</div>
      <div class="hero-text">
        <div class="hero-kicker" id="heroKicker">BEAM STATUS</div>
        <h2 id="heroTitle">Connecting to the treatment machine&hellip;</h2>
        <p id="heroDetail">Waiting for live data from the QNX target.</p>
        <div class="hero-meta">
          <span class="chip" id="heroScenario">Breathing: &mdash;</span>
          <span class="chip mono" id="heroTech">state: &mdash;</span>
          <button id="newTreatmentBtn" class="btn-primary" hidden>Start new treatment</button>
        </div>
      </div>
      <div class="ring-wrap" title="How much of the prescribed radiation dose the tumor has received">
        <svg viewBox="0 0 120 120" class="ring" aria-hidden="true">
          <circle cx="60" cy="60" r="50" class="ring-bg"></circle>
          <circle cx="60" cy="60" r="50" class="ring-fg" id="ringFg" stroke-dasharray="314.16" stroke-dashoffset="314.16"></circle>
        </svg>
        <div class="ring-center">
          <b id="ringPct">0%</b>
          <span id="ringDose">0.00 / 2.00 Gy</span>
          <small>treatment progress</small>
        </div>
      </div>
    </section>

    <section class="card patient">
      <div class="card-head">
        <div>
          <h3>Live patient view</h3>
          <span class="hint" id="viewSubtitle">Clinical tumor scan &middot; robotic LINAC MLC tracking left-lung tumor beside heart</span>
        </div>
        <div class="view-tabs" role="tablist" aria-label="Imaging view">
          <button id="tabClinical" class="vtab active" role="tab" aria-selected="true" data-view="clinical">&#x1F3AF; Tumor Scan</button>
          <button id="tabXray" class="vtab" role="tab" aria-selected="false" data-view="xray">&#x1FA7B; X-Ray + PET-CT</button>
          <button id="tabAnatomy" class="vtab" role="tab" aria-selected="false" data-view="anatomy">&#x1FAC0; Anatomy</button>
        </div>
      </div>
      <div id="patientCanvasBox" class="canvas-box canvas-fill"><canvas id="tumorCanvas" aria-label="Live robotic LINAC tumor tracking view over clinical tumor scan, frontal chest X-Ray, and anatomical thorax"></canvas></div>
      <div class="legend">
        <span><i class="lg tumor"></i>Left-lung tumor (GTV + fiducials)</span>
        <span><i class="lg ai"></i>AI prediction (120 ms ahead)</span>
        <span><i class="lg bubble"></i>Safety bubble (AI uncertainty)</span>
        <span><i class="lg beam"></i>Robotic MLC beam</span>
        <span><i class="lg heart"></i>Heart (Organ at Risk &middot; 0 Gy)</span>
      </div>
      <p class="patient-note">Standard radiology front view (patient&rsquo;s right <strong>R</strong> on left, patient&rsquo;s left <strong>L</strong> on right). Switch live between <strong>Tumor Scan (Robotic MLC)</strong>, <strong>X-Ray + PET-CT</strong>, and <strong>Anatomy</strong> anytime.</p>
    </section>

    <section class="card controls">
      <div class="card-head">
        <h3>Try it yourself</h3>
        <span class="hint">Click a scenario, then watch the patient view</span>
      </div>
      <div class="scenario-grid">
        <button class="scenario s-cough" id="btnCough" data-fault="cough">
          <span class="emoji" aria-hidden="true">&#x1F62E;&#x200D;&#x1F4A8;</span>
          <span><b>Make the patient cough</b><small>The tumor jolts 18 mm. Watch the beam stop instantly, then resume.</small></span>
          <kbd>1</kbd>
        </button>
        <button class="scenario s-hack" id="btnSpoof" data-fault="spoof">
          <span class="emoji" aria-hidden="true">&#x1F575;&#xFE0F;</span>
          <span><b>Hack the AI</b><small>The AI reports fake tumor positions. QNX refuses to trust it.</small></span>
          <kbd>2</kbd>
        </button>
        <button class="scenario s-crash" id="btnKill" data-fault="kill_ml">
          <span class="emoji" aria-hidden="true">&#x1F4A5;</span>
          <span><b>Crash the AI</b><small>We really kill the AI program. The beam stops and the AI restarts itself.</small></span>
          <kbd>3</kbd>
        </button>
        <button class="scenario s-storm" id="btnStorm" data-fault="cpu_storm">
          <span class="emoji" aria-hidden="true">&#x1F525;</span>
          <span><b id="stormTitle">Overload the computer</b><small id="stormSub">Flood the CPU with busy work. The safety switch still checks every 2 ms.</small></span>
          <kbd>4</kbd>
        </button>
      </div>
      <div class="secondary-row">
        <span class="sec-label">Breathing:</span>
        <button class="pill-btn" id="btnNormal" data-fault="normal">&#x1F60C; Normal</button>
        <button class="pill-btn" id="btnDrift" data-fault="baseline_shift">&#x2195;&#xFE0F; Slow drift</button>
        <button class="pill-btn" id="btnRapid" data-fault="rapid">&#x1F4A8; Fast &amp; shallow</button>
        <button class="pill-btn reset" id="btnReset" data-fault="reset">&#x1F504; Restart session</button>
      </div>
    </section>

    <section class="card score">
      <div class="card-head">
        <h3>Protection scoreboard</h3>
        <span class="hint">Radiation that reached healthy tissue</span>
      </div>
      <div class="score-row good">
        <div class="score-label"><b>With OncoBeam-QNX</b><small>QNX safety switch active</small></div>
        <div class="bar"><div id="barSafe" class="bar-fill fill-good"></div></div>
        <div class="score-val" id="healthyVal">0.0000 Gy</div>
      </div>
      <div class="score-row bad">
        <div class="score-label"><b>Ordinary AI</b><small>no safety net (what would have happened)</small></div>
        <div class="bar"><div id="barNaive" class="bar-fill fill-bad"></div></div>
        <div class="score-val" id="naiveVal">0.0000 Gy</div>
      </div>
      <p class="score-caption" id="scoreCaption">Whenever the beam is paused, we also calculate how much radiation an unprotected system would have sent into healthy tissue instead.</p>
      <div class="trip-chips">
        <span class="tchip total">Beam stopped <b id="tripTotal">0</b> times to protect the patient</span>
        <span class="tchip">&#x1F62E;&#x200D;&#x1F4A8; movement <b id="tripMove">0</b></span>
        <span class="tchip">&#x1F575;&#xFE0F; impossible AI answer <b id="tripHack">0</b></span>
        <span class="tchip">&#x1F4A5; AI went silent <b id="tripCrash">0</b></span>
      </div>
    </section>

    <section class="card timeline-card">
      <div class="card-head">
        <h3>What just happened</h3>
        <span class="hint">Every safety decision, explained in plain words (newest first)</span>
      </div>
      <ol id="timeline" class="timeline"><li class="tl-empty">Waiting for the first events&hellip;</li></ol>
    </section>

    <section class="card why">
      <div class="card-head">
        <h3>Why QNX makes this safe</h3>
        <span class="hint">Live proof from the running system</span>
      </div>
      <div class="why-card">
        <span class="why-icon" aria-hidden="true">&#x1F6E1;&#xFE0F;</span>
        <div><b>The AI can crash. The safety switch can't.</b>
        <p>The AI and the beam switch are separate, isolated QNX processes. AI restarts so far: <strong id="whyRestarts">0</strong> &middot; safety switch still running as process <strong id="whyVitalPid">&mdash;</strong>.</p></div>
      </div>
      <div class="why-card">
        <span class="why-icon" aria-hidden="true">&#x23F1;&#xFE0F;</span>
        <div><b>Guaranteed timing, even under heavy load.</b>
        <p>The beam is checked every 2 ms at the highest fixed priority. Checks so far: <strong id="whyTicks">0</strong> &middot; missed deadlines: <strong id="whyMisses">0</strong>.</p></div>
      </div>
      <div class="why-card">
        <span class="why-icon" aria-hidden="true">&#x1F9FE;</span>
        <div><b>Every decision is provable.</b>
        <p>Each event is chained into a tamper-evident log and written to QNX slog2. Log integrity: <strong id="whyChain">checking&hellip;</strong></p></div>
      </div>
    </section>

    <section id="engPanel" class="card eng" hidden>
      <div class="card-head">
        <h3>Engineering details</h3>
        <span class="hint">Real-time QNX process table, jitter oscilloscope, and SHA-256 audit log</span>
      </div>
      <div class="eng-grid">
        <div>
          <h4>QNX processes (pidin)</h4>
          <table class="ptable">
            <thead><tr><th>Role</th><th>PID</th><th>Priority</th><th>Status</th></tr></thead>
            <tbody>
              <tr><td>beam-interlock &middot; /dev/linac/beam</td><td id="pidVital">&mdash;</td><td>60 (fixed, mlock)</td><td><span id="stVital" class="badge ok">isolated</span></td></tr>
              <tr><td>patient-sim &middot; /oncobeam_shm</td><td id="pidSim">&mdash;</td><td>35</td><td><span class="badge ok">200 Hz</span></td></tr>
              <tr><td>ml-predictor &middot; conformal AI</td><td id="pidMl">&mdash;</td><td>20 (RO SHM, jailed)</td><td><span id="stMl" class="badge ok">online</span></td></tr>
              <tr><td>supervisor + web console</td><td id="pidSup">&mdash;</td><td>10</td><td><span id="stStorm" class="badge ok">nominal</span></td></tr>
            </tbody>
          </table>
          <div class="metrics">
            <div><span>Safety bubble radius (q<sub>t</sub>)</span><b id="mRadius">&mdash;</b></div>
            <div><span>Empirical conformal coverage</span><b id="mCoverage">&mdash;</b></div>
            <div><span>ACI miscoverage &alpha;<sub>t</sub></span><b id="mAlpha">&mdash;</b></div>
            <div><span>Beam-to-tumor tracking error</span><b id="mTrackErr">&mdash;</b></div>
            <div><span>Cutoff latency last / max</span><b id="mTripLat">&mdash;</b></div>
            <div><span>AI inference time</span><b id="mInfer">&mdash;</b></div>
            <div><span>Loop jitter last / p99 / max</span><b id="mJitter">&mdash;</b></div>
            <div><span>Vital ticks / deadline misses</span><b id="mTicks">&mdash;</b></div>
          </div>
        </div>
        <div>
          <h4>500 Hz safety loop timing jitter (ClockCycles)</h4>
          <div class="canvas-box"><canvas id="jitterCanvas" aria-label="Timing jitter of the 500 Hz safety loop"></canvas></div>
          <details class="ledger">
            <summary>Technical audit log (FIPS 180-4 SHA-256 chain) &middot; <span id="mChainHash" class="mono">sha256:&mdash;</span></summary>
            <ol id="auditLog" class="audit"></ol>
          </details>
          <p class="shell mono">cat /dev/linac/beam &middot; pidin -p QNX-hackathon -F "%a %b %N %p %H" &middot; slog2info -b oncobeam_vital</p>
        </div>
      </div>
    </section>
  </main>

  <footer class="foot">OncoBeam-QNX &middot; research &amp; demonstration software, not a medical device &middot; QNX OS 8.0 &middot; MIT License</footer>
</div>

<div id="welcome" class="modal-backdrop" hidden>
  <div class="modal" role="dialog" aria-modal="true" aria-labelledby="welcomeTitle">
    <h2 id="welcomeTitle">Welcome &#x1F44B; Here's how to use this in 60 seconds</h2>
    <ol class="steps">
      <li><span>1</span><div><b>Watch.</b> The blue circle is a lung tumor moving as the patient breathes. A green glow means the radiation beam is on and on target.</div></li>
      <li><span>2</span><div><b>Click a scenario.</b> Make the patient cough, hack the AI, crash the AI, or overload the computer (or press keys 1&ndash;4).</div></li>
      <li><span>3</span><div><b>See the patient protected.</b> The beam switches off in microseconds, the scoreboard keeps healthy tissue at 0.0000&nbsp;Gy, and the timeline explains what happened.</div></li>
    </ol>
    <button id="welcomeStart" class="btn-primary big">Start watching</button>
  </div>
</div>

<div id="toasts" class="toasts" aria-live="polite"></div>

<script>
'use strict';
const $ = (id) => document.getElementById(id);
const PRESCRIBED_DEFAULT = 2.0;
const PTV_DEFAULT = 3.4;
const RING_LEN = 314.16;
const POLL_MS = 70;

const tumorCanvas = $('tumorCanvas');
const tCtx = tumorCanvas.getContext('2d');
const jitterCanvas = $('jitterCanvas');
const jCtx = jitterCanvas.getContext('2d');

const trail = [];
const MAX_TRAIL = 60;
let latest = null;
let lastOkMs = 0;
let everConnected = false;
let failCount = 0;
let lastAuditSeq = -1;
let lastTimelineRenderMs = 0;

// Embedded clinical imaging plates served offline by QNX (/clinical.jpg, /xray.jpg, /anatomy.jpg)
const clinicalImg = new Image();
let clinicalReady = false;
clinicalImg.onload = () => { clinicalReady = true; if (latest) drawPatient(latest); };
clinicalImg.src = '/clinical.jpg';

const xrayImg = new Image();
let xrayReady = false;
xrayImg.onload = () => { xrayReady = true; if (latest) drawPatient(latest); };
xrayImg.src = '/xray.jpg';

const anatomyImg = new Image();
let anatomyReady = false;
anatomyImg.onload = () => { anatomyReady = true; if (latest) drawPatient(latest); };
anatomyImg.src = '/anatomy.jpg';

const savedView = load('oncobeam_view');
let viewMode = (savedView === 'xray' || savedView === 'anatomy' || savedView === 'clinical') ? savedView : 'clinical';
function applyViewMode(mode) {
  viewMode = (mode === 'xray' || mode === 'anatomy') ? mode : 'clinical';
  store('oncobeam_view', viewMode);
  trail.length = 0;
  const isClin = viewMode === 'clinical';
  const isXray = viewMode === 'xray';
  const isAnat = viewMode === 'anatomy';
  $('tabClinical').classList.toggle('active', isClin);
  $('tabClinical').setAttribute('aria-selected', isClin ? 'true' : 'false');
  $('tabXray').classList.toggle('active', isXray);
  $('tabXray').setAttribute('aria-selected', isXray ? 'true' : 'false');
  $('tabAnatomy').classList.toggle('active', isAnat);
  $('tabAnatomy').setAttribute('aria-selected', isAnat ? 'true' : 'false');
  $('patientCanvasBox').classList.toggle('light', isAnat);
  setText('viewSubtitle', isClin
    ? 'Clinical tumor scan \u00B7 robotic LINAC MLC tracking left-lung tumor beside heart'
    : (isXray
      ? 'Frontal Chest X-Ray + live PET-CT tumor \u00B7 left lung beside beating heart'
      : 'Front view (anterior coronal) \u00B7 left-lung tumor beside the beating heart'));
  if (latest) drawPatient(latest);
}
$('tabClinical').addEventListener('click', () => applyViewMode('clinical'));
$('tabXray').addEventListener('click', () => applyViewMode('xray'));
$('tabAnatomy').addEventListener('click', () => applyViewMode('anatomy'));
applyViewMode(viewMode);

const reduceMotion = (typeof window.matchMedia === 'function')
  ? window.matchMedia('(prefers-reduced-motion: reduce)').matches
  : false;

const FAULT_TOASTS = {
  cough: ['\u{1F62E}\u200D\u{1F4A8} Cough injected \u2014 watch the beam stop in the patient view.', 'stop'],
  spoof: ['\u{1F575}\uFE0F AI hacked \u2014 it is now sending fake positions. Watch QNX reject them.', 'stop'],
  kill_ml: ['\u{1F4A5} Real kill -9 sent to the AI process \u2014 watch it restart automatically.', 'stop'],
  baseline_shift: ['\u2195\uFE0F Breathing is drifting by 6.8 mm \u2014 the AI adapts.', 'warn'],
  rapid: ['\u{1F4A8} Fast, shallow breathing started.', 'warn'],
  normal: ['\u{1F60C} Breathing back to normal.', 'good'],
  reset: ['\u{1F504} New treatment session started.', 'good']
};

function num(v, d) { return (typeof v === 'number' && isFinite(v)) ? v : d; }
function clamp(v, lo, hi) { return v < lo ? lo : (v > hi ? hi : v); }
function store(key, val) { try { localStorage.setItem(key, val); } catch (e) { /* storage unavailable */ } }
function load(key) { try { return localStorage.getItem(key); } catch (e) { return null; } }
function setText(id, text) { const el = $(id); if (el && el.textContent !== text) el.textContent = text; }

/* ---------------- Toasts ---------------- */
function toast(msg, kind) {
  const box = $('toasts');
  const el = document.createElement('div');
  el.className = 'toast ' + (kind || 'info');
  el.textContent = msg;
  box.appendChild(el);
  while (box.children.length > 3) box.removeChild(box.firstChild);
  requestAnimationFrame(() => el.classList.add('show'));
  setTimeout(() => {
    el.classList.remove('show');
    setTimeout(() => { if (el.parentNode) el.parentNode.removeChild(el); }, 350);
  }, 3400);
}

/* ---------------- Fault buttons ---------------- */
async function sendFault(type, btn) {
  if (btn) {
    btn.classList.add('busy');
    setTimeout(() => btn.classList.remove('busy'), 450);
  }
  const stormWasOn = !!(latest && latest.cpu_storm_active);
  try {
    const r = await fetch('/api/fault?type=' + encodeURIComponent(type), { method: 'POST', cache: 'no-store' });
    if (!r.ok) throw new Error('HTTP ' + r.status);
    if (type === 'cpu_storm') {
      if (stormWasOn) toast('\u{1F9CA} CPU overload stopped.', 'good');
      else toast('\u{1F525} CPU flooded with busy work \u2014 the safety switch keeps perfect time.', 'warn');
    } else if (FAULT_TOASTS[type]) {
      toast(FAULT_TOASTS[type][0], FAULT_TOASTS[type][1]);
    }
  } catch (e) {
    toast('\u26A0\uFE0F Could not reach the QNX target. Is OncoBeam-QNX running?', 'error');
  }
}

document.querySelectorAll('[data-fault]').forEach((btn) => {
  btn.addEventListener('click', () => sendFault(btn.getAttribute('data-fault'), btn));
});
$('newTreatmentBtn').addEventListener('click', () => sendFault('reset', $('newTreatmentBtn')));

/* ---------------- Welcome, help, engineering toggle ---------------- */
function showWelcome(show) { $('welcome').hidden = !show; if (show) $('welcomeStart').focus(); }
$('welcomeStart').addEventListener('click', () => { store('oncobeam_welcome_seen', '1'); showWelcome(false); });
$('helpBtn').addEventListener('click', () => showWelcome(true));
$('welcome').addEventListener('click', (e) => { if (e.target === $('welcome')) { store('oncobeam_welcome_seen', '1'); showWelcome(false); } });
if (load('oncobeam_welcome_seen') !== '1') showWelcome(true);

const engToggle = $('engToggle');
engToggle.checked = load('oncobeam_eng') === '1';
$('engPanel').hidden = !engToggle.checked;
engToggle.addEventListener('change', () => {
  $('engPanel').hidden = !engToggle.checked;
  store('oncobeam_eng', engToggle.checked ? '1' : '0');
  lastAuditSeq = -1;
  if (latest) updateUI(latest);
});

document.addEventListener('keydown', (e) => {
  if (e.ctrlKey || e.metaKey || e.altKey) return;
  const tag = (e.target && e.target.tagName) ? e.target.tagName.toLowerCase() : '';
  if (tag === 'input' || tag === 'textarea') return;
  if (e.key === 'Escape' && !$('welcome').hidden) { store('oncobeam_welcome_seen', '1'); showWelcome(false); return; }
  if (e.key === '?') { showWelcome($('welcome').hidden); return; }
  const map = { '1': 'btnCough', '2': 'btnSpoof', '3': 'btnKill', '4': 'btnStorm' };
  if (map[e.key] && $('welcome').hidden) { const b = $(map[e.key]); sendFault(b.getAttribute('data-fault'), b); }
});

/* ---------------- Plain-language status ---------------- */
function scenarioLabel(sc) {
  switch (sc) {
    case 'NORMAL_BREATHING': return 'Breathing: calm and normal';
    case 'PATIENT_COUGH': return 'Breathing: patient is coughing';
    case 'BASELINE_SHIFT': return 'Breathing: slowly drifting';
    case 'RAPID_SHALLOW': return 'Breathing: fast and shallow';
    default: return 'Breathing: \u2014';
  }
}

function heroFor(s) {
  const ptv = num(s.ptv_margin_mm, PTV_DEFAULT);
  const r = num(s.conformal_radius_mm, 0);
  const lat = num(s.last_trip_latency_us, 0);
  switch (s.interlock_state) {
    case 'BEAM_ON':
      return { cls: 'safe', icon: '\u2705', kicker: 'BEAM ON \u00B7 TREATING',
        title: 'Treating safely \u2014 the beam is locked on the tumor',
        detail: 'The AI predicts where the tumor will be 120 ms from now. Its safety bubble (' + r.toFixed(2) +
          ' mm) fits inside the ' + ptv.toFixed(1) + ' mm safe zone, so the radiation beam is allowed on.' };
    case 'WARMUP_CALIBRATING':
      return { cls: 'warn', icon: '\u23F3', kicker: 'GETTING READY',
        title: 'Getting ready \u2014 learning the patient\u2019s breathing',
        detail: 'The AI watches the first breaths before the beam is allowed on. This takes about a second.' };
    case 'TRIP_CONFORMAL_MARGIN': {
      const cough = s.scenario === 'PATIENT_COUGH';
      return { cls: 'stop', icon: '\u{1F6D1}', kicker: 'BEAM OFF \u00B7 PATIENT PROTECTED',
        title: cough ? 'Beam paused \u2014 the patient coughed' : 'Beam paused \u2014 the tumor moved outside the safe zone',
        detail: (cough ? 'The cough jolted the tumor. ' : 'The tumor moved unexpectedly. ') +
          'The AI\u2019s uncertainty grew to ' + r.toFixed(1) + ' mm (limit ' + ptv.toFixed(1) +
          ' mm), so QNX switched the beam off in ' + lat.toFixed(1) + ' \u00B5s. It resumes by itself once breathing is steady.' };
    }
    case 'TRIP_PLAUSIBILITY_CLAMP':
      return { cls: 'stop', icon: '\u{1F6D1}', kicker: 'BEAM OFF \u00B7 AI REJECTED',
        title: 'Beam paused \u2014 the AI gave an impossible answer',
        detail: 'The AI reported a tumor position no human body can produce \u2014 a possible hack or software fault. ' +
          'The QNX safety switch refused to trust it and kept the beam off.' };
    case 'TRIP_DEADMAN_WATCHDOG':
      return { cls: 'stop', icon: '\u{1F6D1}', kicker: 'BEAM OFF \u00B7 AI NOT RESPONDING',
        title: s.ml_alive ? 'Beam paused \u2014 the AI stopped responding' : 'Beam paused \u2014 the AI crashed, restarting it now',
        detail: 'The AI program went silent for more than 25 ms. QNX stopped the beam immediately, and the supervisor ' +
          'restarts the AI as a brand-new process. The safety switch itself never stopped running.' };
    case 'DOSE_COMPLETE':
      return { cls: 'done', icon: '\u{1F389}', kicker: 'TREATMENT COMPLETE',
        title: 'Treatment complete \u2014 full dose delivered safely',
        detail: 'The tumor received the full ' + num(s.prescribed_dose_gy, PRESCRIBED_DEFAULT).toFixed(2) + ' Gy with ' +
          num(s.healthy_dose_gy, 0).toFixed(4) + ' Gy to healthy tissue. Click \u201CStart new treatment\u201D to run it again.' };
    case 'MANUAL_HOLD':
      return { cls: 'warn', icon: '\u23F8\uFE0F', kicker: 'ON HOLD',
        title: 'Beam on hold', detail: 'The treatment is paused. The beam stays off until it is resumed.' };
    default:
      return { cls: 'warn', icon: '\u23F3', kicker: 'STATUS',
        title: 'Waiting for the treatment machine\u2026', detail: 'Live data is starting up.' };
  }
}

function renderHero(h, s) {
  const hero = $('hero');
  const cls = 'card hero ' + h.cls;
  if (hero.className !== cls) hero.className = cls;
  setText('heroIcon', h.icon);
  setText('heroKicker', h.kicker);
  setText('heroTitle', h.title);
  setText('heroDetail', h.detail);
  setText('heroScenario', s ? scenarioLabel(s.scenario) : 'Breathing: \u2014');
  setText('heroTech', 'state: ' + (s ? s.interlock_state : '\u2014'));
  $('newTreatmentBtn').hidden = !(s && s.interlock_state === 'DOSE_COMPLETE');
}

/* ---------------- Timeline (human sentences from audit event codes) ---------------- */
function humanEvent(e, ptv) {
  const m = String(e.msg || '');
  const grab = (re) => { const x = m.match(re); return x ? x[1] : null; };
  const lat = grab(/\[([\d.]+)us\]/);
  const mm = grab(/margin ([\d.]+)mm/);
  const pid = grab(/PID=(\d+)/);
  const bub = grab(/bubble ([\d.]+)mm/);
  const latTxt = lat ? (' in ' + lat + ' \u00B5s') : '';
  switch (e.code) {
    case 1: return ['\u{1F6E1}\uFE0F', 'Safety switch online \u2014 checking the beam 500 times per second.', 'info'];
    case 10: return ['\u{1F7E2}', 'Beam on \u2014 the tumor is inside the safe zone' + (bub ? ' (safety bubble ' + bub + ' mm).' : '.'), 'good'];
    case 21: {
      const mmNum = mm ? Number(mm) : NaN;
      const why = (isFinite(mmNum) && mmNum > ptv)
        ? 'the tumor needed ' + mm + ' mm of margin, more than the ' + ptv.toFixed(1) + ' mm safe zone.'
        : 'the AI became too uncertain about where the tumor is.';
      return ['\u{1F534}', 'Beam stopped' + latTxt + ' \u2014 ' + why, 'stop'];
    }
    case 22: return ['\u{1F534}', 'Beam stopped' + latTxt + ' \u2014 the AI went silent for more than 25 ms.', 'stop'];
    case 23: return ['\u{1F534}', 'Beam stopped' + latTxt + ' \u2014 the AI\u2019s answer was physically impossible, so it was rejected.', 'stop'];
    case 30: return ['\u{1F389}', 'Treatment complete \u2014 full dose delivered, healthy tissue protected.', 'good'];
    case 31: return ['\u23F8\uFE0F', 'Beam put on hold.', 'warn'];
    case 99: return ['\u23F9\uFE0F', 'Safety switch shut down safely (beam latched off).', 'warn'];
    case 100: return ['\u{1F60C}', 'Breathing is back to normal.', 'info'];
    case 101: return ['\u{1F62E}\u200D\u{1F4A8}', 'The patient coughed \u2014 the tumor jolted about 18 mm.', 'warn'];
    case 102: return ['\u2195\uFE0F', 'The patient\u2019s breathing drifted by 6.8 mm.', 'warn'];
    case 103: return ['\u{1F4A8}', 'The patient started breathing fast and shallow.', 'warn'];
    case 104: return ['\u{1F575}\uFE0F', 'The AI was hacked \u2014 it is now reporting fake positions.', 'warn'];
    case 105: return ['\u{1F4A5}', 'The AI was crashed \u2014 a real kill -9 was sent to process ' + (pid || '?') + '.', 'warn'];
    case 106: return m.indexOf('STARTED') >= 0
      ? ['\u{1F525}', 'The computer was flooded with low-priority busy work.', 'warn']
      : ['\u{1F9CA}', 'The CPU overload stopped.', 'info'];
    case 110: return ['\u{1F501}', 'AI restarted automatically as process ' + (pid || '?') + '. The safety switch never stopped.', 'good'];
    case 200: return ['\u{1F504}', 'New treatment session started.', 'info'];
    default: return ['\u2022', m, e.sev >= 2 ? 'stop' : (e.sev === 1 ? 'warn' : 'info')];
  }
}

function ageText(nowMs, tMs) {
  if (!nowMs || !tMs) return '';
  const sec = Math.max(0, (nowMs - tMs) / 1000);
  if (sec < 2) return 'just now';
  if (sec < 60) return Math.round(sec) + ' s ago';
  return Math.floor(sec / 60) + ' min ago';
}

function renderTimeline(s) {
  const list = $('timeline');
  const keepScroll = list.scrollTop;
  const events = Array.isArray(s.audit) ? s.audit.slice(-16).reverse() : [];
  const ptv = num(s.ptv_margin_mm, PTV_DEFAULT);
  list.textContent = '';
  if (events.length === 0) {
    const li = document.createElement('li');
    li.className = 'tl-empty';
    li.textContent = 'Waiting for the first events\u2026';
    list.appendChild(li);
    return;
  }
  for (const e of events) {
    const h = humanEvent(e, ptv);
    const li = document.createElement('li');
    li.className = 'tl-row ' + h[2];
    const icon = document.createElement('span');
    icon.className = 'tl-icon';
    icon.textContent = h[0];
    const text = document.createElement('span');
    text.className = 'tl-text';
    text.textContent = h[1];
    const time = document.createElement('span');
    time.className = 'tl-time';
    time.setAttribute('data-t', String(e.t_ms || 0));
    time.textContent = ageText(s.now_ms, e.t_ms);
    li.appendChild(icon);
    li.appendChild(text);
    li.appendChild(time);
    list.appendChild(li);
  }
  list.scrollTop = keepScroll;
}

function refreshTimelineAges(nowMs) {
  document.querySelectorAll('#timeline .tl-time').forEach((el) => {
    const t = Number(el.getAttribute('data-t'));
    const txt = ageText(nowMs, t);
    if (el.textContent !== txt) el.textContent = txt;
  });
}

function renderLedger(s) {
  const list = $('auditLog');
  const keepScroll = list.scrollTop;
  list.textContent = '';
  const events = Array.isArray(s.audit) ? s.audit.slice().reverse() : [];
  for (const e of events) {
    const li = document.createElement('li');
    li.className = 'sev' + e.sev;
    li.textContent = '#' + e.seq + ' [' + String(e.hash || '').slice(-6) + '] ' + e.msg;
    list.appendChild(li);
  }
  list.scrollTop = keepScroll;
}

/* ---------------- Canvas helpers ---------------- */
function fitCanvas(canvas, ctx) {
  const dpr = window.devicePixelRatio || 1;
  const w = canvas.clientWidth || 600;
  const h = canvas.clientHeight || 380;
  const tw = Math.max(1, Math.round(w * dpr));
  const th = Math.max(1, Math.round(h * dpr));
  if (canvas.width !== tw || canvas.height !== th) { canvas.width = tw; canvas.height = th; }
  ctx.setTransform(dpr, 0, 0, dpr, 0, 0);
  return { W: w, H: h };
}

function roundRectPath(ctx, x, y, w, h, r) {
  ctx.beginPath();
  ctx.moveTo(x + r, y);
  ctx.lineTo(x + w - r, y);
  ctx.quadraticCurveTo(x + w, y, x + w, y + r);
  ctx.lineTo(x + w, y + h - r);
  ctx.quadraticCurveTo(x + w, y + h, x + w - r, y + h);
  ctx.lineTo(x + r, y + h);
  ctx.quadraticCurveTo(x, y + h, x, y + h - r);
  ctx.lineTo(x, y + r);
  ctx.quadraticCurveTo(x, y, x + r, y);
  ctx.closePath();
}

function label(ctx, text, x, y, color, align, size, dark) {
  ctx.font = '600 ' + (size || 12) + 'px "Segoe UI", system-ui, sans-serif';
  ctx.textAlign = align || 'left';
  ctx.textBaseline = 'middle';
  ctx.lineJoin = 'round';
  ctx.lineWidth = dark ? 3.8 : 4;
  ctx.strokeStyle = dark ? 'rgba(6, 11, 17, 0.88)' : 'rgba(255,255,255,0.94)';
  ctx.strokeText(text, x, y);
  ctx.fillStyle = color;
  ctx.fillText(text, x, y);
}

function drawBadge(ctx, text, x, y, bg, border, fg, align) {
  ctx.font = '700 11.5px "Segoe UI", system-ui, sans-serif';
  const padX = 9;
  const bw = ctx.measureText(text).width + padX * 2;
  const bh = 22;
  let bx = x;
  if (align === 'center') bx = x - bw * 0.5;
  else if (align === 'right') bx = x - bw;
  const by = y - bh * 0.5;
  roundRectPath(ctx, bx, by, bw, bh, 11);
  ctx.fillStyle = bg;
  ctx.fill();
  ctx.strokeStyle = border;
  ctx.lineWidth = 1.2;
  ctx.stroke();
  ctx.fillStyle = fg;
  ctx.textAlign = 'center';
  ctx.textBaseline = 'middle';
  ctx.fillText(text, bx + bw * 0.5, y + 0.5);
  return { x: bx, y: by, w: bw, h: bh };
}

function drawFallbackThorax(ctx, ax, ay, imgW, imgH, breathSin, dark) {
  const dyB = -breathSin * imgH * 0.008;
  ctx.strokeStyle = dark ? 'rgba(148, 163, 184, 0.35)' : 'rgba(100, 116, 139, 0.25)';
  ctx.fillStyle = dark ? 'rgba(148, 163, 184, 0.14)' : 'rgba(226, 232, 240, 0.45)';
  ctx.lineWidth = 1.8;
  ctx.beginPath(); ctx.ellipse(ax(0.50), ay(0.54), imgW * 0.030, imgH * 0.36, 0, 0, Math.PI * 2); ctx.fill(); ctx.stroke();
  ctx.fillStyle = dark ? 'rgba(56, 189, 248, 0.10)' : 'rgba(147, 197, 253, 0.22)';
  ctx.strokeStyle = dark ? 'rgba(56, 189, 248, 0.30)' : 'rgba(59, 130, 246, 0.35)';
  ctx.beginPath(); ctx.ellipse(ax(0.385), ay(0.47) + dyB, imgW * 0.095, imgH * 0.23, 0.12, 0, Math.PI * 2); ctx.fill(); ctx.stroke();
  ctx.beginPath(); ctx.ellipse(ax(0.625), ay(0.47) + dyB, imgW * 0.095, imgH * 0.23, -0.12, 0, Math.PI * 2); ctx.fill(); ctx.stroke();
  ctx.fillStyle = dark ? 'rgba(248, 113, 113, 0.18)' : 'rgba(220, 38, 38, 0.22)';
  ctx.strokeStyle = dark ? 'rgba(248, 113, 113, 0.55)' : 'rgba(185, 28, 28, 0.55)';
  ctx.beginPath(); ctx.ellipse(ax(0.532), ay(0.620), imgW * 0.088, imgH * 0.145, -0.22, 0, Math.PI * 2); ctx.fill(); ctx.stroke();
  ctx.strokeStyle = dark ? 'rgba(251, 113, 133, 0.45)' : 'rgba(190, 82, 92, 0.45)';
  ctx.lineWidth = 3;
  ctx.beginPath();
  ctx.moveTo(ax(0.28), ay(0.80) + dyB);
  ctx.quadraticCurveTo(ax(0.50), ay(0.68) + dyB, ax(0.72), ay(0.80) + dyB);
  ctx.stroke();
}

function drawPetTumorMass(ctx, tx, ty, gtvR, simT) {
  // Photorealistic fused PET-CT FDG-avid glowing thermal tumor mass (vivid crimson-orange-gold)
  const throb = reduceMotion ? 1.0 : (1.0 + 0.028 * Math.sin(simT * 3.8));
  const r = gtvR * throb;
  ctx.save();
  ctx.globalCompositeOperation = 'screen';

  // Outer golden-yellow metabolic PET halo
  const halo = ctx.createRadialGradient(tx, ty, r * 0.25, tx, ty, r * 2.25);
  halo.addColorStop(0, 'rgba(250, 204, 21, 0.50)');
  halo.addColorStop(0.50, 'rgba(245, 158, 11, 0.34)');
  halo.addColorStop(0.82, 'rgba(234, 179, 8, 0.12)');
  halo.addColorStop(1, 'rgba(234, 179, 8, 0)');
  ctx.fillStyle = halo;
  ctx.beginPath(); ctx.arc(tx, ty, r * 2.25, 0, Math.PI * 2); ctx.fill();
  ctx.restore();

  // Organic multi-lobe vivid orange-red neoplasm body (rich clinical PET thermal contrast)
  ctx.save();
  const lobes = [
    [0, 0, 1.32],
    [0.24, -0.18, 0.94],
    [-0.22, 0.20, 0.90],
    [0.18, 0.24, 0.80]
  ];
  for (let i = 0; i < lobes.length; i++) {
    const lx = tx + lobes[i][0] * r;
    const ly = ty + lobes[i][1] * r;
    const lr = lobes[i][2] * r;
    const lg = ctx.createRadialGradient(lx, ly, lr * 0.1, lx, ly, lr);
    lg.addColorStop(0, 'rgba(249, 115, 22, 0.68)');
    lg.addColorStop(0.62, 'rgba(234, 88, 12, 0.40)');
    lg.addColorStop(1, 'rgba(234, 88, 12, 0)');
    ctx.fillStyle = lg;
    ctx.beginPath(); ctx.arc(lx, ly, lr, 0, Math.PI * 2); ctx.fill();
  }

  // Intense crimson-red FDG-avid tumor core with warm coral hot spot
  const core = ctx.createRadialGradient(tx - r * 0.14, ty - r * 0.14, r * 0.08, tx, ty, r * 0.98);
  core.addColorStop(0, 'rgba(254, 215, 170, 0.92)');
  core.addColorStop(0.28, 'rgba(239, 68, 68, 0.92)');
  core.addColorStop(0.72, 'rgba(185, 28, 28, 0.72)');
  core.addColorStop(1, 'rgba(153, 27, 27, 0)');
  ctx.fillStyle = core;
  ctx.beginPath(); ctx.arc(tx, ty, r * 0.98, 0, Math.PI * 2); ctx.fill();

  // Crisp cyan-white surgical GTV contour + precision center pip
  ctx.strokeStyle = 'rgba(224, 242, 254, 0.90)';
  ctx.lineWidth = 1.8;
  ctx.beginPath(); ctx.arc(tx, ty, gtvR, 0, Math.PI * 2); ctx.stroke();
  ctx.fillStyle = '#fff7ed';
  ctx.beginPath(); ctx.arc(tx, ty, 2.6, 0, Math.PI * 2); ctx.fill();
  ctx.restore();
}

function drawClinicalLinacView(ctx, s, W, H, ptv, beamOn, breathSin, simT) {
  // Pure obsidian hospital fluoroscopy backdrop matching /clinical.jpg feathered borders
  ctx.fillStyle = '#030406';
  ctx.fillRect(0, 0, W, H);

  const imgAspect = 840 / 560;
  let imgW = W, imgH = W / imgAspect;
  if (imgH > H) { imgH = H; imgW = H * imgAspect; }
  const imgX = (W - imgW) * 0.5;
  const imgY = (H - imgH) * 0.5;
  const ax = (nx) => imgX + nx * imgW;
  const ay = (ny) => imgY + ny * imgH;

  // Calibrated clinical millimeter scale on copyright-free 840x560 PET-kV tumor scan
  const mmScale = imgW * 0.00295;

  // Pixel-verified tumor core centroid (0.683, 0.461) & Heart OAR silhouette (0.532, 0.635)
  const homeX = ax(0.683);
  const homeY = ay(0.461);
  const trueXmm = num(s.true_x, 0);
  const trueYmm = num(s.true_y, 0);
  const mlcXmm = num(s.mlc_x, 0);
  const mlcYmm = num(s.mlc_y, 0);
  const predXmm = num(s.pred_x, 0);
  const predYmm = num(s.pred_y, 0);
  const rad = num(s.conformal_radius_mm, 0);
  const isSpoof = s.interlock_state === 'TRIP_PLAUSIBILITY_CLAMP';
  const isWatchdog = s.interlock_state === 'TRIP_DEADMAN_WATCHDOG';
  const isCough = !!s.cough_active || s.scenario === 'PATIENT_COUGH';

  // Real Beam's-Eye-View (BEV) patient respiratory/cough translation:
  // the actual scan (ribs + lungs + heart + real glowing tumor) moves together physiologically!
  const shiftX = -trueXmm * mmScale;
  const shiftY = -trueYmm * mmScale;
  const tx = homeX + shiftX;
  const ty = homeY + shiftY;

  // Robotic MLC collimator aperture & AI 120 ms lookahead in fixed LINAC gantry coordinates
  const mx = homeX - mlcXmm * mmScale;
  const my = homeY - mlcYmm * mmScale;
  const rawPx = homeX - predXmm * mmScale;
  const rawPy = homeY - predYmm * mmScale;
  const px = clamp(rawPx, imgX + 28, imgX + imgW - 28);
  const py = clamp(rawPy, imgY + 54, imgY + imgH - 28);

  // Moving Heart OAR contour locked to the patient scan
  const heartCx = ax(0.532) + shiftX;
  const heartCy = ay(0.635) + shiftY;
  const heartRx = imgW * 0.105;
  const heartRy = imgH * 0.162;
  const heartTilt = -0.24;

  // Physiological 1.18 Hz (~71 bpm) cardiac pulse synced to core_engine.cpp
  const cph = ((simT * 1.18) % 1 + 1) % 1;
  const lub = cph < 0.28 ? Math.pow(Math.sin(Math.PI * (cph / 0.28)), 3) : 0;
  const dub = (cph >= 0.28 && cph < 0.52) ? 0.36 * Math.pow(Math.sin(Math.PI * ((cph - 0.28) / 0.24)), 3) : 0;
  const beat = reduceMotion ? 0 : (lub + dub);

  // 1. Render moving patient radiograph inside fixed gantry fluoroscopy frame
  if (clinicalReady && clinicalImg.naturalWidth > 0) {
    ctx.drawImage(clinicalImg, imgX + shiftX, imgY + shiftY, imgW, imgH);
    // Live 71 bpm cardiac wall beat clipped seamlessly over Heart shadow
    if (beat > 0.01) {
      const pulseScale = 1 + 0.025 * beat;
      ctx.save();
      ctx.beginPath();
      ctx.ellipse(heartCx, heartCy, heartRx * 1.02, heartRy * 1.01, heartTilt, 0, Math.PI * 2);
      ctx.clip();
      ctx.translate(heartCx, heartCy);
      ctx.scale(pulseScale, pulseScale);
      ctx.drawImage(clinicalImg, imgX + shiftX - heartCx, imgY + shiftY - heartCy, imgW, imgH);
      ctx.restore();
    }
  } else {
    drawFallbackThorax(ctx, (n) => ax(n) + shiftX, (n) => ay(n) + shiftY, imgW, imgH, breathSin, true);
  }

  // Fixed LINAC gantry isocenter crosshair ticks (shows real patient motion relative to fixed gantry!)
  ctx.save();
  ctx.strokeStyle = 'rgba(148, 163, 184, 0.16)';
  ctx.lineWidth = 1;
  ctx.beginPath();
  ctx.moveTo(homeX - 72, homeY); ctx.lineTo(homeX + 72, homeY);
  ctx.moveTo(homeX, homeY - 72); ctx.lineTo(homeX, homeY + 72);
  ctx.stroke();
  ctx.restore();

  // Exact clinical tumor radii matched pixel-for-pixel to the real crimson-orange lesion on /clinical.jpg
  const gtvR = imgW * 0.032;         // Real solid glowing tumor core contour
  const ptvR = gtvR + ptv * mmScale; // PTV = GTV + 3.4 mm clinical planning margin
  const apR = ptvR;
  const bR = clamp(rad, 0.7, 20) * mmScale;

  // Geometric clearance between MLC beam edge and Heart OAR wall (mm)
  const dxH = mx - heartCx;
  const dyH = my - heartCy;
  const distH = Math.hypot(dxH, dyH);
  const angH = Math.atan2(dyH, dxH);
  const localAng = angH - heartTilt;
  const heartEdgeR = Math.hypot(heartRx * Math.cos(localAng), heartRy * Math.sin(localAng));
  const beamToHeartMm = Math.max(0, (distH - heartEdgeR - apR) / mmScale);
  const heartThreat = isSpoof || isCough || (!beamOn && s.interlock_state !== 'DOSE_COMPLETE' && s.interlock_state !== 'WARMUP_CALIBRATING');

  // 2. Dual Converging Non-Coplanar 6 MV Photon Beam Cones (strictly avoiding Heart & Spine; ON only when BEAM_ON!)
  if (beamOn) {
    const beamAngles = [-0.42, 0.28]; // Upper-right & right-lateral OAR-sparing gantry entry angles
    const rayLen = Math.max(W, H) * 0.68;
    ctx.save();
    for (let i = 0; i < beamAngles.length; i++) {
      const a = beamAngles[i];
      const sx = mx + Math.cos(a) * rayLen;
      const sy = my + Math.sin(a) * rayLen;
      const nx = -Math.sin(a), ny = Math.cos(a);
      const grad = ctx.createLinearGradient(sx, sy, mx, my);
      grad.addColorStop(0, 'rgba(34, 211, 238, 0.02)');
      grad.addColorStop(0.65, 'rgba(52, 211, 153, 0.14)');
      grad.addColorStop(1, 'rgba(34, 197, 94, 0.28)');
      ctx.fillStyle = grad;
      ctx.beginPath();
      ctx.moveTo(sx + nx * (apR * 1.55), sy + ny * (apR * 1.55));
      ctx.lineTo(sx - nx * (apR * 1.55), sy - ny * (apR * 1.55));
      ctx.lineTo(mx - nx * (apR * 0.92), my - ny * (apR * 0.92));
      ctx.lineTo(mx + nx * (apR * 0.92), my + ny * (apR * 0.92));
      ctx.closePath();
      ctx.fill();

      // Subtle animated photon fluence ticks moving along beam centerline
      if (!reduceMotion) {
        const phase = (simT * 2.2 + i * 0.5) % 1;
        ctx.strokeStyle = 'rgba(110, 231, 183, 0.42)';
        ctx.lineWidth = 1.4;
        ctx.setLineDash([8, 18]);
        ctx.lineDashOffset = phase * 26;
        ctx.beginPath(); ctx.moveTo(sx, sy); ctx.lineTo(mx, my); ctx.stroke();
      }
    }
    ctx.setLineDash([]);
    // 100% Rx therapeutic isodose wash inside aperture
    const doseG = ctx.createRadialGradient(mx, my, 2, mx, my, apR * 1.08);
    doseG.addColorStop(0, 'rgba(52, 211, 153, 0.24)');
    doseG.addColorStop(0.75, 'rgba(16, 185, 129, 0.14)');
    doseG.addColorStop(1, 'rgba(16, 185, 129, 0)');
    ctx.fillStyle = doseG;
    ctx.beginPath(); ctx.arc(mx, my, apR * 1.08, 0, Math.PI * 2); ctx.fill();
    ctx.restore();
  }

  // 3. Heart OAR Contour, Live Cardiac Halo, Shield Arc & Beam-to-Heart Caliper Ruler
  ctx.save();
  if (beat > 0.05) {
    const hg = ctx.createRadialGradient(heartCx, heartCy, heartRx * 0.3, heartCx, heartCy, heartRx * 1.25);
    hg.addColorStop(0, 'rgba(239, 68, 68, 0)');
    hg.addColorStop(0.72, 'rgba(239, 68, 68, ' + (0.14 * beat).toFixed(3) + ')');
    hg.addColorStop(1, 'rgba(239, 68, 68, 0)');
    ctx.fillStyle = hg;
    ctx.beginPath();
    ctx.ellipse(heartCx, heartCy, heartRx * 1.22, heartRy * 1.18, heartTilt, 0, Math.PI * 2);
    ctx.fill();
  }
  ctx.strokeStyle = heartThreat ? 'rgba(74, 222, 128, 0.94)' : 'rgba(251, 113, 133, 0.56)';
  ctx.lineWidth = heartThreat ? 2.6 : 1.6;
  ctx.setLineDash(heartThreat ? [6, 4] : [4, 5]);
  ctx.beginPath();
  ctx.ellipse(heartCx, heartCy, heartRx, heartRy, heartTilt, 0, Math.PI * 2);
  ctx.stroke();
  ctx.setLineDash([]);
  if (heartThreat) {
    ctx.strokeStyle = 'rgba(74, 222, 128, 0.48)';
    ctx.lineWidth = 8;
    ctx.beginPath();
    ctx.ellipse(heartCx, heartCy, heartRx * 1.04, heartRy * 1.03, heartTilt, -1.0, 0.85);
    ctx.stroke();
  }

  // Live surgical caliper line between Heart OAR boundary and MLC Beam edge
  if (distH > heartEdgeR + apR + 8) {
    const ux = dxH / distH, uy = dyH / distH;
    const hptX = heartCx + ux * heartEdgeR;
    const hptY = heartCy + uy * heartEdgeR;
    const bptX = mx - ux * apR;
    const bptY = my - uy * apR;
    ctx.strokeStyle = beamOn ? 'rgba(110, 231, 183, 0.72)' : 'rgba(74, 222, 128, 0.85)';
    ctx.lineWidth = 1.4;
    ctx.setLineDash([3, 3]);
    ctx.beginPath(); ctx.moveTo(hptX, hptY); ctx.lineTo(bptX, bptY); ctx.stroke();
    ctx.setLineDash([]);
    ctx.fillStyle = '#6ee7b7';
    ctx.beginPath(); ctx.arc(hptX, hptY, 2.6, 0, Math.PI * 2); ctx.fill();
    ctx.beginPath(); ctx.arc(bptX, bptY, 2.6, 0, Math.PI * 2); ctx.fill();
    const calX = (hptX + bptX) * 0.5, calY = (hptY + bptY) * 0.5;
    label(ctx, beamOn ? (beamToHeartMm.toFixed(1) + ' mm') : '0 Gy', calX, calY - 9, '#6ee7b7', 'center', 10.5, true);
  }
  ctx.restore();

  // 4. Anatomical Labels (anchored to moving scan organs)
  label(ctx, 'Right Lung', ax(0.355) + shiftX, ay(0.490) + shiftY, '#bae6fd', 'center', 12, true);
  label(ctx, 'Left Lung', ax(0.675) + shiftX, ay(0.280) + shiftY, '#bae6fd', 'center', 12, true);
  label(ctx, 'Spine', ax(0.500) + shiftX, ay(0.875) + shiftY, '#fde68a', 'center', 11.5, true);
  label(ctx, 'Diaphragm', ax(0.355) + shiftX, ay(0.805) + shiftY, '#fda4af', 'center', 11.5, true);

  // Heart OAR pointer callout
  const hpFromX = ax(0.392) + shiftX, hpFromY = ay(0.660) + shiftY;
  const hpToX = ax(0.438) + shiftX, hpToY = ay(0.635) + shiftY;
  ctx.save();
  ctx.strokeStyle = heartThreat ? 'rgba(74, 222, 128, 0.90)' : 'rgba(251, 113, 133, 0.80)';
  ctx.lineWidth = 1.5;
  ctx.beginPath(); ctx.moveTo(hpFromX, hpFromY); ctx.lineTo(hpToX, hpToY); ctx.stroke();
  ctx.fillStyle = heartThreat ? '#4ade80' : '#fb7185';
  ctx.beginPath(); ctx.arc(hpToX, hpToY, 3.2, 0, Math.PI * 2); ctx.fill();
  ctx.restore();
  drawBadge(ctx, heartThreat ? 'Heart \u00B7 SHIELDED' : 'Heart (OAR)',
            clamp(ax(0.312) + shiftX, 62, W - 80), clamp(hpFromY, 64, H - 30),
            heartThreat ? 'rgba(6, 78, 59, 0.92)' : 'rgba(69, 10, 10, 0.88)',
            heartThreat ? '#4ade80' : '#fb7185',
            heartThreat ? '#bbf7d0' : '#fecdd3', 'center');

  // 5. Real Tumor Motion Trail + Exact GTV Contour + 3 CyberKnife Gold Fiducial Markers
  trail.push({ x: tx, y: ty });
  if (trail.length > MAX_TRAIL) trail.shift();
  if (trail.length > 1) {
    ctx.strokeStyle = 'rgba(56, 189, 248, 0.42)';
    ctx.lineWidth = 1.8;
    ctx.beginPath();
    for (let i = 0; i < trail.length; i++) {
      if (i === 0) ctx.moveTo(trail[i].x, trail[i].y); else ctx.lineTo(trail[i].x, trail[i].y);
    }
    ctx.stroke();
  }

  ctx.save();
  // GTV contour tightly hugging the actual visible red-orange tumor core
  ctx.strokeStyle = 'rgba(224, 242, 254, 0.90)';
  ctx.lineWidth = 1.8;
  ctx.setLineDash([4, 3]);
  ctx.beginPath(); ctx.arc(tx, ty, gtvR, 0, Math.PI * 2); ctx.stroke();
  ctx.setLineDash([]);
  // Tumor center pip
  ctx.fillStyle = '#ffffff';
  ctx.beginPath(); ctx.arc(tx, ty, 2.8, 0, Math.PI * 2); ctx.fill();

  // 3 Implanted CyberKnife Gold Fiducial Markers (200 Hz optical/kV tracking beacons)
  const fidAngles = [-0.44, 1.83, 3.92];
  for (let i = 0; i < fidAngles.length; i++) {
    const fx = tx + Math.cos(fidAngles[i]) * (gtvR * 0.78);
    const fy = ty + Math.sin(fidAngles[i]) * (gtvR * 0.78);
    ctx.fillStyle = '#facc15';
    ctx.strokeStyle = '#0f172a';
    ctx.lineWidth = 1.2;
    ctx.beginPath();
    ctx.moveTo(fx, fy - 4.2); ctx.lineTo(fx + 4.2, fy);
    ctx.lineTo(fx, fy + 4.2); ctx.lineTo(fx - 4.2, fy);
    ctx.closePath();
    ctx.fill(); ctx.stroke();
  }
  ctx.restore();

  // 6. Robotic Multi-Leaf Collimator (MLC) Tungsten Leaf Banks around (mx, my)
  ctx.save();
  const nLeaves = 9;
  const leafSpan = apR * 2.08;
  const leafH = leafSpan / nLeaves;
  const leafDepth = 15;
  const shutFactor = beamOn ? 1.0 : 0.28; // Leaves visually close inward on interlock cutoff!
  for (let i = 0; i < nLeaves; i++) {
    const ly = (my - leafSpan * 0.5) + (i + 0.5) * leafH;
    const dy = ly - my;
    const chord = (Math.abs(dy) < apR) ? Math.sqrt(Math.max(0, apR * apR - dy * dy)) * shutFactor : 0;
    const lxLeft = mx - chord - leafDepth;
    const lxRight = mx + chord;
    ctx.fillStyle = beamOn ? 'rgba(51, 65, 85, 0.76)' : 'rgba(127, 29, 29, 0.72)';
    ctx.strokeStyle = beamOn ? 'rgba(52, 211, 153, 0.78)' : 'rgba(248, 113, 113, 0.85)';
    ctx.lineWidth = 1.0;
    ctx.fillRect(lxLeft, ly - leafH * 0.42, leafDepth, leafH * 0.84);
    ctx.strokeRect(lxLeft, ly - leafH * 0.42, leafDepth, leafH * 0.84);
    ctx.fillRect(lxRight, ly - leafH * 0.42, leafDepth, leafH * 0.84);
    ctx.strokeRect(lxRight, ly - leafH * 0.42, leafDepth, leafH * 0.84);
  }
  // Conformal PTV aperture ring (GTV + 3.4 mm safe margin)
  ctx.strokeStyle = beamOn ? '#fbbf24' : '#f87171';
  ctx.lineWidth = beamOn ? 2.2 : 2.0;
  ctx.setLineDash([6, 4]);
  ctx.beginPath(); ctx.arc(mx, my, apR, 0, Math.PI * 2); ctx.stroke();
  ctx.setLineDash([]);
  ctx.restore();

  label(ctx, beamOn ? 'MLC Beam ON' : 'MLC SHUT (OFF)',
        clamp(mx + apR + 20, imgX + 12, W - 118), clamp(my - apR * 0.65, 58, H - 36),
        beamOn ? '#fde047' : '#fca5a5', 'left', 11.5, true);
  label(ctx, 'GTV Tumor',
        clamp(tx + gtvR + 18, imgX + 12, W - 82), clamp(ty + gtvR * 0.90, 58, H - 30),
        '#fdba74', 'left', 11.5, true);

  // 7. 120 ms AI Predictive Lead Vector, Conformal Safety Bubble & Spoof/Offline Guard
  if (isSpoof) {
    ctx.save();
    ctx.strokeStyle = 'rgba(248, 113, 113, 0.95)';
    ctx.lineWidth = 2.4;
    ctx.setLineDash([5, 4]);
    ctx.beginPath(); ctx.moveTo(tx, ty); ctx.lineTo(px, py); ctx.stroke();
    ctx.setLineDash([]);
    ctx.fillStyle = 'rgba(220, 38, 38, 0.24)';
    ctx.strokeStyle = '#ef4444';
    ctx.lineWidth = 2.6;
    ctx.beginPath(); ctx.arc(px, py, 16, 0, Math.PI * 2); ctx.fill(); ctx.stroke();
    ctx.beginPath();
    ctx.moveTo(px - 7, py - 7); ctx.lineTo(px + 7, py + 7);
    ctx.moveTo(px + 7, py - 7); ctx.lineTo(px - 7, py + 7);
    ctx.stroke();
    ctx.restore();
    drawBadge(ctx, 'Blocked AI spoof', px, py + 28 > H - 28 ? py - 26 : py + 28,
              'rgba(254, 226, 226, 0.96)', '#f87171', '#991b1b', 'center');
  } else if (isWatchdog && !s.ml_alive) {
    drawBadge(ctx, 'AI offline \u00B7 MLC locked OFF', tx, ty - gtvR - 18,
              'rgba(254, 226, 226, 0.96)', '#f87171', '#991b1b', 'center');
  } else {
    const safe = beamOn && rad <= ptv;
    // Thin violet 120 ms AI predictive lead vector from tumor -> predicted position
    ctx.save();
    ctx.strokeStyle = 'rgba(196, 181, 253, 0.78)';
    ctx.lineWidth = 1.5;
    ctx.setLineDash([3, 3]);
    ctx.beginPath(); ctx.moveTo(tx, ty); ctx.lineTo(px, py); ctx.stroke();
    ctx.setLineDash([]);
    ctx.fillStyle = safe ? 'rgba(34, 197, 94, 0.16)' : 'rgba(239, 68, 68, 0.24)';
    ctx.strokeStyle = safe ? '#4ade80' : '#ef4444';
    ctx.lineWidth = 2.4;
    ctx.beginPath(); ctx.arc(px, py, bR, 0, Math.PI * 2); ctx.fill(); ctx.stroke();
    // AI prediction crosshair
    ctx.strokeStyle = '#c4b5fd';
    ctx.lineWidth = 2.2;
    ctx.beginPath();
    ctx.moveTo(px - 7, py); ctx.lineTo(px + 7, py);
    ctx.moveTo(px, py - 7); ctx.lineTo(px, py + 7);
    ctx.stroke();
    ctx.restore();
    if (!safe && isCough) {
      drawBadge(ctx, 'Cough jolt \u00B7 q=' + rad.toFixed(1) + ' mm',
                clamp(px, 95, W - 95), py - bR - 18 < 56 ? py + bR + 18 : py - bR - 18,
                'rgba(254, 226, 226, 0.96)', '#f87171', '#991b1b', 'center');
    }
  }

  // 8. DICOM Orientation Markers, Beam Status Stamp, Heart HUD, LINAC Micro-Strip & 10 mm Scale
  drawBadge(ctx, 'R', 22, H * 0.5, 'rgba(15, 23, 42, 0.85)', '#475569', '#e2e8f0', 'center');
  drawBadge(ctx, 'L', W - 22, H * 0.5, 'rgba(15, 23, 42, 0.85)', '#475569', '#e2e8f0', 'center');

  let stamp = 'BEAM ON \u2014 MLC locked on tumor', bgc = '#16a34a';
  if (s.interlock_state === 'DOSE_COMPLETE') { stamp = 'TREATMENT COMPLETE'; bgc = '#4338ca'; }
  else if (s.interlock_state === 'WARMUP_CALIBRATING') { stamp = 'GETTING READY'; bgc = '#d97706'; }
  else if (!beamOn) { stamp = 'BEAM OFF \u2014 MLC shut, heart safe'; bgc = '#dc2626'; }
  ctx.font = '700 13px "Segoe UI", system-ui, sans-serif';
  const tw = ctx.measureText(stamp).width + 26;
  roundRectPath(ctx, 14, 12, tw, 32, 16);
  ctx.fillStyle = bgc;
  ctx.fill();
  ctx.fillStyle = '#ffffff';
  ctx.textAlign = 'left';
  ctx.textBaseline = 'middle';
  ctx.fillText(stamp, 27, 28.5);

  const heartHud = beamOn
    ? ('\u2665 Heart: ' + beamToHeartMm.toFixed(1) + ' mm clear \u00B7 71 bpm')
    : ('\u{1F6E1}\uFE0F Heart shielded \u00B7 ' + num(s.healthy_dose_gy, 0).toFixed(4) + ' Gy');
  drawBadge(ctx, heartHud, W - 14, 28,
            beamOn ? 'rgba(15, 23, 42, 0.88)' : 'rgba(6, 78, 59, 0.94)',
            beamOn ? '#fb7185' : '#4ade80',
            beamOn ? '#fecdd3' : '#bbf7d0', 'right');

  // Subtle bottom-left clinical LINAC telemetry strip
  drawBadge(ctx, '6 MV FFF \u00B7 120 ms MLC \u00B7 3 Gold Fiducials \u00B7 BEV Fluoroscopy',
            14, H - 18, 'rgba(15, 23, 42, 0.80)', '#334155', '#94a3b8', 'left');

  const barLen = 10 * mmScale;
  const bx2 = W - 16, bx1 = bx2 - barLen, by = H - 15;
  ctx.strokeStyle = '#cbd5e1';
  ctx.lineWidth = 2;
  ctx.beginPath();
  ctx.moveTo(bx1, by - 4); ctx.lineTo(bx1, by);
  ctx.lineTo(bx2, by); ctx.lineTo(bx2, by - 4);
  ctx.stroke();
  label(ctx, '10 mm', (bx1 + bx2) * 0.5, by - 10, '#e2e8f0', 'center', 10.5, true);
}

function drawPatient(s) {
  const ctx = tCtx;
  const dims = fitCanvas(tumorCanvas, ctx);
  const W = dims.W, H = dims.H;
  const ptv = num(s.ptv_margin_mm, PTV_DEFAULT);
  const beamOn = !!s.beam_enabled;
  const breathPhase = num(s.breath_phase, 0);
  const breathSin = Math.sin(breathPhase);
  const simT = num(s.sim_time_s, performance.now() * 0.001);
  if (viewMode === 'clinical') {
    drawClinicalLinacView(ctx, s, W, H, ptv, beamOn, breathSin, simT);
    return;
  }
  const isXray = viewMode === 'xray';

  // Seamless canvas backdrop matched to the active plate's edge color
  if (isXray) {
    ctx.fillStyle = '#060b11';
    ctx.fillRect(0, 0, W, H);
  } else {
    const bg = ctx.createLinearGradient(0, 0, 0, H);
    bg.addColorStop(0, '#f5f6fb');
    bg.addColorStop(1, '#eef2f9');
    ctx.fillStyle = bg;
    ctx.fillRect(0, 0, W, H);
  }

  // Aspect-fit 840x560 (3:2) imaging plate inside canvas
  const imgAspect = 840 / 560;
  let imgW = W, imgH = W / imgAspect;
  if (imgH > H) { imgH = H; imgW = H * imgAspect; }
  const imgX = (W - imgW) * 0.5;
  const imgY = (H - imgH) * 0.5;
  const ax = (nx) => imgX + nx * imgW;
  const ay = (ny) => imgY + ny * imgH;

  // Per-modality calibrated anatomical geometry (measured directly on each 840x560 plate)
  const mmScale = imgW * (isXray ? 0.00315 : 0.00295);
  const heartCx = ax(0.532);
  const heartCy = ay(isXray ? 0.635 : 0.600);
  const heartRx = imgW * (isXray ? 0.105 : 0.076);
  const heartRy = imgH * (isXray ? 0.165 : 0.132);
  const heartTilt = isXray ? -0.24 : -0.18;
  const homeX = ax(isXray ? 0.678 : 0.662);
  const homeY = ay(isXray ? 0.495 : 0.545);

  // Physiological 1.18 Hz (~71 bpm) systolic/diastolic pulse synced to core_engine.cpp
  const cph = ((simT * 1.18) % 1 + 1) % 1;
  const lub = cph < 0.28 ? Math.pow(Math.sin(Math.PI * (cph / 0.28)), 3) : 0;
  const dub = (cph >= 0.28 && cph < 0.52) ? 0.36 * Math.pow(Math.sin(Math.PI * ((cph - 0.28) / 0.24)), 3) : 0;
  const beat = reduceMotion ? 0 : (lub + dub);
  const respExpand = reduceMotion ? 0 : (breathSin * 0.0075);

  // 1. Render active imaging plate with subtle synchronized breathing
  const activeImg = isXray ? xrayImg : anatomyImg;
  const activeReady = isXray ? xrayReady : anatomyReady;
  if (activeReady && activeImg.naturalWidth > 0) {
    ctx.save();
    ctx.translate(ax(0.50), ay(0.54));
    ctx.scale(1 + respExpand * 0.6, 1 + respExpand);
    ctx.drawImage(activeImg, -imgW * 0.50, -imgH * 0.54, imgW, imgH);
    ctx.restore();

    // 2. Live 71 bpm beating-heart animation (clipped seamlessly over heart silhouette)
    if (beat > 0.01) {
      const pulseScale = 1 + (isXray ? 0.026 : 0.032) * beat;
      ctx.save();
      ctx.beginPath();
      ctx.ellipse(heartCx, heartCy, heartRx * 1.02, heartRy * 1.01, heartTilt, 0, Math.PI * 2);
      ctx.clip();
      ctx.translate(heartCx, heartCy);
      ctx.scale(pulseScale, pulseScale);
      ctx.drawImage(activeImg, imgX - heartCx, imgY - heartCy, imgW, imgH);
      ctx.restore();
    }
  } else {
    drawFallbackThorax(ctx, ax, ay, imgW, imgH, breathSin, isXray);
  }

  // Subtle calibrated millimetre reticle over Left Lung target field
  ctx.save();
  ctx.strokeStyle = isXray ? 'rgba(125, 211, 252, 0.11)' : 'rgba(30, 64, 120, 0.07)';
  ctx.lineWidth = 1;
  for (let mm = -20; mm <= 20; mm += 10) {
    const gx = homeX - mm * mmScale;
    const gy = homeY - mm * mmScale;
    ctx.beginPath(); ctx.moveTo(gx, ay(0.30)); ctx.lineTo(gx, ay(0.70)); ctx.stroke();
    ctx.beginPath(); ctx.moveTo(ax(0.58), gy); ctx.lineTo(ax(0.77), gy); ctx.stroke();
  }
  ctx.restore();

  // Animated diaphragm excursion guide curve synced to breath_phase
  const diagShift = reduceMotion ? 0 : (-breathSin * imgH * 0.014);
  ctx.save();
  ctx.strokeStyle = isXray ? 'rgba(253, 164, 175, 0.34)' : 'rgba(180, 60, 72, 0.30)';
  ctx.lineWidth = 1.6;
  ctx.setLineDash([4, 4]);
  ctx.beginPath();
  if (isXray) {
    ctx.moveTo(ax(0.285), ay(0.815) + diagShift);
    ctx.quadraticCurveTo(ax(0.500), ay(0.720) + diagShift * 0.55, ax(0.715), ay(0.820) + diagShift);
  } else {
    ctx.moveTo(ax(0.295), ay(0.742) + diagShift);
    ctx.quadraticCurveTo(ax(0.500), ay(0.662) + diagShift * 0.55, ax(0.705), ay(0.742) + diagShift);
  }
  ctx.stroke();
  ctx.setLineDash([]);
  ctx.restore();

  // 3. DICOM Anterior Coronal coordinates:
  //    +true_x = Patient Right (viewer left, medially toward the Heart)
  //    +true_y = Superior / Cranial (upward)
  const trueXmm = num(s.true_x, 0);
  const trueYmm = num(s.true_y, 0);
  const mlcXmm = num(s.mlc_x, 0);
  const mlcYmm = num(s.mlc_y, 0);
  const predXmm = num(s.pred_x, 0);
  const predYmm = num(s.pred_y, 0);
  const rad = num(s.conformal_radius_mm, 0);
  const isSpoof = s.interlock_state === 'TRIP_PLAUSIBILITY_CLAMP';
  const isWatchdog = s.interlock_state === 'TRIP_DEADMAN_WATCHDOG';
  const isCough = !!s.cough_active || s.scenario === 'PATIENT_COUGH';

  const tx = homeX - trueXmm * mmScale;
  const ty = homeY - trueYmm * mmScale;
  const mx = homeX - mlcXmm * mmScale;
  const my = homeY - mlcYmm * mmScale;
  const rawPx = homeX - predXmm * mmScale;
  const rawPy = homeY - predYmm * mmScale;
  const px = clamp(rawPx, imgX + 24, imgX + imgW - 24);
  const py = clamp(rawPy, imgY + 52, imgY + imgH - 26);

  // Clinical radii (GTV 5.0 mm tumor + 3.4 mm PTV margin = 8.4 mm MLC beam aperture)
  const gtvMm = 5.0;
  const apMm = gtvMm + ptv;
  const gtvR = gtvMm * mmScale;
  const apR = apMm * mmScale;
  const bR = clamp(rad, 0.7, 20) * mmScale;

  // Geometric clearance from active beam outer edge to Heart Organ-at-Risk contour (mm)
  const dxH = mx - heartCx;
  const dyH = my - heartCy;
  const angH = Math.atan2(dyH, dxH) - heartTilt;
  const heartEdgeR = Math.hypot(heartRx * Math.cos(angH), heartRy * Math.sin(angH));
  const beamToHeartMm = Math.max(0, (Math.hypot(dxH, dyH) - heartEdgeR) / mmScale - apMm);

  // Heart OAR systolic halo & active protection shield
  const heartThreat = isSpoof || isCough || (!beamOn && s.interlock_state !== 'DOSE_COMPLETE' && s.interlock_state !== 'WARMUP_CALIBRATING');
  ctx.save();
  if (beat > 0.05) {
    const hg = ctx.createRadialGradient(heartCx, heartCy, heartRx * 0.35, heartCx, heartCy, heartRx * 1.30);
    hg.addColorStop(0, 'rgba(239, 68, 68, 0)');
    hg.addColorStop(0.75, 'rgba(239, 68, 68, ' + ((isXray ? 0.14 : 0.09) * beat).toFixed(3) + ')');
    hg.addColorStop(1, 'rgba(239, 68, 68, 0)');
    ctx.fillStyle = hg;
    ctx.beginPath();
    ctx.ellipse(heartCx, heartCy, heartRx * 1.25, heartRy * 1.20, heartTilt, 0, Math.PI * 2);
    ctx.fill();
  }
  ctx.strokeStyle = heartThreat
    ? (isXray ? 'rgba(74, 222, 128, 0.92)' : 'rgba(22, 163, 74, 0.85)')
    : (isXray ? 'rgba(251, 113, 133, 0.45)' : 'rgba(185, 28, 28, 0.36)');
  ctx.lineWidth = heartThreat ? 2.6 : 1.5;
  ctx.setLineDash(heartThreat ? [6, 4] : [4, 5]);
  ctx.beginPath();
  ctx.ellipse(heartCx, heartCy, heartRx * 1.03, heartRy * 1.01, heartTilt, 0, Math.PI * 2);
  ctx.stroke();
  ctx.setLineDash([]);
  if (heartThreat) {
    ctx.strokeStyle = isXray ? 'rgba(74, 222, 128, 0.48)' : 'rgba(22, 163, 74, 0.40)';
    ctx.lineWidth = 8;
    ctx.beginPath();
    ctx.ellipse(heartCx, heartCy, heartRx * 1.06, heartRy * 1.04, heartTilt, -0.95, 0.95);
    ctx.stroke();
  }
  ctx.restore();

  // 4. Anatomical organ labels (exact anterior coronal placement, high contrast in both modes)
  if (isXray) {
    label(ctx, 'Right Lung', ax(0.355), ay(0.490), '#bae6fd', 'center', 12, true);
    label(ctx, 'Left Lung', ax(0.675), ay(0.285), '#bae6fd', 'center', 12, true);
    label(ctx, 'Spine', ax(0.500), ay(0.875), '#fde68a', 'center', 11.5, true);
    label(ctx, 'Diaphragm', ax(0.355), ay(0.805), '#fda4af', 'center', 11.5, true);
  } else {
    label(ctx, 'Right Lung', ax(0.365), ay(0.485), '#1e40af', 'center', 12, false);
    label(ctx, 'Left Lung', ax(0.655), ay(0.305), '#1e40af', 'center', 12, false);
    label(ctx, 'Spine', ax(0.500), ay(0.865), '#854d0e', 'center', 11.5, false);
    label(ctx, 'Diaphragm', ax(0.355), ay(0.768), '#9f1239', 'center', 11.5, false);
  }

  // Heart OAR pointer badge (leaves heart shadow/illustration completely unobstructed)
  const hPtrFromX = ax(isXray ? 0.392 : 0.415);
  const hPtrFromY = ay(isXray ? 0.660 : 0.635);
  const hPtrToX = ax(isXray ? 0.440 : 0.468);
  const hPtrToY = ay(isXray ? 0.635 : 0.608);
  ctx.save();
  ctx.strokeStyle = heartThreat
    ? (isXray ? 'rgba(74, 222, 128, 0.85)' : 'rgba(21, 128, 61, 0.7)')
    : (isXray ? 'rgba(251, 113, 133, 0.75)' : 'rgba(185, 28, 28, 0.55)');
  ctx.lineWidth = 1.5;
  ctx.beginPath(); ctx.moveTo(hPtrFromX, hPtrFromY); ctx.lineTo(hPtrToX, hPtrToY); ctx.stroke();
  ctx.fillStyle = heartThreat ? (isXray ? '#4ade80' : '#15803d') : (isXray ? '#fb7185' : '#b91c1c');
  ctx.beginPath(); ctx.arc(hPtrToX, hPtrToY, 3.2, 0, Math.PI * 2); ctx.fill();
  ctx.restore();
  drawBadge(ctx, heartThreat ? 'Heart \u00B7 SHIELDED' : 'Heart (OAR)',
            ax(isXray ? 0.312 : 0.335), hPtrFromY,
            heartThreat ? (isXray ? 'rgba(6, 78, 59, 0.92)' : 'rgba(234, 247, 239, 0.95)')
                        : (isXray ? 'rgba(69, 10, 10, 0.88)' : 'rgba(254, 242, 242, 0.94)'),
            heartThreat ? '#4ade80' : (isXray ? '#fb7185' : '#fca5a5'),
            heartThreat ? (isXray ? '#bbf7d0' : '#15803d') : (isXray ? '#fecdd3' : '#991b1b'),
            'center');

  // 5. Breathing motion trail inside Left Lung
  trail.push({ x: tx, y: ty });
  if (trail.length > MAX_TRAIL) trail.shift();
  if (trail.length > 1) {
    ctx.strokeStyle = isXray ? 'rgba(56, 189, 248, 0.45)' : 'rgba(37, 99, 235, 0.34)';
    ctx.lineWidth = 2;
    ctx.beginPath();
    for (let i = 0; i < trail.length; i++) {
      if (i === 0) ctx.moveTo(trail[i].x, trail[i].y); else ctx.lineTo(trail[i].x, trail[i].y);
    }
    ctx.stroke();
  }

  // 6. Real moving Left-Lung Tumor (glowing PET-CT thermal mass on X-Ray, GTV orb on Anatomy)
  if (isXray) {
    drawPetTumorMass(ctx, tx, ty, gtvR, simT);
  }

  // 7. Robotic LINAC MLC radiation beam aperture (strictly clear of Heart while BEAM ON)
  if (beamOn) {
    const g = ctx.createRadialGradient(mx, my, 2, mx, my, apR * 1.40);
    g.addColorStop(0, isXray ? 'rgba(74, 222, 128, 0.34)' : 'rgba(34, 197, 94, 0.42)');
    g.addColorStop(0.65, isXray ? 'rgba(34, 197, 94, 0.14)' : 'rgba(34, 197, 94, 0.16)');
    g.addColorStop(1, 'rgba(34, 197, 94, 0)');
    ctx.fillStyle = g;
    ctx.beginPath(); ctx.arc(mx, my, apR * 1.40, 0, Math.PI * 2); ctx.fill();
  }
  ctx.strokeStyle = beamOn
    ? (isXray ? '#fbbf24' : '#d97706')
    : (isXray ? 'rgba(148, 163, 184, 0.55)' : 'rgba(100, 116, 139, 0.50)');
  ctx.lineWidth = beamOn ? 2.4 : 1.8;
  ctx.setLineDash([6, 4]);
  ctx.beginPath(); ctx.arc(mx, my, apR, 0, Math.PI * 2); ctx.stroke();

  // Micro MLC collimator leaf ticks on the aperture perimeter in X-Ray mode
  if (isXray) {
    ctx.setLineDash([]);
    ctx.strokeStyle = beamOn ? 'rgba(251, 191, 36, 0.85)' : 'rgba(148, 163, 184, 0.45)';
    ctx.lineWidth = 1.6;
    for (let k = 0; k < 4; k++) {
      const a = k * Math.PI * 0.5;
      ctx.beginPath();
      ctx.moveTo(mx + Math.cos(a) * (apR - 3), my + Math.sin(a) * (apR - 3));
      ctx.lineTo(mx + Math.cos(a) * (apR + 5), my + Math.sin(a) * (apR + 5));
      ctx.stroke();
    }
  }

  // Inner PTV safe tolerance ring (3.4 mm around MLC center)
  ctx.setLineDash([2.5, 3.5]);
  ctx.strokeStyle = isXray ? 'rgba(226, 232, 240, 0.42)' : 'rgba(15, 31, 51, 0.32)';
  ctx.lineWidth = 1.1;
  ctx.beginPath(); ctx.arc(mx, my, ptv * mmScale, 0, Math.PI * 2); ctx.stroke();
  ctx.setLineDash([]);

  const beamLblX = clamp(mx + apR + 8, imgX + 12, W - 110);
  const beamLblY = clamp(my - apR * 0.62, 58, H - 36);
  label(ctx, beamOn ? 'Beam ON' : 'Beam OFF', beamLblX, beamLblY,
        beamOn ? (isXray ? '#fde047' : '#b45309') : (isXray ? '#94a3b8' : '#64748b'), 'left', 11.5, isXray);

  if (!isXray) {
    const tGrad = ctx.createRadialGradient(tx - gtvR * 0.25, ty - gtvR * 0.25, 1, tx, ty, gtvR);
    tGrad.addColorStop(0, 'rgba(96, 165, 250, 0.72)');
    tGrad.addColorStop(1, 'rgba(37, 99, 235, 0.28)');
    ctx.fillStyle = tGrad;
    ctx.strokeStyle = '#1d4ed8';
    ctx.lineWidth = 2.4;
    ctx.beginPath(); ctx.arc(tx, ty, gtvR, 0, Math.PI * 2); ctx.fill(); ctx.stroke();
    ctx.fillStyle = '#1d4ed8';
    ctx.beginPath(); ctx.arc(tx, ty, 3.2, 0, Math.PI * 2); ctx.fill();
  }
  label(ctx, isXray ? 'PET-CT Tumor' : 'Tumor',
        clamp(tx + gtvR + 8, imgX + 12, W - 96), clamp(ty + gtvR * 0.85, 58, H - 30),
        isXray ? '#fdba74' : '#1d4ed8', 'left', 11.5, isXray);

  // 8. Conformal Safety Bubble & AI Prediction Crosshair (or Rejected Spoof / Offline state)
  if (isSpoof) {
    ctx.save();
    ctx.strokeStyle = isXray ? 'rgba(248, 113, 113, 0.90)' : 'rgba(220, 38, 38, 0.75)';
    ctx.lineWidth = 2.2;
    ctx.setLineDash([5, 4]);
    ctx.beginPath(); ctx.moveTo(tx, ty); ctx.lineTo(px, py); ctx.stroke();
    ctx.setLineDash([]);
    ctx.fillStyle = 'rgba(220, 38, 38, 0.20)';
    ctx.strokeStyle = '#ef4444';
    ctx.lineWidth = 2.6;
    ctx.beginPath(); ctx.arc(px, py, 16, 0, Math.PI * 2); ctx.fill(); ctx.stroke();
    ctx.beginPath();
    ctx.moveTo(px - 7, py - 7); ctx.lineTo(px + 7, py + 7);
    ctx.moveTo(px + 7, py - 7); ctx.lineTo(px - 7, py + 7);
    ctx.stroke();
    ctx.restore();
    drawBadge(ctx, 'Blocked AI spoof', px, py + 28 > H - 24 ? py - 26 : py + 28,
              'rgba(254, 226, 226, 0.96)', '#f87171', '#991b1b', 'center');
  } else if (isWatchdog && !s.ml_alive) {
    drawBadge(ctx, 'AI offline \u00B7 restarting\u2026', tx, ty - gtvR - 18,
              'rgba(254, 226, 226, 0.96)', '#f87171', '#991b1b', 'center');
  } else {
    const safe = beamOn && rad <= ptv;
    ctx.fillStyle = safe ? 'rgba(34, 197, 94, 0.16)' : 'rgba(239, 68, 68, 0.22)';
    ctx.strokeStyle = safe ? (isXray ? '#4ade80' : '#16a34a') : '#ef4444';
    ctx.lineWidth = 2.4;
    ctx.beginPath(); ctx.arc(px, py, bR, 0, Math.PI * 2); ctx.fill(); ctx.stroke();

    ctx.strokeStyle = isXray ? '#c4b5fd' : '#7c3aed';
    ctx.lineWidth = 2.3;
    ctx.beginPath();
    ctx.moveTo(px - 7, py); ctx.lineTo(px + 7, py);
    ctx.moveTo(px, py - 7); ctx.lineTo(px, py + 7);
    ctx.stroke();
    if (!safe && isCough) {
      drawBadge(ctx, 'Cough jolt \u00B7 q=' + rad.toFixed(1) + ' mm',
                clamp(px, 95, W - 95), py - bR - 16 < 56 ? py + bR + 18 : py - bR - 16,
                'rgba(254, 226, 226, 0.96)', '#f87171', '#991b1b', 'center');
    }
  }

  // 9. DICOM Radiological Orientation Markers (R on viewer left, L on viewer right)
  drawBadge(ctx, 'R', 22, H * 0.5,
            isXray ? 'rgba(15, 23, 42, 0.85)' : 'rgba(255,255,255,0.88)',
            isXray ? '#475569' : '#cbd5e1',
            isXray ? '#e2e8f0' : '#475569', 'center');
  drawBadge(ctx, 'L', W - 22, H * 0.5,
            isXray ? 'rgba(15, 23, 42, 0.85)' : 'rgba(255,255,255,0.88)',
            isXray ? '#475569' : '#cbd5e1',
            isXray ? '#e2e8f0' : '#475569', 'center');

  // 10. Top-Left Beam Status Stamp
  let stamp = 'BEAM ON \u2014 treating', bgc = '#16a34a';
  if (s.interlock_state === 'DOSE_COMPLETE') { stamp = 'TREATMENT COMPLETE'; bgc = '#4338ca'; }
  else if (s.interlock_state === 'WARMUP_CALIBRATING') { stamp = 'GETTING READY'; bgc = '#d97706'; }
  else if (!beamOn) { stamp = 'BEAM OFF \u2014 heart protected'; bgc = '#dc2626'; }
  ctx.font = '700 13.5px "Segoe UI", system-ui, sans-serif';
  const tw = ctx.measureText(stamp).width + 28;
  roundRectPath(ctx, 14, 12, tw, 32, 16);
  ctx.fillStyle = bgc;
  ctx.fill();
  ctx.fillStyle = '#ffffff';
  ctx.textAlign = 'left';
  ctx.textBaseline = 'middle';
  ctx.fillText(stamp, 28, 28.5);

  // 11. Top-Right Live Heart OAR Clearance & Heartbeat HUD Pill
  const heartHud = beamOn
    ? ('\u2665 Heart: ' + beamToHeartMm.toFixed(1) + ' mm clear \u00B7 71 bpm')
    : ('\u{1F6E1}\uFE0F Heart shielded \u00B7 ' + num(s.healthy_dose_gy, 0).toFixed(4) + ' Gy');
  drawBadge(ctx, heartHud, W - 14, 28,
            beamOn ? (isXray ? 'rgba(15, 23, 42, 0.88)' : 'rgba(255, 255, 255, 0.93)')
                   : (isXray ? 'rgba(6, 78, 59, 0.94)' : 'rgba(234, 247, 239, 0.96)'),
            beamOn ? (isXray ? '#fb7185' : '#fecaca') : '#4ade80',
            beamOn ? (isXray ? '#fecdd3' : '#991b1b') : (isXray ? '#bbf7d0' : '#15803d'), 'right');

  // 12. Bottom-Right Calibrated 10 mm Scale Bar
  const barLen = 10 * mmScale;
  const bx2 = W - 16, bx1 = bx2 - barLen, by = H - 15;
  ctx.strokeStyle = isXray ? '#cbd5e1' : '#475569';
  ctx.lineWidth = 2;
  ctx.beginPath();
  ctx.moveTo(bx1, by - 4); ctx.lineTo(bx1, by);
  ctx.lineTo(bx2, by); ctx.lineTo(bx2, by - 4);
  ctx.stroke();
  label(ctx, '10 mm', (bx1 + bx2) * 0.5, by - 10, isXray ? '#e2e8f0' : '#475569', 'center', 10.5, isXray);
}

function drawJitter(samples) {
  const ctx = jCtx;
  const dims = fitCanvas(jitterCanvas, ctx);
  const W = dims.W, H = dims.H;
  ctx.fillStyle = '#f8fbff';
  ctx.fillRect(0, 0, W, H);
  if (!Array.isArray(samples) || samples.length < 2) return;
  const maxVal = Math.max(100, ...samples);
  ctx.strokeStyle = 'rgba(30, 64, 120, 0.08)';
  ctx.lineWidth = 1;
  for (let i = 1; i <= 3; i++) {
    const y = (H * i) / 4;
    ctx.beginPath(); ctx.moveTo(0, y); ctx.lineTo(W, y); ctx.stroke();
  }
  const pts = samples.map((v, i) => [
    (i / (samples.length - 1)) * (W - 12) + 6,
    H - 12 - (Math.min(v, maxVal) / maxVal) * (H - 30)
  ]);
  ctx.beginPath();
  pts.forEach((p, i) => { if (i === 0) ctx.moveTo(p[0], p[1]); else ctx.lineTo(p[0], p[1]); });
  ctx.lineTo(pts[pts.length - 1][0], H - 12);
  ctx.lineTo(pts[0][0], H - 12);
  ctx.closePath();
  ctx.fillStyle = 'rgba(14, 124, 134, 0.10)';
  ctx.fill();
  ctx.beginPath();
  pts.forEach((p, i) => { if (i === 0) ctx.moveTo(p[0], p[1]); else ctx.lineTo(p[0], p[1]); });
  ctx.strokeStyle = '#0e7c86';
  ctx.lineWidth = 2;
  ctx.stroke();
  ctx.fillStyle = '#5b6b80';
  ctx.font = '11px ui-monospace, Consolas, monospace';
  ctx.textAlign = 'left';
  ctx.textBaseline = 'top';
  ctx.fillText('0 \u2013 ' + maxVal.toFixed(0) + ' \u00B5s deviation from the 2,000 \u00B5s period', 8, 6);
}

/* ---------------- Main UI update ---------------- */
function updateUI(s) {
  latest = s;
  renderHero(heroFor(s), s);

  // Treatment progress ring
  const presc = num(s.prescribed_dose_gy, PRESCRIBED_DEFAULT);
  const dose = num(s.tumor_dose_gy, 0);
  const frac = clamp(dose / presc, 0, 1);
  $('ringFg').setAttribute('stroke-dashoffset', (RING_LEN * (1 - frac)).toFixed(2));
  setText('ringPct', Math.round(frac * 100) + '%');
  setText('ringDose', dose.toFixed(2) + ' / ' + presc.toFixed(2) + ' Gy');

  // Protection scoreboard
  const healthy = num(s.healthy_dose_gy, 0);
  const naive = num(s.naive_healthy_dose_gy, 0);
  const scaleMax = Math.max(0.02, naive * 1.15, healthy * 1.15);
  $('barSafe').style.width = clamp((healthy / scaleMax) * 100, 0, 100).toFixed(1) + '%';
  $('barNaive').style.width = clamp((naive / scaleMax) * 100, 0, 100).toFixed(1) + '%';
  setText('healthyVal', healthy.toFixed(4) + ' Gy');
  setText('naiveVal', naive.toFixed(4) + ' Gy');
  setText('scoreCaption', naive > 0.00005
    ? 'So far OncoBeam-QNX has prevented ' + naive.toFixed(4) + ' Gy of unnecessary radiation from reaching healthy tissue this session.'
    : 'Whenever the beam is paused, we also calculate how much radiation an unprotected system would have sent into healthy tissue instead.');
  setText('tripTotal', String(s.total_trips));
  setText('tripMove', String(s.conformal_trips));
  setText('tripHack', String(s.plausibility_trips));
  setText('tripCrash', String(s.watchdog_trips));

  // Storm button state
  const storm = !!s.cpu_storm_active;
  $('btnStorm').classList.toggle('active', storm);
  setText('stormTitle', storm ? 'Stop the overload' : 'Overload the computer');
  setText('stormSub', storm ? 'The CPU is flooded right now \u2014 notice the safety switch still never misses a check.'
                            : 'Flood the CPU with busy work. The safety switch still checks every 2 ms.');

  // Why QNX live proof
  const pids = s.pids || {};
  setText('whyRestarts', String(s.ml_restart_count));
  setText('whyVitalPid', String(pids.interlock || '\u2014'));
  setText('whyTicks', Number(s.vital_ticks || 0).toLocaleString());
  setText('whyMisses', String(s.deadline_misses));
  setText('whyChain', s.audit_chain_valid ? 'verified \u2714 (' + s.audit_seq + ' events)' : 'TAMPERING DETECTED \u2716');

  // Timeline: rebuild only when new events arrive; refresh relative times in place once a second
  const nowLocal = Date.now();
  if (s.audit_seq !== lastAuditSeq) {
    renderTimeline(s);
    if (!$('engPanel').hidden) renderLedger(s);
    lastAuditSeq = s.audit_seq;
    lastTimelineRenderMs = nowLocal;
  } else if (nowLocal - lastTimelineRenderMs > 1000) {
    refreshTimelineAges(s.now_ms);
    lastTimelineRenderMs = nowLocal;
  }

  // Engineering panel (only when visible)
  if (!$('engPanel').hidden) {
    setText('pidVital', String(pids.interlock || '\u2014'));
    setText('pidSim', String(pids.sim || '\u2014'));
    setText('pidMl', String(pids.ml || '\u2014'));
    setText('pidSup', String(pids.supervisor || '\u2014'));
    const stVital = $('stVital');
    if (stVital) setText('stVital', s.vital_mlock_active ? 'mlock pinned' : 'isolated');
    const stMl = $('stMl');
    stMl.className = 'badge ' + (s.ml_alive ? 'ok' : 'bad');
    setText('stMl', s.ml_alive ? (s.ml_sandbox_locked ? 'sandboxed' : 'online') : 'restarting');
    const stStorm = $('stStorm');
    stStorm.className = 'badge ' + (storm ? 'warn' : 'ok');
    setText('stStorm', storm ? 'CPU overload' : 'nominal');
    setText('mRadius', num(s.conformal_radius_mm, 0).toFixed(2) + ' mm');
    setText('mCoverage', num(s.conformal_coverage_pct, 0).toFixed(1) + ' %');
    setText('mAlpha', num(s.alpha_t, 0).toFixed(3));
    setText('mTrackErr', num(s.tracking_error_mm, 0).toFixed(2) + ' mm');
    setText('mTripLat', num(s.last_trip_latency_us, 0).toFixed(1) + ' / ' + num(s.max_trip_latency_us, 0).toFixed(1) + ' \u00B5s');
    setText('mInfer', num(s.ml_inference_us, 0).toFixed(1) + ' \u00B5s');
    setText('mJitter', num(s.last_jitter_us, 0).toFixed(1) + ' / ' + num(s.p99_jitter_us, 0).toFixed(1) + ' / ' + num(s.max_jitter_us, 0).toFixed(1) + ' \u00B5s');
    setText('mTicks', s.vital_ticks + ' / ' + s.deadline_misses);
    const ch = String(s.audit_chain_hash || '');
    setText('mChainHash', ch.length > 26 ? (ch.slice(0, 23) + '\u2026') : ch);
    drawJitter(s.jitter_history);
  }

  drawPatient(s);
}

/* ---------------- Connection handling ---------------- */
function setConnection(ok) {
  const pill = $('connPill');
  if (ok) {
    pill.className = 'conn live';
    setText('connText', 'Live from QNX target');
    $('offlineBanner').hidden = true;
    return;
  }
  const stale = everConnected ? (Date.now() - lastOkMs) : 0;
  if (everConnected && stale < 1200) return; // ignore a single slow frame
  pill.className = 'conn lost';
  setText('connText', everConnected ? 'Reconnecting\u2026' : 'Connecting\u2026');
  if (everConnected) {
    $('offlineBanner').hidden = false;
    setText('offlineAge', '(last update ' + Math.round(stale / 1000) + ' s ago)');
    renderHero({ cls: 'offline', icon: '\u{1F50C}', kicker: 'NO LIVE DATA',
      title: 'Lost connection to the QNX target',
      detail: 'The console cannot reach OncoBeam-QNX right now, so the values shown may be out of date. It will reconnect automatically.' }, latest);
  }
}

async function poll() {
  let delay = POLL_MS;
  const ctl = (typeof AbortController !== 'undefined') ? new AbortController() : null;
  const timer = ctl ? setTimeout(() => ctl.abort(), 2000) : null;
  try {
    const r = await fetch('/api/state', { cache: 'no-store', signal: ctl ? ctl.signal : undefined });
    if (!r.ok) throw new Error('HTTP ' + r.status);
    const data = await r.json();
    lastOkMs = Date.now();
    everConnected = true;
    failCount = 0;
    setConnection(true);
    updateUI(data);
  } catch (e) {
    failCount++;
    delay = Math.min(2000, 150 * failCount);
    setConnection(false);
  } finally {
    if (timer) clearTimeout(timer);
  }
  setTimeout(poll, delay);
}

window.addEventListener('resize', () => { if (latest) drawPatient(latest); });
poll();
</script>
</body>
</html>
)ONCOUI";

} // namespace oncobeam

#endif // ONCOBEAM_HMI_UI_HPP
