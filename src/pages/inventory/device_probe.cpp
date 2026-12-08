#include "pages/inventory/probe_io.hpp"

#include <fstream>
#include <sstream>

namespace sysinfo::probe {
namespace {
void disks(Report &report, const fs::path &sys)
{
    for (const auto &p : entries(sys / "block")) {
        auto name = p.filename().string();
        if (numbered(name, "loop") || numbered(name, "ram") || numbered(name, "zram")) continue;
        auto &r = report.section(name);
        r.add("Device node", "/dev/" + name);
        r.add("Model", text(p / "device/model"));
        r.add("Media name", text(p / "device/name"));
        r.add("Vendor", text(p / "device/vendor"));
        // The sysfs size attribute always counts 512-byte sectors, even for 4Kn drives.
        auto sectors = number(text(p / "size"));
        if (sectors && *sectors <= UINT64_MAX / 512) r.add("Capacity", bytes(*sectors * 512));
        r.add("Logical block size", units(text(p / "queue/logical_block_size"), " B"));
        const auto removable = text(p / "removable");
        if (removable == "0" || removable == "1") r.add("Removable", removable == "1" ? "Yes" : "No");
        std::string partitions;
        for (const auto &child : entries(p)) {
            if (present(child / "partition")) {
                if (!partitions.empty()) partitions += ", ";
                partitions += child.filename().string();
            }
        }
        r.add("Partitions", partitions);
    }
}

void graphics(Report &report, const fs::path &sys)
{
    for (const auto &p : entries(sys / "class/drm")) {
        const auto name = p.filename().string();
        if (!numbered(name, "card") && !numbered(name, "renderD")) continue;
        auto &r = report.section(name);
        r.add("Node type", numbered(name, "card") ? "DRM primary node" : "Render node");
        r.add("Device node", "/dev/dri/" + name);
        r.add("Driver", link_name(p / "device/driver"));
        r.add("Hardware identifier", text(p / "device/of_node/compatible"));
        r.add("Vendor ID", text(p / "device/vendor"));
        r.add("Device ID", text(p / "device/device"));
    }
}

void displays(Report &report, const fs::path &sys)
{
    for (const auto &p : entries(sys / "class/drm")) {
        auto name       = p.filename().string();
        const auto dash = name.find('-');
        if (dash == name.npos || !numbered(name.substr(0, dash), "card")) continue;
        auto &r = report.section(name.substr(dash + 1));
        r.add("Display connector", name);
        const auto status = text(p / "status");
        r.add("Connection status",
              status == "connected" ? "Connected" : status == "disconnected" ? "Disconnected" : status);
        std::string mode, modes;
        std::ifstream list(p / "modes");
        while (std::getline(list, mode)) {
            if (mode.empty()) continue;
            if (!modes.empty()) modes += "  ·  ";
            modes += mode;
        }
        r.add("Supported modes", modes);
    }
    for (const auto &p : entries(sys / "class/graphics")) {
        auto name = p.filename().string();
        if (!numbered(name, "fb")) continue;
        auto &r = report.section(name);
        r.add("Framebuffer device", "/dev/" + name);
        r.add("Name", text(p / "name"));
        r.add("Virtual canvas", text(p / "virtual_size"));
        r.add("Color depth", units(text(p / "bits_per_pixel"), " bpp"));
    }
    for (const auto &p : entries(sys / "class/backlight")) {
        auto &r = report.section(p.filename().string());
        r.add("Backlight brightness", text(p / "brightness"));
        r.add("Maximum brightness", text(p / "max_brightness"));
    }
}

void cameras(Report &report, const fs::path &sys)
{
    // V4L2 can expose sensors, ISP and codec nodes. Identify them as endpoints,
    // rather than claiming each /dev/videoN is a distinct physical camera.
    for (const auto &p : entries(sys / "class/video4linux")) {
        const auto name = p.filename().string();
        if (!numbered(name, "video") && !numbered(name, "v4l-subdev")) continue;
        auto &r = report.section(name);
        r.add("Video device", text(p / "name"));
        r.add("Device node", "/dev/" + name);
        r.add("Node type", numbered(name, "video") ? "V4L2 video node" : "V4L2 subdevice");
        r.add("Driver", link_name(p / "device/driver"));
    }
}

void power(Report &report, const fs::path &sys)
{
    for (const auto &p : entries(sys / "class/power_supply")) {
        auto &r = report.section(p.filename().string());
        r.add("Power type", text(p / "type"));
        r.add("Model", text(p / "model_name"));
        r.add("Charging status", text(p / "status"));
        r.add("Battery level", units(text(p / "capacity"), "%"));
        const auto online = text(p / "online");
        if (online == "0" || online == "1") r.add("Power connection", online == "1" ? "Connected" : "Disconnected");
        const auto microvolts = number(text(p / "voltage_now"));
        if (microvolts) r.add("Voltage", std::to_string(*microvolts / 1000) + " mV");
        r.add("Battery technology", text(p / "technology"));
    }
}

void usb(Report &report, const fs::path &sys)
{
    for (const auto &p : entries(sys / "bus/usb/devices")) {
        const auto vendor  = text(p / "idVendor");
        const auto product = text(p / "idProduct");
        if (vendor.empty() && product.empty()) continue;  // Skip interface entries such as 1-1:1.0.
        auto product_name = text(p / "product");
        auto &r           = report.section(product_name.empty() ? p.filename().string() : product_name);
        r.add("Topology location", p.filename().string());
        r.add("Manufacturer", text(p / "manufacturer"));
        r.add("Vendor ID", vendor);
        r.add("Product ID", product);
        r.add("Link speed", units(text(p / "speed"), " Mbit/s"));
    }
}

void i2c_bus(Report &report, const fs::path &sys)
{
    const auto controllers = entries(sys / "class/i2c-adapter");
    const auto devices     = entries(sys / "bus/i2c/devices");
    // Some kernels expose I²C adapters only alongside the registered clients.
    auto adapters = controllers;
    if (adapters.empty()) adapters = devices;
    for (const auto &p : adapters) {
        const auto name = p.filename().string();
        if (!numbered(name, "i2c-")) continue;
        auto &r = report.section(name);
        r.add("Controller", name);
        r.add("Name", text(p / "name"));
        r.add("Driver", link_name(p / "device/driver"));
    }
    for (const auto &p : devices) {
        const auto name = p.filename().string();
        if (numbered(name, "i2c-")) continue;
        const auto sep = name.find('-');
        if (sep == name.npos) continue;
        auto &r = report.section(name);
        r.add("Bus", "i2c-" + name.substr(0, sep));
        r.add("Device address", "0x" + name.substr(sep + 1));
        r.add("Name", text(p / "name"));
        r.add("Driver", link_name(p / "driver"));
        r.add("Device alias", text(p / "modalias"));
    }
}
}  // namespace

void read_devices(Report &report, Topic topic, const fs::path &sys)
{
    switch (topic) {
        case Topic::disks:
            return disks(report, sys);
        case Topic::gpu:
            return graphics(report, sys);
        case Topic::display:
            return displays(report, sys);
        case Topic::camera:
            return cameras(report, sys);
        case Topic::power:
            return power(report, sys);
        case Topic::usb:
            return usb(report, sys);
        case Topic::i2c:
            return i2c_bus(report, sys);
        default:
            return;
    }
}
}  // namespace sysinfo::probe
