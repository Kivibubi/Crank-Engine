![Lisans](https://shields.io)
![Dil](https://shields.io)
![Durum](https://shields.io)

# Crank Engine

Crank Engine is a lightweight, custom C++ game engine built with minimal external dependencies, featuring its own X11 windowing layer, OpenGL renderer, audio system, and Python runtime support.

![Engine](engine.png)
---

## 📋 Prerequisites (Linux)

Before building the engine from source, make sure you have **G++** and the required system development libraries (X11, OpenGL, and ALSA) installed for your distribution.

### Ubuntu / Debian
```bash
sudo apt update
sudo apt install build-essential libx11-dev libgl1-mesa-dev libasound2-dev python3
```

### Fedora
```bash
sudo dnf groupinstall "Development Tools" "C Development Tools and Libraries"
sudo dnf install libX11-devel mesa-libGL-devel alsa-lib-devel python3
```

### Arch Linux
```bash
sudo pacman -S --needed base-devel libx11 mesa alsa-lib python
```
![Main Menu](main_menu.png)
---

## 🚀 Quick Start

1. Open the Console app in the folder.

2. Paste this command into the console:
   ```bash
   bash build.sh
   ```

3. Once the build is complete, enter this command:
   ```bash
   bash run.sh
   ```

4. Enjoy the engine!

---

## 📁 Project Structure

- `bin/` — Compiled executables (`crank_gui`, `crank_run`, `crank_cli`)
- `lib/` — Shared engine libraries (`.so`)
- `templates/` — Game project templates (including Python runtime support)
- `tools/` — Utility scripts such as `fontbake.py`
- `build.sh` — Script to compile the engine from source
- `run.sh` — Script to launch the engine GUI

---

## 📄 License

This project is protected under the terms of [LICENSE.md](LICENSE.md).

