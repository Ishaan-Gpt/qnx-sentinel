# Sentinel Codelab — build a safety supervisor that notices silence

**Time:** ~25 minutes · **Level:** intermediate C / embedded · **You will:** run a
deterministic vehicle safety supervisor, kill a sensor process mid-drive, watch it
degrade gracefully in 254 ms, read the policy that made the decision, then port
the same code to QNX 8.0 primitives.

> Sentinel is a safety supervisor for software-defined vehicles. Modern vehicles
> trust dozens of sensor processes. The dangerous failure is not a *wrong*
> reading — it is a **silent** one: stale data trusted forever. Sentinel ages
> every sensor heartbeat on a 5 ms pulse, so silence itself becomes a signal.

**Try it first, no install:** open the
[live simulation](https://ishaan-gpt.github.io/qnx-sentinel/simulator.html),
press **Kill camera**, and watch NORMAL → DEGRADED. Kill a second sensor for
SAFE STOP. Everything below explains the real C code behind that page.

---

## Step 1 — Clone and build the host demo (3 min)

The host build uses the identical policy and wire structs as the QNX build;
only the transport differs (POSIX pipes instead of `MsgSend`).

```sh
git clone https://github.com/Ishaan-Gpt/qnx-sentinel.git
cd qnx-sentinel
make && ./sentinel 9
```

Expected output (numbers vary slightly per machine):

```text
t(s)  mode       brake steer  decision_us  reason
 0.0  NORMAL         0   100           0  all sensors healthy
 3.7  NORMAL        40   100           1  obstacle at 7 m
 4.2  NORMAL        70   100           1  obstacle at 4 m
4.5  FAULT INJECTED: camera process killed
 4.8  DEGRADED      30    60           1  camera sensor silent 254 ms, degraded

cycles=1767  decision latency avg=1 us  worst=34 us
```

What just happened:

1. Four sensor **processes** (steering, brake, camera-obstacle, driver
   attention) stream `sensor_msg_t` structs at 50 Hz.
2. The camera script closes on an obstacle; braking ramps 40 % → 70 %.
3. At t = 4.5 s the supervisor `kill -9`s the camera process. **No error
   message arrives — that is the point.**
4. Within 254 ms the supervisor flags the silence, caps steering at 60 %,
   holds 30 % brake, and keeps the vehicle controllable: DEGRADED, not frozen.

## Step 2 — Read the policy: one table, one function (5 min)

Open [`src/safety.c`](../src/safety.c). The whole safety policy is a pure,
allocation-free function with bounded loops — its worst case is measurable,
which is why we can quote 34 µs honestly.

| Condition (priority order) | Mode | Brake | Steering limit |
|---|---|---|---|
| ≥ 2 sensors silent > 250 ms | **SAFE_STOP** | 100 % | 0 % |
| Driver brake demand > 80 % | NORMAL (honoured) | 100 % | 100 % |
| Obstacle ≤ 2 m / ≤ 4 m / < 8 m | NORMAL→SAFE_STOP | 100 / 70 / 40 % | 100 % |
| Exactly 1 sensor silent > 250 ms | **DEGRADED** | 30 % | **60 %** |
| Driver attention < 0.35 | **DEGRADED** | 20 % | **50 %** |
| All healthy | **NORMAL** | 0 % | 100 % |

Key idea: the inputs are the latest value per sensor **plus heartbeat age in
ms**. A watchdog can restart a dead process, but polling for messages can never
detect a process that will never send again. Ageing heartbeats on a timer can.

**Try it:** change the silence threshold `250` to `100` in `safety.c`, rebuild,
and re-run. Detection drops to ~104 ms. Ask yourself what false-positive rate
that buys on a loaded ECU — that trade-off is the engineering.

## Step 3 — Inject your own faults (5 min)

In [`src/main.c`](../src/main.c), find the fault injection:

```c
if(!killed && t>4.5){ kill(kids[SENSOR_CAMERA],SIGKILL); killed=1; ... }
```

Experiments:

1. Kill `SENSOR_DRIVER` instead — same DEGRADED path, different sensor.
2. Kill two sensors 1 s apart — watch DEGRADED escalate to SAFE_STOP
   (brake 100 %, steering 0 %).
3. Lower the driver-attention script value below `350` (milli-units) and see
   the attention rule cap steering at 50 % with every sensor alive.
4. Make the camera value jump straight to `1500` (1.5 m): obstacle rule
   commands SAFE_STOP before any silence rule fires. Priority order matters.

The [live simulation](https://ishaan-gpt.github.io/qnx-sentinel/simulator.html)
mirrors exactly these rules in the browser if you prefer clicking to compiling.

## Step 4 — Understand the wire format (3 min)

[`src/sentinel.h`](../src/sentinel.h) is shared by every client and the
supervisor:

```c
typedef struct {
    uint32_t sensor;      /* sensor_id_t */
    uint32_t seq;
    int32_t  value_milli; /* fixed point: value * 1000 */
    uint64_t t_send_ns;
} sensor_msg_t;
```

Fixed-point milli-units keep the policy float-free and deterministic. The reply
is a `decision_t`: mode, brake %, steering limit %, and a human-readable reason
string — every decision explains itself in the log.

## Step 5 — Port to QNX 8.0 (9 min)

The QNX transport lives in [`src/transport_qnx.c`](../src/transport_qnx.c) and
uses the primitives this problem actually needs:

- **Named service:** `name_attach()` publishes `/dev/name/local/sentinel`; sensor clients
  `name_open("sentinel")` and `MsgSend()` a `sensor_msg_t`.
- **Synchronous IPC:** the supervisor `MsgReceive()`s and `MsgReply()`s with a
  `decision_t` — the client blocks until the safety decision exists.
- **Pulse heartbeat:** a 5 ms `SIGEV_PULSE_INIT` timer ages every heartbeat
  even when nothing arrives. This is the mechanism that detects silence.
- **Real-time scheduling:** the safety thread runs `SCHED_FIFO` above the
  sensor clients, so a misbehaving sensor cannot starve the supervisor.

Build for a QEMU x86_64 target with SDP 8.0 (free non-commercial licence via
[QNX Everywhere](https://www.qnx.com/getqnx)):

```sh
source ~/qnx800/qnxsdp-env.sh     # SDP 8.0 environment
make qnx                          # qcc -Vgcc_ntox86_64
mkqnximage --type=qemu --arch=x86_64
# copy sentinel-qnx into the image, boot QEMU, run it on target
```

> **Honest status:** the policy and demo are host-verified (numbers above,
> reproducible in one command). The QNX 8.0 transport is written against
> native message passing, pulses and `SCHED_FIFO` and builds under `qcc` with
> the SDP 8.0 target in the Makefile; our myQNX licence did not land in time
> to capture the QEMU run before the hackathon deadline, so the demo video
> shows the host build of the identical policy code, labelled as such.

## What you learned

- Silence is a signal: heartbeat ageing beats polling for failure detection.
- A safety policy that fits in one table and one function can be reviewed,
  bounded, and measured — 1 µs average, 34 µs worst over 1,767 cycles.
- Graceful degradation (cap authority, hold brake) beats both freezing and
  guessing when a sensor dies.

## Go further

- [`docs/ARCHITECTURE.md`](ARCHITECTURE.md) — message flow and pulse timing
- [`docs/SAFETY_CASE.md`](SAFETY_CASE.md) — hazards H1–H5 and mitigations
- [`docs/BENCHMARKS.md`](BENCHMARKS.md) — method and full host log
- Next steps: high-availability restart of the dead sensor, kernel-trace
  latency proof on target, sensor-fusion voting across redundant cameras.

*Sentinel — Ishaan Gupta, Vignesh B S, Keshav Agrawal, Srujan Hiremath ·
Bangalore Institute of Technology · QNX Global Hackathon 2026 ·
Automotive & Mobility · MIT licensed.*
