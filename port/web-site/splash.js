// the splash page (index.html). Made by build/live/notes/splash-make.py from the old src/splash.ts
const CITIES = [{ "id": "paris-centre", "name": "Central Paris" }, { "id": "san-francisco", "name": "San Francisco" }];
const STATS = { "paris-centre": { "name": "Central Paris", "roadKm": 3419, "pathKm": 5689, "buildings": 219669, "landmarks": 2083, "baked": "2026-12-04" }, "san-francisco": { "name": "San Francisco", "roadKm": 1535, "pathKm": 1655, "buildings": 111645, "landmarks": 1603, "baked": "2026-11-16" } };
const TRAILER_URL = "trailer.mp4";
const TRAILER_POSTER = "og.jpg";
const SHOT_KEY = { "san-francisco": "sf", "paris-centre": "paris" };
const BLURB = {
  "san-francisco": "San Francisco, Marin County, and islands in the Bay",
  "paris-centre": "Paris, La Défense, and Versailles"
};
const NAME = { "paris-centre": "Paris" };
const MIN_MEMORY_GB = 8;
const MIN_THREADS = 4;
const STORE = "cycledash.splash";
const cities = CITIES;
const stats = STATS;
const $ = (sel) => document.querySelector(sel);
const ua = navigator.userAgent;
const ios = /iPhone|iPad|iPod/.test(ua) || navigator.platform === "MacIntel" && navigator.maxTouchPoints > 1;
const mobile = ios || /Android/.test(ua);
function deviceWarnings() {
  const out = [];
  if (mobile) out.push({ level: "warn", text: "Cycle Dash is made for desktop and laptop computers. On a phone or tablet it can run out of memory and close: Low graphics is chosen for you, and a computer is much better." });
  let gl = null;
  try {
    gl = document.createElement("canvas").getContext("webgl2");
  } catch {
  }
  if (!gl) {
    out.push({ level: "bad", text: "This browser has no WebGL 2, which the game needs. Try a current Chrome, Edge, Firefox or Safari, with hardware acceleration on." });
  } else {
    const info = gl.getExtension("WEBGL_debug_renderer_info");
    const renderer = info ? String(gl.getParameter(info.UNMASKED_RENDERER_WEBGL)) : "";
    if (/SwiftShader|llvmpipe|Software|Microsoft Basic Render/i.test(renderer)) {
      out.push({ level: "bad", text: "Your browser is drawing 3D without the graphics card (hardware acceleration is off or unavailable), so the game will be far too slow." });
    }
    gl.getExtension("WEBGL_lose_context")?.loseContext();
  }
  let shared = "serviceWorker" in navigator;
  try {
    if (!new WebAssembly.Memory({ initial: 1, maximum: 1, shared: true }).buffer) shared = false;
  } catch {
    shared = false;
  }
  if (!shared) out.push({ level: "bad", text: "This browser cannot share memory between threads, which the game needs (a private window can be the reason). Try a current Chrome or Edge." });
  else if (!mobile && /^((?!chrome|chromium|android|crios|fxios|edg).)*safari/i.test(ua)) out.push({ level: "warn", text: "Safari may run out of memory during a ride. Chrome is the better choice for this game." });
  const mem = navigator.deviceMemory;
  if (!mobile && mem !== void 0 && mem < MIN_MEMORY_GB) out.push({ level: "warn", text: `This computer reports ${mem} GB of memory. The game is happiest with ${MIN_MEMORY_GB} GB or more: try Low graphics if it struggles.` });
  if (!mobile && navigator.hardwareConcurrency && navigator.hardwareConcurrency < MIN_THREADS) out.push({ level: "warn", text: "This looks like an older computer: the game may be slow. Try Low graphics." });
  return out;
}
function load() {
  const base = { city: cities.find((c) => c.id === "san-francisco")?.id ?? cities[0].id, game: "delivery", time: "day", graphics: "auto" };   // (on a phone or tablet the game takes Phone by itself)
  try {
    const kept = JSON.parse(localStorage.getItem(STORE) ?? "{}");
    const c = { ...base, ...kept };
    if (mobile && !kept.phone && c.graphics === "low") c.graphics = "auto";   // (the page before 25 December chose Low on every phone by itself, and kept it)
    if (!cities.some((x) => x.id === c.city)) c.city = base.city;
    if (!["auto", "phone", "low", "medium", "high"].includes(c.graphics)) c.graphics = base.graphics;
    if (!["delivery", "tour", "free"].includes(c.game)) c.game = "delivery";
    if (!["dawn", "day", "dusk", "night"].includes(c.time)) c.time = "day";
    return c;
  } catch {
    return base;
  }
}
const choice = load();
const save = () => {
  try {
    localStorage.setItem(STORE, JSON.stringify(mobile ? { ...choice, phone: 1 } : choice));
  } catch {
  }
};
const gameUrl = (c) => GAME.url(c);
const imperial = /^en-(US|GB|LR|MM)/i.test(navigator.language);
const fmt = (n) => n.toLocaleString(void 0, { maximumFractionDigits: 0 });
const round = (n) => {
  const p = 10 ** Math.max(0, Math.floor(Math.log10(n)) - 1);
  return Math.floor(n / p) * p;
};
const dist = (km) => {
  const mi = km * 0.621371;
  return imperial ? `${fmt(round(mi))} mi <small>(${fmt(round(km))} km)</small>` : `${fmt(round(km))} km <small>(${fmt(round(mi))} mi)</small>`;
};
const shot = (id, time) => {
  const key = SHOT_KEY[id];
  return key ? `splash/${key}-${time}.jpg` : "og.jpg";
};
function render() {
  const grid = $("#cities");
  grid.innerHTML = "";
  let totalRoad = 0, totalBuildings = 0, totalLandmarks = 0;
  for (const c of cities) {
    const s = stats[c.id];
    if (s) {
      totalRoad += s.roadKm;
      totalBuildings += s.buildings;
      totalLandmarks += s.landmarks ?? 0;
    }
    const card = document.createElement("button");
    card.type = "button";
    card.className = "city";
    card.setAttribute("role", "radio");
    card.setAttribute("aria-checked", String(c.id === choice.city));
    card.innerHTML = `<div class="shot"><img alt="" loading="lazy" decoding="async"></div>
      <div class="body"><h3></h3><p class="blurb"></p>
      ${s ? `<dl><div><dt>Roads</dt><dd>${dist(s.roadKm)}</dd></div><div><dt>Paths &amp; trails</dt><dd>${dist(s.pathKm)}</dd></div>
      <div><dt>Buildings</dt><dd>${fmt(round(s.buildings))}+</dd></div>
      ${s.landmarks ? `<div><dt>Landmarks</dt><dd>${fmt(round(s.landmarks))}+</dd></div>` : ""}</dl>` : ""}</div>`;
    card.querySelector("h3").textContent = NAME[c.id] ?? c.name;
    card.querySelector(".blurb").textContent = BLURB[c.id] ?? "";
    const img = card.querySelector("img");
    img.onerror = () => {
      img.onerror = null;
      img.src = "og.jpg";
    };
    img.src = shot(c.id, choice.time);
    card.addEventListener("click", () => {
      choice.city = c.id;
      save();
      render();
    });
    grid.appendChild(card);
  }
  $("#total-road").innerHTML = dist(totalRoad);
  $("#total-buildings").textContent = `${fmt(round(totalBuildings))}+`;
  $("#total-landmarks").textContent = `${fmt(round(totalLandmarks))}+`;
  for (const group of document.querySelectorAll("[data-choice]")) {
    const key = group.dataset.choice;
    for (const b of group.querySelectorAll("button")) b.setAttribute("aria-checked", String(b.value === choice[key]));
  }
  const city = cities.find((c) => c.id === choice.city);
  for (const a of document.querySelectorAll("a.play")) {
    a.href = gameUrl(choice);
    a.querySelector(".play-city").textContent = city ? NAME[city.id] ?? city.name : "";
  }
  $("#hero-img").src = shot(choice.city, choice.time);
}
function wire() {
  for (const a of document.querySelectorAll("a.play")) a.addEventListener("click", () => { try { sessionStorage.setItem("tapped", "1"); } catch {} });   // the ride may make sound: somebody has clicked (engine/app/sound.cpp)
  for (const group of document.querySelectorAll("[data-choice]")) {
    const key = group.dataset.choice;
    group.addEventListener("click", (e) => {
      const b = e.target.closest("button");
      if (!b) return;
      choice[key] = b.value;
      save();
      render();
    });
  }
  $("#hero-img").onerror = function() {
    if (!this.src.endsWith("og.jpg")) this.src = "og.jpg";
  };
  const box = $("#trailer");
  if (!TRAILER_URL) {
    box.hidden = true;
  } else {
    const v = box.querySelector("video");
    v.poster = TRAILER_POSTER;
    v.src = TRAILER_URL;
    v.addEventListener("error", () => box.classList.add("missing"));
  }
  const warnings = deviceWarnings();
  const w = $("#warn");
  for (const x of warnings) {
    const p = document.createElement("p");
    p.className = x.level;
    p.textContent = x.text;
    w.appendChild(p);
  }
  w.hidden = warnings.length === 0;
}
wire();
render();
