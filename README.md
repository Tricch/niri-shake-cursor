# niri-shake-cursor

Lost your mouse pointer? **Shake the mouse and it grows big**, like macOS. Stop shaking and it shrinks back.

Made for the [niri](https://github.com/YaLTeR/niri) Wayland compositor on Linux.

## Install

You need a terminal and about two minutes.

**1. Get the build tools** (skip if you already have them)

| Your system | Command |
|-------------|---------|
| Fedora | `sudo dnf install gcc make wayland-devel pkgconf python3 git` |
| Debian / Ubuntu | `sudo apt install build-essential libwayland-dev libwayland-bin pkg-config python3 git` |
| Arch | `sudo pacman -S base-devel wayland pkgconf python git` |

**2. Run the installer**

```sh
git clone https://github.com/Tricch/niri-shake-cursor
cd niri-shake-cursor
./install.sh
```

It asks before it does anything that needs your password or changes your settings. Answer **Y** to each question. It will:

- build and install the program to `~/.local/bin`
- let your account read mouse movement (the `input` group, so the program can see you shaking)
- make niri start it at login

**3. Log out and back in.** That's it. Shake your mouse.

> `~/.local/bin` must be on your `PATH`. Most distros already do this. If the shake does nothing after logging in, run `echo $PATH` and check.

## Using it

Shake the mouse left and right. The harder you shake, the bigger the pointer gets. Stop, and it shrinks back after a moment. Right-click to reset it at once.

Want it bigger, smaller, or less touchy? See [Configuration](#configuration) below.

## Problems?

| What you see | What to do |
|--------------|------------|
| Nothing happens when I shake | Log out and back in once after installing. Then run `pgrep -af niri-shake-cursor`. If nothing is listed, it isn't running. |
| `no readable pointer devices` | Your account isn't in the `input` group yet. Re-run `./install.sh`, answer Y, then log out and back in. |
| It triggers when I'm not shaking | Raise `MIN_TRAVEL` (see [Configuration](#configuration)). |
| The pointer looks wrong | Your cursor theme may be missing. The default is `Catppuccin-Mocha-Lavender-Cursors`. You can change it in the config. |
| Two big pointers fight | Only one copy should run. Run `pkill -f niri-shake-cursor` and log in again. |

## Uninstall

```sh
rm ~/.local/bin/niri-shake-cursor ~/.local/bin/niri-bigcursor
rm -r ~/.local/share/icons/shake-big
```

Then delete the `niri-shake-cursor` line from `~/.config/niri/config.kdl`.

---

## For developers

How it works, manual install, tuning and the project layout.

### How it works

Wayland gives clients no global pointer position, and a compositor has no "shake" hook. So the project has two parts:

| Part | File | Job |
|------|------|-----|
| Detector | `bin/niri-shake-cursor` (Python) | Reads raw motion from `/dev/input/event*` (mice via `REL_X/Y`, touchpads via `ABS_X/Y`). Counts direction reversals on each axis; a reversal only counts if the stroke before it travelled at least `MIN_TRAVEL` device counts. Enough reversals on one axis inside `WINDOW` seconds = a shake. |
| Overlay | `src/bigcursor.c` (C) | A fully transparent, fullscreen `wlr-layer-shell` surface at the overlay layer. Its only purpose: when the pointer enters it, the client sets a custom cursor image of any size. Sizes arrive on stdin (one px value per line); the cursor chases the latest one with smoothing, and shrinks with an ease-in when the process gets SIGTERM. |

While shaking, the detector starts the overlay and writes a target size. The target is `SMALL` at the first shake and rises to `BIG` as the reversal count climbs. **The size only ever grows during one shake**; it never pulses down mid-shake. After `HOLD` seconds without a shake the overlay is terminated and the cursor shrinks back and disappears. No compositor config reload is involved.

Below ~96 px the overlay shows your normal cursor theme art; above that it switches to the sharp 256 px art in `assets/shake-big`, so large sizes don't look blurry.

### Requirements

- niri (or another wlr-layer-shell compositor), Linux
- Python 3.8+
- To build: a C compiler, `make`, `pkg-config`, `wayland-scanner`, and the development files for `wayland-client` and `wayland-cursor`
  - Fedora: `sudo dnf install gcc make wayland-devel pkgconf`
  - Debian/Ubuntu: `sudo apt install build-essential libwayland-dev libwayland-bin pkg-config`
- Read access to `/dev/input/event*` (see below)
- The cursor theme set in `THEME` (default `Catppuccin-Mocha-Lavender-Cursors`) installed

### Manual install

`./install.sh` does all of this for you (it asks before each `sudo` or config edit). To do it by hand:

```sh
git clone https://github.com/Tricch/niri-shake-cursor
cd niri-shake-cursor
make test      # runs the shake-detection self-test
make install   # to ~/.local/bin (override with PREFIX=/usr/local), plus the big-cursor theme
```

Make sure `~/.local/bin` is on your `PATH`, then set up input access and autostart below. `make clean` removes `build/`.

#### Input device access

Reading raw input needs the `input` group:

```sh
sudo usermod -aG input "$USER"
```

Then **log out and back in**. A shell started before that still lacks the group (check with `id`).

Some systems don't give `/dev/input/event*` to group `input`. Check with `ls -l /dev/input/event*`. If the group is wrong or just a number, install the included rule:

```sh
sudo cp udev/99-input-group.rules /etc/udev/rules.d/
sudo udevadm control --reload && sudo udevadm trigger
```

Being in `input` lets a program read every keyboard and mouse event. Only add yourself if you're comfortable with that.

#### Start at login

Add this to `~/.config/niri/config.kdl` (also in `examples/niri-startup.kdl`):

```kdl
spawn-at-startup "sg" "input" "-c" "niri-shake-cursor"
```

`sg input -c` runs the script with the `input` group even if your session was started without it.

### Configuration

Edit the constants at the top of `bin/niri-shake-cursor` (re-run `make install` afterwards, or edit the installed copy), then restart it.

| Constant | Default | Meaning |
|----------|---------|---------|
| `THEME` | `Catppuccin-Mocha-Lavender-Cursors` | Cursor theme for small sizes |
| `SMALL` | `64` | Size in px at the first shake |
| `BIG` | `256` | Size in px at full frenzy |
| `REVERSALS` | `4` | Direction flips inside `WINDOW` needed to count as a shake |
| `WINDOW` | `1.0` | Seconds the flips are counted over |
| `MIN_TRAVEL` | `200` | Minimum stroke length (device counts) for a flip to count. Raise it if hand jitter triggers it |
| `HOLD` | `0.4` | Seconds after the last shake before shrinking back |
| `RAMP` | `8` | Extra flips beyond `REVERSALS` that reach `BIG` |
| `MOUSE_RAMP` | `3` | Same as `RAMP`, used while the motion comes from a mouse |

Using a different theme for large sizes: put a single 256 px cursor in `assets/shake-big/cursors/` (`default` and `left_ptr`), and see the third argument passed to `niri-bigcursor` in the script.

To try it without the Python wrapper, feed sizes by hand:

```sh
(for s in 64 128 256 128 64; do echo $s; sleep 0.5; done) | niri-bigcursor Catppuccin-Mocha-Lavender-Cursors 64 shake-big
```

### Troubleshooting

- **`no readable pointer devices`**: you aren't in `input` in this session. See [Input device access](#input-device-access).
- **Nothing happens when shaking**: run `niri-shake-cursor --selftest`, then check `pgrep -af niri-shake-cursor`. Only run one copy; two copies each start their own overlay and fight over the cursor.
- **Cursor looks small or wrong**: confirm `THEME` exists in `~/.local/share/icons` or `/usr/share/icons`, and that `assets/shake-big` was installed to `~/.local/share/icons/shake-big`.
- **Build error about `nop` / incompatible pointer types**: the Makefile pins `-std=gnu17` because newer GCC defaults to C23, which reads `void nop()` as taking no arguments. Don't override `CFLAGS` without it.

### Layout

```
bin/niri-shake-cursor       shake detector + overlay supervisor
src/bigcursor.c             layer-shell overlay that sets the big cursor
protocols/*.xml             wayland protocol XML; headers are generated at build time
assets/shake-big/           256 px cursor art (derived from Catppuccin Mocha Lavender cursors, MIT)
udev/99-input-group.rules   gives group `input` access to /dev/input/event*
examples/niri-startup.kdl   autostart line
Makefile                    build / install / test
```

### Limitations

- Needs raw input access (the `input` group), which is a real privilege. A compositor-side feature would avoid it.
- It reads all pointer devices, including touchpad gestures that move a lot in two directions.
- Only the arrow cursor is enlarged; text and resize cursors get the same big arrow while the overlay is up.
- Not tested on compositors other than niri.

## License

MIT. See [LICENSE](LICENSE). The cursor art in `assets/shake-big` is derived from the [Catppuccin cursors](https://github.com/catppuccin/cursors), also MIT.
