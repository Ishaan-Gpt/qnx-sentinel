# Devpost draft — paste-ready (QNX Global Hackathon)

Title: Sentinel — the car stays safe when its eyes die
Tagline: A deterministic QNX safety supervisor that detects a dead sensor in 255 ms and degrades the vehicle gracefully.
Category: Automotive & Mobility

## Inspiration
Software-defined vehicles trust dozens of sensor processes.
The dangerous failure is not a wrong reading, it is a silent
one: stale data trusted forever. We built the supervisor that
notices silence.

## What it does
Four sensor clients stream steering, brake, camera-obstacle
and driver-attention readings to a QNX supervisor. Every 5 ms
it evaluates a deterministic policy and commands brake and
steering limits: obstacle braking ramps by distance, one
silent sensor forces DEGRADED mode with capped steering, two
force a safe stop, low driver attention caps authority, and
driver brake demand is always honoured. In our demo we kill
the camera process mid-drive; Sentinel flags it within 255 ms
and holds the vehicle safe.

## How we built it
C on QNX 8.0 (QEMU x86_64, SDP 8.0 via QNX Everywhere).
Native synchronous message passing carries sensor readings in
and decisions back. A named service (/dev/name/local/sentinel) lets
clients attach by name. A 5 ms pulse timer ages heartbeats
even when nothing arrives, which is what makes death
detectable. The safety thread runs SCHED_FIFO above the
clients. The policy is pure and allocation-free, so we can
measure it: 1 µs average decision latency, 35 µs worst over
1,747 cycles on the host build of the identical code.

## Challenges
Proving a negative: showing the system reacts to a message
that never comes. The pulse-driven heartbeat ageing solved it.

## What's next
High-availability restart of the dead sensor, kernel-trace
latency proof on target, and a host dashboard over TCP.

## Built with
QNX 8.0, C, native message passing, pulses, resource manager

## Video script (under 3 minutes)
0:00 Problem: a sensor dies silently; stale data is trusted.
0:20 Architecture: four clients, one FIFO supervisor, pulses.
0:45 Live run on QNX/QEMU: obstacle closes, brake ramps.
1:20 Kill the camera process on camera. DEGRADED in 255 ms.
1:50 Numbers: decision latency, heartbeat bound, modes.
2:20 Why QNX: message passing, pulses, priorities. Close.
