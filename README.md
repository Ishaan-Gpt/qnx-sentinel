# Sentinel — deterministic safety supervisor for software-defined vehicles

QNX Global Hackathon 2026 · Automotive & Mobility

Modern vehicles run dozens of sensor processes. When one dies,
the car must notice in milliseconds and degrade safely, not
freeze or trust stale data. Sentinel is that supervisor.

## What it does
Four sensor clients (steering, brake, camera-obstacle,
driver-attention) stream readings to a supervisor. Every 5 ms
the supervisor evaluates a deterministic safety policy and
commands brake and steering limits:

- Obstacle closing: brake scales 40 → 70 → 100% by distance
- One sensor silent over 250 ms: DEGRADED mode, brake 30%,
  steering authority capped at 60%
- Two sensors silent: SAFE_STOP, full brake
- Driver attention low: DEGRADED, steering capped at 50%
- Driver brake demand always honoured

## Why QNX
The supervisor is built on the QNX primitives this problem
actually needs, in `src/transport_qnx.c`:

- Native synchronous message passing: clients `MsgSend`
  `sensor_msg_t`, supervisor `MsgReceive`s and `MsgReply`s
  with `decision_t`
- A resource-manager style named service (`name_attach`,
  `/dev/sentinel`) so clients find it by name
- A 5 ms pulse timer (`SIGEV_PULSE_INIT`) ageing heartbeats
  even when no message arrives; that is what makes a dead
  sensor detectable
- `SCHED_FIFO` priority 30 for the safety thread, above the
  sensor clients
- The policy itself (`src/safety.c`) is pure, allocation-free
  and bounded-loop only, so its worst case is measurable:
  host build measures 1 µs average, 35 µs worst over 1,747
  cycles (see `docs/host-demo-log.txt`)

## Build and run
Host demo (identical policy and wire structs, pipes instead
of MsgSend):

    make && ./sentinel 9

QNX 8.0 target, QEMU x86_64 (SDP 8.0 via QNX Everywhere):

    source ~/qnx800/qnxsdp-env.sh
    make qnx
    mkqnximage --type=qemu --arch=x86_64   # then copy sentinel-qnx in

The demo script: obstacle closes from 30 m, braking ramps up,
then the camera process is killed mid-drive. Within 255 ms
Sentinel flags it silent, drops to DEGRADED, caps steering
and holds a safe brake. That fault-injection moment is the
whole point: the car stays safe when its eyes die.

## Layout
- `src/sentinel.h` — wire format shared by clients/supervisor
- `src/safety.c` — the deterministic policy (pure, testable)
- `src/transport_qnx.c` — QNX message passing, pulses, FIFO
- `src/main.c` — supervisor + simulated sensor processes

MIT licensed.
