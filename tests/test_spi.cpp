#include "inventory_fixture.hpp"

#include <algorithm>

using namespace sysinfo;
using namespace sysinfo::test;

namespace {
const Record *section(const Report &report, const char *title)
{
    const auto it = std::find_if(report.records.begin(), report.records.end(),
                                 [title](const Record &r) { return r.title == title; });
    return it == report.records.end() ? nullptr : &*it;
}

void generic_spidev_and_cm0()
{
    Fixture fs;
    Inventory inventory(fs.root);
    fs.put("sys/class/spi_master/spi0/name", "spi-controller");
    fs.put("sys/bus/spi/devices/spi0.0/modalias", "spi:spidev");
    fs.put("sys/bus/spi/devices/spi0.1/modalias", "spi:display");
    fs.put("etc/meshtasticd/available.d/lora-lr2021.yaml", "Lora:\n  Module: lr2021\n  spidev: spidev0.0\n");
    auto r = inventory.read(Topic::spi);
    assert(r.records.size() == 3 && section(r, "spi0.0") && section(r, "spi0.1") && section(r, "spi0"));
    fs.put("proc/device-tree/gpio-keys/label", "T-DisplayCM0 buttons");
    fs.put("proc/device-tree/sound/simple-audio-card,name", "CM0-ES8389");
    r = inventory.read(Topic::spi);
    assert(r.records.size() == 3 && section(r, "LoRa module · spi0.0") && section(r, "spi0.1"));
    assert(has_field(r, "Chip model", "Unconfirmed") && has_field(r, "Board support", "LR2021"));
    fs.put("etc/meshtasticd/config.d/lora-lr2021.yaml",
           "Meta:\n  name: CM0\nLora:\n  Module: 'lr2021' # board\n  spidev: spidev0.0\n");
    fs.put("dev/spidev0.0", "");
    r = inventory.read(Topic::spi);
    assert(r.records.size() == 3 && has_field(r, "Chip model", "LR2021"));
    assert(has_field(r, "Model source", "Meshtastic configuration") && has_field(r, "Device node", "/dev/spidev0.0"));
    fs.put("etc/meshtasticd/config.yaml", "General:\n  ConfigDirectory: enabled.d\n");
    assert(has_field(inventory.read(Topic::spi), "Chip model", "Unconfirmed"));
    fs.put("etc/meshtasticd/enabled.d/radio.yaml", "Lora:\n  Module: lr2021\n");
    assert(has_field(inventory.read(Topic::spi), "Chip model", "LR2021"));
    // A different driver using CS0 must keep its own identity, even on a known board.
    fs.put("sys/bus/spi/devices/spi0.0/modalias", "spi:display");
    r = inventory.read(Topic::spi);
    assert(section(r, "spi0.0") && !section(r, "LoRa module · spi0.0"));
}

void k230_variants()
{
    Fixture fs;
    Inventory inventory(fs.root);
    fs.put("sys/firmware/devicetree/base/model", "Canaan CanMV-K230 with RM69A10 OLED");
    fs.put("sys/firmware/devicetree/base/compatible", "canaan,canmv-k230");
    const auto missing = inventory.read(Topic::spi);
    assert(section(missing, "Onboard LoRa interface · spi0.0") && has_field(missing, "Interface status", "Not registered"));
    assert(has_field(missing, "Board support", "SX1262 / LR2021"));
    fs.put("sys/bus/spi/devices/spi0.0/modalias", "spi:dh2228fv");
    fs.put("sys/class/spidev/spidev0.0/dev", "153:0");
    fs.put("etc/meshtasticd/config.yaml",
           "Lora:\n  Module: auto\nGeneral:\n  ConfigDirectory: /etc/meshtasticd/config.d/\n");
    fs.put("etc/meshtasticd/config.d/display.yaml", "Display:\n  Module: lr2021\n  spidev: spidev0.0\n");
    fs.put("etc/meshtasticd/config.d/other-port.yaml", "Lora:\n  Module: sx1262\n  spidev: spidev9.0\n");
    assert(has_field(inventory.read(Topic::spi), "Chip model", "Unconfirmed"));
    const auto runtime = "run/lilygo-k230-meshtasticd/config.yaml";
    for (const auto *chip : {"SX1262", "LR2021"}) {
        fs.put(runtime, std::string("Lora:\n  Module: ") + chip + "\n  spidev: /dev/spidev0.0\n");
        const auto r = inventory.read(Topic::spi);
        assert(r.records.size() == 1 && section(r, "LoRa module · spi0.0"));
        assert(has_field(r, "Chip model", chip) && has_field(r, "Model source", "K230 radio runtime configuration"));
    }
    fs.put("etc/meshtasticd/config.d/radio.yaml", "Lora:\n  Module: sx1262\n");
    assert(has_field(inventory.read(Topic::spi), "Model source", "Meshtastic configuration"));
    fs.put("etc/meshtasticd/config.d/second-radio.yaml", "Lora:\n  Module: lr2021\n");
    assert(has_field(inventory.read(Topic::spi), "Chip model", "Unconfirmed"));
}

void explicit_device_identity()
{
    Fixture fs;
    Inventory inventory(fs.root);
    fs.put("sys/bus/spi/devices/spi12.3/modalias", "spi:spidev");
    static constexpr char compatibles[] = "example,radio\0semtech,sx1262";
    fs.put("sys/bus/spi/devices/spi12.3/of_node/compatible", {compatibles, sizeof(compatibles)});
    fs.put("etc/meshtasticd/config.d/radio.yaml", "Lora:\n  Module: lr2021\n  spidev: spidev12.3\n");
    const auto r = inventory.read(Topic::spi);
    assert(r.records.size() == 1 && section(r, "LoRa module · spi12.3"));
    assert(has_field(r, "Chip model", "SX1262") && has_field(r, "Model source", "Device tree"));
    assert(has_field(r, "Bus", "spi12") && has_field(r, "Chip select", "3"));
    fs.put("sys/bus/spi/devices/spi2.1/modalias", "spi:lr2021");
    assert(has_field(inventory.read(Topic::spi), "Model source", "Kernel device alias"));
    fs.put("sys/class/spidev/spidev3.5/device/name", "lr2021");
    assert(section(inventory.read(Topic::spi), "LoRa module · spi3.5"));
}
}  // namespace

int main()
{
    generic_spidev_and_cm0();
    k230_variants();
    explicit_device_identity();
}
