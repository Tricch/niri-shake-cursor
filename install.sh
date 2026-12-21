#!/usr/bin/env bash
# One-step installer: build, install, set up input access, add niri autostart.
# Asks before every step that needs sudo or edits your config.
set -euo pipefail
cd "$(dirname "$0")"

ask() { read -r -p "$1 [Y/n] " a; [[ -z $a || $a == [Yy]* ]]; }

missing=()
for c in cc make pkg-config wayland-scanner python3; do command -v "$c" >/dev/null || missing+=("$c"); done
pkg-config --exists wayland-client wayland-cursor 2>/dev/null || missing+=("wayland dev files")
if (( ${#missing[@]} )); then
  echo "Missing: ${missing[*]}"
  echo "  Fedora:        sudo dnf install gcc make wayland-devel pkgconf python3"
  echo "  Debian/Ubuntu: sudo apt install build-essential libwayland-dev libwayland-bin pkg-config python3"
  echo "  Arch:          sudo pacman -S base-devel wayland pkgconf python"
  exit 1
fi

make test
make install

need_relogin=0
if ! id -nG "$USER" | grep -qw input; then
  echo "Reading mouse movement needs the 'input' group (it can read all keyboard/mouse events)."
  if ask "Add $USER to group 'input' (sudo)?"; then
    sudo usermod -aG input "$USER"; need_relogin=1
  fi
fi

if ! ls -l /dev/input/event* 2>/dev/null | awk '{print $4}' | grep -qx input; then
  echo "/dev/input/event* is not owned by group 'input' on this system."
  if ask "Install udev rule so it is (sudo)?"; then
    sudo cp udev/99-input-group.rules /etc/udev/rules.d/
    sudo udevadm control --reload && sudo udevadm trigger
  fi
fi

cfg="$HOME/.config/niri/config.kdl"
line='spawn-at-startup "sg" "input" "-c" "niri-shake-cursor"'
if [[ -f $cfg ]] && ! grep -q niri-shake-cursor "$cfg"; then
  if ask "Add autostart line to $cfg?"; then printf '\n%s\n' "$line" >> "$cfg"; fi
elif [[ ! -f $cfg ]]; then
  echo "No niri config found. Add this to your compositor's autostart: $line"
fi

echo
echo "Done. Make sure ~/.local/bin is on your PATH."
(( need_relogin )) && echo "Log out and back in once so the new group takes effect." || echo "Log out and back in, or run: sg input -c niri-shake-cursor &"
