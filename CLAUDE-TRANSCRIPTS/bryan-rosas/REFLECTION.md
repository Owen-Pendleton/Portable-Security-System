
# REFLECTION: Bryan Rosas

> The facts and quotes were gathered by Claude from my transcripts (this
> folder). The "My view" parts are my own words, which I answered in
> chat; Claude only fixed punctuation and grammar.

## Where the agent was least reliable against real hardware

- **Wiring the PIR (Nov 13, session b635dc58).** It told us the time knob
  was "on the same side as the labels". At the board I said *"they're not
  on the same side as the labels"*; it answered *"That was my mistake: on
  many of these boards the knobs are on the other side."* It had never seen
  our board.
- **Reading a log number it designed itself (Dec 1, session 45cae154).**
  The bug below: it concluded *"the door made essentially no sound"* from
  a heartbeat value that didn't include the door at all.
- **Treating missing log lines as silence (Dec 2, session a415cdbf).** It
  said the phantom pulses started after a "quiet" 15 minutes; the saved
  log simply had no lines for that time (PROMPTLOG episode 5).
- **Explaining a result before checking it (Dec 2).** It blamed a missed
  entry (trial 4) on the decay rule; Owen's re-check showed the real cause
  was the 5 s window (PROMPTLOG episode 4).

**My view.** All of these, or at least most of them, have in common that
they were real-world events. Claude needs context, and there's just
nothing we can do about it being wrong: we either give it all the context
in the world or accept its mistakes. It's a very powerful tool that can,
rightfully, be wrong. To be honest, I wouldn't change anything; I think
we did our best. We don't know when it's going to be wrong, so we can't
correct it before it shows whether it knows something or not.

## Where it was most reliable

- **Finding exact patterns in large logs:** a pulse every 121.000 s across
  1,358 PIR edges and two hours of log, and the 3.1-4.4 s motion-sound gaps
  that showed the 5 s window mattered.
- **Building and checking code fast:** the supervisor (1,534 lines with
  tests) in about 15 minutes, and every change run through `make test`,
  `make asan` and `make netcheck` before commit.
- **Correcting itself once it checked a source:** the code (`imp_zmax`),
  the spec (the required changelog), and the raw log (trial 4).

**My view.** I trust Claude with just about everything. I can do this
because CLAUDE.md exists and I can put whatever rule I want in it; I
could include something like "don't do anything without my approval" or
"double-check yourself." I trust it because I don't leave it alone: I
either prompt it to check itself or check it myself. It's good, but it
can be wrong, and letting it know that is very powerful.

## One bug it introduced that I caught, and how

**The bug.** On Nov 18 (session 6fab4d79, commit 23274b5) Claude added
`imp_zmax` to the hub's per-minute heartbeat, described in DESIGN.md as
"the largest scores heard", for tuning on the Pi. In the code
(`src/analysis/audio.c:173-177`) it is only updated while **no** motion
event is open, so it skips exactly the moments that matter: an entry.

**How it surfaced.** In the accuracy trials (Dec 1, session 45cae154),
trial 1 was logged as MOTION only. Claude read `imp_zmax=2.4` for that
minute and said *"So the door made essentially no sound in Trial 1"*, then
asked whether the person had closed the door behind them. I said the door
**was** closed. That didn't fit, so Claude checked the code and retracted:
*"That 2.4 doesn't mean the door was quiet."*

**What we did.** Turned tuning mode on for the rest of the trials (it logs
every sound's score, events included), and documented the limitation in
DESIGN.md Section 4 and our DONEXT.md findings. Not fixed: it only affects that log number,
not detection, and it was found mid-trials.

**My view.** The only way I knew something was off was because Claude
pointed it out. It asked a question and I gave it a real answer; it then
analyzed the code once more and found its own bug. It taught me that you
can't really trust Claude 100%. This is why we only commit at green, and
why we're constantly adding and running tests. Claude can be wrong, but
when it is, we'll do our best to make sure it fixes its mistake.
