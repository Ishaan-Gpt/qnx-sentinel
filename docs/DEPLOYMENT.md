# Sentinel — QNX 8.0 deployment status

Last updated: 16 Dec 2026, ~00:45 IST (after the Devpost edit deadline;
the submission itself was in, complete and honest, before 00:30 IST).

## What is proven today

- Safety policy (`src/safety.c`): host-verified, reproducible in one command
  (`make && ./sentinel 9`). Camera killed mid-drive → DEGRADED in 254 ms,
  steering capped at 60 %, 1 µs average / 34 µs worst decision latency.
- QNX transport (`src/transport_qnx.c`): written against native QNX 8.0
  primitives — `name_attach()` publishing `/dev/name/local/sentinel`,
  synchronous `MsgSend`/`MsgReceive`/`MsgReply`, a 5 ms `SIGEV_PULSE_INIT`
  heartbeat timer, and a `SCHED_FIFO` safety thread. It compiles clean
  (`-Wall -Wextra -Werror`, zero warnings) against QNX API stub headers;
  that proves syntax, types and structure, not an on-target run.
- Live simulation of the identical policy:
  https://ishaan-gpt.github.io/qnx-sentinel/simulator.html
- Demo video (host build, labelled as such): https://youtu.be/ERBkKM6pH0g

## Licence and installer — done, free, no payment

- myQNX account created for the team lead; profile: Academic Student,
  Bangalore Institute of Technology, Bengaluru, India.
- Free QNX SDP 8.0 non-commercial/academic licence requested, granted,
  accepted in myQNX License Manager, and deployed to the account holder.
  Status in License Manager: **Available**.
- QNX Software Center 2.0.4 installers downloaded in full from qnx.com
  (Linux 99.9 MB, Windows 98.1 MB) after licence deployment unlocked them.
- Linux installer extracted; the command-line tool runs:
  `qnxsoftwarecenter_clt` 2.0.4, `-testConnections` → **Pass**.

## Exact remaining blocker

`qnxsoftwarecenter_clt -list` / `-listAccessible` fail without myQNX
credentials (`-myqnx.user` / `-myqnx.password` are required to sync licence
keys and accessible packages: `-syncLicenseKeys`). The account password is
held in a secure vault and cannot be passed to a shell command, so the SDP
8.0 package install could not be completed from the build VM that night.
No QEMU run has happened yet, and none is claimed anywhere in this repo,
the video, or the Devpost entry.

## Finish the deployment (on any Linux/Windows host, ~30–60 min)

```sh
# 1. Install QNX Software Center from qnx.com/download (free, licence above)
# 2. Sign in with the myQNX account, install "QNX SDP 8.0"
#    CLI equivalent:
qnxsoftwarecenter_clt -myqnx.user <email> -myqnx.password <password> \
  -syncLicenseKeys
qnxsoftwarecenter_clt -myqnx.user <email> -myqnx.password <password> \
  -installBaseline com.qnx.sdp/8.0 -destination ~/qnx800

# 3. Build Sentinel for QNX 8.0 (x86_64)
source ~/qnx800/qnxsdp-env.sh
make qnx            # qcc -Vgcc_ntox86_64 -> sentinel-qnx

# 4. Boot QNX in QEMU and run it (copy sentinel-qnx into the image)
mkqnximage --type=qemu --arch=x86_64
# inside the target:
./sentinel-qnx 9    # expect DEGRADED ~254 ms after camera kill
```

## Hackathon criteria checklist

| Criterion | Status |
|---|---|
| Public repo with detectable OSS licence | ✅ MIT, this repo |
| Category | ✅ Automotive & Mobility |
| Text description + QNX-use evidence | ✅ Devpost story + `docs/ARCHITECTURE.md`, `docs/SAFETY_CASE.md` |
| Build/run instructions (QNX version, target, toolchain) | ✅ README + this file: SDP 8.0, QEMU x86_64, `qcc -Vgcc_ntox86_64` |
| Public demo video < 3 min | ✅ https://youtu.be/ERBkKM6pH0g (37 s, host build labelled) |
| Live working simulation | ✅ https://ishaan-gpt.github.io/qnx-sentinel/simulator.html |
| Codelab / tutorial | ✅ `docs/CODELAB.md` |
| Genuinely builds/runs on QNX 8.0 | ⚠️ Transport written + stub-compiled clean; licence granted/accepted/deployed; installer downloaded; SDP install blocked on credential entry (above). QEMU capture is the immediate next step — not yet claimed. |
| Team | ✅ Ishaan Gupta, Vignesh B S, Keshav Agrawal, Srujan Hiremath |
