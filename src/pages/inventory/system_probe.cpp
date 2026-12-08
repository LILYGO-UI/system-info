#include "pages/inventory/probe_io.hpp"

#include <sys/statvfs.h>
#include <sys/utsname.h>
#include <unistd.h>
#ifdef __APPLE__
#include <sys/sysctl.h>
#endif

#include <fstream>
#include <iomanip>
#include <map>
#include <sstream>

namespace sysinfo::probe {
namespace {
struct Cpu {
    std::string model, hardware, isa;
    long online = 0;
};

#ifdef __APPLE__
std::string mac_string(const char *key)
{
    char value[256]{};
    size_t size = sizeof(value);
    return sysctlbyname(key, value, &size, nullptr, 0) == 0 ? value : "";
}
#endif

Cpu cpu_info(const fs::path &root)
{
    Cpu cpu;
    std::ifstream input(root / "proc/cpuinfo");
    std::map<std::string, std::string> values;
    std::string line;
    while (std::getline(input, line)) {
        const auto colon = line.find(':');
        if (colon == line.npos) continue;
        auto key = trim(line.substr(0, colon));
        if (key == "processor")
            ++cpu.online;
        else if (key == "model name" || key == "Processor" || key == "Hardware" || key == "isa" || key == "uarch")
            values.emplace(key, trim(line.substr(colon + 1)));
    }
    for (const auto *key : {"model name", "uarch", "Processor"}) {
        cpu.model = values[key];
        if (!cpu.model.empty()) break;
    }
    cpu.hardware = values["Hardware"];
    cpu.isa      = values["isa"];
    if (root == "/") {
        const long count = sysconf(_SC_NPROCESSORS_ONLN);
        if (count > 0) cpu.online = count;
#ifdef __APPLE__
        cpu.model = mac_string("machdep.cpu.brand_string");
#endif
    }
    if (cpu.model.empty()) cpu.model = text(root / "proc/device-tree/cpus/cpu@0/compatible");
    return cpu;
}

struct Memory {
    std::optional<std::uint64_t> total, available, swap_total, swap_free;
};

Memory memory_info(const fs::path &root)
{
    Memory mem;
    std::ifstream input(root / "proc/meminfo");
    std::string line;
    while (std::getline(input, line)) {
        std::istringstream in(line);
        std::string key, raw, unit;
        if (!(in >> key >> raw >> unit) || unit != "kB") continue;
        const auto kb = number(raw);
        if (!kb || *kb > UINT64_MAX / 1024) continue;
        const auto n = *kb * 1024;
        if (key == "MemTotal:")
            mem.total = n;
        else if (key == "MemAvailable:")
            mem.available = n;
        else if (key == "SwapTotal:")
            mem.swap_total = n;
        else if (key == "SwapFree:")
            mem.swap_free = n;
    }
#ifdef __APPLE__
    std::uint64_t total = 0;
    size_t size         = sizeof(total);
    if (root == "/" && sysctlbyname("hw.memsize", &total, &size, nullptr, 0) == 0) mem.total = total;
#endif
    return mem;
}

void capacity(Record &record, std::uint64_t total, std::optional<std::uint64_t> available,
              std::optional<std::uint64_t> free)
{
    record.add("Total capacity", bytes(total));
    if (available && *available <= total) record.add("Available", bytes(*available));
    if (free && *free <= total && total > 0) {
        const auto used = total - *free;
        record.add("Used", bytes(used));
        record.used_percent = static_cast<int>(100.0 * static_cast<double>(used) / static_cast<double>(total) + 0.5);
    }
}

void add_filesystem_usage(Record &record, const std::string &mount)
{
    struct statvfs s{};
    if (statvfs(mount.c_str(), &s) < 0 || !s.f_blocks) return;
    const std::uint64_t unit = s.f_frsize ? s.f_frsize : s.f_bsize;
    if (!unit || s.f_blocks > UINT64_MAX / unit) return;
    capacity(record, s.f_blocks * unit, s.f_bavail * unit, s.f_bfree * unit);
}

std::string mount_string(const std::string &raw)
{
    std::string value;
    for (size_t i = 0; i < raw.size(); ++i) {
        if (raw[i] == '\\' && i + 3 < raw.size()) {
            const auto oct = raw.substr(i + 1, 3);
            if (oct == "040" || oct == "011" || oct == "012" || oct == "134") {
                value += static_cast<char>((oct[0] - '0') * 64 + (oct[1] - '0') * 8 + oct[2] - '0');
                i += 3;
                continue;
            }
        }
        value += raw[i];
    }
    return value;
}

void volumes(Report &report, const fs::path &root)
{
    std::ifstream mounts(root / "proc/self/mounts");
    if (!mounts) mounts.open(root / "proc/mounts");
    std::string line;
    while (std::getline(mounts, line)) {
        std::istringstream row(line);
        std::string source, mount, type;
        if (!(row >> source >> mount >> type) || (mount != "/" && source.rfind("/dev/", 0) != 0)) continue;
        mount   = mount_string(mount);
        auto &r = report.section(mount == "/" ? "System volume  /" : mount);
        r.add("Mount point", mount);
        r.add("Source", mount_string(source));
        r.add("Filesystem", type);
        if (root == "/") add_filesystem_usage(r, mount);
    }
    if (report.records.empty() && root == "/") add_filesystem_usage(report.section("System volume  /"), "/");
}

std::string os_name(const fs::path &root)
{
    std::ifstream release(root / "etc/os-release");
    if (!release) release.open(root / "usr/lib/os-release");
    std::string line;
    while (std::getline(release, line)) {
        if (line.rfind("PRETTY_NAME=", 0) != 0) continue;
        auto name = trim(line.substr(12));
        if (name.size() >= 2 && (name.front() == '"' || name.front() == '\'') && name.back() == name.front())
            name = name.substr(1, name.size() - 2);
        return name;
    }
    return {};
}

void add_cpu(Record &r, const Cpu &cpu)
{
    r.add("CPU model", cpu.model);
    if (cpu.online > 0) r.add("Logical cores", std::to_string(cpu.online));
}

std::string megahertz(const fs::path &path)
{
    const auto khz = number(text(path));
    if (!khz) return {};
    std::ostringstream formatted;
    formatted << (*khz / 1000.0) << " MHz";
    return formatted.str();
}
}  // namespace

void read_system(Report &report, Topic topic, const fs::path &root)
{
    if (topic == Topic::storage) return volumes(report, root);
    if (topic == Topic::memory) {
        auto mem = memory_info(root);
        if (mem.total) capacity(report.section("Physical memory"), *mem.total, mem.available, mem.available);
        if (mem.swap_total) capacity(report.section("Swap space"), *mem.swap_total, mem.swap_free, mem.swap_free);
        return;
    }
    const auto cpu = cpu_info(root);
    struct utsname u{};
    const bool native = root == "/" && uname(&u) == 0;
    if (topic == Topic::cpu) {
        auto &r = report.section("Processor information");
        add_cpu(r, cpu);
        if (native) r.add("Architecture", u.machine);
        r.add("Hardware platform", cpu.hardware);
        r.add("Instruction set", cpu.isa);
        const auto freq = root / "sys/devices/system/cpu/cpu0/cpufreq";
        auto &f         = report.section("CPU 0 frequency policy");
        f.add("Current frequency", megahertz(freq / "scaling_cur_freq"));
        f.add("Minimum frequency", megahertz(freq / "scaling_min_freq"));
        f.add("Maximum frequency", megahertz(freq / "scaling_max_freq"));
        f.add("Governor", text(freq / "scaling_governor"));
        return;
    }
    auto &device = report.section("Device identity");
    auto model   = text(root / "proc/device-tree/model");
    if (model.empty()) model = text(root / "sys/firmware/devicetree/base/model");
    if (model.empty()) model = text(root / "sys/class/dmi/id/product_name");
#ifdef __APPLE__
    if (native) model = mac_string("hw.model");
#endif
    device.add("Device model", model);
    auto host = text(root / "proc/sys/kernel/hostname");
    device.add("Hostname", host.empty() && native ? u.nodename : host);
    auto os = os_name(root);
#ifdef __APPLE__
    if (native) os = "macOS " + mac_string("kern.osproductversion");
#endif
    device.add("Operating system", os.empty() && native ? u.sysname : os);
    auto kernel = text(root / "proc/sys/kernel/osrelease");
    device.add("Kernel version", kernel.empty() && native ? u.release : kernel);
    auto &hardware = report.section("Hardware summary");
    add_cpu(hardware, cpu);
    if (native) hardware.add("Architecture", u.machine);
    const auto mem = memory_info(root);
    if (mem.total) hardware.add("Physical memory", bytes(*mem.total));
}
}  // namespace sysinfo::probe
