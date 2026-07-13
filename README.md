<!DOCTYPE html>
<html lang="de">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width, initial-scale=1.0">
<title>Bewässerungsanlage — Steuertafel</title>
<style>
:root {
  --soil-dark:   #221c14;
  --soil-panel:  #2f2718;
  --soil-line:   #443925;
  --sand:        #efe6ce;
  --sand-dim:    #b9ab8a;
  --leaf:        #8bc267;
  --leaf-dim:    #4f6a3c;
  --amber:       #e0a63b;
  --water:       #4fa8c0;
  --rust:        #c1552f;

  --font-display: "JetBrains Mono", "SF Mono", Consolas, "Liberation Mono", monospace;
  --font-body: -apple-system, "Segoe UI", Roboto, Helvetica, Arial, sans-serif;

  --radius: 10px;
}

* { box-sizing: border-box; }

body {
  margin: 0;
  background: var(--soil-dark);
  color: var(--sand);
  font-family: var(--font-body);
  min-height: 100vh;
  position: relative;
}

.grid-bg {
  position: fixed;
  inset: 0;
  pointer-events: none;
  background-image:
    linear-gradient(var(--soil-line) 1px, transparent 1px),
    linear-gradient(90deg, var(--soil-line) 1px, transparent 1px);
  background-size: 34px 34px;
  opacity: 0.25;
  z-index: 0;
}

.topbar {
  position: relative;
  z-index: 1;
  display: flex;
  justify-content: space-between;
  align-items: center;
  padding: 18px 28px;
  border-bottom: 1px solid var(--soil-line);
  flex-wrap: wrap;
  gap: 10px;
}

.topbar__brand {
  display: flex;
  align-items: baseline;
  gap: 10px;
}

.topbar__brand h1 {
  font-family: var(--font-display);
  font-size: 1.05rem;
  letter-spacing: 0.12em;
  margin: 0;
  color: var(--sand);
}

.topbar__sub {
  font-size: 0.8rem;
  color: var(--sand-dim);
}

.topbar__dot {
  width: 9px; height: 9px;
  border-radius: 50%;
  background: var(--rust);
  box-shadow: 0 0 8px var(--rust);
  flex-shrink: 0;
}
.topbar__dot.online {
  background: var(--leaf);
  box-shadow: 0 0 8px var(--leaf);
}

.topbar__meta {
  font-family: var(--font-display);
  font-size: 0.85rem;
  color: var(--sand-dim);
}
.topbar__meta .sep { margin: 0 8px; opacity: 0.5; }

.panel-grid {
  position: relative;
  z-index: 1;
  display: grid;
  grid-template-columns: repeat(3, 1fr);
  gap: 18px;
  padding: 24px 28px 40px;
  max-width: 1180px;
  margin: 0 auto;
}

.card {
  background: var(--soil-panel);
  border: 1px solid var(--soil-line);
  border-radius: var(--radius);
  padding: 18px 20px 22px;
}

.card__label {
  font-family: var(--font-display);
  font-size: 0.72rem;
  letter-spacing: 0.14em;
  text-transform: uppercase;
  color: var(--sand-dim);
  margin: 0 0 14px;
}

.card__hint {
  font-size: 0.78rem;
  color: var(--sand-dim);
  margin: 10px 0 0;
  min-height: 1em;
}

/* ---------- Gauges ---------- */
.gauge-card { display: flex; flex-direction: column; align-items: center; text-align: center; }

.gauge { position: relative; width: 100%; max-width: 200px; }
.gauge__svg { width: 100%; display: block; }
.gauge__track { fill: none; stroke: var(--soil-line); stroke-width: 9; stroke-linecap: round; }
.gauge__value { fill: none; stroke: var(--leaf); stroke-width: 9; stroke-linecap: round;
  stroke-dasharray: 157; stroke-dashoffset: 157; transition: stroke-dashoffset 0.6s ease, stroke 0.6s ease; }

.gauge__readout {
  position: absolute; bottom: -6px; left: 0; right: 0;
  font-family: var(--font-display); font-size: 1.7rem; color: var(--leaf);
}

.readout-big {
  font-family: var(--font-display);
  font-size: 2.4rem;
  padding: 18px 0 8px;
}
.readout-big.amber { color: var(--amber); }
.readout-big.water { color: var(--water); }
.unit { font-size: 1rem; opacity: 0.7; margin-left: 4px; }

/* ---------- Pumpe ---------- */
.pump-card { display: flex; flex-direction: column; align-items: center; text-align: center; }

.pump-btn {
  width: 130px; height: 130px; border-radius: 50%;
  border: 2px solid var(--soil-line);
  background: radial-gradient(circle at 35% 30%, #3a3120, #241d13);
  color: var(--sand-dim);
  font-family: var(--font-display);
  font-size: 1rem; letter-spacing: 0.1em;
  cursor: pointer;
  position: relative;
  display: flex; align-items: center; justify-content: center;
  transition: box-shadow 0.3s, color 0.3s, border-color 0.3s;
}
.pump-btn:hover { border-color: var(--leaf-dim); }
.pump-btn[aria-pressed="true"] {
  color: var(--leaf);
  border-color: var(--leaf);
  box-shadow: 0 0 26px rgba(139, 194, 103, 0.45);
}
.pump-btn__ring {
  position: absolute; inset: 8px; border-radius: 50%;
  border: 1px dashed var(--soil-line);
}

/* ---------- Settings ---------- */
.row { display: flex; align-items: center; gap: 12px; margin-bottom: 16px; font-size: 0.88rem; }

.switch input { display: none; }
.switch__track {
  display: block; width: 40px; height: 22px; border-radius: 11px;
  background: var(--soil-line); position: relative; cursor: pointer; transition: background 0.25s;
}
.switch__thumb {
  position: absolute; top: 2px; left: 2px; width: 18px; height: 18px; border-radius: 50%;
  background: var(--sand-dim); transition: transform 0.25s, background 0.25s;
}
.switch input:checked + .switch__track { background: var(--leaf-dim); }
.switch input:checked + .switch__track .switch__thumb { transform: translateX(18px); background: var(--leaf); }

.field { margin-bottom: 14px; }
.field label { display: block; font-size: 0.78rem; color: var(--sand-dim); margin-bottom: 6px; }
.field input[type="range"] { width: 100%; accent-color: var(--leaf); }
.field input[type="number"], .field input[type="time"] {
  width: 100%; background: var(--soil-dark); border: 1px solid var(--soil-line);
  color: var(--sand); border-radius: 6px; padding: 7px 9px; font-family: var(--font-display);
}
.field-row { display: flex; gap: 12px; }
.field-row .field { flex: 1; }

.btn-secondary {
  width: 100%; padding: 10px; border-radius: 6px; border: 1px solid var(--leaf-dim);
  background: transparent; color: var(--leaf); font-family: var(--font-body); font-weight: 600;
  cursor: pointer; transition: background 0.2s;
}
.btn-secondary:hover { background: rgba(139, 194, 103, 0.12); }

/* ---------- Zeitpläne ---------- */
.schedule-card { grid-column: span 2; }

.schedule-list { list-style: none; margin: 0 0 16px; padding: 0; display: flex; flex-direction: column; gap: 8px; }
.schedule-item {
  display: flex; align-items: center; justify-content: space-between; gap: 10px;
  background: var(--soil-dark); border: 1px solid var(--soil-line); border-radius: 6px; padding: 8px 12px;
  font-size: 0.85rem;
}
.schedule-item__time { font-family: var(--font-display); color: var(--leaf); min-width: 52px; }
.schedule-item__days { color: var(--sand-dim); flex: 1; }
.schedule-item__del { background: none; border: none; color: var(--rust); cursor: pointer; font-size: 1rem; }

.schedule-new { display: flex; flex-wrap: wrap; gap: 8px; align-items: center; }
.schedule-new input[type="time"], .schedule-new input[type="number"] {
  background: var(--soil-dark); border: 1px solid var(--soil-line); color: var(--sand);
  border-radius: 6px; padding: 7px 9px; font-family: var(--font-display);
}
.schedule-new input[type="number"] { width: 64px; }

.day-picker { display: flex; gap: 4px; }
.day-picker button {
  width: 30px; height: 30px; border-radius: 5px; border: 1px solid var(--soil-line);
  background: var(--soil-dark); color: var(--sand-dim); font-size: 0.7rem; cursor: pointer;
}
.day-picker button.active { background: var(--leaf-dim); color: var(--sand); border-color: var(--leaf); }

.schedule-new .btn-secondary { width: auto; padding: 8px 14px; margin-left: auto; }

/* ---------- Verlauf ---------- */
.history-card { grid-column: span 3; }
#historyChart { width: 100%; height: 260px; display: block; }
.legend { display: flex; gap: 20px; margin-top: 10px; font-size: 0.78rem; color: var(--sand-dim); }
.dot { display: inline-block; width: 8px; height: 8px; border-radius: 50%; margin-right: 6px; }
.dot.leaf { background: var(--leaf); }
.dot.amber { background: var(--amber); }
.dot.water { background: var(--water); }

.footer {
  position: relative; z-index: 1;
  text-align: center; padding: 20px; color: var(--sand-dim); font-size: 0.75rem;
}

@media (max-width: 900px) {
  .panel-grid { grid-template-columns: repeat(2, 1fr); }
  .schedule-card, .history-card { grid-column: span 2; }
}
@media (max-width: 600px) {
  .panel-grid { grid-template-columns: 1fr; }
  .schedule-card, .history-card { grid-column: span 1; }
}

</style>
</head>
<body>

<div class="grid-bg"></div>

<header class="topbar">
  <div class="topbar__brand">
    <span class="topbar__dot" id="connDot"></span>
    <h1>BEWÄSSERUNGSANLAGE</h1>
    <span class="topbar__sub">ESP32 · Steuertafel</span>
  </div>
  <div class="topbar__meta">
    <span id="clock">--:--</span>
    <span class="sep">·</span>
    <span id="wifiSignal">WLAN --</span>
  </div>
</header>

<main class="panel-grid">

  <!-- Sensor-Anzeigen -->
  <section class="card gauge-card" aria-label="Bodenfeuchte">
    <h2 class="card__label">Bodenfeuchte</h2>
    <div class="gauge">
      <svg viewBox="0 0 120 70" class="gauge__svg">
        <path d="M 10 65 A 50 50 0 0 1 110 65" class="gauge__track"/>
        <path d="M 10 65 A 50 50 0 0 1 110 65" class="gauge__value" id="soilArc"/>
      </svg>
      <div class="gauge__readout">
        <span id="soilValue">--</span><span class="unit">%</span>
      </div>
    </div>
    <p class="card__hint" id="soilHint">Sensor wird gelesen…</p>
  </section>

  <section class="card gauge-card" aria-label="Temperatur">
    <h2 class="card__label">Temperatur</h2>
    <div class="readout-big amber">
      <span id="tempValue">--</span><span class="unit">°C</span>
    </div>
    <p class="card__hint">DHT22 Lufttemperatur</p>
  </section>

  <section class="card gauge-card" aria-label="Luftfeuchtigkeit">
    <h2 class="card__label">Luftfeuchtigkeit</h2>
    <div class="readout-big water">
      <span id="humValue">--</span><span class="unit">%</span>
    </div>
    <p class="card__hint">DHT22 relative Feuchte</p>
  </section>

  <!-- Pumpensteuerung -->
  <section class="card pump-card">
    <h2 class="card__label">Pumpe</h2>
    <button class="pump-btn" id="pumpBtn" aria-pressed="false">
      <span class="pump-btn__ring"></span>
      <span class="pump-btn__label" id="pumpBtnLabel">AUS</span>
    </button>
    <p class="card__hint" id="pumpHint">Manuell schalten</p>
  </section>

  <!-- Automatik-Einstellungen -->
  <section class="card settings-card">
    <h2 class="card__label">Automatik</h2>

    <div class="row">
      <label class="switch">
        <input type="checkbox" id="autoModeToggle">
        <span class="switch__track"><span class="switch__thumb"></span></span>
      </label>
      <span>Automatisch bei Trockenheit gießen</span>
    </div>

    <div class="field">
      <label for="thresholdInput">Schwelle: <b id="thresholdOut">30</b>&nbsp;%</label>
      <input type="range" id="thresholdInput" min="0" max="100" value="30">
    </div>

    <div class="field-row">
      <div class="field">
        <label for="durationInput">Dauer (Sek.)</label>
        <input type="number" id="durationInput" min="1" max="300" value="15">
      </div>
      <div class="field">
        <label for="lockoutInput">Sperre (Min.)</label>
        <input type="number" id="lockoutInput" min="1" max="1440" value="60">
      </div>
    </div>

    <button class="btn-secondary" id="saveSettingsBtn">Einstellungen speichern</button>
    <p class="card__hint" id="settingsSavedHint"></p>
  </section>

  <!-- Zeitpläne -->
  <section class="card schedule-card">
    <h2 class="card__label">Zeitpläne</h2>
    <ul class="schedule-list" id="scheduleList"></ul>

    <div class="schedule-new">
      <input type="time" id="newTime" value="06:00">
      <input type="number" id="newDuration" min="1" max="300" value="15" title="Dauer in Sekunden">
      <div class="day-picker" id="dayPicker">
        <button type="button" data-day="1">Mo</button>
        <button type="button" data-day="2">Di</button>
        <button type="button" data-day="3">Mi</button>
        <button type="button" data-day="4">Do</button>
        <button type="button" data-day="5">Fr</button>
        <button type="button" data-day="6">Sa</button>
        <button type="button" data-day="0">So</button>
      </div>
      <button class="btn-secondary" id="addScheduleBtn">+ Zeitplan hinzufügen</button>
    </div>
  </section>

  <!-- Verlauf -->
  <section class="card history-card">
    <h2 class="card__label">Verlauf</h2>
    <canvas id="historyChart" width="900" height="260"></canvas>
    <div class="legend">
      <span><i class="dot leaf"></i>Bodenfeuchte %</span>
      <span><i class="dot amber"></i>Temperatur °C</span>
      <span><i class="dot water"></i>Bewässerung</span>
    </div>
  </section>

</main>

<footer class="footer">Läuft lokal auf dem ESP32 im Heimnetz</footer>

<script>
const TAGE_KURZ = ["So", "Mo", "Di", "Mi", "Do", "Fr", "Sa"];
let ausgewaehlteTage = new Set();
let letzterStatus = null;

// ---------- Hilfsfunktionen ----------
async function apiGet(pfad) {
  const res = await fetch(pfad);
  if (!res.ok) throw new Error("Fehler bei " + pfad);
  return res.json();
}
async function apiSend(pfad, methode, body) {
  const res = await fetch(pfad, {
    method: methode,
    headers: { "Content-Type": "application/json" },
    body: body ? JSON.stringify(body) : undefined
  });
  if (!res.ok) throw new Error("Fehler bei " + pfad);
  return res.json().catch(() => ({}));
}

function formatZeit(unixSek) {
  const d = new Date(unixSek * 1000);
  return d.toLocaleTimeString("de-DE", { hour: "2-digit", minute: "2-digit" });
}

// ---------- Status abrufen & anzeigen ----------
async function statusAktualisieren() {
  try {
    const s = await apiGet("/api/status");
    letzterStatus = s;
    document.getElementById("connDot").classList.add("online");

    document.getElementById("clock").textContent = formatZeit(s.zeit);
    document.getElementById("wifiSignal").textContent = "WLAN " + (s.wlanSignal ?? "--") + " dBm";

    // Bodenfeuchte-Gauge
    const soil = s.bodenfeuchte ?? 0;
    document.getElementById("soilValue").textContent = soil;
    const arc = document.getElementById("soilArc");
    const umfang = 157;
    arc.style.strokeDashoffset = umfang - (umfang * soil / 100);
    arc.style.stroke = soil < s.feuchteSchwelle ? "#c1552f" : "#8bc267";
    const hint = document.getElementById("soilHint");
    hint.textContent = soil < s.feuchteSchwelle ? "Unter Schwellenwert — trocken" : "Feuchtigkeit im grünen Bereich";

    document.getElementById("tempValue").textContent =
      s.temperatur !== null ? s.temperatur.toFixed(1) : "--";
    document.getElementById("humValue").textContent =
      s.luftfeuchte !== null ? s.luftfeuchte.toFixed(1) : "--";

    // Pumpe
    const btn = document.getElementById("pumpBtn");
    btn.setAttribute("aria-pressed", s.pumpeAn ? "true" : "false");
    document.getElementById("pumpBtnLabel").textContent = s.pumpeAn ? "AN" : "AUS";

    // Einstellungen (nur beim ersten Laden in Formulare übernehmen)
    if (!window.__einstellungenGeladen) {
      document.getElementById("autoModeToggle").checked = s.autoModus;
      document.getElementById("thresholdInput").value = s.feuchteSchwelle;
      document.getElementById("thresholdOut").textContent = s.feuchteSchwelle;
      document.getElementById("durationInput").value = s.bewaesserungSek;
      document.getElementById("lockoutInput").value = s.autoSperreMin;
      window.__einstellungenGeladen = true;
    }
  } catch (e) {
    document.getElementById("connDot").classList.remove("online");
  }
}

// ---------- Pumpe schalten ----------
document.getElementById("pumpBtn").addEventListener("click", async () => {
  const aktuellAn = document.getElementById("pumpBtn").getAttribute("aria-pressed") === "true";
  document.getElementById("pumpHint").textContent = "Schalte...";
  try {
    await apiSend("/api/pump", "POST", { an: !aktuellAn });
  } catch (e) { /* ignorieren, nächstes Polling korrigiert Anzeige */ }
  document.getElementById("pumpHint").textContent = "Manuell schalten";
  statusAktualisieren();
});

// ---------- Einstellungen ----------
const thresholdInput = document.getElementById("thresholdInput");
thresholdInput.addEventListener("input", () => {
  document.getElementById("thresholdOut").textContent = thresholdInput.value;
});

document.getElementById("saveSettingsBtn").addEventListener("click", async () => {
  const body = {
    autoModus: document.getElementById("autoModeToggle").checked,
    feuchteSchwelle: parseInt(thresholdInput.value, 10),
    bewaesserungSek: parseInt(document.getElementById("durationInput").value, 10),
    autoSperreMin: parseInt(document.getElementById("lockoutInput").value, 10)
  };
  await apiSend("/api/settings", "POST", body);
  const hint = document.getElementById("settingsSavedHint");
  hint.textContent = "Gespeichert ✓";
  setTimeout(() => (hint.textContent = ""), 2500);
});

// ---------- Zeitpläne ----------
document.querySelectorAll("#dayPicker button").forEach(btn => {
  btn.addEventListener("click", () => {
    const tag = btn.dataset.day;
    btn.classList.toggle("active");
    if (ausgewaehlteTage.has(tag)) ausgewaehlteTage.delete(tag);
    else ausgewaehlteTage.add(tag);
  });
});

async function zeitplaeneLaden() {
  const liste = await apiGet("/api/schedules");
  const container = document.getElementById("scheduleList");
  container.innerHTML = "";
  if (liste.length === 0) {
    container.innerHTML = '<li class="schedule-item"><span class="schedule-item__days">Noch keine Zeitpläne angelegt</span></li>';
    return;
  }
  liste.forEach(z => {
    const li = document.createElement("li");
    li.className = "schedule-item";
    const zeitStr = String(z.stunde).padStart(2, "0") + ":" + String(z.minute).padStart(2, "0");
    const tageStr = z.tage.map((an, i) => an ? TAGE_KURZ[i] : null).filter(Boolean).join(" ") || "—";
    li.innerHTML = `
      <span class="schedule-item__time">${zeitStr}</span>
      <span class="schedule-item__days">${tageStr} · ${z.dauerSek}s</span>
      <button class="schedule-item__del" title="Löschen" data-id="${z.id}">✕</button>
    `;
    container.appendChild(li);
  });
  container.querySelectorAll(".schedule-item__del").forEach(b => {
    b.addEventListener("click", async () => {
      await apiSend("/api/schedules?id=" + b.dataset.id, "DELETE");
      zeitplaeneLaden();
    });
  });
}

document.getElementById("addScheduleBtn").addEventListener("click", async () => {
  const zeit = document.getElementById("newTime").value || "06:00";
  const [stunde, minute] = zeit.split(":").map(Number);
  const dauer = parseInt(document.getElementById("newDuration").value, 10) || 15;
  const tage = [0, 1, 2, 3, 4, 5, 6].map(i => ausgewaehlteTage.has(String(i)));
  if (!tage.includes(true)) {
    alert("Bitte mindestens einen Wochentag auswählen.");
    return;
  }
  await apiSend("/api/schedules", "POST", { stunde, minute, dauerSek: dauer, tage });
  ausgewaehlteTage.clear();
  document.querySelectorAll("#dayPicker button").forEach(b => b.classList.remove("active"));
  zeitplaeneLaden();
});

// ---------- Verlaufsdiagramm (Canvas, ohne externe Bibliothek) ----------
async function verlaufZeichnen() {
  const daten = await apiGet("/api/history");
  const canvas = document.getElementById("historyChart");
  const ctx = canvas.getContext("2d");
  const breite = canvas.width, hoehe = canvas.height;
  ctx.clearRect(0, 0, breite, hoehe);

  if (!daten || daten.length < 2) {
    ctx.fillStyle = "#b9ab8a";
    ctx.font = "13px monospace";
    ctx.fillText("Noch nicht genug Daten für den Verlauf...", 16, 30);
    return;
  }

  const padding = { top: 16, right: 16, bottom: 24, left: 34 };
  const plotW = breite - padding.left - padding.right;
  const plotH = hoehe - padding.top - padding.bottom;

  const zeiten = daten.map(d => d.t);
  const minT = Math.min(...zeiten), maxT = Math.max(...zeiten);
  const spanT = Math.max(maxT - minT, 1);

  const x = t => padding.left + ((t - minT) / spanT) * plotW;
  const yPct = v => padding.top + plotH - (v / 100) * plotH; // für 0-100 Werte (Feuchte)

  // Temperatur-Skala: 0-45°C auf gleiche Höhe gemappt
  const yTemp = v => padding.top + plotH - (Math.min(Math.max(v, 0), 45) / 45) * plotH;

  // Gitterlinien
  ctx.strokeStyle = "#443925";
  ctx.lineWidth = 1;
  for (let i = 0; i <= 4; i++) {
    const y = padding.top + (plotH / 4) * i;
    ctx.beginPath();
    ctx.moveTo(padding.left, y);
    ctx.lineTo(breite - padding.right, y);
    ctx.stroke();
  }

  function linieZeichnen(werteFn, farbe) {
    ctx.strokeStyle = farbe;
    ctx.lineWidth = 2;
    ctx.beginPath();
    let begonnen = false;
    daten.forEach(d => {
      const wert = werteFn(d);
      if (wert === null || wert === undefined) return;
      const px = x(d.t), py = wert;
      if (!begonnen) { ctx.moveTo(px, py); begonnen = true; }
      else ctx.lineTo(px, py);
    });
    ctx.stroke();
  }

  linieZeichnen(d => (d.soil !== undefined ? yPct(d.soil) : null), "#8bc267");
  linieZeichnen(d => (d.temp !== null && d.temp !== undefined ? yTemp(d.temp) : null), "#e0a63b");

  // Bewässerungs-Ereignisse als Punkte markieren
  ctx.fillStyle = "#4fa8c0";
  daten.forEach(d => {
    if (d.pump) {
      ctx.beginPath();
      ctx.arc(x(d.t), padding.top + plotH - 4, 3, 0, Math.PI * 2);
      ctx.fill();
    }
  });

  // Achsenbeschriftung (Zeit)
  ctx.fillStyle = "#b9ab8a";
  ctx.font = "11px monospace";
  ctx.fillText(formatZeit(minT), padding.left, hoehe - 6);
  ctx.fillText(formatZeit(maxT), breite - padding.right - 40, hoehe - 6);
}

// ---------- Uhrzeit lokal weiterlaufen lassen zwischen Abfragen ----------
setInterval(() => {
  if (letzterStatus) {
    letzterStatus.zeit += 1;
    document.getElementById("clock").textContent = formatZeit(letzterStatus.zeit);
  }
}, 1000);

// ---------- Initialisierung ----------
statusAktualisieren();
zeitplaeneLaden();
verlaufZeichnen();

setInterval(statusAktualisieren, 4000);
setInterval(verlaufZeichnen, 60000);

</script>
</body>
</html>
