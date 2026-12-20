# PRIORITY-X results report
Generated 12/19/2026, 19:50:23 from the control center, source: **live controller at 192.168.4.1**

## Summary
- Samples checked by the safety monitor: 353; conflicting-green observations: 0
- Controller restarts observed this session: 0
- Tags accepted: 10; refused as not valid: 7; reader link errors (rescan): 6
- Completed emergency passages: 36
- Request-to-green (clean requests, n=35): mean 3.4 s, median 3.4 s, min 32 ms, max 7.8 s. 2 request(s) excluded because they were queued behind another emergency.
- Pedestrian requests 31, served 31 (100%)

## Requests
| ID | Source | Vehicle | Prio | Approach | Status | Request to green |
|---|---|---|---|---|---|---|
| REQ-0043 | rfid | - | - | - | REJECTED (BAD MAC) | - |
| REQ-0044 | dispatch | AMBULANCE | P1 | EW | COMPLETED | 6.1 s |
| REQ-0045 | rfid | - | - | - | REJECTED (KEY FAIL) | - |
| REQ-0046 | rfid | AMBULANCE | P1 | EW | COMPLETED | 5.1 s |
| REQ-0047 | rfid | - | - | - | REJECTED (READ FAIL) | - |
| REQ-0048 | rfid | - | - | - | REJECTED (BAD MAC) | - |
| REQ-0049 | rfid | - | - | - | REJECTED (BAD MAC) | - |
| REQ-0050 | rfid | AMBULANCE | P1 | EW | COMPLETED | 32 ms |
| REQ-0051 | rfid | - | - | - | REJECTED (BAD MAC) | - |
| REQ-0052 | rfid | AMBULANCE | P1 | EW | COMPLETED | 32 ms |
| REQ-0053 | rfid | AMBULANCE | P1 | EW | COMPLETED | 5.3 s |
| REQ-0054 | rfid | - | - | - | REJECTED (BAD MAC) | - |
| REQ-0055 | rfid | - | - | - | REJECTED (BAD MAC) | - |
| REQ-0056 | rfid | - | - | - | REJECTED (BAD MAC) | - |
| REQ-0057 | rfid | - | - | - | REJECTED (READ FAIL) | - |
| REQ-0058 | rfid | AMBULANCE | P1 | EW | COMPLETED | 2.4 s |
| REQ-0059 | rfid | AMBULANCE | P1 | EW | COMPLETED | 33 ms |
| REQ-0060 | rfid | AMBULANCE | P1 | EW | COMPLETED | 3.4 s |
| REQ-0061 | rfid | AMBULANCE | P1 | EW | COMPLETED | 6.7 s |
| REQ-0062 | rfid | AMBULANCE | P1 | EW | COMPLETED | 3.3 s |
| REQ-0063 | rfid | AMBULANCE | P1 | EW | COMPLETED | 5.1 s |
| REQ-0064 | rfid | - | - | - | REJECTED (READ FAIL) | - |
| REQ-0065 | rfid | - | - | - | REJECTED (READ FAIL) | - |
| REQ-0066 | rfid | - | - | - | REJECTED (BAD MAC) | - |
| REQ-0067 | rfid | - | - | - | REJECTED (BAD MAC) | - |
| REQ-0068 | rfid | - | - | - | REJECTED (BAD MAC) | - |
| REQ-0069 | rfid | - | - | - | REJECTED (READ FAIL) | - |
| REQ-0070 | rfid | - | - | - | REJECTED (BAD MAC) | - |
| REQ-0071 | rfid | AMBULANCE | P1 | EW | COMPLETED | 7.8 s |
| REQ-0072 | rfid | - | - | - | REJECTED (READ FAIL) | - |
| REQ-0073 | rfid | - | - | - | REJECTED (BAD MAC) | - |
| REQ-0074 | rfid | AMBULANCE | P1 | EW | COMPLETED | 32 ms |
| REQ-0075 | rfid | AMBULANCE | P1 | EW | COMPLETED | 1.8 s |
| REQ-0076 | rfid | - | - | - | REJECTED (READ FAIL) | - |
| REQ-0077 | rfid | - | - | - | REJECTED (BAD MAC) | - |
| REQ-0078 | rfid | - | - | - | REJECTED (BAD MAC) | - |
| REQ-0079 | rfid | AMBULANCE | P1 | EW | COMPLETED | 620 ms |
| REQ-0080 | rfid | AMBULANCE | P1 | EW | COMPLETED | 2.0 s |
| REQ-0081 | rfid | AMBULANCE | P1 | EW | COMPLETED | 32 ms |
| REQ-0082 | rfid | - | - | - | REJECTED (KEY FAIL) | - |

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