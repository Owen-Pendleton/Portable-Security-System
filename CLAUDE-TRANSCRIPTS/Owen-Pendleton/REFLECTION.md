# REFLECTION: Owen Pendleton

## Where the agent was least reliable

- **Taking my word as evidence (Dec 2, PROMPTLOG 2).** I said the pulses
  "immediatly came back" with Wi-Fi on. It answered *"Confirmed"* and wrote
  the commit message "caused by WiFi radio" before reading the files, which
  turned out to be empty. It also caused the next failure itself: it told
  me to restart pss, which took the GPIO line `gpiomon` needed.
- **Accepting "done" without the output (Dec 3, PROMPTLOG 8).** I said
  *"yeah did steps 2 and 3"*, the steps meant to prove the journal survives
  a reboot, and it moved on without seeing `--list-boots`. The journal was
  RAM-only, and soak 1 lost its hourly memory and CPU lines.
- **Generic Linux advice on a Pi (Dec 2).** `mkdir /var/log/journal` is the
  usual way to make the journal persistent. Raspberry Pi OS overrides it
  with `Storage=volatile`.
- **Smaller slips, each corrected when I ran the command:** `pss status`
  when `pss` isn't on the PATH, `hwclock -r` not being valid, `nmcli radio
  all` "covering Bluetooth", and *"don't go in there"* during the soak (*"You're
  right, I overstated that"*).

**My view.** The agent was least reliable when it came to commands. It sometimes gave me general Linux commands, as if I were SSHing into the Pi from another machine, even though I had been running commands on the Pi itself the whole time. Now, whenever a command isn't right or doesn't apply, I say so and give it the context it's missing. It also took my word as proof twice, so now I send it the actual output instead of saying "done."

## Where it was most reliable

- **Reading evidence I couldn't read myself:** phone photos of the Pi's
  screen, `strace` output, and the raw trial journal. It found the trial 4
  timing (5.35 s) and a second log gap in Bryan's matrix (PROMPTLOG 1).
- **Keeping the hardware loop disciplined:** one change per run (*"If you
  cover the dome now and the pulses go away, we won't know whether it was
  the cover or stopping pss"*), and predicting pulse times so a run could be
  checked against them.
- **Checking the code before answering a plan question:** that the arm state
  survives a power cut changed the soak plan (PROMPTLOG 4). The clip rename
  rule shaped repeat bursts (PROMPTLOG 5).
- **Correcting itself from the source:** the radio-on files (6e1dd8c,
  "corrects 16848c2"), and its own wrong guess about the mic error once
  `strace` showed the real cause.
- **Talking me out of a risky change** before the code freeze (the x+121 s
  filter, PROMPTLOG 6), with a safer option ready.

**My view.** It was most reliable at reading the Pi's output. I could take a photo of the screen and it would work out what had worked and what hadn't, which was very useful. I still asked it to double-check a lot of the information it gave me. Being able to look over what it says and actually understand it is a very important skill.

## One bug it introduced that I caught, and how

**The bug.** micd was written by Claude in Bryan's M3 session (3e87ee9,
co-authored by Claude). It set up the mic with `snd_pcm_set_params()`, which
sets the start threshold to the whole buffer (8,820 frames), but then read
882 frames at a time. The kernel never started capture, and every read failed
with `Input/output error` after ~220 ms. It passed build, test, asan and
netcheck, because the lab machines have no mic and no test reaches one.

**How I caught it.** Running the M3 demo on the Pi, the hub kept showing
`micd=absent` even after I got the new code onto the Pi (it had been on an
old branch). I kept sending photos instead of accepting a guess: micd's
output, micd alone with `dmesg`, then `strace` of micd and of `arecord`. The
difference was in the two traces (PROMPTLOG 7). Fix e2de0c1: start on the
first frame, like `arecord`. Confirmed on the Pi with a clap → camera burst.

**Also caught by running it for real:** the journal setting above, which
showed up only when soak 1's log files came back empty. We fixed it with an
`/etc` drop-in, verified it across a real reboot (bb856ea), and re-ran the
soak.

**My view.** This taught me that a bug can get past "all tests pass." Just because it passes on one machine doesn't mean it will work on another. Running it on the real Pi and sending photos so Claude could go through the long output was the best way to catch it. I wouldn't change how we test a project like this, because running the system for real is the best way to catch the bugs that show up in everyday use. That's why we planned enough time to run the soak again if we needed to.
