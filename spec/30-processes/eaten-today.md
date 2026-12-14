# Eaten-today tracking

serves:
  - ../20-stories/monitoring.md
  - ../20-stories/display.md

Cumulative grams the pet ate since local midnight. Derived in the monitoring
layer from **settled presented bowl mass** ([auto-tare.md](auto-tare.md)); the
weigh driver stays stateless ([weighing.md](weighing.md)).

## Model

| Variable | Scope | Role |
|----------|-------|------|
| `total_dg` | RAM (NVDM copy, see [Persistence](#persistence)) | Cumulative eaten mass today, tenth-grams |
| `day_key` | RAM + NVDM | Local date `YYYYMMDD` the total belongs to (0 = clock unknown) |
| `ref_dg` | RAM | Last settled presented mass (the bowl level the pet is eating down from) |
| `ref_valid` | RAM | False until a first usable settled sample |

## Idle sample rule

Called on every idle weight sample (500 ms, no dispense/OTA active) with the
presented mass and a `usable` flag. `usable` is true only when the scale is
calibrated, a sample is valid, `bowl_error` is clear, and auto-tare is anchored
(`stable_valid`, not `pending_calibration`).

1. **Midnight rollover:** with a known `day_key` different from the stored one,
   `total_dg = 0` and the new key is stored. With the clock unknown (0) the
   total keeps accumulating; the stored key is adopted once the clock is known
   if it was 0, otherwise a mismatch resets.
2. Not `usable` → `ref_valid = false`; nothing counted.
3. **Settle:** keep the last `[tune]` 6 presented samples (3 s). The level is
   settled when `max − min ≤ [tune]` 10 dg (the CS1270 reads whole grams and
   flickers by one count); the settled **level** is the window mean.
4. First settled level after a rebase → `ref_dg = level`, `ref_valid = true`
   (a bouncing bowl never becomes the reference).
5. Settled and `level > ref_dg + 10 dg` → `ref_dg = level` (food added or
   drift up; never counted).
6. Settled and `ref_dg − level ≥ [tune]` 30 dg (3 g) → `total_dg +=
   ref_dg − level`, `ref_dg = level`; the total is published at once and
   marked for storage ([Persistence](#persistence)).
7. Smaller drops are not counted until they accumulate past 3 g against
   `ref_dg`; one-count flicker alone never counts.

Dispense completion and bowl removal call `eaten_today_invalidate()` so the
next usable settled sample becomes the new `ref_dg` (food added by the feeder
and bowl removal are never counted as eaten).

## Persistence

The total lives in RAM; MQTT and the panel always show the RAM value. NVDM
holds a copy so a reboot keeps the day's total. Each NVDM write wears the
flash, so the copy is refreshed only when it is stale and at most once per
`[tune]` 15 min (`EATEN_TODAY_PERSIST_MS`):

| When | NVDM write |
|------|-----------|
| A counted step changed the total | Marked dirty; written on the first 1 s housekeeping tick at least 15 min after the previous write (or after boot) |
| Midnight rollover (total → 0, new `day`) | At once |
| `cmd/eaten_reset` (HA button, web *Reset*) | At once |
| Before a reboot (`reboot_request`, MQTT/web reboot), before an OTA download, entering sleep | At once when dirty |
| Factory reset / re-provisioning erased the `eaten` group | Never again until the reboot (the erase must stick) |

A write writes `day` then `dg`; a failed write logs
`[eaten] store failed (<key>)` at `warn` and the copy stays dirty, so the
next 15 min tick retries. A crash or power loss loses at most the last
15 min of counting.

NVDM group `eaten`: `day` (uint32 `YYYYMMDD`), `dg` (uint32), `ver` (format
version `EATEN_TODAY_SCHEMA_VERSION`). `ver` is written only at boot when it
is missing or different; a missing or different version zeroes the stored
total once, so a firmware that changes the accounting does not inherit old
totals. On boot the stored total is restored when its day equals the current
local day or the clock is not yet known; otherwise it starts at 0. Factory
reset erases the group.

## MQTT / display

Retained `.../eaten_today` — see [mqtt-protocol.md](mqtt-protocol.md) §
Eaten today. Display mode `eaten_today` shows the rounded whole grams
([display-presentation.md](display-presentation.md)).
