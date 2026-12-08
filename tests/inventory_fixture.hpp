#pragma once

#include "pages/inventory/inventory.hpp"

#include <unistd.h>

#include <cassert>
#include <cstdlib>
#include <fstream>
#include <string_view>

namespace sysinfo::test {
// All Linux probes run against this temporary tree, including on a macOS host.
struct Fixture {
    std::filesystem::path root;

    Fixture()
    {
        auto name = (std::filesystem::temp_directory_path() / "system-info-XXXXXX").string();
        assert(mkdtemp(name.data()));
        root = name;
    }
    Fixture(const Fixture &)            = delete;
    Fixture &operator=(const Fixture &) = delete;
    ~Fixture()
    {
        std::filesystem::remove_all(root);
    }

    void put(const std::filesystem::path &relative, std::string_view contents) const
    {
        auto path = root / relative;
        std::filesystem::create_directories(path.parent_path());
        std::ofstream out(path, std::ios::binary);
        out << contents;
        assert(out.good());
    }

    void populate() const
    {
        put("proc/device-tree/model", std::string_view("LILYGO Dev Board\0", 17));
        put("proc/sys/kernel/hostname", "lilygo-demo\n");
        put("proc/sys/kernel/osrelease", "6.12.0\n");
        put("etc/os-release", "NAME=Linux\nPRETTY_NAME=\"Debian GNU/Linux\"\n");
        put("proc/cpuinfo", "processor : 0\nmodel name : ARM Cortex-A53\nprocessor : 1\nmodel name : ARM Cortex-A53\n");
        put("sys/devices/system/cpu/cpu0/cpufreq/scaling_cur_freq", "1200000\n");
        put("proc/meminfo",
            "MemTotal: 1048576 kB\nMemAvailable: 393216 kB\nSwapTotal: 262144 kB\nSwapFree: 221184 kB\n");
        put("proc/self/mounts",
            "/dev/mmcblk0p2 / ext4 rw 0 0\n/dev/sda1 /media/USB\\040Disk vfat rw 0 0\ntmpfs /run tmpfs rw 0 0\n");
        put("sys/block/sda/size", "2097152\n");
        put("sys/block/sda/queue/logical_block_size", "4096\n");
        put("sys/block/sda/sda1/partition", "1\n");
        put("sys/block/loop0/size", "10");
        put("sys/class/drm/card0/device/of_node/compatible", "brcm,bcm2835-vc4");
        put("sys/class/drm/card0-DSI-1/status", "connected");
        put("sys/class/drm/card0-DSI-1/modes", "568x1232\n480x800\n");
        put("sys/class/video4linux/v4l-subdev0/name", "imx219 10-0010");
        put("sys/class/power_supply/BAT0/type", "Battery");
        put("sys/class/power_supply/BAT0/capacity", "67");
        put("sys/class/power_supply/BAT0/voltage_now", "3800000");
        put("sys/class/bluetooth/hci0/address", "02:00:00:00:00:01");
        put("sys/class/rfkill/rfkill2/type", "bluetooth");
        put("sys/class/rfkill/rfkill2/soft", "1");
        put("sys/bus/usb/devices/1-1/idVendor", "1234");
        put("sys/bus/usb/devices/1-1/idProduct", "abcd");
        put("sys/bus/usb/devices/1-1/product", "USB Reader");
        put("sys/bus/usb/devices/1-1:1.0/modalias", "usb:test");
        put("sys/class/spi_master/spi0/name", "SPI Controller");
        put("sys/bus/spi/devices/spi0.1/modalias", "spi:display");
        put("sys/bus/i2c/devices/i2c-3/name", "I2C Controller");
        put("sys/bus/i2c/devices/3-0048/name", "temp-sensor");
        put("sys/class/net/wlan0/type", "1");
        put("sys/class/net/wlan0/operstate", "down");
        put("proc/net/wireless", "wlan0: 0000 45. -65. -256\n");
        put("sys/class/net/end0/type", "1");
        put("sys/class/net/end0/speed", "1000");
        std::filesystem::create_directories(root / "sys/class/net/end0/device");
        put("sys/class/net/lo/type", "772");
        put("sys/class/net/veth0/type", "1");
    }
};

inline bool has_field(const Report &report, std::string_view key, std::string_view value)
{
    for (const auto &r : report.records) {
        for (const auto &f : r.fields)
            if (f.key == key && f.value == value) return true;
    }
    return false;
}
}  // namespace sysinfo::test
