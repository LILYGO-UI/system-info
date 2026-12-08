#include "inventory_fixture.hpp"

#include <set>

using namespace sysinfo;
using namespace sysinfo::test;

int main()
{
    Fixture fs;
    const Inventory inventory(fs.root);
    std::set<std::string> keys;
    for (size_t i = 0; i < categories.size(); ++i) {
        const auto &category = categories[i];
        assert(static_cast<size_t>(category.topic) == i && keys.insert(category.key).second);
        const auto missing = inventory.read(category.topic);
        assert(missing.records.empty() && !missing.notice.empty());
    }
    fs.populate();
    for (const auto &c : categories) {
        const auto result = inventory.read(c.topic);
        assert(!result.records.empty() && result.notice.empty());
    }
    const auto overview = inventory.read(Topic::overview);
    assert(has_field(overview, "Device model", "LILYGO Dev Board"));
    assert(has_field(overview, "Operating system", "Debian GNU/Linux"));
    const auto cpu = inventory.read(Topic::cpu);
    assert(has_field(cpu, "CPU model", "ARM Cortex-A53") && has_field(cpu, "Logical cores", "2"));
    assert(has_field(cpu, "Current frequency", "1200 MHz"));
    auto memory = inventory.read(Topic::memory);
    assert(has_field(memory, "Used", "640 MiB") && memory.records.front().used_percent == 63);
    assert(memory.records[1].used_percent == 16);
    const auto volumes = inventory.read(Topic::storage);
    assert(volumes.records.size() == 2 && has_field(volumes, "Mount point", "/media/USB Disk"));
    const auto disks = inventory.read(Topic::disks);
    assert(disks.records.size() == 1 && has_field(disks, "Capacity", "1.0 GiB") && has_field(disks, "Partitions", "sda1"));
    assert(has_field(inventory.read(Topic::gpu), "Device node", "/dev/dri/card0"));
    const auto displays = inventory.read(Topic::display);
    assert(has_field(displays, "Connection status", "Connected") && has_field(displays, "Supported modes", "568x1232  ·  480x800"));
    assert(has_field(inventory.read(Topic::camera), "Video device", "imx219 10-0010"));
    assert(has_field(inventory.read(Topic::power), "Voltage", "3800 mV"));
    const auto usb = inventory.read(Topic::usb);
    assert(usb.records.size() == 1 && has_field(usb, "Product ID", "abcd"));
    assert(has_field(inventory.read(Topic::spi), "Chip select", "1"));
    const auto i2c = inventory.read(Topic::i2c);
    assert(i2c.records.size() == 2 && has_field(i2c, "Device address", "0x0048"));
    const auto wifi = inventory.read(Topic::wifi);
    assert(wifi.records.size() == 1 && has_field(wifi, "Interface", "wlan0"));
    const auto ethernet = inventory.read(Topic::ethernet);
    assert(ethernet.records.size() == 1 && has_field(ethernet, "Link speed", "1000 Mbit/s"));
    assert(has_field(inventory.read(Topic::bluetooth), "Software switch", "Blocked"));

    fs.put("proc/meminfo", "MemTotal: 1024 kB\nMemAvailable: unavailable\nSwapTotal: 0 kB\n");
    memory = inventory.read(Topic::memory);
    assert(memory.records.size() == 2 && !memory.records[0].used_percent && !memory.records[1].used_percent);
    assert(memory.records[0].fields.size() == 1);
    fs.put("sys/block/sda/size", "-42");
    const auto malformed = inventory.read(Topic::disks);
    for (const auto &f : malformed.records.front().fields) assert(f.key != "Capacity");
    return 0;
}
