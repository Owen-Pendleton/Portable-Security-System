# PROMPTLOG: Bryan Rosas

Seven annotated episodes from my Claude Code sessions. Session files are in
this folder; times are UTC as stored in the transcripts (local time is UTC-7).
The required kinds are marked: **[revised plan]**, **[modified diff]**,
**[hardware debug loop]**, **[partner review]**.

> The facts and quotes below were gathered by Claude from the
> transcripts. Each "My judgment" part is mine to write, in my own words.

---

## 1. Widening the motion+sound window from 3 s to 5 s [modified diff]
**Session** b635dc58, 2026-11-13 23:28-23:41 UTC.

**Context.** I told Claude the camera should fire only when motion and
sound happen together (episode 6). Claude planned the fusion module, I
approved it, and it built `src/analysis/fusion.c` with a coincidence window
`T_co` = 3 s, with tests, asan and netcheck passing.

**What I changed.** Before committing I asked: *"can we change the time to
5 seconds, instead of 3?"* Claude changed the default in `src/hub/hub.c`
(`t_co_ms = 3000` → `5000`) and the two lines in DESIGN.md, re-ran the checks,
and pointed out the trade-off: a wider window catches slower entries but
lets more unrelated motion and sound pair up. Committed as part of the M4
fusion commit.

**What the data later showed** (accuracy trials, 2026-12-01,
`eval/trials-log.txt`). Of the 19 entries caught, 4 were confirmed by a
motion and sound 3.1-4.4 s apart (events #22, #25, #31, #41), so up to 4
would have been missed with the original 3 s (unless a closer pair also
occurred). The one missed entry, trial 4, had its door sound 5.35 s before
the first PIR edge: it missed even the 5 s window. And both false alerts
paired a hallway sound with a phantom PIR pulse 1.3-1.7 s later (episode
3), which any window would have allowed.

**My judgment.** Me and Owen picked five seconds in contrast to Claude's original three because we thought it was too short. Opening a door already takes around two seconds. Once the doors open three seconds is up and the sensor never picked you up, only the big door covering up your heat, blinding the sensor. In the end, the trials do support our decision. Up to four entries were confirmed 3.1-4.4 s apart. We did miss one at 5.35s though. Still, I wouldn't widen it further now for the sole reason that it opens the door for more false positives. Our storage space is precious. The quality/accuracy of our product is important. And I think we did a good job for honestly a prototype of a project.

---

## 2. "Why even bother with the quick version?": plug in and go [revised plan]
**Session** 05977e2b, 2026-11-14 01:23-01:33 UTC.

**Context.** The arm button worked, but the software only started when
someone ran `deploy/run-m3.sh` from a keyboard or SSH. I asked whether the
button could start the device armed; Owen wanted the button to start
*everything*: *"we just connect it to power, press the button, and we're
good to go."*

**What Claude proposed.** It explained that the missing piece was starting
the software at boot, not the button, and offered a quick version first.

**What I decided.** *"why even bother with the quick version? let's just
build the proper version...."* Then, when it started reading code, I
stopped it to make sure it understood the goal: *"In the real world ...
there's not going to be a monitor for Macy ... She can plug in the pi
wherever she is, then press the button, which loads everything up and arms
it."* Claude corrected one assumption of ours: **the button can't start the
software, because software is what reads the button.** The revised plan:
systemd starts the supervisor at boot, the supervisor starts and restarts
every daemon, and the button only arms. I approved it.

**Result.** `deploy/pss.service`, `deploy/install-service.sh` and the
supervisor (commit 9d07da7). The Pi now runs with no keyboard or screen.

**My judgment.** Claude was suggesting two different options of the same approach. The goal was to get the button to start the programs when it was pressed. It suggested a quick version and a proper version. It leaned towards quick for the sake of time and size. I thought since we were to go back anyway and build a proper version we might as well build it now. This'll allow us to troubleshoot it along the way. And it takes virtually the same time for Claude to implement. But Claude then informed me that the button can't start the software because the software is what reads the button. So we compromised to make it so that the programs start when the device is powered on.

---

## 3. The phantom PIR pulse every 121 seconds [hardware debug loop]
**Session** a415cdbf, 2026-12-02.

**The symptom.** In the empty-room trials, the system logged a MOTION event
every ~2 minutes with nobody there. Claude suggested looking into it before
the code freeze, and when I asked *"why are we doing that?"* it explained:
if it was a bug in our code, the 48 h soak would fill with fake events
(about 1,400), and after the freeze it couldn't be fixed.

**The evidence loop.**
1. From `eval/trials-log.txt`: the PIR line (GPIO17) got a real 0.46 s
   pulse every **121.000 s, to the millisecond**, the same width as every
   real PIR pulse. Not a person.
2. Our code? No: the rhythm continued unchanged through a service restart,
   one pulse arrived during `pird`'s 60 s warm-up, and nothing in our code
   runs on a 121 s timer (`grep` of `src/`).
3. Impact: both false alerts in the trials were a hallway sound plus one of
   these pulses within 5 s (events #47, #52).
4. On the Pi (Owen, with his Claude, Dec 2, `eval/pir-tick-summary.txt`):
   with our service stopped, `gpiomon GPIO17` still showed the pulses; also
   with the PIR dome covered and the mic unplugged. They stopped between
   18:34 and 18:40 (the Wi-Fi radio went off in that window) and did not
   come back, even with Wi-Fi on again or after a reboot. **Cause not
   found.** Owen's first commit said "caused by WiFi radio"; his own
   re-check showed the "radio on" runs never ran (our service held the
   pin), and he corrected it.

**Where the agent was wrong along the way:** see episode 5.

**My judgment.** Owen wanted to skip solving the phantom tick and offered to ignore it. Because Claude gave me that number of 1400 false motion detections it made me consider that checking it would be worth it since these false motions could lead to false positives. I also thought because we were at the homestretch of our project that a subtle test for our product was nothing compared to the work we had already previously put into it. Unfortunately, the experiment took longer than expected and the results were underwhelming. We figured out that it wasn't our code, it wasn't heat, light or the mic. We never found what caused this phantom tick. The pulses stopped on Dec 2 between 6:34 and 6:40pm around the time the wifi was turned off. But we turned wifi back on and they didn't come back. At least we know it wasn't a bug in our software, and we're aware of this limitation.

---

## 4. Owen's re-check of our confusion matrix [partner review]
**Session** a415cdbf, 2026-12-02 (Owen's note: commit 5041fd7).

**What happened.** My session built the confusion matrix (37/40) and an
EVALUATION.md draft. Owen's session re-checked both against the raw log and
pushed a note: trial 4 was **not** missed because of the decay rule, as we
had written, but because the PIR's first edge came 5.35 s after a sound
that *was* counted, just outside the 5 s window. He also found a second
gap in the saved log.

**What happened next.** I asked Claude to pull and *"address it"*. Before
changing anything, Claude chose on its own to check each of Owen's claims
against `eval/trials-log.txt`. All four points held: the
door sound at 20:02:37.711 had passed the decay rule, the second gap is
19:46:33-19:57:32, 34 of 48 phantom pulses are present, and the tune
printout rounds to whole dB. Then we fixed the matrix, EVALUATION.md and
our findings (commit 2db6e9e).

**My judgment.** As spectacular as the agent is and as magical as it seems, it still makes mistakes. It's good for me and Owen to have our agents look at each others edits just in case something slips through the cracks. I think the agent is actually very good at reviewing and catching stuff before it could cause more damage. Which is why it also then, on its own, motioned to review the review of the other agent. Haha

---

## 5. The agent's wrong claim about a "quiet" 15 minutes [agent unreliable]
**Session** a415cdbf, 2026-12-02.

**What happened.** While investigating episode 3, Claude told me the
phantom pulses "started between 19:24 and 19:39", because the room "was
quiet for 15 minutes before that with no ticks at all", and asked me what
had changed in the room then. When it looked closer, it found the log had
**no lines at all** from 19:25 to 19:39, not even the heartbeat written
every minute: the saved log had a gap, so silence proved nothing. I didn't
answer its question; instead I sent it our paper log of the trial times.
While matching the trials against the log, it found the gap, corrected
itself, and found the same 121 s pattern earlier (19:17-19:23). Later Owen found a second gap (episode 4).

**Also today:** Claude told me the DESIGN.md changelog was only our own
promise. Later I asked it to check the spec (for a different question:
whether it was allowed to write our documents), and it found that the spec
(Section 12) requires the changelog. It corrected itself.

**My judgment.** To be honest, I didn't know how to address the agent here because I couldn't remember that time period of the day before very well. I opted to first send it the actual times of our trials to see if it figured something out. Turns out it did. I didn't know how to push back on the agent's judgement since I had none of my own, so I let the trial times do it. In the end, we put our trust in the numbers to come to the truth.

---

## 6. Camera only when motion and sound happen together [judgment call]
**Session** b635dc58, 2026-11-13 23:09-23:12 UTC.

**What happened.** About to run the system with the real PIR for the first
time, I asked: *"do you know that we want the camera to activate only when
there's motion and sound simultaneously?"* Claude answered *"I didn't know
that, and it isn't what the current code does"*: the M3 code fired the
camera on motion alone or sound alone. The rule was Owen's idea and was
already in our DESIGN.md ("the camera only collects evidence for confirmed
entries"), but Claude had not applied it to the code until I asked. I asked
whether to write it now or test first; Claude recommended testing first
(the PIR had never run in the real system), and we did.

**Result.** The fusion change (episode 1), commit 44ff06a. This rule is why
the empty-room trials produced 0 false alerts despite 10 phantom pulses.

**My judgment.** This one was actually Owen's. I thought the agent was already aware of our plan to have the camera triggered once sound and motion happened together because that's what was already written in the design document. This could cost us some false positives ie something moves in the room and a simultaneous sound happens outside. It could also cause false negatives as a very quiet intruder could get away without being photographed.

---

## 7. Keeping the thresholds at 6 and 3 after tuning [judgment call]
**Session** 45cae154, 2026-12-02 01:26-01:33 UTC (Dec 1 evening local).

**What happened.** Owen and I ran a tuning session on the Pi with `hub
--tune` (`eval/tune-*`). Claude matched the log to our timed list: doors
counted (scores 14-23), normal talking counted, fans, footsteps and beeps
never did. But a cough counted as a door every time (scores 7-42, the same
range), and far or quiet talking didn't count.

**What I decided.** *"im ok keeping 6 and three, one thing at a time"*:
raising the impulse threshold would not separate coughs from doors and
could lose doors. Then I asked *"wait so we tuned for nothing?"*. Claude's
answer: the numbers didn't change, but they went from guesses to measured
values with known failure cases, which EVALUATION.md needs.

**My judgment.** Keeping 6 was the right choice as our trials caught 19/20 entries. It did have two false alarms, but changing the thresholds wouldn't have prevented them; they were caused by the phantom PIR pulse, not the sound detection. If we had more time we would work on differentiating coughs from doors more. The mic picks them up as similar sounds as they are both sudden, fast fading, similar frequency noises. We could do this by taking more samples of coughs and doors to ultimately have THE door opening sound and THE cough.
