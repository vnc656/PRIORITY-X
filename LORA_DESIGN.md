# LoRa vehicle link (design note, not built)

**Status: planned. Nothing in this note has been built or tested.** The prototype uses an RC522 RFID reader only to demonstrate the signed-tag idea at the bench. The RC522 reads at a few centimetres, so it cannot warn a junction of a vehicle that is hundreds of metres away.

## Idea

Each authorised vehicle carries a small unit with a GPS receiver and a LoRa radio. It sends a short signed message to the junction controller, which has a LoRa receiver. This replaces the RFID tap and also gives the distance needed for the 1000, 500 and 250 m stages shown in the GPS Approach simulation.

## Message (draft)

| Field | Purpose |
|---|---|
| Vehicle ID | Which registered unit this is |
| Type and priority | Ambulance, fire and rescue, police, organ transport; P1 to P3 |
| Latitude, longitude, speed, heading | Lets the controller compute distance, ETA and approach road |
| Counter | Increases with every message, so a recorded message cannot be replayed |
| HMAC-SHA256 (truncated) | Same signed-credential idea as the tag, computed with a per-vehicle key |

The controller verifies the HMAC and the counter, ignores unknown or stale messages, logs them, and then uses the same queue, yellow and all-red clearance and conflict monitor as a tag scan. A message can only request priority. It can never force a green.

## Open questions (to test before any claim is made)

- Real range, reliability and latency in a built-up area
- Behaviour with several vehicles transmitting at once
- Per-vehicle key provisioning and revocation
- GPS accuracy near tall buildings, and what happens when GPS is lost
- Regulatory approval for the radio band in use and for any connection to real signals
