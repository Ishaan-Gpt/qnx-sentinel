<div align="center">

# 🛡️ SENTINEL

### The car stays safe when its eyes die.

**A deterministic safety supervisor for software-defined vehicles — built on QNX 8.0 primitives.**

[![QNX Global Hackathon](https://img.shields.io/badge/QNX-Global%20Hackathon%202026-0b3d5c?style=for-the-badge)](https://devpost.com/software/sentinel-the-car-stays-safe-when-its-eyes-die)
[![Category](https://img.shields.io/badge/Category-Automotive%20%26%20Mobility-e8590c?style=for-the-badge)](https://qnx.devpost.com/)
[![Language](https://img.shields.io/badge/C11-allocation--free-1f6f43?style=for-the-badge)](#)
[![Licence](https://img.shields.io/badge/Licence-MIT-333?style=for-the-badge)](LICENSE)

**[🖥️ Live simulation — kill a sensor yourself](https://ishaan-gpt.github.io/qnx-sentinel/simulator.html)** · **[📚 Codelab](docs/CODELAB.md)** · **[▶ Demo video](https://youtu.be/ERBkKM6pH0g)** · **[Devpost entry](https://devpost.com/software/sentinel-the-car-stays-safe-when-its-eyes-die)**

</div>

---

> Modern vehicles trust dozens of sensor processes. The dangerous failure is not a
> *wrong* reading — it is a **silent** one: stale data trusted forever.
> Sentinel is the supervisor that notices silence, in milliseconds, and degrades
> the vehicle gracefully instead of freezing or guessing.

## ⚡ Measured results (host-verified, reproducible)

| Metric | Result | How |
|---|---|---|
| **Dead-sensor detection** | **254 ms** after camera process killed | fault injection, `make && ./sentinel 9` |
| Decision latency, average | **1 µs** | 1,767 supervisor cycles |
| Decision latency, worst case | **34 µs** | same run, bounded-loop policy |
| Supervisor period | **5 ms** pulse heartbeat | ages sensors even when nothing arrives |
| Steering cap in DEGRADED | **60 %** authority, 30 % brake held | deterministic policy table below |

Full log: [`docs/BENCHMARKS.md`](docs/BENCHMARKS.md) · [`docs/host-demo-log.txt`](docs/host-demo-log.txt)

## 🎬 The fault-injection demo

```
t(s)  mode       brake steer  decision_us  reason
 0.0  NORMAL         0   100           0  all sensors healthy
 3.7  NORMAL        40   100           1  obstacle at 7 m
 4.2  NORMAL        70   100           1  obstacle at 4 m
4.5  FAULT INJECTED: camera process killed
 4.8  DEGRADED      30    60           1  camera sensor silent 254 ms, degraded

cycles=1767  decision latency avg=1 us  worst=34 us
```

An obstacle closes, braking ramps 40 → 70 %, then we **kill the camera process
mid-drive**. No error message arrives — that is the point. Sentinel's pulse-driven
heartbeat ageing flags the silence within 254 ms, caps steering at 60 %, holds a
safe brake, and keeps the vehicle controllable. Proving a negative, on purpose.

## 🏗️ Architecture

```mermaid
flowchart LR
    subgraph Sensors["Sensor clients (separate processes)"]
        S1["🕹️ Steering"]
        S2["🛑 Brake pedal"]
        S3["📷 Camera-obstacle"]
        S4["👁️ Driver attention"]
    end
    subgraph QNX["QNX 8.0 supervisor — SCHED_FIFO prio 30"]
        RM["/dev/name/local/sentinel<br/>resource manager<br/>name_attach"]
        MSG["MsgReceive / MsgReply<br/>synchronous IPC"]
        PULSE["5 ms pulse timer<br/>SIGEV_PULSE_INIT<br/>heartbeat ageing"]
        POL["safety_evaluate()<br/>pure · allocation-free<br/>bounded loops"]
    end
    ACT["🚗 Brake + steering limits<br/>NORMAL / DEGRADED / SAFE_STOP"]
    S1 & S2 & S3 & S4 -- "MsgSend(sensor_msg_t)" --> RM
    RM --> MSG --> POL
    PULSE -- "ages every heartbeat<br/>even in silence" --> POL
    POL -- "decision_t" --> ACT
    POL -. "MsgReply(decision_t)" .-> Sensors
```

The safety policy (`src/safety.c`) is **pure, allocation-free C with bounded loops
only** — its worst case is measurable, which is why we can quote 34 µs honestly.
The QNX transport (`src/transport_qnx.c`) uses the primitives this problem actually
needs: native synchronous message passing, a named `/dev/name/local/sentinel` service, a 5 ms
pulse heartbeat, and a `SCHED_FIFO` safety thread above the sensor clients.
Deep dive: [`docs/ARCHITECTURE.md`](docs/ARCHITECTURE.md).

## 🚦 Safety policy — sensor state → vehicle mode

| Condition (priority order) | Mode | Brake | Steering limit |
|---|---|---|---|
| ≥ 2 sensors silent > 250 ms | 🔴 **SAFE_STOP** | 100 % | 0 % |
| Driver brake demand > 80 % | 🟢 NORMAL (honoured) | 100 % | 100 % |
| Obstacle ≤ 2 m / ≤ 4 m / < 8 m | 🟠 NORMAL→SAFE_STOP | 100 / 70 / 40 % | 100 % |
| Exactly 1 sensor silent > 250 ms | 🟡 **DEGRADED** | 30 % | **60 %** |
| Driver attention < 0.35 | 🟡 **DEGRADED** | 20 % | **50 %** |
| All healthy | 🟢 **NORMAL** | 0 % | 100 % |

Why this beats a watchdog alone: [`docs/SAFETY_CASE.md`](docs/SAFETY_CASE.md).

## 🔧 Build & run

**Host demo** — identical policy and wire structs, pipes instead of `MsgSend`:

```sh
make && ./sentinel 9
```

**QNX 8.0 target** — SDP 8.0 (QNX Everywhere), QEMU x86_64:

```sh
source ~/qnx800/qnxsdp-env.sh
make qnx                                   # qcc -Vgcc_ntox86_64
mkqnximage --type=qemu --arch=x86_64       # copy sentinel-qnx into the image
```

> **Honest status:** the policy and demo are host-verified today (numbers above,
> reproducible in one command). The QNX 8.0 transport layer is written against
> native message passing, pulses and `SCHED_FIFO`, and builds under `qcc` with the
> SDP 8.0 target in the Makefile and stub-compiles clean with `-Werror`. Our free
> SDP 8.0 non-commercial licence has been granted, accepted and deployed, and
> the QNX Software Center installers are downloaded; the SDP install itself
> needs myQNX credential entry, so the QEMU capture is the immediate next step
> (exact status and finish-line commands: [`docs/DEPLOYMENT.md`](docs/DEPLOYMENT.md)).
> The video shows the host build of the identical policy code, labelled as
> such. No claim we cannot show.

## 📂 Layout

| File | Role |
|---|---|
| `src/sentinel.h` | Wire format shared by clients and supervisor |
| `src/safety.c` / `src/safety.h` | The deterministic policy — pure, testable |
| `src/transport_qnx.c` | QNX message passing, pulses, `SCHED_FIFO` |
| `src/main.c` | Supervisor + simulated sensor processes, fault injection |
| `docs/ARCHITECTURE.md` | Components, message flow, heartbeat timing |
| `docs/SAFETY_CASE.md` | Hazards, mitigations, deterministic guarantees |
| `docs/BENCHMARKS.md` | Host benchmark log and method |
| `docs/simulator.html` | Interactive live simulation (GitHub Pages) |
| `docs/CODELAB.md` | Step-by-step tutorial: host build → fault injection → QNX port |
| `docs/DEPLOYMENT.md` | Licence/installer status, exact QEMU finish line, criteria checklist |

## 👥 Team

**Ishaan Gupta** · **Vignesh B S** · **Keshav Agrawal** · **Srujan Hiremath**
Bangalore Institute of Technology — QNX Global Hackathon 2026, Automotive & Mobility.

## 🗺️ What's next

Capture the QNX/QEMU run on target · high-availability restart of the dead sensor
process · kernel-trace latency proof · sensor-fusion voting across redundant cameras.

MIT licensed — see [`LICENSE`](LICENSE).
