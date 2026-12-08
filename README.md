# Portable Security System

A Raspberry Pi 5 that watches a room while you are away. A PIR motion
sensor and a USB microphone detect someone entering; on a confirmed
entry the camera takes a burst of photos. Everything runs on the Pi
with no network: you read the results with the `pss` command.
PROBLEM.md says what it is for; DESIGN.md says how it works.

This file takes you from a blank Pi to a running system.

## 1. What you need

| Part | Connects to |
|---|---|
| Raspberry Pi 5 + its USB-C power supply (wall powered) | |
| RTC backup battery (Pi 5 RTC cell, JST plug) | J5 `BAT` connector on the Pi |
| HC-SR501 PIR motion sensor | GPIO header (3 wires) |
| Push-button module (3 pins: `-`, middle, `S`) | GPIO header (2 wires) |
| Blue Snowball USB microphone | any USB port |
| Arducam OV5647 camera, Pi 5 22-pin ribbon | CSI camera connector |
| microSD card (16 GB or more), 5 female-to-female jumper wires | |

## 2. Wiring (Pi powered OFF)

Do all wiring with the Pi unplugged. Header pin numbers are the
physical pins of the 40-pin header (run `pinout` on the Pi to see the
numbering).

| Part | Part pin | Pi header pin | Signal |
|---|---|---|---|
| PIR | VCC | pin 2 | 5 V |
| PIR | GND | pin 6 | GND |
| PIR | OUT | pin 11 | GPIO17 |
| Button | `S` | pin 13 | GPIO27 (the Pi's pull-up is used; pressed = low) |
| Button | `-` | pin 14 | GND |
| Button | middle pin | not connected | |
| RTC cell | JST plug | J5 `BAT` | |

- **Camera:** connect the ribbon to the Pi's camera connector (contacts
  facing the right way, latch closed). **Never unplug the camera ribbon
  while the Pi is powered**: it can damage the camera or the Pi.
  Use the connector printed **CAM/DISP 0** on the board.
- **Microphone:** any USB port. It is safe to unplug and replug while
  the system runs (the system reports it and recovers).
- **PIR:** leave its two knobs at factory settings. Unplug it only at
  its connector, never by pulling single wires.
- **RTC battery:** required. Wall time after a power cut comes from it.
  Leave trickle charging OFF unless the cell is a rechargeable (ML)
  type.

## 3. Set up the Pi (once)

1. Flash Raspberry Pi OS based on Debian 13 (Trixie) with Raspberry Pi
   Imager (our Pi: `Debian GNU/Linux 13 (trixie)`, libgpiod 2.2.1; the
   OS must ship libgpiod 2.0 or newer). In the Imager settings, set a
   user name and password and enable SSH.
2. Boot the Pi and log in (keyboard + screen, or SSH).
3. Install the build tools and libraries:
   ```sh
   sudo apt update
   sudo apt install -y git build-essential pkg-config \
       libgpiod-dev gpiod libasound2-dev alsa-utils rpicam-apps
   ```
   Check that libgpiod is new enough (must print 2.0 or higher):
   ```sh
   pkg-config --modversion libgpiod
   ```
4. Check each part with stock tools before building anything:
   ```sh
   rpicam-still -o test.jpg        # camera: should save a photo
   arecord -l                      # mic: should list "card N: Snowball"
   gpiomon GPIO17                  # PIR: "rising" when you wave (Ctrl-C to stop)
   gpiomon --bias=pull-up GPIO27   # button: "falling" on press, "rising" on release
   timedatectl                     # RTC: "RTC time" should be set
   ```
   The OV5647 is detected automatically (`camera_auto_detect=1`, the
   default in `/boot/firmware/config.txt`); no `dtoverlay` line is needed.
5. Keep the logs across power cuts. Raspberry Pi OS keeps the system
   journal in RAM only (`Storage=volatile`), so a power cut erases every
   log line, including the hourly `soak:` lines. Override it:
   ```sh
   sudo mkdir -p /etc/systemd/journald.conf.d
   printf '[Journal]\nStorage=persistent\n' | \
       sudo tee /etc/systemd/journald.conf.d/99-pss-persistent.conf
   sudo systemctl restart systemd-journald
   ```
   Check after the next reboot: `journalctl --list-boots` lists more than
   one boot.

## 4. Build and test

```sh
git clone https://github.com/Owen-Pendleton/Portable-Security-System.git pss
cd pss
make           # builds into build/: supervisor, hub, camd, pird, micd, pss
make test      # unit and end-to-end tests; ends with "all tests passed"
```

`make` must build all six programs on the Pi. (On a machine without
libgpiod 2 or ALSA, `pird` and `micd` are skipped with a note; the rest
builds and the tests still run.) Other checks: `make asan` (sanitizers),
`make memcheck` (valgrind), `make netcheck` (no network code).

To copy a tree from another machine to the Pi and build it there
instead of cloning: `make deploy PI=<user>@<pi-address>`.

## 5. Install and start

```sh
deploy/install-service.sh
```

This installs a systemd service (`pss`) that starts the supervisor at
every boot, and starts it now. The supervisor starts and keeps running
the four daemons listed in `deploy/pss.conf` (`hub`, `camd`, `pird`,
`micd`), restarting any that stop. After this, plugging the Pi in is
enough; no keyboard or screen is needed.

The microphone is found by name (`plughw:CARD=Snowball` in
`deploy/pss.conf`). If `arecord -l` shows a different card name, change
it there and run `sudo systemctl restart pss`.

To uninstall: `deploy/install-service.sh --remove`.

## 6. Use it

**Arm button:**
- Press once: the system arms after 60 s (time to leave the room).
  Pressing again during those 60 s cancels.
- While armed, a person entering (motion **and** a door or voice sound
  within 5 s) is recorded as an ENTRY and the camera takes a burst of
  photos.
- After an ENTRY you have 30 s to press the button: the entry is marked
  `owner` and the system disarms. If nobody presses, it stays armed.
- Press while armed (no entry): disarms.

**Commands** (on the Pi, or over SSH):
```sh
build/pss status    # health of each sensor and the arm state, right now
build/pss events    # every recorded event, with photo folders
```

Example `pss status`:
```
System:        running (up 12m59s)
Arm state:     DISARMED
Motion (PIR):  ok (last motion 1 s ago)
Camera:        ok
Microphone:    NOT CONNECTED (last heard 25 s ago)
Event:         none open
```

Photos are under `/var/lib/pss/clips/<event number>.dir/`.

**Logs:** `journalctl -u pss -f` (every daemon logs there).
`systemctl status pss` shows whether the service is running.

## 7. Things to know

- After every boot the PIR ignores motion for 60 s while it warms up.
- An event stays open until the room has been quiet for 30 s.
- Motion with no matching sound is logged as MOTION (no photos).
- The system makes no network connections; there is no web page or
  cloud service.
- Tuning mode (prints a score for every sound, used to set the
  thresholds): add `--tune` to the `hub` line in `deploy/pss.conf`, then
  `sudo systemctl restart pss`.

## 8. Repository layout

| Path | Contents |
|---|---|
| `src/capture/` | `pird` (PIR + button, GPIO), `micd` (USB mic), `camd` (camera) |
| `src/hub/`, `src/analysis/` | hub: sound detection, sensor fusion, arm state machine |
| `src/store/` | crash-safe event log and photo storage |
| `src/supervisor/` | starts, watches and restarts the daemons |
| `src/cli/` | the `pss` command |
| `deploy/` | systemd service, daemon list, install script |
| `tests/` | unit and end-to-end tests (`make test`) |
| `eval/` | raw measurement logs used in EVALUATION.md |
| `CLAUDE-TRANSCRIPTS/` | AI session transcripts, per partner |
