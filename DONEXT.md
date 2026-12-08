# DONEXT: where we stopped (2026-12-01, end of day)

## FOR OWEN: STATE ON TUE DEC 8, EVENING (Bryan) READ FIRST
M5 is due **Wed Dec 9**. `git pull` first.

**Done by Bryan today (all pushed):**
- EVALUATION.md is **final, no TODOs** (`71048ab`): soak 2 (Section 8),
  footprint table + plot `eval/soak2-rss-cpu.svg` from the 48 `soak:` lines
  (Section 4, drawn by `tools/soakplot.py`), IRQ vs. poll (Section 3),
  loaded latency (Section 2), soak mic unplug + real power cuts (Section 5),
  phantom pulses absent all soak (Section 6), washer-held entries
  (Limitations). Note: idle/loaded latency percentiles were recomputed
  with nearest-rank for all rows, so they differ 1-4 us from your table
  above (idle p90 28 / p99 36; loaded p90 42 / p99 46). Same raw data.
- DESIGN.md Section 0: **power pulls CUT** (Bryan's decision; evidence =
  tests + 5 real power cuts with an open ENTRY, all kept as `interrupted`),
  IRQ vs. poll method change recorded, "not final" TODO removed.
- README.md Section 3 step 5: the persistent-journal drop-in.
- PROBLEM.md revised to match what was built (`4f84f7c`).
- Bryan's REFLECTION.md complete, PROMPTLOG.md complete, transcripts copied.

**Still to do:**
1. **Owen: your own PROMPTLOG.md and REFLECTION.md.** They are required
   per partner (6-10 episodes; 1 page) and are **not in the repo**: only
   `CLAUDE-TRANSCRIPTS/bryan-rosas/` has them. If they are written, push
   them to `CLAUDE-TRANSCRIPTS/Owen-Pendleton/`. Copy your latest
   transcripts there too.
2. **Both, together: create the submission file** (one .zip or .tar of the
   repo **including `.git`**, no squash; 90 commits on Dec 8). Only after
   Owen's last push; Bryan wants to do this with Owen present.
3. Rehearse the demo (mic unplug, live modification).

## SOAK 2 RESULTS (Owen, Tue Dec 8) READ FIRST
Raw files (unedited, `1c0b001`): `eval/soak2-journal-2026-12-05.txt` (pss),
`eval/soak2-journal-all-2026-12-05.txt` (whole system),
`eval/soak2-boots-2026-12-05.txt`, `eval/soak2-events-all-2026-12-05.txt`,
`eval/soak2-mic-unplug-2026-12-06.txt` (whole journal 22:20-23:10 Sun).
Build `81c8260`. **The journal survived this time.**
- **Start (Pi clock): Sat 2026-12-05 22:47:20.839** `sup: start pid=737`
  (boot 22:47:18). Owen's phone said 22:48:35: the Pi's clock and the phone
  differ ~75 s; the journal is the record. **Window saved: S = 22:47:20 to
  U = Mon 22:50:00** (48 h + 2 min 40 s, so it includes the 48 h `soak:` line:
  the hourly lines drift ~7 s over the soak, `supervisor.c:543` schedules
  "now + 3600 s"). Owen unplugged ~00:20 Tue (last journal entry 00:17:36).
- **48 `soak:` lines**, Sat 23:47:21 (`up=3600s`) to Mon 22:47:27
  (`up=172806s`). One boot, supervisor pid 737 throughout.
- **RSS across all 48 lines (kB, min-max):** hub 1808-1808, camd 1584-1584,
  pird 1648-1648, micd 3904-3936, supervisor 1616-1632. **Max drift 32 kB.**
  fds: hub 16-17, camd 7, pird 9, micd 9, supervisor 10-11.
  micd has 47 entries: it was down (unplug) at the Sun 22:47:2x line.
- **Restarts:** hub, camd, pird 0. micd 22, all from the injected fault.
- **Mic unplug (injected fault), exact, from the journal:** 22:36:37.392
  `hub: micd disconnected (EOF)` and `sup: micd exited 3 (device gone),
  retry in 30000ms`; kernel `USB disconnect` 22:36:37.394. Retried every
  30 s (22 starts, pids 9646-9723, each exit 3). Replug: kernel `new
  full-speed USB device` 22:47:33.654; `started micd pid 9723` 22:47:42.839,
  which stayed up to the end. **Out 10 min 56 s; back 9.2 s after replug**
  (the retry timer). PIR and camera unaffected.
- End of soak (Mon 22:47:18 heartbeat): events=478, bursts=37, cam_fail=0,
  all sensors ok. 21 GB free.
- Screen photos of every step (IMG_4268-4272): `eval/soak2-end-{boots,start,
  checks,soak-lines,mic-unplug}-photo.jpg`. `checks` shows the first
  `grep -c` = 47 (U was 22:47:20); `soak-lines` shows a re-save typo
  (`-u -pss`, empty file), both redone before commit `1c0b001`.
- **For Bryan:** EVAL Section 8 and the Section 4 RSS/CPU plot from the 48
  `soak:` lines; Section 5 soak mic row from the lines above. DESIGN.md
  Section 9 "flat RSS (< 1 MB drift)": **met** (max 32 kB). Soak 1 stays as
  the supporting run.

## SOAK 2 RUNNING (Owen, Sat Dec 5) DONE, see results above
- **SOAK 2 START: Sat 2026-12-05 ~22:48 MST** (phone time at plug-in,
  laundry room; Owen's note says "~", so take the exact time from the journal
  and BOOT record at the end). Build `81c8260`, no `make` since soak 1
  (`git diff 81c8260 HEAD -- src deploy Makefile tests` empty at `00d750e`).
  Armed at the desk, headless, WiFi off.
- **Start checks:** commit `00d750e` "soak 2 start checks" appended them to
  the END of `eval/journal-persist-check-2026-12-05.txt` (the line
  "Sat Dec 5 10:33:43 PM" onward), not to a separate soak2 file (`F` still
  held the old name). Left in place, unedited. They show: pss enabled, time
  correct (RTC on UTC), 2 boots, `/var/log/journal/300fcb4b...` present, 21 GB
  free. **`pss status` was not captured before the start.**
- **Journal is persistent now** (`/etc/systemd/journald.conf.d/99-pss-persistent.conf`,
  verified across a reboot, `bb856ea`). The hourly `soak:` lines will survive.
- **Mic unplug (injected fault): Sun Dec 6, ~22:48** (24 h mark). USB mic only,
  10 min, write down unplug and replug times, **do NOT press the button**.
- **End: unplug no earlier than Mon 2026-12-07 23:05** (start + 48 h 15 min,
  rounded up because the start is approximate). At the desk it boots ARMED;
  disarm with the button while watching `build/pss status`. Then, WiFi still
  off, save unedited:
  ```sh
  cd ~/pss
  journalctl --list-boots | tail -4         # find soak 2's boot (~22:48 Sat to ~23:05 Mon)
  journalctl -u pss -o short-precise --since "2026-12-05 22:40:00" --until "2026-12-07 23:10:00" | head -3
  ```
  Read the first lines for the real start (first `sup:` start / hub `boot #` line).
  Set S to that time and U = S + 48 h exactly, then:
  ```sh
  S="2026-12-05 22:48:00"; U="2026-12-07 22:48:00"   # replace with the real start
  journalctl -u pss -o short-precise --since "$S" --until "$U" > eval/soak2-journal-2026-12-05.txt
  journalctl -o short-precise --since "$S" --until "$U" > eval/soak2-journal-all-2026-12-05.txt
  journalctl --list-boots > eval/soak2-boots-2026-12-05.txt
  df -h / >> eval/soak2-boots-2026-12-05.txt
  build/pss events --all > eval/soak2-events-all-2026-12-05.txt
  grep -c "soak:" eval/soak2-journal-2026-12-05.txt   # expect 48
  ```
  Check: the journal files are NOT "-- No entries --"; the first lines are near
  the start; the last lines reach U; 48 `soak:` lines. Then `sudo nmcli radio
  wifi on`, `git pull`, add the 5 files, commit `M5: soak 2 logs (raw)`, push.
- Afterward (Bryan): EVAL Section 8 and the Section 4 RSS/CPU plot from the
  48 `soak:` lines; Section 5 soak mic row from soak 2's journal (exact
  `micd exit 3` / restart lines); soak 1 stays as the supporting run.

## SOAK 1 RESULTS (Owen, Sat Dec 5)
Raw files (unedited, `8a941a5` + `3989788`): `eval/soak-events-2026-12-03.txt`
(`pss events`), `eval/soak-events-all-2026-12-03.txt` (`pss events --all`:
plus the hub's per-minute stats records), `eval/soak-boots-2026-12-03.txt`,
`eval/soak-journal-diag-2026-12-05.txt`, `eval/soak-mic-unplug-2026-12-04.txt`
(Owen's note only). `eval/soak-journal-2026-12-03.txt` and
`eval/soak-journal-all-2026-12-03.txt` say only `-- No entries --` (below).

**THE JOURNAL WAS LOST. The hourly `soak:` lines (RSS, CPU, fds, restarts
per process) do not exist anywhere.** `/var/log/journal` is empty, mtime Dec 4
2025: journald never wrote a `<machine-id>` folder there, so the journal was
RAM-only all soak and was wiped at the end-of-soak power cut. `--list-boots`
shows one boot (Sat 18:56:33, at the desk). This contradicts the Dec 3
"practice power cycle: 2+ boots" check. **Cause found (Dec 5,
`systemd-analyze cat-config`, photo IMG_4256):** Raspberry Pi OS ships
`/usr/lib/systemd/journald.conf.d/40-rpi-volatile-storage.conf` with
`Storage=volatile`, which overrides the default `auto`, so creating
`/var/log/journal` (Dec 2 step 4) did nothing. Fix: an `/etc` drop-in
`/etc/systemd/journald.conf.d/99-pss-persistent.conf` with `Storage=persistent`
(loads after `40-`). README setup should get this step too. Not recoverable
for soak 1. Saved Dec 5 before any change: `eval/journal-desk-boot-2026-12-05.txt`
(4358 lines, the desk boot after the soak).

**What the event store proves** (hub-written, synced, survived the power cut):
- **Ran 48 h 46 min with no hub restart:** BOOT #41 Thu 2026-12-03 18:05:53
  (12 s after plug-in) to BOOT #42 Sat 2026-12-05 18:56:35 (at the desk).
  The hub writes BOOT at every start (`hub.c:write_boot`); its counters never
  reset. Owen unplugged ~18:52 Sat (after the 18:20:41 earliest end).
- **2,901 per-minute stats records**, Thu 18:05:58 to Sat 18:52:04, **no gap
  over 75 s** (period ~61 s).
- **PIR and camera alive in every record.** Mic offline only during the
  test. **0 camera failures**, 16 bursts, 249 PIR edges over the soak.
- **Mic unplug (injected fault), Fri Dec 4**, from `mic_frames` (~3,050/min):
  minute ending 18:04:01 = 1,547 frames and mic offline (**unplugged ~18:03:30**);
  18:05-18:13 = 0 frames; minute ending 18:14:09 = 97 frames and mic ok (**back
  ~18:14:07**). **~10.6 min.** Owen's paper times ~18:03 / ~18:14. ENTRY #360
  18:01:45 = Owen walking in; MOTION #361 18:13:39 tagged `[audio-offline]`
  (detection kept running on PIR + camera). No SOUND events 18:01-18:17.
  Exact `micd exit 3` / restart lines were journal-only: lost.
- **Arm state:** ARMED all soak; re-armed itself 30 s after each entry; came
  back ARMED after the final power cut; disarmed at the desk 18:57:13.
  ENTRY #538 Sat 18:52:16 `[interrupted (power lost)]` = Owen ending the soak
  (the interrupted-entry record works).
- **Entries, all real people, 0 false ENTRY alarms:** Thu 18:06:30 #65 (Owen
  leaving after plug-in); Fri 08:56 #262, 10:29 #269, 12:16 #280, 12:17 #281,
  14:45 #321 (roommates; the Pi was in the **laundry room**); Fri 18:01 #360
  (mic test); Sat 18:52 #538 (end). **Missed entries: unknown** (no log of
  roommates' visits), so no recall claim from the soak.
- **Fri 01:50:47 MOTION #157** (6 edges, no counted sound, so no ENTRY):
  unexplained unless a roommate was in there.
- **465 SOUND events** (78 Thu, 283 Fri, 104 Sat; ~10/h): washer, dryer,
  household. None became a false ENTRY by itself.

**Finding / limitation: ENTRY #269 lasted 84 min 55 s** (Fri 10:29:25 to
11:54:20). A roommate was doing laundry. A counted sound keeps an open event
alive like motion does (`src/hub/hub.c:359-360`; closes after 30 s of neither).
PIR edges by minute: 95 to 123 (10:29-10:38, loading), 123 to 143 (~10:50-10:58),
**no edges 10:58-11:38 (40 min, nobody moving)**, 143 to 157 (~11:40-11:48).
So the washer's sounds held the event open. Consequence: while a machine
holds an event open, a second person walking in is folded into it and gets
**no new ENTRY report** (they do get photos: motion re-bursts, bursts 4 to 9).
For EVAL Limitations. Not fixed (code freeze).

**For Bryan (EVAL):**
- Section 5 "Mic unplugged 10 min during the soak" row: from the above.
- Section 8: start/end, build `81c8260`, no restart, 2,901 records with no gap,
  mic fault, events. The hourly soak lines and RSS/CPU plot **can't be made
  from soak 1.**
- Section 4 / DESIGN.md Section 9 "Resource footprint: flat RSS (< 1 MB drift),
  plotted": **unproven by soak 1.** The spec: "A device that leaks for 48 hours
  and happens not to die has not passed the soak." Soak 1 shows it didn't die,
  not that it didn't leak.

**Decision needed (Owen + Bryan): rerun the soak (soak 2)?** Recommendation:
yes, if the journal is fixed and verified first. Due Wed Dec 9: a start by Sat
night or Sun morning ends Mon night or Tue morning. Order: (1) ~~IRQ vs. poll~~
DONE; (2) ~~`git checkout deploy/pss.conf`~~ DONE; (3) journal persistence:
~~fix~~ DONE Dec 5 (drop-in written, `/var/log/journal/300fcb4b...` exists);
still to do: verify with a real reboot:
`ls /var/log/journal/` shows a `<machine-id>` folder and
`journalctl --list-boots` shows 2+ boots; (4) same build `81c8260`, same
procedure as soak 1 (arm at the desk, headless, mic unplug at 24 h). Keep soak 1
in `eval/` either way: it's still evidence of 48 h without a restart and of
the fault. If no rerun: soak 1 plus a short measured footprint run (e.g. 1-2 h,
`soak:` lines saved before shutdown), labeled honestly as not 48 h.

## IRQ vs. POLL: DONE (Owen, Sat Dec 5, method (c), build `81c8260`)
Raw (`0a9a42e`): `eval/irq-vs-poll-{irq,poll}-{idle,load}.txt` (pird
`date`, VmRSS, `/proc/<pid>/stat` fields 14+15 at start and end),
`eval/irq-vs-poll-{irq,poll}-journal.txt`. Photos of every step:
`eval/irq-vs-poll-*-photo.jpg`. System disarmed (no bursts); ~10 hand waves
per run, then out of view; load = `stress-ng --cpu 4 --timeout 600s`.
**Two raw start/end files were overwritten by typos** (run 1 by run 2's
`F+` typo, run 3's start lines by `>` instead of `>>`). Those lines are
transcribed from the photos, marked TRANSCRIBED in the files; the photos
are the originals.

**CPU** (ticks = 10 ms; user+sys summed: the kernel's user/sys split is
estimated and shifted between runs 3 and 4, the sum is exact):

| Run | Mode | Load | Window | Ticks | CPU % of a core | RSS |
|---|---|---|---|---|---|---|
| 1 | IRQ | idle | 20:00:27-20:13:21 (774 s) | 1 | ~0.001 % | 1664 kB flat |
| 2 | IRQ | stress-ng | 20:17:15-20:29:30 (735 s) | 0 | < 0.002 % | 1664 kB flat |
| 3 | poll 10 ms | idle | 21:21:06-21:51:54 (1848 s) | 224 | 0.12 % | 1648 kB flat |
| 4 | poll 10 ms | stress-ng | 21:57:16-22:11:49 (873 s) | 119 | 0.14 % | 1648 kB flat |

Polling costs ~100x the CPU of IRQ (100 wakeups/s, ~12 us each, whether or
not anything happened); both tiny. Runs are 12-31 min, not exactly 10 (the
end line was typed late); % uses the real window.

**IRQ latency** (`pird: edge ... lat=..us`, edge-to-userspace, rises and
falls), split by run window:

| | n | min | p50 | p90 | p99 | max | mean (us) |
|---|---|---|---|---|---|---|---|
| IRQ idle (run 1) | 64 | 12 | 21 | 27 | 32 | 36 | 21.8 |
| IRQ + stress-ng (run 2; all edges 20:18:18-20:20:34, inside the load) | 34 | 28 | 35 | 41 | 45 | 46 | 35.9 |

Load raised the median ~14 us; worst case stayed under 50 us. (The trials'
IRQ numbers, n = 1358, had max 1305 us: tune mode on and a different day.)
21 more `lat=` lines in the file fall between runs and are excluded.
**Poll latency: bounded, not measured** (0-10 ms + read time; pird logs
`(poll)` with no timestamp, `pird.c:191-196`). Poll runs logged 58 and 46
`(poll)` edges, so the PIR was detected in poll mode. Poll mode confirmed:
`pird: polling every 10 ms` at 21:15:54 (restart). Back to IRQ afterward
(`git checkout deploy/pss.conf`, restart).

**For Bryan:** EVAL Section 3 (method, data, conclusion from the above),
Section 2 loaded-latency row; DESIGN.md Section 0 "Measurements still to
settle" and Section 9 B rows (method (c); loopback cut); PROBLEM.md:36-37
("head-to-head ... latency and CPU": latency is head-to-head only as bound
vs. measured).

**Footprint bonus:** the journal now keeps `soak:` lines. One saved in
`eval/irq-vs-poll-irq-journal.txt` (20:56:40, up 2 h, disarmed, idle):
hub 1792 kB / 3140 ms CPU, camd 1568 kB / 40 ms, pird 1664 kB / 70 ms,
micd 3920 kB / 20570 ms, supervisor 1616 kB / 360 ms; 0 restarts. A data
point, not a substitute for soak 2.

## SOAK 1 RUNNING (Owen, Dec 3) DONE, see results above
- **SOAK START: Thu 2026-12-03 18:05:41 MST** (phone time at plug-in, other
  room). Build `81c8260`. Armed at the desk, headless, WiFi off, no Ethernet.
- Before moving: all checks passed. RTC kept correct time with the Pi
  unplugged overnight and no network; practice power cycle OK.
- The soak started Thursday, not Wednesday, so the dates below shift by a day:
  - **Mic unplug (injected fault): Friday Dec 4, ~18:00** (24 h mark); 10 min. Write
    down unplug and replug times. Do NOT press the button.
  - **End: unplug no earlier than Sat 2026-12-05 18:20:41** (start +
    48 h 15 min). At the desk it boots ARMED; disarm with the button while
    watching `build/pss status`. Then save, unedited:
    ```sh
    cd ~/pss
    S="2026-12-03 18:05:41"; U="2026-12-05 18:05:41"
    journalctl -u pss -o short-precise --since "$S" --until "$U" > eval/soak-journal-2026-12-03.txt
    journalctl -o short-precise --since "$S" --until "$U" > eval/soak-journal-all-2026-12-03.txt  # kernel USB lines, undervoltage, reboots
    journalctl --list-boots > eval/soak-boots-2026-12-03.txt
    df -h / >> eval/soak-boots-2026-12-03.txt
    build/pss events > eval/soak-events-2026-12-03.txt   # from the event store, not the journal
    ```
    Check: first lines near 18:05:41 Thu (later = journal rotated, note it);
    last lines reach 18:05:41 Sat. Then `sudo nmcli radio wifi on`,
    `git pull`, add the 4 files, commit `M5: soak logs (raw)`, push (or copy
    by USB stick).
  - Start file name: `eval/soak-start-2026-12-03.txt` (not 12-02).
  - IRQ vs. poll runs after the soak ends (Sat evening or Sun Dec 6).
    **Demo signup closes Sun Dec 6.**

Read CLAUDE.md, M4-Status.md and this file before starting. `git pull` first.
M5 is due **Wed Dec 9**; demos Dec 9-16 in CSB120. **Demo signup closes
Sun Dec 6** (link in the TPD3 announcement).

## WHEN OWEN PUSHES: what each result unlocks (Bryan's session)
Strike each line when done. "EVAL" = EVALUATION.md.

| Owen's result | Then update |
|---|---|
| ~~**Phantom tick, corrected**~~ **DONE** (Dec 2, from `eval/pir-tick-summary.txt`) | ~~EVAL Section 6 and Limitations; trials-matrix; PROMPTLOG episode 3 facts~~. **Still open:** Bryan replaces "Pi check isn't finished yet..." in his episode 3 judgment; Wi-Fi state decided together at soak start (Owen suggests off) |
| ~~**IRQ vs. poll**~~ **DONE** (Dec 5, see "IRQ vs. POLL: DONE"). AFTER the soak (Owen, Dec 2). Must need NO code change (soaked build = submitted build), i.e. the bound+CPU method with the existing poll mode; a loopback method needing new pird code would have had to land before the freeze | EVAL Section 3 (method, data, conclusion) and Section 2 (latency under load); DESIGN.md Section 0 "Measurements still to settle" and the Section 9 B rows |
| ~~**kill -9** (camd)~~ **DONE** (Dec 2) | ~~EVAL Section 5 row + log excerpt; DESIGN.md Section 6 line matches~~. Only camd, once: listed as reduced in DESIGN Section 0 (Bryan, Dec 2). Optional if Pi time: kill pird/micd/hub once each before the soak |
| ~~**`make asan` on the Pi**~~ **DONE** (Dec 2) | ~~EVAL Section 9~~ (incl. the live sanitized run, since `make asan` doesn't cover real pird/micd) |
| ~~**README blanks**~~ **DONE** (Dec 2) | ~~re-read README.md~~: no [CONFIRM] left. apt list still not checked against the Pi |
| ~~**PIR unplug**~~ **CUT** (Owen, Dec 2) | ~~EVAL Section 5 row and Limitations; DESIGN.md Section 0, Section 6 PIR row, Section 9 row~~ |
| **Power pulls** (if run, or cut) | EVAL Sections 5 and 7; DESIGN.md Section 0 and Section 9 |
| ~~**Soak started**~~ **Soak 1 ENDED** (Dec 5; journal lost, see "SOAK 1 RESULTS") | EVAL Section 5 soak mic row and Section 8 from the event store; idle footprint (EVAL Section 4) needs soak 2 or a short run |

When the last of IRQ/poll and power pulls is settled: remove the
TODO in DESIGN.md Section 0 ("this document is not final").

## SOAK PLAN CHANGED: headless, in another room (Owen, Dec 2) READ FIRST
The soak runs the way a real install would: the Pi is moved to a room with
no monitor and no network (WiFi off, likely no Ethernet), plugged in, and
left alone. Nobody runs commands on it until Friday. This replaces steps
5-9 of the checklist below; steps 1-4 are done.

**Done so far (Dec 2 evening):**
- Step 1: lab machine green at `6396693` (`make`, `make test`, `make asan`,
  `make netcheck` all pass). Pi: ASan live run of all daemons, clean.
- Step 2/3: **soak build = `81c8260`** on the Pi; code identical to
  `6396693` (only `eval/asan-pi-2026-12-02.txt` and DONEXT changed in
  between). Clean tree (`t.wav`, `t2.wav` moved out of the repo), then
  `make clean && make`.
- Step 4: persistent journal set up. The `nohup journalctl` second copy
  is **dropped**: it would not survive the move's power cycle. The
  persistent journal is the record.
- **WiFi: off** (`sudo nmcli radio wifi off`, persists across reboots).

**Key fact (code, `src/analysis/arm.h:17-19`):** the arm state survives a
power cut: ARMED comes back ARMED, DISARMED comes back DISARMED. The button
toggles and there is no LED, so **arm it at the desk with the screen, and
never press the button blind.**

**Before moving (at the desk, with the monitor):**
1. Checks: `systemctl is-enabled pss` = enabled (starts at boot);
   `timedatectl` = correct time with RTC set (no network there, so the RTC
   is the only clock); `ls /var/log/journal` exists; `df -h /` has GB free;
   `nmcli radio` = WiFi disabled.
2. Practice power cycle, disarmed: `sudo shutdown -h now`, wait for the
   green light to stop, unplug, replug, wait 2 min, log in:
   `build/pss status` all ok; `journalctl --list-boots | tail -3` shows 2+
   boots; `nmcli radio` still off.
3. Arm at the desk: **cover the PIR dome** (folded cloth) so it doesn't log
   an entry, press the button, `sleep 65; build/pss status` = **ARMED**,
   then `sudo shutdown -h now` with the dome still covered. Uncover after.

**In the other room:**
4. Plug in, **write down the time = SOAK START**. Do NOT press the button.
   Leave within ~1 min (boot + 60 s PIR warm-up gives ~90 s).

**Thursday: required injected fault.** Walk in, unplug the USB mic, write
down the time; plug it back in 10 min later, write down the time. Walking
in records an ENTRY with photos: fine, realistic. **Do NOT press the
button** (it would disarm and stay disarmed); it re-arms itself after 30 s.
The journal gives exact times (`usb ... disconnect`, `micd ... exit 3`,
`sup: micd exited 3`, restart); the "`pss status` at start, middle, end"
snapshots come from the hub heartbeat lines (`micd=...`) instead.

**Friday: end.** Do NOT press the button. Just unplug it **at least
48 h 15 min after SOAK START** (a power cut can lose the journal's last few
minutes; the margin keeps a full 48 h). At the desk it boots still ARMED
and will log an entry once the PIR warms up: harmless (logs are cut at the
48 h mark); to keep it quiet, disarm with the button while watching
`build/pss status`. Then save, with `--since` SOAK START and `--until`
SOAK START + 48 h: `journalctl -u pss -o short-precise` (full soak
journal), the boot list, and `build/pss events`, copied into `eval/`
**unedited**. The start file (`eval/soak-start-2026-12-02.txt`) is written
then too, from the journal (first `soak:` line = step 8).

## SOAK START CHECKLIST (both, at the Pi, tonight Dec 2)
The 48 h soak is "the test suite of last resort" (CLAUDE.md) and the build
we demo. A bad start costs two days, so do every step, in order, and paste
the output of each into `eval/soak-start-2026-12-02.txt`.

**Before: code freeze.** Everything that changes code (Owen's IRQ/poll
method if it needs a pird change) is merged and pushed first. After step 2,
**no code changes until the soak ends** (docs and `eval/` files are fine).

1. **Lab machine (Bryan): green state.** `git pull`, then `make && make test
   && make asan && make netcheck` all pass. Owen: `make asan` on the Pi too.
2. **Record the freeze commit:** `git log --oneline -1`. This exact commit
   is the soak build and the demo build.
3. **Pi: same commit, clean tree, fresh build.**
   ```sh
   cd ~/pss          # or wherever the Pi's clone is
   git status        # must say "nothing to commit"; if deploy/pss.conf
                     # still has --tune: git checkout deploy/pss.conf
   git pull && git log --oneline -1    # must match step 2
   make
   ```
4. **Make sure the logs survive 48 h.** Last night's journal entries were
   gone (`eval/pir-tick-journal.txt`: "-- No entries --"), so check:
   ```sh
   journalctl --list-boots | tail -3   # only 1 boot listed = journal is NOT kept
   ```
   If only one boot is listed, make it persistent (one time):
   ```sh
   sudo mkdir -p /var/log/journal
   sudo systemd-tmpfiles --create --prefix /var/log/journal
   sudo systemctl restart systemd-journald
   ```
   **And keep a second copy regardless** (survives journal rotation):
   ```sh
   nohup journalctl -u pss -f -o short-precise > ~/soak-2026-12-02.log 2>&1 &
   ```
5. **Restart the service on the new build** (this is the soak start):
   ```sh
   sudo systemctl restart pss
   date                               # write down: SOAK START
   systemctl status pss | head -5     # active (running)
   ```
6. **Check it after 60 s** (PIR warm-up): `build/pss status`. All four
   lines ok (System running, Motion, Camera, Microphone).
7. **Arm it** (team decision; recommended: armed, so the soak runs the
   system doing its real job, including camera bursts and the clip quota):
   press the button, `pss status` shows EXIT_DELAY, then ARMED after 60 s.
8. **Wait for the first hourly soak line** (1 h after step 5):
   `journalctl -u pss | grep "soak:" | tail -1`. If it's there, the soak
   is recording. Paste it into the start file.
9. **Commit `eval/soak-start-2026-12-02.txt`** (`M5: soak started`) and
   write the start time and commit at the top of DONEXT.md.

**Wi-Fi:** keep the radio in whatever state Owen's tick test ends up
recommending, and write that state in the start file.

**During the soak, do NOT:** restart the service, reboot, unplug anything
except the planned mic test, run `make` on the Pi, or `git pull` on the Pi.
Looking is fine: `pss status`, `pss events`, `journalctl`.

**Thursday: the injected fault (required).** Someone at the Pi: unplug the
USB mic for **10 minutes**. Save `pss status` at the start, middle and end,
and the journal lines (`micd ... exit 3`, `sup: micd exited 3 ...`, the
restart when it's back) into `eval/soak-mic-unplug-2026-12-03.txt`.
Write the exact unplug and replug times. (The PIR and camera: never.)

**Friday evening (48 h after start): end and save.**
```sh
date
journalctl -u pss --since "<SOAK START>" -o short-precise > ~/soak-journal-full.log
build/pss events > ~/soak-events.txt
```
Copy `~/soak-2026-12-02.log`, `~/soak-journal-full.log` and
`~/soak-events.txt` into `eval/` **unedited** (the spec: "raw, unedited
logs"). Bryan's session then writes the soak section and the RSS/CPU plot
in EVALUATION.md from the hourly `soak:` lines.

## FOR OWEN (Dec 2): fill in the README blanks (about 5 min, at the Pi)
Bryan's session wrote README.md (setup from a blank Pi, wiring, build,
use). It has 3 spots marked **[CONFIRM: ...]** plus a package list that
nobody has checked against our Pi. You don't need to remember anything:
the Pi has the answers. Owen, paste this section to your Claude.

**1. On the Pi, run these and save the output:**
```sh
zgrep -h "Commandline: apt" /var/log/apt/history.log*   # every apt install ever run
cat /etc/os-release | head -3                          # OS release
grep -i -E "ov5647|camera" /boot/firmware/config.txt   # camera config lines
pkg-config --modversion libgpiod                       # must be 2.0 or higher
```
If the first command prints little or nothing (old logs get deleted), run
this instead:
```sh
apt-mark showmanual | grep -E "gpiod|asound|alsa|rpicam|libcamera|build-essential|pkg-config|git"
```

**2. Look at the Pi board:** which connector is the camera ribbon in? The
two connectors are printed **CAM/DISP 0** and **CAM/DISP 1** on the
board. Look only; **do not unplug the ribbon** (never with power on).

**3. Fix README.md with the answers** (Claude: edit only README.md):
- Section 2, camera: replace `[CONFIRM: which connector, CAM0 or CAM1?]`
  with the connector from step 2, e.g. "Use the CAM/DISP 0 connector."
- Section 3, step 1: replace the `[CONFIRM: release ...]` text with the
  `PRETTY_NAME` from `/etc/os-release` (keep "64-bit" if it says aarch64
  / arm64).
- Section 3, step 3: make the `apt install` line match what the apt
  history shows was really installed for this project (gpiod, ALSA,
  camera, build tools). Don't add tools that were only for debugging
  unless the README uses them (it uses `gpiomon`, `arecord`,
  `rpicam-still`).
- Section 3, step 4: replace the `[CONFIRM: does the OV5647 need
  dtoverlay=ov5647 ...]` text. If the grep found a `dtoverlay=ov5647`
  line, tell the reader to add that line to `/boot/firmware/config.txt`
  and reboot; if it found nothing (only `camera_auto_detect=1`), say the
  camera is detected automatically and delete the note.
- If `pkg-config --modversion libgpiod` printed below 2.0, stop and tell
  Bryan: then our README's install steps are wrong.

**4. Commit and push:** `M5: README blanks filled from the Pi`.

## FOR OWEN (Dec 2): phantom PIR pulse check, BEFORE the soak (~25 min)
Owen, paste this section to your Claude too. Background in
`eval/trials-matrix.txt` (section "PHANTOM PIR TICK"). In short: during
last night's trials GPIO17 got a 0.46 s pulse **every 121.0 s, like a
clock**, with nobody moving. Our code has no 121 s timer and the rhythm
didn't change when the service restarted, so the cause is outside our
program. It caused both false alarms in the trials (37/40). If it is
still there, the 48 h soak fills with fake MOTION events. **No code
changes for this** (team rule: Pi evidence first, then a plan).

Do this with **nobody moving in front of the PIR** (sit behind it or
leave the room). Each test needs 5 minutes so at least 2 ticks can show.

**1. Save the full system journal at two tick times from last night**
(not just pss: we want to see what else on the Pi happened then):
```sh
journalctl --since "2026-12-01 20:56:00" --until "2026-12-01 20:56:05" -o short-precise > ~/tick-journal.txt
journalctl --since "2026-12-01 21:02:03" --until "2026-12-01 21:02:08" -o short-precise >> ~/tick-journal.txt
```
(The ticks were at 20:56:02.657 and 21:02:05.657.)

**2. Stop our system and watch the PIR wire alone, 5 min:**
```sh
sudo systemctl stop pss
date; timeout 300 gpiomon GPIO17 | tee ~/tick-gpiomon-stopped.txt
```
Pulses about 121 s apart = the source is not our program at all.

**3. Only if step 2 showed the ticks**, repeat step 2 once per change,
5 min each, saving to a new file each time (`~/tick-gpiomon-<what>.txt`):
- **Mic unplugged** (the USB mic is safe to unplug; PIR and camera: do
  not touch). Plug it back in after.
- **Chargers, phones, laptops moved away** (2 m or more from the PIR and
  its wires). Write down what was near it.
- **PIR wires:** look only. Note if any jumper is loose; don't rewire.

Stop at the first change that makes the ticks go away and write down
which one it was.

**4. Restart our system:** `sudo systemctl start pss`, then `pss status`.

**5. Copy the files into `eval/` as `pir-tick-*.txt`, commit
`M5: PIR phantom tick check on the Pi`, push, and tell Bryan the result.**
If the ticks are gone after a change that's safe to keep (e.g. a charger
moved), keep it that way for the soak. If nothing makes them go away,
start the soak anyway: it becomes a known limitation in EVALUATION.md.

## FOR OWEN (Dec 2): IRQ vs. poll needs a method BEFORE you run it
Owen, paste this section to your Claude. It is your subsystem
(`src/capture/pir`), so the method is your call; this note only explains
the problem Bryan's session found while drafting EVALUATION.md.

**The problem.** The plan in "TOMORROW" step 4 below says: run `pird` in
IRQ mode and with `--poll=10`, save the logs. But in poll mode `pird` logs
**no latency**: `src/capture/pir/pird.c:191-196` logs `edge rise lat=..us`
only when `irq` is set; in poll mode it logs `edge rise (poll)` because the
poll only learns of an edge when it reads the line, so it has no earlier
timestamp to subtract (the code comment says "In poll mode ts == now").
So the logs alone would give IRQ numbers and nothing to compare them with.

**What the course requires** (spec Section 3, mechanism B): "Event latency
distribution and CPU utilization, both ways", "presented as experiments with
method, data, and conclusion" (spec Section 9), idle and under load.

**What we already have** (EVALUATION.md Section 2): IRQ edge-to-userspace
latency from the trial logs, n = 1358, min 15 / p50 31 / p90 36 / p99 83 /
max 1305 µs, without extra CPU load.

**Options to discuss with your Claude** (plan first, no code until you
choose; any change to pird is a code change, so it must land before the
code freeze and the soak):
- **(a) Loopback, the DESIGN.md Section 9 plan:** a jumper from a free GPIO
  output to the input line (PIR detached), a small program toggles the
  output and records when; latency = pird's detection time minus toggle
  time, for both modes. Most honest numbers; needs wiring and a tool.
- **(b) Second observer:** something else timestamps the real edge while
  pird polls. Check first whether two processes can watch GPIO17 at once
  with libgpiod v2 (Bryan's Claude believes a line can only be requested
  by one process, but did not check).
- **(c) Bound by reasoning plus CPU only:** poll latency is between 0 and
  the poll interval plus read time by construction; measure only CPU both
  ways (`/proc/<pid>/stat` of pird, 10 min per mode, idle and under
  `stress-ng --cpu 4`), and say plainly in EVALUATION.md that poll latency
  was bounded, not measured. Cheapest; weakest.

**CPU is measurable either way:** `pird`'s CPU time is in the hourly
`soak:` line (`cpu:..ms`), or read `/proc/$(pidof pird)/stat` fields 14+15
before and after 10 minutes.

**Where results go:** raw logs in `eval/` (e.g. `eval/irq-vs-poll-*.txt`),
then EVALUATION.md Section 3 (method, data, conclusion) and the
loaded-CPU row of Section 2. Both are marked TODO there.

**Your other TODOs in EVALUATION.md** (all marked TODO in the file): kill
-9 of each child (at least camd) with the log line, PIR unplug at its
connector (what happens; detection was cut), `make asan` on the Pi, the
phantom tick result (Section 6), and power pulls if time allows. Put each
raw log in `eval/` and tell Bryan; his session will write them into
EVALUATION.md and DESIGN.md.

## DESIGN.md: revised, NOT FINAL (Bryan, Dec 2)
DESIGN.md now describes the system as built, with a changelog (Section 0)
of every cut and change. **Still open:** power pulls, PIR unplug, and the
IRQ vs. poll method (Section 0 "Measurements still to settle", and the
Section 9 rows). After Owen's Pi work, each one is either described as run
or moved to "Cut" with its reason. Then remove the TODO in Section 0.

## FOR BRYAN (Dec 2): corrections after re-checking the trial logs (Owen)
**ADDRESSED (Bryan's session, Dec 2):** points 1 and 2 verified against
`eval/trials-log.txt` and fixed in `eval/trials-matrix.txt`, EVALUATION.md
and the FINDINGS entry below. Points 3 and 4 noted (Owen's procedure).
Bryan, paste this section to your Claude. Checked `eval/trials-matrix.txt`
and the EVALUATION.md draft against `eval/trials-log.txt`. 37/40 and both
false-alarm explanations hold up. Two things need fixing, plus two
suggestions.

**1. Trial 4 was missed because of the 5 s window, not the decay rule.**
Affects trials-matrix.txt note (a), EVALUATION.md lines 37-40 and 168, and
the FINDINGS entry "Doors are mostly missed by the decay rule". The door
sound *passed* the decay rule; the PIR fired too late:
```
20:02:37.711  tune: impulse? flux z=29.2 (k_imp 6), 7/8 bands, fell 11 dB in 120 ms -> YES
20:02:43.059  pird: edge rise          <- 5.35 s after the counted door sound
20:02:46.752  pird: edge rise
20:02:49.635  pird: edge rise          <- last edge of event 26
20:02:55.462  tune: impulse? flux z=25.0 (k_imp 6), 7/8 bands, fell 11 dB in 100 ms -> YES
                                       <- 5.83 s after the last edge
20:03:25.592  hub: event 26 closed: MOTION_ONLY dur=23.0s edges=3 images=0
```
The paper log puts trial 4 at 20:02:37, matching the z=29.2 impulse. Both
counted door sounds fell just outside `--t-co-ms=5000`. Some other sounds
in the event did fail decay (20:02:48.662 fell 7 dB; 20:02:50.862 printed
"fell only 10 dB"), but the main cause is the window. Suggested wording:
"The door sound was counted, but the PIR's first edge came 5.35 s later,
just outside the 5 s window." A wider window might catch this, but that is
untested and would also widen the room for phantom-tick false alarms.
Side note: `fell only 10 dB in 140 ms -> no (needs 10 dB)` is probably the
printout rounding e.g. 9.7 dB; worth knowing before quoting it.

**2. Second log gap: 19:46:33 to 19:57:32 (659 s, no lines at all).**
trials-matrix.txt lists only 19:25:05 to 19:38:58. No trial falls in it,
but it matters for the phantom tick: of the 48 ticks expected from
19:39:24 to 21:14:11, 34 are in the log (each within 0.1 s of the 121 s
timing). Missing: 7 in this gap (not recorded, not proven absent), and 7
during long-scene trials (20:13:41, 20:15:42, 20:19:44, 20:25:47, 20:27:48,
20:31:50, 20:39:54) where real PIR edges were already happening seconds
either side. The early ticks (19:17:14.067, 19:19:15.072, 19:21:16.111,
19:23:17.084) jitter ~40 ms; the later ones are steady to a few ms, so the
timing changed somewhere in 19:23-19:39.

**3. Phantom tick check: adding a dome-cover test.** During step 2 (pss
stopped, `gpiomon GPIO17`), one 5-minute run with the PIR dome covered by a
cup or cardboard. Pulses stop = thermal/optical (lab full of PCs and
vents); pulses continue = electrical/radio. Touches no wiring.

**4. IRQ vs. poll option (b) probably won't work.** The GPIO character
device lets only one process request a line at a time (a second request
gets EBUSY), so gpiomon can't watch GPIO17 while pird holds it. From how
the interface works; not tested on our Pi. Owen is choosing between (a) and
(c). For (a), pird may need no code change: it already logs a ms wall-clock
timestamp per edge, comparable with a loopback tool's toggle times on the
same Pi.

## FOR BRYAN (Dec 2): phantom tick result, corrected (Owen)
Full write-up with every run and clock time: `eval/pir-tick-summary.txt`.
- **Cause NOT found.** Pulses continued with pss stopped, dome covered, and
  mic unplugged, so it is not our software, not heat/IR, not the mic.
- **It stopped between 18:34 and 18:40 on Dec 2** and did not come back in
  ~1 h of watching (WiFi on or off, after a reboot: one stray pulse, not on
  the 121 s rhythm).
- **16848c2's "caused by WiFi radio" is wrong.** The "radio on" files are
  empty because pss was running and held GPIO17 (EBUSY). WiFi went off
  inside the 18:34-18:40 window, but WiFi on again gave no pulses, so it is
  undecided.
- For EVAL Section 6 and Limitations: source outside our program, not
  identified, gone since Dec 2 ~18:40; the soak log is the monitor.
- Soak checklist "Wi-Fi" line: Owen's suggestion is **WiFi off** (Pi uses
  Ethernet, hotspot cut, costs nothing, and it is the one change that
  coincided with the pulses stopping). Decide together at soak start.

## FOR BRYAN (Dec 2): ASan on the Pi and kill -9 results (Owen)
**`make asan` does NOT cover pird or micd, on any machine.** `Makefile:90`
`TEST_PROGS` is hub, camd, pss, supervisor, fake_child; `tests/test_e2e.c`
plays pird and micd itself over the hub socket (the Pi run's "pird
connected (pid 1991)" and "micd connected (pid 1991)" are the test process).
`make asan` on the Pi: all tests passed, no reports (output not committed).
So the real evidence for pird/micd is a live run:
- **ASan+UBSan live run** (`eval/asan-live-pi-2026-12-02.txt`): all four
  daemons built with `-fsanitize=address,undefined -fno-sanitize-recover=all`
  (`make BUILD=build-asan SAN=...`, no code change), run under
  `build-asan/supervisor` with `PSS_DATA_DIR`/`PSS_RUN_DIR` in /tmp,
  19:58:30-20:01:42 (**~3 min 12 s**). Exercised: PIR (pird forwarded=16),
  arm button (presses=1), sound, and a **mic unplug** (micd exit 3 "device
  gone" at 20:00:12.860, restarted pid 2381 at 20:01:13 after replug).
  Stopped with SIGTERM: every child and the supervisor logged `exit 0`, so
  LeakSanitizer ran at exit. **No sanitizer reports.**
- **kill -9 camd** (`eval/kill9-camd-2026-12-02.txt`, Pi step 7): camd pid
  2437 killed at 20:07:53.572; `sup: camd killed by signal 9, restart #1 in
  1000ms`; started pid 2455 at 20:07:54.757; `hub: camd connected` at
  20:07:54.758 (**1.19 s** kill to back in service); next heartbeat
  `camd=ok`. `pss status` before: all sensors ok.
- **PIR unplug: CUT** (Owen's call, Dec 2). Reason: the deployed unit
  never has its PIR unplugged; time before the soak goes to IRQ vs. poll.
  For DESIGN.md Section 0 "Cut" and EVAL Limitations: untested; from
  reading pird (pull-up on the line), a disconnected or loose PIR wire is
  predicted to read as motion that never ends (`ok (motion now)`, event
  never closes). Loose PIR jumpers were seen Nov 13, so it is plausible.
- **IRQ vs. poll: MOVED TO AFTER THE SOAK, option (c)** (Owen's call,
  Dec 2). Does NOT block the code freeze: it needs no code change (poll
  mode is pird's existing `--poll=10` flag in `deploy/pss.conf`). It can't
  run during the soak (needs a service restart; stress-ng would skew the
  soak CPU). Plan, weekend Dec 5-6, ~25 min, on the frozen build:
  pird CPU time (`/proc/<pid>/stat` 14+15) and RSS over 5 min per run:
  IRQ idle, IRQ + `stress-ng --cpu 4`, `--poll=10` idle, `--poll=10` +
  stress-ng; hand waves during the IRQ runs give the **loaded** IRQ
  latency distribution (`lat=..us`). Poll latency is **bounded (0-10 ms
  plus read time), not measured**: loopback (DESIGN.md Section 9) is cut
  (it needs the PIR detached and a jumper). For DESIGN.md Section 0
  changelog and EVAL Section 3: say so plainly; PROBLEM.md:36-37 promises
  "head-to-head ... latency and CPU", so revise that line too. Afterward:
  `git checkout deploy/pss.conf` and restart, so the demo runs in IRQ mode.

## TOMORROW (Wed Dec 2): the crunch day, in this order
1. ~~**Accuracy trials: confusion matrix.**~~ **DONE** (Dec 2):
   `eval/trials-matrix.txt`, 37/40 correct, 1 missed entry (trial 4), 2
   false alarms (trials 25, 30), both caused by a phantom PIR pulse every
   121 s (see that file). Paper log typed in `eval/trials-paper.txt`.
2. **Owen: `make asan` on the Pi** (5 min). pird and micd don't build on the
   lab machines, so no sanitizer or valgrind has ever run on them.
3. **kill -9 test** at the Pi (Pi step 7): `kill -9` camd, expect
   `camd killed by signal 9, restart #1 in 1000ms` in the log; save it.
4. **IRQ vs polling timing**, idle and under load (`stress-ng --cpu 4`):
   pird already logs `edge rise lat=..us` per edge; run it in IRQ mode and
   with `--poll=10`, save the logs. Required by the TPD3 announcement.
5. **README.md**: clean Pi to running system, including wiring the sensors.
   Currently empty.
6. **Code freeze and start the 48 h soak, Wed evening** (Thu evening at the
   latest). If behind, start it anyway and record the rest as cut.

## PLAN TO THE END (agreed 2026-11-18, updated 2026-12-01)
**Before code freeze:**
1. ~~Tuning~~ **DONE** (see below): thresholds kept at `--k-imp=6`,
   `--k-voice=3`.
2. ~~`pss status`~~ **DONE** (6fccb10), verified on the Pi.
   `pss timeline`: **proposed cut** (our own plan, not a course requirement).
3. Accuracy trials: **run** (40 trials, see below); analysis tomorrow.
4. ~~`make memcheck`~~ **clean** (Dec 1, lab machine). Sensor health (PIR
   SUSPECT, audio DEGRADED/RECOVERED, OFFLINE spans): **proposed cut**,
   except see "PIR unplug" below.
5. Pi measurements: mic unplug **done**; kill -9, IRQ vs poll, idle
   CPU/RSS **tomorrow**; power pulls if time allows.
6. README.md: tomorrow.
7. Code freeze + 48 h soak start.

**After freeze (no code changes):**
8. Unplug the mic for 10 min during the soak (the required injected fault).
9. EVALUATION.md (3-4 pages); revise PROBLEM.md and DESIGN.md for what was
   built, with a changelog listing every cut and why.
10. PROMPTLOG.md and REFLECTION.md, each of us our own.
11. Copy the raw soak logs and transcripts into the repo.
12. Rehearse the demo; one team submission (.zip/.tar with `.git`).

**Cut so far** (each goes in the DESIGN.md changelog with its reason):
phone page and hotspot, audio WAV clips, routine/UNEXPECTED (`pss expect`),
probably the LED; accuracy trials reduced from 30 x 5 (DESIGN.md Section 9)
to 10 x 4 (time; fan-blown-curtain case dropped, no fan available).

## DONE 2026-12-01
- **Soak line CPU** (Bryan, e2f8c9a): the hourly `soak:` line has each
  process's total CPU time (`cpu:..ms`); CPU % per hour = difference
  between two lines / 3600 s.
- **`pss status`** (Bryan, 6fccb10): the hub rewrites `/run/pss/status`
  every second (in RAM, no SD wear); `pss status` prints it and says
  NOT RUNNING if the file is missing or over 5 s old. Exit 0 only if all ok.
- **Tuning session** (both, 17:39-18:05, evidence in `eval/tune-*`):
  - Door counted (scores 14-23); normal talking counted; fan, footsteps,
    phone beeps never counted.
  - Limitations: a cough counts as a door-like sound (scores 7-42, overlaps
    the door); far and quiet talking not counted as voice; fan and music
    each counted as voice once, when they started, then were learned; AC
    not tested (no control in the room).
  - Decision (Bryan + Owen): keep 6 and 3. Raising k_imp doesn't separate
    coughs and could lose doors.
- **Mic unplug on the Pi** (Owen, evidence in `eval/mic-unplug-*`; the two
  file names are swapped: `-log` holds the `pss status` text, `-stat` the
  journal): unplug 18:31:38.196, hub saw it 8 ms later, supervisor retried
  every 30 s, mic back at 18:33:08. `pss status` showed `NOT CONNECTED (last
  heard 25 s ago)`, then `ok`.
- **Accuracy trials** (both, about 19:15-21:15, raw files `eval/trials-*`):
  10 entry, 10 long entry (~2 min inside), 10 hallway noise (door never
  opened), 10 empty room (2 min each). `--tune` was ON for all of them.
  - Mic moved from ~25 ft to **~17 ft from the door** before trial 1. The
    first attempt (19:17, old spot, tune off) was MOTION only, no photos:
    record it as a test run. Trial 1 = ENTRY #22 at 19:44, 19 images.
    ENTRY #23 (19:45) was our check visit, not a trial.
- `make memcheck` clean; `make test`, `make asan`, `make netcheck` pass.
- Repo at 42 commits (40 needed).

## FINDINGS to write up (not fixed; no code changes mid-trials)
- **Door sounds and the decay rule (corrected Dec 2 after Owen's
  re-check).** In tuning, many door sounds scored 8-28 (k_imp 6) but were
  rejected with "fell only 5-9 dB in 140 ms" (the rule needs 10 dB; the
  printout rounds to whole dB, so "fell only 10 dB" means e.g. 9.7). But
  the one missed entry in the trials (trial 4) was **not** a decay
  rejection: the door sound was counted, and the PIR's first edge came
  5.35 s later, just outside the 5 s window. A smaller `AUDIO_DECAY_DB` or
  a wider `T_co` are untested algorithm changes (plan + approval first;
  a wider window also widens the room for phantom-tick false alarms).
- **The heartbeat's `imp_zmax` / `voice_zmax` only cover time with no
  motion event open** (`audio.c:173-177`, they update only while learning),
  so they can't tell how loud a missed door was. Use `--tune` for that.
- **Empty-room block: one MOTION event every ~2 min 1 s** (#56-#62 at
  21:02:05, 21:04:06, 21:06:07, ...; 1 PIR edge each, no photos). Too
  regular to be people. Check the paper log first (did anyone go near the
  door every 2 min?), then look at the PIR edges in `trials-log.txt`. No
  false ENTRY came from it.
- **PIR unplug (from reading code, NOT confirmed on the Pi):** pird sets
  pull-up on the PIR line, so an unplugged PIR should read as motion that
  never ends: `pss status` would say `ok (motion now)` and an event would
  never close. Owen to unplug it at its connector and send pird's log
  before anyone proposes a fix.

## Pi test (Bryan's 10 steps)
Confirmed Nov 13: steps 2, 3, 4, 5, 9, 10 (see M4-Status.md).
Dec 1: step 6 (mic unplug and replug) **confirmed**, evidence in `eval/`.
Still to do: step 1 (boot start) and step 7/8 (`kill -9 camd`).

## Things to remember on the Pi
- After every boot the PIR ignores motion for 60 s.
- An event stays open until the room has been quiet for 30 s.
- An ENTRY needs motion **and** a counted sound within 5 s.
- After an ENTRY the system re-arms by itself after 30 s if nobody presses
  the button; pressing it in those 30 s marks the entry `owner` and disarms.
- The Pi can push to GitHub now (Owen's token, 30 days).
- To turn tuning mode on: `hub    hub --tune` in `deploy/pss.conf`, then
  `sudo systemctl restart pss`; off: `git checkout deploy/pss.conf` and
  restart.

## Older items (from M4-Status.md)
- **LED** (GPIO22, not bought): probably cut.
- **`pss arm` / `pss disarm`:** not planned (needs an `ipc.h` change).
- **18 of 20 frames per burst:** deferred (about 9 s of pictures per burst).
- **Repeat bursts** (c567880): verified on the Pi Nov 18 (5 bursts over
  4 min). Known edge case: a camd stall over ~30 s could mix up two bursts'
  results.
- PIR falling edges in a row (Nov 13, probably loose jumper wires): the
  filter drops them as duplicates. Capture `gpiomon GPIO17` if it recurs.

## Housekeeping
- Copy session transcripts to `CLAUDE-TRANSCRIPTS/Owen-Pendleton/` and
  `CLAUDE-TRANSCRIPTS/bryan-rosas/` at every milestone.
