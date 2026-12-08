# Design Document: Portable Security (Owen Pendleton, Bryan Rosas)

**Milestone:** M5 (final). Written at M2; revised in December 2026 to
describe the system as built. The changelog below lists what changed from
the M2 design and why.

## 0. Changelog since M2

**Cut** (each one a decision, with its reason):
- **Phone page, Wi-Fi hotspot, and the `ui` process.** The course accepts
  a CLI as the interface, and the page cost time we needed for the core.
  Consequence: the product has **no network code at all**; Macy reads
  results with `pss` on the Pi (Section 7).
- **Audio WAV clips.** The image bursts already give Macy the evidence,
  and the clip writer was the least valuable remaining feature. `micd`
  sends features only.
- **Routine/UNEXPECTED labels and `pss expect`.** Every confirmed entry
  while armed is reported plainly, which the M2 design already allowed
  when no window is set.
- **The LED.** Never bought. The arm state is shown by `pss status`; the
  hub logs the LED state it would have set.
- **`pss timeline`, `pss health`, `pss arm/disarm/settime`, `--type`,
  `--json`.** Built instead: `pss events [--all]` and `pss status`.
- **Sensor health states:** PIR SUSPECT (unplug detection), audio
  DEGRADED/RECOVERED lines, `OFFLINE` spans in the output, and RTC-unset
  detection. What exists instead: events that happen while the mic is
  down are tagged `audio-offline`, and `pss status` shows each sensor's
  state live (e.g. `NOT CONNECTED (last heard 25 s ago)`). `boot` records
  are written, so offline gaps can still be read from `pss events`.
- **Replay harness (`tools/replay`).** Thresholds were tuned live on the
  Pi instead, with `hub --tune` printing every sound's score and the
  reason it did or didn't count (session of 2026-12-01, `eval/tune-*`).
- **PIR unplug test** (Owen, 2026-12-02). The deployed unit never has
  its PIR unplugged, and the Pi time before the soak went to IRQ vs.
  poll. Behaviour is predicted from the code only (Section 6) and listed
  as a limitation in EVALUATION.md.
- **`kill -9` test: each child 10x reduced to `camd` once** (Pi,
  2026-12-02; restarted in 1.19 s). Pi time before the soak went to
  IRQ vs. poll. The supervisor restarts every child through the same
  code path, and the tests kill children too (`tests/test_supervisor.c`).
- **Accuracy trials: 30 x 5 cases reduced to 10 x 4.** Time; and the
  fan-blown-curtain case was not run (no fan available), so motion from
  non-human sources is untested.
- **Power pulls (20 after an ENTRY, 20 during writes) cut** (Bryan,
  2026-12-08). Pi time went to running the soak twice (soak 1 lost its
  journal). Evidence instead: the store recovery tests, and five real
  power cuts with an ENTRY open (including the end of each soak), each
  kept as `interrupted (power lost)`. A cut in the middle of a write is
  covered by tests only (EVALUATION.md Sections 5 and 7).
- **IRQ vs. poll: loopback rig cut, measured as CPU + latency bound**
  (Owen, 2026-12-05). The rig needed new `pird` code after the code
  freeze. Instead: `pird` in IRQ and 10 ms poll mode, idle and under
  `stress-ng`, CPU from `/proc`; IRQ latency measured, poll latency
  bounded by the interval. 1 and 100 ms polls and the missed-pulse count
  were not run (EVALUATION.md Section 3).

**Changed:**
- **Camera fires only on a confirmed ENTRY** (not on every PIR trigger),
  and while the entry stays open it repeats a burst every 60 s, up to 5
  bursts in 4 minutes, into the same `clips/<id>.dir`.
- **`pss status` reads a status file** (`/run/pss/status`, in RAM) that
  the hub rewrites every second, instead of a query socket; it says the
  system is NOT RUNNING if the file is missing or over 5 s old.
- **Background model keeps learning during SOUND_ONLY events** (Section
  4), so a TV left on doesn't turn the next PIR edge into an ENTRY.
- **Thresholds:** after the Pi tuning session we kept the defaults,
  `K_imp` = 6 and `K_voice` = 3 (raising `K_imp` lost doors without
  separating coughs).
- **PIR knobs left at factory settings**; on our board every pulse is
  0.46 s, not "a few seconds" (Section 4).
- **Events closed by a clean shutdown** are tagged `closed-at-shutdown`;
  `interrupted (power lost)` is kept for power cuts.

## 1. Summary

Macy travels about three nights a month and leaves a laptop, cash, and bags in
a hotel room all day. Our device sits in the room while she is out and, when
she returns, answers one question with a short list of events: *did anyone come in,
when, and for how long?* It has no internet connection, no cloud, and no
account; every byte stays on its SD card. Macy reads the events with the
`pss` command on the device (keyboard and screen, or a local console).

**The narrowed claim:** in a test room, the device separates *door-entry
events* (motion plus a door/voice sound signature) from *motion-only* and
*sound-only* events with a measured confusion matrix, and keeps a
crash-consistent record of them through power cuts and sensor faults.

**Mechanisms:** **B** interrupt-driven GPIO input (PIR and arm button) vs.
polling; **D** a crash-consistent storage layer; **E** multi-process
supervision.

**Hardware:** Raspberry Pi 5 with RTC backup battery · HC-SR501 PIR (GPIO,
keyed connector) · Blue Snowball USB microphone (ALSA) · Arducam OV5647 (CSI,
Pi 5 22-pin cable) · arm button (GPIO; the LED was cut). PIR and microphone are the two
*cooperating* sensors; the camera only collects evidence for confirmed entries.

## 2. Architecture

```
 PIR + button (GPIO)    Blue Snowball (USB)        OV5647 (CSI)
     | GPIO edges           | USB isoc audio           | CSI-2
=====|======================|==========================|===================== kernel
 RP1 gpiochip            snd-usb-audio             libcamera
 (kernel timestamps)     (44.1 kHz s16 = 88.2 KB/s)
=====|======================|==========================|===================== user
     v                      v                          v
 +--------+           +-----------+             +-----------+
 |  pird  |           |   micd    |             |   camd    |
 | PIR +  |           | 20 ms FFT |             | burst on  |
 | button |           | features  |             | ENTRY,    |
 |        |           |           |             | ~2 fps    |
 +--------+           +-----------+             +-----------+
     | edge/button          | features 50 Hz       trigger ^  | burst done
     | msgs <1 Hz,          | x 64 B = 3.2 KB/s    (<1/min) |  | (count only)
     | ~40 B                |                               |  v
 +--------------------------------------------------------------+
 |                     hub (single writer)                      |
 |  analysis/: background model -> detectors -> fusion FSM      |
 |  store/: event log + stats log (append, CRC) + clip store    |
 |  arm state machine; status file (1/s)                        |
 +--------------------------------------------------------------+
     | events ~0.1-20/hr (fsync on open and close); clips ~6-9 MB
     | per burst; stats 1/min
     v
 SD card: /var/lib/pss/{events/, stats/, clips/}   RAM: /run/pss/status

 supervisor (E): fork/execs pird, micd, camd, hub; 5 s heartbeats from
 each over AF_UNIX; hourly soak line (liveness, RSS, CPU time, fds, counts).

 pss events (CLI) --reads the event log directly (read-only)--> /var/lib/pss
 pss status (CLI) --reads--> /run/pss/status
```

All internal IPC is AF_UNIX `SOCK_SEQPACKET`: message boundaries are kept, and
a dead peer shows up as EOF/EPIPE, which is the fault signal E needs.

| Process | Threads | Inputs → outputs |
|---|---|---|
| `supervisor` | 1 (epoll: signalfd, child sockets, timerfd) | heartbeats → restarts, soak log |
| `pird` | 1 (blocks on GPIO edge events, or `timerfd` in poll mode) | PIR/button edges → msgs |
| `micd` | 2: ALSA capture + feature thread, joined by an SPSC ring (~11.9 s) | PCM → features |
| `camd` | 1 + `rpicam-still` child per burst | trigger → JPEGs in `clips/*.tmp` |
| `hub` | 1 (epoll over child sockets, timerfd) | features + edges → events, storage, status file |
| `pss` | CLI, runs on demand | event log / status file → text |

All run at default priority; mechanism C is not claimed.

## 3. Mechanism mapping

### B: Interrupt-driven GPIO input (`pird`, `src/capture/pir`)
**Implementation.** `pird` requests the PIR and button lines through libgpiod
v2 with both edges and kernel timestamps (`CLOCK_MONOTONIC`), and blocks until
the RP1 GPIO interrupt delivers an edge. A `--poll=<ms>` mode reads line values
on a `timerfd` instead; that is the comparison arm.
**Why Macy needs it.** The device sits idle for hours and must catch the few
edges that matter. An interrupt reports every edge with the kernel's
timestamp; a poll only knows a change happened somewhere in the last interval,
and can miss a button press shorter than that interval entirely. A 10 ms poll
also wakes the CPU 100 times a second for a sensor that changes a few times a
day. We are honest about scale: the PIR itself takes hundreds of milliseconds
to react to motion, and on a Pi 5 the CPU difference may be small. We will
report whatever we measure.
**Measured.** Edge-to-userspace latency distribution, missed short pulses, and
`pird` CPU, IRQ vs. poll at 1, 10, 100 ms, idle and under load (Section 9).

### D: Crash-consistent storage (`src/store`, linked into `hub`)
**Implementation.** Append-only CRC32-framed logs in segment files (events and
stats kept separately); atomic clip commits (tmp → fsync → rename → fsync dir);
recovery at startup; byte quota with oldest-first clip eviction (Section 5).
**Why Macy needs it.** The device runs from a hotel wall outlet, and outlets
get used: housekeeping unplugs things to vacuum, Macy unplugs it to pack, and
an intruder may pull the plug on purpose. The record exists to answer "did
someone come in?" after the fact, so it must survive exactly that.
**Measured.** Power-pull recovery (records lost, corrupt records accepted,
dangling clip references), bytes written per day, fsync count and latency.

### E: Multi-process supervision (`src/supervisor`)
**Implementation.** One process per sensor, plus hub and supervisor.
Children heartbeat every 5 s. The supervisor restarts any child that exits or
misses heartbeats for 15 s (SIGKILL first), with backoff 1 s → 60 s that resets
after 10 min healthy. Exit code `3` means "device gone": the supervisor retries
every 30 s instead of storming restarts; meanwhile `pss status` shows the
sensor as not connected and events are tagged `audio-offline` (the M2 plan's
DEGRADED/RECOVERED log lines were cut, Section 0).
As built (`src/supervisor`, 2026-11-13): systemd starts the supervisor at boot
(`deploy/pss.service`, installed once with `deploy/install-service.sh`), so
Macy only plugs the Pi in and presses the arm button. The children and their
arguments are listed in `deploy/pss.conf`. Each child gets one end of a
`socketpair` in `$PSS_SUP_FD`; sensor daemons heartbeat on it through the
shared `src/common/client.c` (each 5 s heartbeat to the hub is copied there,
even while the hub is down), and the hub sends its own. A child that never
heartbeats is killed after 60 s. Children get `PR_SET_PDEATHSIG`, and their
pids are kept in `/run/pss/supervisor.pids` so a restarted supervisor kills
any that survived it. The supervisor closes inherited fds at start, so
children hold only stdin/out/err and their own socket.
**Why Macy needs it.** A security monitor that silently dies is worse than
none, because Macy believes it is on duty. If the camera hangs or the mic drops
off USB, the PIR record must keep flowing and the record must say which
sensors were offline.
**Measured.** `kill -9` each child and unplug the mic: detection time, recovery
time, events lost during the gap, log excerpts.

## 4. Analysis engine (`src/analysis`, all ours)

**Audio features (in `micd`).** 20 ms hops (882 samples) over a 1024-point Hann
window. Per frame: RMS, energy in 8 log-spaced bands (100 Hz – 8 kHz), and
spectral flux. FFT is a primitive (small library or our own radix-2).

**Background model.** Per band, an exponentially weighted mean and variance
(time constant ~60 s), updated only outside active events so a conversation
doesn't become "background". Frames are scored as per-band z-scores, so the
same device works next to a loud HVAC unit and in a silent room.

**Detectors.**
- *Impulse (latch/door):* spectral-flux z-score above `K_imp`, broadband, decay
  under 150 ms.
- *Voice:* z-score in the 300–3400 Hz bands above `K_voice` for ≥ 400 ms within
  2 s, with sub-200 Hz energy not dominant (rules out HVAC).

As built (`src/analysis/audio.c`; Bryan, 2026-11-18). micd's band edges are
100, 173, 299, 518, 894, 1546, 2675, 4627, 8000 Hz, so:
- *Impulse:* flux z ≥ `K_imp` (default 6), at least 5 of the 8 bands at
  z ≥ 3, and the mean band level falls ≥ 10 dB within 7 frames (140 ms).
  Reported with the loud frame's timestamp, so fusion sees the true time.
- *Voice:* the speech bands are bands 2–5 (299–2675 Hz). A frame counts when
  their mean z is ≥ `K_voice` (default 3) and band 0 (100–173 Hz; nothing
  below 100 Hz is measured) rose less than they did. Voice is detected while
  ≥ 20 of the last 100 frames count. It feeds fusion on every frame while it
  lasts, so talking keeps an event open (T_quiet below).
- Frames that are part of an impulse, or sudden at all (flux z ≥ `K_imp`,
  e.g. a beep), are never learned into the background. A learned beep
  would inflate the flux variance and hide a door click for about a minute.
- Change from "updated only outside active events" (Bryan, 2026-11-18): the
  background also keeps learning during a SOUND_ONLY event and stops only
  once the event has motion. Otherwise a TV or radio switched on while armed
  holds a SOUND_ONLY event open for as long as it plays (frozen background,
  so it always sounds like voice), and any PIR rise then becomes an ENTRY.
  Measured: a steady TV stops counting as voice after about 7.5 s of play.
- `K_imp` and `K_voice` were tuned on the Pi with `hub --tune` (2026-12-01)
  and kept at 6 and 3. (The heartbeat's `imp_zmax` / `voice_zmax` only cover
  time with no event open, so they were not useful for tuning.)
- *PIR:* HC-SR501 with its knobs at factory settings (they are unlabelled on
  our board). Measured on the Pi: every detection is a **0.46 s pulse**, and
  a person moving around produces a train of pulses about 2.6-5 s apart.

**Fusion state machine (in `hub`).**
```
IDLE --PIR rise--> MOTION_WINDOW (±T_co = 5 s around the edge; audio history checked)
MOTION_WINDOW --impulse or voice in window--> ENTRY (confirmed; durable at once)
MOTION_WINDOW --window expires, no audio--> MOTION_ONLY
IDLE --impulse/voice, no PIR within ±T_co--> SOUND_ONLY (hallway)
ENTRY/MOTION_ONLY --no PIR pulse and no voice for T_quiet = 30 s--> close event
```
Opening and closing use different conditions, so ten minutes of someone moving
around is one event, not forty.

**Arm state machine (in `hub`, button handled by `pird`).**
```
DISARMED --button--> EXIT_DELAY (60 s) --> ARMED
ARMED --ENTRY confirmed--> GRACE (30 s) --button--> DISARMED, entry labelled `owner`
GRACE --30 s, no button--> ARMED, entry labelled `reported`
```
Events are only recorded while ARMED (or in GRACE). The button is the only
control (`pss arm` / `pss disarm` and the LED were cut, Section 0);
`pss status` shows the arm state.

Rules the diagram leaves open (decided by Bryan, 2026-11-13; code in
`src/analysis/arm.c`):
- **Button while ARMED** (no entry yet, e.g. a quiet entry with no sound):
  disarms. The press is recorded durably like every arm change.
- **Button during EXIT_DELAY:** cancels back to DISARMED; pressing again
  starts a fresh 60 s.
- **Restart or power cut:** every arm change is an fsynced `PSS_REC_ARM`
  record in the events log, and the hub restores the last one at start.
  EXIT_DELAY restarts the full delay. GRACE comes back ARMED with the
  entry *reported*, so pulling the plug during grace can't hide an entry.
- **While not ARMED or in GRACE** (DISARMED, EXIT_DELAY): no new events are
  recorded and the camera never fires. An event already open when the
  device is disarmed finishes normally (so an `owner` entry keeps its
  images).

**Routine vs. unexpected: cut** (Section 0). Every confirmed entry while
armed is reported plainly. The device never tries to identify who entered.

**Why a threshold cannot do this.** A loudness threshold fires on every
hallway door slam and misses a quiet entry in a noisy room; a PIR alone fires
on curtains moved by HVAC. The decision rests on the *timing* of two different
physical signals, scored against a background learned in *this* room, with
hysteresis on event boundaries. No single `if` reproduces that.

## 5. Storage and data

| Data | Rate | Format | Retention |
|---|---|---|---|
| Event records | ~0.1–20/hr | `[len u32][type u16][ver u16][payload][crc32]` | kept (tiny); never evicted |
| Stats / heartbeat records | 1/min, batched | same framing, separate segments | whole segments deleted after 7 days |
| Image bursts (confirmed entries) | ~2 fps × 10 s, 18-19 frames per burst; up to 5 bursts per entry | JPEG, 1296 × 972 | clip quota, oldest first |
| Daemon text logs | low | timestamped lines | logrotate, 4 × 5 MB |

**Event log.** Segments `events/seg-NNNNNN.pel`, capped at 4 MB. When an ENTRY
is confirmed, an `event_open` record is appended and `fdatasync`ed
immediately; `event_close` is synced when the event ends. So if someone pulls
the plug mid-entry, the entry is already on disk. Recovery turns an open
without a close into an event marked `interrupted (power lost)`.
MOTION_ONLY and SOUND_ONLY events are written once, at close.

**Stats log.** Separate segments in `stats/`, buffered in memory and flushed
once a minute. A power cut loses at most a minute of stats, never an event.
Because stats live apart from events, old stats are dropped by deleting whole
segments, with no compaction.

**Clips.** Written as `clips/<event-id>.dir.tmp`; on completion: fsync
file → rename → fsync directory. The record referencing a clip is written only
after the rename is durable, so the log never points at a missing clip. The
camera fires only for confirmed entries; repeat bursts are appended to the
same `clips/<event-id>.dir`. (Audio clips were cut, Section 0.)

**Recovery (hub start).** For the newest event and stats segments: stop at the
first bad length or CRC, `ftruncate` there, and log `store: recovered seg=N
valid=R truncated_bytes=B`. Delete every `clips/*.tmp` and log each. Close any
open entry as `interrupted`. Rebuild the in-memory index.

**Power-loss gaps.** The hub writes a `boot` record at every start. The gap
between the last durable stats record and `boot` is when the device was off,
accurate to about a minute. `pss events` lists every `BOOT`; the planned
`OFFLINE` span in the output was cut (Section 0), so the gap is read from
the times around a `BOOT` line.

**Quota.** Default 2 GiB for `clips/` (~250 entries). Before each clip, evict
the oldest clips until there is room. Below a 5 % free-space floor, clips stop
and event records continue.

**Time.** There is no NTP offline. Wall time comes from the Pi 5's RTC, and the
RTC backup battery is a **requirement**: `CLOCK_MONOTONIC` restarts at every
boot, so after a power cut only the RTC knows how long the device was off.
Records carry both clocks; intervals and ordering use monotonic time within a
boot. Checked on the Pi (2026-11-13): with no network, after 3 minutes
unplugged, the clock came back correct from the RTC. Detecting an unset RTC
and `pss settime` were cut (Section 0); a dead RTC battery would give wrong
wall times, so the README makes the battery part of the setup.

## 6. Failure-mode table

As built. Log lines in quotes are real (from the Pi or the tests) where we
have them. Rows marked **not built** were in the M2 plan and cut (Section 0).

| Component | Failure | Detected by | System response | Log shows |
|---|---|---|---|---|
| `micd` | mic unplugged (**our offered demo fault**) | ALSA `-ENODEV` | exit 3; hub sees EOF; retry every 30 s; events meanwhile tagged `audio-offline`; `pss status` shows `NOT CONNECTED (last heard N s ago)`, then `ok` | `micd: snd_pcm_readi: No such device; exit 3` / `sup: micd exited 3 (device gone), retry in 30000ms` (Pi, 2026-12-01) |
| `micd` | crash / `kill -9` | `SIGCHLD` + `waitpid` | restart with backoff | `sup: micd killed by signal 9, restart #N in 1000ms` |
| `micd` | ALSA overrun | `-EPIPE` | `snd_pcm_prepare`, count, continue | `micd: xrun #N recovered` |
| `pird` | crash / hang | `SIGCHLD` / 15 s missed heartbeat | SIGKILL + restart | `sup: pird heartbeat missed 15000ms, SIGKILL` |
| PIR | unplugged at its connector | **not built** (SUSPECT detection cut). Expected from the code, not tested (test cut, Section 0): the pull-up reads high, i.e. motion that never ends | an open event would not close | n/a |
| PIR | warm-up false triggers | 60 s after `pird` starts | ignore edges | `pird: edge rise ... (warm-up, ignored)` |
| `camd` | `rpicam-still` fails | non-zero exit or 0 frames | event kept, tagged `no-images` | `hub: event N: burst M failed (status S, F frames)` |
| `camd` | crash / `kill -9` | `SIGCHLD` | restart; stale `.tmp` removed at hub start | `sup: camd killed by signal 9, restart #1 in 1000ms`, back 1.19 s after the kill (Pi, 2026-12-02) |
| camera | ribbon unplugged | n/a | **not a supported fault**: CSI must never be hot-unplugged | n/a |
| `hub` | crash / `kill -9` | `SIGCHLD` | restart; recovery runs; daemons reconnect | `store: recovered events seg=N valid=R truncated_bytes=B` |
| storage | power cut mid-write | CRC/length at startup | truncate torn tail; delete `.tmp`; close open entry as `interrupted (power lost)` | as above |
| power | unplugged (anyone) | next start writes a `BOOT` record | gap readable around the `BOOT` line in `pss events` (`OFFLINE` span **not built**) | `hub: boot #N recorded; next event id M` |
| clock | RTC battery missing/dead | **not built** | wall times would be wrong; README requires the battery | n/a |
| storage | disk near full | `statvfs` before each burst | stop clips, keep events, warn | `store: free 4.8% < floor 5%, clips disabled` |
| storage | `write`/`fsync` EIO | syscall return | log, truncate the partial record; hub exits so the supervisor restarts it and recovery runs | `store: write events seg=N: Input/output error` |
| `supervisor` | killed | systemd `Restart=always` | kill stale children from the pid file, relaunch | `sup: start pid=N config=... children=4, cleaned K stale children` |
| any child | fd leak | hourly fd count per process | soak evidence | hourly `soak:` line with fds per process |

## 7. Interface

The arm button is the only control. Macy reads results with the `pss`
command on the Pi (keyboard and screen, or a local console). The phone page
and hotspot were cut (Section 0); the course accepts a CLI.

`pss events [--all] [--data=DIR]` reads the event log directly (read-only)
and prints every event, arm change and boot. Real output from the
accuracy trials (2026-12-01):
```
2026-12-01 19:44:03  ENTRY   #22       12s  edges=4   images=19  clips/22.dir
2026-12-01 20:44:31  SOUND   #44        9s  edges=0   images=0   -
2026-12-01 20:56:02  MOTION  #53        0s  edges=1   images=0   -
2026-12-01 20:54:32  ARMED   #52   entry reported
2026-12-01 21:18:01  BOOT    #29
```
Flags appear at the end of a line: `[audio-offline]`, `[no-images]`,
`[closed-at-shutdown]`, `[interrupted (power lost)]`. `--all` also prints
the per-minute stats records.

`pss status` prints the hub's status file (`/run/pss/status`, rewritten
every second); exit code 0 only if everything is ok. Real output during the
mic-unplug test (2026-12-01):
```
System:        running (up 12m59s)
Arm state:     DISARMED
Motion (PIR):  ok (last motion 1 s ago)
Camera:        ok
Microphone:    NOT CONNECTED (last heard 25 s ago)
Event:         none open
```
If the hub is not running (file missing or over 5 s old), it says
`NOT RUNNING`.

## 8. Constraints and substitutions

| Ideal | What we use | What it costs us |
|---|---|---|
| Small I2S MEMS mic | Blue Snowball USB mic (owned) | Bulky; USB adds latency and xruns; but unplugging it is a clean, safe fault to inject |
| Door reed switch for ground truth | None (it is a hotel door) | Ground truth from scripted trials and a paper log |
| Video with pre-roll | JPEG bursts on a confirmed ENTRY | Pi 5 has no hardware H.264 encoder; frames start only once motion and sound have both been seen, so the first seconds of an entry can be missed, and we get frames, not motion |
| Camera in the fusion | Evidence only | No vision models (none allowed, none we could write in time) |
| Battery, place anywhere | Wall outlet, 5 V / 5 A USB-C | Needs an outlet; anyone can unplug it, hence D and the `BOOT` records |
| Ironclad PIR-disconnect detection | None (the timing heuristic was cut, Section 0) | An unplugged or stuck-high PIR is not reported |
| Arm button only Macy can use | Plain button | Anyone who finds it can disarm during the grace period; the `owner` label is a claim, not proof |
| Real hotel rooms | One test room with a door | Acoustics differ from a hotel's; claim narrowed accordingly |
| Recording with everyone's consent | Images of whoever enters | See privacy note below |

**Privacy and consent.** The device takes images of whoever enters,
including hotel staff. We keep this as designed because the evidence is the
point for Macy, and limit it: nothing leaves the device, images exist only
for confirmed entries, and the quota deletes old ones. Audio is analysed
live and never stored (audio clips were cut, Section 0), which also avoids
the audio-recording consent laws of some places.

**Tuning.** The replay harness was cut (Section 0). `K_imp` and `K_voice`
were tuned live on the Pi with `hub --tune`, which logs every candidate
sound's score and why it did or didn't count; evidence in `eval/tune-*`.
The soak and the demo run on live sensors.

## 9. Evaluation plan

| Measurement | Method | Target |
|---|---|---|
| **B: latency, IRQ vs. poll** | Spare GPIO output wired to the input line (sensor detached); toggle with a monotonic timestamp; 1,000 edges per arm (IRQ, poll 1/10/100 ms), idle and under `stress-ng --cpu 4` | IRQ p99 < 1 ms idle, < 5 ms loaded; full CDFs |
| **B: missed pulses** | 1,000 pulses of 20–200 ms per arm | IRQ: 0 missed; report poll misses |
| **B: CPU cost** | `pird` CPU from `/proc/<pid>/stat`, 10 min per arm | report all arms, however small |
| **Detection accuracy** | M2 plan: ≥ 30 trials each of 5 cases. **Run:** 10 each of entry, long entry (~2 min), hallway noise (5 door jiggling + 5 knocking), empty room; fan-blown curtain not run (Section 0); paper log in `eval/trials-paper.txt` | Confusion matrix (`eval/trials-matrix.txt`); entry recall ≥ 90 %, false ENTRY ≤ 5 % |
| **Entry durability** | 20 power pulls 5–60 s after a confirmed ENTRY | 20/20 entries present after reboot, marked `interrupted` |
| **D: power-cut recovery** | 20 power pulls at random during clip and log writes | 0 corrupt records accepted; 0 dangling clip refs |
| **D: write volume** | `/proc/<pid>/io`, `/sys/block/mmcblk0/stat` | < 1 GB/day at 20 entries/day |
| **E: fault recovery** | `kill -9` each child 10× (**reduced** to `camd` once, Section 0); unplug mic 10× for 10 min | detection < 1 s (crash) / < 15 s (hang); restart < 5 s; no fd growth |
| **PIR unplug** | **Cut** (Section 0): not run | Behaviour predicted from the code and reported as a limitation |
| **Camera start latency** | PIR edge → first JPEG mtime | report distribution (~1 s expected) |
| **Resource footprint** | hourly soak heartbeats | flat RSS (< 1 MB drift after warm-up); plotted |

## 10. Ownership map

Ownership means first authorship and answerability at the defense. Each
partner works in their own clone and Claude Code sessions.

| Subsystem | Path | Owner |
|---|---|---|
| PIR + button capture, IRQ/poll comparison (B) | `src/capture/pir` | Owen |
| Microphone capture + feature extraction | `src/capture/mic` | Owen |
| Camera bursts | `src/capture/cam` | Owen |
| Storage layer (D) | `src/store` | Bryan |
| Background model, detectors, fusion and arm FSMs | `src/analysis` | Bryan |
| Hub, supervisor (E), CLI | `src/hub`, `src/supervisor`, `src/cli` | Shared |
| Deployment (systemd unit, install script) | `deploy/` | Shared |

## 11. AI-use plan and the network boundary

**We use Claude Code for:** planning (plan mode for every multi-file change),
explaining APIs (libgpiod v2, ALSA, epoll, signalfd), boilerplate, tests and
fixtures, adversarial review of diffs, and debugging with pasted evidence.
**We do not use it for:** choosing thresholds or fusion rules without data we
collected. **Nothing on the device calls an AI model**: no LLM APIs, no
cloud inference, no pretrained models; the detection logic in
`src/analysis` is our own.

**Boundary, legible in one minute.** With the phone page cut (Section 0), the
product has **no network code at all**: everything in `src/` talks over
AF_UNIX sockets on the Pi itself. `make netcheck` fails the build if `src/`
contains `AF_INET`, `getaddrinfo`, `gethostbyname`, `curl`, or an `http:`/
`https:` string, or calls `connect()` anywhere except the AF_UNIX helper in
`src/common/ipc.c`.

## 12. Repository layout

```
src/capture/{pir,mic,cam}/   sensor daemons (pir also handles the button;
                             mic also computes the audio features)
src/analysis/                background model, detectors, fusion + arm FSMs
src/store/                   event + stats logs, clip store, recovery, quota
src/hub/                     event loop, IPC, status file
src/supervisor/              supervision, hourly soak line
src/cli/                     pss command
src/common/                  IPC structs, logging, heartbeat client
tests/                       unit + end-to-end tests, run by `make test`
deploy/                      systemd unit, daemon list, install script
eval/                        raw measurement logs for EVALUATION.md
```
