# PRIORITY-X

**Intelligent Multi-Service Emergency Green Corridor and Road Safety Management System**

An IoT emergency traffic coordination platform that gives controlled signal priority to authorised emergency vehicles (ambulances, fire and rescue, police, blood and organ transport) while keeping every signal change safe for other road users. Hardware prototype on one model junction (ESP32), plus a simulated multi-junction network.

Entry for the PanIIT Odisha Summit 2027 road-safety hackathon. Theme: **3. Emergency care that saves crash victims.**

> Educational tabletop model with low-voltage LEDs. It must never be connected to real traffic signals.
>
> **RFID is used in this prototype only to demonstrate the idea at the bench. A real deployment would use a LoRa link for long range (planned, not built or tested).** See [docs/LORA_DESIGN.md](docs/LORA_DESIGN.md).

---

## 1. Theme and problem

**Theme:** Emergency care that saves crash victims.

**Problem.** An ambulance carrying a crash victim loses time at signalised junctions. It waits at red, or it forces its way through cross traffic and risks a second crash. Existing preemption systems are either costly or trust a bare tag ID, so a copied tag could be used to take over a signal. A junction controller also needs to fail safe: a fault, a power dip or a lost network link must never leave two conflicting greens.

**Road users protected:** crash victims in ambulances (time to hospital), and the cross-street traffic and pedestrians at the junction, who are protected by the yellow and all-red clearance, the conflict monitor and a pedestrian phase that is served only at all-red.

**Evidence of the problem.** India recorded 4,61,312 road accidents, 1,68,491 deaths and 4,43,366 injuries in 2022 (Ministry of Road Transport and Highways, via [PIB release](https://pib.gov.in/PressReleasePage.aspx?PRID=1973295)). Signal preemption has been measured elsewhere: a 1978 Denver study of the Opticom system reported 14 to 23 percent shorter emergency response times, about 70 seconds per response on routes with 3 to 6 signals ([US DOT ITS evaluation summary](https://www.itskrs.its.dot.gov/2001-b00226)). We have not collected field data of our own yet.

## 2. Solution overview

A junction controller (ESP32) runs a normal two-phase signal cycle. When an ambulance fitted with a **signed RFID tag** passes a reader placed upstream of the junction:

1. The reader checks the tag's HMAC credential. Cloned or unsigned tags are refused and logged.
2. The controller queues the request by priority (P1 ambulance before P2, P3).
3. It finishes the current green, then yellow, then all-red, then gives green to the ambulance's road and holds it.
4. After the hold it returns to the normal cycle.

A browser **Control Center** (single HTML file) shows the junction live, records every event, runs a digital twin and a corridor model, and has an operator override console and medical hand-off pages (hospital pre-alert, blood bank alert, organ transport mode).

**Who uses it:** the traffic control room (operators), crews of ambulances, fire, police and medical-transport vehicles (they carry the tag), hospitals (pre-arrival alert).


**New Control Center pages (demo-mode screenshots, all simulated)**

| | |
|---|---|
| ![Emergency services](docs/screenshots/12_emergency_services_priority.png) | ![GPS approach](docs/screenshots/13_gps_approach_simulation.png) |
| ![Fail-safe monitor](docs/screenshots/14_failsafe_monitor.png) | ![Corridor planner](docs/screenshots/15_corridor_planner_multi_junction.png) |
| ![Command centre](docs/screenshots/16_command_centre_services.png) | |

**What is built and what is simulated**

| Capability | Status |
|---|---|
| Signed-tag authentication (HMAC-SHA256), unauthorised vehicles refused and logged | **Built**, bench-tested |
| Safe signal sequence, priority queue, conflict monitor, boot into all-red, watchdog | **Built** (firmware), bench-tested in normal operation |
| Multi-service priority: ambulance, organ and blood transport, fire and rescue, police, each with a priority level | **Built** in firmware (vehicle type and priority are signed into the tag); policy and conflict-resolution scenarios on the *Emergency Services* page are a model |
| Live Control Center served by the ESP32 (command centre, requests, timeline, analytics, evidence checklist) | **Built**, used live on 19 Dec 2026 |
| Fail-safe monitoring: live safety checks and fault replay | Live checks **built**; fault replay is a **simulation**, each fault is marked *observed* or *firmware only* |
| GPS-based ambulance approach (1000 m, 500 m, 250 m stages, ETA, signal lead time) | **Simulation**. Real distance needs vehicle GPS sent by LoRa or a mobile link (planned) |
| Hospital pre-alert, blood bank alert, organ transport mode | **Prototype** pages that prepare a message; no hospital system is connected |
| Digital multi-junction simulation and dynamic green corridor generation (12 junctions, route, blocked roads, re-planning, speed error) | **Simulation** (model, not field data) |
| LoRa vehicle-to-junction link | **Planned**, design note only |

**Novelty:** tamper-resistant and fail-safe preemption on low-cost parts. The junction never shows two greens, signals keep running with Wi-Fi off, a restart returns to all-red, and the override console deliberately has no manual-green or cancel button so it cannot defeat the safety logic.

## 3. How it works

The Control Center has an 80-second **Judge tour** button in the header that walks through the project page by page, marking each step as simulation or real bench data. Pages in the Control Center: Command Centre, Emergency Services, Live Junction, Digital Twin, Live Map, Priority Override, Emergency Vehicles and Requests, Green Corridor, Corridor Planner, GPS Approach, Signal Control, Fail-safe Monitor, Pedestrian Safety, Alerts, Event Timeline, Analytics, Test Evidence, Hospital Connect, Blood Bank Alert, Organ Transport, Replay, What-if, Devices, Users and Settings.


```
 Signed tag --> RC522 reader --> ESP32 controller --> 6 signal LEDs (NS and EW)
                                   |   |  \--> buzzer, PIR (pedestrian), LDR (night mode)
                                   |   \------ Wi-Fi: /status /log /api/dispatch /console
                                   v
                 Browser Control Center (live) or in-browser simulator (demo)
```

- **Signal controller:** phases NS-green, NS-yellow, all-red, EW-green, EW-yellow, all-red. Demo timings: green 10 s, yellow 3 s, all-red 2 s, minimum green served 4 s, emergency hold 8 s.
- **Credential:** tag data block holds vehicle type, priority, counter and an 8-byte HMAC-SHA256 tag over UID, type, priority and counter (mbedtls). The key lives in `px_crypto.h`.
- **Safety:** conflict monitor (never two greens, otherwise flash all-red and enter fault mode), hardware watchdog, request queue with limits, pedestrians served only at all-red, boot into all-red.
- **Network:** the sketch tries your Wi-Fi, then creates its own network `PRIORITY-X` (http://192.168.4.1). Endpoints: `GET /status`, `GET /log`, `GET /api/dispatch?app=NS|EW&token=...` (403 wrong token, 400 bad app, 409 fault mode, 503 queue full), `GET /console`.
- **Control Center:** demo mode runs an in-browser simulator; live mode polls the ESP32. The traffic model (cars with car-following behaviour, one main road, signals obeyed) is used by the Digital Twin and the Green Corridor page and is clearly labelled as a simulation.

Wiring: [hardware/WIRING.md](hardware/WIRING.md) and diagrams in `hardware/diagrams/`.

## 4. Setup and run

**Software only (no hardware):** open `web/PRIORITY-X_Control_Center.html` in Chrome or Edge, press **Demo**. Everything shown there is a simulation.

**Hardware:**
1. Build the circuit from `hardware/WIRING.md` (ESP32 Dev Module, 3.3 V for the RC522, 220 ohm resistor per LED, common ground).
2. Arduino IDE: install the ESP32 board package and the libraries `MFRC522` (GithubCommunity), `LiquidCrystal_I2C` (Frank de Brabander; LCD is optional) and `ESP32Servo` only if you enable `USE_SERVO`.
3. Create your own key: `python3 tools/gen_secret.py`, paste the output into `PX_SECRET` in **both** `firmware/priority_x/px_crypto.h` and `firmware/provision_tags/px_crypto.h`. The repository ships a placeholder of zeros; never publish your real key.
4. Set `WIFI_SSID`, `WIFI_PASS` and change `API_TOKEN` in `priority_x.ino`.
5. Upload `firmware/provision_tags/provision_tags.ino`, tap each tag to sign it, then upload `firmware/priority_x/priority_x.ino`.
6. Open the Serial Monitor at 115200 baud. Open the Control Center, press **Live** and enter the ESP32 address (192.168.4.1 on its own network, or the IP printed on Serial). Or browse to `http://<ip>/console`.
7. Serial test commands: `n`/`e` emergency without a tag, `p` pedestrian, `f` inject fault, `r` recover, `w` Wi-Fi off/on, `s` statistics.

Notes: a page served over https cannot call the ESP32 (mixed content), so use the local file or `/console`. For Google Maps the laptop needs internet, so let the ESP32 join your home Wi-Fi.

## 5. Data and components

No dataset is used. The traffic model is synthetic and seeded for repeatability.

| Part | Qty | Approx. cost (INR) |
|---|---|---|
| ESP32 DevKit (WROOM-32, 38 pin) | 1 | 450 |
| RC522 RFID reader + tags | 1 | 120 |
| LEDs (red, yellow, green) x2 sets + 220 ohm resistors | 6 + 6 | 40 |
| PIR sensor (pedestrian) | 1 | 80 |
| LDR + resistor (night mode) | 1 | 20 |
| Active buzzer | 1 | 20 |
| Breadboards and jumper wires | - | 150 |
| Arduino Uno (power and USB bridge only, optional) | 1 | 500 |
| **Prototype total (without the Uno)** | | **about 880** |

Prices are approximate Indian retail prices and will vary. A real deployment would need longer-range readers or vehicle-to-infrastructure radio and certified signal hardware; that cost is not estimated here.

## 6. Results

**Bench tests on the real hardware, 19 December 2026.** The Control Center was connected live to the ESP32 and exported its own results report. Reports are in `docs/test_reports/` (15:31 and 19:50). Figures below are from the 19:50 report unless noted.

| Measure | Result |
|---|---|
| Completed emergency passages (signed tag or dispatch) | 36 |
| Request-to-green, 35 clean requests | mean 3.4 s, median 3.4 s, min 32 ms, max 7.8 s |
| Conflicting greens seen by the safety monitor | 0 in 353 samples (0 in 363 samples in the 15:31 report) |
| Pedestrian requests served | 31 of 31 (the 15:31 report: 38 of 42) |
| Tag of an unauthorised vehicle (UID B49D1806, deliberately not signed to demonstrate misuse) | refused every time (BAD MAC), 7 refusals in the 19:50 report, each logged and alerted |
| Reader link errors (rescan needed) | 6 in the 19:50 report, 11 in the 15:31 report |

How to read the request-to-green figures: the controller has to finish the current green for at least the minimum green (4 s), then yellow (3 s) and all-red (2 s). That bounds the wait at about 9 s with these demo timings. Times near 0.03 s are requests that arrived while the ambulance's road already had green. Two requests that queued behind another emergency are excluded and took 9.6 s and 15.4 s.

**What the 14-test checklist shows.** The Test Evidence page in the Control Center was not filled in during the session, so the report lists T1 to T14 as "not run". From the logs we can say: T4 (signed tag opens the corridor) and T7 (latency) were exercised many times; T5 (unauthorised vehicle refused) was exercised with a card that is deliberately not signed; T11 (pedestrian only at all-red) and T12 (night mode toggled from the light sensor) appear in the logs. T6 (replay), T8 (priority order), T9 (fault injection), T10 (Wi-Fi off) and T13 (wrong token) were **not tested** in these sessions and are open items.

**Simulation (not a test result).** The Digital Twin and Green Corridor pages run a model of one road. In 12 seeded trials, comparing a fixed signal cycle with priority triggered by a reader placed 300 m upstream, the ambulance's delay was roughly 100 s (median) without priority and roughly 19 s with priority. The gap depends on the assumed traffic and timings. It shows that the idea can work, not how much time a real ambulance would save.

**Limits and open items (reported honestly):**
- **Power.** With the controller powered through the Arduino Uno, the Control Center logged 14 controller restarts on 19 December. Each one came back in all-red as designed. A proper micro-USB supply is the first improvement.
- **Reader.** The RC522 occasionally needs a second tap (read link events are counted separately from security refusals in the reports). It reads at a few centimetres, so it is only the bench stand-in for a real vehicle link. In a real deployment a LoRa link would carry the signed ID and GPS position.
- **Distance stages are simulated.** The 1000, 500 and 250 m stages come from the GPS Approach simulation, not from the reader.
- **Fixed hold.** The firmware holds the emergency green for a fixed 8 s, which can end before a vehicle detected far upstream arrives. The Corridor Planner shows this and compares it with a planned "hold until the vehicle passes" mode. The prototype proves priority was granted and released; it does not detect the vehicle crossing.
- **Not yet tested on the bench:** replay, fault injection, Wi-Fi off and wrong-token cases (T6, T8, T9, T10, T13). The Fail-safe Monitor page marks each fault as *observed* or *firmware only*.
- MIFARE Classic's own encryption is broken. The HMAC makes a casual UID clone useless, but a real deployment needs DESFire EV2 or a secure element. Replay protection by counter write-back is not enabled in the tested build.
- The API token travels in a URL over plain HTTP: a demo guard, not real security.
- The medical pages are prototypes: they prepare messages that a person sends by WhatsApp, SMS or copy. They connect to no hospital system and carry no patient identity.
- Multi-junction results come from a model and assume the junctions know the vehicle's position and speed. They are not evidence of real time saved.

**How the road-safety impact is argued.** Delay of an ambulance at junctions is the problem; priority with a safe clearance sequence is the remedy; the evidence we have is (1) the 1978 Denver measurements by others, (2) our bench results for request-to-green and zero conflicting greens, and (3) a model that shows the direction of the effect. We do not claim real ambulance time savings.

## 7. Demo and pitch links

- Live demo (simulated, Demo mode only): https://priorityx.netlify.app
- Source: https://github.com/vnc656/PRIORITY-X
- Demo video (2 min): **ADD LINK**
- Pitch deck: `PRIORITYX_FINAL_DOC_LoRa.pdf` in the submission folder, link: **ADD LINK**
- Idea document: `PRIORITY-X_Idea_Submission.pdf`, link: **ADD LINK**

## 8. Team

| Name | Institution | Role |
|---|---|---|
| **Nandhucharan V** (Leader) | Sathyabama Institute of Science and Technology | Idea, hardware, firmware, Control Center software, testing and documentation |
| E M Sanjay | Sri Ramachandra Institute of Higher Education and Research | Contributor |
| Manisha M | Sri Ramachandra Institute of Higher Education and Research | Contributor |

---

## Repository layout

```
firmware/priority_x/        controller sketch (+ gzipped console page, px_crypto.h with placeholder key)
firmware/provision_tags/    sketch that signs tags
hardware/                   wiring guide, diagrams, build photos
web/                        Control Center (single HTML file) and basic simulator
docs/                       setup notes, LoRa design note, build guide, test reports, screenshots (live bench test and demo-mode pages)
tools/                      key generator, console header builder
```

## Credits and licence

Original work by the team. Libraries: MFRC522 (GithubCommunity), LiquidCrystal_I2C (Frank de Brabander), ESP32Servo, and the ESP32 Arduino core (WiFi, WebServer, Preferences, mbedtls). Fonts and icons in the web page are inline or system fonts. Released under the MIT licence for the code in this repository.

Screenshots tagged "simulated" or "demo" come from the in-browser simulator and are not test results.
