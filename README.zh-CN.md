# System Information（系统信息）

[English](README.md) | **简体中文**

系统信息是面向 LILYGO UI 的只读硬件信息浏览器，支持 CM0 和 K230。
可以用它查看 Linux 识别到了哪些设备、存储卷还剩多少空间，以及网络接口分配到了哪些 IP 地址。
应用使用当前账户可读的本机数据，可离线运行。项目基于 C++17、LILYGO UI AppKit 和 LVGL 9.5，
提供用于开发和测试的 SDL2 桌面模拟器。

## 预览

| 横屏 · 内存 | 竖屏 · 设备概览 |
| --- | --- |
| <img src="assets/previews/preview1.png" alt="模拟器显示物理内存与交换空间用量" width="520"> | <img src="assets/previews/portrait.png" alt="模拟器显示设备概览与分类目录" width="200"> |

两张预览图均使用测试用的 Linux 文件树生成。实际运行时，应用读取当前机器的数据。

## 功能

| 分类 | 可查看的项目 |
| --- | --- |
| 系统 | 设备型号、主机名、操作系统、内核版本和硬件摘要 |
| 硬件 | CPU、物理内存与交换空间、已挂载卷、块设备与分区、显卡驱动、显示屏、摄像头和电源 |
| 接口与总线 | USB 厂商与产品 ID、SPI 控制器与片选、LoRa 模块、I²C 适配器与已登记的设备地址 |
| 网络与无线 | Wi-Fi 和以太网接口、链路状态、IPv4 和 IPv6 地址、蓝牙控制器及其软硬件开关状态 |

想看剩余空间，打开 **Storage** 查看已挂载的系统卷和本地设备卷。想确认一块尚未挂载的盘是否已被识别，
打开 **Block Devices** 查看块设备与分区。**SPI** 页按总线和片选列出 LoRa 模块，并标明芯片型号的来源，
例如设备树、内核标识、已启用的 Meshtastic 配置或 K230 电台运行配置。只有板级接线信息时，**Chip model** 显示 **Unconfirmed**，
**Board support** 列出该板适配的型号。

选择分类时，应用读取该分类的数据。点按 **Refresh** 可重新读取，底部显示分类路径和本次读取时间。
窄屏上，点按 **Menu** 打开分类目录，**Back** 返回当前详情，循环箭头按钮用于刷新。分类没有可读数据时，页面会显示提示。

## 开发环境

从 LILYGO UI 工作区进入应用目录，初始化锁定版本的 AppKit 子模块。后续命令均在应用目录执行。

```sh
cd system-info
git submodule update --init --recursive
```

AppKit 随附 LVGL 9.5.0 源码归档。应用标识、版本和架构与预设的对应关系见 [lpm.toml](lpm.toml)。
模拟器和设备的构建配置见 [CMakePresets.json](CMakePresets.json)。

### 主机依赖

模拟器需要 CMake 3.21 或更高版本、Make、支持 C++17 的 C/C++ 编译器、`patch`、pkg-config、SDL2 和 FreeType。
LPM 需要 Python 3.11 或更高版本。

**Debian 12 及以上 / Ubuntu 24.04 及以上**

```sh
sudo apt update
sudo apt install build-essential cmake git pkg-config patch libsdl2-dev \
  libfreetype6-dev python3 python3-venv python3-pip
```

**macOS（Xcode 命令行工具和 Homebrew）**

```sh
xcode-select --install  # 已安装命令行工具可跳过
brew install cmake git pkg-config patch sdl2 freetype python
```

### LPM

在项目虚拟环境中安装 LPM，并确认它能读取项目元数据。

```sh
python3 -m venv .venv
. .venv/bin/activate
python -m pip install "git+https://github.com/LILYGO-UI/lpm.git"
lpm metadata --format cmake
```

在新终端中执行 `. .venv/bin/activate` 可重新激活虚拟环境。CMake 也能使用 `PATH` 中已有的 LPM，
或在配置时通过 `-DLPM_EXECUTABLE=/path/to/lpm` 指定路径。

## 构建与测试

### 桌面模拟器

在图形桌面的终端中运行以下命令，构建模拟器并在前台启动。

```sh
lpm start --foreground
```

LPM 使用 `host-simulator` 预设，构建目录为 `build/host-simulator/`。
再次运行已构建的版本可使用 `lpm start --no-build --foreground`。

Linux 下，应用通过 `procfs` 和 `sysfs` 读取设备信息。在 macOS 模拟器上，概览、CPU、内存总量和系统卷使用主机数据。
依赖 Linux 驱动的页面会提示数据不可用。

### 测试

```sh
lpm test
```

| 测试 | 覆盖内容 |
| --- | --- |
| `system-info-core` | 全部信息分类、缺失数据、容量换算和设备过滤 |
| `system-info-spi-lora` | SPI 总线与片选匹配、CM0 和 K230 的 LoRa 型号来源、型号未确认的情况 |
| `system-info-view-model` | 分类选择、刷新和设备移除 |
| `system-info-render-portrait` | 568 × 1232 竖屏下的分类导航与渲染 |
| `system-info-render-landscape` | 1232 × 568 横屏下的分类导航和 SPI/LoRa 信息渲染 |
| `system-info-render-compact` | 320 × 480 窄屏下的目录与详情切换 |

渲染测试将 `system-info-portrait.ppm`、`system-info-landscape.ppm` 和 `system-info-compact.ppm`
写入 `build/host-simulator/`。横屏测试还会输出 SPI 页的 `system-info-landscape.ppm.spi.ppm`。

<details>
<summary>直接使用 CMake 构建和测试主机版本</summary>

```sh
cmake --preset host-simulator
cmake --build --preset host-simulator --parallel
ctest --preset host-simulator
./build/host-simulator/lilygo-ui-system-info --display sdl
```

</details>

## 设备打包

Debian 包名为 `lilygo-ui-system-info`。将 `dist/` 中与目标架构匹配的 `.deb` 复制到设备，
在文件所在目录使用 APT 安装。例如，在 CM0 上安装 0.1.1 版可执行以下命令。

```sh
sudo apt install ./lilygo-ui-system-info_0.1.1_arm64.deb
```

安装后，从启动器打开 **System Information**（ID 为 `cc.lilygo.ui.SystemInfo`）。
Debian 包依赖 `lilygo-ui-appkit-dev` 0.1.0 或更高版本，由它提供共享字体。

### CM0 · Raspberry Pi OS（arm64）

Debian/Ubuntu 构建主机需安装 `gcc-aarch64-linux-gnu`、`g++-aarch64-linux-gnu` 和 `dpkg-dev`。
Apple Silicon 主机可执行 `brew install aarch64-unknown-linux-gnu dpkg llvm`。
使用 LPM 的 `cm0-cross` 预设构建 Debian 包。

```sh
lpm pack --arch arm64
```

首次配置时，构建脚本下载 CM0 BSP `0.1.0`，校验 SHA-256，并将 sysroot 缓存在 `.cache/cm0-bsp/0.1.0/sysroot/`。
此 BSP 缺少 `var/lib/dpkg/info`。首次打包时，CPack 从 Debian 和 Raspberry Pi 软件源下载与 BSP 匹配的 ARM64 运行库包，
校验 SHA-256，并用包内的文件清单和符号元数据计算 `Depends`。后续打包复用 `build/cm0-cross/cm0-deb-cache/`。
使用带完整 dpkg 元数据的 BSP 时，CPack 直接读取其元数据。详见 [CM0 打包脚本](cmake/Cm0PackageSysroot.cmake)。

<details>
<summary>直接使用 CMake 和 CPack 构建 CM0 软件包</summary>

```sh
cmake --preset cm0-cross
cmake --build --preset cm0-cross --parallel
cpack --config build/cm0-cross/CPackConfig.cmake -B dist
```

</details>

### K230 · Debian（riscv64）

Debian/Ubuntu 构建主机需安装 `gcc-riscv64-linux-gnu`、`g++-riscv64-linux-gnu` 和 `dpkg-dev`。
macOS 主机可执行 `brew install llvm lld dpkg`。

```sh
lpm pack --arch riscv64
```

`k230-debian` 构建从 `LILYGO-UI/canaan-gen` 下载锁定版本的 Debian BSP，校验 SHA-256 后缓存到 `.cache/k230-bsp/20261116T104343Z/`。
如需使用已有的 Debian sysroot，在首次配置前设置 `LILYGO_UI_DEBIAN_SYSROOT`。详见 [K230 BSP 配置](cmake/k230-bsp.cmake)。

### K230 · Buildroot

在 Linux 构建主机上，将 `LILYGO_UI_K230_SDK` 指向与板卡镜像匹配的 Buildroot 输出目录，里面应包含 `host/` 和 `staging/`。
`k230-cross` 预设会在 `dist/` 生成 `.tar.gz` 归档。

```sh
export LILYGO_UI_K230_SDK=/path/to/k230_linux_sdk/output/k230_canmv_t_display_rm69a10_defconfig
cmake --preset k230-cross
cmake --build --preset k230-cross --parallel
cpack --config build/k230-cross/CPackConfig.cmake -B dist
```

## 常见问题

| 现象 | 处理方法 |
| --- | --- |
| `lpm is required to read project metadata` | 激活 `.venv`，在应用目录执行 `lpm metadata --format cmake`。 |
| CMake 找不到 `LilyGoUI` 或附带的 LVGL 源码 | 在应用目录执行 `git submodule update --init --recursive`。 |
| 模拟器找不到 SDL2 或 FreeType | 执行 `pkg-config --modversion sdl2 freetype2` 检查主机开发依赖。 |
| 页面缺少某个设备或字段 | 在 Linux 上检查驱动是否已在 `/proc` 或 `/sys` 中提供当前账户可读的条目，然后点按 **Refresh**。 |

## 文档

- 各页面读取的 Linux 接口和测试用文件树见[数据来源和测试](docs/00-overview.md)。
- 响应式布局、字体和渲染验收要求见[界面开发规范](docs/01-user-interface.md)。
