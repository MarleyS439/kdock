<div align="center">
  <img src="data/io.github.marleys439.kdock.svg" width="96" height="96" alt="KDock icon" />
  <h1>KDock</h1>
  <p><strong>Manage Docker containers, images, volumes and networks in KDE Plasma</strong></p>
  <p>
    <a href="https://github.com/MarleyS439/kdock/actions/workflows/ci.yml"><img src="https://github.com/MarleyS439/kdock/actions/workflows/ci.yml/badge.svg" alt="CI" /></a>
    <a href="https://github.com/MarleyS439/kdock/releases/latest"><img src="https://img.shields.io/github/v/release/MarleyS439/kdock" alt="Latest release" /></a>
    <img src="https://img.shields.io/badge/Desktop-KDE%20Plasma%206-1D99F3.svg" alt="KDE Plasma 6" />
    <img src="https://img.shields.io/badge/Qt-6.6%2B-41CD52.svg" alt="Qt 6.6+" />
    <a href="LICENSE"><img src="https://img.shields.io/badge/License-Proprietary%2C%20free%20to%20use-lightgrey.svg" alt="License: proprietary, free to use" /></a>
  </p>
  <p>
    <a href="https://marleys439.github.io/kdock/"><strong>Website</strong></a> ·
    <a href="https://github.com/MarleyS439/kdock/releases/latest"><strong>Download</strong></a> ·
    <a href="https://marleys439.github.io/">More apps</a> ·
    <a href="README.pt-BR.md">Português (Brasil)</a>
  </p>
</div>

---

**KDock** is a native desktop app for **KDE Plasma 6** (**C++20 / Qt 6 / Kirigami / Breeze**) that manages the Docker engine on your computer: start, stop and remove containers, follow their logs, see CPU and memory use, pull and run images, and clean up volumes, networks and unused data. It talks to Docker through the regular `docker` command, so it uses the same daemon, context and permissions as your terminal.

The interface follows the system language and is available in **English** and **Brazilian Portuguese**.

## Screenshots

<p align="center">
  <img src="docs/screenshots/containers.png" width="49%" alt="Containers with live CPU and memory use" />
  <img src="docs/screenshots/images.png" width="49%" alt="Local images with Pull and Run" />
  <img src="docs/screenshots/logs-dark.png" width="49%" alt="Live container logs in Breeze Dark" />
  <img src="docs/screenshots/system-dark.png" width="49%" alt="Engine details and disk usage in Breeze Dark" />
</p>

All screenshots use the built-in sample data (see [Sample data](#sample-data)); light and dark versions of every page are in [`docs/screenshots/`](docs/screenshots/).

## Features

1. **Containers**
   * Every container (running, paused, stopped, created) with its image, status, published ports and Compose project.
   * Live **CPU and memory use** of running containers, updated with the list.
   * **Start, stop, pause/resume, restart and remove** (a running container is force-removed only after you confirm).
   * **Live logs**: the last 300 lines, then new lines as they arrive, with Follow, Copy and Clear.
   * **Open a shell** inside a running container in Konsole (`bash`, or `sh` when bash is missing).
   * **Open in the browser** the first web port published on the local machine (`http://localhost:<port>`).
   * **Inspect**: the full `docker inspect` JSON, with a copy button.
   * Search by name, image, Compose project or ID, and filter by All / Running / Stopped.
2. **Compose**
   * Running **stacks are discovered automatically** (`docker compose ls`) and grouped with their running/total service counts.
   * **Add a `docker-compose.yml`** from disk to register a stack; KDock validates it and remembers it between sessions, so you can start a stack that is currently down.
   * **Up** (`up -d`), **Stop**, **Start**, **Restart**, and **Down** (with an optional *remove volumes* that warns it deletes data), each confirmed where it is destructive.
   * **Pull images** for the whole stack (`docker compose pull`), with live output.
   * **Live aggregated logs** of every service, and **Inspect** the merged configuration (`docker compose config`).
   * **Remove from list** a saved stack without touching its containers.
3. **Run a container** from any image: name, ports, environment variables, volumes, restart policy and auto-remove (`--rm`).
4. **Images**: local images with tag, size and age; **pull** with progress; run, inspect and remove.
5. **Volumes**: driver and mount point; inspect, remove (with a warning that the data is lost) and prune unused volumes.
6. **Networks**: driver and scope; the built-in `bridge`, `host` and `none` networks are marked and cannot be removed; inspect, remove and prune unused networks.
7. **System**: engine version, operating system, storage driver, Docker root folder, container totals, **disk usage** (`docker system df`) and **Prune System** (stopped containers, unused networks, dangling images and build cache; volumes are kept).
8. **When Docker is not available**, KDock explains why (not installed, no permission on the socket, daemon stopped) and offers **Start Docker Service**, which runs `systemctl start docker` through polkit.
9. **Plasma integration**: Breeze look, system tray icon with the number of running containers (click to show or hide the window; menu with Refresh and Quit), single instance, automatic refresh every 5 seconds.

## Install

### Arch Linux and derivatives (CachyOS, EndeavourOS, Manjaro)

Download the `.pkg.tar.zst` package and `SHA256SUMS` from the [latest release](https://github.com/MarleyS439/kdock/releases/latest), then:

```bash
sha256sum -c SHA256SUMS --ignore-missing
sudo pacman -U kdock-*-x86_64.pkg.tar.zst
```

### Other distributions: one-line installer

```bash
curl -fsSL https://raw.githubusercontent.com/MarleyS439/kdock/main/install.sh | bash
```

The installer downloads the source code to a temporary folder, checks the build tools, builds KDock and installs it for your user only, in `~/.local` (no root needed). It **never runs `sudo`**: if something is missing, it prints the exact install command for Arch, Debian/Ubuntu, Fedora or openSUSE and stops. Running it again updates KDock. Options (after `bash -s --`):

| Option | What it does |
| --- | --- |
| `--dry-run` | Shows every step without changing anything |
| `--yes` | Does not ask for confirmation |
| `--uninstall` | Removes what the installer installed |
| `--ref vX.Y.Z` | Builds a specific version (default: `main`) |
| `--prefix DIR` | Installs somewhere other than `~/.local` |

```bash
curl -fsSL https://raw.githubusercontent.com/MarleyS439/kdock/main/install.sh | bash -s -- --dry-run
curl -fsSL https://raw.githubusercontent.com/MarleyS439/kdock/main/install.sh | bash -s -- --uninstall
```

If `~/.local/bin` is not in your `PATH`, start KDock from the application menu or with `~/.local/bin/kdock`.

### Requirements

* KDE Plasma 6, or another desktop with Qt 6.6+ and KDE Frameworks 6.8+ (Kirigami, CoreAddons, I18n, DBusAddons, StatusNotifierItem, IconThemes, WindowSystem, qqc2-desktop-style).
* Docker with the `docker` command line tool (Docker Engine, rootless Docker or a remote engine set with `docker context`).
* Optional: `polkit` (to start the Docker service from the app) and `konsole` (to open a shell in a container).

## Usage

Open **KDock** from the application menu. The sidebar switches between Containers, Images, Volumes, Networks and System, and shows how many items each page has. Lists refresh every 5 seconds; the button at the bottom of the sidebar refreshes right away.

* To run a new container, use **Run Container** on the Containers page, or **Run** next to an image. Ports, variables and volumes are separated by commas or new lines (`8080:80, 8443:443`).
* Hover over the buttons of a container to see what each one does.
* Clicking the tray icon hides or shows the window; its menu also has Refresh and Quit.

### Sample data

```bash
kdock --mock
```

Opens KDock with a built-in, made-up Docker host (nginx, PostgreSQL, Redis, Grafana and others). Nothing is run and nothing is changed; actions only show a message. `KDOCK_MOCK=1` does the same.

## Docker permissions

KDock runs the `docker` command as your user, so it can do exactly what `docker` can do in your terminal. If KDock says *Permission denied while connecting to the Docker socket*, pick one of these:

* **docker group** (simplest): `sudo usermod -aG docker "$USER"`, then log out and back in. Members of the `docker` group can control the daemon, which is **equivalent to root access** on the machine; only add users you trust.
* **Rootless Docker** (safer): run the daemon as your own user, following the [rootless mode guide](https://docs.docker.com/engine/security/rootless/), then select it with `docker context use rootless` so KDock and the terminal use it automatically.

If the daemon is stopped, **Start Docker Service** asks for your password through polkit and runs `systemctl start docker`. KDock never asks for root for anything else.

## Security notes

* KDock does not keep any data of its own and does not connect to the internet; it only runs `docker` commands (`docker pull` downloads from the registries configured in Docker).
* **Remove** and **Prune** cannot be undone. Removing a volume deletes its data; KDock asks for confirmation first.
* Environment variables typed in *Run Container* are passed to `docker run` as arguments and stored in the container configuration, where **Inspect** shows them. Avoid typing secrets there; use Docker secrets or an env file instead.
* **Open in the browser** only opens `http://localhost:<port>` addresses of ports the container publishes.

## Build from source

Build dependencies: CMake ≥ 3.22, Extra CMake Modules ≥ 6.8, a C++20 compiler, `gettext`, Qt ≥ 6.6 (`Core`, `Gui`, `Widgets`, `Qml`, `Quick`, `QuickControls2`, `DBus`, `Test`) and KDE Frameworks ≥ 6.8 (`CoreAddons`, `I18n`, `DBusAddons`, `StatusNotifierItem`, `IconThemes`, `WindowSystem`, `Kirigami`).

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX="$HOME/.local"
cmake --build build -j
QT_QPA_PLATFORM=offscreen ctest --test-dir build --output-on-failure
cmake --install build
```

The license allows building the official, unmodified source code for your own use.

* `tools/update-translations.sh` extracts the strings from the C++ and QML code into `po/kdock.pot` and merges them into `po/pt_BR/kdock.po`.
* `tools/screenshots.sh` regenerates `docs/screenshots/` from the sample data, in Breeze Light and Breeze Dark, without touching your settings (`KDOCK_SCREENSHOT`, `KDOCK_SCREENSHOT_SECTION`, `KDOCK_SCREENSHOT_SIZE` and `KDOCK_SCREENSHOT_DELAY` drive the capture).

## Continuous integration

* **CI** (`.github/workflows/ci.yml`): on every push and pull request, builds in an Arch Linux container, runs the tests (`QT_QPA_PLATFORM=offscreen`), validates the metainfo, the `.desktop` entry, the translations and the shell scripts, and checks the license header of every source file.
* **Release** (`.github/workflows/release.yml`): when a `vX.Y.Z` tag is pushed, checks that the version matches in `CMakeLists.txt`, `packaging/PKGBUILD` and the metainfo, builds the Arch package from the tag with `packaging/PKGBUILD` (tests included), and publishes the package and `SHA256SUMS` to the release, with the notes from `.github/release-notes/vX.Y.Z.md`.

To ship a version: update the version in those three files, write the notes, commit, then run `git tag -a vX.Y.Z -m "KDock X.Y.Z" && git push origin main vX.Y.Z`.

## License

Copyright © 2026 MarleyS439. All rights reserved.

KDock is **proprietary software**. Anyone, including companies, may download the official releases and install and use them for free, on any number of computers. Redistributing it (including on the AUR, Flathub or app stores), selling it, modifying it, creating derivative versions or reusing the code in other projects is **not** allowed without written permission. The source code is public for reference and security review only. See [LICENSE](LICENSE) for the full terms; to ask for other permissions, open an issue.

Docker is a trademark of Docker, Inc.; KDock is not affiliated with or endorsed by Docker, Inc. Third-party libraries used by KDock (Qt, KDE Frameworks) remain under their own licenses. See [THIRD-PARTY-NOTICES.md](THIRD-PARTY-NOTICES.md).
