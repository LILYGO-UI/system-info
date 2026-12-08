# System Information

**English** | [简体中文](README.zh-CN.md)

System Information is a read-only hardware browser for LILYGO UI on CM0 and K230.
Use it to check which devices Linux recognizes, how much storage is available, or
which IP addresses an interface has. It works offline and reads the information
available to the current user. The C++17 application uses LILYGO UI AppKit and
LVGL 9.5 and includes an SDL2 desktop simulator.

## Preview

| Memory in landscape | Device overview in portrait |
| --- | --- |
| <img src="assets/previews/preview1.png" alt="Physical memory and swap usage in the simulator" width="520"> | <img src="assets/previews/portrait.png" alt="Device overview with the category list in the simulator" width="200"> |

Both previews use a Linux test filesystem. When you run the application, it reads the local machine.

## Features

| Category | What you can inspect |
| --- | --- |
| System | Device model, hostname, operating system, kernel version, and hardware summary |
| Hardware | CPU, physical memory and swap, mounted volumes, block devices and partitions, graphics drivers, displays, cameras, and power supplies |
| Interfaces & Buses | USB vendor and product IDs, SPI controllers and chip selects, LoRa modules, and registered I²C adapters and device addresses |
| Network & Wireless | Wi-Fi and Ethernet interfaces, link state, IPv4 and IPv6 addresses, Bluetooth controllers, and software and hardware radio switches |

Open **Storage** to check free space on mounted system and local volumes. Open
**Block Devices** to find a disk or partition even when it is unmounted. On the
**SPI** page, a LoRa entry shows where its chip model came from. Sources include
the device tree, kernel device identifiers, the active Meshtastic configuration,
and the K230 radio runtime configuration. When only the board wiring is known,
**Chip model** reads **Unconfirmed** and **Board support** lists the supported models.

Select a category to read it, or tap **Refresh** to read it again. The footer
shows the category and time of the last read. On a narrow screen, **Menu** opens
the category list, **Back** returns to the detail view, and the circular arrow
refreshes it. A category with no readable data displays a notice.

## Development environment

From the LILYGO UI workspace, enter the application directory and initialize
the pinned AppKit submodule. Run the remaining commands from this directory.

```sh
cd system-info
git submodule update --init --recursive
```

AppKit includes the LVGL 9.5.0 source archive. LPM reads the application ID,
version, and architecture mappings from [lpm.toml](lpm.toml). The simulator
and device build configurations are in [CMakePresets.json](CMakePresets.json).

### Host dependencies

The simulator uses CMake 3.21 or newer, Make, a C/C++ compiler with C++17
support, `patch`, pkg-config, SDL2, and FreeType. LPM requires Python 3.11 or newer.

**Debian 12+ / Ubuntu 24.04+**

```sh
sudo apt update
sudo apt install build-essential cmake git pkg-config patch libsdl2-dev \
  libfreetype6-dev python3 python3-venv python3-pip
```

**macOS** (Xcode Command Line Tools and Homebrew)

```sh
xcode-select --install  # If the Command Line Tools are not installed
brew install cmake git pkg-config patch sdl2 freetype python
```

### LPM

Install LPM in a local virtual environment and check that it can read the project metadata.

```sh
python3 -m venv .venv
. .venv/bin/activate
python -m pip install "git+https://github.com/LILYGO-UI/lpm.git"
lpm metadata --format cmake
```

In a new terminal, run `. .venv/bin/activate` again. CMake can also use an existing LPM
installation from `PATH` or one selected with `-DLPM_EXECUTABLE=/path/to/lpm`.

## Build and test

### Desktop simulator

From a graphical desktop session, build and start the simulator in the foreground.

```sh
lpm start --foreground
```

LPM builds the `host-simulator` preset in `build/host-simulator/`. To reopen
the existing build, use `lpm start --no-build --foreground`.

On Linux, the inventory reads `procfs` and `sysfs`. On macOS, the simulator
shows the host overview, CPU, total memory, and system volume. Pages that need
Linux drivers display an unavailable-data notice.

### Tests

```sh
lpm test
```

| Test | Coverage |
| --- | --- |
| `system-info-core` | All inventory categories, missing data, capacity calculations, and device filtering |
| `system-info-spi-lora` | SPI bus and chip-select matching, CM0 and K230 LoRa model sources, and unconfirmed models |
| `system-info-view-model` | Category selection, refresh, and device removal |
| `system-info-render-portrait` | Category navigation and rendering at 568 × 1232 |
| `system-info-render-landscape` | Category navigation and SPI/LoRa rendering at 1232 × 568 |
| `system-info-render-compact` | Menu and detail navigation at 320 × 480 |

The render tests write `system-info-portrait.ppm`, `system-info-landscape.ppm`,
and `system-info-compact.ppm` to `build/host-simulator/`. The landscape test
also writes `system-info-landscape.ppm.spi.ppm` for the SPI page.

<details>
<summary>Run the host build and tests directly with CMake</summary>

```sh
cmake --preset host-simulator
cmake --build --preset host-simulator --parallel
ctest --preset host-simulator
./build/host-simulator/lilygo-ui-system-info --display sdl
```

</details>

## Device packages

The Debian package is `lilygo-ui-system-info`. Copy the `.deb` for your device
architecture from `dist/` to the device, then install it with APT from the
directory containing the file. For example, for version 0.1.1 on CM0, run

```sh
sudo apt install ./lilygo-ui-system-info_0.1.1_arm64.deb
```

Open **System Information** from the launcher (ID `cc.lilygo.ui.SystemInfo`).
The Debian package depends on `lilygo-ui-appkit-dev` 0.1.0 or newer for the shared fonts.

### CM0 · Raspberry Pi OS (arm64)

Install `gcc-aarch64-linux-gnu`, `g++-aarch64-linux-gnu`, and `dpkg-dev` on a
Debian/Ubuntu build host. On Apple Silicon, use `brew install aarch64-unknown-linux-gnu dpkg llvm`.
Build the Debian package with the `cm0-cross` preset through LPM.

```sh
lpm pack --arch arm64
```

The first configure downloads CM0 BSP `0.1.0`, verifies its SHA-256, and caches
the sysroot in `.cache/cm0-bsp/0.1.0/sysroot/`. This BSP lacks `var/lib/dpkg/info`.
On the first pack, CPack downloads matching ARM64 runtime packages from Debian and
Raspberry Pi, verifies their SHA-256 checksums, and uses their file lists and
symbol metadata to calculate `Depends`. Later packs reuse `build/cm0-cross/cm0-deb-cache/`.
A BSP with complete dpkg metadata uses its own records. See the [CM0 packaging script](cmake/Cm0PackageSysroot.cmake).

<details>
<summary>Build the CM0 package directly with CMake and CPack</summary>

```sh
cmake --preset cm0-cross
cmake --build --preset cm0-cross --parallel
cpack --config build/cm0-cross/CPackConfig.cmake -B dist
```

</details>

### K230 · Debian (riscv64)

Install `gcc-riscv64-linux-gnu`, `g++-riscv64-linux-gnu`, and `dpkg-dev` on a
Debian/Ubuntu build host, or use `brew install llvm lld dpkg` on macOS.

```sh
lpm pack --arch riscv64
```

The `k230-debian` build downloads the pinned Debian BSP from `LILYGO-UI/canaan-gen`,
verifies its SHA-256, and caches it under `.cache/k230-bsp/20261116T104343Z/`. To use an existing Debian
sysroot, set `LILYGO_UI_DEBIAN_SYSROOT` before the first configure. See the [K230 BSP configuration](cmake/k230-bsp.cmake).

### K230 · Buildroot

On a Linux build host, point `LILYGO_UI_K230_SDK` to the Buildroot output for
the board image. It must contain `host/` and `staging/`. The `k230-cross` preset
produces a `.tar.gz` archive in `dist/`.

```sh
export LILYGO_UI_K230_SDK=/path/to/k230_linux_sdk/output/k230_canmv_t_display_rm69a10_defconfig
cmake --preset k230-cross
cmake --build --preset k230-cross --parallel
cpack --config build/k230-cross/CPackConfig.cmake -B dist
```

## Troubleshooting

| Symptom | What to check |
| --- | --- |
| `lpm is required to read project metadata` | Activate `.venv` and run `lpm metadata --format cmake` from the application directory. |
| CMake cannot find `LilyGoUI` or the bundled LVGL source | Run `git submodule update --init --recursive` from the application directory. |
| The simulator cannot find SDL2 or FreeType | Check the host development packages with `pkg-config --modversion sdl2 freetype2`. |
| A device or field is missing | On Linux, check that the driver exposes the entry under `/proc` or `/sys` to the current user, then tap **Refresh**. |

## Documentation

- Inventory pages, Linux data sources, and test fixtures (Chinese) — [Data sources and tests](docs/00-overview.md).
- Responsive layouts, typography, and visual checks (Chinese) — [UI development guidelines](docs/01-user-interface.md).
