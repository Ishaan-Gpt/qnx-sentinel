# Sentinel — Safety Case

## The hazard nobody demos
Sensor failure modes in software-defined vehicles, ranked by danger:

| # | Hazard | Why it hurts |
|---|---|---|
| H1 | **Silent sensor death** — process crashes, bus drops, camera occluded | Supervisor trusts the last value forever; obstacle braking never fires again |
| H2 | Stale-but-plausible data | Looks healthy, is history |
| H3 | Cascading failure — two sensors die together | Degraded mode is no longer enough; must stop |
| H4 | Inattentive driver + automation | Authority must shrink, not grow |
| H5 | Supervisor itself is slow/non-deterministic | A late correct decision is a wrong decision |

Most hackathon safety demos handle the easy case (a sensor *reports* danger).
Sentinel is built for H1: **the message that never comes.**

## Mitigations, mapped to hazards

| Hazard | Sentinel mitigation | Evidence |
|---|---|---|
| H1 | 5 ms pulse heartbeat ageing; silence > 250 ms ⇒ DEGRADED, steering capped 60 %, brake 30 % | Fault injection: DEGRADED **254 ms** after camera killed |
| H2 | Heartbeat age is part of every policy input; old data is visibly old | `age_ms[]` in `safety_evaluate()` signature |
| H3 | ≥ 2 silent sensors ⇒ SAFE_STOP, full brake, steering 0 % | Policy table, priority rule 1 |
| H4 | Driver attention < 0.35 ⇒ DEGRADED, steering capped 50 % | Policy table |
| H5 | Pure allocation-free policy, bounded loops, `SCHED_FIFO` thread | **1 µs avg / 34 µs worst** decision latency, 1,767 cycles |

Driver brake demand is always honoured at 100 % — automation never fights
the human's explicit stop.

## Deterministic guarantees
1. **Bounded decision time.** No allocation, no I/O, no unbounded loops in
   the policy. Worst case is a measurable constant, not a hope.
2. **Bounded detection time.** Dead-sensor detection ≤ threshold (250 ms)
   + one pulse period (5 ms), by construction. Measured 254 ms.
3. **Deterministic degradation.** Same sensor state → same mode, brake and
   steering limits. The full policy fits in one table (README) and one
   function (`src/safety.c`) a reviewer can read in two minutes.
4. **Fail-visible.** Every decision carries a human-readable reason string
   (`"camera sensor silent 254 ms, degraded"`) — the supervisor always
   explains itself.

## Why not just a watchdog?
A classic watchdog answers one question: *is the process alive?* It cannot
express *how* the vehicle should behave while a sensor is dead, cannot grade
response by obstacle distance, cannot combine driver attention with sensor
health, and typically resets the whole system — the worst outcome at speed.
Sentinel is a **policy supervisor**: it keeps the vehicle controllable in a
known-degraded envelope (capped steering, held brake) instead of choosing
between "trust everything" and "stop everything". Watchdogs restart
processes; Sentinel keeps people safe while that happens. (HA restart of the
dead sensor is the documented next step.)

## Honest limits
- Policy thresholds (250 ms, attention 0.35, distance bands) are tuned for
  the demo, not validated against a vehicle program.
- Host-verified; QNX transport written for SDP 8.0, QEMU capture pending
  licence. No on-target timing claim is made.
- Simulated sensors; real CAN/Ethernet sensor stacks are integration work,
  not research risk — the wire format already isolates them.
