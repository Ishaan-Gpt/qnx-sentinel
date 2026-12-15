# Sentinel — Architecture

## Design principle
Separate the **decision** from the **transport**. The safety policy is pure C
(`src/safety.c`): no allocation, no I/O, bounded loops, same inputs → same
decision, every time. Everything QNX-specific lives in `src/transport_qnx.c`.
That split is what makes the worst case measurable (34 µs host-measured) and
the policy unit-testable without a target.

## Components

| Component | File | Responsibility |
|---|---|---|
| Sensor clients ×4 | `src/main.c` (simulated) | Stream steering, brake, camera-obstacle, driver-attention readings |
| Supervisor | `src/main.c` + `src/transport_qnx.c` | Receives, ages heartbeats, evaluates policy, replies with limits |
| Safety policy | `src/safety.c` | Deterministic mode/brake/steering decision |
| Wire format | `src/sentinel.h` | `sensor_msg_t` / `decision_t`, shared by every process |

## Message flow (QNX 8.0)

```mermaid
sequenceDiagram
    participant C as Sensor client
    participant S as Supervisor (/dev/name/local/sentinel)
    participant P as 5 ms pulse timer
    C->>S: MsgSend(sensor_msg_t)
    S->>S: record value + heartbeat timestamp
    S-->>C: MsgReply(decision_t)
    loop every 5 ms
        P->>S: pulse (SIGEV_PULSE_INIT)
        S->>S: age all heartbeats; evaluate policy
        Note over S: silence becomes visible here —<br/>no message needed
    end
```

Clients find the supervisor by name via `name_attach` (`/dev/name/local/sentinel`), so
sensor processes can start, die and restart without hardcoded channel IDs —
exactly the lifecycle a real vehicle network has.

## Heartbeat timing — how a dead sensor is caught

```
camera alive          camera killed        threshold crossed
     │                      ✕                      │
─────●─────●─────●──────────✕ - - - - - - - - - - ● DEGRADED
  readings   last reading   silence ages          254 ms after kill
             t=4.5 s        5 ms pulse × ~51      steering capped 60%
```

- Every reading stamps a heartbeat. A 5 ms pulse ages all heartbeats
  **whether or not any message arrives** — polling for messages can never
  detect a process that will never send again; ageing can.
- Silence > 250 ms → that sensor is declared dead. One dead sensor →
  DEGRADED. Two → SAFE_STOP. Threshold is a policy constant, tunable per
  vehicle program.
- Measured end-to-end: **254 ms** from `kill` to DEGRADED, i.e. threshold
  plus one pulse period — the detection latency is bounded by construction,
  not by luck.

## Scheduling
The safety thread runs `SCHED_FIFO` priority 30, above sensor clients.
Combined with an allocation-free, bounded-loop policy, decision latency has
a hard, measurable ceiling — the property a safety case actually needs.
Host measurement: 1 µs average, 34 µs worst, 1,767 cycles (see BENCHMARKS.md).

## Host vs target
The host build swaps `MsgSend` for pipes and keeps policy + wire structs
identical, so every number in this repo is reproducible with
`make && ./sentinel 9`. The QNX build (`make qnx`, `qcc -Vgcc_ntox86_64`)
targets SDP 8.0 / QEMU x86_64. Honest status: QEMU capture pending myQNX
licence; no on-target claim is made anywhere in this repo.
