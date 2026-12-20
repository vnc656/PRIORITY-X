# PRIORITY-X dispatcher console: setup

1. Re-upload the updated firmware (`priority_x/priority_x.ino`). New in it: CORS headers on /status and /log,
   a token-protected `/api/dispatch?app=NS|EW&token=...` endpoint, and `API_TOKEN` near the Wi-Fi settings (change it).
2. Join the same network as the ESP32 (your Wi-Fi, or the board's own network PRIORITY-X, password priorityx1).
3. Open `priority_x_console.html` by double-clicking it (Chrome or Edge), type the ESP32 address
   (the IP printed in the Serial Monitor, or 192.168.4.1 in access-point mode) and press Connect.
4. No hardware yet? Press Demo mode.

Endpoints the console uses
- GET /status  : lamps, emergency state, counters, latency, uptime (JSON)
- GET /log     : last 40 events, newest first (JSON)
- GET /api/dispatch?app=NS|EW&token=...  : request a corridor, same queue and clearance as a tag scan

Notes
- The page must be opened as a local file or served over plain http. A page served over https cannot call the ESP32.
- The token is sent in the URL over plain HTTP: a demo guard, not real security. Say so in the submission.
- The signals never depend on the console. Close it or turn Wi-Fi off and the junction keeps running.
