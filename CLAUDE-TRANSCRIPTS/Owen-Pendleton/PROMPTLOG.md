# PROMPTLOG: Owen Pendleton

Eight annotated episodes from my Claude Code sessions. Session files are in
this folder (named by session id; the first 8 characters are used below).
Times are local (MST, UTC-7); the transcripts store UTC. The required kinds
are marked: **[partner review]**, **[hardware debug loop]**,
**[rejected diff]**, **[revised plan]**.

> The facts and quotes below were gathered by Claude from the
> transcripts. Each "My judgment" part is mine to write, in my own words.

---

## 1. Re-checking Bryan's confusion matrix [partner review]
**Session** e675e220, Wed Dec 2, 17:08-17:52. Commit 5041fd7.

**Context.** Bryan's session had built the accuracy-trial confusion matrix
(`eval/trials-matrix.txt`, 37/40) and a first EVALUATION.md draft. I opened
my session with *"read DONEXT.md and read what we have to do today. Then
look over the new files on our tests that we did for the accuracy tests."*
I then told it *"pull first, bryan is also working on this issue."*

**What the review found.** Claude checked the matrix's claims against the
raw journal (`eval/trials-log.txt`), not against the matrix itself:
- 37/40 and both false-alarm explanations held up.
- **Trial 4 was blamed on the wrong rule.** The matrix and EVALUATION.md said
  the door sound failed the decay rule. The log shows the sound *passed*
  (`20:02:37.711 ... fell 11 dB in 120 ms -> YES`); the PIR's first edge came
  5.35 s later, just outside the 5 s motion+sound window.
- **A second log gap**, 19:46:33-19:57:32 (659 s with no lines), besides the
  one Bryan had listed. Of the 48 phantom ticks expected 19:39-21:14, 34
  are in the log; 7 fall in this gap.
- My own question in the same session, *"could the pir pulse be from
  computer heat? We are in a computer lab..."*, became suggestion 3 in the
  note: cover the PIR dome during the Pi check. (Claude's first answer was
  that heat can't keep time to a few milliseconds; the cover test was the
  way to check it.)

**What I did.** *"write the note to bryan first"*, then *"push the note and
then we will do the tests."* It went into DONEXT.md as "FOR BRYAN (Dec 2):
corrections after re-checking the trial logs (Owen)", with the exact log
lines. Bryan's session checked each point against the log on its own and
applied them in 2db6e9e (see Bryan's PROMPTLOG episode 4).

**My judgment.** I was double-checking Bryan's work and our checks came out opposite. We dug deeper and realized mine was right: trial 4 was missed because of the window size, not the decay rule. Even so, I don't think the window should change. Five seconds was an appropriate size, and across all of our trials it worked for almost every one. I agree with Bryan that we shouldn't widen it further.

---

## 2. The phantom PIR pulse, run by run on the Pi [hardware debug loop]
**Session** e675e220, Wed Dec 2, 17:54-19:47. Commits 16848c2, 6e1dd8c.
Evidence: `eval/pir-tick-*.txt`, `eval/pir-tick-summary.txt`.

**The symptom.** In the empty-room trials the PIR (GPIO17) gave a 0.46 s
pulse every 121 s with nobody there. Bryan wrote a check for me in DONEXT.
I ran it at the Pi and pasted or photographed every output back.

**The loop.** One change per 5-minute `gpiomon` run, service stopped:

| Run | Change | Pulses |
|---|---|---|
| 1 | pss stopped | yes, 120.95 s apart, 0.454 s wide |
| 2 | PIR dome covered with a folded cloth | yes (heat ruled out) |
| 3 | USB mic unplugged | yes, 3, each on the predicted time |
| 4 | Wi-Fi radio off | none |

When I asked *"should i cover the sensor?"* before run 1, Claude said no:
change one thing at a time, or a quiet run can't be pinned on either change.
When I reported *"There is an extra entry, but i never walked in front of the
sensor"* in run 3, it showed all three pulses fell on its predicted times
(2636.6, 2757.6, 2878.6 s).

**Where it went wrong.** After run 4 I said *"ran the radio test and the
pulses immediatly came back."* Claude answered *"**Confirmed.** The phantom
pulses come from the Pi's WiFi radio"* and gave me a commit command with the
message "caused by WiFi radio". I ran it on the Pi (16848c2). When it then
read the pushed files, it said *"the files don't back up the WiFi
conclusion. Both radio-on files are empty."* My next try failed with
`Device or resource busy`: it had told me to restart pss, and pird holds
GPIO17, so `gpiomon` couldn't get the line. The journal later showed the
"radio on" runs ran while pss held the pin. A clean retest (Wi-Fi on, still
scanning, `wlan0 disconnected`) gave **no pulses**. After a reboot: one
pulse at 173.9 s uptime, then nothing in a 10-minute run.
A hand wave still worked, so the sensor was fine.

**Result.** Cause not found. Not our software, not heat, not the mic. The
pulses stopped between 18:34:08 and ~18:38, the window in which the Wi-Fi went
off at 18:37:48, and never came back. Claude wrote `eval/pir-tick-summary.txt`
and committed 6e1dd8c, "corrects 16848c2". It did not rewrite the pushed
commit. Both soaks later ran with no 121 s pulse: 249 PIR edges in soak 1's
48 h, where the rhythm alone would have made about 1,400.

**My judgment.** When Claude said "Confirmed" and then took it back after reading the files, it showed me that Claude didn't know what was causing it either, and that I shouldn't trust every idea it offers. Looking back, I should have tested further before spending so much time on it. Restarting and running the test again right away should have been priority number one. I'm OK with never finding the cause. The pulses went away on their own and didn't come back in either 48-hour soak, so if it ever happens again it should be rare. It also doesn't affect the real cases: there might be some false positives, but it won't cause missed entries, which is what really matters.

---

## 3. Rejecting the IRQ-vs-poll script: do it after the soak [rejected diff]
**Session** e675e220, Wed Dec 2, 20:19-20:27. Commit 6396693.

**Context.** The course needs an interrupt-vs-polling comparison for the
PIR. Claude laid out options: (a) a loopback with a jumper wire from a spare
GPIO to the PIR input (measures latency both ways, ~40 min), or (c) CPU both
ways plus IRQ-only latency (~25 min). I asked *"For either of these tests,
are you asking me to physically unplug the camera??"* (no: only the PIR, at
its keyed connector, for (a)). I chose *"lets just do option c"*.

**The diff I rejected.** Claude went straight to writing
`tools/irqpoll-run.sh` and running it. I rejected the tool call, then asked
*"can we do all of this after the 2 day soak?"*

**What happened next.** Claude checked that this was allowed: it needs no
code change (poll mode is a `--poll=10` startup option in `deploy/pss.conf`),
so the code freeze doesn't block it. It can't run during the soak (no
restarts, and `stress-ng` would distort the soak's CPU numbers). It also
measures the exact frozen build we soaked. It also listed what the write-up
must admit: poll latency is a 0-10 ms bound, not a measurement, and
PROBLEM.md's head-to-head promise needs revising. Recorded in DONEXT
(6396693). The runs were done Sat Dec 5 after soak 1 (`eval/irq-vs-poll-*`,
0a9a42e). They were 10-minute runs, because Claude noticed DESIGN.md says
10, not 5.

**My judgment.** I rejected it for two reasons. I wanted to go home and get the soak started right away, so that if anything went wrong I would still have time to fix it, and that is exactly what happened. I was also nervous about changing anything before the soak that I didn't fully understand yet. Waiting was the right call. Before choosing, I asked whether I would have to unplug the camera because it's the only part we can't safely unplug, and doing it risks breaking it. Everything else is less of an issue, so that's where my worry was.

---

## 4. The soak goes headless in another room [revised plan]
**Sessions** e675e220, Wed Dec 2, 20:43-20:48 (commit 0544f9f) and
b6789b49, Thu Dec 3, 18:18-18:33 (commits 9742fb4, 06fe213).

**The original plan.** Bryan's soak checklist assumed the Pi stayed at the
desk with a monitor: hourly checks, a second `nohup` log copy, and arming
by button with `pss status` on screen.

**My change.** *"We are going to make it realistic. The soak is going to be
put in a room without a monitor, so ill plug it in press the button and then
walk away."*

**How the plan was revised.** Before answering, Claude checked the code
(`src/analysis/arm.h:17-19`): **the arm state survives a power cut.** So
pressing the button after plugging in could *disarm* it, blind, with no LED.
The revised plan: arm at the desk, shut down, carry it, plug in, **never
press the button** in the other room, and drop the `nohup` copy (it can't
survive the move). For the end: *"Don't press the button. Just unplug it and
bring it back to your desk."*

**My pushback (Dec 3).** Claude told me not to go in the room. I asked
*"wait why cant i go in there? I understand it will take pictures but thats
kinda the point no?"* It answered *"You're right, I overstated that"* and
asked for a written note of every visit. I said *"I cant have my roommates
make a note everytime they go in"* and offered to classify entries from the
photos. Claude agreed, and added two limits: photos show false alarms but not
missed entries, and the photos of my roommates must not be committed.

**Result.** Soak 1: 48 h 46 min, no hub restart, 8 ENTRY events, all real
people, 0 false ENTRY alarms. Soak 2 used the same plan.

**My judgment.** I wanted the soak to be somewhere a real user would actually put it. Mine faced the garage door into the laundry room, which is where someone would come in if they broke in. I also wanted a quieter part of my house. I'm in and out of my room many times a day, but someone would actually use this while they're gone. Claude told me not to go into the room, but people going in and out is what would happen in a real hotel room, with cleaning staff in there for 15 minutes or so, and that's what I wanted to mimic. Labeling the entries from the photos was good enough. I can't force my roommates to do work for my classes, and I believe there weren't any missed entries.

---

## 5. "It only did it once": repeat bursts, capped at 5 minutes [judgment call]
**Sessions** d4c8e4a8, Fri Nov 13, 19:43-19:59 and 76b6e52b, Wed Nov 18,
16:34-17:10. Commits fbe7851, c567880.

**What happened.** On the Pi test of the arm button and supervisor, I
reported *"it created a new folder in clips that contains the picture. The
problem is is that it only did it once."* Claude explained it was the design:
one event, one burst, and the event stays open until 30 s of quiet.

**My decision.** *"i think we would like to have it fire another burst during
a long event, but i am worried that our storage is going to fill up fast for
super long events, like 20 minutes, so bryan was wondering if we could cap it
for like 5 minutes."* Claude noted that this touched Bryan's storage code and
the shared hub, so it wrote a plan instead of editing. One-burst-per-event
couldn't work as is: the commit renames `clips/<id>.dir.tmp` onto a folder
that already exists. The plan left three questions, which I answered on Nov
18: *"1 is yes, 2 stay as proposed, 3 bryan okayed it"*. That meant stop
after a disarm during GRACE, 5 bursts (0-4 min), and Bryan OK'd my session
editing his `clip_append()`.

**Result.** Built with store and end-to-end tests, all four gates green,
c567880. When I asked *"can i just press the button now that it works?"*
Claude said no: the Pi was still on the old build. Pi check: *"we tested it
and it worked. 5 bursts. 4 mins total."* In soak 1 it mattered: a roommate's
85-minute laundry visit (ENTRY #269) still got repeat photo bursts, and
the cap kept a long event from taking pictures for its whole length.

**My judgment.** I wanted more than one burst because someone will likely be in the room for longer than 20 seconds, and I'd want to see what they're doing, like actually cleaning or stealing. Multiple bursts put the photos in context, and one burst would miss that. Bryan and I discussed the time frame and four minutes felt reasonable: not so long that it fills up the storage, but long enough to give context. After the soak, I think 5 bursts over 4 minutes was the right amount.

---

## 6. My idea: just ignore the pulse at x+121 s [my idea vs. the agent]
**Session** e675e220, Wed Dec 2, 17:36-17:38.

**My idea.** *"what if we were to just code the sensor to block out this
reocurring motion ... since we know it happens every 121 seconds, find out
where it occured, and at time x+121 just ignore instance of it. ... Is this
possible?"*

**Claude's answer.** Possible, but hold off. The early ticks drifted ~40 ms
and the rhythm had shifted once, so a fixed x+121 would fall out of step.
It needs lock-on and re-lock logic, *"an algorithm, not a one-liner"*. It
could hide a real person arriving on a predicted tick. It would land hours
before a 48 h soak and needs an approved plan (CLAUDE.md). And *"It treats the
symptom"*: if the cause was physical, no code was needed. It offered a safer
version, "tag, don't confirm": keep the pulse in the log, but don't let a
tagged pulse alone confirm an ENTRY. I asked *"what does this mean....? delay
freeze briefly for the tag-don't-confirm change"* and it re-explained it in
plain terms.

**Result.** We ran the Pi check first (episode 2). The pulses stopped that
evening, so no filter was written and the code froze unchanged.

**My judgment.** I think it was the right call to at least try to figure out what was causing it. Blocking out the repeating signal was more of a last-resort idea I was discussing with Bryan in case we couldn't fix it. I wasn't worried about the filter hiding a real person, though. The sensor gathers information so fast that if someone walked in at x+121, it would most likely show up just before or just after that moment too. "Tag, don't confirm" was basically a safer version of my idea: instead of throwing the pulse away, keep it and tag it, as a sort of wake-up call.

---

## 7. First bring-up of the mic on the Pi: `micd=absent` [hardware debug loop]
**Session** 49bf11bb, Fri Oct 23, 17:28-18:24. Commits 5f5f5ba, e2de0c1.

**The symptom.** M3: the clap should fire the camera. On the Pi, `arecord`
worked but the hub always said `micd=absent`. I ran everything on the Pi
and sent phone photos of the screen (IMG_4086-4096).

**The loop.**
1. *"why do i need to connect it to a lab machine? Can i just do this on the
   pi alone"*. We switched from `make deploy` to `git pull` on the Pi.
2. Photos 4086/4087: still the old code. Photo 4089 (`git branch -vv`): the
   Pi was on an old branch, `m3-pipeline`, so `git pull` said "Already up to
   date".
3. *"Still the same issue, says micd=absent"*. Claude: *"Per our project rules
   I need to see the actual error before suggesting a fix."* Photo 4090:
   `snd_pcm_readi: Input/output error`.
4. Photo 4091: micd alone fails the same way, and `dmesg` is clean. Claude
   ruled out its own idea (the hub-retry code closing the mic) by reading
   `client.c`.
5. Photo 4093 (`strace`): the read waited ~223 ms and got `EIO` from the
   kernel. Claude: *"it corrects what I said last time"* (it had blamed ALSA's
   library).
6. Photo 4095 (`arecord` traced the same way): the difference. micd's
   `snd_pcm_set_params()` sets the start threshold to the whole 8,820-frame
   buffer, but micd reads 882 frames at a time, so capture never started.

**Fix.** Start capture on the first frame, like `arecord` (e2de0c1). It
was in my own area (`src/capture/mic`). Gates green on the lab machine,
then confirmed on the Pi: clap → camera burst → `pss events`.

**My judgment.** It was very annoying to troubleshoot, but necessary to get it working. I'm not an expert on connecting mics to a Pi, so working with Claude is how we figured it out, and it needed the real evidence to fix it. Claude isn't perfect and can definitely be wrong, but when it sees new evidence it checks itself over and finds the real answer. The same thing happened in episode 2. If I did it again, I would save the photos differently, with names or timestamps instead of just IMG numbers.

---

## 8. Soak 1's journal was lost: did we need to run it again? [agent unreliable]
**Session** 779c41e3, Sat Dec 5, 18:48-22:50. Commits 8a941a5, 3989788,
40f1f4d, bb856ea, 00d750e.

**What happened.** After 48 h I saved the logs as DONEXT said. Two of the
five files said only `-- No entries --`. Claude asked for a diagnosis file:
`/var/log/journal` was empty, so the journal had lived in RAM all soak and
was wiped at the final power cut. The 48 hourly `soak:` lines (memory, CPU
and open files per process) were gone.

**Whose mistake.** On Dec 2 Claude's soak step was `sudo mkdir -p
/var/log/journal` to make the journal persistent. Raspberry Pi OS ships
`40-rpi-volatile-storage.conf` with `Storage=volatile`, which overrides that
(found Dec 5 with `systemd-analyze cat-config`, photo IMG_4256). The check
meant to catch it, a practice power cycle showing 2+ boots, was in the plan.
On Dec 3 I said *"yeah did steps 2 and 3"* and Claude accepted that without
asking to see the `--list-boots` output.

**My question.** *"did we lose anything super important that makes us need to
do the soak again...? Or do we have enough to prove that everything worked"*.
Claude: *"Yes. We lost the main thing the soak is meant to prove,"* quoting
the spec: *"A device that leaks for 48 hours and happens not to die has not
passed the soak. It has outrun it."* The hub's own event store still proved
48 h 46 min with no restart, 2,901 per-minute records with no gap over 75 s,
and the mic fault (~10.6 min, from `mic_frames`). It couldn't prove flat
memory.

**What I did.** *"lets save the journals before we do anything cause i dont
want to waste any more time that we already have."* Saved the current
journal, added an `/etc` drop-in with `Storage=persistent`, ran IRQ vs. poll,
**verified persistence with a real reboot** (photo, bb856ea), and started
soak 2 at ~22:48. Before starting I asked: *"Before i begin look over what i
pushed and make sure its what you expect."*

**My judgment.** I believe Claude's step was wrong. I checked the output against what Claude said it should be, and it matched, but the step itself didn't work because Raspberry Pi OS overrides it. That error used up a lot of time. Running a second 48-hour soak was worth it. It strengthened our case and showed the system could run two full 48-hour soaks and be totally fine. Knowing that Claude missed something that important had me always thinking about what it was saying. It is rarely wrong, but when it is, it can really hurt.
