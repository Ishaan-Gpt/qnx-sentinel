# Sentinel — Benchmarks

## Method
Host build, identical policy and wire structs to the QNX target
(pipes stand in for `MsgSend`). One command reproduces everything:

```sh
make && ./sentinel 9
```

Scenario: obstacle closes 30 m → 2 m, braking ramps; at t = 4.5 s the
camera sensor process is killed (fault injection). Supervisor period 5 ms.

## Latest run (2026-12-15, verified before submission)

```
t(s)  mode       brake steer  decision_us  reason
 0.0  NORMAL         0   100           0  all sensors healthy
 3.7  NORMAL        40   100           1  obstacle at 7 m
 4.2  NORMAL        70   100           1  obstacle at 4 m
4.5  FAULT INJECTED: camera process killed
 4.5  SAFE_STOP    100   100           1  obstacle at 2 m
 4.8  DEGRADED      30    60           1  camera sensor silent 254 ms, degraded

cycles=1767  decision latency avg=1 us  worst=34 us
```

## Headline numbers

| Metric | Value |
|---|---|
| Dead-sensor detection latency | **254 ms** (250 ms threshold + ≤ 1 pulse period) |
| Decision latency, average | **1 µs** |
| Decision latency, worst | **34 µs** |
| Supervisor cycles in run | 1,767 |
| Supervisor period | 5 ms |

Earlier run for cross-check (`docs/host-demo-log.txt`): 255 ms detection,
1,747 cycles, 1 µs average, 35 µs worst — same envelope, run to run.
That repeatability is the point of a bounded-loop, allocation-free policy.

## What these numbers do and do not claim
They claim: the policy is fast, bounded and repeatable, and detection
latency is threshold-bound by construction. They do **not** claim on-target
QNX timing — that capture awaits the myQNX SDP 8.0 licence, and will be
added here with kernel-trace evidence when it lands.
