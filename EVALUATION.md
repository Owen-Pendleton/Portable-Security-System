# Evaluation Report: Portable Security (Owen Pendleton, Bryan Rosas)

**DRAFT (2026-12-02).** Sections marked **TODO** wait on measurements still
to be run on the Pi (Owen, Dec 2) or on the 48 h soak. Every number below
comes from a raw file in `eval/`; the file is named next to it.

**Setup.** Raspberry Pi 5, HC-SR501 PIR on GPIO17, Blue Snowball USB mic,
OV5647 camera, arm button on GPIO27 (wiring in README.md). Thresholds
`K_imp` = 6, `K_voice` = 3, `T_co` = 5 s, `T_quiet` = 30 s (DESIGN.md
Section 4). Test room: one door; mic about 17 ft from the door, PIR facing
it.

## 1. Domain metric: detection accuracy

The product lives or dies by one question: did someone come in? We ran 40
scripted trials on 2026-12-01 (19:44-21:15) with a paper log of what we did
(`eval/trials-paper.txt`) and matched each trial to the system's own event
log (`eval/trials-events.txt`, journal in `eval/trials-log.txt`). Matching,
trial by trial: `eval/trials-matrix.txt`. "Alert" = an ENTRY (PIR motion
and a counted door or voice sound within 5 s), which also takes photos.

|                         | Alert | No alert |
|---|---|---|
| Someone entered (20)    | **19** | 1 |
| Nobody entered (20)     | 2 | **18** |

37/40 correct (92.5 %). Entry recall 19/20 = **95 %** (target ≥ 90 %, met).
False ENTRY 2/20 = **10 %** (target ≤ 5 %, missed).

| Case (10 trials each) | Result |
|---|---|
| Door opening, walk in | 9/10 alerted |
| Long entry (~2 min inside, moving and talking) | 10/10 alerted |
| Hallway noise, door never opened (5 jiggling, 5 knocking) | 2 false alerts |
| Empty room, 2 min, nobody near | 0 false alerts |

**The miss (trial 4)** was logged as MOTION with no photos. The door sound
was counted (20:02:37.711, z = 29.2), but the PIR's first edge came 5.35 s
later, just outside the 5 s window `T_co`. The PIR, not the audio, was
late. A wider window might catch this, but it is untested and would also
give the phantom pulses (Section 6) more room to cause false alerts.

**Both false alerts** (trials 25 and 30) were a hallway sound followed 1.3
and 1.7 s later by a **phantom PIR pulse** (Section 6), not by real motion.
Without the phantom pulses the hallway cases would have had 0 false alerts.

**Trial 10** started while trial 9's event was still open (motion
continued), so it got no separate alert; the open event's repeat burst
photographed it. We count it as caught, but it was not independent.

**Deviation from the plan:** DESIGN.md Section 9 planned ≥ 30 trials of 5
cases. We ran 10 of 4 for time, and did not run the fan-blown-curtain case
(no fan available), so false motion from non-human sources is untested.

## 2. Latency

**PIR edge to userspace (mechanism B, IRQ mode).** `pird` logs, for every
edge, the time from the kernel's edge timestamp (`CLOCK_MONOTONIC`) to the
moment `pird` read it. All edges in the trials and tuning logs:

| n | min | p50 | p90 | p99 | max |
|---|---|---|---|---|---|
| 1358 | 15 µs | 31 µs | 36 µs | 83 µs | 1305 µs |

These were recorded with the full system running (mic analysis, camera
bursts), but without extra CPU load. **TODO (Owen): the same under
`stress-ng --cpu 4`.**

**Through the pipeline** (`eval/trials-log.txt`, log timestamps, 1 ms
resolution):
- PIR rise → hub declares ENTRY, when the rise is what confirmed it
  (n = 14): 6-43 ms, median 14 ms.
- ENTRY → camera burst started (n = 23): 1-11 ms, median 2 ms.
- Each burst asks for 20 frames at 2 fps and gets 18-19.

The PIR itself dominates end to end: it needs a person to move into its
field and reacts in hundreds of milliseconds, so microseconds in our path
do not matter to Macy. What does matter is that no edge is missed.

## 3. Mechanism B: interrupt vs. polling

**TODO (Owen, Dec 2).** Method, data and conclusion for: edge latency
distribution and `pird` CPU, IRQ vs. `--poll=10` (and 1, 100 ms if time),
idle and under `stress-ng --cpu 4`. Note for the method: in poll mode
`pird` cannot log a latency (it only learns of an edge at the poll, so it
has no earlier timestamp; `src/capture/pir/pird.c:191-196`). Poll latency
needs a second observer of the edge, or the bound from the poll interval.

## 4. Resource footprint

One hour of the supervisor's soak line during the accuracy trials
(19:40:46-20:40:46, `--tune` on, so the hub logged extra lines):

| Process | RSS | CPU time in 1 h | CPU % of one core | fds | restarts |
|---|---|---|---|---|---|
| hub | 1712 kB | 1950 ms | 0.05 % | 17 | 0 |
| micd | 3872 kB | 10390 ms | 0.29 % | 9 | 0 |
| pird | 1632 kB | 40 ms | < 0.01 % | 9 | 0 |
| camd | 1584 kB | 40 ms | < 0.01 % | 7 | 0 |
| supervisor | 1600 kB | 220 ms | < 0.01 % | 11 | n/a |

`micd` costs the most because it computes an FFT every 20 ms all the time.
`camd`'s number excludes `rpicam-still`, which runs as its child only
during bursts. **TODO: idle steady state (armed, empty room), and RSS and
CPU per process over the full 48 h soak, plotted from the hourly lines.**

## 5. Fault injection

One row per failure mode in DESIGN.md Section 6.

| Fault | What we did | What the system did | Evidence |
|---|---|---|---|
| Mic unplugged (offered demo fault) | Pulled the USB mic for 90 s, then replugged (Pi, 2026-12-01) | `micd` saw the error and exited 3 within the same read; hub saw the disconnect 8 ms later; supervisor retried every 30 s without a restart storm; `pss status` showed `NOT CONNECTED (last heard 25 s ago)`, then `ok` once the mic was back | `eval/mic-unplug-*` (note: the two file names are swapped) |
| Mic unplugged 10 min during the soak | **TODO** (during the soak) | | |
| `kill -9` of `camd` | `kill -9` of the running `camd` with the service up (Pi, 2026-12-02 20:07:53); once, `camd` only | Supervisor saw it at once and restarted it after its 1 s backoff; `camd` was reconnected to the hub **1.19 s** after the kill; next heartbeat `camd=ok` | `eval/kill9-camd-2026-12-02.txt` |
| PIR unplugged | **Not run** (test cut, DESIGN.md Section 0) | Predicted from the code, untested: the line has a pull-up, so it reads high, i.e. motion that never ends (Section 10) | `src/capture/pir/pird.c:85` |
| Camera burst fails | Tested with a stand-in camera script that fails (`tests/test_e2e.c`); not injected on the Pi | Event kept, tagged `no-images` | `make test` |
| Power cut mid-write | **TODO** on the Pi if time. Covered by tests: torn tail truncated, bad CRC stops recovery, open entry without close marked `interrupted`, `.tmp` clips deleted (`tests/test_store.c`) | | `make test` |
| Supervisor killed | **TODO** if time | | |
| Disk near full | Tests only: quota evicts the oldest clips (`tests/test_store.c`) | | `make test` |

Example log excerpt (mic unplug, `eval/mic-unplug-stat-2026-12-01.txt`):
```
18:31:38.196 micd: snd_pcm_readi: No such device; exit 3
18:31:38.204 hub: micd disconnected (EOF)
18:31:38.204 sup: micd exited 3 (device gone), retry in 30000ms
18:32:08.358 sup: micd exited 3 (device gone), retry in 30000ms
18:33:08.872 micd: start pid=1776 device=plughw:CARD=Snowball 44100 Hz mono
```

Log excerpt (`kill -9` of `camd`, `eval/kill9-camd-2026-12-02.txt`):
```
20:07:53.572 hub: camd disconnected (EOF)
20:07:53.572 sup: camd killed by signal 9, restart #1 in 1000ms
20:07:54.757 sup: started camd pid 2455
20:07:54.758 hub: camd connected (pid 2455)
20:08:29.064 hub: hb: up=126s pird=ok camd=ok micd=ok ...
```

## 6. Finding: phantom PIR pulse every 121 s

During the trials, GPIO17 received a 0.46 s pulse (the same width as every
real PIR pulse on this sensor) **every 121.000 s, to the millisecond**, with
nobody moving (`eval/trials-log.txt`; all 10 "empty room" MOTION events,
#53-#62, are these pulses). The rhythm did not change when the service was
restarted at about 19:40:46, and one pulse arrived during `pird`'s 60 s
warm-up, so it does not come from our code; nothing in our code runs on a
121 s timer. Of the 48 pulses expected from 19:39 to 21:14, 34 are in the
log, each within 0.1 s of the 121 s timing; 7 fall in a gap in the saved
log (19:46:33-19:57:32) and 7 during trials where real motion was already
happening. It caused both false alerts in Section 1.

**Check on the Pi** (Owen, 2026-12-02, `eval/pir-tick-summary.txt`, raw
`gpiomon` captures in `eval/pir-tick-gpiomon-*.txt`). We watched GPIO17
with `gpiomon` for 5-minute runs, nobody in front of the PIR, changing one
thing at a time:

| Run | Condition | Pulses |
|---|---|---|
| 1 | Our system stopped | yes, 121 s apart |
| 2 | + PIR dome covered | yes, 121 s apart |
| 3 | + USB mic unplugged | yes, 121 s apart (last 18:34:08) |
| 4 | + Wi-Fi radio off (18:37:48) | none |
| 5 | Wi-Fi on again (scanning), mic out | none |
| 6 | After a reboot, Wi-Fi on, mic in (2 runs) | none (one stray pulse, not on the 121 s rhythm) |
| control | hand waved in front | 5 pulses: the PIR works |

This rules out our software, heat or light in the PIR's view, and the mic;
the Pi's system journal shows nothing at any pulse time. The pulses
stopped between 18:34 and 18:40, a window that contains the Wi-Fi radio
being switched off, but switching it back on did not bring them back. So
the source is **outside our program and not identified**: either the
radio toggle reset something a reboot did not re-create, or a source
outside the Pi stopped at about the same time. (Two runs meant to test
"Wi-Fi on" were invalid: our service was running and held GPIO17, so
`gpiomon` could not open it.) The soak log monitors for a return: `pird`
logs every edge, so single 0.46 s pulses ~121 s apart would show.

## 7. Storage (mechanism D)

Fsync discipline as built: an ENTRY's open record and every arm change are
appended and `fdatasync`ed at once; an event's close is synced when it
ends; stats are written and synced once a minute; clips go through tmp →
fsync → rename → fsync dir. Recovery is tested in `tests/test_store.c`
(list in Section 5). **TODO: power pulls on the Pi** (DESIGN.md Section 9
planned 20; if not run, it is listed as cut with its reason), **bytes
written per day** from the soak.

## 8. The 48-hour soak

**TODO:** start and end time, build commit, the hourly soak lines (raw log
in `eval/`), the 10-minute mic unplug during it, final event counts and
restart counts, RSS/CPU plot (Section 4).

## 9. Memory safety

`make asan` (AddressSanitizer + UBSan) and `make memcheck` (valgrind) are
clean on the lab machines for every test binary (2026-12-01), and `make
asan` passes on the Pi with no reports (2026-12-02; output not saved).

**What `make asan` does not cover:** the real `pird` and `micd`. The test
programs are `hub`, `camd`, `pss`, `supervisor` and a fake child
(`Makefile:90`); the end-to-end test plays `pird` and `micd` itself over
the hub socket. So on the Pi we also ran the **whole system built with
sanitizers** (`-fsanitize=address,undefined -fno-sanitize-recover=all`,
no code change) under the sanitized supervisor, data in /tmp, for 3 min
12 s (2026-12-02 19:58:30-20:01:42, `eval/asan-live-pi-2026-12-02.txt`).
It exercised the PIR (16 edges forwarded), the arm button (1 press),
sounds, and a mic unplug and replug (`micd` exit 3, restarted at
20:01:13). Stopped with SIGTERM: every daemon and the supervisor logged
exit 0, so LeakSanitizer ran at exit. **No sanitizer reports.** It was a
short run; the 48 h soak runs the normal build.

## 10. Limitations

Closing the loop on DESIGN.md Section 8:
- **A fixed 5 s window between motion and sound.** A door opened and a
  person stepping into the PIR's view more than 5 s later is logged as
  MOTION only (trial 4: 5.35 s).
- **Some door sounds fail the decay rule.** In tuning, many door sounds
  scored 8-28 (above `K_imp`) but fell only 5-9 dB within 140 ms, short of
  the 10 dB required. A smaller requirement might help; we did not change
  an algorithm we had not re-tested.
- **Coughs count as door sounds** (scores 7-42, overlapping doors).
  Raising `K_imp` lost doors without separating coughs, so we kept 6.
- **Far or quiet talking is not counted as voice.** Fan and music each
  counted as voice once, when they started, and were then learned into the
  background.
- **Untested:** air conditioning (no control in the room), fan-blown
  curtains (no fan), any room but ours; hotel acoustics will differ.
- **Phantom PIR pulses** (Section 6) can turn a hallway sound into a false
  ENTRY. Their source was not identified; they stopped on Dec 2 and our
  system has no defence against them if they return (it cannot tell a
  real PIR pulse from a fake one of the same width).
- **An unplugged PIR is not detected, and was not tested** (test cut).
  From the code, the pin's pull-up would read as motion that never ends,
  so an open event would not close. Loose PIR jumpers were seen on Nov 13,
  so this can happen.
- **Images, not video:** the camera starts only once motion and sound have
  both been seen, so the first seconds of an entry can be missed, and a
  burst gives 18-19 of the 20 frames asked for.
- **Cut features** (DESIGN.md Section 0): no phone page, no audio clips, no
  `OFFLINE` spans or RTC check in the output, no LED.
- **The button is not authentication:** anyone who finds it can disarm.

## 11. Reproducing these results

`make test` reproduces the storage, fusion, arm and supervisor behaviour
above on any Linux machine. The Pi numbers come from the logs in `eval/`;
`journalctl -u pss` on the Pi gives the same lines for a new run, and
`hub --tune` (DONEXT.md) gives the sound scores used in tuning.
