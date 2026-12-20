# Integrating the control center with PRIORITY-X

Three ways to run it. Pick A for the demo video (easiest to show), B for a quick start, C for development.

## A. Served by the ESP32 (recommended, nothing to install)
1. Put these in ONE Arduino folder named `priority_x`:
   `priority_x.ino`, `px_crypto.h`, `console_page.h`  (all three are in the zip, in `priority_x/`).
2. Edit in `priority_x.ino`: `WIFI_SSID`, `WIFI_PASS`, `API_TOKEN`. Upload.
3. Join the same Wi-Fi as the ESP32 (or the board's own network `PRIORITY-X`, password `priorityx1`).
4. Open `http://<esp32-ip>/console` on a laptop or phone (IP is printed in the Serial Monitor,
   or `192.168.4.1` on the board's own network). It connects by itself.
5. If you edit `priority_x_console.html`, regenerate the embedded copy and re-upload:
   `python3 tools/make_console_header.py priority_x_console.html priority_x/console_page.h`

## B. Local file on your laptop
1. Upload the same firmware (it already allows cross-origin reads).
2. Double-click `priority_x_console.html` (Chrome or Edge), open "Settings and junctions", enter the ESP32 address,
   Save junction, press Connect.

## C. Develop without hardware
Press "Demo mode". It simulates a board with the same JSON, so the benchmark, report and toasts all work.
Demo numbers are simulated. Never put them in your results.

## What the firmware exposes (the whole integration contract)
| Method and path | Purpose | Notes |
|---|---|---|
| GET /status | lamps, emergency state, counters, latency, uptime (JSON) | polled every 1 s |
| GET /log | last 40 events, newest first, each `{t, m}` (t in ms since boot) | page keeps its own history |
| GET /api/dispatch?app=NS or EW&token=... | queues an emergency corridor | 403 bad token, 409 fault, 503 queue full |
| GET /console | the control-center page itself (gzip) | option A only |
| GET / | the original small dashboard | unchanged |

The control center only reads state and queues requests. It cannot change a lamp directly, and the junction
keeps running if it is closed or Wi-Fi drops. Rejected or malformed requests never reach the signal logic.

## Hooking in other software (crash alerts, dispatch systems)
Anything that can send an HTTP GET can trigger a corridor. For example, a Python script on your laptop:
```python
import requests
requests.get("http://192.168.4.1/api/dispatch", params={"app": "EW", "token": "change-me-123"}, timeout=2)
```
The same call works from a phone app, an IFTTT-style webhook, or a crash-detection service (the "crash-linked trigger"
idea). Log lines `DISPATCH AMBULANCE P1 EW` and `REQ_TO_GREEN ...` show it was handled.

## Using it in your submission
- Demo video: use "Present" mode (Esc exits) for the full-screen map, countdown and corridor banner.
- Evidence: "Run benchmark" fills test T7; "Copy report" produces the Markdown for your README results section.
- Feasibility / scalability slide: the junction list in Settings shows how several junctions would sit in one console.

## Honest limits
- The token travels in the URL over plain HTTP on a local network: a demo guard, not security. Real systems need
  authenticated, encrypted links.
- Phase countdown on the ring is approximate (estimated from the 1 s polling). Request-to-green times come from the
  ESP32's own clock and are accurate.
- One ESP32 serves a few clients comfortably. Do not leave many browser tabs open on it.
