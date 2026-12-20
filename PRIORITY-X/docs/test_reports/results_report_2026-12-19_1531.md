# PRIORITY-X results report
Generated 12/19/2026, 15:31:22 from the control center, source: **live controller at 192.168.4.1**

## Summary
- Samples checked by the safety monitor: 363; conflicting-green observations: 0
- Controller restarts observed this session: 5
- Tags accepted: 17; refused as not valid: 9; reader link errors (rescan): 11
- Completed emergency passages: 20
- Request-to-green (clean requests, n=19): mean 3.9 s, median 5.0 s, min 32 ms, max 6.9 s. 2 request(s) excluded because they were queued behind another emergency.
- Pedestrian requests 42, served 38 (90%)

## Requests
| ID | Source | Vehicle | Prio | Approach | Status | Request to green |
|---|---|---|---|---|---|---|
| REQ-0006 | rfid | AMBULANCE | P1 | EW | COMPLETED | 5.1 s |
| REQ-0007 | rfid | - | - | - | REJECTED (READ FAIL) | - |
| REQ-0008 | rfid | AMBULANCE | P1 | EW | COMPLETED | 2.5 s |
| REQ-0009 | rfid | - | - | - | REJECTED (KEY FAIL) | - |
| REQ-0010 | rfid | - | - | - | REJECTED (BAD MAC) | - |
| REQ-0011 | rfid | - | - | - | REJECTED (READ FAIL) | - |
| REQ-0012 | rfid | AMBULANCE | P1 | EW | COMPLETED | 32 ms |
| REQ-0013 | rfid | AMBULANCE | P1 | EW | COMPLETED | 5.1 s |
| REQ-0014 | rfid | AMBULANCE | P1 | EW | COMPLETED | 5.1 s |
| REQ-0015 | rfid | - | - | - | REJECTED (READ FAIL) | - |
| REQ-0016 | rfid | AMBULANCE | P1 | EW | COMPLETED | 5.0 s |
| REQ-0017 | rfid | - | - | - | REJECTED (BAD MAC) | - |
| REQ-0018 | rfid | - | - | - | REJECTED (BAD MAC) | - |
| REQ-0019 | rfid | - | - | - | REJECTED (BAD MAC) | - |
| REQ-0020 | rfid | - | - | - | REJECTED (BAD MAC) | - |
| REQ-0021 | rfid | AMBULANCE | P1 | EW | COMPLETED | 6.4 s |
| REQ-0022 | rfid | AMBULANCE | P1 | EW | COMPLETED | 6.9 s |
| REQ-0023 | rfid | - | - | - | REJECTED (KEY FAIL) | - |
| REQ-0024 | rfid | - | - | - | REJECTED (BAD MAC) | - |
| REQ-0025 | rfid | AMBULANCE | P1 | EW | COMPLETED | 32 ms |
| REQ-0026 | rfid | - | - | - | REJECTED (KEY FAIL) | - |
| REQ-0027 | rfid | AMBULANCE | P1 | EW | COMPLETED | 5.0 s |
| REQ-0028 | rfid | - | - | - | REJECTED (READ FAIL) | - |
| REQ-0029 | rfid | - | - | - | REJECTED (READ FAIL) | - |
| REQ-0030 | rfid | AMBULANCE | P1 | EW | COMPLETED | 309 ms |
| REQ-0031 | rfid | AMBULANCE | P1 | EW | PRIORITY ACTIVE | 5.1 s |
| REQ-0032 | rfid | AMBULANCE | P1 | EW | COMPLETED | 33 ms |
| REQ-0033 | rfid | AMBULANCE | P1 | EW | COMPLETED | 3.3 s |
| REQ-0034 | rfid | - | - | - | REJECTED (BAD MAC) | - |
| REQ-0035 | rfid | - | - | - | REJECTED (KEY FAIL) | - |
| REQ-0036 | rfid | AMBULANCE | P1 | EW | COMPLETED | 6.8 s |
| REQ-0037 | rfid | AMBULANCE | P1 | EW | COMPLETED | 6.0 s |
| REQ-0038 | rfid | - | - | - | REJECTED (BAD MAC) | - |
| REQ-0039 | dispatch | AMBULANCE | P1 | NS | COMPLETED | 3.6 s |
| REQ-0040 | rfid | AMBULANCE | P1 | EW | COMPLETED | 9.6 s (waited behind another) |
| REQ-0041 | rfid | AMBULANCE | P1 | EW | COMPLETED | 15.4 s (waited behind another) |
| REQ-0042 | rfid | - | - | - | REJECTED (KEY FAIL) | - |
| REQ-0043 | rfid | - | - | - | REJECTED (BAD MAC) | - |
| REQ-0044 | dispatch | AMBULANCE | P1 | EW | COMPLETED | 6.1 s |
| REQ-0045 | rfid | - | - | - | REJECTED (KEY FAIL) | - |

## Test table
| Test | What | Result | Notes |
|---|---|---|---|
| T1 | Boot into all-red, never two greens | not run |  |
| T2 | Normal cycle timing | not run |  |
| T3 | RFID reader detected | not run |  |
| T4 | Signed tag opens the corridor | not run |  |
| T5 | Unsigned or cloned tag is refused | not run |  |
| T6 | Replayed tag data is refused | not run |  |
| T7 | Request-to-green latency | not run |  |
| T8 | Priority order P1 before P2 and P3 | not run |  |
| T9 | Conflict monitor and fault recovery | not run |  |
| T10 | Signals continue with Wi-Fi off | not run |  |
| T11 | Pedestrian served only at all-red | not run |  |
| T12 | Night mode from the light sensor | not run |  |
| T13 | Dispatch rejects a wrong token | not run |  |
| T14 | Restart returns to all-red | not run |  |

## Limits
- Tabletop model with demonstration timings (green 10 s, yellow 3 s, all-red 2 s). No claim is made about real ambulance time saved.
- The approach direction comes from a selector (a reader on each real approach would provide it).
- The API token travels in the URL over plain HTTP on a local network: a demo guard, not security.
- The vehicle registry in this page is stored in the browser. The controller trusts the signed tag, not this list.