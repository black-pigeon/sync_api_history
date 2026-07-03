"use strict";

const spectrumCanvas = document.getElementById("spectrumCanvas");
const waterfallCanvas = document.getElementById("waterfallCanvas");
const centerFreqInput = document.getElementById("centerFreq");
const sampleRateSelect = document.getElementById("sampleRate");
const fftSizeSelect = document.getElementById("fftSize");
const rxGainInput = document.getElementById("rxGain");
const smoothFramesInput = document.getElementById("smoothFrames");
const runButton = document.getElementById("runButton");
const fpsLabel = document.getElementById("fpsLabel");
const lineLabel = document.getElementById("lineLabel");
const peakLabel = document.getElementById("peakLabel");
const spanLabel = document.getElementById("spanLabel");
const rangeLabel = document.getElementById("rangeLabel");
const modeLabel = document.getElementById("modeLabel");
const connectionLabel = document.getElementById("connectionLabel");
const brandTitle = document.getElementById("brandTitle");

const spectrumCtx = spectrumCanvas.getContext("2d");
const waterfallCtx = waterfallCanvas.getContext("2d");

const state = {
  running: false,
  fftSize: Number(fftSizeSelect.value),
  sampleRateHz: Number(sampleRateSelect.value),
  centerFreqHz: Math.round(Number(centerFreqInput.value) * 1e6),
  rxGain: Number(rxGainInput.value),
  minDb: -120,
  maxDb: -20,
  smoothFrames: Number(smoothFramesInput.value),
  lineCount: 0,
  lastFrameTime: performance.now(),
  fps: 0,
  spectrum: new Float32Array(Number(fftSizeSelect.value)),
  smoothedSpectrum: new Float32Array(Number(fftSizeSelect.value)),
  haveSmoothedSpectrum: false,
  phase: 0,
  source: "local",
  websocket: null,
  reconnectTimer: 0,
  configApplying: false,
  pendingConfigApply: false,
  boardName: "IQTAXI",
};

function allowLocalSimulation() {
  return window.location.protocol === "file:";
}

const signals = [
  { offset: -0.24, width: 0.010, level: -36, drift: 0.010, rate: 0.27 },
  { offset: 0.08, width: 0.018, level: -48, drift: 0.018, rate: 0.19 },
  { offset: 0.31, width: 0.008, level: -56, drift: 0.012, rate: 0.43 },
];

function resizeCanvas(canvas) {
  const rect = canvas.getBoundingClientRect();
  const dpr = window.devicePixelRatio || 1;
  const width = Math.max(1, Math.floor(rect.width * dpr));
  const height = Math.max(1, Math.floor(rect.height * dpr));

  if (canvas.width !== width || canvas.height !== height) {
    canvas.width = width;
    canvas.height = height;
    return true;
  }
  return false;
}

function colorForDb(db) {
  const t = Math.max(0, Math.min(1, (db - state.minDb) / (state.maxDb - state.minDb)));
  const stops = [
    [0.00, 4, 7, 16],
    [0.18, 18, 41, 92],
    [0.38, 12, 129, 168],
    [0.58, 43, 203, 164],
    [0.76, 252, 202, 92],
    [1.00, 245, 85, 66],
  ];

  let lo = stops[0];
  let hi = stops[stops.length - 1];
  for (let i = 1; i < stops.length; i += 1) {
    if (t <= stops[i][0]) {
      lo = stops[i - 1];
      hi = stops[i];
      break;
    }
  }

  const span = Math.max(0.0001, hi[0] - lo[0]);
  const u = (t - lo[0]) / span;
  const r = Math.round(lo[1] + (hi[1] - lo[1]) * u);
  const g = Math.round(lo[2] + (hi[2] - lo[2]) * u);
  const b = Math.round(lo[3] + (hi[3] - lo[3]) * u);
  return [r, g, b];
}

function cssColorForDb(db) {
  const [r, g, b] = colorForDb(db);
  return `rgb(${r}, ${g}, ${b})`;
}

function formatMhz(hz) {
  const mhz = hz / 1e6;
  return mhz.toFixed(6).replace(/\.?0+$/, "");
}

function smoothingKeepFactor() {
  const frames = Math.max(1, Math.min(20, Number(state.smoothFrames) || 1));
  return frames <= 1 ? 0 : (frames - 1) / frames;
}

function noiseDb(bin, time) {
  const x = Math.sin(bin * 12.9898 + time * 0.0031) * 43758.5453;
  const frac = x - Math.floor(x);
  return -104 + frac * 10;
}

function simulatedSpectrum(now) {
  state.phase += 0.018;
  const data = new Float32Array(state.fftSize);
  const gainLift = (state.rxGain - 30) * 0.16;

  for (let i = 0; i < data.length; i += 1) {
    const normalized = i / Math.max(1, data.length - 1) - 0.5;
    let value = noiseDb(i, now) + gainLift;

    for (const signal of signals) {
      const center =
        signal.offset + Math.sin(state.phase * signal.rate) * signal.drift;
      const distance = normalized - center;
      const shape = Math.exp(-(distance * distance) / (2 * signal.width * signal.width));
      value += shape * (signal.level - value);
    }

    const ripple = Math.sin(i * 0.041 + state.phase * 2.2) * 1.4;
    data[i] = value + ripple;
  }

  return data;
}

function drawSpectrum(data) {
  resizeCanvas(spectrumCanvas);
  const width = spectrumCanvas.width;
  const height = spectrumCanvas.height;

  spectrumCtx.clearRect(0, 0, width, height);
  spectrumCtx.fillStyle = "#050607";
  spectrumCtx.fillRect(0, 0, width, height);

  spectrumCtx.strokeStyle = "#20272d";
  spectrumCtx.lineWidth = 1;
  for (let i = 1; i < 5; i += 1) {
    const y = Math.round((height * i) / 5);
    spectrumCtx.beginPath();
    spectrumCtx.moveTo(0, y);
    spectrumCtx.lineTo(width, y);
    spectrumCtx.stroke();
  }

  spectrumCtx.lineWidth = Math.max(2, window.devicePixelRatio || 1);

  for (let i = 1; i < data.length; i += 1) {
    const x0 = ((i - 1) / Math.max(1, data.length - 1)) * width;
    const x1 = (i / Math.max(1, data.length - 1)) * width;
    const t0 = Math.max(0, Math.min(1, (data[i - 1] - state.minDb) / (state.maxDb - state.minDb)));
    const t1 = Math.max(0, Math.min(1, (data[i] - state.minDb) / (state.maxDb - state.minDb)));
    const y0 = height - t0 * height;
    const y1 = height - t1 * height;
    spectrumCtx.strokeStyle = cssColorForDb((data[i - 1] + data[i]) * 0.5);
    spectrumCtx.beginPath();
    spectrumCtx.moveTo(x0, y0);
    spectrumCtx.lineTo(x1, y1);
    spectrumCtx.stroke();
  }
}

function drawWaterfallLine(data) {
  const resized = resizeCanvas(waterfallCanvas);
  const width = waterfallCanvas.width;
  const height = waterfallCanvas.height;

  if (resized) {
    waterfallCtx.fillStyle = "#050607";
    waterfallCtx.fillRect(0, 0, width, height);
  }

  if (height > 1) {
    waterfallCtx.drawImage(waterfallCanvas, 0, 0, width, height - 1, 0, 1, width, height - 1);
  }

  const image = waterfallCtx.createImageData(width, 1);
  for (let x = 0; x < width; x += 1) {
    const src = Math.min(data.length - 1, Math.floor((x * data.length) / width));
    const [r, g, b] = colorForDb(data[src]);
    const idx = x * 4;
    image.data[idx] = r;
    image.data[idx + 1] = g;
    image.data[idx + 2] = b;
    image.data[idx + 3] = 255;
  }
  waterfallCtx.putImageData(image, 0, 0);
}

function consumeSpectrumLine(data) {
  if (state.configApplying) {
    return;
  }

  if (data.length !== state.fftSize) {
    state.fftSize = data.length;
    state.smoothedSpectrum = new Float32Array(data.length);
    state.haveSmoothedSpectrum = false;
    if ([...fftSizeSelect.options].some((option) => Number(option.value) === data.length)) {
      fftSizeSelect.value = String(data.length);
    }
  }

  if (!state.haveSmoothedSpectrum || state.smoothedSpectrum.length !== data.length) {
    state.smoothedSpectrum = new Float32Array(data);
    state.haveSmoothedSpectrum = true;
  } else {
    const keep = smoothingKeepFactor();
    const add = 1 - keep;
    for (let i = 0; i < data.length; i += 1) {
      state.smoothedSpectrum[i] = state.smoothedSpectrum[i] * keep + data[i] * add;
    }
  }

  state.spectrum = state.smoothedSpectrum;
  state.lineCount += 1;
  drawSpectrum(state.spectrum);
  drawWaterfallLine(data);

  let peak = -Infinity;
  for (let i = 0; i < state.spectrum.length; i += 1) {
    peak = Math.max(peak, state.spectrum[i]);
  }
  peakLabel.value = `Peak ${peak.toFixed(1)} dB`;
  lineLabel.textContent = `${state.lineCount.toLocaleString()} lines`;
}

function updateLabels() {
  const spanMhz = state.sampleRateHz / 1e6;
  spanLabel.value = `Span ${spanMhz.toFixed(2)} MHz`;
  rangeLabel.textContent = `Range ${state.minDb} to ${state.maxDb} dB`;
}

function tick(now) {
  const dt = now - state.lastFrameTime;
  state.lastFrameTime = now;
  state.fps = state.fps * 0.88 + (1000 / Math.max(1, dt)) * 0.12;
  fpsLabel.textContent = `${state.fps.toFixed(0)} fps`;

  if (state.running && state.source === "local" && allowLocalSimulation()) {
    consumeSpectrumLine(simulatedSpectrum(now));
  }

  requestAnimationFrame(tick);
}

function syncConfigFromControls() {
  const nextFftSize = Number(fftSizeSelect.value);
  state.centerFreqHz = Math.round(Number(centerFreqInput.value) * 1e6);
  state.sampleRateHz = Number(sampleRateSelect.value);
  state.rxGain = Number(rxGainInput.value);
  state.smoothFrames = Number(smoothFramesInput.value);

  if (nextFftSize !== state.fftSize) {
    state.fftSize = nextFftSize;
    state.spectrum = new Float32Array(nextFftSize);
    state.smoothedSpectrum = new Float32Array(nextFftSize);
    state.haveSmoothedSpectrum = false;
  }

  updateLabels();
}

function clearDisplayState() {
  state.lineCount = 0;
  state.haveSmoothedSpectrum = false;
  state.spectrum = new Float32Array(state.fftSize);
  state.smoothedSpectrum = new Float32Array(state.fftSize);
  drawSpectrum(state.spectrum);
  resizeCanvas(waterfallCanvas);
  waterfallCtx.fillStyle = "#050607";
  waterfallCtx.fillRect(0, 0, waterfallCanvas.width, waterfallCanvas.height);
  lineLabel.textContent = "0 lines";
  peakLabel.value = "Peak -- dB";
}

function applyStatus(status) {
  if (status.board) {
    state.boardName = String(status.board);
    brandTitle.textContent = `${state.boardName} Waterfall`;
    document.title = `${state.boardName} Waterfall`;
  }
  state.sampleRateHz = Number(status.sample_rate_hz) || state.sampleRateHz;
  state.centerFreqHz = Number(status.center_freq_hz) || state.centerFreqHz;
  state.rxGain = Number(status.rx_gain) || state.rxGain;
  state.fftSize = Number(status.fft_size) || state.fftSize;

  centerFreqInput.value = formatMhz(state.centerFreqHz);
  rxGainInput.value = String(state.rxGain);
  if ([...sampleRateSelect.options].some((option) => Number(option.value) === state.sampleRateHz)) {
    sampleRateSelect.value = String(state.sampleRateHz);
  }
  if ([...fftSizeSelect.options].some((option) => Number(option.value) === state.fftSize)) {
    fftSizeSelect.value = String(state.fftSize);
  }
  updateLabels();
}

async function refreshStatus() {
  if (window.location.protocol === "file:") {
    return;
  }
  try {
    const response = await fetch("/api/status", { cache: "no-store" });
    if (!response.ok) {
      return;
    }
    const status = await response.json();
    applyStatus(status);
    setRunning(Boolean(status.running), false);
  } catch {
  }
}

async function sendConfigToBackend() {
  if (window.location.protocol === "file:") {
    return;
  }
  if (state.configApplying) {
    state.pendingConfigApply = true;
    return;
  }

  syncConfigFromControls();
  const params = new URLSearchParams({
    center_freq_hz: String(state.centerFreqHz),
    sample_rate_hz: String(state.sampleRateHz),
    rx_gain: String(state.rxGain),
    fft_size: String(state.fftSize),
  });

  state.configApplying = true;
  clearDisplayState();
  connectionLabel.textContent = "Applying RX settings";
  try {
    const response = await fetch(`/api/config?${params.toString()}`, { method: "POST" });
    if (!response.ok) {
      throw new Error(await response.text());
    }
    applyStatus(await response.json());
  } catch (error) {
    connectionLabel.textContent = `Config failed: ${String(error.message || error).trim()}`;
  } finally {
    state.configApplying = false;
    if (state.pendingConfigApply) {
      state.pendingConfigApply = false;
      window.setTimeout(sendConfigToBackend, 0);
      return;
    }
    updateSourceLabels();
  }
}

async function sendRunState(running) {
  if (window.location.protocol === "file:") {
    return;
  }
  const params = new URLSearchParams({ running: running ? "1" : "0" });
  const response = await fetch(`/api/run?${params.toString()}`, { method: "POST" });
  if (!response.ok) {
    throw new Error(await response.text());
  }
  applyStatus(await response.json());
}

function setRunning(running, sendToBackend = true) {
  state.running = running;
  runButton.setAttribute("aria-pressed", String(running));
  runButton.textContent = running ? "Stop" : "Start";
  if (running) {
    state.lineCount = 0;
  }
  updateSourceLabels();

  if (sendToBackend) {
    runButton.disabled = true;
    sendRunState(running)
      .catch((error) => {
        connectionLabel.textContent = `Run failed: ${String(error.message || error).trim()}`;
        state.running = !running;
        runButton.setAttribute("aria-pressed", String(state.running));
        runButton.textContent = state.running ? "Stop" : "Start";
      })
      .finally(() => {
        runButton.disabled = false;
        updateSourceLabels();
      });
  }
}

function updateSourceLabels() {
  if (!state.running) {
    modeLabel.textContent = "Idle";
    if (!state.configApplying) {
      connectionLabel.textContent = "Press Start to open IQTAXI";
    }
    return;
  }

  if (state.source === "websocket") {
    modeLabel.textContent = "WebSocket stream";
    if (!state.configApplying) {
      connectionLabel.textContent = "Connected to /waterfall";
    }
  } else if (state.source === "connecting") {
    modeLabel.textContent = "Connecting";
    connectionLabel.textContent = "Opening /waterfall";
  } else if (state.source === "reconnecting") {
    modeLabel.textContent = "Reconnecting";
    connectionLabel.textContent = "Waiting for /waterfall";
  } else {
    modeLabel.textContent = allowLocalSimulation() ? "Local simulation" : "Offline";
    connectionLabel.textContent = allowLocalSimulation() ? "Simulated source" : "No WebSocket stream";
  }
}

function websocketUrl() {
  const protocol = window.location.protocol === "https:" ? "wss:" : "ws:";
  return `${protocol}//${window.location.host}/waterfall`;
}

function startWebSocketSource() {
  if (window.location.protocol === "file:") {
    state.source = "local";
    updateSourceLabels();
    return;
  }

  state.source = "connecting";
  updateSourceLabels();

  const ws = new WebSocket(websocketUrl());
  state.websocket = ws;
  ws.binaryType = "arraybuffer";

  ws.addEventListener("open", () => {
    state.source = "websocket";
    updateSourceLabels();
  });

  ws.addEventListener("message", (event) => {
    if (!(event.data instanceof ArrayBuffer)) {
      return;
    }
    consumeSpectrumLine(new Float32Array(event.data));
  });

  ws.addEventListener("close", () => {
    if (state.websocket !== ws) {
      return;
    }
    state.websocket = null;
    state.source = allowLocalSimulation() ? "local" : "reconnecting";
    updateSourceLabels();
    window.clearTimeout(state.reconnectTimer);
    state.reconnectTimer = window.setTimeout(startWebSocketSource, 1500);
  });

  ws.addEventListener("error", () => {
    ws.close();
  });
}

for (const control of [centerFreqInput, sampleRateSelect, fftSizeSelect, rxGainInput]) {
  control.addEventListener("change", sendConfigToBackend);
}

smoothFramesInput.addEventListener("change", () => {
  state.smoothFrames = Number(smoothFramesInput.value);
  state.haveSmoothedSpectrum = false;
});

runButton.addEventListener("click", () => {
  setRunning(!state.running);
});

window.addEventListener("resize", () => {
  drawSpectrum(state.spectrum);
  resizeCanvas(waterfallCanvas);
});

syncConfigFromControls();
setRunning(false, false);
refreshStatus();
startWebSocketSource();
requestAnimationFrame(tick);
