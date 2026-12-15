/*
  ESP32 AUTO CHARGER POWER CUT - V2.4
  ====================================
  Startup Relay: ON
  Startup Mode: MANUAL
  Default Timer: 60 Minutes
  Custom Timer: 1-1440 Minutes

  Controls:
    1. START / STOP TIMER
    2. MANUAL POWER ON / OFF
    3. RESET TO 60 MINUTES

  WiFi:
    Home: HackerG
    Backup AP: AutoCharger-V2

  Board: ESP32 Dev Module
  Core: ESP32 3.3.12

  Libraries:
    WiFi.h
    WebServer.h
*/

// ============== WIFI CONFIGURATION ==============

#include <WiFi.h>
#include <WebServer.h>

const char* HOME_SSID = "your-wifi-name";
const char* HOME_PASS = "wifi-pass";

const char* AP_SSID = "AutoCharger-V2";
const char* AP_PASS = "AutoCharge123";

// ============== HARDWARE CONFIGURATION ==============

#define RELAY_PIN 15
#define RELAY_ACTIVE_LOW true

// ============== TIMER CONFIGURATION ==============

const uint32_t DEFAULT_MINUTES = 60;
const uint32_t MIN_MINUTES = 1;
const uint32_t MAX_MINUTES = 1440;

// ============== GLOBAL STATE ==============

WebServer server(80);

bool relayState = false;
bool timerRunning = false;
bool timerCompleted = false;
bool manualMode = false;

uint32_t configuredMinutes = DEFAULT_MINUTES;
uint32_t timerStartMs = 0;
uint32_t timerDurationMs = 0;

// ============== RELAY CONTROL ==============

void setRelay(bool state) {

  bool outputLevel = RELAY_ACTIVE_LOW ? !state : state;

  digitalWrite(RELAY_PIN, outputLevel ? HIGH : LOW);

  relayState = state;

  Serial.println(state ? "RELAY: ON" : "RELAY: OFF");
}

// Startup relay initialization.
// Commands ON and synchronizes the software state.

void relayInit() {

  // Preload output latch before enabling output.
  digitalWrite(
    RELAY_PIN,
    RELAY_ACTIVE_LOW ? LOW : HIGH
  );

  pinMode(RELAY_PIN, OUTPUT);

  // Startup state: ON, manual mode, no countdown.
  relayState = true;
  timerRunning = false;
  timerCompleted = false;
  manualMode = true;

  Serial.println("==========================");
  Serial.println("RELAY INITIALIZED");
  Serial.println("POWER: ON");
  Serial.println("MODE: MANUAL");
  Serial.println("TIMER: NOT RUNNING");
  Serial.println("==========================");
}

// ============== TIMER CONTROL ==============

void timerStart() {

  manualMode = false;

  timerDurationMs = configuredMinutes * 60000UL;
  timerStartMs = millis();

  timerRunning = true;
  timerCompleted = false;

  setRelay(true);

  Serial.printf(
    "Timer started: %lu minutes\n",
    (unsigned long)configuredMinutes
  );
}

void timerStop() {

  timerRunning = false;
  timerCompleted = false;
  manualMode = false;

  setRelay(false);

  Serial.println("Timer stopped. Power OFF.");
}

void timerReset() {

  timerRunning = false;
  timerCompleted = false;
  manualMode = false;

  configuredMinutes = DEFAULT_MINUTES;

  setRelay(false);

  Serial.println("Reset to 60 minutes. Power OFF.");
}

uint32_t timerRemainingSeconds() {

  if (!timerRunning) {

    return timerCompleted
      ? 0
      : configuredMinutes * 60UL;

  }

  uint32_t elapsed = millis() - timerStartMs;

  if (elapsed >= timerDurationMs) {
    return 0;
  }

  return (timerDurationMs - elapsed + 999) / 1000;
}

void timerUpdate() {

  if (
    timerRunning &&
    (uint32_t)(millis() - timerStartMs) >= timerDurationMs
  ) {

    timerRunning = false;
    timerCompleted = true;
    manualMode = false;

    setRelay(false);

    Serial.println("==========================");
    Serial.println("TIMER COMPLETED");
    Serial.println("CHARGER POWER CUT");
    Serial.println("==========================");
  }
}

// ============== MANUAL POWER CONTROL ==============

void manualPowerToggle() {

  // Cancel active timer when entering manual control.
  timerRunning = false;
  timerCompleted = false;

  manualMode = true;

  // Toggle relay.
  setRelay(!relayState);

  Serial.println(
    relayState ? "MANUAL POWER ON" : "MANUAL POWER OFF"
  );
}

// ============== WEB DASHBOARD ==============

const char INDEX_HTML[] PROGMEM = R"rawliteral(

<!DOCTYPE html>
<html lang="en">

<head>

<meta charset="UTF-8">

<meta name="viewport"
content="width=device-width,initial-scale=1,maximum-scale=1,user-scalable=no">

<meta name="theme-color" content="#080b18">

<title>Auto Charger V2.4</title>

<style>

* {
  box-sizing: border-box;
  -webkit-tap-highlight-color: transparent;
}

html, body {
  width: 100%;
  height: 100%;
  height: 100dvh;
  margin: 0;
  padding: 0;
  overflow: hidden;
  overscroll-behavior: none;
}

body {
  background: #080b18;
  color: #f8fafc;
  font-family: Arial, sans-serif;
  padding: 7px 10px;
}

.app {
  width: 100%;
  max-width: 440px;
  height: 100%;
  height: 100dvh;
  margin: auto;
  display: flex;
  flex-direction: column;
  gap: 7px;
  overflow: hidden;
}

.header {
  flex-shrink: 0;
  display: flex;
  justify-content: space-between;
  align-items: center;
  margin: 3px 2px;
  min-height: 39px;
}

.brand {
  font-size: 17px;
  font-weight: 800;
  letter-spacing: 1px;
}

.subtitle {
  font-size: 9px;
  color: #94a3b8;
  margin-top: 4px;
}

.version {
  background: #312e81;
  color: #c4b5fd;
  border-radius: 20px;
  padding: 7px 11px;
  font-size: 10px;
}

.card {
  flex-shrink: 0;
  background: #121a2c;
  border: 1px solid #29364f;
  border-radius: 15px;
  padding: 10px 13px;
  margin: 0;
}

.label {
  font-size: 9px;
  color: #94a3b8;
  letter-spacing: 1.2px;
  text-transform: uppercase;
}

.status-grid {
  display: grid;
  grid-template-columns: 1fr 1fr;
  gap: 10px;
}

.status-value {
  font-size: 17px;
  font-weight: 800;
  margin-top: 5px;
}

.green {
  color: #22e68b;
}

.red {
  color: #fb7185;
}

.small {
  font-size: 9px;
  margin-top: 3px;
  color: #94a3b8;
  word-break: break-word;
}

.divider {
  border-left: 1px solid #34445e;
  padding-left: 12px;
}

.timer-card {
  flex: 1;
  min-height: 0;
  display: flex;
  flex-direction: column;
  align-items: center;
  justify-content: center;
  text-align: center;
  padding: 5px;
}

.ring {
  width: min(24vh, 190px);
  height: min(24vh, 190px);
  max-width: 60vw;
  max-height: 60vw;
  flex-shrink: 1;
  margin: 8px auto;
  border-radius: 50%;
  background: conic-gradient(
    #16e78a var(--progress, 100%),
    #26344a 0
  );
  display: grid;
  place-items: center;
  position: relative;
}

.ring::before {
  content: "";
  position: absolute;
  inset: 9px;
  background: #121a2c;
  border-radius: 50%;
}

.ring-inner {
  position: relative;
  z-index: 1;
}

.timer {
  font-size: clamp(30px, 9vw, 43px);
  font-weight: 800;
  font-variant-numeric: tabular-nums;
  letter-spacing: 1px;
}

.total {
  color: #94a3b8;
  font-size: 11px;
  margin-top: 4px;
}

.timer-state {
  font-size: 9px;
  letter-spacing: 1px;
  color: #94a3b8;
  margin-top: 5px;
}

.preset-grid {
  display: grid;
  grid-template-columns: repeat(4, 1fr);
  gap: 5px;
  margin: 7px 0;
}

button {
  border: none;
  cursor: pointer;
  font-weight: 700;
  font-size: 13px;
  border-radius: 10px;
  padding: 8px 3px;
  color: white;
  touch-action: manipulation;
}

.preset {
  background: #26354e;
  border: 1px solid #394965;
}

.preset.active {
  background: #4c1d95;
  border-color: #a78bfa;
  color: #ddd6fe;
}

.custom-input {
  width: 100%;
  background: #080e1c;
  color: white;
  border: 1px solid #394965;
  border-radius: 10px;
  padding: 8px;
  font-size: 17px;
  text-align: center;
  margin-top: 6px;
}

.controls {
  display: grid;
  grid-template-columns: 1fr;
  margin-top: 8px;
  gap: 6px;
}

.main-button {
  width: 100%;
  padding: 12px;
  font-size: 14px;
  border-radius: 12px;
}

.start {
  background: #16a34a;
  color: white;
}

.stop {
  background: #dc2626;
  color: white;
}

.manual-on {
  background: #2563eb;
  color: white;
}

.manual-off {
  background: #dc2626;
  color: white;
}

.reset {
  width: 100%;
  background: #334155;
  padding: 9px;
  margin-top: 6px;
  font-size: 12px;
}

button:active {
  transform: scale(.98);
}

button:disabled {
  opacity: .55;
  cursor: wait;
}

.message {
  text-align: center;
  min-height: 13px;
  font-size: 10px;
  color: #fbbf24;
  margin-top: 5px;
}

.footer {
  display: none;
}

@media (max-height: 700px) {

  .app {
    gap: 5px;
  }

  .card {
    padding: 7px 10px;
  }

  .ring {
    width: min(19vh, 145px);
    height: min(19vh, 145px);
  }

  .preset {
    padding: 6px 2px;
  }

  .custom-input {
    padding: 6px;
  }

  .main-button {
    padding: 10px;
  }

  .reset {
    padding: 8px;
  }

}

@media (max-height: 580px) {

  .timer {
    font-size: 29px;
  }

  .ring {
    width: 110px;
    height: 110px;
  }

  .timer-card {
    padding: 2px;
  }

  .header {
    min-height: 30px;
  }

}

</style>

</head>

<body>

<div class="app">

  <div class="header">

    <div>
      <div class="brand">⚡ AUTO CHARGER</div>
      <div class="subtitle">POWER CUT CONTROLLER V2.4</div>
    </div>

    <div class="version">ESP32</div>

  </div>

  <!-- POWER AND WIFI STATUS -->

  <div class="card">

    <div class="status-grid">

      <div>

        <div class="label">Charger Output</div>

        <div class="status-value red" id="power">
          OFF
        </div>

        <div class="small" id="powerInfo">
          Checking output...
        </div>

      </div>

      <div class="divider">

        <div class="label">Wi-Fi Status</div>

        <div class="status-value green" id="wifi">
          Checking
        </div>

        <div class="small" id="wifiInfo">
          Connecting...
        </div>

        <div class="small" id="ipInfo"></div>

      </div>

    </div>

  </div>

  <!-- COUNTDOWN -->

  <div class="card timer-card">

    <div class="label">
      Charging Time Remaining
    </div>

    <div class="ring" id="ring">

      <div class="ring-inner">

        <div class="timer" id="timer">
          60:00
        </div>

        <div class="total" id="total">
          / 60:00
        </div>

      </div>

    </div>

    <div class="timer-state" id="timerState">
      CONNECTING...
    </div>

  </div>

  <!-- TIMER SETTINGS -->

  <div class="card">

    <div class="label">Select Duration</div>

    <div class="preset-grid">

      <button class="preset" onclick="pick(15)">15</button>
      <button class="preset" onclick="pick(30)">30</button>
      <button class="preset" onclick="pick(45)">45</button>
      <button class="preset active" onclick="pick(60)">60</button>

      <button class="preset" onclick="pick(90)">90</button>
      <button class="preset" onclick="pick(120)">120</button>
      <button class="preset" onclick="pick(180)">180</button>
      <button class="preset" onclick="pick(240)">240</button>

    </div>

    <div class="label">Custom Time (Minutes)</div>

    <input
      class="custom-input"
      type="number"
      id="minutes"
      min="1"
      max="1440"
      value="60"
      inputmode="numeric"
      placeholder="Enter minutes"
    >

    <div class="small">
      Minimum 1 · Maximum 1440 minutes
    </div>

    <!-- TIMER BUTTON -->

    <div class="controls">

      <button
        id="toggleButton"
        class="main-button start"
        onclick="toggleTimer()">

        ▶ START TIMER

      </button>

      <!-- MANUAL BUTTON -->

      <button
        id="manualButton"
        class="main-button manual-off"
        onclick="manualPower()">

        ■ POWER OFF

      </button>

    </div>

    <button
      class="reset"
      onclick="resetTimer()">

      ↻ RESET TO 60 MIN

    </button>

    <div class="message" id="message"></div>

  </div>

</div>

<script>

let initialised = false;
let lastStatus = null;
let requestBusy = false;

// ============== TIME FORMAT ==============

function formatTime(seconds) {

  const h = Math.floor(seconds / 3600);
  const m = Math.floor((seconds % 3600) / 60);
  const s = seconds % 60;

  const p = n => String(n).padStart(2, '0');

  if (h > 0) {
    return p(h) + ':' + p(m) + ':' + p(s);
  }

  return p(m) + ':' + p(s);
}

// ============== MESSAGE ==============

function showMessage(text) {
  document.getElementById('message').textContent = text;
}

// ============== PRESETS ==============

function pick(value) {

  document.getElementById('minutes').value = value;

  document.querySelectorAll('.preset').forEach(btn => {

    btn.classList.toggle(
      'active',
      Number(btn.textContent) === value
    );

  });
}

// ============== BUTTON STATES ==============

function updateToggleButton(running) {

  const button = document.getElementById('toggleButton');

  if (running) {

    button.textContent = '■ STOP TIMER';
    button.className = 'main-button stop';

  } else {

    button.textContent = '▶ START TIMER';
    button.className = 'main-button start';

  }
}

function updateManualButton(relay) {

  const button = document.getElementById('manualButton');

  if (relay) {

    button.textContent = '■ POWER OFF';
    button.className = 'main-button manual-off';

  } else {

    button.textContent = '⚡ POWER ON';
    button.className = 'main-button manual-on';

  }
}

// ============== API REQUEST ==============

async function api(url) {

  if (requestBusy) return null;

  requestBusy = true;

  document.getElementById('toggleButton').disabled = true;
  document.getElementById('manualButton').disabled = true;

  try {

    const response = await fetch(url, {
      cache: 'no-store'
    });

    const data = await response.json();

    if (!response.ok) {
      throw new Error(data.error || 'Request failed');
    }

    showMessage('');

    await refresh();

    return data;

  } catch (error) {

    showMessage(error.message || 'Connection error');

    return null;

  } finally {

    requestBusy = false;

    document.getElementById('toggleButton').disabled = false;
    document.getElementById('manualButton').disabled = false;

  }
}

// ============== TIMER START ==============

async function startTimer() {

  const value = Number(
    document.getElementById('minutes').value
  );

  if (
    !Number.isInteger(value) ||
    value < 1 ||
    value > 1440
  ) {

    showMessage('Enter valid time: 1-1440 minutes');

    return;
  }

  const result = await api(
    '/api/start?minutes=' + value
  );

  if (result) {
    showMessage('Timer started successfully');
  }
}

// ============== TIMER STOP ==============

async function stopTimer() {

  const result = await api('/api/stop');

  if (result) {
    showMessage('Timer stopped - Power OFF');
  }
}

// ============== SINGLE TIMER BUTTON ==============

async function toggleTimer() {

  if (requestBusy) return;

  if (lastStatus && lastStatus.running) {
    await stopTimer();
  } else {
    await startTimer();
  }
}

// ============== MANUAL POWER BUTTON ==============

async function manualPower() {

  if (requestBusy) return;

  const result = await api('/api/manual');

  if (result) {

    showMessage(
      result.relay
        ? 'Manual power ON - No timer'
        : 'Manual power OFF'
    );

  }
}

// ============== RESET ==============

async function resetTimer() {

  const result = await api('/api/reset');

  if (result) {

    document.getElementById('minutes').value = 60;

    pick(60);

    showMessage('Reset to 60 minutes - Power OFF');
  }
}

// ============== STATUS REFRESH ==============

async function refresh() {

  try {

    const response = await fetch('/api/status', {
      cache: 'no-store'
    });

    if (!response.ok) {
      throw new Error('Status unavailable');
    }

    const d = await response.json();

    lastStatus = d;

    // Timer button

    updateToggleButton(d.running);

    // Manual button follows relay state

    updateManualButton(d.relay);

    // Power status

    const power = document.getElementById('power');

    power.textContent = d.relay ? 'ON' : 'OFF';

    power.className =
      'status-value ' + (d.relay ? 'green' : 'red');

    document.getElementById('powerInfo').textContent =
      d.manual
        ? 'Manual control'
        : d.relay
          ? 'Timer controlled'
          : 'Output disconnected';

    // Wi-Fi status

    document.getElementById('wifi').textContent =
      d.homeConnected ? 'Connected' : 'AP Only';

    document.getElementById('wifiInfo').textContent =
      d.homeConnected
        ? 'SSID: ' + d.ssid
        : 'Home Wi-Fi unavailable';

    document.getElementById('ipInfo').textContent =
      d.homeConnected
        ? 'IP: ' + d.homeIP
        : 'AP IP: ' + d.apIP;

    // Timer display

    if (d.manual) {

      document.getElementById('timer').textContent = 'MANUAL';

      document.getElementById('total').textContent = '/ NO TIMER';

      document.getElementById('timerState').textContent =
        d.relay ? 'MANUAL POWER ON' : 'MANUAL POWER OFF';

      document.getElementById('ring').style.setProperty(
        '--progress',
        '100%'
      );

    } else {

      document.getElementById('timer').textContent =
        formatTime(d.remaining);

      document.getElementById('total').textContent =
        '/ ' + formatTime(d.minutes * 60);

      const percentage = d.running
        ? (d.remaining / (d.minutes * 60)) * 100
        : (d.completed ? 0 : 100);

      document.getElementById('ring').style.setProperty(
        '--progress',
        percentage + '%'
      );

      document.getElementById('timerState').textContent =
        d.running
          ? '● COUNTDOWN RUNNING'
          : d.completed
            ? '✓ TIME COMPLETED - POWER CUT'
            : 'READY TO START';
    }

    document.getElementById('timerState').style.color =
      d.manual
        ? (d.relay ? '#60a5fa' : '#94a3b8')
        : d.completed
          ? '#fb7185'
          : d.running
            ? '#22e68b'
            : '#94a3b8';

    // Load initial timer

    if (!initialised) {

      document.getElementById('minutes').value = d.minutes;

      initialised = true;
    }

  } catch (error) {

    document.getElementById('wifi').textContent = 'Disconnected';

    document.getElementById('wifiInfo').textContent =
      'Cannot reach ESP32';

  }
}

// ============== CUSTOM INPUT ==============

document.getElementById('minutes').addEventListener(
  'input',
  function() {

    document.querySelectorAll('.preset').forEach(btn => {
      btn.classList.remove('active');
    });

  }
);

// ============== LIVE UPDATE ==============

setInterval(refresh, 1000);

refresh();

</script>

</body>
</html>

)rawliteral";

// ============== JSON RESPONSE ==============

void sendJson(int code, const String& body) {

  server.sendHeader("Cache-Control", "no-store");

  server.sendHeader(
    "X-Content-Type-Options",
    "nosniff"
  );

  server.send(code, "application/json", body);
}

// ============== WEB HANDLERS ==============

void handleRoot() {

  server.send_P(200, "text/html", INDEX_HTML);

}

void handleStatus() {

  String json = "{";

  json += "\"relay\":";
  json += relayState ? "true" : "false";

  json += ",\"running\":";
  json += timerRunning ? "true" : "false";

  json += ",\"completed\":";
  json += timerCompleted ? "true" : "false";

  json += ",\"manual\":";
  json += manualMode ? "true" : "false";

  json += ",\"remaining\":";
  json += String(timerRemainingSeconds());

  json += ",\"minutes\":";
  json += String(configuredMinutes);

  json += ",\"homeConnected\":";
  json += WiFi.status() == WL_CONNECTED ? "true" : "false";

  json += ",\"ssid\":\"HackerG\"";

  json += ",\"homeIP\":\"";
  json += WiFi.localIP().toString();
  json += "\"";

  json += ",\"apIP\":\"";
  json += WiFi.softAPIP().toString();
  json += "\"";

  json += "}";

  sendJson(200, json);
}

// ============== TIMER VALIDATION ==============

bool parseMinutes(uint32_t &minutes) {

  if (!server.hasArg("minutes")) {
    return false;
  }

  String value = server.arg("minutes");
  value.trim();

  if (
    value.length() == 0 ||
    value.length() > 4
  ) {
    return false;
  }

  for (size_t i = 0; i < value.length(); i++) {

    if (!isDigit(value[i])) {
      return false;
    }
  }

  minutes = value.toInt();

  return (
    minutes >= MIN_MINUTES &&
    minutes <= MAX_MINUTES
  );
}

// ============== API HANDLERS ==============

void handleStart() {

  uint32_t minutes = configuredMinutes;

  if (server.hasArg("minutes")) {

    if (!parseMinutes(minutes)) {

      sendJson(
        400,
        "{\"error\":\"Timer must be 1-1440 minutes\"}"
      );

      return;
    }

    configuredMinutes = minutes;
  }

  timerStart();

  handleStatus();
}

void handleStop() {

  timerStop();

  handleStatus();
}

void handleReset() {

  timerReset();

  handleStatus();
}

void handleManual() {

  manualPowerToggle();

  handleStatus();
}

void handleNotFound() {

  sendJson(404, "{\"error\":\"Page not found\"}");

}

// ============== WIFI SETUP ==============

void wifiSetup() {

  WiFi.mode(WIFI_AP_STA);

  WiFi.setSleep(false);

  // Start backup AP

  bool apStarted = WiFi.softAP(
    AP_SSID,
    AP_PASS
  );

  Serial.println();
  Serial.println("========== WIFI SETUP ==========");

  if (apStarted) {

    Serial.println("Backup AP: STARTED");

    Serial.print("AP SSID: ");
    Serial.println(AP_SSID);

    Serial.print("AP IP: ");
    Serial.println(WiFi.softAPIP());

  } else {

    Serial.println("AP START FAILED!");

  }

  // Connect home Wi-Fi

  Serial.println();
  Serial.print("Connecting to Home WiFi");

  WiFi.begin(HOME_SSID, HOME_PASS);

  unsigned long start = millis();

  while (
    WiFi.status() != WL_CONNECTED &&
    millis() - start < 15000
  ) {

    delay(300);
    Serial.print(".");
  }

  if (WiFi.status() == WL_CONNECTED) {

    Serial.println();
    Serial.println("HOME WIFI CONNECTED");

    Serial.print("SSID: ");
    Serial.println(HOME_SSID);

    Serial.print("Home IP: ");
    Serial.println(WiFi.localIP());

  } else {

    Serial.println();
    Serial.println("HOME WIFI NOT AVAILABLE");
    Serial.println("Use ESP32 Backup AP.");

  }

  Serial.println("===============================");
}

// ============== SERVER SETUP ==============

void serverSetup() {

  server.on("/", HTTP_GET, handleRoot);

  server.on("/api/status", HTTP_GET, handleStatus);

  server.on("/api/start", HTTP_GET, handleStart);

  server.on("/api/stop", HTTP_GET, handleStop);

  server.on("/api/reset", HTTP_GET, handleReset);

  server.on("/api/manual", HTTP_GET, handleManual);

  server.onNotFound(handleNotFound);

  server.begin();

  Serial.println("Web server started.");
}

// ============== MAIN SETUP ==============

void setup() {

  // Relay is commanded ON immediately.
  relayInit();

  Serial.begin(115200);

  delay(300);

  Serial.println();
  Serial.println("================================");
  Serial.println(" ESP32 AUTO CHARGER POWER CUT");
  Serial.println(" VERSION 2.4");
  Serial.println("================================");

  Serial.println("Startup Power: ON");
  Serial.println("Startup Mode: MANUAL");
  Serial.println("Default Timer: 60 minutes");

  wifiSetup();

  serverSetup();

  Serial.println();
  Serial.println("SYSTEM READY");
  Serial.println("RELAY STATE: ON");
  Serial.println("TIMER: NOT RUNNING");
}

// ============== MAIN LOOP ==============

void loop() {

  server.handleClient();

  timerUpdate();

}
