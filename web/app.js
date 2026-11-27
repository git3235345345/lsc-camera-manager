"use strict";

let csrf = "";
let settings = null;
let statusData = null;
let pendingUntil = 0;
let networkReady = false;
let page = "live";
let settingsTab = "image";
let eventFilter = "all";
let previewPaused = false;
let previewBusy = false;
let previewURL = "";
let recordOn = false;
let restarting = false;
let restartBoot = "";
let bootID = "";
let area = { on: 0, invert: 0, mode: "rect", points: [] };
let areaDrag = null;
let areaDraft = [];
let storageInfo = null;
let storageBusy = false;
let files = [];
let modalResolve = null;

const $ = (s) => document.querySelector(s);
const $$ = (s) => Array.from(document.querySelectorAll(s));
const svg = (name, cls = "icon") =>
  `<svg class="${cls}" aria-hidden="true"><use href="#i-${name}"/></svg>`;

function notice(text, error = false) {
  const el = $("#notice");
  el.textContent = text;
  el.classList.toggle("error", error);
  el.classList.add("show");
  clearTimeout(notice.timer);
  notice.timer = setTimeout(() => el.classList.remove("show"), 4200);
}

async function api(path, data) {
  const options = { cache: "no-store", credentials: "same-origin" };
  if (data) {
    options.method = "POST";
    options.headers = {
      "Content-Type": "application/x-www-form-urlencoded",
      "X-CSRF-Token": csrf,
    };
    options.body = new URLSearchParams(data);
  }
  const response = await fetch("/api/" + path, options);
  let body;
  try {
    body = await response.json();
  } catch {
    throw new Error("The camera returned an invalid response.");
  }
  if (!response.ok) {
    throw new Error(body.error || "The action failed.");
  }
  return body;
}

function formSet(id, values) {
  const form = $(id);
  if (!form) return;
  for (const [key, value] of Object.entries(values || {})) {
    const field = form.elements[key];
    if (!field) continue;
    if (field.type === "checkbox") field.checked = !!Number(value);
    else field.value = value;
  }
}

function formValues(form) {
  const data = Object.fromEntries(new FormData(form));
  for (const field of form.querySelectorAll('input[type="checkbox"]')) {
    data[field.name] = field.checked ? "1" : "0";
  }
  return data;
}

function formatGB(kb) {
  return (Number(kb || 0) / 1048576).toFixed(1) + " GB";
}

function formatMB(kb) {
  return Math.max(0, Math.round(Number(kb || 0) / 1024)) + " MB";
}

function isUnknownTime(ts) {
  return !ts || Number(ts) < 978307200;
}

function when(ts, timeOnly = false) {
  if (isUnknownTime(ts)) return "Time unknown";
  const date = new Date(Number(ts) * 1000);
  if (timeOnly) {
    return date.toLocaleTimeString("en-GB", {
      hour: "2-digit",
      minute: "2-digit",
    });
  }
  return date.toLocaleString("en-GB", {
    day: "2-digit",
    month: "short",
    year: "numeric",
    hour: "2-digit",
    minute: "2-digit",
  });
}

function duration(seconds) {
  const total = Math.max(0, Number(seconds) || 0);
  if (total < 60) return "<1 minute";
  const minutes = Math.floor(total / 60);
  if (minutes < 60)
    return minutes + (minutes === 1 ? " minute" : " minutes");
  const hours = Math.floor(minutes / 60);
  return (
    hours + (hours === 1 ? " hour" : " hours") +
    (minutes % 60 ? " " + (minutes % 60) + " min" : "")
  );
}

function rtspUrl() {
  return "rtsp://" + location.hostname + ":554/sub_ch";
}

function setText(id, text) {
  const el = $("#" + id);
  if (el) el.textContent = text;
}

function setClass(id, cls, on) {
  const el = $("#" + id);
  if (el) el.classList.toggle(cls, on);
}

function modeLabel(mode) {
  return mode === "motion" ? "Motion" : mode === "both" ? "Both" : "People";
}

function faultText(mask) {
  const names = [
    "Management page",
    "Detection worker",
    "Video feed",
    "Telegram sender",
    "SD card missing",
    "SD card not writable",
    "SD card almost full",
    "Recording or snapshot failed",
    "Telegram delivery",
  ];
  return names
    .filter((_, index) => Number(mask || 0) & (1 << index))
    .join(" · ");
}

async function refreshStatus() {
  try {
    const s = await api("status");
    statusData = s;
    csrf = s.csrf || csrf;
    bootID = s.boot_id || "";
    recordOn = !!s.record_enabled;
    pendingUntil = Number(s.pending_until || 0);
    networkReady = !!s.network_ready;
    updateStatus(s);
    if (restarting && bootID && bootID !== restartBoot) {
      restarting = false;
      const button = $("#rebootButton");
      if (button) button.disabled = false;
      notice("Camera restarted.");
    }
  } catch {
    const connection = $("#connection");
    if (connection) connection.classList.add("warn");
    setText("connectionText", "Connection lost");
  }
}

function updateStatus(s) {
  const healthy = !!s.worker_ok && !!s.watchdog_ok;
  const connection = $("#connection");
  if (connection) connection.classList.toggle("warn", !healthy);
  setText("connectionText", healthy ? "Online" : "Attention");
  setText("topIp", location.hostname);
  setText("topUptime", duration(s.uptime));
  setText("liveIp", location.hostname);
  setText("footerUpdated", "Updated " + new Date().toLocaleTimeString("en-GB"));

  const storage = s.sd ? formatGB(s.free_kb) + " free" : "No SD card";
  setText("statusCamera", healthy ? "Online" : "Attention needed");
  setText("statusRecord", recordState(s));
  setText("statusDetection", modeLabel((settings && settings.detection && settings.detection.mode) || "human"));
  setText("statusStorage", storage);
  setText("statusTelegram", s.telegram_enabled ? "Active" : "Off");
  setText("statusLastMotion", s.last_motion ? when(s.last_motion) : "No motion yet");

  setText("recordChipText", recordOn ? "Recording" : "Idle");
  setClass("recordChip", "off", !recordOn);
  setText("detectChipText", "Detection: " + modeLabel((settings && settings.detection && settings.detection.mode) || "human"));
  setText("storageChipText", s.sd ? "SD " + formatGB(s.free_kb) : "No SD card");
  setText("settingsLiveState", recordOn ? "Recording" : "Idle");

  const recordToggle = $("#recordToggle");
  if (recordToggle) {
    recordToggle.innerHTML =
      svg(recordOn ? "pause" : "play") +
      (recordOn ? "Stop recording" : "Start recording");
    recordToggle.disabled = !s.sd || storageBusy || restarting;
    recordToggle.classList.toggle("danger", recordOn);
  }

  setText("fnRecord", recordOn ? "Active" : "Off");
  setText("fnDetection", modeLabel((settings && settings.detection && settings.detection.mode) || "human"));
  setText("fnTelegram", s.telegram_enabled ? "Active" : "Off");
  setText("fnStorage", s.sd ? formatGB(s.free_kb) + " free" : "No SD card");
  setText("fnNetwork", healthy ? location.hostname : "Offline");
  setText("fnMaintenance", healthy ? "Healthy" : "Attention");
  setText("sideCamera", healthy ? "Online" : "Attention");
  setText("sideRecording", recordState(s));
  setText("sideStorage", storage);
  setText("sideNetwork", location.hostname);
  setText("mUptime", duration(s.uptime));
  setText("mMemory", Math.round(Number(s.memory_kb || 0) / 1024) + " MB");
  setText("mWorker", s.worker_ok ? "Active" : "Not ready");
  setText("mGuardian", s.watchdog_ok ? "Active" : "Not ready");

  const det = s.detection || {};
  setText("detHuman", det.human ? "Yes" : "No");
  setText("detMotion", det.motion ? "Yes" : "No");
  setText("detLast", det.last_event ? when(det.last_event) : "—");
  setText("detCounts", (det.count_day || 0) + " / " + (det.count_hour || 0));
  const now = Math.floor(Date.now() / 1000);
  let testState = "";
  if (Number(det.test_until || 0) > now) {
    testState =
      "Test running until " +
      new Date(Number(det.test_until) * 1000).toLocaleTimeString("en-GB");
  } else if (det.last_skip && (!det.cooldown_until || Number(det.cooldown_until) > now)) {
    const reasons = {
      1: "cooldown",
      2: "hourly limit",
      3: "daily limit",
      4: "test mode",
    };
    testState = "Last skip: " + (reasons[det.last_skip] || det.last_skip);
  }
  setText("detTestState", testState);

  const pending = $("#networkPending");
  if (pending) pending.classList.toggle("hidden", !pendingUntil);
  const confirm = $("#confirmNetwork");
  if (confirm) confirm.disabled = !networkReady;
  countdown();
  const faults = faultText(s.faults);
  const maintenance = $("#fnMaintenance");
  if (maintenance) maintenance.title = faults || "No active faults";
}

function recordState(s) {
  if (storageBusy) return "Maintenance";
  if (!s.sd) return "Waiting for SD card";
  if (!s.record_enabled) return "Off";
  if (!s.clock_ready) return "Waiting for time";
  return "Active";
}

async function loadSettings() {
  settings = await api("settings");
  formSet("#recordForm", settings.record);
  formSet("#detectForm", settings.detection);
  setMode(settings.detection.mode || "human");
  setText("humanSensValue", settings.detection.human_sensitivity);
  setText("motionSensValue", settings.detection.motion_sensitivity);
  setZones(
    settings.detection.area_on,
    settings.detection.area_points,
    settings.detection.area_invert,
    settings.detection.area_x,
    settings.detection.area_y,
    settings.detection.area_w,
    settings.detection.area_h,
  );
  formSet("#telegramForm", settings.telegram);
  formSet("#networkForm", settings.network);
  const tokenState = $("#tokenState");
  if (tokenState) {
    tokenState.textContent = settings.telegram.has_token
      ? "A bot token is configured."
      : "No bot token configured yet.";
  }
  networkFields();
  updateAdvancedSummary();
  const image = await api("image");
  formSet("#imageForm", image);
  imageLabels();
  updateRtsp();
}

function setMode(mode) {
  const form = $("#detectForm");
  if (!form) return;
  form.elements.mode.value = mode;
  for (const button of $$("#modeSeg [data-mode]")) {
    button.classList.toggle("active", button.dataset.mode === mode);
  }
}

function updateAdvancedSummary() {
  const form = $("#detectForm");
  if (!form) return;
  const interval = form.elements.interval.value || 1;
  const cooldown = form.elements.cooldown.value || 0;
  const hour = form.elements.max_hour.value || 0;
  const day = form.elements.max_day.value || 0;
  setText(
    "advSummary",
    "Interval " + interval + " s · Cooldown " + cooldown + " s · " +
      (hour === "0" ? "unlimited/hour" : hour + "/hour") + " · " +
      (day === "0" ? "unlimited/day" : day + "/day"),
  );
}

function updateRtsp() {
  const url = rtspUrl();
  setText("rtspLink", url);
  const advanced = $("#rtspAdvanced");
  if (advanced) advanced.value = url;
}

function networkFields() {
  const form = $("#networkForm");
  if (!form) return;
  const dhcp = form.elements.dhcp.value === "1";
  for (const name of ["ip", "mask", "gateway"]) {
    const field = form.elements[name];
    if (!field) continue;
    field.disabled = dhcp;
    field.style.opacity = dhcp ? ".45" : "1";
  }
}

/* Detection area */
function clampArea(value, min, max) {
  return Math.max(min, Math.min(max, value));
}

function areaPoint(event) {
  const canvas = $("#areaCanvas");
  const rect = canvas.getBoundingClientRect();
  return {
    x: clampArea(((event.clientX - rect.left) / rect.width) * 100, 0, 100),
    y: clampArea(((event.clientY - rect.top) / rect.height) * 100, 0, 100),
  };
}

function parsePoints(value) {
  if (!value) return [];
  return String(value)
    .split("|")
    .map((zone) =>
      zone
        .split(";")
        .map((point) => {
          const [x, y] = point.split(",").map(Number);
          return { x, y };
        })
        .filter((point) => Number.isFinite(point.x) && Number.isFinite(point.y)),
    )
    .filter((zone) => zone.length >= 3);
}

function serializePoints() {
  return area.points
    .map((zone) =>
      zone.map((point) => Math.round(point.x) + "," + Math.round(point.y)).join(";"),
    )
    .join("|");
}

function zoneBBox(points) {
  if (!points.length) return { x: 0, y: 0, w: 100, h: 100 };
  let x0 = 100, y0 = 100, x1 = 0, y1 = 0;
  for (const zone of points) {
    for (const point of zone) {
      x0 = Math.min(x0, point.x);
      y0 = Math.min(y0, point.y);
      x1 = Math.max(x1, point.x);
      y1 = Math.max(y1, point.y);
    }
  }
  return { x: x0, y: y0, w: Math.max(1, x1 - x0), h: Math.max(1, y1 - y0) };
}

function syncArea() {
  const form = $("#detectForm");
  if (!form) return;
  const box = zoneBBox(area.points);
  form.elements.area_on.checked = !!area.on;
  form.elements.area_invert.checked = !!area.invert;
  form.elements.points.value = area.points.length ? serializePoints() : "";
  form.elements.area_x.value = Math.round(box.x);
  form.elements.area_y.value = Math.round(box.y);
  form.elements.area_w.value = Math.max(1, Math.round(box.w));
  form.elements.area_h.value = Math.max(1, Math.round(box.h));
  renderZones();
  drawArea();
}

function renderZones() {
  const list = $("#zoneList");
  if (!list) return;
  list.textContent = "";
  area.points.forEach((zone, index) => {
    const row = document.createElement("div");
    row.className = "zone";
    const number = document.createElement("span");
    number.className = "num";
    number.textContent = String(index + 1);
    const name = document.createElement("span");
    name.className = "zname";
    name.textContent = "Zone " + (index + 1);
    const points = document.createElement("small");
    points.textContent = zone.length + " points";
    const remove = document.createElement("button");
    remove.type = "button";
    remove.setAttribute("aria-label", "Delete zone " + (index + 1));
    remove.innerHTML = svg("trash");
    remove.onclick = () => {
      area.points.splice(index, 1);
      if (!area.points.length) area.on = 0;
      syncArea();
    };
    row.append(number, name, points, remove);
    list.append(row);
  });
}

function drawArea() {
  const canvas = $("#areaCanvas");
  if (!canvas) return;
  const context = canvas.getContext("2d");
  context.clearRect(0, 0, canvas.width, canvas.height);
  if (!area.on) return;
  const paint = (zone, draft) => {
    if (zone.length < 2) return;
    context.beginPath();
    context.moveTo((zone[0].x * canvas.width) / 100, (zone[0].y * canvas.height) / 100);
    for (let index = 1; index < zone.length; index++) {
      context.lineTo((zone[index].x * canvas.width) / 100, (zone[index].y * canvas.height) / 100);
    }
    context.closePath();
    context.fillStyle = draft ? "rgba(242,184,75,.16)" : "rgba(69,212,131,.2)";
    context.strokeStyle = draft ? "#f2b84b" : "#45d483";
    context.lineWidth = 3;
    context.fill();
    context.stroke();
  };
  area.points.forEach((zone) => paint(zone, false));
  if (areaDraft.length > 1) paint(areaDraft, true);
  if (areaDraft.length === 1) {
    context.beginPath();
    context.arc(
      (areaDraft[0].x * canvas.width) / 100,
      (areaDraft[0].y * canvas.height) / 100,
      5, 0, Math.PI * 2,
    );
    context.fillStyle = "#f2b84b";
    context.fill();
  }
}

function setZones(on, points, invert, ax, ay, aw, ah) {
  area.on = Number(on) ? 1 : 0;
  area.invert = Number(invert) ? 1 : 0;
  area.points = parsePoints(points || "");
  if (area.on && !area.points.length && Number(aw) > 0 && Number(ah) > 0) {
    const x = Number(ax), y = Number(ay), w = Number(aw), h = Number(ah);
    area.points = [[{ x, y }, { x: x + w, y }, { x: x + w, y: y + h }, { x, y: y + h }]];
  }
  areaDraft = [];
  syncArea();
}

function addZone(zone) {
  if (!zone || zone.length < 3) return;
  area.points.push(zone);
  area.on = 1;
  areaDraft = [];
  areaDrag = null;
  syncArea();
}

function closeDraft() {
  if (areaDraft.length >= 3) {
    area.points.push(areaDraft.slice());
    area.on = 1;
    areaDraft = [];
    syncArea();
  } else {
    areaDraft = [];
    drawArea();
  }
}

/* Preview */
function previewAllowed() {
  return (
    (page === "live" || page === "settings") &&
    !previewPaused &&
    !document.hidden &&
    !previewBusy &&
    !restarting
  );
}

async function previewFrame() {
  if (!csrf || !previewAllowed()) return;
  previewBusy = true;
  try {
    const stamp = await api("preview", {});
    if (stamp.paused) {
      const state = $("#previewState");
      state.textContent = "Preview pauses during motion or recording.";
      state.classList.remove("hidden");
      return;
    }
    const response = await fetch("/preview.jpg", {
      cache: "no-store",
      credentials: "same-origin",
    });
    if (!response.ok) throw new Error();
    const blob = await response.blob();
    const url = URL.createObjectURL(blob);
    for (const id of ["livePreview", "settingsLivePreview", "imagePreview", "areaPreview"]) {
      const image = $("#" + id);
      if (image) image.src = url;
    }
    if (previewURL) URL.revokeObjectURL(previewURL);
    previewURL = url;
    const state = $("#previewState");
    state.classList.add("hidden");
    const label = stamp.captured ? when(stamp.captured, true) : "Live";
    setText("previewTime", label);
    setText("settingsLiveTime", label);
  } catch {
    const state = $("#previewState");
    state.textContent = "Preview temporarily unavailable.";
    state.classList.remove("hidden");
  } finally {
    previewBusy = false;
  }
}

/* Navigation */
function showPage(name) {
  page = name;
  for (const section of $$(".page")) {
    section.classList.toggle("hidden", section.id !== "page-" + name);
  }
  for (const button of $$("[data-page]")) {
    const active = button.dataset.page === name;
    if (button.closest(".mainnav") || button.closest(".bottomnav")) {
      button.classList.toggle("active", active);
    }
  }
  if (name === "events") loadFiles();
  if (name === "live") loadFiles();
  if (name === "settings") showSettings(settingsTab);
  window.scrollTo({ top: 0, behavior: "smooth" });
}

function showSettings(tab) {
  settingsTab = tab || "image";
  for (const panel of $$(".settings-panel")) {
    panel.classList.toggle("hidden", panel.id !== "settings-" + settingsTab);
  }
  for (const button of $$("[data-settings]")) {
    if (button.closest(".subnav")) {
      button.classList.toggle("active", button.dataset.settings === settingsTab);
    }
  }
  if (settingsTab === "maintenance") loadStorage();
  if (settingsTab === "network") networkFields();
  if (settingsTab === "detection") drawArea();
  window.scrollTo({ top: 0, behavior: "smooth" });
}

/* Events */
async function loadFiles() {
  try {
    if (!csrf) return;
    const response = await api("files");
    files = (response.files || []).slice().sort((a, b) => b.timestamp - a.timestamp);
    renderFiles();
  } catch (error) {
    const grid = $("#eventGrid");
    if (grid) grid.textContent = error.message;
  }
}

function renderFiles() {
  const filtered = files.filter(
    (file) => eventFilter === "all" || file.kind === eventFilter,
  );
  const grid = $("#eventGrid");
  if (grid) {
    grid.textContent = "";
    for (const file of filtered) grid.append(makeEventCard(file));
    setClass("eventEmpty", "hidden", filtered.length > 0);
  }
  const recent = $("#recentEvents");
  if (recent) {
    recent.textContent = "";
    const latest = files.slice(0, 3);
    if (!latest.length) {
      const empty = document.createElement("p");
      empty.className = "empty";
      empty.textContent = "No events yet.";
      recent.append(empty);
    } else {
      for (const file of latest) recent.append(makeEventCard(file));
    }
  }
}

function makeEventCard(file) {
  const card = document.createElement("article");
  card.className = "event";
  card.tabIndex = 0;
  card.setAttribute("role", "button");
  card.setAttribute("aria-label", "Open " + (file.kind === "video" ? "recording" : "snapshot"));
  if (file.kind === "snapshot") {
    const image = document.createElement("img");
    image.loading = "lazy";
    image.alt = "Snapshot from " + when(file.timestamp);
    image.src = "/media?kind=snapshot&name=" + encodeURIComponent(file.name);
    card.append(image);
  } else {
    const nearby = files.find(
      (candidate) =>
        candidate.kind === "snapshot" &&
        Math.abs(Number(candidate.timestamp) - Number(file.timestamp)) <= 90,
    );
    if (nearby) {
      const image = document.createElement("img");
      image.loading = "lazy";
      image.alt = "Thumbnail for recording from " + when(file.timestamp);
      image.src =
        "/media?kind=snapshot&name=" + encodeURIComponent(nearby.name);
      card.append(image);
    } else {
      const placeholder = document.createElement("div");
      placeholder.className = "video-placeholder";
      placeholder.innerHTML = svg("video");
      card.append(placeholder);
    }
  }
  const tag = document.createElement("span");
  tag.className = "tag " + (file.kind === "video" ? "vid" : "snap");
  tag.textContent = file.kind === "video" ? "Recording" : "Snapshot";
  card.append(tag);
  if (file.kind === "video") {
    const play = document.createElement("span");
    play.className = "play";
    play.innerHTML = "<i>" + svg("play") + "</i>";
    card.append(play);
  }
  const meta = document.createElement("div");
  meta.className = "meta";
  meta.innerHTML =
    "<span>" + (isUnknownTime(file.timestamp) ? "Time unknown" : when(file.timestamp, true)) + "</span>";
  const right = document.createElement("span");
  right.innerHTML = svg(file.kind === "video" ? "clock" : "camera");
  right.append(file.kind === "video" ? "Video" : "Photo");
  meta.append(right);
  card.append(meta);
  card.onclick = () => openViewer(file);
  card.onkeydown = (event) => {
    if (event.key === "Enter" || event.key === " ") {
      event.preventDefault();
      openViewer(file);
    }
  };
  return card;
}

function openViewer(file) {
  const url = "/media?kind=" + file.kind + "&name=" + encodeURIComponent(file.name);
  const viewer = $("#viewer");
  const video = $("#viewerVideo");
  const photo = $("#viewerPhoto");
  setText("viewerTitle", (file.kind === "video" ? "Recording · " : "Snapshot · ") + when(file.timestamp));
  const download = $("#viewerDownload");
  download.href = url;
  download.download = file.name;
  video.classList.toggle("hidden", file.kind !== "video");
  photo.classList.toggle("hidden", file.kind !== "snapshot");
  video.pause();
  video.removeAttribute("src");
  photo.removeAttribute("src");
  if (file.kind === "video") {
    video.src = url;
    video.play().catch(() => {});
  } else {
    photo.src = url;
  }
  viewer.classList.remove("hidden");
}

function closeViewer() {
  const video = $("#viewerVideo");
  const photo = $("#viewerPhoto");
  video.pause();
  video.removeAttribute("src");
  photo.removeAttribute("src");
  $("#viewer").classList.add("hidden");
}

/* Modals */
function confirmAction(options) {
  return new Promise((resolve) => {
    const modal = $("#modal");
    const body = $("#modalBody");
    const confirm = $("#modalConfirm");
    const cancel = $("#modalCancel");
    modalResolve = resolve;
    setText("modalTitle", options.title || "Confirm");
    setText("modalText", options.text || "");
    body.textContent = "";
    if (options.body) body.innerHTML = options.body;
    let typed = !options.requireText;
    if (options.requireText) {
      const label = document.createElement("label");
      label.className = "field";
      label.textContent = "Type " + options.requireText + " to confirm";
      const input = document.createElement("input");
      input.autocomplete = "off";
      input.placeholder = options.requireText;
      input.oninput = () => {
        typed = input.value.trim().toUpperCase() === options.requireText;
        confirm.disabled = !typed;
      };
      label.append(input);
      body.append(label);
      setTimeout(() => input.focus(), 30);
    }
    confirm.textContent = options.confirmLabel || "Confirm";
    confirm.classList.toggle("danger", !!options.danger);
    confirm.disabled = !typed;
    const icon = $("#modalIcon");
    icon.innerHTML = svg(options.icon || "alert");
    modal.classList.remove("hidden");
    const finish = (value) => {
      modal.classList.add("hidden");
      modalResolve = null;
      confirm.onclick = null;
      cancel.onclick = null;
      document.removeEventListener("keydown", onKey);
      resolve(value);
    };
    const onKey = (event) => {
      if (event.key === "Escape") finish(false);
    };
    confirm.onclick = () => {
      if (!confirm.disabled) finish(true);
    };
    cancel.onclick = () => finish(false);
    document.addEventListener("keydown", onKey);
  });
}

/* Recording and tests */
async function testEvent() {
  try {
    await api("test", {});
    notice("Test event started. A snapshot and recording will be created.");
    setTimeout(() => {
      refreshStatus();
      loadFiles();
    }, 12000);
  } catch (error) {
    notice(error.message, true);
  }
}

async function startDetectionTest() {
  try {
    await api("detection/test", { seconds: "30" });
    notice("Detection test started for 30 seconds.");
    refreshStatus();
  } catch (error) {
    notice(error.message, true);
  }
}

async function setRecord(on) {
  if (!on) {
    const ok = await confirmAction({
      title: "Stop recording?",
      text: "New motion events will no longer be saved until recording is enabled again.",
      confirmLabel: "Stop recording",
      danger: true,
      icon: "pause",
    });
    if (!ok) return;
  }
  const button = $("#recordToggle");
  button.disabled = true;
  try {
    const pre = settings && settings.record ? settings.record.pre : 5;
    const post = settings && settings.record ? settings.record.post : 10;
    const human = settings && settings.detection && settings.detection.mode === "motion" ? 0 : 1;
    await api("recording", { enabled: on ? "1" : "0", pre, post, human });
    notice(on ? "Recording enabled." : "Recording disabled.");
    await loadSettings();
    await refreshStatus();
  } catch (error) {
    notice(error.message, true);
  } finally {
    button.disabled = false;
  }
}

/* Snapshot and preview controls */
async function downloadSnapshot() {
  try {
    const response = await fetch("/preview.jpg", {
      cache: "no-store",
      credentials: "same-origin",
    });
    if (!response.ok) throw new Error();
    const blob = await response.blob();
    const link = document.createElement("a");
    link.href = URL.createObjectURL(blob);
    link.download = "snapshot-" + new Date().toISOString().replace(/[:.]/g, "-") + ".jpg";
    link.click();
    setTimeout(() => URL.revokeObjectURL(link.href), 2000);
    notice("Snapshot downloaded.");
  } catch {
    notice("Snapshot could not be downloaded.", true);
  }
}

function togglePreview() {
  previewPaused = !previewPaused;
  const button = $("#previewToggle");
  button.innerHTML = svg(previewPaused ? "play" : "pause");
  button.title = previewPaused ? "Resume preview" : "Pause preview";
  button.setAttribute("aria-label", button.title);
  const state = $("#previewState");
  if (previewPaused) {
    state.textContent = "Preview paused.";
    state.classList.remove("hidden");
  } else {
    state.classList.add("hidden");
    previewFrame();
  }
}

function copyRtsp() {
  const text = rtspUrl();
  const done = () => notice("RTSP URL copied.");
  if (navigator.clipboard && window.isSecureContext) {
    navigator.clipboard.writeText(text).then(done).catch(() => notice(text, true));
  } else {
    const input = document.createElement("textarea");
    input.value = text;
    document.body.append(input);
    input.select();
    try {
      document.execCommand("copy");
      done();
    } catch {
      notice(text, true);
    }
    input.remove();
  }
}

/* Storage and maintenance */
async function loadStorage() {
  try {
    storageInfo = await api("storage");
    const s = storageInfo;
    const previousBusy = storageBusy;
    storageBusy = !!s.busy;
    const progress = $("#storageProgress");
    if (progress) {
      progress.classList.toggle("hidden", !s.busy && s.phase !== 4);
      progress.value = s.progress || 0;
    }
    setText(
      "storageStatus",
      s.busy
        ? (s.message || "Working…") + " " + (s.progress || 0) + "%"
        : s.phase === 4
          ? s.message
          : s.error
            ? s.message
            : s.supported
              ? "Card found · " + s.filesystem + " · " + formatGB(s.size_kb) + " total."
              : "No supported SD card found.",
    );
    const format = $("#formatStorage");
    if (format) format.disabled = !s.supported || s.busy || restarting;
    if (previousBusy && !s.busy) {
      notice(s.message || "Storage maintenance finished.", !!s.error);
      loadFiles();
      refreshStatus();
    }
    if (s.busy) setText("statusRecord", "Maintenance");
  } catch (error) {
    const format = $("#formatStorage");
    if (format) format.disabled = true;
    setText("storageStatus", error.message);
  }
}

async function formatStorage() {
  await loadStorage();
  if (!storageInfo || !storageInfo.supported || storageInfo.busy) return;
  const ok = await confirmAction({
    title: "Format SD card?",
    text: "All recordings, photos and backups on the SD card will be deleted. This cannot be undone.",
    body:
      '<div class="impact">' +
      "<div><b>" + formatGB(storageInfo.size_kb) + "</b>card capacity</div>" +
      "<div><b>" + formatGB(statusData ? statusData.free_kb : 0) + "</b>currently free</div>" +
      "<div><b>Recording stops</b>temporarily</div>" +
      "<div><b>No backup</b>is made automatically</div>" +
      "</div>",
    confirmLabel: "Format card",
    danger: true,
    requireText: "FORMAT",
    icon: "trash",
  });
  if (!ok) return;
  const button = $("#formatStorage");
  button.disabled = true;
  try {
    await api("storage/format", {
      confirmation: "FORMAT",
      card: storageInfo.card_token,
    });
    notice("Formatting requested. Leave the camera and card in place.");
    await loadStorage();
  } catch (error) {
    notice(error.message, true);
    await loadStorage();
  }
}

async function rebootCamera() {
  const ok = await confirmAction({
    title: "Restart camera?",
    text: "The camera will be unavailable for about a minute. Recording is interrupted.",
    confirmLabel: "Restart camera",
    icon: "wrench",
  });
  if (!ok) return;
  const button = $("#rebootButton");
  button.disabled = true;
  try {
    await api("reboot", {});
    restarting = true;
    restartBoot = bootID;
    notice("Camera restarting. This page will reconnect automatically.");
    setTimeout(() => refreshStatus(), 12000);
    setTimeout(() => refreshStatus(), 25000);
  } catch (error) {
    button.disabled = false;
    notice(error.message, true);
  }
}

/* Network */
async function applyNetwork(event) {
  event.preventDefault();
  const form = event.target;
  const data = formValues(form);
  data.ip = form.elements.ip.value;
  data.mask = form.elements.mask.value;
  data.gateway = form.elements.gateway.value;
  if (data.dhcp === "0" && (!data.ip || !data.mask || !data.gateway)) {
    notice("Enter an IP address, subnet mask and gateway for a static address.", true);
    return;
  }
  const ok = await confirmAction({
    title: "Apply network settings?",
    text: "The camera will test the new settings. If it cannot reconnect within 90 seconds, the previous settings are restored automatically.",
    confirmLabel: "Apply and test",
    icon: "wifi",
  });
  if (!ok) return;
  try {
    const response = await api("network", data);
    pendingUntil = Number(response.pending_until || 0);
    networkReady = false;
    notice("Testing the new network. Reconnect to the camera and keep the connection.");
    if (data.dhcp === "0" && data.ip && data.ip !== location.hostname) {
      const link = document.createElement("a");
      link.href = "http://" + data.ip + ":8081/";
      link.textContent = " Open camera at " + data.ip;
      link.style.marginLeft = "8px";
      $("#notice").append(link);
    }
    countdown();
    refreshStatus();
  } catch (error) {
    notice(error.message, true);
  }
}

async function confirmNetwork() {
  try {
    await api("network/confirm", {});
    notice("New network settings confirmed.");
    pendingUntil = 0;
    await refreshStatus();
  } catch (error) {
    notice(error.message, true);
  }
}

async function cancelNetwork() {
  if (!pendingUntil) {
    notice("No network test is pending.");
    return;
  }
  const ok = await confirmAction({
    title: "Restore previous network settings?",
    text: "The camera will return to the last working configuration. The connection may drop for a moment.",
    confirmLabel: "Restore now",
    icon: "wifi",
  });
  if (!ok) return;
  try {
    await api("network/cancel", {});
    notice("Previous network settings restored.");
    pendingUntil = 0;
    setTimeout(() => refreshStatus(), 10000);
  } catch (error) {
    notice("Restore requested. The camera may briefly disconnect.", true);
    setTimeout(() => refreshStatus(), 15000);
  }
}

function countdown() {
  const banner = $("#networkPending");
  const text = $("#networkCountdown");
  if (!banner || !text) return;
  if (!pendingUntil || pendingUntil <= Date.now() / 1000) {
    pendingUntil = 0;
    banner.classList.add("hidden");
    return;
  }
  banner.classList.remove("hidden");
  const left = Math.max(0, Math.ceil(pendingUntil - Date.now() / 1000));
  const minutes = Math.floor(left / 60);
  const seconds = String(left % 60).padStart(2, "0");
  text.textContent =
    (networkReady
      ? "Connection detected. Keep it or the previous settings return in "
      : "Reconnect to the new address. Automatic rollback in ") +
    minutes + ":" + seconds + ".";
  const confirm = $("#confirmNetwork");
  if (confirm) confirm.disabled = !networkReady;
}

/* Image form */
function imageLabels() {
  for (const key of ["brightness", "contrast", "saturation"]) {
    const output = $("#" + key + "Value");
    if (output) output.textContent = $("#imageForm").elements[key].value;
  }
}

/* Form handlers */
async function saveForm(form, path, message = "Settings saved.") {
  const button = form.querySelector('button[type="submit"]');
  if (button) button.disabled = true;
  try {
    await api(path, formValues(form));
    notice(message);
    await loadSettings();
    await refreshStatus();
  } catch (error) {
    notice(error.message, true);
  } finally {
    if (button) button.disabled = false;
  }
}

/* Wiring */
for (const button of $$("[data-page]")) {
  button.addEventListener("click", () => showPage(button.dataset.page));
}
for (const button of $$("[data-settings]")) {
  button.addEventListener("click", () => {
    showPage("settings");
    showSettings(button.dataset.settings);
  });
}
for (const button of $$("[data-filter]")) {
  button.addEventListener("click", () => {
    eventFilter = button.dataset.filter;
    for (const other of $$("[data-filter]")) {
      other.classList.toggle("active", other === button);
    }
    renderFiles();
  });
}
for (const button of $$("#modeSeg [data-mode]")) {
  button.addEventListener("click", () => setMode(button.dataset.mode));
}
for (const button of $$("#areaModeSeg [data-area-mode]")) {
  button.addEventListener("click", () => {
    area.mode = button.dataset.areaMode;
    areaDraft = [];
    areaDrag = null;
    for (const other of $$("#areaModeSeg [data-area-mode]")) {
      other.classList.toggle("active", other === button);
    }
    drawArea();
  });
}
for (const output of ["humanSensValue", "motionSensValue"]) {
  const element = $("#" + output);
  if (!element) continue;
  const input = element.parentElement.parentElement.querySelector('input[type="range"]');
  if (input) input.addEventListener("input", () => (element.textContent = input.value));
}

$("#openSettings").onclick = () => showPage("settings");
$("#snapshotBtn").onclick = downloadSnapshot;
$("#snapshotBtn2").onclick = downloadSnapshot;
$("#previewToggle").onclick = togglePreview;
$("#nightQuick").onclick = () => {
  showPage("settings");
  showSettings("image");
};
$("#fullscreen").onclick = () => {
  const player = $("#livePlayer");
  if (player && player.requestFullscreen) player.requestFullscreen().catch(() => {});
};
$("#copyRtsp").onclick = copyRtsp;
$("#copyRtspAdvanced").onclick = copyRtsp;
$("#recordToggle").onclick = () => setRecord(!recordOn);
$("#testEventLive").onclick = testEvent;
$("#testEvent").onclick = testEvent;
$("#testTelegram").onclick = testEvent;
$("#detTest").onclick = startDetectionTest;
$("#detTestQuick").onclick = () => {
  showPage("settings");
  showSettings("detection");
  setTimeout(() => $("#detTest")?.scrollIntoView({ behavior: "smooth", block: "center" }), 80);
};
$("#maintenanceQuick").onclick = () => {
  showPage("settings");
  showSettings("maintenance");
};
$("#refreshFiles").onclick = loadFiles;
$("#viewerClose").onclick = closeViewer;
$("#imageReset").onclick = () => {
  formSet("#imageForm", {
    flip: 0, mirror: 0, brightness: 50, contrast: 50, saturation: 50, night_mode: "auto",
  });
  imageLabels();
};
$("#areaNew").onclick = () => {
  areaDraft = [];
  area.on = 1;
  const on = $("#detectForm").elements.area_on;
  if (on) on.checked = true;
  syncArea();
  notice("Draw a new zone in the image.");
};
$("#areaUndo").onclick = () => {
  if (areaDraft.length) areaDraft = [];
  else area.points.pop();
  syncArea();
};
$("#areaClear").onclick = () => {
  area.points = [];
  areaDraft = [];
  area.on = 0;
  area.invert = 0;
  syncArea();
  notice("Detection area cleared. Save detection settings to apply.");
};
$("#areaPreset").onchange = (event) => {
  const preset = {
    full: [[0, 0], [100, 0], [100, 100], [0, 100]],
    center: [[20, 20], [80, 20], [80, 80], [20, 80]],
    lower: [[0, 50], [100, 50], [100, 100], [0, 100]],
  }[event.target.value];
  if (preset) {
    area.points = [preset.map(([x, y]) => ({ x, y }))];
    area.on = 1;
    areaDraft = [];
    syncArea();
  }
  event.target.value = "";
};
$("#detectForm").elements.area_on.onchange = () => {
  area.on = $("#detectForm").elements.area_on.checked ? 1 : 0;
  syncArea();
};
$("#detectForm").elements.area_invert.onchange = () => {
  area.invert = $("#detectForm").elements.area_invert.checked ? 1 : 0;
  syncArea();
};
const areaCanvas = $("#areaCanvas");
if (areaCanvas) {
  areaCanvas.addEventListener("pointerdown", (event) => {
    if (!area.on) return;
    const point = areaPoint(event);
    if (area.mode === "rect") {
      areaDrag = { start: point, current: point };
      areaCanvas.setPointerCapture(event.pointerId);
      drawArea();
      return;
    }
    if (area.mode === "poly") {
      if (
        areaDraft.length >= 3 &&
        Math.hypot(point.x - areaDraft[0].x, point.y - areaDraft[0].y) < 6
      ) {
        closeDraft();
        return;
      }
      areaDraft.push(point);
      drawArea();
      return;
    }
    if (area.mode === "brush") {
      areaDrag = { brush: true };
      areaDraft = [point];
      areaCanvas.setPointerCapture(event.pointerId);
      drawArea();
    }
  });
  areaCanvas.addEventListener("pointermove", (event) => {
    const point = areaPoint(event);
    if (areaDrag && areaDrag.start) {
      areaDrag.current = point;
      drawArea();
    } else if (areaDrag && areaDrag.brush) {
      const last = areaDraft[areaDraft.length - 1];
      if (!last || Math.hypot(point.x - last.x, point.y - last.y) > 1.5) {
        areaDraft.push(point);
        drawArea();
      }
    }
  });
  const finish = () => {
    if (areaDrag && areaDrag.start) {
      const a = areaDrag.start;
      const b = areaDrag.current;
      const x = Math.min(a.x, b.x);
      const y = Math.min(a.y, b.y);
      const w = Math.max(1, Math.abs(b.x - a.x));
      const h = Math.max(1, Math.abs(b.y - a.y));
      areaDrag = null;
      addZone([
        { x, y }, { x: x + w, y }, { x: x + w, y: y + h }, { x, y: y + h },
      ]);
    } else if (areaDrag && areaDrag.brush) {
      areaDrag = null;
      closeDraft();
    }
  };
  areaCanvas.addEventListener("pointerup", finish);
  areaCanvas.addEventListener("pointercancel", () => (areaDrag = null));
  areaCanvas.addEventListener("dblclick", (event) => {
    if (area.mode === "poly") {
      event.preventDefault();
      closeDraft();
    }
  });
}
$("#imageForm").oninput = imageLabels;
$("#imageForm").onsubmit = (event) => {
  event.preventDefault();
  saveForm(event.target, "image");
};
$("#recordForm").onsubmit = (event) => {
  event.preventDefault();
  $("#recordHuman").value =
    settings && settings.detection && settings.detection.mode === "motion" ? "0" : "1";
  saveForm(event.target, "recording");
};
$("#detectForm").onsubmit = (event) => {
  event.preventDefault();
  if (areaDraft.length >= 3) closeDraft();
  if (area.on && !area.points.length) {
    notice("Draw a detection area first.", true);
    return;
  }
  syncArea();
  saveForm(event.target, "detection");
};
$("#telegramForm").onsubmit = (event) => {
  event.preventDefault();
  saveForm(event.target, "telegram");
};
$("#networkForm").onsubmit = applyNetwork;
for (const name of ["interval", "cooldown", "max_hour", "max_day"]) {
  const field = $("#detectForm").elements[name];
  if (field) field.addEventListener("input", updateAdvancedSummary);
}
$("#networkForm").elements.dhcp.onchange = networkFields;
$("#confirmNetwork").onclick = confirmNetwork;
$("#cancelNetwork").onclick = cancelNetwork;
$("#networkPrevious").onclick = cancelNetwork;
$("#formatStorage").onclick = formatStorage;
$("#rebootButton").onclick = rebootCamera;

document.addEventListener("keydown", (event) => {
  if (event.key === "Escape" && !$("#viewer").classList.contains("hidden")) closeViewer();
});
document.addEventListener("visibilitychange", () => {
  if (!document.hidden) previewFrame();
});

/* Boot */
function updateClock() {
  setText("clock", new Date().toLocaleTimeString("en-GB", { hour: "2-digit", minute: "2-digit" }));
}
updateClock();
updateRtsp();
showPage("live");
refreshStatus()
  .then(loadSettings)
  .then(() => {
    loadFiles();
    loadStorage();
  })
  .catch((error) => notice(error.message, true));
setInterval(refreshStatus, 6000);
setInterval(loadStorage, 2000);
setInterval(previewFrame, 300);
setInterval(countdown, 1000);
setInterval(updateClock, 30000);
