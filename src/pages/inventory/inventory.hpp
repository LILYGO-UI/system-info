#pragma once

#include <array>
#include <cstdint>
#include <filesystem>
#include <optional>
#include <string>
#include <vector>

namespace sysinfo {

enum class Topic {
    overview,
    cpu,
    memory,
    storage,
    disks,
    gpu,
    display,
    camera,
    power,
    usb,
    spi,
    i2c,
    wifi,
    ethernet,
    bluetooth,
    count
};

struct Category {
    Topic topic;
    const char *key;
    const char *group;
    const char *name;
};
inline constexpr std::array<Category, static_cast<size_t>(Topic::count)> categories{{
    {Topic::overview, "overview", "System", "Overview"},
    {Topic::cpu, "cpu", "Hardware", "Processor"},
    {Topic::memory, "memory", "Hardware", "Memory"},
    {Topic::storage, "storage", "Hardware", "Storage"},
    {Topic::disks, "disks", "Hardware", "Block Devices"},
    {Topic::gpu, "gpu", "Hardware", "Graphics"},
    {Topic::display, "display", "Hardware", "Display"},
    {Topic::camera, "camera", "Hardware", "Camera"},
    {Topic::power, "power", "Hardware", "Power"},
    {Topic::usb, "usb", "Interfaces & Buses", "USB"},
    {Topic::spi, "spi", "Interfaces & Buses", "SPI"},
    {Topic::i2c, "i2c", "Interfaces & Buses", "I²C"},
    {Topic::wifi, "wifi", "Network & Wireless", "Wi-Fi"},
    {Topic::ethernet, "ethernet", "Network & Wireless", "Ethernet"},
    {Topic::bluetooth, "bluetooth", "Network & Wireless", "Bluetooth"},
}};

struct Field {
    std::string key;
    std::string value;
};

struct Record {
    std::string title;
    std::vector<Field> fields;
    std::optional<int> used_percent;
    void add(const char *key, std::string value);
};

struct Report {
    std::vector<Record> records;
    std::string notice;
    Record &section(std::string title);
};

// A different root lets tests read an isolated Linux filesystem snapshot. Native
// syscalls are used only for the running system, never mixed into a snapshot.
class Inventory {
public:
    explicit Inventory(std::filesystem::path root = "/");
    [[nodiscard]] Report read(Topic topic) const;

private:
    std::filesystem::path root_;
};

}  // namespace sysinfo
