/*
  PRIORITY-X - single-junction emergency vehicle priority (tabletop prototype)
  Board: ESP32 Dev Module.   Educational model only - never connect to real traffic signals.

  Libraries (Arduino Library Manager):
    - MFRC522 (by GithubCommunity)
    - LiquidCrystal_I2C (by Frank de Brabander)
    - ESP32Servo (only if USE_SERVO = 1)
  Built into the ESP32 core: WiFi, WebServer, Preferences, SPI, Wire, mbedtls.
  Put px_crypto.h in the same folder as this file.

  Serial console (115200 baud) test commands:
    n / e  simulate an emergency request on North-South / East-West (no tag)
    p      simulate a pedestrian request
    f      inject a fault (both greens on) to demo the conflict monitor
    r      recover from fault mode
    w      toggle Wi-Fi off/on (proves the signals keep running without network)
    c      clear stored tag counters (use after re-provisioning tags)
    s      print statistics
*/
#include <WiFi.h>
#include <WebServer.h>
#include <Preferences.h>
#include <SPI.h>
#include <Wire.h>
#include <MFRC522.h>
#include <LiquidCrystal_I2C.h>
#include <esp_task_wdt.h>
#include "px_crypto.h"
#include "console_page.h"   // gzipped control-center page, served at /console (see tools/make_console_header.py)

// ======================= CONFIG =======================
#define SECURE_MODE 1      // 1 = keyed credential (UID + MAC + counter), 0 = UID whitelist only
#define USE_SERVO   0      // 1 = lower a model barrier during the emergency corridor

const char* WIFI_SSID = "YOUR_WIFI";       // used if reachable...
const char* WIFI_PASS = "YOUR_PASSWORD";
const char* AP_SSID   = "PRIORITY-X";      // ...otherwise the ESP32 makes its own network
const char* AP_PASS   = "priorityx1";
const char* API_TOKEN = "change-me-123";   // required by /api/dispatch (change it; shown in the console)

// Demonstration timings (NOT real road timings)
const uint32_t G_MS = 10000, Y_MS = 3000, AR_MS = 2000;
const uint32_t MIN_G = 4000;               // minimum green served before cutting it short
const uint32_t EMG_HOLD = 8000;            // emergency green hold
const uint32_t SEL_WINDOW = 20000;         // approach selection stays valid this long

// LDR: wired 3V3 - LDR - GPIO35 - 10k - GND  => darker = LOWER reading. Calibrate via Serial.
const int LDR_DARK = 1200, LDR_LIGHT = 1800;

// Pins
const uint8_t PIN_SS = 5, PIN_RST = 27, PIN_SCK = 18, PIN_MOSI = 23, PIN_MISO = 19;
const uint8_t PIN_NS_R = 13, PIN_NS_Y = 14, PIN_NS_G = 16;
const uint8_t PIN_EW_R = 17, PIN_EW_Y = 25, PIN_EW_G = 26;
const uint8_t PIN_PIR = 34, PIN_LDR = 35, PIN_SERVO = 32, PIN_BUZ = 33;
const uint8_t PIN_BTN_NS = 4, PIN_BTN_EW = 15;   // approach selector buttons (to GND)

// ======================= TYPES / GLOBALS =======================
enum Phase : uint8_t { NS_G, NS_Y, AR1, EW_G, EW_Y, AR2 };
enum Approach : uint8_t { NS = 0, EW = 1, APP_NONE = 2 };

const char* PN[]  = {"NS-GREEN", "NS-YELLOW", "ALL-RED", "EW-GREEN", "EW-YELLOW", "ALL-RED"};
const char* VEH[] = {"?", "AMBULANCE", "FIRE-RESCUE", "POLICE", "ORGAN-TRANSPORT"};

struct Req { bool used; Approach app; uint8_t type; uint8_t prio; uint32_t tReq; };
struct LogEntry { uint32_t t; char m[56]; };

struct Wl { const char* uid; uint8_t type; uint8_t prio; };
const Wl WHITELIST[] = {                    // used only when SECURE_MODE = 0 (put YOUR tag UIDs here)
  {"AABBCCDD", 1, 1}, {"11223344", 2, 2}, {"55667788", 3, 3}, {"99AABBCC", 4, 1}
};

MFRC522 rfid(PIN_SS, PIN_RST);
LiquidCrystal_I2C lcd(0x27, 16, 2);        // try 0x3F if the screen stays blank
WebServer server(80);
Preferences prefs;

#if USE_SERVO
#include <ESP32Servo.h>
Servo barrierServo;
#endif

Phase phase = AR1;                          // always boot into all-red
uint32_t phaseStart = 0;
bool faultMode = false, rfidOk = false, nightMode = false, pedPending = false;

Req q[4];
bool emergency = false, emgGreenSeen = false;
Approach emgApp = NS;
uint8_t emgType = 1, emgPrio = 1;
uint32_t emgTReq = 0, emgUntil = 0;

Approach selApp = APP_NONE;
uint32_t selUntil = 0;

uint32_t reqCount = 0, authOk = 0, authFail = 0, pedServed = 0, latCount = 0, latSum = 0, lastLat = 0;

LogEntry logBuf[40];
uint8_t logHead = 0, logCount = 0;

String msg1, msg2;
uint32_t msgUntil = 0;

// Buzzer patterns: alternating ON/OFF durations in ms, terminated by 0
const uint16_t P_OK[]   = {120, 80, 120, 0};
const uint16_t P_DENY[] = {600, 0};
const uint16_t P_EMG[]  = {80, 0};
const uint16_t* bSeq = nullptr;
uint8_t bIdx = 0;
uint32_t bNext = 0;

// ======================= LOGGING =======================
void logEvent(const char* fmt, ...) {
  char buf[56];
  va_list ap;
  va_start(ap, fmt);
  vsnprintf(buf, sizeof(buf), fmt, ap);
  va_end(ap);
  logBuf[logHead].t = millis();
  strncpy(logBuf[logHead].m, buf, 55);
  logBuf[logHead].m[55] = 0;
  logHead = (logHead + 1) % 40;
  if (logCount < 40) logCount++;
  Serial.printf("[%lu] %s\n", (unsigned long)millis(), buf);
}

// ======================= BUZZER =======================
void beep(const uint16_t* s) {
  if (nightMode) return;                    // quiet at night
  bSeq = s; bIdx = 0;
  digitalWrite(PIN_BUZ, HIGH);
  bNext = millis() + s[0];
}
void buzzTick() {
  if (!bSeq || millis() < bNext) return;
  bIdx++;
  if (bSeq[bIdx] == 0) { digitalWrite(PIN_BUZ, LOW); bSeq = nullptr; return; }
  digitalWrite(PIN_BUZ, (bIdx % 2 == 0) ? HIGH : LOW);
  bNext = millis() + bSeq[bIdx];
}

// ======================= LAMPS / LCD =======================
void setLamps(Phase p) {
  digitalWrite(PIN_NS_R, !(p == NS_G || p == NS_Y));
  digitalWrite(PIN_NS_Y, p == NS_Y);
  digitalWrite(PIN_NS_G, p == NS_G);
  digitalWrite(PIN_EW_R, !(p == EW_G || p == EW_Y));
  digitalWrite(PIN_EW_Y, p == EW_Y);
  digitalWrite(PIN_EW_G, p == EW_G);
}

char lampOf(Approach a) {
  if (faultMode) return 'R';
  Phase g = (a == NS) ? NS_G : EW_G;
  Phase y = (a == NS) ? NS_Y : EW_Y;
  if (phase == g) return 'G';
  if (phase == y) return 'Y';
  return 'R';
}

void showMsg(const String& a, const String& b, uint32_t ms = 2500) {
  msg1 = a; msg2 = b; msgUntil = millis() + ms;
}

String pad16(String s) {
  if (s.length() > 16) s = s.substring(0, 16);
  while (s.length() < 16) s += ' ';
  return s;
}

void updateLCD() {
  static uint32_t lastDraw = 0;
  static String last1, last2;
  if (millis() - lastDraw < 200) return;
  lastDraw = millis();
  String l1, l2;
  if (faultMode) {
    l1 = "** FAULT **"; l2 = "ALL-RED FLASH";
  } else if (millis() < msgUntil) {
    l1 = msg1; l2 = msg2;
  } else if (emergency) {
    l1 = String(VEH[emgType]) + " P" + emgPrio;
    l2 = String("CORRIDOR ") + (emgApp == NS ? "NS" : "EW");
  } else {
    l1 = String("PRIORITY-X") + (nightMode ? " NIGHT" : "");
    l2 = pedPending ? String("PED WAIT") : String("NORMAL ") + PN[phase];
  }
  l1 = pad16(l1); l2 = pad16(l2);
  if (l1 != last1) { lcd.setCursor(0, 0); lcd.print(l1); last1 = l1; }
  if (l2 != last2) { lcd.setCursor(0, 1); lcd.print(l2); last2 = l2; }
}

void barrier(bool down) {
#if USE_SERVO
  barrierServo.write(down ? 90 : 0);
#endif
}

// ======================= EMERGENCY QUEUE =======================
bool enqueue(const Req& r) {
  for (int i = 0; i < 4; i++) if (!q[i].used) { q[i] = r; return true; }
  return false;
}

bool popBest(Req& out) {                    // lowest priority number first, then first-come-first-served
  int best = -1;
  for (int i = 0; i < 4; i++) {
    if (!q[i].used) continue;
    if (best < 0 || q[i].prio < q[best].prio ||
        (q[i].prio == q[best].prio && q[i].tReq < q[best].tReq)) best = i;
  }
  if (best < 0) return false;
  out = q[best];
  q[best].used = false;
  return true;
}

bool greenFor(Phase p, Approach a) { return (a == NS && p == NS_G) || (a == EW && p == EW_G); }
bool isGreen(Phase p) { return p == NS_G || p == EW_G; }

void recordLatency(uint32_t ms) {
  lastLat = ms; latSum += ms; latCount++;
  logEvent("REQ_TO_GREEN %lu ms", (unsigned long)ms);
}

void beginEmergency(const Req& r) {
  emergency = true;
  emgApp = r.app; emgType = r.type; emgPrio = r.prio; emgTReq = r.tReq;
  emgGreenSeen = false;
  barrier(true);
  logEvent("EMG_START %s %s", VEH[r.type], r.app == NS ? "NS" : "EW");
  if (greenFor(phase, r.app)) {             // already green for this approach: just hold it
    emgUntil = millis() + EMG_HOLD;
    emgGreenSeen = true;
    recordLatency(millis() - r.tReq);
  }
}

void startNextIfIdle() {
  if (emergency) return;
  Req r;
  if (popBest(r)) beginEmergency(r);
}

// ======================= SIGNAL STATE MACHINE =======================
uint32_t phaseDuration(Phase p) {
  if (p == NS_G || p == EW_G) return G_MS;
  if (p == NS_Y || p == EW_Y) return Y_MS;
  return AR_MS;
}

void advance() {
  uint32_t now = millis();
  Phase nxt = (Phase)((phase + 1) % 6);
  // After an all-red clearance, go straight to the emergency approach's green (still safe: both were red)
  if ((phase == AR1 || phase == AR2) && emergency) nxt = (emgApp == NS) ? NS_G : EW_G;
  phase = nxt;
  phaseStart = now;
  setLamps(phase);
  logEvent("PHASE %s", PN[phase]);

  if (emergency && !emgGreenSeen && greenFor(phase, emgApp)) {
    emgUntil = now + EMG_HOLD;
    emgGreenSeen = true;
    recordLatency(now - emgTReq);
  }
  // Pedestrian request is served only during an all-red clearance, never during an emergency
  if ((phase == AR1 || phase == AR2) && pedPending && !emergency) {
    pedPending = false; pedServed++;
    logEvent("PED_SERVED all-red");
    showMsg("WALK (ALL-RED)", "CROSS NOW", 2000);
    beep(P_OK);
  }
}

void signalTick() {
  uint32_t now = millis();
  if (emergency && greenFor(phase, emgApp)) {
    if (now >= emgUntil) {                  // hold finished
      logEvent("EMG_DONE %s", VEH[emgType]);
      emergency = false;
      barrier(false);
      Req r;
      if (popBest(r)) beginEmergency(r);    // another request waiting (same approach = extended hold)
      else advance();                       // resume normal operation through yellow + all-red
    }
  } else if (emergency && isGreen(phase) && now - phaseStart >= MIN_G) {
    advance();                              // cut the conflicting green short, via yellow
  } else if (now - phaseStart >= phaseDuration(phase)) {
    advance();
  }
}

// ======================= FAULT HANDLING =======================
void conflictMonitor() {
  // Reads the real output pins (not just variables) and trips on any unsafe combination
  bool nsG = digitalRead(PIN_NS_G), ewG = digitalRead(PIN_EW_G);
  bool nsR = digitalRead(PIN_NS_R), ewR = digitalRead(PIN_EW_R);
  if ((nsG && ewG) || (nsG && !ewR) || (ewG && !nsR)) {
    faultMode = true;
    emergency = false; barrier(false);
    logEvent("FAULT conflicting signals - ALL-RED FLASH");
    beep(P_DENY);
  }
}

void faultTick() {
  static uint32_t t = 0;
  static bool on = false;
  if (millis() - t < 500) return;
  t = millis(); on = !on;
  digitalWrite(PIN_NS_G, LOW); digitalWrite(PIN_EW_G, LOW);
  digitalWrite(PIN_NS_Y, LOW); digitalWrite(PIN_EW_Y, LOW);
  digitalWrite(PIN_NS_R, on); digitalWrite(PIN_EW_R, on);
}

void recoverFault() {
  faultMode = false;
  phase = AR1; phaseStart = millis(); setLamps(phase);
  logEvent("RECOVERED - restarting from all-red");
}

// ======================= RFID =======================
bool verifyUidOnly(const char* uidHex, uint8_t& type, uint8_t& prio, const char*& why) {
  for (const Wl& w : WHITELIST) {
    if (strcmp(w.uid, uidHex) == 0) { type = w.type; prio = w.prio; return true; }
  }
  why = "UNKNOWN TAG";
  return false;
}

bool verifySecure(uint8_t& type, uint8_t& prio, const char*& why) {
  if (rfid.uid.size != 4) { why = "UID LEN"; return false; }
  MFRC522::MIFARE_Key key;
  for (byte i = 0; i < 6; i++) key.keyByte[i] = 0xFF;      // factory default key A (demo)
  if (rfid.PCD_Authenticate(MFRC522::PICC_CMD_MF_AUTH_KEY_A, 7, &key, &(rfid.uid)) != MFRC522::STATUS_OK) {
    why = "KEY FAIL"; return false;
  }
  byte buf[18]; byte sz = sizeof(buf);
  if (rfid.MIFARE_Read(4, buf, &sz) != MFRC522::STATUS_OK) { why = "READ FAIL"; return false; }

  uint16_t ctr;
  if (!pxBlockValid(rfid.uid.uidByte, buf, type, prio, ctr)) { why = "BAD MAC"; return false; }
  if (type < 1 || type > 4 || prio < 1 || prio > 3) { why = "BAD DATA"; return false; }

  char k[9];
  snprintf(k, sizeof(k), "%02X%02X%02X%02X",
           rfid.uid.uidByte[0], rfid.uid.uidByte[1], rfid.uid.uidByte[2], rfid.uid.uidByte[3]);
  uint16_t last = prefs.getUShort(k, 0);
  if (ctr <= last) { why = "REPLAY"; return false; }        // old or cloned data

  byte blk[16];
  pxBuildBlock(rfid.uid.uidByte, type, prio, ctr + 1, blk);  // advance counter on the tag
  if (rfid.MIFARE_Write(4, blk, 16) != MFRC522::STATUS_OK) { why = "WRITE FAIL"; return false; }
  prefs.putUShort(k, ctr);
  return true;
}

void requestFromTag(uint8_t type, uint8_t prio, uint32_t tScan) {
  if (selApp == APP_NONE || millis() > selUntil) {
    logEvent("NO_APPROACH set before scan");
    showMsg("SET APPROACH", "PRESS NS/EW BTN");
    beep(P_DENY);
    return;
  }
  Req r = {true, selApp, type, prio, tScan};
  if (!enqueue(r)) { logEvent("QUEUE_FULL"); return; }
  reqCount++;
  logEvent("REQUEST %s P%u %s", VEH[type], prio, selApp == NS ? "NS" : "EW");
  showMsg(String(VEH[type]) + " P" + prio, "AUTH VERIFIED", 2000);
  beep(P_OK);
  selApp = APP_NONE;
  startNextIfIdle();
}

void handleTag() {
  static uint32_t lastTag = 0;
  if (millis() - lastTag < 1200) return;
  if (!rfid.PICC_IsNewCardPresent()) return;
  if (!rfid.PICC_ReadCardSerial()) return;
  lastTag = millis();
  uint32_t tScan = millis();

  char uidHex[9] = "";
  if (rfid.uid.size == 4)
    snprintf(uidHex, sizeof(uidHex), "%02X%02X%02X%02X",
             rfid.uid.uidByte[0], rfid.uid.uidByte[1], rfid.uid.uidByte[2], rfid.uid.uidByte[3]);

  uint8_t type = 0, prio = 0;
  const char* why = "";
#if SECURE_MODE
  bool ok = verifySecure(type, prio, why);
#else
  bool ok = verifyUidOnly(uidHex, type, prio, why);
#endif
  rfid.PICC_HaltA();
  rfid.PCD_StopCrypto1();

  if (!ok) {
    authFail++;
    logEvent("AUTH_DENIED %s %s", uidHex, why);
    showMsg("ACCESS DENIED", why);
    beep(P_DENY);
    return;
  }
  authOk++;
  logEvent("AUTH_OK %s %s P%u", uidHex, VEH[type], prio);
  requestFromTag(type, prio, tScan);
}

// ======================= INPUTS =======================
void readButtons() {
  static uint32_t lastNs = 0, lastEw = 0;
  uint32_t now = millis();
  if (digitalRead(PIN_BTN_NS) == LOW && now - lastNs > 300) {
    lastNs = now; selApp = NS; selUntil = now + SEL_WINDOW;
    logEvent("APPROACH_SET NS");
    showMsg("APPROACH SET", "NORTH-SOUTH", 1500);
  }
  if (digitalRead(PIN_BTN_EW) == LOW && now - lastEw > 300) {
    lastEw = now; selApp = EW; selUntil = now + SEL_WINDOW;
    logEvent("APPROACH_SET EW");
    showMsg("APPROACH SET", "EAST-WEST", 1500);
  }
}

void readPir() {
  static bool prev = false;
  static uint32_t last = 0;
  bool v = digitalRead(PIN_PIR);
  if (v && !prev && millis() - last > 5000) {
    last = millis();
    if (!pedPending) { pedPending = true; logEvent("PED_REQUEST"); }
  }
  prev = v;
}

void readLdr() {
  static uint32_t t = 0;
  if (millis() - t < 500) return;
  t = millis();
  int v = analogRead(PIN_LDR);
  if (!nightMode && v < LDR_DARK) { nightMode = true; logEvent("NIGHT_MODE on (ldr=%d)", v); }
  else if (nightMode && v > LDR_LIGHT) { nightMode = false; logEvent("NIGHT_MODE off (ldr=%d)", v); }
}

// ======================= WEB DASHBOARD =======================
const char PAGE[] = R"HTML(<!doctype html><html><head><meta charset=utf-8>
<meta name=viewport content="width=device-width,initial-scale=1"><title>PRIORITY-X</title>
<style>
body{font-family:system-ui,sans-serif;margin:0;background:#0f172a;color:#e2e8f0}
header{padding:12px 16px;background:#1e293b;display:flex;justify-content:space-between;align-items:center}
.wrap{padding:16px;display:grid;gap:16px;grid-template-columns:repeat(auto-fit,minmax(280px,1fr))}
.card{background:#1e293b;border-radius:10px;padding:14px}
h3{margin:0 0 10px;font-size:14px;color:#94a3b8;text-transform:uppercase;letter-spacing:.05em}
.lamps{display:flex;gap:32px;justify-content:center}
.col{text-align:center;font-size:13px}
.head{display:flex;flex-direction:column;gap:6px;align-items:center;background:#000;padding:8px;border-radius:8px;margin-top:6px}
.l{width:26px;height:26px;border-radius:50%;background:#333}
.r.on{background:#ef4444}.y.on{background:#eab308}.g.on{background:#22c55e}
.kv{display:flex;justify-content:space-between;padding:4px 0;border-bottom:1px solid #334155;font-size:14px}
table{width:100%;border-collapse:collapse;font-size:12px}td{padding:3px 6px;border-bottom:1px solid #334155}
.bad{color:#f87171}.ok{color:#4ade80}.warn{color:#facc15}
</style></head><body>
<header><b>PRIORITY-X junction</b><span id=conn class=warn>connecting...</span></header>
<div class=wrap>
<div class=card><h3>Signals</h3><div class=lamps>
<div class=col>North-South<div class=head id=ns><div></div><div></div><div></div></div></div>
<div class=col>East-West<div class=head id=ew><div></div><div></div><div></div></div></div></div>
<div style="text-align:center;margin-top:10px" id=phase></div></div>
<div class=card><h3>Status</h3><div id=kv></div></div>
<div class=card style="grid-column:1/-1"><h3>Event log (newest first)</h3><table id=log></table></div>
</div>
<script>
function lamp(id,c){const e=document.getElementById(id).children;
e[0].className='l r'+(c=='R'?' on':'');e[1].className='l y'+(c=='Y'?' on':'');e[2].className='l g'+(c=='G'?' on':'');}
function kv(a,b,c){return '<div class=kv><span>'+a+'</span><span class="'+(c||'')+'">'+b+'</span></div>';}
async function tick(){
try{
const s=await (await fetch('/status')).json();
const l=await (await fetch('/log')).json();
lamp('ns',s.ns);lamp('ew',s.ew);
document.getElementById('phase').textContent=s.fault?'FAULT - ALL-RED FLASH':s.phase;
let h='';
h+=kv('Emergency',s.emg?(s.veh+' P'+s.prio+' ('+s.app+')'):'none',s.emg?'warn':'');
h+=kv('Night mode',s.night?'ON':'off');
h+=kv('Pedestrian waiting',s.ped?'yes':'no');
h+=kv('Requests / auth ok / denied',s.reqs+' / '+s.ok+' / '+s.fail);
h+=kv('Last request to green',s.lastLat+' ms');
h+=kv('Average request to green',s.avgLat+' ms');
h+=kv('Uptime',s.up+' s');
document.getElementById('kv').innerHTML=h;
document.getElementById('log').innerHTML=l.map(e=>'<tr><td>'+(e.t/1000).toFixed(1)+'s</td><td>'+e.m+'</td></tr>').join('');
const c=document.getElementById('conn');c.textContent='LIVE';c.className='ok';
}catch(err){const c=document.getElementById('conn');c.textContent='DISCONNECTED (junction keeps running)';c.className='bad';}
}
setInterval(tick,1000);tick();
</script></body></html>)HTML";

// Serves the control-center page straight from the ESP32: http://<ip>/console
void handleConsole() {
  server.sendHeader("Content-Encoding", "gzip");
  server.sendHeader("Cache-Control", "no-store");
  server.send_P(200, "text/html", (PGM_P)CONSOLE_GZ, CONSOLE_GZ_LEN);
}

// Lets the dispatcher console (a local HTML file) read the feeds from another origin
void cors() {
  server.sendHeader("Access-Control-Allow-Origin", "*");
  server.sendHeader("Cache-Control", "no-store");
}

// Dispatcher or crash-event trigger: /api/dispatch?app=NS|EW&token=...
// Goes through the same queue, yellow and all-red clearance and conflict monitor as a tag scan.
void handleDispatch() {
  cors();
  if (server.arg("token") != API_TOKEN) {
    logEvent("DISPATCH_DENIED bad token");
    server.send(403, "application/json", "{\"ok\":false,\"err\":\"token\"}");
    return;
  }
  String a = server.arg("app");
  if (a != "NS" && a != "EW") {
    server.send(400, "application/json", "{\"ok\":false,\"err\":\"app\"}");
    return;
  }
  if (faultMode) {
    server.send(409, "application/json", "{\"ok\":false,\"err\":\"fault\"}");
    return;
  }
  Req r = {true, a == "NS" ? NS : EW, 1, 1, millis()};
  if (!enqueue(r)) {
    server.send(503, "application/json", "{\"ok\":false,\"err\":\"queue full\"}");
    return;
  }
  reqCount++;
  logEvent("DISPATCH AMBULANCE P1 %s", a.c_str());
  showMsg("DISPATCH REQUEST", a + " CORRIDOR", 2000);
  beep(P_OK);
  startNextIfIdle();
  server.send(200, "application/json", "{\"ok\":true}");
}

void handleStatus() {
  String s = "{";
  s += "\"phase\":\"" + String(PN[phase]) + "\",";
  s += "\"ns\":\"" + String(lampOf(NS)) + "\",\"ew\":\"" + String(lampOf(EW)) + "\",";
  s += "\"fault\":" + String(faultMode ? "true" : "false") + ",";
  s += "\"emg\":" + String(emergency ? "true" : "false") + ",";
  s += "\"veh\":\"" + String(VEH[emgType]) + "\",\"prio\":" + String(emgPrio) + ",";
  s += "\"app\":\"" + String(emgApp == NS ? "NS" : "EW") + "\",";
  s += "\"night\":" + String(nightMode ? "true" : "false") + ",";
  s += "\"ped\":" + String(pedPending ? "true" : "false") + ",";
  s += "\"reqs\":" + String(reqCount) + ",\"ok\":" + String(authOk) + ",\"fail\":" + String(authFail) + ",";
  s += "\"lastLat\":" + String(lastLat) + ",\"avgLat\":" + String(latCount ? latSum / latCount : 0) + ",";
  s += "\"up\":" + String(millis() / 1000) + ",\"ms\":" + String(millis());
  s += "}";
  cors();
  server.send(200, "application/json", s);
}

void handleLog() {
  String s = "[";
  for (uint8_t i = 0; i < logCount; i++) {
    int idx = (logHead - 1 - i + 40) % 40;
    if (i) s += ',';
    s += "{\"t\":" + String(logBuf[idx].t) + ",\"m\":\"" + String(logBuf[idx].m) + "\"}";
  }
  s += "]";
  cors();
  server.send(200, "application/json", s);
}

void connectNet() {
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  uint32_t t = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - t < 8000) { delay(200); esp_task_wdt_reset(); }
  if (WiFi.status() == WL_CONNECTED) {
    logEvent("WIFI %s", WiFi.localIP().toString().c_str());
  } else {
    WiFi.mode(WIFI_AP);
    WiFi.softAP(AP_SSID, AP_PASS);
    logEvent("AP %s %s", AP_SSID, WiFi.softAPIP().toString().c_str());
  }
  server.begin();
}

// ======================= SERIAL TEST COMMANDS =======================
void testRequest(Approach a) {
  Req r = {true, a, 1, 1, millis()};
  logEvent("TEST_REQ %s", a == NS ? "NS" : "EW");
  enqueue(r);
  startNextIfIdle();
}

void serialCmd() {
  while (Serial.available()) {
    char c = Serial.read();
    switch (c) {
      case 'n': testRequest(NS); break;
      case 'e': testRequest(EW); break;
      case 'p': pedPending = true; logEvent("PED_REQUEST (test)"); break;
      case 'f': digitalWrite(PIN_NS_G, HIGH); digitalWrite(PIN_EW_G, HIGH); logEvent("FAULT INJECTED"); break;
      case 'r': if (faultMode) recoverFault(); break;
      case 'w':
        if (WiFi.getMode() != WIFI_OFF) { WiFi.mode(WIFI_OFF); logEvent("WIFI OFF - signals unaffected"); }
        else { connectNet(); }
        break;
      case 'c': prefs.clear(); logEvent("COUNTERS CLEARED"); break;
      case 's':
        Serial.printf("reqs=%lu ok=%lu denied=%lu ped=%lu avgLat=%lu ms lastLat=%lu ms\n",
                      (unsigned long)reqCount, (unsigned long)authOk, (unsigned long)authFail,
                      (unsigned long)pedServed, (unsigned long)(latCount ? latSum / latCount : 0),
                      (unsigned long)lastLat);
        break;
      default: break;
    }
  }
}

// ======================= SETUP / LOOP =======================
void setup() {
  Serial.begin(115200);

  const uint8_t outs[] = {PIN_NS_R, PIN_NS_Y, PIN_NS_G, PIN_EW_R, PIN_EW_Y, PIN_EW_G, PIN_BUZ};
  for (uint8_t p : outs) { pinMode(p, OUTPUT); digitalWrite(p, LOW); }
  digitalWrite(PIN_NS_R, HIGH); digitalWrite(PIN_EW_R, HIGH);        // all-red first, always
  pinMode(PIN_BTN_NS, INPUT_PULLUP);
  pinMode(PIN_BTN_EW, INPUT_PULLUP);
  pinMode(PIN_PIR, INPUT);
  pinMode(PIN_LDR, INPUT);

  Wire.begin(21, 22);
  lcd.init();
  lcd.backlight();
  lcd.setCursor(0, 0); lcd.print("PRIORITY-X      ");
  lcd.setCursor(0, 1); lcd.print("Starting...     ");

  SPI.begin(PIN_SCK, PIN_MISO, PIN_MOSI, PIN_SS);
  rfid.PCD_Init();
  byte v = rfid.PCD_ReadRegister(MFRC522::VersionReg);
  rfidOk = (v != 0x00 && v != 0xFF);
  Serial.printf("RC522 version register: 0x%02X (%s)\n", v, rfidOk ? "found" : "NOT FOUND");

  prefs.begin("px", false);
#if USE_SERVO
  barrierServo.attach(PIN_SERVO);
  barrier(false);
#endif

  // Hardware watchdog: if the loop ever hangs, the ESP32 resets and boots into all-red
#if defined(ESP_ARDUINO_VERSION_MAJOR) && ESP_ARDUINO_VERSION_MAJOR >= 3
  esp_task_wdt_config_t twdt = {.timeout_ms = 5000, .idle_core_mask = 0, .trigger_panic = true};
  esp_task_wdt_reconfigure(&twdt);
#else
  esp_task_wdt_init(5, true);
#endif
  esp_task_wdt_add(NULL);

  server.on("/", []() { server.send(200, "text/html", PAGE); });
  server.on("/status", handleStatus);
  server.on("/log", handleLog);
  server.on("/api/dispatch", HTTP_GET, handleDispatch);
  server.on("/console", handleConsole);
  connectNet();

  phaseStart = millis();
  setLamps(phase);
  logEvent("BOOT secure=%d rfid=%d", SECURE_MODE, rfidOk);
  if (!rfidOk) showMsg("RFID NOT FOUND", "SIGNALS RUN OK", 5000);
}

void loop() {
  esp_task_wdt_reset();
  serialCmd();
  readButtons();
  readPir();
  readLdr();
  if (rfidOk && !faultMode) handleTag();

  if (faultMode) {
    faultTick();
  } else {
    signalTick();
    conflictMonitor();
  }

  static uint32_t lastEmgBeep = 0;
  if (emergency && emgGreenSeen && !bSeq && millis() - lastEmgBeep > 1500) {
    beep(P_EMG); lastEmgBeep = millis();
  }
  buzzTick();
  updateLCD();
  server.handleClient();
}
