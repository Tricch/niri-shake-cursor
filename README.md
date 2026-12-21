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

Shake the mouse left and right. The harder you shake, the bigger the pointer gets. Stop, and it shrinks back after a moment.

Want it bigger, smaller, or less touchy? See [Configuration](DEVELOPING.md#configuration) in the developer guide.

## Problems?

| What you see | What to do |
|--------------|------------|
| Nothing happens when I shake | Log out and back in once after installing. Then run `pgrep -af niri-shake-cursor`. If nothing is listed, it isn't running. |
| `no readable pointer devices` | Your account isn't in the `input` group yet. Re-run `./install.sh`, answer Y, then log out and back in. |
| It triggers when I'm not shaking | Open [DEVELOPING.md](DEVELOPING.md#configuration) and raise `MIN_TRAVEL`. |
| The pointer looks wrong | Your cursor theme may be missing. The default is `Catppuccin-Mocha-Lavender-Cursors`. You can change it in the config. |
| Two big pointers fight | Only one copy should run. Run `pkill -f niri-shake-cursor` and log in again. |

## Uninstall

```sh
rm ~/.local/bin/niri-shake-cursor ~/.local/bin/niri-bigcursor
rm -r ~/.local/share/icons/shake-big
```

Then delete the `niri-shake-cursor` line from `~/.config/niri/config.kdl`.

## Developers

How it works, manual install, tuning and the project layout are in [DEVELOPING.md](DEVELOPING.md).

## License

MIT. See [LICENSE](LICENSE).
